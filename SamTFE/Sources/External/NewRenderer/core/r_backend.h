#ifndef R_BACKEND_H
#define R_BACKEND_H

#include "rw_types.h"

typedef uint32_t rb_tex_t;

typedef enum {
    RB_PASS_OPAQUE = 0,
    RB_PASS_PUNCHTHRU,
    RB_PASS_TRANSLUCENT
} rb_pass_t;

typedef enum {
    RB_MOD_LIGHTMAP = 0,
    RB_MOD_LIGHTMAP_ADD,
    RB_MOD_SHADE,
    RB_MOD_FADE,
    RB_MOD_ADD          /* texture added on top (texture blending "Add") */
} rb_mod_mode_t;

typedef struct {
    /* Texture / resource management */
    void (*init_resources)(uint32_t ntextures, uint32_t npages);
    rb_tex_t (*load_dt_texture)(const uint8_t *p, const uint8_t **out_next, int is_page);
    void (*finalize_resources)(void);

    /* Frame lifecycle */
    void (*begin_frame)(void);
    void (*set_camera)(const camera_t *cam, const float *origin, float depth_scale);
    void (*begin_pass)(rb_pass_t pass);
    void (*end_pass)(void);
    void (*end_frame)(void);

    /* Cached world batches: first pass caches transformed positions, modulate passes reuse them */
    int  (*draw_batch_cached)(const batch_t *b, int remember, int cur_near, int cur_noclip, float cur_d2);
    void (*draw_batch_mod)(const batch_t *b, uint32_t cache_at, rb_mod_mode_t mode,
                           int tex_idx, int uv_offset, uint32_t argb, int noclip);

    /* Dynamic / uncached geometry (models, glows, HUD overlay) */
    void (*draw_instance_part)(const inst_t *in, uint32_t inst_idx, const mesh_t *me,
                               const mpart_t *pa, const animpose_t *ap,
                               int noclip, uint32_t frame_no, lvl_vertex_t *scratch);
    void (*draw_glows)(const shot_t *shots, int max_shots, const rw_hud_state_t *hud, float depth_scale);
    void (*draw_overlay)(const rw_hud_state_t *hud);
} r_backend_t;

#endif /* R_BACKEND_H */
