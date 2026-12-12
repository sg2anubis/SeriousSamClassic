#include "rw_scene.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

animset_t *g_animsets;
uint32_t g_nanimsets;
mesh_t *g_meshes;
uint32_t g_nmeshes;
inst_t *g_insts;
uint32_t g_ninsts, g_ninsts_base, g_max_part_verts;
cluster_t *g_clusters;
uint32_t g_nclusters;
uint32_t g_ntextures, g_npages;

float g_sun_dir[3];
float g_start_pl[6], g_bg_pos[3];
float g_time;
float g_storm = 0.0f;
int g_detail = 1;
uint32_t g_frame_no;
uint32_t g_batches_culled, g_pvs_culled;

#ifdef PVS_OFF
int g_pvs_off = 1;
#else
int g_pvs_off = 0;
#endif

probe_t g_probe = { { 0x4250524e, 0x31565244 }, 0 };   /* "NRPBDRV1" */

/* hosted mode: another engine owns the frame and draws the moving parts */
const rw_view_t *g_rw_view;
int g_rw_hosted;

static const r_backend_t *s_rb;
static lvl_vertex_t *s_inst_scratch;

/* visibility sets */
static float pvs_ox, pvs_oz, pvs_col;
static uint32_t pvs_ncx, pvs_ncz, pvs_nwords;
static const uint16_t *pvs_colstart;
static const int16_t *pvs_slabs;
static const uint32_t *pvs_sets;

/* camera basis for frustum & back-face tests */
static float view_m[3][3];
static float view_t[3];
static float cull_eye[3];
static int cull_on;

/* batches drawn by opaque & punch-through passes for modulate passes */
typedef struct {
    const batch_t *b;
    int cache_at;
    short near, noclip;
    float d2;
} drawn_t;

#define MAX_DRAWN 6144
static drawn_t drawn[MAX_DRAWN];
static uint32_t ndrawn;

#define MAX_BG_DRAWN 64
static drawn_t bgdrawn[MAX_BG_DRAWN];
static uint32_t nbgdrawn;

static float ph_acc[8];
#define PH(i) do { uint64_t _n = plat_time_us(); ph_acc[i] += (_n - ph_t) / 1000.0f; ph_t = _n; } while (0)

void rw_init(const r_backend_t *backend) {
    s_rb = backend;
}

void rw_inst_sun(inst_t *in) {
    float s[3];
    for (int k = 0; k < 3; k++)
        s[k] = in->m[0 + k] * g_sun_dir[0] + in->m[3 + k] * g_sun_dir[1] + in->m[6 + k] * g_sun_dir[2];
    float l = sqrtf(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    for (int k = 0; k < 3; k++) in->sun[k] = l > 0.0f ? s[k] / l : 0.0f;
}

#define ALIGN_P(p, a, off) while (((uintptr_t)((p) - lvl_base) + (off)) & ((a) - 1)) (p)++

static const uint8_t *parse_clusters(const uint8_t *p, const uint8_t *lvl_base, uint32_t *total_out) {
    uint32_t total = 0;
    g_clusters = calloc(g_nclusters, sizeof(cluster_t));
    for (uint32_t c = 0; c < g_nclusters; c++) {
        cluster_t *cl = &g_clusters[c];
        memcpy(cl->lo, p, 12);
        memcpy(cl->hi, p + 12, 12);
        cl->layer = ((const uint32_t *)p)[6];
        for (int k = 0; k < 3; k++) cl->centre[k] = (cl->lo[k] + cl->hi[k]) * 0.5f;
        cl->radius = 0.5f * sqrtf((cl->hi[0] - cl->lo[0]) * (cl->hi[0] - cl->lo[0]) +
                                  (cl->hi[1] - cl->lo[1]) * (cl->hi[1] - cl->lo[1]) +
                                  (cl->hi[2] - cl->lo[2]) * (cl->hi[2] - cl->lo[2]));
        cl->nbatches = ((const uint32_t *)p)[7];
        p += 32;
        cl->batches = calloc(cl->nbatches, sizeof(batch_t));
        for (uint32_t b = 0; b < cl->nbatches; b++) {
            batch_t *bt = &cl->batches[b];
            memcpy(bt, p, 20);
            p += 20;
            memcpy(bt->cone, p, 16);
            memcpy(bt->sph, p + 16, 16);
            {
                float dd[2];
                memcpy(dd, p + 32, 8);
                bt->dd2[0] = dd[0] * dd[0];
                bt->dd2[1] = dd[1] * dd[1];
            }
            p += 40;
            bt->lengths = p;
            p += bt->nstrips;
            ALIGN_P(p, 4, 0);
            bt->verts = (const lvl_vertex_t *)p;
            p += bt->nverts * sizeof(lvl_vertex_t);
            bt->phase = total >> 4;
            total += bt->nverts;
        }
    }
    *total_out = total;
    return p;
}

static const uint8_t *parse_pvs(const uint8_t *p) {
    if (!memcmp(p, "PVS2", 4)) {
        memcpy(&pvs_ox, p + 4, 4);
        memcpy(&pvs_oz, p + 8, 4);
        memcpy(&pvs_col, p + 12, 4);
        pvs_ncx = ((const uint32_t *)(p + 16))[0];
        pvs_ncz = ((const uint32_t *)(p + 16))[1];
        uint32_t nslabs = ((const uint32_t *)(p + 16))[2];
        uint32_t nsets = ((const uint32_t *)(p + 16))[3];
        pvs_nwords = *(const uint32_t *)(p + 32);
        p += 36;
        pvs_colstart = (const uint16_t *)p;
        p += ((pvs_ncx * pvs_ncz + 1 + 1) & ~1u) * 2;
        pvs_slabs = (const int16_t *)p;
        p += ((nslabs * 3 + 1) & ~1u) * 2;
        pvs_sets = (const uint32_t *)p;
        p += nsets * pvs_nwords * 4;
        printf("pvs: %lux%lu columns, %lu slabs, %lu sets\n",
               (unsigned long)pvs_ncx, (unsigned long)pvs_ncz,
               (unsigned long)nslabs, (unsigned long)nsets);
    }
    return p;
}

int rw_load_level_data(const uint8_t *buf) {
    if (!buf || memcmp(buf, "DCL4", 4) != 0) return -1;
    const uint8_t *lvl_base = buf;
    const uint8_t *p = buf + 4;

    memcpy(g_start_pl, p, 24); p += 24;
    memcpy(g_bg_pos, p, 12); p += 12;
    g_ntextures = ((const uint32_t *)p)[0];
    g_npages = ((const uint32_t *)p)[1];
    g_nclusters = ((const uint32_t *)p)[2];
    p += 12;

    s_rb->init_resources(g_ntextures, g_npages);
    for (uint32_t i = 0; i < g_ntextures + g_npages; i++) {
        ALIGN_P(p, 32, 4);
        const uint8_t *next = NULL;
        s_rb->load_dt_texture(p, &next, i >= g_ntextures);
        p = next;
    }
    ALIGN_P(p, 32, 0);

    uint32_t total = 0;
    p = parse_clusters(p, lvl_base, &total);

    /* models */
    memcpy(g_sun_dir, p, 12); p += 12;
    g_nanimsets = *(const uint32_t *)p; p += 4;
    g_animsets = calloc(g_nanimsets + 1, sizeof(animset_t));
    for (uint32_t i = 0; i < g_nanimsets; i++) {
        animset_t *as = &g_animsets[i];
        as->nmv = ((const uint32_t *)p)[0];
        as->nfr = ((const uint32_t *)p)[1];
        memcpy(as->sc, p + 8, 12);
        memcpy(as->off, p + 20, 12);
        p += 32;
        memcpy(as->roles, p, 60); p += 60;
        as->fpos = (const int16_t *)p;
        p += as->nfr * as->nmv * 6;
        ALIGN_P(p, 4, 0);
        as->fnrm = (const int8_t *)p;
        p += as->nfr * as->nmv * 4;
    }

    g_nmeshes = *(const uint32_t *)p; p += 4;
    g_meshes = calloc(g_nmeshes, sizeof(mesh_t));
    uint32_t mtotal = 0;
    for (uint32_t i = 0; i < g_nmeshes; i++) {
        mesh_t *me = &g_meshes[i];
        me->tex = *(const int16_t *)p;
        uint16_t aset = *(const uint16_t *)(p + 2);
        memcpy(&me->radius, p + 4, 4);
        me->nparts = *(const uint32_t *)(p + 8);
        p += 12;
        me->as = aset ? &g_animsets[aset - 1] : NULL;
        me->parts = calloc(me->nparts, sizeof(mpart_t));
        for (uint32_t k = 0; k < me->nparts; k++) {
            mpart_t *pa = &me->parts[k];
            pa->blend = p[0];
            pa->flags = *(const uint16_t *)(p + 2);
            pa->nstrips = *(const uint32_t *)(p + 4);
            pa->nverts = *(const uint32_t *)(p + 8);
            p += 12;
            pa->lengths = p;
            p += pa->nstrips;
            ALIGN_P(p, 4, 0);
            pa->verts = (const mvert_t *)p;
            p += pa->nverts * sizeof(mvert_t);
            if (me->as) {
                pa->midx = (const uint16_t *)p;
                p += pa->nverts * 2;
                ALIGN_P(p, 4, 0);
            }
            if (pa->nverts > g_max_part_verts) g_max_part_verts = pa->nverts;
            mtotal += pa->nverts;
        }
    }

    g_ninsts = g_ninsts_base = *(const uint32_t *)p; p += 4;
    g_insts = calloc(g_ninsts + POOL_INSTS, sizeof(inst_t));
    for (uint32_t i = 0; i < g_ninsts; i++) {
        inst_t *in = &g_insts[i];
        in->near = ((const uint16_t *)p)[0];
        in->far = ((const uint16_t *)p)[1];
        in->tiny = ((const uint16_t *)p)[2];
        in->flags = ((const uint16_t *)p)[3];
        in->t0 = -(float)i * 0.37f;
        memcpy(in->m, p + 8, 36);
        memcpy(in->pos, p + 44, 12);
        memcpy(in->light, p + 56, 3);
        memcpy(&in->radius, p + 60, 4);
        p += 64;
        memcpy(&in->parent, p, 4);
        memcpy(in->cfu, p + 4, 6);
        in->kind = p[10];
        memcpy(in->rel_rot, p + 12, 36);
        memcpy(in->rel_pos, p + 48, 12);
        memcpy(in->cst, p + 60, 12);
        memcpy(in->pst, p + 72, 12);
        p += 84;
        rw_inst_sun(in);
    }

    p = game_load_data(p);
    for (uint32_t i = g_ninsts_base; i < g_ninsts_base + POOL_INSTS; i++) {
        g_insts[i].flags = INF_OFF;
        g_insts[i].parent = -1;
    }
    g_ninsts = g_ninsts_base + POOL_INSTS;

    p = parse_pvs(p);

    s_inst_scratch = malloc((g_max_part_verts + 1) * sizeof(lvl_vertex_t));
    {
        uint32_t na = 0;
        for (uint32_t i = 0; i < g_nmeshes; i++) na += g_meshes[i].as != NULL;
        printf("models: %lu meshes (%lu animated), %lu vertices, %lu instances\n",
               (unsigned long)g_nmeshes, (unsigned long)na,
               (unsigned long)mtotal, (unsigned long)g_ninsts);
    }
    s_rb->finalize_resources();
    printf("level: %lu textures, %lu lightmap pages, %lu clusters, %lu vertices\n",
           (unsigned long)g_ntextures, (unsigned long)g_npages,
           (unsigned long)g_nclusters, (unsigned long)total);
    return 0;
}

static void update_view_matrix(const camera_t *c, const float *origin) {
    if (g_rw_view) {
        for (int r = 0; r < 3; r++)
            for (int k = 0; k < 3; k++) view_m[r][k] = g_rw_view->rot[k][r];
        const float *o = origin ? origin : &c->x;
        for (int r = 0; r < 3; r++)
            view_t[r] = -(view_m[r][0] * o[0] + view_m[r][1] * o[1] + view_m[r][2] * o[2]);
        return;
    }
    float sh = sinf(c->h * F_PI / 180.0f), ch = cosf(c->h * F_PI / 180.0f);
    float sp = sinf(c->p * F_PI / 180.0f), cp = cosf(c->p * F_PI / 180.0f);
    float m[3][3] = { { ch, sp * sh, cp * sh }, { 0, cp, -sp }, { -sh, sp * ch, cp * ch } };
    for (int r = 0; r < 3; r++)
        for (int k = 0; k < 3; k++) view_m[r][k] = m[k][r];
    const float *o = origin ? origin : &c->x;
    for (int r = 0; r < 3; r++)
        view_t[r] = -(view_m[r][0] * o[0] + view_m[r][1] * o[1] + view_m[r][2] * o[2]);
}

static inline void to_view(const float *p, float *out) {
    out[0] = view_m[0][0] * p[0] + view_m[0][1] * p[1] + view_m[0][2] * p[2] + view_t[0];
    out[1] = view_m[1][0] * p[0] + view_m[1][1] * p[1] + view_m[1][2] * p[2] + view_t[1];
    out[2] = view_m[2][0] * p[0] + view_m[2][1] * p[1] + view_m[2][2] * p[2] + view_t[2];
}

static int cluster_visible(const cluster_t *cl) {
    float v[3];
    to_view(cl->centre, v);
    float d = -v[2], r = cl->radius;
    if (d < NEAR_D - r) return 0;
    ((cluster_t *)cl)->noclip = d - r > NEAR_D * 2.0f;
    if (v[0] - d > r * 1.41422f || -v[0] - d > r * 1.41422f) return 0;
    if (v[1] - d * 0.75f > r * 1.25f || -v[1] - d * 0.75f > r * 1.25f) return 0;
    return 1;
}

static inline int batch_backfacing(const batch_t *b) {
    if (b->cone[3] > 2.0f) return 0;
    float vx = cull_eye[0] - b->sph[0], vy = cull_eye[1] - b->sph[1], vz = cull_eye[2] - b->sph[2];
    float av = b->cone[0] * vx + b->cone[1] * vy + b->cone[2] * vz + b->sph[3];
    if (av >= 0.0f) return 0;
    float len2 = vx * vx + vy * vy + vz * vz;
    float kk = b->cone[3];
    return av * av > kk * kk * len2;
}

static void submit_world_batch(const batch_t *b, int remember, int cur_near, int cur_noclip, float cur_d2) {
    if (cull_on && batch_backfacing(b)) {
        g_batches_culled++;
        return;
    }
    int slot = s_rb->draw_batch_cached(b, remember, cur_near, cur_noclip, cur_d2);
    if (slot < 0) return;

    if (remember == 2 && nbgdrawn < MAX_BG_DRAWN) {
        bgdrawn[nbgdrawn].b = b;
        bgdrawn[nbgdrawn].cache_at = slot;
        bgdrawn[nbgdrawn].near = 1;
        bgdrawn[nbgdrawn].noclip = (short)cur_noclip;
        nbgdrawn++;
    } else if (remember == 1 && ndrawn < MAX_DRAWN) {
        drawn[ndrawn].b = b;
        drawn[ndrawn].cache_at = slot;
        drawn[ndrawn].near = (short)cur_near;
        drawn[ndrawn].noclip = (short)cur_noclip;
        drawn[ndrawn].d2 = cur_d2;
        ndrawn++;
    }
}

static inline void anim_pose(const mesh_t *me, uint32_t inst, animpose_t *ap) {
    const animset_t *as = me->as;
    const inst_t *in = &g_insts[inst];
    const arole_t *r = &as->roles[in->role];
    float f = (g_time - in->t0) / r->secs;
    if (f < 0.0f) f = 0.0f;
    uint32_t fi = (uint32_t)f, f0, f1;
    ap->t = f - (float)fi;
    if (r->loop) {
        f0 = fi % r->count;
        f1 = (f0 + 1) % r->count;
    } else if (fi + 1 >= r->count) {
        f0 = f1 = r->count - 1;
        ap->t = 0.0f;
    } else {
        f0 = fi;
        f1 = fi + 1;
    }
    f0 += r->first;
    f1 += r->first;
    ap->a = as->fpos + f0 * as->nmv * 3;
    ap->na = as->fnrm + (ap->t < 0.5f ? f0 : f1) * as->nmv * 4;
    ap->b = as->fpos + f1 * as->nmv * 3;
    ap->as = as;
}

static inline void anim_vertex(const animpose_t *ap, uint32_t mv, float *x, float *y, float *z) {
    const int16_t *a = ap->a + mv * 3, *b = ap->b + mv * 3;
    const animset_t *as = ap->as;
    float t = ap->t;
    *x = ((float)a[0] + (float)(b[0] - a[0]) * t) * as->sc[0] + as->off[0];
    *y = ((float)a[1] + (float)(b[1] - a[1]) * t) * as->sc[1] + as->off[1];
    *z = ((float)a[2] + (float)(b[2] - a[2]) * t) * as->sc[2] + as->off[2];
}

static void update_attachment(uint32_t i) {
    inst_t *in = &g_insts[i];
    const inst_t *pa = &g_insts[in->parent];
    const mesh_t *me = pa->draw ? pa->draw : &g_meshes[pa->near];
    if (!me->as) return;

    animpose_t ap;
    anim_pose(me, in->parent, &ap);
    float o[3], fr[3], up[3];
    anim_vertex(&ap, in->cfu[0], &o[0], &o[1], &o[2]);
    anim_vertex(&ap, in->cfu[1], &fr[0], &fr[1], &fr[2]);
    anim_vertex(&ap, in->cfu[2], &up[0], &up[1], &up[2]);
    for (int k = 0; k < 3; k++) {
        o[k] *= in->pst[k];
        fr[k] *= in->pst[k];
        up[k] *= in->pst[k];
    }
    float vy[3] = { up[0] - o[0], up[1] - o[1], up[2] - o[2] };
    float vz[3] = { o[0] - fr[0], o[1] - fr[1], o[2] - fr[2] };
    float vx[3] = { vy[1] * vz[2] - vy[2] * vz[1], vy[2] * vz[0] - vy[0] * vz[2], vy[0] * vz[1] - vy[1] * vz[0] };
    vy[0] = vz[1] * vx[2] - vz[2] * vx[1];
    vy[1] = vz[2] * vx[0] - vz[0] * vx[2];
    vy[2] = vz[0] * vx[1] - vz[1] * vx[0];
    rw_normalize3(vx);
    rw_normalize3(vy);
    rw_normalize3(vz);

    float A[9] = { vx[0], vy[0], vz[0], vx[1], vy[1], vz[1], vx[2], vy[2], vz[2] };
    float R[9];
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) R[r * 3 + c] = pa->m[r * 3 + c] / in->pst[c];

    float RA[9], RAR[9];
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            RA[r * 3 + c] = R[r * 3 + 0] * A[0 + c] + R[r * 3 + 1] * A[3 + c] + R[r * 3 + 2] * A[6 + c];
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            RAR[r * 3 + c] = RA[r * 3 + 0] * in->rel_rot[0 + c] + RA[r * 3 + 1] * in->rel_rot[3 + c] +
                             RA[r * 3 + 2] * in->rel_rot[6 + c];
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) in->m[r * 3 + c] = RAR[r * 3 + c] * in->cst[c];

    float lp[3];
    for (int k = 0; k < 3; k++)
        lp[k] = o[k] + A[k * 3 + 0] * in->rel_pos[0] + A[k * 3 + 1] * in->rel_pos[1] + A[k * 3 + 2] * in->rel_pos[2];
    for (int k = 0; k < 3; k++)
        in->pos[k] = pa->pos[k] + R[k * 3 + 0] * lp[0] + R[k * 3 + 1] * lp[1] + R[k * 3 + 2] * lp[2];
    rw_inst_sun(in);
}

static const uint32_t *pvs_lookup(const camera_t *cam) {
    if (!pvs_sets || g_pvs_off) return NULL;
    int cx = (int)((cam->x - pvs_ox) / pvs_col), cz = (int)((cam->z - pvs_oz) / pvs_col);
    if (cam->x < pvs_ox || cam->z < pvs_oz || cx >= (int)pvs_ncx || cz >= (int)pvs_ncz) return NULL;
    uint32_t c = cz * pvs_ncx + cx;
    int y4 = (int)(cam->y * 4.0f);
    for (uint32_t s = pvs_colstart[c]; s < pvs_colstart[c + 1]; s++) {
        const int16_t *sl = pvs_slabs + s * 3;
        if (y4 >= sl[0] && y4 <= sl[1]) return pvs_sets + (uint16_t)sl[2] * pvs_nwords;
    }
    return NULL;
}

static void instances_visibility(const camera_t *cam) {
    const uint32_t *pvs = pvs_lookup(cam);
    for (uint32_t i = 0; i < g_ninsts; i++) {
        inst_t *in = &g_insts[i];
        in->draw = NULL;
        if (in->flags & (INF_HIDDEN | INF_OFF)) continue;
        if (pvs && !(in->flags & INF_DYN)) {
            uint32_t b = g_nclusters + i;
            if (!(pvs[b >> 5] & (1u << (b & 31)))) {
                g_pvs_culled++;
                continue;
            }
        }
        if (in->parent >= 0) {
            const inst_t *pa = &g_insts[in->parent];
            if (in->kind == 2) {
                if (pa->flags & INF_DYN) game_update_rigid_attachment(i);
            } else {
                if (!pa->draw) continue;
                update_attachment(i);
            }
        }
        float dx = in->pos[0] - cam->x, dy = in->pos[1] - cam->y, dz = in->pos[2] - cam->z;
        float d2 = dx * dx + dy * dy + dz * dz;
        float rr = in->radius * FOCAL;
        if (rr * rr < INST_MIN_PX * INST_MIN_PX * d2) continue;

        cluster_t probe;
        memcpy(probe.centre, in->pos, 12);
        probe.radius = in->radius;
        if (!cluster_visible(&probe)) continue;

        in->noclip = probe.noclip;
        in->draw = &g_meshes[rr * rr > INST_NEAR_PX * INST_NEAR_PX * d2 ? in->near :
                             rr * rr > INST_FAR_PX * INST_FAR_PX * d2 ? in->far : in->tiny];
    }
}

static void draw_instances(int lo, int hi) {
    for (uint32_t i = 0; i < g_ninsts; i++) {
        const inst_t *in = &g_insts[i];
        const mesh_t *me = in->draw;
        if (!me || me->tex < 0) continue;

        for (uint32_t k = 0; k < me->nparts; k++) {
            const mpart_t *pa = &me->parts[k];
            if (pa->blend < lo || pa->blend > hi) continue;

            animpose_t ap;
            const animpose_t *pap = NULL;
            if (me->as && pa->midx) {
                anim_pose(me, i, &ap);
                pap = &ap;
            }
            s_rb->draw_instance_part(in, i, me, pa, pap, in->noclip, g_frame_no, s_inst_scratch);
        }
    }
}

static void draw_translucent(int background) {
    for (uint32_t c = 0; c < g_nclusters; c++) {
        cluster_t *cl = &g_clusters[c];
        if ((background ? cl->layer != 1 : cl->layer == 1) || !cl->visible) continue;
        cull_on = !background;
        for (uint32_t b = 0; b < cl->nbatches; b++) {
            batch_t *bt = &cl->batches[b];
            if (bt->blend >= BLEND_BLEND)
                submit_world_batch(bt, 0, cl->near, cl->noclip, cl->d2);
        }
    }
}

static uint64_t ph_t, fr_t0;
static uint32_t fr_shade_argb;

/* hosted: the engine sector of each cluster (0xffff: not a world cluster),
   and the sectors the host drew this frame; with them, world clusters
   follow the host's own sector visibility instead of the PVS */
static uint16_t *hosted_cl_sec, *hosted_sec_polys;
static uint32_t hosted_nsec;
static uint8_t *hosted_marks;
static int hosted_use_sec;

static void frame_prepare(const camera_t *cam) {
    g_probe.verts_sent = g_probe.strips_sent = g_probe.clusters_drawn = 0;
    cull_eye[0] = cam->x; cull_eye[1] = cam->y; cull_eye[2] = cam->z;
    cull_on = 0;
    g_batches_culled = 0;
    ndrawn = 0;
    nbgdrawn = 0;

    fr_shade_argb = 0xffffffff;
    {
        uint32_t frame_no = ++g_frame_no;
        float shade = (64.0f + 191.0f * (1.0f - g_storm)) / 255.0f;
        if (g_storm > 0.5f) {
            uint32_t ph = (frame_no + 150) % 300;
            if (ph < 24) shade += 0.6f * (1.0f - ph / 24.0f) * ((ph / 3) & 1 ? 0.5f : 1.0f);
        }
        uint32_t g = shade >= 1.0f ? 255 : (uint32_t)(shade * 255.0f);
        fr_shade_argb = 0xff000000 | (g << 16) | (g << 8) | g;
    }
    if (g_rw_view && g_rw_view->shade_argb) {   /* hosted: the host's storm */
        g_storm = g_rw_view->storm;
        fr_shade_argb = g_rw_view->shade_argb;
    }
}

static void frame_visibility(const camera_t *cam) {
    /* visibility: background around its viewer, world around the camera */
    update_view_matrix(cam, g_bg_pos);
    for (uint32_t c = 0; c < g_nclusters; c++)
        if (g_clusters[c].layer == 1)
            g_clusters[c].visible = !(g_rw_view && g_rw_view->no_background) && cluster_visible(&g_clusters[c]);

    update_view_matrix(cam, NULL);
    const uint32_t *pvs = pvs_lookup(cam);
    g_pvs_culled = 0;
    for (uint32_t c = 0; c < g_nclusters; c++) {
        cluster_t *cl = &g_clusters[c];
        if (cl->layer == 1) continue;
        if (g_rw_hosted && cl->layer >= LAYER_PROP_NEAR) {
            cl->visible = 0;      /* props & movers: the host draws them */
            continue;
        }
        if (hosted_use_sec && hosted_cl_sec[c] != 0xffff) {
            if (!hosted_marks[hosted_cl_sec[c]]) {
                cl->visible = 0;  /* the host saw nothing of its sector */
                g_pvs_culled++;
                continue;
            }
        } else
        if (pvs && cl->layer < 16 && !(pvs[c >> 5] & (1u << (c & 31)))) {
            cl->visible = 0;
            g_pvs_culled++;
            continue;
        }
        cl->visible = cluster_visible(cl);
        if (!cl->visible) continue;

        float dx = 0.0f, dy = 0.0f, dz = 0.0f;
        if (cam->x < cl->lo[0]) dx = cl->lo[0] - cam->x; else if (cam->x > cl->hi[0]) dx = cam->x - cl->hi[0];
        if (cam->y < cl->lo[1]) dy = cl->lo[1] - cam->y; else if (cam->y > cl->hi[1]) dy = cam->y - cl->hi[1];
        if (cam->z < cl->lo[2]) dz = cl->lo[2] - cam->z; else if (cam->z > cl->hi[2]) dz = cam->z - cl->hi[2];
        float d2 = dx * dx + dy * dy + dz * dz;
        cl->near = d2 < DETAIL_DIST * DETAIL_DIST;
        cl->d2 = d2;
        if (cl->visible && cl->layer >= LAYER_PROP_NEAR && cl->layer <= LAYER_PROP_FAR) {
            if (cl->layer == LAYER_PROP_NEAR) cl->visible = d2 < PROP_LOD_DIST * PROP_LOD_DIST;
            else cl->visible = d2 >= PROP_LOD_DIST * PROP_LOD_DIST && d2 < PROP_FAR_DIST * PROP_FAR_DIST;
        }
    }

    if (hosted_use_sec) memset(hosted_marks, 0, hosted_nsec);
    instances_visibility(cam);
    PH(0);
}

static void pass_opaque(const camera_t *cam) {
    /* opaque list: background first, then the world */
    s_rb->begin_pass(RB_PASS_OPAQUE);
    for (int layer = 1; layer >= 0; layer--) {
        s_rb->set_camera(cam, layer ? g_bg_pos : NULL, layer ? BG_DEPTH_SCALE : 1.0f);
        cull_on = !layer;
        for (uint32_t c = 0; c < g_nclusters; c++) {
            cluster_t *cl = &g_clusters[c];
            if ((layer ? cl->layer != 1 : cl->layer == 1) || !cl->visible) continue;
            g_probe.clusters_drawn++;
            for (uint32_t b = 0; b < cl->nbatches; b++) {
                if (cl->batches[b].blend == BLEND_OPAQUE)
                    submit_world_batch(&cl->batches[b], layer ? (cl->batches[b].d1 >= 0 ? 2 : 0) : 1,
                                       cl->near, cl->noclip, cl->d2);
            }
        }
    }
    cull_on = 0;
    draw_instances(BLEND_OPAQUE, BLEND_OPAQUE);
    s_rb->end_pass();
    PH(1);
}

static void pass_punch(const camera_t *cam) {
    /* punch-through list (world only) */
    s_rb->begin_pass(RB_PASS_PUNCHTHRU);
    s_rb->set_camera(cam, NULL, 1.0f);
    cull_on = 1;
    for (uint32_t c = 0; c < g_nclusters; c++) {
        cluster_t *cl = &g_clusters[c];
        if (cl->layer == 1 || !cl->visible) continue;
        for (uint32_t b = 0; b < cl->nbatches; b++) {
            if (cl->batches[b].blend == BLEND_ALPHATEST)
                submit_world_batch(&cl->batches[b], 1, cl->near, cl->noclip, cl->d2);
        }
    }
    cull_on = 0;
    draw_instances(BLEND_ALPHATEST, BLEND_ALPHATEST);
    s_rb->end_pass();
    PH(2);
}

static void pass_translucent(const camera_t *cam, int show_hud, const shot_t *shots, const rw_hud_state_t *hud) {
    /* translucent list: background extra passes, world modulate passes, then translucent geometry */
    s_rb->begin_pass(RB_PASS_TRANSLUCENT);
    s_rb->set_camera(cam, g_bg_pos, BG_DEPTH_SCALE);
    for (uint32_t i = 0; i < nbgdrawn; i++) {
        const batch_t *b = bgdrawn[i].b;
        if (b->flags & FL_D1_FADE) {
            if (g_storm > 0.0f)
                s_rb->draw_batch_mod(b, bgdrawn[i].cache_at, RB_MOD_FADE, b->d1, UV_D1,
                                     ((uint32_t)(g_storm * 255.0f) << 24) | 0xffffff, bgdrawn[i].noclip);
        } else if (g_detail && b->d1 >= 0) {
            s_rb->draw_batch_mod(b, bgdrawn[i].cache_at, (b->flags & FL_D1_ADD) ? RB_MOD_ADD : RB_MOD_SHADE,
                                 b->d1, UV_D1, 0xffffffff, bgdrawn[i].noclip);
        }
        /* layer 2 (a space sky's "Add" frame over its masked stars) */
        if (g_detail && b->d2 >= 0)
            s_rb->draw_batch_mod(b, bgdrawn[i].cache_at, (b->flags & FL_D2_ADD) ? RB_MOD_ADD : RB_MOD_SHADE,
                                 b->d2, UV_D2, 0xffffffff, bgdrawn[i].noclip);
    }
    draw_translucent(1);

    s_rb->set_camera(cam, NULL, 1.0f);
    if (g_storm > 0.0f) {
        uint32_t fade = ((uint32_t)(g_storm * 255.0f) << 24) | 0xffffff;
        for (uint32_t i = 0; i < ndrawn; i++) {
            const batch_t *b = drawn[i].b;
            if (b->d1 >= 0 && (b->flags & FL_D1_FADE))
                s_rb->draw_batch_mod(b, drawn[i].cache_at, RB_MOD_FADE, b->d1, UV_D1, fade, drawn[i].noclip);
        }
    }
    for (uint32_t i = 0; i < ndrawn; i++) {
        const batch_t *b = drawn[i].b;
        if (b->page < 0) continue;
        if (b->flags & FL_LM_ADD)
            s_rb->draw_batch_mod(b, drawn[i].cache_at, RB_MOD_LIGHTMAP_ADD, b->page, UV_LM, 0xffffffff, drawn[i].noclip);
        else
            s_rb->draw_batch_mod(b, drawn[i].cache_at, RB_MOD_LIGHTMAP, b->page, UV_LM,
                                 (b->flags & FL_LM_STORM) ? fr_shade_argb : 0xffffffff, drawn[i].noclip);
    }
    PH(3);

    if (g_detail) {
        for (uint32_t i = 0; i < ndrawn; i++) {
            const batch_t *b = drawn[i].b;
            /* shade layers are near-only detail; "Add" layers show at every distance */
            if (b->d1 >= 0 && !(b->flags & FL_D1_FADE)
             && (drawn[i].d2 < b->dd2[0] || (b->flags & (FL_D1_STORM | FL_D1_ADD))))
                s_rb->draw_batch_mod(b, drawn[i].cache_at, (b->flags & FL_D1_ADD) ? RB_MOD_ADD : RB_MOD_SHADE,
                                     b->d1, UV_D1,
                                     (b->flags & FL_D1_STORM) ? fr_shade_argb : 0xffffffff, drawn[i].noclip);
        }
        for (uint32_t i = 0; i < ndrawn; i++) {
            const batch_t *b = drawn[i].b;
            if (b->d2 >= 0 && (drawn[i].d2 < b->dd2[1] || (b->flags & (FL_D2_STORM | FL_D2_ADD))))
                s_rb->draw_batch_mod(b, drawn[i].cache_at, (b->flags & FL_D2_ADD) ? RB_MOD_ADD : RB_MOD_SHADE,
                                     b->d2, UV_D2,
                                     (b->flags & FL_D2_STORM) ? fr_shade_argb : 0xffffffff, drawn[i].noclip);
        }
    }
    PH(4);

    draw_translucent(0);
    cull_on = 0;
    draw_instances(BLEND_BLEND, BLEND_ADD);
    if (show_hud && hud) {
        if (shots) s_rb->draw_glows(shots, MAX_SHOTS, hud, 1.0f);
        s_rb->draw_overlay(hud);
    }
    s_rb->end_pass();
}

void rw_draw_frame(const camera_t *cam, int show_hud, const shot_t *shots, const rw_hud_state_t *hud) {
    frame_prepare(cam);
    /* begin_frame waits for the previous frame: not part of this frame's CPU time */
    s_rb->begin_frame();
    fr_t0 = plat_time_us();
    game_sync_geometry();
    ph_t = fr_t0;
    frame_visibility(cam);
    pass_opaque(cam);
    pass_punch(cam);
    pass_translucent(cam, show_hud, shots, hud);
    s_rb->end_frame();
    PH(5);

    g_probe.cpu_ms = (plat_time_us() - fr_t0) / 1000.0f;
    g_probe.frame++;
}

/* ---- hosted mode ----
   The host engine owns the PVR scene and calls rw_hosted_pass() while each of
   its lists is open: 0 opaque, 1 punch-through, 2 translucent (before its own
   translucent polygons, so the modulate passes only darken the world). */
static camera_t hosted_cam;
static rw_view_t hosted_view;
static int hosted_state;
static uint8_t *hosted_buf;

void rw_hosted_frame(const camera_t *cam, const rw_view_t *view) {
    if (!g_rw_hosted) return;
    hosted_cam = *cam;
    hosted_view = *view;
    hosted_state = 1;
}

void rw_hosted_pass(int pass) {
    if (!g_rw_hosted || hosted_state != pass + 1) return;
    const camera_t *cam = &hosted_cam;
    g_rw_view = &hosted_view;
    if (pass == 0) {
        frame_prepare(cam);
        s_rb->begin_frame();
        fr_t0 = ph_t = plat_time_us();
        frame_visibility(cam);
        pass_opaque(cam);
    } else if (pass == 1) {
        pass_punch(cam);
    } else {
        pass_translucent(cam, 0, NULL, NULL);
        s_rb->end_frame();
        g_probe.cpu_ms = (plat_time_us() - fr_t0) / 1000.0f;
        g_probe.frame++;
    }
    hosted_state = pass == 2 ? 0 : pass + 2;
    g_rw_view = NULL;
}

int rw_hosted_load(rw_read_fn rd, void *ctx) {
    uint8_t hdr[56], pad[32];
    if (rd(hdr, sizeof hdr, ctx) != sizeof hdr || memcmp(hdr, "DCH1", 4) != 0) return -1;
    uint32_t cnt[4];
    memcpy(g_start_pl, hdr + 4, 24);
    memcpy(g_bg_pos, hdr + 28, 12);
    memcpy(cnt, hdr + 40, 16);
    g_ntextures = cnt[0];
    g_npages = cnt[1];
    g_nclusters = cnt[2];
    size_t off = sizeof hdr, cap = 0;
    uint8_t *scratch = NULL;

    s_rb->init_resources(g_ntextures, g_npages);
    for (uint32_t i = 0; i < g_ntextures + g_npages; i++) {
        size_t n = (32 - ((off + 4) & 31)) & 31;
        uint32_t word;
        if (rd(pad, n, ctx) != n || rd(&word, 4, ctx) != 4) goto fail;
        off += n + 4;
        uint32_t size = word & 0x3fffffff;
        if (size + 32 > cap) {
            free(scratch);
            cap = (size + 32 + 4095) & ~(size_t)4095;
            scratch = aligned_alloc(32, cap);
            if (!scratch) goto fail;
        }
        /* blob data 32-byte aligned, as in a .dcl */
        memcpy(scratch + 28, &word, 4);
        if (rd(scratch + 32, size, ctx) != size) goto fail;
        off += size;
        s_rb->load_dt_texture(scratch + 28, NULL, i >= g_ntextures);
    }
    free(scratch);
    scratch = NULL;
    {
        size_t n = (32 - (off & 31)) & 31;
        if (rd(pad, n, ctx) != n) goto fail;
        off += n;
    }
    hosted_buf = malloc(cnt[3]);
    if (!hosted_buf || rd(hosted_buf, cnt[3], ctx) != cnt[3]) goto fail;
    off += cnt[3];
    uint32_t total = 0;
    const uint8_t *p = parse_clusters(hosted_buf, hosted_buf, &total);
    parse_pvs(p);
    {
        /* optional SEC1 block: sector count, cluster count, polygons per
           sector, each cluster's sector */
        size_t n = (4 - (off & 3)) & 3;
        uint32_t sh[3];
        if (rd(pad, n, ctx) == n && rd(sh, 12, ctx) == 12 && !memcmp(sh, "SEC1", 4) && sh[2] == g_nclusters) {
            hosted_nsec = sh[1];
            hosted_sec_polys = malloc(hosted_nsec * 2 + 2);
            hosted_cl_sec = malloc(g_nclusters * 2 + 2);
            hosted_marks = calloc(hosted_nsec + 1, 1);
            if (!hosted_sec_polys || !hosted_cl_sec || !hosted_marks ||
                rd(hosted_sec_polys, hosted_nsec * 2, ctx) != hosted_nsec * 2 ||
                rd(hosted_cl_sec, g_nclusters * 2, ctx) != g_nclusters * 2) {
                free(hosted_sec_polys); free(hosted_cl_sec); free(hosted_marks);
                hosted_sec_polys = hosted_cl_sec = NULL;
                hosted_marks = NULL;
                hosted_nsec = 0;
            }
        }
    }
    g_ninsts = g_ninsts_base = 0;
    s_rb->finalize_resources();
    g_rw_hosted = 1;
    printf("hosted level: %lu textures, %lu lightmap pages, %lu clusters, %lu vertices, %lu bytes\n",
           (unsigned long)g_ntextures, (unsigned long)g_npages,
           (unsigned long)g_nclusters, (unsigned long)total, (unsigned long)cnt[3]);
    return 0;
fail:
    free(scratch);
    rw_hosted_unload();
    return -1;
}

void rw_hosted_unload(void) {
    for (uint32_t c = 0; g_clusters && c < g_nclusters; c++) free(g_clusters[c].batches);
    free(g_clusters);
    g_clusters = NULL;
    g_nclusters = 0;
    free(hosted_buf);
    hosted_buf = NULL;
    pvs_sets = NULL;
    g_rw_hosted = 0;
    hosted_state = 0;
    free(hosted_sec_polys); free(hosted_cl_sec); free(hosted_marks);
    hosted_sec_polys = hosted_cl_sec = NULL;
    hosted_marks = NULL;
    hosted_nsec = 0;
    hosted_use_sec = 0;
}

uint32_t rw_hosted_sectors(const uint16_t **polys) {
    if (polys) *polys = hosted_sec_polys;
    return hosted_nsec;
}

uint8_t *rw_hosted_sector_marks(int use) {
    hosted_use_sec = use && hosted_nsec;
    return hosted_use_sec ? hosted_marks : NULL;
}

void rw_get_phase_times(float out_phases[6]) {
    for (int i = 0; i < 6; i++) out_phases[i] = ph_acc[i];
}

void rw_reset_phase_times(void) {
    memset(ph_acc, 0, sizeof(ph_acc));
}
