#ifndef RW_SCENE_H
#define RW_SCENE_H

#include "rw_types.h"
#include "r_backend.h"

/* Shared world/scene state */
extern animset_t *g_animsets;
extern uint32_t g_nanimsets;
extern mesh_t *g_meshes;
extern uint32_t g_nmeshes;
extern inst_t *g_insts;
extern uint32_t g_ninsts, g_ninsts_base, g_max_part_verts;
extern cluster_t *g_clusters;
extern uint32_t g_nclusters;
extern uint32_t g_ntextures, g_npages;

extern float g_sun_dir[3];
extern float g_start_pl[6], g_bg_pos[3];
extern float g_time;
extern float g_storm;
extern int g_detail;
extern uint32_t g_frame_no;
extern uint32_t g_batches_culled, g_pvs_culled;
extern int g_pvs_off;
extern probe_t g_probe;
extern const rw_view_t *g_rw_view;
extern int g_rw_hosted;

/* Core renderer API */
void rw_init(const r_backend_t *backend);
int  rw_load_level_data(const uint8_t *buf);
void rw_inst_sun(inst_t *in);
void rw_draw_frame(const camera_t *cam, int show_hud, const shot_t *shots, const rw_hud_state_t *hud);
void rw_get_phase_times(float out_phases[6]);
void rw_reset_phase_times(void);

/* Hosted mode: draw only the static world inside another engine's frame */
typedef size_t (*rw_read_fn)(void *dst, size_t n, void *ctx);
int  rw_hosted_load(rw_read_fn rd, void *ctx);      /* a "DCH1" file */
void rw_hosted_unload(void);
void rw_hosted_frame(const camera_t *cam, const rw_view_t *view);
void rw_hosted_pass(int pass);                      /* 0 OP, 1 PT, 2 TR */
/* the file's engine sectors (0 if it has none) and polygons per sector */
uint32_t rw_hosted_sectors(const uint16_t **polys);
/* use = 1: world clusters follow the sectors the host marks (1 each) in
   the returned array every frame, cleared after each frame; use = 0: PVS */
uint8_t *rw_hosted_sector_marks(int use);

/* Hooks implemented by game module */
const uint8_t *game_load_data(const uint8_t *p);
void game_sync_geometry(void);
void game_update_rigid_attachment(uint32_t inst_idx);

/* Platform timing hook */
uint64_t plat_time_us(void);

#endif /* RW_SCENE_H */
