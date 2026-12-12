/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Small POSIX functions that newlib declares but KallistiOS doesn't implement.

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

// access(): the engine only uses it to check whether a file exists (F_OK).
// Everything readable on the Dreamcast is readable by everyone, so an existing
// file passes any R_OK/F_OK check; W_OK only holds on the RAM disk.
extern "C" int access(const char *path, int mode)
{
  struct stat st;
  if (path == NULL || stat(path, &st) != 0) {
    errno = ENOENT;
    return -1;
  }
  if ((mode & W_OK) && !(path[0] == '/' && path[1] == 'r' && path[2] == 'a' && path[3] == 'm')) {
    errno = EACCES;
    return -1;
  }
  return 0;
}

// Startup beacon: runs before any other global constructor (priority 101 is
// the earliest available to programs), so the serial log shows when the C++
// constructor phase begins - crashes before main() happen in that phase.
#include <kos/dbgio.h>
static void DCConstructorsStarting(void) __attribute__((constructor(101)));
static void DCConstructorsStarting(void)
{
  dbgio_printf("SSDC: global constructors starting\n");
}

// Crash reporting. A C++ exception nobody catches, or a call to abort() or
// exit(), ends the program without a word, and on a Dreamcast without a
// debugger attached that looks like a sudden reboot. Report it on the serial
// console with a stack trace, then stop (instead of rebooting) so the screen
// and log stay as they were.
#include <exception>
#include <stdlib.h>
#include <arch/stack.h>
#include <kos/thread.h>

extern "C" void DCCrash_Show(const char *strWhat, const char *strDetail, unsigned long ulSP);  // DCCrashScreen.c

static void DCHalt(const char *strWhy)
{
  dbgio_printf("\n*** SSDC: %s - stack trace follows (addresses: use sh-elf-addr2line -e serioussam.elf)\n", strWhy);
  arch_stk_trace(0);
  dbgio_printf("*** SSDC: halted\n");
  // and on the TV, for consoles without a serial cable; never returns
  DCCrash_Show(strWhy, NULL, (unsigned long)(uintptr_t)__builtin_frame_address(0));
  for (;;) thd_sleep(1000);
}

static void DCTerminate(void)
{
  // say what was thrown, if it was one of the engine's error strings
  try {
    std::exception_ptr pe = std::current_exception();
    if (pe) std::rethrow_exception(pe);
  } catch (const char *str) {
    dbgio_printf("*** SSDC: uncaught exception: %s\n", str);
  } catch (const std::exception &e) {
    dbgio_printf("*** SSDC: uncaught exception: %s\n", e.what());
  } catch (...) {
    dbgio_printf("*** SSDC: uncaught exception of unknown type\n");
  }
  DCHalt("std::terminate called");
}

extern "C" void abort(void)
{
  DCHalt("abort() called");
  for (;;) {}
}

static void DCAtExit(void)
{
  dbgio_printf("*** SSDC: exit() called - program is ending\n");
  arch_stk_trace(0);
}

static void DCInstallCrashHandlers(void) __attribute__((constructor(102)));
static void DCInstallCrashHandlers(void)
{
  std::set_terminate(DCTerminate);
  atexit(DCAtExit);
}

// ---------------------------------------------------------------------------
// Test switches, read from DCOPTS.TXT in the disc root (make_disc.sh copies it
// from the game data folder if it exists). One word per line:
//   nosound   - don't start the AICA sound stream
//   nocddma   - never let the CD drive DMA straight into game buffers
//   nosky     - don't render the level's background (sky) world; the
//               world's background colour shows instead (Render.cpp)
//   showfps   - show the frame rate in the corner during play (hud_iStats)
//   showalllevels - list every level in Custom Level, not only visited ones
//   profile   - sample where the game thread spends its time and write the
//               busiest addresses to the log every 30 s (DCProfile.c)
//               (for test discs; not saved to the VMU)
//   nomodelpreload - load world-state models on first reference
//   fullmodelvertices - retain all animation vertices for comparison
//   lowrammodelmips[=N] - use coarser existing mips for large world models (default 220 polygons)
//   smallgllists - start GLdc with smaller polygon list reservations
//   smallglimmediate - start GLdc with less immediate-mode scratch space
//   lazyeffectframes - allocate effect display pixels when first needed
//   uploadonlyshadows - keep static lightmap pixels only during upload
//   compactrainmaps - keep a single channel for eligible rain height maps
//   compactnetricsa - use budgeted message images and smaller ZIP reads
//   shareglblocks - let polygon lists reuse spare blocks from other lists
//   streamaica - convert WAV samples in bounded blocks during AICA upload
//   shadowmaskspu - store eligible static light masks in spare sound RAM
//   coldmodelspu - store model coordinates used only for asset writing in spare sound RAM
//   streamopaque - submit completed opaque draw batches during the scene
//   pagedmodelframes - split large 16-bit animation arrays at whole-frame boundaries
//   boundedtexscratch - downsample large texture strips using single rows
//   streamtexframes - upload eligible animated textures one frame at a time
//   smallblockpool[=4|16|64] - keep blocks of 64 bytes or less packed in their
//               own pages so they don't split the heap's big holes; the number
//               is the chunk size in KB (default 64; 4 returns each page to the
//               heap as soon as it empties) (DCSmallPool.c)
//   sharedfilenames - filenames read with a level share one copy of each
//               distinct name (DCFilenamePool.cpp)
//   newrenderer - draw a level's static world with NewRenderer when the
//               level has a <level>.dch beside its .wld (DCNewRenderer.cpp)
//   startlevel=<world> - start that world at boot, as +level does on the PC
//               (e.g. startlevel=Levels\01_Hatshepsut.wld)
//   trimmenumemory - on Stop Game, free renderer scratch and cached entity
//               component assets so the next level has more heap room
//   weaponcachepressure - discard inactive weapon assets when stock RAM is nearly full
//   karnakflatshadows - bake eligible Karnak static shadows to one color per polygon
//   kosfpscr - leave the game thread with KallistiOS 2.2.2's FPSCR of 0 (DN
//              clear: denormals trap and are skipped) instead of the main
//              thread's 00040000; only to test the old behaviour
//   crashtest - 5 s after the first frame, read a misaligned address to try
//               the on-screen crash report (DCCrashScreen.c)
//   crashtest=halt - the same through abort() (the out-of-memory path)
// They exist to narrow down bugs without rebuilding: edit the file, remake
// the disc.
#include <stdio.h>
#include <string.h>
#include <kos/fs.h>
#include <stdint.h>
#include <malloc.h>

extern "C" int dc_bOptNoSound = 0;
// loading details in the serial log (every file and allocation over 64 KB,
// every model, the controls, every pad change, loading in 5% steps)
extern "C" int dc_bVerboseLog = 0;
extern "C" int dc_bOptNoCDDMA = 0;
extern "C" int dc_bOptNoSky = 0;
extern "C" int dc_bOptShowFPS = 0;
extern "C" int dc_bOptShowAllLevels = 0;
extern "C" int dc_bOptProfile = 0;
extern "C" int dc_bOptProfilePhases = 0;
extern "C" int dc_iModelBudgetMode = 0;
extern "C" int dc_bOptPackedBitmapBlur = 0;
extern "C" int dc_bOptInlineBrushBounds = 0;
extern "C" int dc_bOptSnapshotBrushBounds = 0;
extern "C" int dc_bOptInlineZoningBounds = 0;
extern "C" int dc_bOptReuseBrushClip = 0;   // "reusebrushclip" (WorldCollision.cpp)
extern "C" int dc_bOptClipSectorBox = 0;    // "clipsectorbox" (WorldCollision.cpp)
extern "C" int dc_bOptClipBrushBox = 0;     // "clipbrushbox" (WorldCollision.cpp)
extern "C" int dc_bOptFastMarkerScan = 0;   // "fastmarkerscan" (Entities/Common/PathFinding.cpp)
extern "C" int dc_bOptVisRayCache = 0;      // "visraycache" (WorldRayCasting.cpp)
extern "C" int dc_bOptReuseGridQueries = 0;
extern "C" int dc_bOptLoadRefresh500 = 0;  // "loadrefresh500" (LoadingHook.cpp)
extern "C" int dc_bOptTrimMenuMemory = 0;   // "trimmenumemory" (Network.cpp StopGame)
extern "C" int dc_bOptNewRenderer = 0;      // "newrenderer" (DCNewRenderer.cpp)
char dc_acOptStartLevel[96] = "";            // "startlevel=<world>" (SeriousSam.cpp Init)
extern "C" int dc_bOptLogReads = 0;
extern "C" int dc_bOptDiscSectors = 1;
#if defined(DC_GLDC_BRUSH_TRIAL)
extern "C" int dc_bOptReuseIndexedDefaults = 0;
extern "C" int dc_bOptFuseModelPack = 0;
extern "C" int dc_bOptBatchScanCounters = 0;
extern "C" int dc_bOptBrushStrips = 0;
extern "C" int dc_bOptDirectBrushes = 0;
#endif
extern "C" int dc_bOptKosFpscr = 0;   // "kosfpscr": game thread keeps FPSCR 0
extern "C" int dc_iOptCrashTest = 0;   // "crashtest": 1 CPU exception, 2 abort()
extern "C" int dc_bOptNoModelPreload = 0;
extern "C" int dc_bOptFullModelVertices = 0;
extern "C" int dc_iOptWorldModelPolygons = 0;
extern "C" int dc_bOptSmallGLLists = 0;
extern "C" int dc_bOptSmallGLImmediate = 0;
extern "C" int dc_bOptLazyEffectFrames = 0;
extern "C" int dc_bOptUploadOnlyShadows = 0;
extern "C" int dc_bOptCompactRainMaps = 0;
extern "C" int dc_bOptCompactNetricsa = 0;
extern "C" int dc_bOptShareGLBlocks = 0;
extern "C" int dc_bOptStreamAica = 0;
extern "C" int dc_bOptShadowMaskSpu = 0;
extern "C" int dc_bOptColdModelSpu = 0;
extern "C" int dc_bOptStreamOpaque = 0;
extern "C" int dc_bOptStreamTexFrames = 0;
extern "C" int dc_bOptPagedModelFrames = 0;
extern "C" int dc_bOptBoundedTextureScratch = 0;
extern "C" int dc_bOptWeaponCachePressure = 0;
extern "C" int dc_bOptKarnakFlatShadows = 0;
extern "C" int dc_bOptSharedFilenames = 0;  // "sharedfilenames" (DCFilenamePool.cpp)
extern "C" int dc_bOptSmallBlockPool = 0;   // "smallblockpool" (DCSmallPool.c)
extern "C" int dc_iSmallPoolChunkKB = 64;   // "smallblockpool=4|16|64": pool chunk size

#include "DCBuildInfo.h"   // generated in the build folder (BuildInfo.cmake)

extern "C" char _executable_start, end;

static void DCReadLevelProfiles(void);

static void DCReadSwitches(void)
{
  // memory budget: everything below 'end' is the program itself (code, data,
  // uninitialized globals); the heap grows from there to the 16 MB mark
  dbgio_printf("SSDC: Serious Sam Dreamcast %s\n", DC_BUILD_STRING);
#if defined(DC_COMPACT_PROJECTION)
  // build-time option (not a DCOPTS switch): put it in the disc record
  dbgio_printf("SSDC: build option compactprojection\n");
#endif
  dbgio_printf("SSDC: program image %lu KB (code+data+globals), heap starts at %lu KB\n",
               (unsigned long)((uintptr_t)&end - (uintptr_t)&_executable_start) / 1024,
               (unsigned long)((uintptr_t)&end - 0x8c000000u) / 1024);
  FILE *f = fopen("/cd/DCOPTS.TXT", "rb");
  if (f == NULL) f = fopen("/cd/dcopts.txt", "rb");
  if (f == NULL) {
    dbgio_printf("SSDC: DCOPTS.TXT: not on the disc - all switches off\n");
    return;
  }
  // Windows editors save in several ways: drop a UTF-8 or UTF-16 byte order
  // mark and the zero bytes of UTF-16; any spaces, tabs or line breaks
  // separate the switches; upper or lower case
  char achFile[4096];   // room for comments
  size_t ctRead = fread(achFile, 1, sizeof(achFile) - 1, f);
  fclose(f);
  size_t ctText = 0;
  for (size_t i = 0; i < ctRead; i++) {
    unsigned char c = (unsigned char)achFile[i];
    if (c == 0 || c == 0xef || c == 0xbb || c == 0xbf || c == 0xff || c == 0xfe) continue;
    achFile[ctText++] = (char)c;
  }
  achFile[ctText] = '\0';
  // '#' starts a comment that runs to the end of the line
  for (char *pch = achFile; *pch; pch++) {
    if (*pch == '#') while (*pch && *pch != '\n') *pch++ = ' ';
    if (!*pch) break;
  }
  char acSwitches[512] = "";
  // one switch per word: one per line, or several on a line
  for (char *acLine = strtok(achFile, " \t\r\n"); acLine != NULL; acLine = strtok(NULL, " \t\r\n")) {
    for (char *pch = acLine; *pch; pch++) if (*pch >= 'A' && *pch <= 'Z') *pch += 'a' - 'A';
    int bKnown = 1;
    if (strcmp(acLine, "nosound") == 0) dc_bOptNoSound = 1;
    else if (strcmp(acLine, "verbose") == 0) dc_bVerboseLog = 1;
    else if (strcmp(acLine, "nocddma") == 0) dc_bOptNoCDDMA = 1;
    else if (strcmp(acLine, "nosky") == 0) dc_bOptNoSky = 1;
    else if (strcmp(acLine, "showfps") == 0) dc_bOptShowFPS = 1;
    else if (strcmp(acLine, "showalllevels") == 0) dc_bOptShowAllLevels = 1;
    else if (strcmp(acLine, "profile") == 0) dc_bOptProfile = 1;
    else if (strcmp(acLine, "profilephases") == 0) dc_bOptProfilePhases = 1;
    else if (strcmp(acLine, "packedbitmapblur") == 0) dc_bOptPackedBitmapBlur = 1;
#if defined(DC_GLDC_BRUSH_TRIAL)
    else if (strcmp(acLine, "reuseindexeddefaults") == 0) dc_bOptReuseIndexedDefaults = 1;
    else if (strcmp(acLine, "fusemodelpack") == 0) dc_bOptFuseModelPack = 1;
    else if (strcmp(acLine, "batchscancounters") == 0) dc_bOptBatchScanCounters = 1;
    else if (strcmp(acLine, "profilemodeltotal") == 0) dc_iModelBudgetMode = 1;
    else if (strcmp(acLine, "profilemodelbudget") == 0) dc_iModelBudgetMode = 2;
    else if (strcmp(acLine, "brushstrips") == 0) dc_bOptBrushStrips = 1;
    else if (strcmp(acLine, "directbrushes") == 0) dc_bOptDirectBrushes = 1;
#endif
    else if (strcmp(acLine, "inlinebrushbounds") == 0) dc_bOptInlineBrushBounds = 1;
    else if (strcmp(acLine, "snapshotbrushbounds") == 0) dc_bOptSnapshotBrushBounds = 1;
    else if (strcmp(acLine, "inlinezoningbounds") == 0) dc_bOptInlineZoningBounds = 1;
    else if (strcmp(acLine, "clipsectorbox") == 0) dc_bOptClipSectorBox = 1;
    else if (strcmp(acLine, "clipbrushbox") == 0) dc_bOptClipBrushBox = 1;
    else if (strcmp(acLine, "reusebrushclip") == 0) dc_bOptReuseBrushClip = 1;
    else if (strcmp(acLine, "fastmarkerscan") == 0) dc_bOptFastMarkerScan = 1;
    else if (strcmp(acLine, "visraycache") == 0) dc_bOptVisRayCache = 1;
    else if (strcmp(acLine, "reusegridqueries") == 0) dc_bOptReuseGridQueries = 1;
    else if (strcmp(acLine, "loadrefresh500") == 0) dc_bOptLoadRefresh500 = 1;
    else if (strcmp(acLine, "trimmenumemory") == 0) dc_bOptTrimMenuMemory = 1;
    else if (strcmp(acLine, "newrenderer") == 0) dc_bOptNewRenderer = 1;
    else if (strncmp(acLine, "startlevel=", 11) == 0 && strlen(acLine + 11) < sizeof(dc_acOptStartLevel)) {
      strcpy(dc_acOptStartLevel, acLine + 11);
    }
    else if (strcmp(acLine, "logreads") == 0) dc_bOptLogReads = 1;
    else if (strcmp(acLine, "nodiscsectors") == 0) dc_bOptDiscSectors = 0;
    else if (strcmp(acLine, "nomodelpreload") == 0) dc_bOptNoModelPreload = 1;
    else if (strcmp(acLine, "fullmodelvertices") == 0) dc_bOptFullModelVertices = 1;
    else if (strcmp(acLine, "lowrammodelmips") == 0) dc_iOptWorldModelPolygons = 220;
    else if (strncmp(acLine, "lowrammodelmips=", 16) == 0) {
      char *pEnd;
      long limit = strtol(acLine + 16, &pEnd, 10);
      if (*pEnd == '\0' && limit > 0 && limit <= 600) dc_iOptWorldModelPolygons = (int)limit;
      else bKnown = 0;
    }
    else if (strcmp(acLine, "smallgllists") == 0) dc_bOptSmallGLLists = 1;
    else if (strcmp(acLine, "smallglimmediate") == 0) dc_bOptSmallGLImmediate = 1;
    else if (strcmp(acLine, "lazyeffectframes") == 0) dc_bOptLazyEffectFrames = 1;
    else if (strcmp(acLine, "uploadonlyshadows") == 0) dc_bOptUploadOnlyShadows = 1;
    else if (strcmp(acLine, "compactrainmaps") == 0) dc_bOptCompactRainMaps = 1;
    else if (strcmp(acLine, "compactnetricsa") == 0) dc_bOptCompactNetricsa = 1;
    else if (strcmp(acLine, "shareglblocks") == 0) dc_bOptShareGLBlocks = 1;
    else if (strcmp(acLine, "streamaica") == 0) dc_bOptStreamAica = 1;
    else if (strcmp(acLine, "streamtexframes") == 0) dc_bOptStreamTexFrames = 1;
    else if (strcmp(acLine, "pagedmodelframes") == 0) dc_bOptPagedModelFrames = 1;
    else if (strcmp(acLine, "boundedtexscratch") == 0) dc_bOptBoundedTextureScratch = 1;
    else if (strcmp(acLine, "shadowmaskspu") == 0) dc_bOptShadowMaskSpu = 1;
    else if (strcmp(acLine, "coldmodelspu") == 0) dc_bOptColdModelSpu = 1;
    else if (strcmp(acLine, "streamopaque") == 0) dc_bOptStreamOpaque = 1;
    else if (strcmp(acLine, "weaponcachepressure") == 0) dc_bOptWeaponCachePressure = 1;
    else if (strcmp(acLine, "karnakflatshadows") == 0) dc_bOptKarnakFlatShadows = 1;
    else if (strcmp(acLine, "sharedfilenames") == 0) dc_bOptSharedFilenames = 1;
#if defined(DC_SMALLPOOL)
    else if (strcmp(acLine, "smallblockpool") == 0) dc_bOptSmallBlockPool = 1;
    else if (strcmp(acLine, "smallblockpool=4") == 0) { dc_bOptSmallBlockPool = 1; dc_iSmallPoolChunkKB = 4; }
    else if (strcmp(acLine, "smallblockpool=16") == 0) { dc_bOptSmallBlockPool = 1; dc_iSmallPoolChunkKB = 16; }
    else if (strcmp(acLine, "smallblockpool=64") == 0) { dc_bOptSmallBlockPool = 1; dc_iSmallPoolChunkKB = 64; }
#endif
    else if (strcmp(acLine, "kosfpscr") == 0) dc_bOptKosFpscr = 1;
    else if (strcmp(acLine, "crashtest") == 0) dc_iOptCrashTest = 1;
    else if (strcmp(acLine, "crashtest=halt") == 0) dc_iOptCrashTest = 2;
    else bKnown = 0;
    if (bKnown) {
      if (strlen(acSwitches) + strlen(acLine) + 2 < sizeof(acSwitches)) {
        strcat(acSwitches, " ");
        strcat(acSwitches, acLine);
      }
    } else {
      dbgio_printf("SSDC: DCOPTS.TXT: unknown switch '%s' ignored\n", acLine);
    }
  }
  // every switch that took effect, so a log shows what the disc ran with
  dbgio_printf("SSDC: DCOPTS.TXT switches on:%s\n", acSwitches[0] ? acSwitches : " (none)");
  dbgio_printf("SSDC: DCOPTS.TXT: sound %s, CD DMA %s, verbose log %s, sky %s\n",
               dc_bOptNoSound ? "OFF" : "on", dc_bOptNoCDDMA ? "OFF" : "on",
               dc_bVerboseLog ? "on" : "off", dc_bOptNoSky ? "OFF" : "on");
}

// ---------------------------------------------------------------------------
// Per-level settings, read from DCLEVELS.TXT in the disc root (make_disc.sh
// copies it from the game data folder, or the repository's default). One
// level per line: its file name without folder or ".wld", then settings:
//   lowrammodelmips=N  model detail limit for this level (0 = full models)
//   nomodelpreload / modelpreload
//   precache=N         0 none, 1 smart, 2 all, 3 paranoia (gam_iPrecachePolicy)
//   flatshadows        bake static shadows to one colour per polygon
// "#" starts a comment. A setting a level's line doesn't mention keeps the
// disc-wide value from DCOPTS.TXT (or the startup script, for precaching).
// WorldIO.cpp applies a level's line each time that level is loaded.

#include <strings.h>
#include <Engine/Base/Dreamcast/DCLevels.h>

enum { DC_MAX_LEVEL_PROFILES = 48 };
static DCLevelProfile _aLevelProfiles[DC_MAX_LEVEL_PROFILES];
static int _ctLevelProfiles = 0;
// the disc-wide values from DCOPTS.TXT, restored for levels without a line
extern "C" int dc_iDefaultWorldModelPolygons = 0;
extern "C" int dc_bDefaultNoModelPreload = 0;

static void DCReadLevelProfiles(void)
{
  dc_iDefaultWorldModelPolygons = dc_iOptWorldModelPolygons;
  dc_bDefaultNoModelPreload = dc_bOptNoModelPreload;

  FILE *f = fopen("/cd/DCLEVELS.TXT", "rb");
  if (f == NULL) f = fopen("/cd/dclevels.txt", "rb");
  if (f == NULL) {
    dbgio_printf("SSDC: DCLEVELS.TXT: not on the disc - every level uses DCOPTS.TXT\n");
    return;
  }
  static char achFile[8192];
  size_t ctRead = fread(achFile, 1, sizeof(achFile) - 1, f);
  fclose(f);
  // drop byte order marks and UTF-16 zero bytes, as for DCOPTS.TXT
  size_t ctText = 0;
  for (size_t i = 0; i < ctRead; i++) {
    unsigned char c = (unsigned char)achFile[i];
    if (c == 0 || c == 0xef || c == 0xbb || c == 0xbf || c == 0xff || c == 0xfe) continue;
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    achFile[ctText++] = (char)c;
  }
  achFile[ctText] = '\0';

  char *pchLine = achFile;
  while (pchLine != NULL && *pchLine != '\0') {
    char *pchNext = strpbrk(pchLine, "\r\n");
    if (pchNext != NULL) *pchNext++ = '\0';
    char *pchComment = strchr(pchLine, '#');
    if (pchComment != NULL) *pchComment = '\0';

    char *pchSave = NULL;
    char *strLevel = strtok_r(pchLine, " \t", &pchSave);
    if (strLevel != NULL) {
      if (_ctLevelProfiles >= DC_MAX_LEVEL_PROFILES) {
        dbgio_printf("SSDC: DCLEVELS.TXT: more than %d levels - '%s' ignored\n", DC_MAX_LEVEL_PROFILES, strLevel);
      } else {
        DCLevelProfile &lp = _aLevelProfiles[_ctLevelProfiles++];
        memset(&lp, 0, sizeof(lp));
        strncpy(lp.strName, strLevel, sizeof(lp.strName) - 1);
        char *pchExt = strstr(lp.strName, ".wld");
        if (pchExt != NULL) *pchExt = '\0';
        lp.iModelPolygons = -1;
        lp.iNoModelPreload = -1;
        lp.iPrecache = -1;
        for (char *strSetting = strtok_r(NULL, " \t", &pchSave); strSetting != NULL;
             strSetting = strtok_r(NULL, " \t", &pchSave)) {
          char *pEnd = NULL;
          if (strncmp(strSetting, "lowrammodelmips=", 16) == 0) {
            const long limit = strtol(strSetting + 16, &pEnd, 10);
            if (*pEnd == '\0' && limit >= 0 && limit <= 600) { lp.iModelPolygons = (int)limit; continue; }
          } else if (strncmp(strSetting, "precache=", 9) == 0) {
            const long policy = strtol(strSetting + 9, &pEnd, 10);
            if (*pEnd == '\0' && policy >= 0 && policy <= 3) { lp.iPrecache = (int)policy; continue; }
          } else if (strcmp(strSetting, "nomodelpreload") == 0) {
            lp.iNoModelPreload = 1;
            continue;
          } else if (strcmp(strSetting, "modelpreload") == 0) {
            lp.iNoModelPreload = 0;
            continue;
          } else if (strcmp(strSetting, "flatshadows") == 0) {
            lp.bFlatShadows = 1;
            continue;
          } else if (strcmp(strSetting, "weaponcachepressure") == 0) {
            lp.bWeaponCachePressure = 1;
            continue;
          }
          dbgio_printf("SSDC: DCLEVELS.TXT: %s: unknown setting '%s' ignored\n", lp.strName, strSetting);
        }
      }
    }
    pchLine = pchNext;
  }
  dbgio_printf("SSDC: DCLEVELS.TXT: settings for %d levels\n", _ctLevelProfiles);
}

// The settings line for a world file ("Levels/12_Karnak.wld"), or NULL.
extern "C" const DCLevelProfile *DCFindLevelProfile(const char *strWorld)
{
  const char *strName = strWorld;
  for (const char *pch = strWorld; *pch; pch++) {
    if (*pch == '/' || *pch == '\\') strName = pch + 1;
  }
  size_t ctName = strlen(strName);
  if (ctName > 4 && strcasecmp(strName + ctName - 4, ".wld") == 0) ctName -= 4;
  for (int i = 0; i < _ctLevelProfiles; i++) {
    if (strlen(_aLevelProfiles[i].strName) == ctName &&
        strncasecmp(_aLevelProfiles[i].strName, strName, ctName) == 0) {
      return &_aLevelProfiles[i];
    }
  }
  return NULL;
}

extern "C" void DCReadOptions(void)
{
  DCReadSwitches();
  DCReadLevelProfiles();
}

// ---------------------------------------------------------------------------
// Quit: back to the Dreamcast menu. A console has nothing to hand back, and
// the PC-style shutdown (every global destructor, then KallistiOS's own
// hardware shutdown with the game's threads still around) crashed on the
// first console run. Stop the hardware the way KallistiOS's arch_abort()
// does, then let the BIOS take over.
#include <dc/maple.h>
#include <dc/pvr.h>
#include <dc/spu.h>
#include <dc/syscalls.h>
#include <arch/irq.h>

extern "C" void DCQuitToMenu(void)
{
  dbgio_printf("SSDC: quit: back to the Dreamcast menu\n");
  // PVR disable-by-fire, controller DMA off, sound off, no more interrupts
  PVR_SET(PVR_RESET, PVR_RESET_ALL);
  PVR_SET(PVR_RESET, PVR_RESET_NONE);
  maple_dma_stop();
  spu_disable();
  irq_disable();
  syscall_system_bios_menu();
}

// KallistiOS reads whole CD sectors by DMA straight into the caller's buffer
// when the buffer is 32-byte aligned and the read is at least a sector. With
// "nocddma" every read is split into pieces smaller than a sector, which makes
// KOS go through its own sector cache instead.
extern "C" ssize_t __real_fs_read(file_t hnd, void *buffer, size_t cnt);
// reads finished so far, for the watchdog in SeriousSam.cpp: a long load
// keeps reading files, a stuck game doesn't
extern "C" volatile unsigned int DC_ctFileReads = 0;

// KallistiOS's ISO9660 reader (fs_iso9660.c, iso_read) reads a run of whole
// sectors with one drive command only when the file position is on a 2 KB
// sector boundary and the buffer is 32-byte aligned. Anything else goes
// through its 16-sector cache one sector, one command, at a time, and each
// command waits for the drive (cdrom_poll was 60% of a Karnak load in the
// profile). So a big read from the disc is split here: the part up to the
// next sector boundary through the cache, the whole sectors in one command
// (straight into the caller's buffer if it is aligned, else through an
// aligned bounce buffer), and the last part sector through the cache again.
#define DC_CD_BOUNCE (16*1024)   // allocated once, at the first big read
static unsigned char *_pubCDBounce = NULL;
static volatile int _bCDBounceBusy = 0;

static int IsDiscFile(file_t hnd)
{
  vfs_handler_t *pvfs = fs_get_handler(hnd);
  return pvfs != NULL && strcmp(pvfs->nmmgr.pathname, "/cd") == 0;
}

static ssize_t ReadDiscSectors(file_t hnd, unsigned char *pub, size_t cnt)
{
  size_t ctDone = 0;
  // up to the next sector boundary (one cached sector)
  off_t slPos = fs_tell(hnd);
  if (slPos < 0) return __real_fs_read(hnd, pub, cnt);
  if (slPos % 2048) {
    const size_t ctHead = 2048 - (size_t)(slPos % 2048);
    const ssize_t ct = __real_fs_read(hnd, pub, ctHead < cnt ? ctHead : cnt);
    if (ct <= 0) return ct;
    ctDone += (size_t)ct;
    if ((size_t)ct < ctHead) return (ssize_t)ctDone;   // end of file
  }
  // whole sectors, as few commands as possible
  while (cnt - ctDone >= 2048) {
    unsigned char *pubDst = pub + ctDone;
    const size_t ctWhole = (cnt - ctDone) & ~(size_t)2047;
    ssize_t ct;
    if (((uintptr_t)pubDst & 31) == 0) {
      ct = __real_fs_read(hnd, pubDst, ctWhole);
      if (ct <= 0) return ctDone > 0 ? (ssize_t)ctDone : ct;
      ctDone += (size_t)ct;
      if ((size_t)ct < ctWhole) return (ssize_t)ctDone;
    } else {
      const size_t ctPart = ctWhole < DC_CD_BOUNCE ? ctWhole : DC_CD_BOUNCE;
      ct = __real_fs_read(hnd, _pubCDBounce, ctPart);
      if (ct <= 0) return ctDone > 0 ? (ssize_t)ctDone : ct;
      memcpy(pubDst, _pubCDBounce, (size_t)ct);
      ctDone += (size_t)ct;
      if ((size_t)ct < ctPart) return (ssize_t)ctDone;
    }
  }
  // the last part sector (cached)
  if (ctDone < cnt) {
    const ssize_t ct = __real_fs_read(hnd, pub + ctDone, cnt - ctDone);
    if (ct > 0) ctDone += (size_t)ct;
  }
  return (ssize_t)ctDone;
}

ssize_t DCReadFile(file_t hnd, void *buffer, size_t cnt)
{
  DC_ctFileReads++;
  if (!dc_bOptNoCDDMA) {
    // only worth it for reads that span whole sectors
    if (!dc_bOptDiscSectors || cnt < 4096 || !IsDiscFile(hnd))
      return __real_fs_read(hnd, buffer, cnt);
    if (_pubCDBounce == NULL) {
      _pubCDBounce = (unsigned char *)memalign(32, DC_CD_BOUNCE);
      if (_pubCDBounce == NULL) return __real_fs_read(hnd, buffer, cnt);
    }
    // one reader at a time (the bounce buffer is shared)
    const irq_mask_t iOld = irq_disable();
    const int bBusy = _bCDBounceBusy;
    _bCDBounceBusy = 1;
    irq_restore(iOld);
    if (bBusy) return __real_fs_read(hnd, buffer, cnt);
    const ssize_t ct = ReadDiscSectors(hnd, (unsigned char *)buffer, cnt);
    _bCDBounceBusy = 0;
    return ct;
  }
  if (cnt < 2048) {
    return __real_fs_read(hnd, buffer, cnt);
  }
  size_t ctDone = 0;
  while (ctDone < cnt) {
    size_t ctPart = cnt - ctDone;
    if (ctPart > 2047) ctPart = 2047;
    ssize_t ctRead = __real_fs_read(hnd, (char *)buffer + ctDone, ctPart);
    if (ctRead < 0) return ctDone > 0 ? (ssize_t)ctDone : ctRead;
    if (ctRead == 0) break;
    ctDone += (size_t)ctRead;
  }
  return (ssize_t)ctDone;
}

// ---------------------------------------------------------------------------
// operator new that says who asked. Without frame pointers a failed "new"
// only reports "Not enough memory!"; this prints the size and the address of
// the code that called new (look it up with sh-elf-addr2line), and also
// reports big blocks like AllocMemory does. Not used with the heap guard,
// which has its own operator new.
#ifndef DC_MEMGUARD
#ifdef DC_ALLOC_TRACE
extern "C" void *DCTraceMalloc(size_t size, void *caller);
#endif
#include <new>

static void *DCNew(size_t size, void *pvCaller)
{
  if (size == 0) size = 1;
#ifdef DC_ALLOC_TRACE
  void *p = DCTraceMalloc(size, pvCaller);
#else
  void *p = malloc(size);
#endif
  if (size >= 128*1024 || p == NULL) {
    dbgio_printf("SSDC: %s: new of %lu KB (%lu bytes) by %08lx\n",
      p ? "big allocation" : "OUT OF MEMORY",
      (unsigned long)(size/1024), (unsigned long)size, (unsigned long)pvCaller);
  }
  if (p == NULL) {
    dbgio_printf("*** SSDC: look up the address above with addr2line\n");
    DCHalt("out of memory in operator new");
  }
  return p;
}

void *operator new(size_t size)   { return DCNew(size, __builtin_return_address(0)); }
void *operator new[](size_t size) { return DCNew(size, __builtin_return_address(0)); }
void *operator new(size_t size, const std::nothrow_t &) noexcept   { return DCNew(size, __builtin_return_address(0)); }
void *operator new[](size_t size, const std::nothrow_t &) noexcept { return DCNew(size, __builtin_return_address(0)); }
void operator delete(void *p) noexcept   { free(p); }
void operator delete[](void *p) noexcept { free(p); }
void operator delete(void *p, size_t) noexcept   { free(p); }
void operator delete[](void *p, size_t) noexcept { free(p); }
void operator delete(void *p, const std::nothrow_t &) noexcept   { free(p); }
void operator delete[](void *p, const std::nothrow_t &) noexcept { free(p); }
#endif
