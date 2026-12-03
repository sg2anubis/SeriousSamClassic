/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

#ifndef SE_INCL_SHADOWMAP_H
#define SE_INCL_SHADOWMAP_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Graphics/GfxLibrary.h>

#define SMF_DYNAMICINVALID  (1UL<<0)    // dynamic shadows are not up to date
#define SMF_DYNAMICBLACK    (1UL<<1)    // there was no need to mix dynamic shadow layer(s) (they were all black)
#define SMF_DYNAMICUPLOADED (1UL<<2)    // dynamic shadowmap was uploaded last
#define SMF_ANIMATINGLIGHTS (1UL<<3)    // set when shadowmap has at least one animating light
#define SMF_WANTSPROBE      (1UL<<20)   // set if wants to be probed
#define SMF_PROBED          (1UL<<21)   // set if last binding was as probe-texture
#ifdef PLATFORM_DREAMCAST
#define SMF_DC_UPLOAD_ONLY  (1UL<<4)    // static texels are generated when needed for upload
#define SMF_DC_NEEDS_UPLOAD (1UL<<5)    // a prepared mip has not been uploaded yet
#endif
// Persistent RGB565 in the unused bits of the serialized shadow flags.
constexpr ULONG SMF_BAKED_FLAT = 1UL << 24;
constexpr ULONG SMF_BAKED_COLOR = (0x3fffUL << 6) | (3UL << 22);


// class that holds information about shadow cluster map of each scene polygon
// format flags (16+) are defined by texture data
class ENGINE_API CShadowMap {
public:
  struct DrawState {
    CTimerValue lastDrawn = CTimerValue((__int64)0);
    PIX uploadWidth = 0, uploadHeight = 0;
    ULONG internalFormat = NONE;
    ULONG object = NONE, probeObject = NONE;
    CTexParams params;
    INDEX renderFrame = -1;
#ifdef PLATFORM_DREAMCAST
    ULONG *cachedPixels = nullptr;
    ULONG *dynamicPixels = nullptr;
    SLONG cachedBytes = 0;
#endif
  };

  const DrawState *GetDrawState() const {
#ifdef PLATFORM_DREAMCAST
    return sm_pDraw;
#else
    return &sm_draw;
#endif
  }
  CTimerValue LastDrawn() const {
    const DrawState *draw = GetDrawState();
    return draw ? draw->lastDrawn : CTimerValue((__int64)0);
  }
  ULONG *CachedPixels() const
  {
#ifdef PLATFORM_DREAMCAST
    return sm_pDraw ? sm_pDraw->cachedPixels : nullptr;
#else
    return sm_pulCachedShadowMap;
#endif
  }

  ULONG *DynamicPixels() const
  {
#ifdef PLATFORM_DREAMCAST
    return sm_pDraw ? sm_pDraw->dynamicPixels : nullptr;
#else
    return sm_pulDynamicShadowMap;
#endif
  }

  SLONG CachedBytes() const
  {
#ifdef PLATFORM_DREAMCAST
    return sm_pDraw ? sm_pDraw->cachedBytes : 0;
#else
    return sm_slMemoryUsed;
#endif
  }

private:
  DrawState &Draw();

  void SetCachedPixels(ULONG *pixels)
  {
#ifdef PLATFORM_DREAMCAST
    if (pixels || sm_pDraw) Draw().cachedPixels = pixels;
#else
    sm_pulCachedShadowMap = pixels;
#endif
  }

  void SetDynamicPixels(ULONG *pixels)
  {
#ifdef PLATFORM_DREAMCAST
    if (pixels || sm_pDraw) Draw().dynamicPixels = pixels;
#else
    sm_pulDynamicShadowMap = pixels;
#endif
  }

  void SetCachedBytes(SLONG bytes)
  {
#ifdef PLATFORM_DREAMCAST
    if (bytes || sm_pDraw) Draw().cachedBytes = bytes;
#else
    sm_slMemoryUsed = bytes;
#endif
  }
#ifdef PLATFORM_DREAMCAST
  DrawState *sm_pDraw = nullptr;
#else
  DrawState sm_draw;
#endif

// implementation:
public:
  CListNode sm_lnInGfx;              // for linking in list of all cached shadow maps
  ULONG sm_ulFlags;                  // various flags
#ifndef PLATFORM_DREAMCAST
  INDEX sm_iFirstMipLevel;           // best mip level possible for this shadow map
  INDEX sm_iLastMipLevel;            // minimum possible mip level
#endif
  COLOR sm_colFlat;                  // color of whole shadowmap if shadowmap is flat
  MEX sm_mexOffsetX, sm_mexOffsetY;  // X and Y offset from the begining of the polygon
  MEX sm_mexWidth,   sm_mexHeight;   // width and height of shadow map

#ifndef PLATFORM_DREAMCAST
  ULONG *sm_pulCachedShadowMap;   // pointer to cached calculated shadow map
  ULONG *sm_pulDynamicShadowMap;  // pointer to shadow map with dynamic lights
  SLONG sm_slMemoryUsed;          // memory in use by shadow map (in bytes)
#endif
#ifdef PLATFORM_DREAMCAST
  // A mip level is a 32-bit shift count. Level 31 also marks a missing mip.
  UBYTE sm_iFirstMipLevel;
  UBYTE sm_iLastMipLevel;
  UBYTE sm_iFirstCachedMipLevel;
  UBYTE sm_iFirstUploadMipLevel;
#else
  INDEX sm_iFirstCachedMipLevel;  // first mip level currently cached
  INDEX sm_iFirstUploadMipLevel;  // first mip level that is to be uploaded (if >30, upload nothing)
#endif
  PIX sm_pixPolygonSizeU, sm_pixPolygonSizeV;  // dimensions of used part of shadowmap

  // skip old shadows saved in stream
  void Read_old_t(CTStream *inFile); // throw char *
  // mix all layers into cached shadow map
  virtual void MixLayers( INDEX iFirstMip, INDEX iLastMip, BOOL bDynamic=FALSE);  // iFirstMip<iLastMip
  // check if all layers are up to date
  virtual void CheckLayersUpToDate(void);
  // test if there is any dynamic layer
  virtual BOOL HasDynamicLayers(void);
  // this one always fail - CBrushShadowmap is the one that matters
  inline virtual BOOL IsShadowFlat( COLOR &colFlat) { return FALSE; };
  // mark that shadow has been drawn
  void MarkDrawn(void);

// interface:
public:
  // constructor
   CShadowMap();
   // destructor
   ~CShadowMap();

  // clear the object
  void Clear();
  // initialize the shadow map
  void Initialize( INDEX iMipLevel, MEX mexOffsetX, MEX mexOffsetY, MEX mexWidth, MEX mexHeight);
  BOOL GetBakedColor(COLOR &color) const;
#ifdef PLATFORM_DREAMCAST
  void SetBakedColor(COLOR color);
#endif

  // read/write from a stream
  void Read_t( CTStream *pstrm);        // throw char *
  void Write_t( CTStream *pstrm);       // throw char *
  virtual void ReadLayers_t( CTStream *pstrm);  // throw char *
  virtual void WriteLayers_t( CTStream *pstrm); // throw char *

  // get shadowmap memory usage (in bytes)
  ULONG GetShadowSize(void);
  // returns used memory - static, dynamic and uploaded size separately, slack space ratio (0-1 float) and flatness
  BOOL GetUsedMemory( SLONG &slStaticSize, SLONG &slDynamicSize, SLONG &slUploadSize, FLOAT &fSlackRatio);

  // cache the shadow map
  void Cache( INDEX iWantedMipLevel);
  void MixStaticMipRange(INDEX iFirstMipLevel, INDEX iLastMipLevel);
  // update dynamic layers of the shadow map (returns mip in which shadow needs to be uploaded)
  ULONG UpdateDynamicLayers(void);
  // invalidate the shadow map
  void Invalidate( BOOL bDynamicOnly=FALSE);
  // uncache the shadow map (returns total ammount of memory that has been freed)
  SLONG Uncache(void);

  // prepare shadow map for upload and bind
  void Prepare(void);
  // set shadow as current for accelerator
  void SetAsCurrent(void);
  inline BOOL HasCachedShadow(void) const {
#ifdef PLATFORM_DREAMCAST
    if (sm_ulFlags & SMF_DC_UPLOAD_ONLY) return TRUE;
#endif
    return CachedPixels() != NULL;
  }

  // returns whether the shadowmap is flat or not
  inline BOOL IsFlat(void) {
    return( (CachedPixels()==&sm_colFlat)
         && (DynamicPixels()==NULL || (sm_ulFlags&SMF_DYNAMICBLACK)));
  };
};


#endif  /* include-once check. */

