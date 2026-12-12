#ifndef RW_TYPES_H
#define RW_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <math.h>

#ifndef F_PI
#ifdef M_PI
#define F_PI ((float)M_PI)
#else
#define F_PI 3.14159265358979323846f
#endif
#endif

#define SCREEN_W 640
#define SCREEN_H 480
#define NEAR_D 0.25f
#define FOCAL 320.0f            /* 90 degree horizontal field of view */
/* keeps the background behind the world: 2^-24, the scale the hosting
   engine gives its own background pass (Gfx_wrapper_OpenGL.cpp), so its
   background models and these background brushes sort by true distance */
#define BG_DEPTH_SCALE (1.0f / 16777216.0f)

enum { BLEND_OPAQUE, BLEND_ALPHATEST, BLEND_BLEND, BLEND_ADD };
enum { LAYER_WORLD, LAYER_BACKGROUND, LAYER_PROP_NEAR, LAYER_PROP_FAR };
#define PROP_LOD_DIST 30.0f
#define PROP_FAR_DIST 100.0f
#define DETAIL_DIST 64.0f       /* fine shade layers only this close */

/* batch flags from the converter */
#define FL_D1_STORM    1        /* shade layer 1/2 is "Stormy sky shade" */
#define FL_D2_STORM    2
#define FL_LM_STORM    4        /* lightmap darkened by the storm */
#define FL_LM_ADD      8        /* lightmap added, not multiplied */
#define FL_D1_FADE     16       /* layer 1 = stormy base texture, faded in */
#define FL_STORM_ALPHA 32       /* translucent polygon shown by the storm */
#define FL_TWOSIDED    64
#define FL_FLIPBOOK    128      /* FIRE_FRAMES frames side by side in the texture */
#define FL_UNLIT       256
#define FL_D1_ADD      512      /* layer 1/2 is added ("Add"), not a shade layer */
#define FL_D2_ADD      1024
#define FIRE_FRAMES    4

typedef struct {
    float x, y, z, u, v, lu, lv;
    uint32_t argb;
    float d1u, d1v, d2u, d2v;   /* shade (detail) layer coordinates */
} lvl_vertex_t;

/* UV sets a pass can use, as float offsets into lvl_vertex_t */
enum { UV_TEX = 3, UV_LM = 5, UV_D1 = 8, UV_D2 = 10 };

typedef struct {
    uint8_t layer, blend;
    int16_t tex, page, d1, d2;
    uint16_t flags;             /* bit 0/1: shade layer 1/2 drawn at every distance */
    uint32_t nstrips, nverts;
    const uint8_t *lengths;
    const lvl_vertex_t *verts;
    float cone[4];              /* normal axis and slack: all normals within k of it */
    float sph[4];               /* bounding sphere of the batch */
    float dd2[2];               /* squared distance where shade layer 1/2 stops */
    uint32_t phase;             /* flipbook phase */
} batch_t;

/* ------------------------------------------------------------ models */
typedef struct { float x, y, z, u, v; int8_t nx, ny, nz, pad; } mvert_t;
typedef struct {
    uint8_t blend, pad;
    uint16_t flags;
    uint32_t nstrips, nverts;
    const uint8_t *lengths;
    const mvert_t *verts;
    const uint16_t *midx;       /* animated meshes: model vertex of each vertex */
} mpart_t;

enum { ROLE_IDLE, ROLE_WALK, ROLE_RUN, ROLE_ATTACK, ROLE_DEATH };
typedef struct { uint16_t first, count; float secs; uint32_t loop; } arole_t;
typedef struct {
    uint32_t nmv, nfr;          /* model vertices per frame, frames */
    float sc[3], off[3];
    arole_t roles[5];
    const int16_t *fpos;        /* nfr x nmv x 3, position = v * sc + off */
    const int8_t *fnrm;         /* nfr x nmv x 4, normal x 127 */
} animset_t;

typedef struct {
    int16_t tex;
    float radius;
    uint32_t nparts;
    mpart_t *parts;
    const animset_t *as;        /* vertex animation, or NULL */
    uint32_t nmv;
} mesh_t;

typedef struct {
    uint16_t near, far, tiny, flags; /* INF_* */
    float m[9], pos[3];
    uint8_t light[3];
    float radius;
    const mesh_t *draw;         /* this frame: mesh to draw, or NULL */
    int noclip;
    float sun[3];               /* sun direction in model space */
    /* attachment of an animated parent: re-placed every frame */
    int32_t parent;
    uint16_t cfu[3];            /* parent's centre, front and up vertices */
    float rel_rot[9], rel_pos[3], cst[3], pst[3];
    uint8_t kind;               /* 1: on the parent's animated vertices, 2: rigid */
    uint8_t role;               /* animation playing */
    float t0;                   /* when it started */
} inst_t;

#define INF_HIDDEN 1            /* enemy prefab: copied when one spawns */
#define INF_DYN 2               /* moved by the game: no visibility set bit */
#define INF_OFF 4               /* free pool slot */
#define POOL_INSTS (40 * 4)     /* MAX_ENEMIES x MAX_PREFAB */

#define INST_NEAR_PX 128.0f     /* projected radius for the near mesh */
#define INST_FAR_PX 40.0f       /* and for the far one; below it the tiny one */
#define INST_MIN_PX 4.0f

typedef struct {
    float lo[3], hi[3];
    uint32_t layer, nbatches;
    batch_t *batches;
    int visible, near, noclip;
    float d2;                   /* squared distance from the camera this frame */
    float centre[3], radius;
} cluster_t;

typedef struct {
    float x, y, z, h, p;
} camera_t;

/* hosted mode: the host's camera basis & projection */
typedef struct {
    float rot[3][3];    /* camera to world, as built from camera_t h & p */
    float fx, fy;       /* pixels per unit at unit depth */
    float cx, cy;       /* screen centre */
    int no_background;  /* the host shows no background here */
    int clip[4];        /* x0, y0, x1, y1 of the host's view; all 0: whole screen */
    float storm;        /* the host's storm, 0..1 (shade_argb != 0) */
    uint32_t shade_argb;/* the host's storm shade with its lightning; 0: our own */
} rw_view_t;

/* animated mesh: the two frames around this instance's time and the blend */
typedef struct {
    const int16_t *a, *b;
    const int8_t *na;
    float t;
    const animset_t *as;
} animpose_t;

/* projectiles & overlay info passed to backend */
#define MAX_SHOTS 48
typedef struct {
    float p[3], v[3], life;
    int dmg;
    uint32_t argb;
} shot_t;

typedef struct {
    float hurt;
    int health;
    int armor;
    int has_shotgun;
    int shells;
    int weapon;
    float flash;
} rw_hud_state_t;

/* Probe / performance counters */
typedef struct {
    uint32_t magic[2];
    volatile uint32_t frame;
    volatile uint32_t view;         /* current tour view */
    volatile uint32_t shot_request; /* host sets 1, we fill shot and set 2 */
    volatile uint32_t shot_view;
    float cpu_ms, frame_ms, render_ms;
    uint32_t verts_sent, strips_sent, clusters_drawn;
    uint32_t vtx_buffer_used;
    uint16_t *shot;
} probe_t;

static inline void rw_normalize3(float *v) {
    float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 0.0f) {
        l = 1.0f / l;
        v[0] *= l;
        v[1] *= l;
        v[2] *= l;
    }
}

#endif /* RW_TYPES_H */
