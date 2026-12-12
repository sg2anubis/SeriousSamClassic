/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// "newrenderer" (DCOPTS): draw a level's static world with NewRenderer.
//
// NewRenderer (External/NewRenderer, MIT) draws the static brushes of a level
// from a hosted file (<level>.dch, made by the tools in External/NewRenderer/
// tools, see its README) with its own baked lighting. The engine keeps
// everything else: moving brushes, models, particles, the HUD and all game
// code, drawn through GLdc as before. The static brush polygons are left out
// of the engine's scene (CRenderer::AddPolygonToScene), which marks their
// sectors for NewRenderer: it draws what the engine's portal visibility sees.
// Their shadow maps are never made, and their textures are released.
//
// Frame: RenderView() hands the main view's camera to NewRenderer; GLdc calls
// glKosExternalListHook while each list of the frame's scene is open, and
// NewRenderer writes its polygons there (opaque & punch-through after GLdc's,
// translucent before GLdc's so its lightmap passes darken only the world).
// Both write 1/w depth, so the two share the depth buffer.

#include <Engine/StdH.h>
#include <Engine/Base/Stream.h>
#include <Engine/Base/Console.h>
#include <Engine/Base/FileName.h>
#include <Engine/World/World.h>
#include <Engine/World/WorldSettings.h>
#include <Engine/Entities/Entity.h>
#include <Engine/Math/Projection.h>
#include <Engine/Graphics/DrawPort.h>
#include <Engine/Graphics/Dreamcast/DCNewRenderer.h>
#include <Engine/Brushes/Brush.h>
#include <Engine/Graphics/Texture.h>
#include <Engine/Base/ListIterator.inl>
#include <Engine/Templates/DynamicArray.cpp>
#include <Engine/Templates/StaticArray.cpp>
#include <Engine/Templates/DynamicContainer.cpp>
#include <unordered_set>
#include <unordered_map>

#ifdef DC_NEWRENDERER
#include <arch/timer.h>

extern "C" {
#include "rw_scene.h"
#include <dc/pvr.h>

// our GLdc (External/GLdc/GL/flush.c, texture.c)
void *glKosAllocPinnedVRAM(int size);
void glKosFreePinnedVRAM(void *ptr);
void glGetIntegerv(unsigned int pname, int *params);
extern void (*glKosExternalListHook)(int list);

extern const r_backend_t g_rb_dc_hosted;
extern void *(*rb_dc_vram_alloc)(size_t size);
extern void (*rb_dc_vram_free)(void *ptr);
void rb_dc_free_resources(void);
extern int dc_bOptNewRenderer;
extern uint32_t g_rb_ta_bytes;
extern unsigned int glKosLastSceneBytes;

// NewRenderer's game & platform hooks: hosted mode has no game of its own
const uint8_t *game_load_data(const uint8_t *p) { return p; }
void game_sync_geometry(void) {}
void game_update_rigid_attachment(uint32_t inst_idx) { (void)inst_idx; }
uint64_t plat_time_us(void) { return timer_us_gettime64(); }
}

static CWorld *_pwoHosted = NULL;
static BOOL _bInit = FALSE;
static CEntity *_penLastBrush = NULL;
static BOOL _bLastStatic = FALSE;

// the engine's sector visibility, handed to NewRenderer: every sector the
// renderer adds a static polygon of marks the NewRenderer clusters made from
// that sector (the .dch numbers sectors over brush entities in file order,
// then their first mip's sectors). A sector of a lower mip marks its whole
// brush.
struct SectorRange { UWORD uwFirst, uwCount; };
static std::unordered_map<const CBrushSector *, SectorRange> _mapSectors;
static UBYTE *_pubSectorMarks = NULL;
static const CBrushSector *_pbscLastMarked = NULL;
static SectorRange _srLastMarked;

static void SetupSectorVisibility(CWorld *pwo)
{
  _mapSectors.clear();
  _pbscLastMarked = NULL;
  _pubSectorMarks = NULL;
  const uint16_t *puwPolys = NULL;
  const ULONG ctSectors = rw_hosted_sectors(&puwPolys);
  if (ctSectors == 0) {
    printf("newrenderer: no sector table, visibility sets pick the clusters\n");
    return;
  }
  ULONG iSector = 0;
  BOOL bMatch = TRUE;
  FOREACHINDYNAMICCONTAINER(pwo->wo_cenEntities, CEntity, iten) {
    if (iten->en_RenderType != CEntity::RT_BRUSH || iten->en_pbrBrush == NULL) continue;
    const ULONG iFirst = iSector;
    BOOL bFirstMip = TRUE;
    FOREACHINLIST(CBrushMip, bm_lnInBrush, iten->en_pbrBrush->br_lhBrushMips, itbm) {
      if (bFirstMip) {
        FOREACHINDYNAMICARRAY(itbm->bm_abscSectors, CBrushSector, itbsc) {
          if (iSector >= ctSectors || puwPolys[iSector] != (uint16_t)itbsc->bsc_abpoPolygons.Count()) bMatch = FALSE;
          SectorRange sr = { (UWORD)iSector, 1 };
          _mapSectors[&*itbsc] = sr;
          iSector++;
        }
        bFirstMip = FALSE;
      } else {
        FOREACHINDYNAMICARRAY(itbm->bm_abscSectors, CBrushSector, itbsc) {
          SectorRange sr = { (UWORD)iFirst, (UWORD)(iSector - iFirst) };
          _mapSectors[&*itbsc] = sr;
        }
      }
    }
  }
  if (!bMatch || iSector != ctSectors) {
    printf("newrenderer: sector table does not match the world (%lu of %lu sectors), visibility sets pick the clusters\n",
           (unsigned long)iSector, (unsigned long)ctSectors);
    _mapSectors.clear();
    return;
  }
  _pubSectorMarks = rw_hosted_sector_marks(1);
  printf("newrenderer: the engine's sector visibility picks the clusters (%lu sectors)\n", (unsigned long)ctSectors);
}

void DCNR_MarkSector(const CBrushSector *pbsc)
{
  if (_pubSectorMarks == NULL) return;
  if (pbsc != _pbscLastMarked) {
    std::unordered_map<const CBrushSector *, SectorRange>::const_iterator it = _mapSectors.find(pbsc);
    _pbscLastMarked = pbsc;
    _srLastMarked.uwFirst = 0;
    _srLastMarked.uwCount = 0;
    if (it != _mapSectors.end()) _srLastMarked = it->second;
  }
  for (UWORD i = 0; i < _srLastMarked.uwCount; i++) _pubSectorMarks[_srLastMarked.uwFirst + i] = 1;
}

static void *VramAlloc(size_t size) { return glKosAllocPinnedVRAM((int)size); }
static void VramFree(void *ptr) { glKosFreePinnedVRAM(ptr); }

static size_t ReadFromStream(void *dst, size_t n, void *ctx)
{
  if (n == 0) return 0;
  try {
    ((CTStream *)ctx)->Read_t(dst, (SLONG)n);
  } catch (char *strError) {
    CPrintF("newrenderer: %s\n", strError);
    return 0;
  }
  return n;
}

// Textures of the static brushes, which NewRenderer now draws from its own
// copies: the engine uploaded them while loading the world, but never binds
// them again. Release their video memory (a texture a model or moving brush
// still binds reloads itself). Returns the number released.
static INDEX ReleaseStaticBrushTextures(CWorld *pwo)
{
  std::unordered_set<CTextureData *> setStatic, setKeep;
  FOREACHINDYNAMICCONTAINER(pwo->wo_cenEntities, CEntity, iten) {
    if (iten->en_RenderType != CEntity::RT_BRUSH || iten->en_pbrBrush == NULL) continue;
    std::unordered_set<CTextureData *> &set =
      IsOfClass(&*iten, "Moving Brush") ? setKeep : setStatic;
    FOREACHINLIST(CBrushMip, bm_lnInBrush, iten->en_pbrBrush->br_lhBrushMips, itbm) {
      FOREACHINDYNAMICARRAY(itbm->bm_abscSectors, CBrushSector, itbsc) {
        FOREACHINSTATICARRAY(itbsc->bsc_abpoPolygons, CBrushPolygon, itbpo) {
          const CBrushPolygonTextureSet &abpt = itbpo->bpo_abptTextures;
          for (INDEX iLayer = 0; iLayer < 3; iLayer++) {
            CTextureObject *pto = abpt[iLayer].GetTextureObject();
            CTextureData *ptd = pto ? (CTextureData *)pto->GetData() : NULL;
            if (ptd != NULL) set.insert(ptd);
          }
        }
      }
    }
  }
  INDEX ctReleased = 0;
  for (CTextureData *ptd : setStatic) {
    if (setKeep.count(ptd)) continue;
    ptd->Unbind();
    ctReleased++;
  }
  return ctReleased;
}

void DCNR_WorldLoaded(CWorld *pwo, const CTFileName &fnmWorld)
{
  DCNR_WorldCleared(NULL);
  if (!dc_bOptNewRenderer) return;
  CTFileName fnmHosted = fnmWorld.NoExt() + CTString(".dch");
  CTFileStream strm;
  try {
    strm.Open_t(fnmHosted);
  } catch (char *strError) {
    CPrintF("newrenderer: no %s (%s), the engine draws this level\n", (const char *)fnmHosted, strError);
    return;
  }
  if (!_bInit) {
    rw_init(&g_rb_dc_hosted);
    rb_dc_vram_alloc = VramAlloc;
    rb_dc_vram_free = VramFree;
    _bInit = TRUE;
  }
  {
    int iBefore = 0, iAfter = 0;
    glGetIntegerv(0xEF3D /* GL_FREE_TEXTURE_MEMORY_KOS */, &iBefore);
    INDEX ct = ReleaseStaticBrushTextures(pwo);
    glGetIntegerv(0xEF3D, &iAfter);
    printf("newrenderer: released %d static brush textures, GLdc texture memory free %d -> %d\n",
           (int)ct, iBefore, iAfter);
  }
  if (rw_hosted_load(ReadFromStream, &strm) != 0) {
    CPrintF("newrenderer: could not load %s, the engine draws this level\n", (const char *)fnmHosted);
    rb_dc_free_resources();
    return;
  }
  _pwoHosted = pwo;
  _penLastBrush = NULL;
  SetupSectorVisibility(pwo);
  glKosExternalListHook = rw_hosted_pass;
  int iGLFree = 0;
  glGetIntegerv(0xEF3D /* GL_FREE_TEXTURE_MEMORY_KOS */, &iGLFree);
  printf("newrenderer: %s drawn by NewRenderer (pvr pool free %lu, GLdc texture memory free %d)\n",
         (const char *)fnmHosted, (unsigned long)pvr_mem_available(), iGLFree);
}

void DCNR_WorldCleared(CWorld *pwo)
{
  if (_pwoHosted == NULL || (pwo != NULL && pwo != _pwoHosted)) return;
  glKosExternalListHook = NULL;
  rw_hosted_unload();
  rb_dc_free_resources();
  _pwoHosted = NULL;
  _penLastBrush = NULL;
  _pubSectorMarks = NULL;
  _pbscLastMarked = NULL;
  _mapSectors.clear();
}

BOOL DCNR_IsActive(const CWorld *pwo)
{
  return _pwoHosted != NULL && pwo == _pwoHosted;
}

// static world brush: what NewRenderer's converter bakes (every brush entity
// but the moving brushes, which it keeps apart and the engine draws here)
BOOL DCNR_SkipBrushPolygon(CEntity *penBrush)
{
  if (penBrush != _penLastBrush) {
    _penLastBrush = penBrush;
    _bLastStatic = !IsOfClass(penBrush, "Moving Brush");
  }
  return _bLastStatic;
}

// the main view's camera, for host-side tools reading guest RAM (Flycast
// screenshot pairs with and without "newrenderer")
extern "C" {
volatile struct {
  char achMagic[8];
  ULONG ulViews;
  FLOAT afPos[3];
  FLOAT afRot[9];
} DCNR_camProbe = { "NRCAMV1", 0, {0, 0, 0}, {0} };
}

void DCNR_SetView(const CWorld *pwo, CAnyProjection3D &prProjection, CDrawPort &dp, BOOL bBackground)
{
  if (!prProjection.IsPerspective()) return;
  CPerspectiveProjection3D &pr = *(CPerspectiveProjection3D *)(CProjection3D *)prProjection;
  for (int i = 0; i < 3; i++) {
    DCNR_camProbe.afPos[i] = pr.pr_vViewerPosition(i + 1);
    for (int k = 0; k < 3; k++) DCNR_camProbe.afRot[i * 3 + k] = pr.pr_ViewerRotationMatrix(i + 1, k + 1);
  }
  DCNR_camProbe.ulViews++;
  if (!DCNR_IsActive(pwo)) return;
  const FLOAT3D &vPos = pr.pr_vViewerPosition;
  // world to view: its transpose is the camera basis NewRenderer wants
  const FLOATmatrix3D &m = pr.pr_ViewerRotationMatrix;
  camera_t cam;
  cam.x = vPos(1); cam.y = vPos(2); cam.z = vPos(3);
  cam.h = cam.p = 0.0f;
  rw_view_t view;
  for (int r = 0; r < 3; r++)
    for (int k = 0; k < 3; k++) view.rot[r][k] = m(k + 1, r + 1);
  view.fx = -pr.ppr_PerspectiveRatios(1);
  view.fy = -pr.ppr_PerspectiveRatios(2);
  view.cx = pr.pr_ScreenCenter(1) + dp.dp_MinI;
  view.cy = pr.pr_ScreenCenter(2) + dp.dp_MinJ;
  view.no_background = !bBackground;
  // the background is drawn around the world's current background viewer,
  // like the renderer's background pass: levels switch viewers (Hatshepsut's
  // intro looks at Earth around a second viewer, the level at the desert
  // around the first), and the .dch only has the one the level starts with
  if (bBackground) {
    CEntity *penViewer = ((CWorld *)pwo)->GetBackgroundViewer();
    if (penViewer != NULL) {
      const FLOAT3D vViewer = penViewer->GetLerpedPlacement().pl_PositionVector;
      g_bg_pos[0] = vViewer(1); g_bg_pos[1] = vViewer(2); g_bg_pos[2] = vViewer(3);
    }
  }
  // cutscenes draw into a letterboxed part of the screen
  view.clip[0] = view.clip[1] = view.clip[2] = view.clip[3] = 0;
  if (dp.GetWidth() < 640 || dp.GetHeight() < 480) {
    view.clip[0] = dp.dp_MinI;
    view.clip[1] = dp.dp_MinJ;
    view.clip[2] = dp.dp_MinI + dp.GetWidth();
    view.clip[3] = dp.dp_MinJ + dp.GetHeight();
  }
  // the storm, as WorldBase's OnWorldRender left it in the texture
  // blendings: "Stormy sky blend" alpha is the storm factor, "Stormy sky
  // shade" the world's shade with the lightning
  view.storm = 0.0f;
  view.shade_argb = 0;
  if (pwo->wo_atbTextureBlendings.Count() > 9
   && pwo->wo_atbTextureBlendings[9].tb_strName == "Stormy sky shade") {
    const COLOR colBlend = pwo->wo_atbTextureBlendings[8].tb_colMultiply;
    const COLOR colShade = pwo->wo_atbTextureBlendings[9].tb_colMultiply;
    view.storm = (colBlend & 0xFF) / 255.0f;
    view.shade_argb = 0xFF000000u | (ULONG)(colShade >> 8);
  }
  rw_hosted_frame(&cam, &view);

  // every 128 views: what NewRenderer drew last frame (serial log)
  static unsigned ctViews = 0;
  if ((ctViews++ & 127) == 0) {
    pvr_stats_t st;
    pvr_get_stats(&st);
    printf("newrenderer: cam %.1f %.1f %.1f f %.0f/%.0f c %.0f/%.0f; last frame %lu clusters, %lu strips, %lu verts, "
           "pvs culled %lu, %.2f ms; ta NR %lu + GLdc %lu KB, frame %.1f ms; dp %ld,%ld %ldx%ld storm %.2f shade %08lx\n",
           cam.x, cam.y, cam.z, view.fx, view.fy, view.cx, view.cy,
           (unsigned long)g_probe.clusters_drawn, (unsigned long)g_probe.strips_sent,
           (unsigned long)g_probe.verts_sent, (unsigned long)g_pvs_culled, g_probe.cpu_ms,
           (unsigned long)g_rb_ta_bytes / 1024, (unsigned long)glKosLastSceneBytes / 1024, st.frame_last_time / 1000000.0f,
           (long)dp.dp_MinI, (long)dp.dp_MinJ, (long)dp.GetWidth(), (long)dp.GetHeight(),
           view.storm, (unsigned long)view.shade_argb);
  }
}

#else  // no NewRenderer without our GLdc (DC_OWN_GLDC)

void DCNR_WorldLoaded(CWorld *pwo, const CTFileName &fnmWorld) {}
void DCNR_WorldCleared(CWorld *pwo) {}
BOOL DCNR_IsActive(const CWorld *pwo) { return FALSE; }
BOOL DCNR_SkipBrushPolygon(CEntity *penBrush) { return FALSE; }
void DCNR_MarkSector(const CBrushSector *pbsc) {}
void DCNR_SetView(const CWorld *pwo, CAnyProjection3D &prProjection, CDrawPort &dp, BOOL bBackground) {}

#endif
