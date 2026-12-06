/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast user files: the RAM disk and the VMU.
//
// KallistiOS's RAM disk (/ram) has no directories, but the engine writes user
// files into folders ("Players/Player0.plr", "SaveGame/Player0/Quick/...").
// Paths under /ram are flattened: every '/' after "/ram/" becomes '~', so
// "/ram/Players/Player0.plr" is stored as "/ram/Players~Player0.plr".
// The RAM disk uses main RAM, so full saves ("SaveGame/...") are left out on
// purpose: they keep failing to write, as they always have on the Dreamcast.
//
// The VMU holds two small files (a full Serious Engine save is far bigger than
// a VMU's ~100 KB):
//   SSAMTFE.CFG  settings, player profile and controls (zlib-compressed)
//   SSAMTFE.SAV  level-start checkpoint: level, difficulty and Sam's state
//                when he arrived; "Continue" restarts that level with it.

#ifndef SE_INCL_DCVMU_H
#define SE_INCL_DCVMU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DC_RAMDISK_DIR      "/ram/"
#define DC_RAMDISK_DIR_LEN  5
#define DC_RAMDISK_DIRSEP   '~'

// Copy 'path' to 'out', flattening it if it is a /ram path. Returns 'out'.
const char *DCRamFlattenPath(const char *path, char *out, int outSize);
// Flatten a directory relative to /ram ("SaveGame/Player0/Quick/") into the
// name prefix its files use ("SaveGame~Player0~Quick~"). Returns 'out'.
const char *DCRamDirPrefix(const char *dir, char *out, int outSize);

// Level-start checkpoint. Ammo slots follow PlayerWeapons.es; unused ones stay 0.
#define DC_CHECKPOINT_AMMO 8
typedef struct DCCheckpoint {
  char  level[128];          // world file, as GetWorld()->wo_fnmFileName
  int   difficulty;          // CSessionProperties::GameDifficulty
  float health;
  float armor;
  int   keys;
  int   weapons;             // available weapons mask
  int   ammo[DC_CHECKPOINT_AMMO];
  int   score;               // whole-game stats (PlayerStats)
  int   kills;
  int   deaths;
  int   secrets;
  float time;
} DCCheckpoint;

// Called by the player entity when Sam arrives in a campaign level. The VMU
// write happens later, from DCVmu_Poll() on the game thread's frame loop.
void DCCheckpoint_Store(const DCCheckpoint *pcp);
// Read the checkpoint from the VMU. Returns 1 if one was found.
int  DCCheckpoint_Load(DCCheckpoint *pcp);
// "Continue": the checkpoint the player entity applies when it first spawns.
void DCCheckpoint_SetPending(const DCCheckpoint *pcp);
void DCCheckpoint_ClearPending(void);
// Returns 1 and fills *pcp (once) if a checkpoint is pending for 'level'.
int  DCCheckpoint_TakePending(const char *level, DCCheckpoint *pcp);

// Settings, player profile and controls: copy the VMU's files to the RAM disk
// at boot (before the game reads them) and back to the VMU after they are
// saved. Writing is skipped when nothing changed since the last VMU write.
void DCVmu_RestoreSettings(void);
void DCVmu_SaveSettings(void);

// Once per frame on the game thread: writes a stored checkpoint to the VMU
// and updates the VMU screens.
void DCVmu_Poll(void);
// "vmuwritesbehind": finish any VMU write still going behind the game (and
// queued ones), waiting here. Before quitting to the Dreamcast menu.
void DCVmu_FinishWrites(void);
// 1 once after a level is reached for the first time: the caller saves the
// settings (SavePlayersAndControls), which keep the levels reached for Custom Level
int  DCVmu_TakeProgressChanged(void);

// VMU screens. dc_iVmuScreen (a persistent shell variable, Options >
// Advanced Options > VMU Screen) picks what they show during play; level
// loads always get a progress bar unless the screens are off.
#define DC_VMU_SCREEN_OFF     0
#define DC_VMU_SCREEN_STATUS  1   // health, armor, ammo (default)
#define DC_VMU_SCREEN_FPS     2   // frame rate
extern int32_t dc_iVmuScreen;

typedef struct DCVmuStatus {
  int health;                // rounded up, never negative
  int armor;
  int ammo;                  // current weapon's ammo, -1 if it needs none
  int weapon;                // WeaponType (PlayerWeapons.es)
  int dead;                  // 1 while Sam is dead
  int kills, killsTotal;     // this level
  int levelSeconds;          // time in this level
  int secrets, secretsTotal; // this level
  int unreadMessages;        // NETRICSA
  int bossPercent;           // boss health (or wave left) 0-100, -1: no boss fight
  int bossCount;             // enemies left in a counted wave fight, -1: a boss
} DCVmuStatus;
// The player entity's state, every frame it is rendered. When it stops
// coming (menus, loading) the screens show the title. Changes from one frame
// to the next play the event screens and tunes: a secret found, a new
// NETRICSA message, Sam dying.
void DCVmu_SetStatus(const DCVmuStatus *pst);
// The level's name as the game shows it (CWorld::wo_strName); the player
// sends it every frame, it is only copied when it changes.
void DCVmu_SetLevelName(const char *strName);
// Every frame from the frame loop: whether a game is running. A running game
// whose player isn't being drawn (paused, the menu over it) gets the pause
// screen: level name, kills, secrets and time.
void DCVmu_SetGameOn(int bGameOn);

// From the engine's loading progress hook (0..1).
void DCVmu_Loading(float fCompleted);

// Kamikaze warning: a screaming Beheaded Kamikaze is charging a local player
// 'fDistance' metres away. From Headman.es each time it steers. Within 50 m
// the screens flash "AAAH!" and the distance, and the VMUs beep faster as it
// gets closer.
void DCVmu_KamikazeNear(float fDistance);
// VMU beeps on/off (persistent, Advanced Options > VMU options)
extern int32_t dc_bVmuBeep;

#ifdef __cplusplus
}
#endif

#endif  /* include-once check. */
