#include <kos.h>
#include <dc/pvr.h>
#include <dc/matrix.h>
#include "r_backend.h"
#include "rw_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    pvr_ptr_t ptr;
    uint32_t fmt;   /* PVR_TXRFMT_* bits incl. VQ / twiddle */
    int w, h, mip;
    uint32_t clamp; /* PVR_UVCLAMP_* */
} dc_texture_t;

static dc_texture_t *s_textures, *s_pages;

/* hosted mode: the host engine may own video memory (GLdc takes it all) */
void *(*rb_dc_vram_alloc)(size_t size);
void (*rb_dc_vram_free)(void *ptr);
static uint32_t s_ntextures, s_npages;
static uint32_t s_tex_count, s_page_count;

static pvr_poly_hdr_t hdr_flat, hdr_glow;
static pvr_poly_hdr_t *hdr_op, *hdr_pt, *hdr_tr, *hdr_add, *hdr_lm, *hdr_lm_add, *hdr_shade, *hdr_fade, *hdr_tadd;

/* SH-4 camera transform state */
static float view_m[3][3];
static float view_t[3];
static matrix_t g_pm __attribute__((aligned(32))); /* world -> screen for ftrv */

/* Screen-space transformed vertex cache for multipass modulate */
typedef struct { float x, y, w; } screen_t;
#define MAX_CACHE 40000   /* screen_t entries: 480 KB; the busiest view uses ~8000 */
static screen_t cache[MAX_CACHE];
static uint32_t cache_used;

static pvr_dr_state_t dr;
static float s_fx = FOCAL, s_fy = FOCAL, s_cx = SCREEN_W / 2, s_cy = SCREEN_H / 2;
static float depth_scale = 1.0f;

/* Instance matrix cache to avoid redundant SH-4 matrix loads across parts */
static const inst_t *s_last_cm_inst;
static int s_cm_loaded;

static void dc_init_resources(uint32_t ntextures, uint32_t npages) {
    s_ntextures = ntextures;
    s_npages = npages;
    s_tex_count = 0;
    s_page_count = 0;
    s_textures = calloc(ntextures + 1, sizeof(dc_texture_t));
    s_pages = calloc(npages + 1, sizeof(dc_texture_t));
}

static rb_tex_t dc_load_dt_texture(const uint8_t *p, const uint8_t **out_next, int is_page) {
    dc_texture_t *t = is_page ? &s_pages[s_page_count++] : &s_textures[s_tex_count++];
    uint32_t size = *(const uint32_t *)p & 0x3fffffff;
    uint32_t cl = *(const uint32_t *)p >> 30;
    if (!size) {                /* hosted files leave out textures no world batch uses */
        if (out_next) *out_next = p + 4;
        return is_page ? (s_page_count - 1) : (s_tex_count - 1);
    }
    t->clamp = cl == 3 ? PVR_UVCLAMP_UV : cl == 1 ? PVR_UVCLAMP_U : cl == 2 ? PVR_UVCLAMP_V : PVR_UVCLAMP_NONE;
    const uint8_t *dt = p + 4;
    uint32_t hdr_bytes = (dt[9] + 1) * 32;
    uint32_t type = *(const uint32_t *)(dt + 16);
    uint32_t data_bytes = size - hdr_bytes;
    t->w = 8 << ((type >> 3) & 7);
    t->h = 8 << (type & 7);
    t->mip = (type >> 31) & 1;
    t->fmt = type & 0x7E000000;
    t->ptr = rb_dc_vram_alloc ? rb_dc_vram_alloc(data_bytes) : pvr_mem_malloc(data_bytes);
    if (!t->ptr) {
        printf("pvr: no video memory for a %lu byte texture\n", (unsigned long)data_bytes);
        if (out_next) *out_next = p + 4 + size;
        return is_page ? (s_page_count - 1) : (s_tex_count - 1);
    }
    pvr_txr_load(dt + hdr_bytes, t->ptr, data_bytes);
    if (out_next) *out_next = p + 4 + size;
    return is_page ? (s_page_count - 1) : (s_tex_count - 1);
}

static void dc_finalize_resources(void) {
    pvr_poly_cxt_t cxt;
    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.depth.comparison = PVR_DEPTHCMP_ALWAYS;
    pvr_poly_compile(&hdr_flat, &cxt);

    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.blend.src = PVR_BLEND_SRCALPHA;
    cxt.blend.dst = PVR_BLEND_ONE;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    pvr_poly_compile(&hdr_glow, &cxt);

    hdr_op = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));
    hdr_pt = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));
    hdr_tr = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));
    hdr_add = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));
    hdr_lm = malloc(sizeof(pvr_poly_hdr_t) * (s_npages + 1));
    hdr_shade = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));
    hdr_fade = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));
    hdr_lm_add = malloc(sizeof(pvr_poly_hdr_t) * (s_npages + 1));
    hdr_tadd = malloc(sizeof(pvr_poly_hdr_t) * (s_ntextures + 1));

    for (uint32_t i = 0; i < s_ntextures; i++) {
        dc_texture_t *t = &s_textures[i];
        if (!t->ptr) continue;
        pvr_poly_cxt_txr(&cxt, PVR_LIST_OP_POLY, t->fmt, t->w, t->h, t->ptr, PVR_FILTER_BILINEAR);
        cxt.txr.mipmap = t->mip ? PVR_MIPMAP_ENABLE : PVR_MIPMAP_DISABLE;
        cxt.txr.uv_clamp = t->clamp;
        cxt.gen.culling = PVR_CULLING_NONE;
        pvr_poly_compile(&hdr_op[i], &cxt);

        pvr_poly_cxt_txr(&cxt, PVR_LIST_PT_POLY, t->fmt, t->w, t->h, t->ptr, PVR_FILTER_BILINEAR);
        cxt.txr.mipmap = t->mip ? PVR_MIPMAP_ENABLE : PVR_MIPMAP_DISABLE;
        cxt.txr.uv_clamp = t->clamp;
        cxt.gen.culling = PVR_CULLING_NONE;
        pvr_poly_compile(&hdr_pt[i], &cxt);

        pvr_poly_cxt_txr(&cxt, PVR_LIST_TR_POLY, t->fmt, t->w, t->h, t->ptr, PVR_FILTER_BILINEAR);
        cxt.txr.mipmap = t->mip ? PVR_MIPMAP_ENABLE : PVR_MIPMAP_DISABLE;
        cxt.txr.uv_clamp = t->clamp;
        cxt.gen.culling = PVR_CULLING_NONE;
        cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
        cxt.txr.env = PVR_TXRENV_MODULATEALPHA;
        pvr_poly_compile(&hdr_tr[i], &cxt);

        cxt.depth.comparison = PVR_DEPTHCMP_GEQUAL;
        pvr_poly_compile(&hdr_fade[i], &cxt);

        cxt.depth.comparison = PVR_DEPTHCMP_GREATER;
        cxt.blend.src = PVR_BLEND_SRCALPHA;
        cxt.blend.dst = PVR_BLEND_ONE;
        pvr_poly_compile(&hdr_add[i], &cxt);

        pvr_poly_cxt_txr(&cxt, PVR_LIST_TR_POLY, t->fmt, t->w, t->h, t->ptr, PVR_FILTER_BILINEAR);
        cxt.txr.mipmap = t->mip ? PVR_MIPMAP_ENABLE : PVR_MIPMAP_DISABLE;
        cxt.txr.uv_clamp = t->clamp;
        cxt.gen.culling = PVR_CULLING_NONE;
        cxt.gen.alpha = PVR_ALPHA_DISABLE;
        cxt.txr.env = PVR_TXRENV_MODULATE;
        cxt.depth.comparison = PVR_DEPTHCMP_GEQUAL;
        cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
        cxt.blend.src = PVR_BLEND_DESTCOLOR;
        cxt.blend.dst = PVR_BLEND_DESTCOLOR;
        pvr_poly_compile(&hdr_shade[i], &cxt);

        /* "Add" layer: the texture added on the polygon's own depth */
        cxt.blend.src = PVR_BLEND_ONE;
        cxt.blend.dst = PVR_BLEND_ONE;
        pvr_poly_compile(&hdr_tadd[i], &cxt);
    }

    for (uint32_t i = 0; i < s_npages; i++) {
        dc_texture_t *t = &s_pages[i];
        if (!t->ptr) continue;
        pvr_poly_cxt_txr(&cxt, PVR_LIST_TR_POLY, t->fmt, t->w, t->h, t->ptr, PVR_FILTER_BILINEAR);
        cxt.gen.culling = PVR_CULLING_NONE;
        cxt.gen.alpha = PVR_ALPHA_DISABLE;
        cxt.txr.env = PVR_TXRENV_MODULATE;
        cxt.txr.uv_clamp = PVR_UVCLAMP_UV;
        cxt.depth.comparison = PVR_DEPTHCMP_GEQUAL;
        cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
        cxt.blend.src = PVR_BLEND_DESTCOLOR;
        cxt.blend.dst = PVR_BLEND_DESTCOLOR;
        pvr_poly_compile(&hdr_lm[i], &cxt);

        cxt.blend.src = PVR_BLEND_ONE;
        cxt.blend.dst = PVR_BLEND_ONE;
        pvr_poly_compile(&hdr_lm_add[i], &cxt);
    }
    printf("pvr: VRAM free %lu bytes\n", (unsigned long)pvr_mem_available());
}

static void dc_begin_frame(void) {
    cache_used = 0;
    s_last_cm_inst = NULL;
    s_cm_loaded = 0;
    pvr_wait_ready();
    pvr_scene_begin();
}

static void build_screen_matrix(const camera_t *c, const float *origin) {
    float fx = FOCAL, fy = FOCAL, cx = SCREEN_W / 2, cy = SCREEN_H / 2;
    if (g_rw_view) {
        for (int r = 0; r < 3; r++)
            for (int k = 0; k < 3; k++) view_m[r][k] = g_rw_view->rot[k][r];
        fx = g_rw_view->fx; fy = g_rw_view->fy;
        cx = g_rw_view->cx; cy = g_rw_view->cy;
    } else {
        float sh = fsin(c->h * F_PI / 180.0f), ch = fcos(c->h * F_PI / 180.0f);
        float sp = fsin(c->p * F_PI / 180.0f), cp = fcos(c->p * F_PI / 180.0f);
        float m[3][3] = { { ch, sp * sh, cp * sh }, { 0, cp, -sp }, { -sh, sp * ch, cp * ch } };
        for (int r = 0; r < 3; r++)
            for (int k = 0; k < 3; k++) view_m[r][k] = m[k][r];
    }
    const float *o = origin ? origin : &c->x;
    for (int r = 0; r < 3; r++)
        view_t[r] = -(view_m[r][0] * o[0] + view_m[r][1] * o[1] + view_m[r][2] * o[2]);

    s_fx = fx; s_fy = fy; s_cx = cx; s_cy = cy;
    float (*pm)[4] = g_pm;
    for (int j = 0; j < 4; j++) {
        float r0 = j < 3 ? view_m[0][j] : view_t[0];
        float r1 = j < 3 ? view_m[1][j] : view_t[1];
        float r2 = j < 3 ? view_m[2][j] : view_t[2];
        if (g_rw_view) {
            pm[j][0] = fx * r0 - cx * r2;
            pm[j][1] = -fy * r1 - cy * r2;
        } else {
            pm[j][0] = FOCAL * r0 - (SCREEN_W / 2) * r2;
            pm[j][1] = -FOCAL * r1 - (SCREEN_H / 2) * r2;
        }
        pm[j][2] = -r2;
        pm[j][3] = -r2;
    }
}

static inline void build_instance_mvp(const inst_t *in, matrix_t *out_cm) {
    const float *m = in->m;
    float (*cm)[4] = *out_cm;
    for (int o = 0; o < 4; o++) {
        for (int j = 0; j < 3; j++)
            cm[j][o] = m[0 + j] * g_pm[0][o] + m[3 + j] * g_pm[1][o] + m[6 + j] * g_pm[2][o];
        cm[3][o] = in->pos[0] * g_pm[0][o] + in->pos[1] * g_pm[1][o] +
                   in->pos[2] * g_pm[2][o] + g_pm[3][o];
    }
}

static void dc_set_camera(const camera_t *c, const float *origin, float dscale) {
    depth_scale = dscale;
    s_last_cm_inst = NULL;
    s_cm_loaded = 0;
    build_screen_matrix(c, origin);
    mat_load(&g_pm);
}

static void dc_begin_pass(rb_pass_t pass) {
    pvr_list_t list = (pass == RB_PASS_PUNCHTHRU) ? PVR_LIST_PT_POLY :
                      (pass == RB_PASS_TRANSLUCENT) ? PVR_LIST_TR_POLY : PVR_LIST_OP_POLY;
    pvr_list_begin(list);
    pvr_dr_init(&dr);
}

static void dc_end_pass(void) {
    if (s_cm_loaded) {
        mat_load(&g_pm);
        s_cm_loaded = 0;
        s_last_cm_inst = NULL;
    }
    pvr_dr_finish();
    pvr_list_finish();
}

static void dc_end_frame(void) {
    pvr_scene_finish();
    pvr_stats_t st;
    pvr_get_stats(&st);
    g_probe.frame_ms = st.frame_last_time / 1000000.0f;
    g_probe.render_ms = st.rnd_last_time / 1000000.0f;
    g_probe.vtx_buffer_used = st.vtx_buffer_used;
}

static inline void to_view(const float *p, float *out) {
    out[0] = view_m[0][0] * p[0] + view_m[0][1] * p[1] + view_m[0][2] * p[2] + view_t[0];
    out[1] = view_m[1][0] * p[0] + view_m[1][1] * p[1] + view_m[1][2] * p[2] + view_t[1];
    out[2] = view_m[2][0] * p[0] + view_m[2][1] * p[1] + view_m[2][2] * p[2] + view_t[2];
}

static uint32_t s_clip_bits;   /* hosted: user clip mode for every header */
/* back-face culling for one-sided world batches (the packer keeps their
   strips' winding; front faces wind this way on screen) */
#define WORLD_CULL      PVR_CULLING_CW
static uint32_t s_cull_bits;   /* culling mode of the batch being sent */
static inline uint32_t batch_cull_bits(const batch_t *b) {
    return b->cone[3] <= 2.0f ? (uint32_t)WORLD_CULL << PVR_TA_PM1_CULLING_SHIFT : 0;
}
uint32_t g_rb_ta_bytes;         /* bytes sent to the TA this frame */

static inline void send_hdr(const pvr_poly_hdr_t *h) {
    pvr_poly_hdr_t *d = (pvr_poly_hdr_t *)pvr_dr_target(dr);
    g_rb_ta_bytes += 32;
    if (s_clip_bits | s_cull_bits) {
        pvr_poly_hdr_t t = *h;
        ((uint32_t *)&t)[0] |= s_clip_bits;
        ((uint32_t *)&t)[1] |= s_cull_bits;
        *d = t;
    } else {
        *d = *h;
    }
    pvr_dr_commit(d);
}

static inline void send_vtx(float x, float y, float w, float u, float v, uint32_t argb, int last) {
    pvr_vertex_t *d = pvr_dr_target(dr);
    d->flags = last ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
    d->x = x; d->y = y; d->z = w;
    g_rb_ta_bytes += 32;
    d->u = u; d->v = v;
    d->argb = argb;
    d->oargb = 0;
    pvr_dr_commit(d);
}

typedef struct { float v[3], u, t; uint32_t argb; } clipv_t;
static uint32_t clip_argb = 0xffffffff;
static float clip_uoff = 0.0f;

static void draw_clipped_tri(const lvl_vertex_t *a, const lvl_vertex_t *b, const lvl_vertex_t *c, int uv) {
    const lvl_vertex_t *src[3] = { a, b, c };
    clipv_t in[3], out[4];
    int n = 0;
    for (int i = 0; i < 3; i++) {
        const float *f = (const float *)src[i];
        to_view(f, in[i].v);
        in[i].u = f[uv] + (uv == UV_TEX ? clip_uoff : 0.0f);
        in[i].t = f[uv + 1];
        in[i].argb = uv == UV_TEX ? src[i]->argb : clip_argb;
    }
    for (int i = 0; i < 3; i++) {
        clipv_t *p = &in[i], *q = &in[(i + 1) % 3];
        float dp = -p->v[2] - NEAR_D, dq = -q->v[2] - NEAR_D;
        if (dp >= 0) out[n++] = *p;
        if ((dp >= 0) != (dq >= 0)) {
            float t = dp / (dp - dq);
            clipv_t *o = &out[n++];
            for (int k = 0; k < 3; k++) o->v[k] = p->v[k] + (q->v[k] - p->v[k]) * t;
            o->u = p->u + (q->u - p->u) * t;
            o->t = p->t + (q->t - p->t) * t;
            o->argb = p->argb;
        }
    }
    if (n < 3) return;
    static const int order3[3] = { 0, 1, 2 }, order4[4] = { 0, 1, 3, 2 };
    const int *ord = n == 4 ? order4 : order3;
    for (int i = 0; i < n; i++) {
        clipv_t *o = &out[ord[i]];
        float iw = 1.0f / -o->v[2];
        if (g_rw_view)
            send_vtx(s_cx + o->v[0] * s_fx * iw, s_cy - o->v[1] * s_fy * iw,
                     iw * depth_scale, o->u, o->t, o->argb, i == n - 1);
        else
            send_vtx(SCREEN_W / 2 + o->v[0] * FOCAL * iw, SCREEN_H / 2 - o->v[1] * FOCAL * iw,
                     iw * depth_scale, o->u, o->t, o->argb, i == n - 1);
    }
}

static inline uint32_t v0_alpha(const batch_t *b) {
    return b->nverts ? b->verts[0].argb >> 24 : 255;
}

static int dc_draw_batch_cached(const batch_t *b, int remember, int cur_near, int cur_noclip, float cur_d2) {
    (void)cur_near;
    (void)cur_d2;
    if (cache_used + b->nverts > MAX_CACHE) return -1;

    if (s_cm_loaded) {
        mat_load(&g_pm);
        s_cm_loaded = 0;
        s_last_cm_inst = NULL;
    }

    float uoff = 0.0f;
    if (b->flags & FL_FLIPBOOK)
        uoff = (float)((g_frame_no / 6 + b->phase) % FIRE_FRAMES) * (1.0f / FIRE_FRAMES);
    clip_uoff = uoff;

    uint32_t amask = 0xffffffff, aset = 0;
    if (b->flags & FL_STORM_ALPHA) {
        if (g_storm <= 0.0f) return -1;
        amask = 0x00ffffff;
        aset = (uint32_t)(g_storm * (float)(v0_alpha(b))) << 24;
    }

    uint32_t shade = 256;
    if ((b->flags & FL_LM_STORM) && !remember && g_storm > 0.0f) {
        float shf = (64.0f + 191.0f * (1.0f - g_storm)) / 255.0f;
        uint32_t g = shf >= 1.0f ? 255 : (uint32_t)(shf * 255.0f);
        if (g < 255) shade = g + 1;
    }

    const pvr_poly_hdr_t *hdr = (b->blend == BLEND_OPAQUE) ? &hdr_op[b->tex] :
                                (b->blend == BLEND_ALPHATEST) ? &hdr_pt[b->tex] :
                                (b->blend == BLEND_ADD) ? &hdr_add[b->tex] : &hdr_tr[b->tex];
    s_cull_bits = batch_cull_bits(b);
    send_hdr(hdr);
    s_cull_bits = 0;

    const lvl_vertex_t *v = b->verts;
    screen_t *s = &cache[cache_used];
    if (cur_noclip && shade == 256 && amask == 0xffffffff && uoff == 0.0f) {
        const float ds = depth_scale;
        pvr_dr_state_t st = dr;
        const lvl_vertex_t *vp = v;
        screen_t *sp = s;
        const uint8_t *len = b->lengths;
        for (uint32_t k = b->nstrips; k; k--) {
            for (uint32_t n = *len++; n; n--, vp++, sp++) {
                float x = vp->x, y = vp->y, z = vp->z, d;
                mat_trans_single3_nodivw(x, y, z, d);
#ifdef USE_FSRRA
                float iw = 1.0f / sqrtf(d * d);
#else
                float iw = 1.0f / d;
#endif
                st ^= 32;
                pvr_vertex_t *o = (pvr_vertex_t *)(MEM_AREA_SQ_BASE | st);
                o->flags = n == 1 ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
                o->x = sp->x = x * iw;
                o->y = sp->y = y * iw;
                o->z = sp->w = iw * ds;
                o->u = vp->u;
                o->v = vp->v;
                o->argb = vp->argb;
                sq_flush(o);
            }
        }
        dr = st;
        g_rb_ta_bytes += 32 * b->nverts;
        g_probe.strips_sent += b->nstrips;
        goto done;
    }

    for (uint32_t i = 0; i < b->nverts; i++) {
        float x = v[i].x, y = v[i].y, z = v[i].z, d;
        mat_trans_single3_nodivw(x, y, z, d);
        if (d < NEAR_D) { s[i].w = -1.0f; continue; }
        float iw = 1.0f / d;
        s[i].x = x * iw;
        s[i].y = y * iw;
        s[i].w = iw * depth_scale;
    }
    for (uint32_t k = 0, base = 0; k < b->nstrips; k++) {
        uint32_t n = b->lengths[k];
        int clip = 0;
        for (uint32_t i = 0; i < n; i++) clip |= s[base + i].w < 0;
        if (!clip) {
            for (uint32_t i = 0; i < n; i++) {
                uint32_t c = (v[base + i].argb & amask) | aset;
                if (shade < 256)
                    c = (c & 0xff000000) | ((((c >> 16) & 0xff) * shade >> 8) << 16) |
                        ((((c >> 8) & 0xff) * shade >> 8) << 8) | ((c & 0xff) * shade >> 8);
                send_vtx(s[base + i].x, s[base + i].y, s[base + i].w, v[base + i].u + uoff, v[base + i].v,
                         c, i == n - 1);
            }
        } else {
            for (uint32_t i = 0; i + 2 < n; i++)
                draw_clipped_tri(&v[base + i + (i & 1)], &v[base + i + 1 - (i & 1)], &v[base + i + 2], UV_TEX);
        }
        base += n;
        g_probe.strips_sent++;
    }

done:
    {
        int slot = (int)cache_used;
        g_probe.verts_sent += b->nverts;
        cache_used += b->nverts;
        return slot;
    }
}

static void dc_draw_batch_mod(const batch_t *b, uint32_t cache_at, rb_mod_mode_t mode,
                              int tex_idx, int uv_offset, uint32_t argb, int noclip) {
    /* a texture or page that found no video memory has no header */
    if (!((mode == RB_MOD_LIGHTMAP || mode == RB_MOD_LIGHTMAP_ADD) ? s_pages : s_textures)[tex_idx].ptr)
        return;
    const pvr_poly_hdr_t *hdr = (mode == RB_MOD_LIGHTMAP) ? &hdr_lm[tex_idx] :
                                (mode == RB_MOD_LIGHTMAP_ADD) ? &hdr_lm_add[tex_idx] :
                                (mode == RB_MOD_FADE) ? &hdr_fade[tex_idx] :
                                (mode == RB_MOD_ADD) ? &hdr_tadd[tex_idx] : &hdr_shade[tex_idx];
    s_cull_bits = batch_cull_bits(b);
    send_hdr(hdr);
    s_cull_bits = 0;
    if (!noclip) {
        clip_argb = argb;
        const lvl_vertex_t *v = b->verts;
        const screen_t *s = &cache[cache_at];
        for (uint32_t k = 0, base = 0; k < b->nstrips; k++) {
            uint32_t n = b->lengths[k];
            int clip = 0;
            for (uint32_t i = 0; i < n; i++) clip |= s[base + i].w < 0;
            if (!clip) {
                for (uint32_t i = 0; i < n; i++) {
                    const float *f = (const float *)&v[base + i];
                    send_vtx(s[base + i].x, s[base + i].y, s[base + i].w, f[uv_offset], f[uv_offset + 1],
                             argb, i == n - 1);
                }
            } else {
                for (uint32_t i = 0; i + 2 < n; i++)
                    draw_clipped_tri(&v[base + i + (i & 1)], &v[base + i + 1 - (i & 1)], &v[base + i + 2], uv_offset);
            }
            base += n;
        }
        return;
    }

    pvr_dr_state_t st = dr;
    const screen_t *sp = &cache[cache_at];
    const float *fp = (const float *)b->verts + uv_offset;
    const uint8_t *len = b->lengths;
    for (uint32_t k = b->nstrips; k; k--) {
        for (uint32_t n = *len++; n; n--) {
            st ^= 32;
            pvr_vertex_t *o = (pvr_vertex_t *)(MEM_AREA_SQ_BASE | st);
            o->flags = n == 1 ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
            o->x = sp->x; o->y = sp->y; o->z = sp->w;
            o->u = fp[0]; o->v = fp[1];
            o->argb = argb;
            sq_flush(o);
            sp++;
            fp += sizeof(lvl_vertex_t) / sizeof(float);
        }
    }
    dr = st;
    g_rb_ta_bytes += 32 * b->nverts;
}

static inline void dc_anim_vertex(const animpose_t *ap, uint32_t mv, float *x, float *y, float *z) {
    const int16_t *a = ap->a + mv * 3, *b = ap->b + mv * 3;
    const animset_t *as = ap->as;
    float t = ap->t;
    *x = ((float)a[0] + (float)(b[0] - a[0]) * t) * as->sc[0] + as->off[0];
    *y = ((float)a[1] + (float)(b[1] - a[1]) * t) * as->sc[1] + as->off[1];
    *z = ((float)a[2] + (float)(b[2] - a[2]) * t) * as->sc[2] + as->off[2];
}

static void dc_draw_instance_part(const inst_t *in, uint32_t inst_idx, const mesh_t *me,
                                  const mpart_t *pa, const animpose_t *ap,
                                  int noclip, uint32_t frame_no, lvl_vertex_t *scratch) {
    static matrix_t cm __attribute__((aligned(32)));
    const float *m = in->m;
    const mvert_t *sv = pa->verts;
    int unlit = pa->flags & FL_UNLIT;
    const uint16_t *midx = (me->as && ap) ? pa->midx : NULL;

    const pvr_poly_hdr_t *h = pa->blend == BLEND_OPAQUE ? &hdr_op[me->tex] :
                              pa->blend == BLEND_ALPHATEST ? &hdr_pt[me->tex] :
                              pa->blend == BLEND_ADD ? &hdr_add[me->tex] : &hdr_tr[me->tex];

    if (noclip) {
        if (s_last_cm_inst != in || !s_cm_loaded) {
            build_instance_mvp(in, &cm);
            mat_load(&cm);
            s_last_cm_inst = in;
            s_cm_loaded = 1;
        }
        float uoff = 0.0f;
        if (pa->flags & FL_FLIPBOOK)
            uoff = (float)((frame_no / 6 + inst_idx) % FIRE_FRAMES) * (1.0f / FIRE_FRAMES);

        const float s0 = in->sun[0] * (0.45f / 127.0f), s1 = in->sun[1] * (0.45f / 127.0f),
                    s2 = in->sun[2] * (0.45f / 127.0f);
        const uint32_t lr = in->light[0], lg = in->light[1], lb = in->light[2];
        send_hdr(h);
        pvr_dr_state_t st = dr;
        const uint8_t *len = pa->lengths;
        for (uint32_t kk = pa->nstrips; kk; kk--) {
            for (uint32_t n = *len++; n; n--, sv++) {
                float x = sv->x, y = sv->y, z = sv->z, d;
                const int8_t *nv = &sv->nx;
                if (midx) {
                    uint32_t mv = *midx++;
                    dc_anim_vertex(ap, mv, &x, &y, &z);
                    nv = ap->na + mv * 4;
                }
                mat_trans_single3_nodivw(x, y, z, d);
#ifdef USE_FSRRA
                float iw = 1.0f / sqrtf(d * d);
#else
                float iw = 1.0f / d;
#endif
                uint32_t argb = 0xffffffff;
                if (!unlit) {
                    float nd = nv[0] * s0 + nv[1] * s1 + nv[2] * s2;
                    if (nd < 0.0f) nd = -nd;
                    uint32_t s = (uint32_t)((0.55f + nd) * 512.0f);
                    uint32_t r = (lr * s) >> 8, g = (lg * s) >> 8, b = (lb * s) >> 8;
                    if (r > 255) r = 255;
                    if (g > 255) g = 255;
                    if (b > 255) b = 255;
                    argb = 0xff000000 | (r << 16) | (g << 8) | b;
                }
                st ^= 32;
                pvr_vertex_t *ov = (pvr_vertex_t *)(MEM_AREA_SQ_BASE | st);
                ov->flags = n == 1 ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
                ov->x = x * iw; ov->y = y * iw; ov->z = iw;
                ov->u = sv->u + uoff; ov->v = sv->v;
                ov->argb = argb;
                sq_flush(ov);
            }
        }
        dr = st;
        g_probe.verts_sent += pa->nverts;
        g_probe.strips_sent += pa->nstrips;
        return;
    }

    /* Clipped instance fallback: transform to world space in scratch and submit via cached batch path */
    lvl_vertex_t *dv = scratch;
    for (uint32_t j = 0; j < pa->nverts; j++, sv++, dv++) {
        float px = sv->x, py = sv->y, pz = sv->z;
        const int8_t *nv = &sv->nx;
        if (midx) {
            dc_anim_vertex(ap, midx[j], &px, &py, &pz);
            nv = ap->na + midx[j] * 4;
        }
        dv->x = m[0] * px + m[1] * py + m[2] * pz + in->pos[0];
        dv->y = m[3] * px + m[4] * py + m[5] * pz + in->pos[1];
        dv->z = m[6] * px + m[7] * py + m[8] * pz + in->pos[2];
        dv->u = sv->u;
        dv->v = sv->v;
        if (unlit) {
            dv->argb = 0xffffffff;
        } else {
            float nd = (nv[0] * in->sun[0] + nv[1] * in->sun[1] + nv[2] * in->sun[2]) * (1.0f / 127.0f);
            if (nd < 0.0f) nd = -nd;
            uint32_t s = (uint32_t)((0.55f + 0.45f * nd) * 512.0f);
            uint32_t r = (in->light[0] * s) >> 8, g = (in->light[1] * s) >> 8, b = (in->light[2] * s) >> 8;
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (b > 255) b = 255;
            dv->argb = 0xff000000 | (r << 16) | (g << 8) | b;
        }
    }
    static batch_t tb;
    tb.blend = pa->blend;
    tb.tex = me->tex;
    tb.page = tb.d1 = tb.d2 = -1;
    tb.flags = pa->flags & ~FL_UNLIT;
    tb.nstrips = pa->nstrips;
    tb.nverts = pa->nverts;
    tb.lengths = pa->lengths;
    tb.verts = scratch;
    tb.cone[3] = 9.0f;
    tb.phase = inst_idx;
    dc_draw_batch_cached(&tb, 0, 0, 0, 0.0f);
}

static void flat_quad(float x0, float y0, float x1, float y1, uint32_t argb) {
    send_vtx(x0, y1, 100.0f, 0, 0, argb, 0);
    send_vtx(x0, y0, 100.0f, 0, 0, argb, 0);
    send_vtx(x1, y1, 100.0f, 0, 0, argb, 0);
    send_vtx(x1, y0, 100.0f, 0, 0, argb, 1);
}

static void dc_draw_glows(const shot_t *shots, int max_shots, const rw_hud_state_t *hud, float dscale) {
    int any = (hud && hud->flash > 0.0f);
    for (int i = 0; i < max_shots && !any; i++) any = shots[i].life > 0.0f;
    if (!any) return;

    if (s_cm_loaded) {
        mat_load(&g_pm);
        s_cm_loaded = 0;
        s_last_cm_inst = NULL;
    }
    send_hdr(&hdr_glow);
    for (int i = 0; i < max_shots; i++) {
        const shot_t *s = &shots[i];
        if (s->life <= 0.0f) continue;
        float x = s->p[0], y = s->p[1], z0 = s->p[2], d;
        mat_trans_single3_nodivw(x, y, z0, d);
        if (d < NEAR_D) continue;
        float iw = 1.0f / d;
        float sx = x * iw, sy = y * iw;
        float r = FOCAL * 0.35f * iw + 1.5f, z = iw * dscale;
        for (int k = 0; k < 2; k++) {
            float rr = k ? r * 0.45f : r;
            uint32_t c = k ? 0xffffffff : s->argb;
            send_vtx(sx - rr, sy + rr, z, 0, 0, c, 0);
            send_vtx(sx - rr, sy - rr, z, 0, 0, c, 0);
            send_vtx(sx + rr, sy + rr, z, 0, 0, c, 0);
            send_vtx(sx + rr, sy - rr, z, 0, 0, c, 1);
        }
    }
    if (hud && hud->flash > 0.0f) {
        float cx = SCREEN_W / 2, cy = SCREEN_H / 2 + 70, r = hud->weapon == 1 ? 46 : 30;
        uint32_t c = 0xffffc060;
        send_vtx(cx - r, cy + r * 0.6f, 100.0f, 0, 0, c, 0);
        send_vtx(cx - r * 0.3f, cy - r, 100.0f, 0, 0, c, 0);
        send_vtx(cx + r * 0.3f, cy + r, 100.0f, 0, 0, c, 0);
        send_vtx(cx + r, cy - r * 0.6f, 100.0f, 0, 0, c, 1);
    }
}

static void dc_draw_overlay(const rw_hud_state_t *hud) {
    if (!hud) return;
    send_hdr(&hdr_flat);
    if (hud->hurt > 0.0f) {
        uint32_t a = (uint32_t)(hud->hurt * 300.0f);
        if (a > 110) a = 110;
        flat_quad(0, 0, SCREEN_W, SCREEN_H, (a << 24) | 0xc00000);
    }
    const float cx = SCREEN_W / 2, cy = SCREEN_H / 2;
    flat_quad(cx - 7, cy - 1, cx - 2, cy + 1, 0xb0ffffff);
    flat_quad(cx + 2, cy - 1, cx + 7, cy + 1, 0xb0ffffff);
    flat_quad(cx - 1, cy - 7, cx + 1, cy - 2, 0xb0ffffff);
    flat_quad(cx - 1, cy + 2, cx + 1, cy + 7, 0xb0ffffff);

    float w = 120.0f * (hud->health > 0 ? hud->health : 0) / 100.0f;
    flat_quad(20, SCREEN_H - 30, 20 + w, SCREEN_H - 22, 0xc040e040);
    if (hud->armor > 0)
        flat_quad(20, SCREEN_H - 40, 20 + 120.0f * hud->armor / 100.0f, SCREEN_H - 34, 0xc04080ff);
    if (hud->has_shotgun) {
        for (int i = 0; i < hud->shells && i < 50; i++)
            flat_quad(SCREEN_W - 24 - i * 6, SCREEN_H - 30, SCREEN_W - 20 - i * 6, SCREEN_H - 20,
                      hud->weapon == 1 ? 0xd0ffa030 : 0x80ffa030);
    }
}

/* ---- hosted: inside the host's open PVR lists ---- */
/* the rows and columns of the clip tiles outside the host's view: black,
   first in the translucent list (the user clip only works in whole tiles) */
static void draw_clip_bars(void);

static matrix_t s_host_mtx __attribute__((aligned(32)));

static void dch_begin_frame(void) {
    g_rb_ta_bytes = 0;
    cache_used = 0;
    s_last_cm_inst = NULL;
    s_cm_loaded = 0;
}

static void dch_begin_pass(rb_pass_t pass) {
    (void)pass;
    mat_store(&s_host_mtx);     /* the host may keep its own matrix loaded */
    sq_wait();                  /* host's last store-queue bursts are out */
    dr = 0;
    s_clip_bits = 0;
    if (g_rw_view && g_rw_view->clip[2] > g_rw_view->clip[0]) {
        /* the host's view is smaller than the screen (cutscene letterbox):
           a user clip area, in 32-pixel tiles, and headers that use it */
        const int *cl = g_rw_view->clip;
        uint32_t *c = (uint32_t *)pvr_dr_target(dr);
        c[0] = PVR_CMD_USERCLIP;
        c[1] = c[2] = c[3] = 0;
        c[4] = cl[0] / 32;
        c[5] = cl[1] / 32;
        c[6] = (cl[2] - 1) / 32;
        c[7] = (cl[3] - 1) / 32;
        pvr_dr_commit(c);
        s_clip_bits = 2u << 16;     /* PVR_USERCLIP_INSIDE */
        if (pass == RB_PASS_TRANSLUCENT)
            draw_clip_bars();
    }
}

static void dch_end_pass(void) {
    sq_wait();
    s_clip_bits = 0;
    s_cm_loaded = 0;
    s_last_cm_inst = NULL;
    mat_load(&s_host_mtx);
}

static void dch_end_frame(void) {
}

static void draw_clip_bars(void) {
    const int *cl = g_rw_view->clip;
    float tx0 = (float)(cl[0] / 32 * 32), ty0 = (float)(cl[1] / 32 * 32);
    float tx1 = (float)(((cl[2] - 1) / 32 + 1) * 32), ty1 = (float)(((cl[3] - 1) / 32 + 1) * 32);
    float x0 = (float)cl[0], y0 = (float)cl[1], x1 = (float)cl[2], y1 = (float)cl[3];
    send_hdr(&hdr_flat);
    if (y0 > ty0) flat_quad(tx0, ty0, tx1, y0, 0xff000000);
    if (ty1 > y1) flat_quad(tx0, y1, tx1, ty1, 0xff000000);
    if (x0 > tx0) flat_quad(tx0, y0, x0, y1, 0xff000000);
    if (tx1 > x1) flat_quad(x1, y0, tx1, y1, 0xff000000);
}

void rb_dc_free_resources(void) {
    void (*fr)(void *) = rb_dc_vram_free ? rb_dc_vram_free : (void (*)(void *))pvr_mem_free;
    for (uint32_t i = 0; s_textures && i < s_ntextures; i++) if (s_textures[i].ptr) fr(s_textures[i].ptr);
    for (uint32_t i = 0; s_pages && i < s_npages; i++) if (s_pages[i].ptr) fr(s_pages[i].ptr);
    free(s_textures); free(s_pages);
    free(hdr_op); free(hdr_pt); free(hdr_tr); free(hdr_add);
    free(hdr_lm); free(hdr_shade); free(hdr_fade); free(hdr_lm_add); free(hdr_tadd);
    s_textures = s_pages = NULL;
    hdr_op = hdr_pt = hdr_tr = hdr_add = hdr_lm = hdr_shade = hdr_fade = hdr_lm_add = hdr_tadd = NULL;
    s_ntextures = s_npages = s_tex_count = s_page_count = 0;
}

const r_backend_t g_rb_dc_hosted = {
    .init_resources = dc_init_resources,
    .load_dt_texture = dc_load_dt_texture,
    .finalize_resources = dc_finalize_resources,
    .begin_frame = dch_begin_frame,
    .set_camera = dc_set_camera,
    .begin_pass = dch_begin_pass,
    .end_pass = dch_end_pass,
    .end_frame = dch_end_frame,
    .draw_batch_cached = dc_draw_batch_cached,
    .draw_batch_mod = dc_draw_batch_mod,
    .draw_instance_part = dc_draw_instance_part,
    .draw_glows = dc_draw_glows,
    .draw_overlay = dc_draw_overlay,
};

const r_backend_t g_rb_dc = {
    .init_resources = dc_init_resources,
    .load_dt_texture = dc_load_dt_texture,
    .finalize_resources = dc_finalize_resources,
    .begin_frame = dc_begin_frame,
    .set_camera = dc_set_camera,
    .begin_pass = dc_begin_pass,
    .end_pass = dc_end_pass,
    .end_frame = dc_end_frame,
    .draw_batch_cached = dc_draw_batch_cached,
    .draw_batch_mod = dc_draw_batch_mod,
    .draw_instance_part = dc_draw_instance_part,
    .draw_glows = dc_draw_glows,
    .draw_overlay = dc_draw_overlay,
};
