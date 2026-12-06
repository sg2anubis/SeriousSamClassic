/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast per-level settings from DCLEVELS.TXT (read in DCPosix.cpp,
// applied in WorldIO.cpp each time a level loads).

#ifndef SE_INCL_DCLEVELS_H
#define SE_INCL_DCLEVELS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DCLevelProfile {
  char strName[40];      // level file name without folder or ".wld", lower case
  int iModelPolygons;    // model detail limit (0 = full models); -1: disc-wide value
  int iNoModelPreload;   // 1 skip, 0 preload; -1: disc-wide value
  int iPrecache;         // gam_iPrecachePolicy 0..3; -1: disc-wide value
  unsigned long ulPrecacheEntity;  // warm one authored entity during loading (0 disables)
  int bFlatShadows;      // bake static shadows to one colour per polygon
  int bWeaponCachePressure;  // reclaim inactive weapon assets under heap pressure
} DCLevelProfile;

// The settings line for a world file ("Levels/12_Karnak.wld"), or NULL.
const DCLevelProfile *DCFindLevelProfile(const char *strWorld);

// Disc-wide values from DCOPTS.TXT, restored for levels without a line.
extern int dc_iDefaultWorldModelPolygons;
extern int dc_bDefaultNoModelPreload;
extern int dc_bLevelWeaponCachePressure;

// Quit: stop the hardware and go back to the Dreamcast menu (never returns).
void DCQuitToMenu(void) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif  /* include-once check. */
