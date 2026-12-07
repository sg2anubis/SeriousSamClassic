/* Scoped timings for the Dreamcast frame report. GPL v2, as the engine. */
#ifndef DC_PHASE_TIMING_H
#define DC_PHASE_TIMING_H

enum DCFramePhase {
  DC_PHASE_TIMERS, DC_PHASE_EVENTS, DC_PHASE_MOVERS, DC_PHASE_CLIP,
  DC_PHASE_VISIBILITY, DC_PHASE_MODELS, DC_PHASE_PARTICLES, DC_PHASE_SHADOWS,
  DC_PHASE_HUD, DC_PHASE_MODEL_UNPACK, DC_PHASE_MODEL_PACK, DC_PHASE_EFFECT_MIPS,
  DC_PHASE_FILTER_BITMAP, DC_PHASE_MODEL_SETUP, DC_PHASE_MODEL_TRANSFORM,
  DC_PHASE_MODEL_LIGHTS, DC_PHASE_MODEL_MIP, DC_PHASE_MODEL_BOUNDS,
  DC_PHASE_MODEL_SORT, DC_PHASE_CLIP_CACHE, DC_PHASE_CLIP_BRUSHES,
  DC_PHASE_CLIP_NONZONING, DC_PHASE_CLIP_MODELS,
  DC_PHASE_RAY_CAST, DC_PHASE_RAY_MODEL_BOX, DC_PHASE_TARGETING,
  DC_PHASE_CLIP_ZONING, DC_PHASE_CLIP_PROJECT, DC_PHASE_CLIP_MODEL_TEST,
  DC_PHASE_CLIP_NARROW_MODEL, DC_PHASE_GRID_FIND, DC_PHASE_GRID_MOVE,
  DC_PHASE_TRY_MOVE,
  DC_PHASE_SCAN_EDGES, DC_PHASE_SCAN_LINE,
  DC_PHASE_SURFACE_STACK, DC_PHASE_EDGE_STEP, DC_PHASE_EDGE_ADD,
  DC_PHASE_EDGE_REMOVE, DC_PHASE_PASS_PORTAL,
  DC_PHASE_MODEL_ENTITY, DC_PHASE_MODEL_VIEW, DC_PHASE_MODEL_SURFACES,
  DC_PHASE_MODEL_TEXTURE, DC_PHASE_MODEL_EFFECT_UPDATE, DC_PHASE_MODEL_EFFECT_MIPS,
  DC_PHASE_MODEL_SHADOW, DC_PHASE_MODEL_ATTACHMENT, DC_PHASE_MODEL_WEAPON,
  DC_PHASE_MODEL_FOG_HAZE, DC_PHASE_COUNT
};

enum DCMoverCounter {
  DC_MOVE_PASSES, DC_MOVE_ENTITIES, DC_MOVE_ATTEMPTS, DC_MOVE_RETRIES,
  DC_MOVE_WORLD_CLIPS,
  // AI and event counters (profilephases only; for crowd slowdowns such as
  // the Metropolis Kleer alley): events queued, touch pairs sent by movement,
  // pathfinding marker lookups, A* searches and nodes taken from the open list,
  // entities visited while looking for the closest marker.
  DC_MOVE_EVENTS, DC_MOVE_TOUCHES, DC_MOVE_PATH_LOOKUPS, DC_MOVE_PATH_SEARCHES,
  DC_MOVE_PATH_NODES, DC_MOVE_MARKER_SCAN,
  DC_MOVE_COUNTER_COUNT
};

#ifdef __cplusplus
#include <arch/timer.h>

extern "C" int dc_bOptProfilePhases;
extern "C" int dc_iModelBudgetMode;
extern "C" uint64_t DCGL_usIndexedDraw;
extern "C" uint64_t DCPhase_us[DC_PHASE_COUNT], DCPhase_glUs[DC_PHASE_COUNT];

// These scopes run on the game thread, including during nested view rendering.
// Only the outermost scope for a phase contributes to its accumulated time.
extern "C" unsigned DCPhase_depth[DC_PHASE_COUNT];
extern "C" unsigned DCMove_counts[DC_MOVE_COUNTER_COUNT];
static inline bool DCPhaseEnabled(DCFramePhase id)
{
  const int modelMode = dc_iModelBudgetMode;
  if (id >= DC_PHASE_MODEL_ENTITY) {
    return modelMode == 2 && DCPhase_depth[DC_PHASE_MODELS] != 0;
  }
  if (modelMode == 0) {
    return dc_bOptProfilePhases != 0;
  }
  if (id == DC_PHASE_MODELS) {
    return true;
  }
  return modelMode == 2 && DCPhase_depth[DC_PHASE_MODELS] != 0
    && (id == DC_PHASE_MODEL_PACK || id == DC_PHASE_MODEL_UNPACK
        || (id >= DC_PHASE_MODEL_SETUP && id <= DC_PHASE_MODEL_SORT));
}

static inline void DCCountMove(DCMoverCounter counter)
{
  if (dc_bOptProfilePhases && dc_iModelBudgetMode == 0) {
    ++DCMove_counts[counter];
  }
}

class DCPhaseScope {
  DCFramePhase phase;
  bool active;
  uint64_t start = 0, glStart = 0;

public:
  explicit DCPhaseScope(DCFramePhase id, bool include = true)
    : phase(id), active(include && DCPhaseEnabled(id))
  {
    if (active && DCPhase_depth[phase]++ == 0) {
      start = timer_us_gettime64();
      glStart = DCGL_usIndexedDraw;
    }
  }

  ~DCPhaseScope()
  {
    Stop();
  }

  void Stop()
  {
    if (active && --DCPhase_depth[phase] == 0) {
      DCPhase_us[phase] += timer_us_gettime64() - start;
      DCPhase_glUs[phase] += DCGL_usIndexedDraw - glStart;
    }
    active = false;
  }
};
#endif
#endif
