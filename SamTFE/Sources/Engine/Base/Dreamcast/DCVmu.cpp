/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast user files: RAM disk path flattening, settings and level-start
// checkpoints on the VMU. See DCVmu.h.

#include <string.h>
#include <math.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <dirent.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include <arch/timer.h>
#include <arch/irq.h>
#include <kos/dbgio.h>
#include <kos/thread.h>

#include <Engine/zlib/zlib.h>
#include <Engine/Base/Dreamcast/DCVmu.h>

#ifdef FIRST_ENCOUNTER
#define DC_VMU_GAME  "SSAMTFE"
#define DC_VMU_TITLE "SERIOUS SAM TFE"
#define DC_VMU_SHORT "TFE"
#else
#define DC_VMU_GAME  "SSAMTSE"
#define DC_VMU_TITLE "SERIOUS SAM TSE"
#define DC_VMU_SHORT "TSE"
#endif
// VMU file names: at most 12 characters
static const char *_strVmuSettings   = DC_VMU_GAME ".CFG";
static const char *_strVmuCheckpoint = DC_VMU_GAME ".SAV";

// ---------------------------------------------------------------------------
// RAM disk paths

// Full saves (and demos) are left with their folders, so writing them keeps
// failing as before: the RAM disk lives in main RAM, and a save of several
// hundred KB in the middle of a level would not fit on a stock console.
static int IsUnflattenedRamPath(const char *path)
{
  const char *rest = path + DC_RAMDISK_DIR_LEN;
  return strncmp(rest, "SaveGame/", 9) == 0 || strncmp(rest, "Demos/", 6) == 0;
}

extern "C" const char *DCRamFlattenPath(const char *path, char *out, int outSize)
{
  if (outSize <= 0) return out;
  const int bRam = strncmp(path, DC_RAMDISK_DIR, DC_RAMDISK_DIR_LEN) == 0 && !IsUnflattenedRamPath(path);
  int n = 0;
  for (; path[n] != '\0' && n < outSize - 1; n++) {
    char ch = path[n];
    if (bRam && n >= DC_RAMDISK_DIR_LEN && (ch == '/' || ch == '\\')) ch = DC_RAMDISK_DIRSEP;
    out[n] = ch;
  }
  out[n] = '\0';
  return out;
}

extern "C" const char *DCRamDirPrefix(const char *dir, char *out, int outSize)
{
  if (outSize <= 0) return out;
  int n = 0;
  for (; dir[n] != '\0' && n < outSize - 1; n++) {
    const char ch = dir[n];
    out[n] = (ch == '/' || ch == '\\') ? DC_RAMDISK_DIRSEP : ch;
  }
  out[n] = '\0';
  return out;
}

// path of a user file ("Players/Player0.plr") on the RAM disk
static const char *RamUserPath(const char *logical, char *out, int outSize)
{
  char path[DC_RAMDISK_DIR_LEN + 256];
  snprintf(path, sizeof(path), "%s%s", DC_RAMDISK_DIR, logical);
  return DCRamFlattenPath(path, out, outSize);
}

static int ReadWholeFile(const char *path, unsigned char **ppData, long *pSize)
{
  *ppData = NULL;
  *pSize = 0;
  FILE *f = fopen(path, "rb");
  if (f == NULL) return 0;
  fseek(f, 0, SEEK_END);
  const long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  unsigned char *data = (unsigned char *)malloc(size > 0 ? size : 1);
  if (data == NULL || size < 0 || (size > 0 && fread(data, 1, size, f) != (size_t)size)) {
    free(data);
    fclose(f);
    return 0;
  }
  fclose(f);
  *ppData = data;
  *pSize = size;
  return 1;
}

static int WriteWholeFile(const char *path, const unsigned char *data, long size)
{
  FILE *f = fopen(path, "wb");
  if (f == NULL) return 0;
  const int bOK = size == 0 || fwrite(data, 1, size, f) == (size_t)size;
  return (fclose(f) == 0) && bOK;
}

// ---------------------------------------------------------------------------
// VMU files with a VMS header, so the Dreamcast's memory card manager shows
// them with a name and an icon.

enum { VMS_HEADER = 0x80, VMS_ICON = 512 };

static void PutLE16(unsigned char *p, unsigned v) { p[0] = v & 0xff; p[1] = (v >> 8) & 0xff; }
static void PutLE32(unsigned char *p, unsigned long v)
{
  p[0] = v & 0xff; p[1] = (v >> 8) & 0xff; p[2] = (v >> 16) & 0xff; p[3] = (v >> 24) & 0xff;
}
static unsigned GetLE16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned long GetLE32(const unsigned char *p)
{
  return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
         ((unsigned long)p[3] << 24);
}

// the VMS checksum (as KallistiOS's vmu_pkg.c): CRC-16/CCITT over the whole
// file with the checksum field zeroed
static unsigned VmsCrc(const unsigned char *buf, int size)
{
  unsigned n = 0;
  for (int i = 0; i < size; i++) {
    n ^= (unsigned)buf[i] << 8;
    for (int c = 0; c < 8; c++) {
      n = (n & 0x8000) ? ((n << 1) ^ 4129) : (n << 1);
    }
  }
  return n & 0xffff;
}

static void PadText(unsigned char *dst, int len, const char *src)
{
  memset(dst, ' ', len);
  int n = (int)strlen(src);
  if (n > len) n = len;
  memcpy(dst, src, n);
}

// 32x32 icons, 4 bits per pixel (left pixel in the high nibble), with a
// 16-colour ARGB4444 palette (colour 0 transparent). Drawn when a file is
// written, so they cost no data in the program.
//  - checkpoint: a cannonball with a lit fuse, the spark flickering over
//    three frames
//  - settings: a gear
enum { VMU_ICON_CHECKPOINT, VMU_ICON_SETTINGS };
enum { VMS_ICON_FRAMES_CHECKPOINT = 3, VMS_ICON_FRAMES_SETTINGS = 1 };

static void IconSet(unsigned char *icon, int x, int y, int c)
{
  if (x < 0 || x >= 32 || y < 0 || y >= 32) return;
  unsigned char &b = icon[y * 16 + x / 2];
  if (x & 1) {
    b = (unsigned char)((b & 0xF0) | c);
  } else {
    b = (unsigned char)((b & 0x0F) | (c << 4));
  }
}

static void IconPalette(unsigned char *pal, int iKind)
{
  memset(pal, 0, 32);   // 0: transparent
  if (iKind == VMU_ICON_CHECKPOINT) {
    PutLE16(pal + 2,  0xF223);   // 1: ball, shadow
    PutLE16(pal + 4,  0xF445);   // 2: ball
    PutLE16(pal + 6,  0xF889);   // 3: ball, highlight
    PutLE16(pal + 8,  0xFDDE);   // 4: shine
    PutLE16(pal + 10, 0xF853);   // 5: fuse
    PutLE16(pal + 12, 0xFFF4);   // 6: spark, yellow
    PutLE16(pal + 14, 0xFF90);   // 7: spark, orange
    PutLE16(pal + 16, 0xFF30);   // 8: spark, red
    PutLE16(pal + 18, 0xFFFF);   // 9: spark, white
  } else {
    PutLE16(pal + 2, 0xF556);    // 1: gear, edge
    PutLE16(pal + 4, 0xF99A);    // 2: gear
    PutLE16(pal + 6, 0xFCCD);    // 3: gear, lit side
  }
}

static void DrawIconFrame(unsigned char *icon, int iKind, int iFrame)
{
  memset(icon, 0, VMS_ICON);
  if (iKind == VMU_ICON_CHECKPOINT) {
    // the ball: radius 11 around (13, 19), lit from the top left
    for (int y = 0; y < 32; y++) {
      for (int x = 0; x < 32; x++) {
        const int dx = x - 13, dy = y - 19;
        const int d2 = dx * dx + dy * dy;
        if (d2 > 121) continue;
        int c = 2;
        if (d2 > 90 && dx + dy > 0) c = 1;            // rim in shadow
        else if (dx + dy > 6) c = 1;                  // dark side
        else if (dx + dy < -8) c = 3;                 // lit side
        const int hx = x - 9, hy = y - 15;
        if (hx * hx + hy * hy <= 4) c = 4;            // shine
        IconSet(icon, x, y, c);
      }
    }
    // the fuse's socket and the fuse, curling up to the right
    for (int x = 19; x <= 22; x++) IconSet(icon, x, 9, 1), IconSet(icon, x, 10, 1);
    static const signed char aFuse[][2] = {
      {21, 8}, {22, 7}, {22, 6}, {23, 5}, {24, 5}, {25, 4},
    };
    for (unsigned i = 0; i < sizeof(aFuse) / sizeof(aFuse[0]); i++) IconSet(icon, aFuse[i][0], aFuse[i][1], 5);
    // the spark at (26, 3), different each frame
    const int sx = 26, sy = 3;
    if (iFrame == 0) {
      IconSet(icon, sx, sy, 9);
      IconSet(icon, sx - 1, sy, 6); IconSet(icon, sx + 1, sy, 6);
      IconSet(icon, sx, sy - 1, 6); IconSet(icon, sx, sy + 1, 6);
    } else if (iFrame == 1) {
      IconSet(icon, sx, sy, 9);
      for (int i = 1; i <= 2; i++) {
        IconSet(icon, sx - i, sy - i, i == 1 ? 6 : 7); IconSet(icon, sx + i, sy - i, i == 1 ? 6 : 7);
        IconSet(icon, sx - i, sy + i, i == 1 ? 6 : 7); IconSet(icon, sx + i, sy + i, i == 1 ? 6 : 7);
      }
      IconSet(icon, sx + 3, sy - 2, 8); IconSet(icon, sx - 3, sy + 1, 8);
    } else {
      IconSet(icon, sx, sy, 6);
      for (int i = 1; i <= 3; i++) {
        IconSet(icon, sx - i, sy, i == 1 ? 6 : (i == 2 ? 7 : 8));
        IconSet(icon, sx + i, sy, i == 1 ? 6 : (i == 2 ? 7 : 8));
        if (i <= 2) {
          IconSet(icon, sx, sy - i, i == 1 ? 6 : 7);
          IconSet(icon, sx, sy + i, i == 1 ? 6 : 7);
        }
      }
      IconSet(icon, sx + 2, sy + 3, 8); IconSet(icon, sx - 2, sy - 3, 8);
    }
  } else {
    // a gear: 8 teeth around (15.5, 15.5), a hole in the middle
    for (int y = 0; y < 32; y++) {
      for (int x = 0; x < 32; x++) {
        const float fx = x - 15.5f, fy = y - 15.5f;
        const float r2 = fx * fx + fy * fy;
        if (r2 < 4.5f * 4.5f) continue;   // hole
        // 8 teeth, each 22 of every 45 degrees (drawn once per save, so the
        // trigonometry costs nothing)
        float fDeg = atan2f(fy, fx) * (180.0f / 3.14159265f) + 360.0f + 11.0f;
        fDeg = fmodf(fDeg, 45.0f);
        const int bTooth = fDeg < 22.0f;
        const float rOuter = bTooth ? 14.5f : 11.0f;
        if (r2 > rOuter * rOuter) continue;
        int c = 2;
        if (r2 > (rOuter - 1.5f) * (rOuter - 1.5f) || r2 < 6.0f * 6.0f) c = 1;   // edges
        else if (fx + fy < -6.0f) c = 3;                                           // lit side
        IconSet(icon, x, y, c);
      }
    }
  }
}

static const char *_astrDifficulty[] = {"Tourist", "Easy", "Normal", "Hard", "Serious"};

// "Levels/02_SandCanyon.wld" -> "Sand Canyon"; "03_TombOfRamses" -> "Tomb of Ramses"
static void LevelNameFromFile(char *strOut, int ctOut, const char *strFile)
{
  const char *str = strrchr(strFile, '/');
  str = str != NULL ? str + 1 : strFile;
  const char *pchNumber = str;
  while (*pchNumber >= '0' && *pchNumber <= '9') pchNumber++;
  if (pchNumber != str && *pchNumber == '_') str = pchNumber + 1;
  int ct = 0;
  for (const char *pch = str; *pch != '\0' && *pch != '.' && ct < ctOut - 2; pch++) {
    char ch = *pch;
    if (ch == '_') ch = ' ';
    // a space before each capital that follows a lower-case letter
    if (ch >= 'A' && ch <= 'Z' && pch != str && pch[-1] >= 'a' && pch[-1] <= 'z') {
      strOut[ct++] = ' ';
      // "Of" and "The" inside a name in lower case
      if ((strncmp(pch, "Of", 2) == 0 && !(pch[2] >= 'a' && pch[2] <= 'z')) ||
          (strncmp(pch, "The", 3) == 0 && !(pch[3] >= 'a' && pch[3] <= 'z'))) {
        ch = (char)(ch - 'A' + 'a');
      }
    }
    strOut[ct++] = ch;
  }
  strOut[ct] = '\0';
}

static maple_device_t *FindVmu(void)
{
  return maple_enum_type(0, MAPLE_FUNC_MEMCARD);
}

static uint64_t NowMs(void) { return timer_us_gettime64() / 1000; }
// milliseconds from 'tm' to 'tmNow'; 0 if 'tm' is later (the "| 1" used to
// mark a time as set can put it 1 ms ahead of the clock)
static uint64_t MsSince(uint64_t tm, uint64_t tmNow) { return tmNow > tm ? tmNow - tm : 0; }

// vmufs fails while a screen update is still on its way to the VMU: file
// access waits for them first, and no screen update starts during it
static int WaitLcdIdle(void);
static int LcdAllIdle(void);
static volatile int _bVmuFileBusy = 0;

// "vmuwritesbehind" (DCOPTS.TXT, off by default): the level-start checkpoint
// and the settings go to the VMU from a short-lived thread, so the game keeps
// running during the ~0.75 s / ~1.4 s vmufs_write (it sleeps on the maple bus
// most of that time). Screen updates and beeps pause while it writes, as they
// do for a normal write. Quitting and reading the VMU wait for it first.
extern "C" int dc_bOptVmuWritesBehind;
int dc_bOptVmuWritesBehind = 0;

// A whole VMS file (header, icons, payload) ready for vmufs_write. 'buf' is
// malloc'd; NULL if it couldn't be built.
static unsigned char *VmuBuildFile(const char *name, const char *descLong, int iIconKind,
                                   const unsigned char *data, int size, int *pTotal)
{
  const int ctIcons = iIconKind == VMU_ICON_CHECKPOINT ? VMS_ICON_FRAMES_CHECKPOINT : VMS_ICON_FRAMES_SETTINGS;
  const int total = VMS_HEADER + ctIcons * VMS_ICON + size;
  *pTotal = total;
  unsigned char *buf = (unsigned char *)calloc(1, total);
  if (buf == NULL) {
    dbgio_printf("SSDC: VMU: no RAM to build %s (%d B)\n", name, total);
    return NULL;
  }
  PadText(buf + 0x00, 16, DC_VMU_TITLE);
  PadText(buf + 0x10, 32, descLong);
  PadText(buf + 0x30, 16, "SERIOUSSAMDC");
  PutLE16(buf + 0x40, ctIcons);  // icon frames
  PutLE16(buf + 0x42, ctIcons > 1 ? 8 : 0);   // animation speed
  PutLE16(buf + 0x44, 0);        // no eyecatch
  PutLE16(buf + 0x46, 0);        // checksum, filled in below
  PutLE32(buf + 0x48, size);
  IconPalette(buf + 0x60, iIconKind);
  for (int iFrame = 0; iFrame < ctIcons; iFrame++) {
    DrawIconFrame(buf + VMS_HEADER + iFrame * VMS_ICON, iIconKind, iFrame);
  }
  memcpy(buf + VMS_HEADER + ctIcons * VMS_ICON, data, size);
  PutLE16(buf + 0x46, VmsCrc(buf, total));
  return buf;
}

static void LogWrite(maple_device_t *dev, const char *name, int total, int iResult, unsigned ms,
                     const char *strHow)
{
  if (iResult < 0) {
    dbgio_printf("SSDC: VMU: writing %s (%d blocks) failed; %d blocks free on %c%d\n",
                 name, (total + 511) / 512, vmufs_free_blocks(dev), 'A' + dev->port, dev->unit);
  } else {
    dbgio_printf("SSDC: VMU: saved %s (%d blocks) on %c%d in %u ms%s\n", name, (total + 511) / 512,
                 'A' + dev->port, dev->unit, ms, strHow);
  }
}

static void VmuFinishWritesBehind(void);

static int VmuWriteFile(const char *name, const char *descLong, int iIconKind,
                        const unsigned char *data, int size)
{
  VmuFinishWritesBehind();
  maple_device_t *dev = FindVmu();
  if (dev == NULL) {
    dbgio_printf("SSDC: VMU: no memory card found - %s not saved\n", name);
    return 0;
  }
  int total = 0;
  unsigned char *buf = VmuBuildFile(name, descLong, iIconKind, data, size, &total);
  if (buf == NULL) return 0;

  if (!WaitLcdIdle()) {
    free(buf);
    return 0;
  }
  const uint64_t tmStart = NowMs();
  _bVmuFileBusy = 1;
  const int iResult = vmufs_write(dev, name, buf, total, VMUFS_OVERWRITE);
  _bVmuFileBusy = 0;
  free(buf);
  LogWrite(dev, name, total, iResult, (unsigned)MsSince(tmStart, NowMs()), "");
  return iResult >= 0;
}

// ---------------------------------------------------------------------------
// Writes behind the game ("vmuwritesbehind")

enum { JOB_NONE = 0, JOB_SETTINGS = 1, JOB_CHECKPOINT = 2 };
struct VmuJob {
  int iKind;                    // JOB_*
  char strName[16];
  unsigned char *buf;           // the whole file, malloc'd
  int total;
  unsigned long ulAdler, ulRaw; // settings: what the VMU has once written
  int ctVisited;                //   and how many levels reached it lists
  DCCheckpoint cp;              // checkpoint: what the VMU has once written
  maple_device_t *dev;
  uint64_t tmStart;
  volatile int bDone;           // set by the writer thread, last
  volatile int iResult;
};
static VmuJob _jobRunning;      // iKind != JOB_NONE while a thread has it
static VmuJob _jobSettings;     // settings built and waiting to be written
static kthread_t *_pthdWriter = NULL;
enum { WRITER_STACK = 16 * 1024 };

static void *VmuWriterThread(void *pv)
{
  VmuJob *pjob = (VmuJob *)pv;
  pjob->iResult = vmufs_write(pjob->dev, pjob->strName, pjob->buf, pjob->total, VMUFS_OVERWRITE);
  pjob->bDone = 1;
  return NULL;
}

static void JobDone(VmuJob *pjob);

// Hand 'job' (its buffer now belongs to the writer) to a writer thread. Must
// be called with no job running and every screen update answered. Writes it
// here and now if no thread can be made.
static void StartJob(VmuJob *pjob)
{
  _jobRunning = *pjob;
  pjob->iKind = JOB_NONE;
  pjob->buf = NULL;
  VmuJob &job = _jobRunning;
  job.bDone = 0;
  job.tmStart = NowMs();
  _bVmuFileBusy = 1;
  kthread_attr_t attr;
  memset(&attr, 0, sizeof(attr));
  attr.create_detached = false;
  attr.stack_size = WRITER_STACK;
  attr.prio = PRIO_DEFAULT;
  attr.label = "vmu writer";
  _pthdWriter = thd_create_ex(&attr, VmuWriterThread, &job);
  if (_pthdWriter == NULL) {
    dbgio_printf("SSDC: VMU: no writer thread - writing %s now\n", job.strName);
    VmuWriterThread(&job);
  }
}

static void JobDone(VmuJob *pjob)
{
  if (_pthdWriter != NULL) {
    thd_join(_pthdWriter, NULL);
    _pthdWriter = NULL;
  }
  _bVmuFileBusy = 0;
  LogWrite(pjob->dev, pjob->strName, pjob->total, pjob->iResult,
           (unsigned)MsSince(pjob->tmStart, NowMs()), " (behind the game)");
  free(pjob->buf);
  pjob->buf = NULL;
  const int iKind = pjob->iKind;
  pjob->iKind = JOB_NONE;
  if (pjob->iResult < 0) return;
  if (iKind == JOB_SETTINGS) {
    extern int _bSettingsKnown; extern unsigned long _ulSettingsAdler, _ulSettingsSize;
    _bSettingsKnown = 1;
    _ulSettingsAdler = pjob->ulAdler;
    _ulSettingsSize = pjob->ulRaw;
    extern int _ctVisitedSaved;
    _ctVisitedSaved = pjob->ctVisited;
  } else if (iKind == JOB_CHECKPOINT) {
    extern DCCheckpoint _cpWritten; extern int _bCheckpointWritten;
    _cpWritten = pjob->cp;
    _bCheckpointWritten = 1;
  }
}

// 1 if a write behind the game is still going
static int VmuWriteBehindBusy(void)
{
  if (_jobRunning.iKind == JOB_NONE) return 0;
  if (!_jobRunning.bDone) return 1;
  JobDone(&_jobRunning);
  return 0;
}

// Before quitting or any other VMU file access: finish everything behind the
// game, waiting for it here.
static void StartQueuedJob(void);
static void VmuFinishWritesBehind(void)
{
  for (;;) {
    while (VmuWriteBehindBusy()) thd_sleep(10);
    if (_jobSettings.iKind == JOB_NONE) {
      extern int _bCheckpointDirty;
      if (!_bCheckpointDirty || !dc_bOptVmuWritesBehind) return;
    }
    if (!WaitLcdIdle()) return;
    StartQueuedJob();
    if (_jobRunning.iKind == JOB_NONE) return;   // nothing could be started
  }
}

// Returns the file's payload (after the VMS header, icons and eyecatch) in a
// malloc'd buffer.
static int VmuReadFile(const char *name, unsigned char **ppData, int *pSize)
{
  *ppData = NULL;
  *pSize = 0;
  maple_device_t *dev = FindVmu();
  if (dev == NULL) {
    dbgio_printf("SSDC: VMU: no memory card found - %s not loaded\n", name);
    return 0;
  }
  void *pvFile = NULL;
  int ctFile = 0;
  VmuFinishWritesBehind();
  if (!WaitLcdIdle()) return 0;
  _bVmuFileBusy = 1;
  const int iRead = vmufs_read(dev, name, &pvFile, &ctFile);
  _bVmuFileBusy = 0;
  if (iRead < 0 || pvFile == NULL) {
    dbgio_printf("SSDC: VMU: no %s on %c%d\n", name, 'A' + dev->port, dev->unit);
    return 0;
  }
  unsigned char *p = (unsigned char *)pvFile;
  static const int aiEyecatchBytes[4] = {0, 8064, 4544, 2048};
  int bOK = ctFile >= VMS_HEADER;
  unsigned ctIcons = 0, iEyecatch = 0;
  unsigned long ulData = 0;
  int iOffset = 0;
  if (bOK) {
    ctIcons = GetLE16(p + 0x40);
    iEyecatch = GetLE16(p + 0x44);
    ulData = GetLE32(p + 0x48);
    bOK = ctIcons <= 3 && iEyecatch <= 3;
  }
  if (bOK) {
    iOffset = VMS_HEADER + ctIcons * VMS_ICON + aiEyecatchBytes[iEyecatch];
    bOK = ulData <= (unsigned long)ctFile && iOffset + (long)ulData <= ctFile;
  }
  if (bOK) {
    const unsigned uCRC = GetLE16(p + 0x46);
    PutLE16(p + 0x46, 0);
    bOK = VmsCrc(p, iOffset + (int)ulData) == uCRC;
  }
  if (!bOK) {
    dbgio_printf("SSDC: VMU: %s is damaged - ignored\n", name);
    free(p);
    return 0;
  }
  memmove(p, p + iOffset, ulData);
  *ppData = p;
  *pSize = (int)ulData;
  return 1;
}

// ---------------------------------------------------------------------------
// Payload framing: 'SSDC', version, kind, raw size, adler32 of the raw bytes

enum { PAYLOAD_HEADER = 16, PAYLOAD_VERSION = 1, KIND_SETTINGS = 1, KIND_CHECKPOINT = 2 };
static const unsigned long PAYLOAD_MAGIC = 0x43445353UL;   // "SSDC"

static void PutPayloadHeader(unsigned char *p, unsigned kind, unsigned long rawSize, unsigned long adler)
{
  PutLE32(p + 0, PAYLOAD_MAGIC);
  PutLE16(p + 4, PAYLOAD_VERSION);
  PutLE16(p + 6, kind);
  PutLE32(p + 8, rawSize);
  PutLE32(p + 12, adler);
}

static int CheckPayloadHeader(const unsigned char *p, int size, unsigned kind,
                              unsigned long *pRawSize, unsigned long *pAdler)
{
  if (size < PAYLOAD_HEADER || GetLE32(p) != PAYLOAD_MAGIC || GetLE16(p + 4) != PAYLOAD_VERSION ||
      GetLE16(p + 6) != kind) {
    return 0;
  }
  *pRawSize = GetLE32(p + 8);
  *pAdler = GetLE32(p + 12);
  return 1;
}

// Small zlib windows keep compression to ~24 KB of RAM (the defaults would
// take ~256 KB), which matters on a stock 16 MB console.
enum { ZLIB_WINDOW_BITS = 11, ZLIB_MEM_LEVEL = 5 };

static int Deflate(const unsigned char *src, unsigned long srcSize, unsigned char *dst, unsigned long *pDstSize)
{
  z_stream zs;
  memset(&zs, 0, sizeof(zs));
  if (deflateInit2(&zs, Z_BEST_COMPRESSION, Z_DEFLATED, ZLIB_WINDOW_BITS, ZLIB_MEM_LEVEL,
                   Z_DEFAULT_STRATEGY) != Z_OK) {
    return 0;
  }
  zs.next_in = (Bytef *)src;
  zs.avail_in = srcSize;
  zs.next_out = dst;
  zs.avail_out = *pDstSize;
  const int iResult = deflate(&zs, Z_FINISH);
  *pDstSize = zs.total_out;
  deflateEnd(&zs);
  return iResult == Z_STREAM_END;
}

static int Inflate(const unsigned char *src, unsigned long srcSize, unsigned char *dst, unsigned long dstSize)
{
  z_stream zs;
  memset(&zs, 0, sizeof(zs));
  if (inflateInit2(&zs, ZLIB_WINDOW_BITS) != Z_OK) return 0;
  zs.next_in = (Bytef *)src;
  zs.avail_in = srcSize;
  zs.next_out = dst;
  zs.avail_out = dstSize;
  const int iResult = inflate(&zs, Z_FINISH);
  const int bOK = iResult == Z_STREAM_END && zs.total_out == dstSize;
  inflateEnd(&zs);
  return bOK;
}

// ---------------------------------------------------------------------------
// Settings, player profile and controls

static const char *_astrSettingsFiles[] = {
  "Scripts/PersistentSymbols.ini",
  "Players/Player0.plr",
  "Controls/Controls0.ctl",
};
enum { CT_SETTINGS_FILES = sizeof(_astrSettingsFiles) / sizeof(_astrSettingsFiles[0]) };

int _bSettingsKnown = 0;              // the VMU's settings match these:
unsigned long _ulSettingsAdler = 0;
unsigned long _ulSettingsSize = 0;

// Custom Level lists the levels reached so far: the game marks each one with
// an empty "Levels/<name>.vis" file. They go into the settings bundle too, so
// the list survives turning the console off.
enum { CT_MAX_VISITED = 64, CT_SETTINGS_MAX = CT_SETTINGS_FILES + CT_MAX_VISITED };
int _ctVisitedSaved = -1;          // .vis files in the VMU's bundle (-1: unknown)
static int _bProgressChanged = 0;  // a level was reached that the VMU doesn't list

static int IsVisitedMarker(const char *strName)
{
  const size_t ct = strlen(strName);
  return ct > 4 && strcasecmp(strName + ct - 4, ".vis") == 0;
}

// The .vis markers on the RAM disk, as logical names ("Levels/01_Hatshepsut.vis").
// With astrNames NULL, only counts them.
static int ListVisitedMarkers(char (*astrNames)[256], int ctMax)
{
  DIR *pdir = opendir("/ram");
  if (pdir == NULL) return 0;
  int ct = 0;
  struct dirent *pde;
  while ((pde = readdir(pdir)) != NULL && ct < ctMax) {
    if (!IsVisitedMarker(pde->d_name)) continue;
    if (astrNames != NULL) {
      int n = 0;
      for (; pde->d_name[n] != '\0' && n < 255; n++) {
        astrNames[ct][n] = pde->d_name[n] == DC_RAMDISK_DIRSEP ? '/' : pde->d_name[n];
      }
      astrNames[ct][n] = '\0';
    }
    ct++;
  }
  closedir(pdir);
  return ct;
}

extern "C" void DCVmu_RestoreSettings(void)
{
  unsigned char *pPayload = NULL;
  int ctPayload = 0;
  if (!VmuReadFile(_strVmuSettings, &pPayload, &ctPayload)) return;

  unsigned long ulRaw = 0, ulAdler = 0;
  unsigned char *pRaw = NULL;
  int bOK = CheckPayloadHeader(pPayload, ctPayload, KIND_SETTINGS, &ulRaw, &ulAdler) && ulRaw < 512 * 1024;
  if (bOK) {
    pRaw = (unsigned char *)malloc(ulRaw > 0 ? ulRaw : 1);
    bOK = pRaw != NULL &&
          Inflate(pPayload + PAYLOAD_HEADER, ctPayload - PAYLOAD_HEADER, pRaw, ulRaw) &&
          adler32(adler32(0L, Z_NULL, 0), pRaw, ulRaw) == ulAdler;
  }
  free(pPayload);
  if (!bOK) {
    dbgio_printf("SSDC: VMU: %s could not be read - using default settings\n", _strVmuSettings);
    free(pRaw);
    return;
  }

  // entries: name length (1 byte), name, size (4 bytes), data; a zero length ends
  int ctRestored = 0, ctVisited = 0;
  unsigned long i = 0;
  while (i < ulRaw) {
    const unsigned ctName = pRaw[i++];
    if (ctName == 0 || i + ctName + 4 > ulRaw) break;
    char strName[256];
    memcpy(strName, pRaw + i, ctName);
    strName[ctName] = '\0';
    i += ctName;
    const unsigned long ulSize = GetLE32(pRaw + i);
    i += 4;
    if (ulSize > ulRaw - i) break;
    char strPath[DC_RAMDISK_DIR_LEN + 256];
    if (WriteWholeFile(RamUserPath(strName, strPath, sizeof(strPath)), pRaw + i, ulSize)) {
      ctRestored++;
      if (IsVisitedMarker(strName)) ctVisited++;
    } else {
      dbgio_printf("SSDC: VMU: could not write %s to the RAM disk\n", strPath);
    }
    i += ulSize;
  }
  free(pRaw);
  _bSettingsKnown = 1;
  _ulSettingsAdler = ulAdler;
  _ulSettingsSize = ulRaw;
  _ctVisitedSaved = ctVisited;
  dbgio_printf("SSDC: VMU: restored %d settings files from %s (%d levels reached)\n",
               ctRestored - ctVisited, _strVmuSettings, ctVisited);
}

extern "C" void DCVmu_SaveSettings(void)
{
  // the files: settings, player, controls, then the levels reached
  static char astrVisited[CT_MAX_VISITED][256];
  const int ctVisited = ListVisitedMarkers(astrVisited, CT_MAX_VISITED);
  const char *astrFiles[CT_SETTINGS_MAX];
  int ctFiles = 0;
  for (int iFile = 0; iFile < CT_SETTINGS_FILES; iFile++) astrFiles[ctFiles++] = _astrSettingsFiles[iFile];
  for (int iVis = 0; iVis < ctVisited; iVis++) astrFiles[ctFiles++] = astrVisited[iVis];

  // collect them
  unsigned char *apData[CT_SETTINGS_MAX];
  long actData[CT_SETTINGS_MAX];
  unsigned long ulRaw = 1;   // the end marker
  for (int iFile = 0; iFile < ctFiles; iFile++) {
    char strPath[DC_RAMDISK_DIR_LEN + 256];
    if (!ReadWholeFile(RamUserPath(astrFiles[iFile], strPath, sizeof(strPath)),
                       &apData[iFile], &actData[iFile])) {
      apData[iFile] = NULL;
      actData[iFile] = 0;
      continue;
    }
    ulRaw += 1 + strlen(astrFiles[iFile]) + 4 + actData[iFile];
  }

  unsigned char *pRaw = (unsigned char *)malloc(ulRaw);
  unsigned long i = 0;
  if (pRaw != NULL) {
    for (int iFile = 0; iFile < ctFiles; iFile++) {
      if (apData[iFile] == NULL) continue;
      const unsigned ctName = (unsigned)strlen(astrFiles[iFile]);
      pRaw[i++] = (unsigned char)ctName;
      memcpy(pRaw + i, astrFiles[iFile], ctName);
      i += ctName;
      PutLE32(pRaw + i, actData[iFile]);
      i += 4;
      memcpy(pRaw + i, apData[iFile], actData[iFile]);
      i += actData[iFile];
    }
    pRaw[i++] = 0;
  }
  for (int iFile = 0; iFile < ctFiles; iFile++) free(apData[iFile]);
  if (pRaw == NULL) {
    dbgio_printf("SSDC: VMU: no RAM to collect the settings\n");
    return;
  }

  // skip the write if the VMU already has these settings
  const unsigned long ulAdler = adler32(adler32(0L, Z_NULL, 0), pRaw, ulRaw);
  if (_bSettingsKnown && ulAdler == _ulSettingsAdler && ulRaw == _ulSettingsSize) {
    free(pRaw);
    _ctVisitedSaved = ctVisited;
    return;
  }

  unsigned long ulPacked = ulRaw + ulRaw / 100 + 64;
  unsigned char *pPayload = (unsigned char *)malloc(PAYLOAD_HEADER + ulPacked);
  int bOK = pPayload != NULL && Deflate(pRaw, ulRaw, pPayload + PAYLOAD_HEADER, &ulPacked);
  free(pRaw);
  if (bOK && dc_bOptVmuWritesBehind) {
    // built now (the caller removes some of these files next), written later
    PutPayloadHeader(pPayload, KIND_SETTINGS, ulRaw, ulAdler);
    maple_device_t *dev = FindVmu();
    int total = 0;
    unsigned char *buf = dev == NULL ? NULL :
      VmuBuildFile(_strVmuSettings, "Settings and controls", VMU_ICON_SETTINGS, pPayload,
                   PAYLOAD_HEADER + ulPacked, &total);
    free(pPayload);
    if (dev == NULL) {
      dbgio_printf("SSDC: VMU: no memory card found - %s not saved\n", _strVmuSettings);
      return;
    }
    if (buf == NULL) return;
    free(_jobSettings.buf);   // an older queued copy: this one replaces it
    memset(&_jobSettings, 0, sizeof(_jobSettings));
    _jobSettings.iKind = JOB_SETTINGS;
    strncpy(_jobSettings.strName, _strVmuSettings, sizeof(_jobSettings.strName) - 1);
    _jobSettings.buf = buf;
    _jobSettings.total = total;
    _jobSettings.ulAdler = ulAdler;
    _jobSettings.ulRaw = ulRaw;
    _jobSettings.ctVisited = ctVisited;
    _jobSettings.dev = dev;
    return;
  }
  if (bOK) {
    PutPayloadHeader(pPayload, KIND_SETTINGS, ulRaw, ulAdler);
    bOK = VmuWriteFile(_strVmuSettings, "Settings and controls", VMU_ICON_SETTINGS, pPayload,
                       PAYLOAD_HEADER + ulPacked);
  } else {
    dbgio_printf("SSDC: VMU: could not compress the settings (%lu B)\n", ulRaw);
  }
  free(pPayload);
  if (bOK) {
    _bSettingsKnown = 1;
    _ulSettingsAdler = ulAdler;
    _ulSettingsSize = ulRaw;
    _ctVisitedSaved = ctVisited;
  }
}

// ---------------------------------------------------------------------------
// Level-start checkpoint

static DCCheckpoint _cpToWrite;
int _bCheckpointDirty = 0;
DCCheckpoint _cpWritten;
int _bCheckpointWritten = 0;
static DCCheckpoint _cpPending;
static int _bCheckpointPending = 0;

extern "C" void DCCheckpoint_Store(const DCCheckpoint *pcp)
{
  if (_bCheckpointWritten && memcmp(pcp, &_cpWritten, sizeof(DCCheckpoint)) == 0) return;
  _cpToWrite = *pcp;
  _bCheckpointDirty = 1;
}

static void WriteCheckpoint(const DCCheckpoint *pcp, int bBehind)
{
  unsigned char aubPayload[PAYLOAD_HEADER + sizeof(DCCheckpoint)];
  memcpy(aubPayload + PAYLOAD_HEADER, pcp, sizeof(DCCheckpoint));
  PutPayloadHeader(aubPayload, KIND_CHECKPOINT, sizeof(DCCheckpoint),
                   adler32(adler32(0L, Z_NULL, 0), (const Bytef *)pcp, sizeof(DCCheckpoint)));
  // the long description shows the level and difficulty: "Sand Canyon - Normal"
  char strLevel[33];
  LevelNameFromFile(strLevel, sizeof(strLevel), pcp->level);
  const int iDifficulty = pcp->difficulty + 1;   // GD_TOURIST is -1
  char strDesc[48];
  if (iDifficulty >= 0 && iDifficulty < (int)(sizeof(_astrDifficulty) / sizeof(_astrDifficulty[0]))) {
    snprintf(strDesc, sizeof(strDesc), "%s - %s", strLevel, _astrDifficulty[iDifficulty]);
  } else {
    snprintf(strDesc, sizeof(strDesc), "%s", strLevel);
  }
  if (bBehind) {
    maple_device_t *dev = FindVmu();
    if (dev == NULL) {
      dbgio_printf("SSDC: VMU: no memory card found - %s not saved\n", _strVmuCheckpoint);
      return;
    }
    VmuJob job;
    memset(&job, 0, sizeof(job));
    job.buf = VmuBuildFile(_strVmuCheckpoint, strDesc, VMU_ICON_CHECKPOINT, aubPayload,
                           sizeof(aubPayload), &job.total);
    if (job.buf == NULL) return;
    job.iKind = JOB_CHECKPOINT;
    strncpy(job.strName, _strVmuCheckpoint, sizeof(job.strName) - 1);
    job.cp = *pcp;
    job.dev = dev;
    StartJob(&job);
    return;
  }
  if (VmuWriteFile(_strVmuCheckpoint, strDesc, VMU_ICON_CHECKPOINT, aubPayload, sizeof(aubPayload))) {
    _cpWritten = *pcp;
    _bCheckpointWritten = 1;
  }
}

// After a level-start checkpoint: flag a level reached that the VMU's
// settings don't list yet (or aren't already on their way to it)
static void CheckProgress(void)
{
  const int ctVisited = ListVisitedMarkers(NULL, CT_MAX_VISITED);
  if (ctVisited == _ctVisitedSaved) return;
  if (_jobSettings.iKind == JOB_SETTINGS && _jobSettings.ctVisited == ctVisited) return;
  if (_jobRunning.iKind == JOB_SETTINGS && _jobRunning.ctVisited == ctVisited) return;
  _bProgressChanged = 1;
}

// With no write going and the screens answered: the checkpoint first (Continue
// needs it), then queued settings.
static void StartQueuedJob(void)
{
  if (_bCheckpointDirty) {
    _bCheckpointDirty = 0;
    DCCheckpoint cp = _cpToWrite;
    WriteCheckpoint(&cp, 1);
    CheckProgress();
    if (_jobRunning.iKind != JOB_NONE) return;
  }
  if (_jobSettings.iKind != JOB_NONE) {
    StartJob(&_jobSettings);
  }
}

extern "C" void DCVmu_FinishWrites(void)
{
  VmuFinishWritesBehind();
}

// ---------------------------------------------------------------------------
// VMU screens. Each screen is drawn into a 48x32 picture (top-left first,
// leftmost pixel in the high bit of each byte) and sent to every VMU screen
// only when it changes.
//
// The sends don't wait for the VMU: KallistiOS's vmu_draw_lcd() blocks until
// the VMU answers, up to a maple frame (~16 ms) per VMU, which the game would
// lose every time a number changes. LcdQueue() does the same send and lets the
// maple interrupt unlock the frame when the answer comes. vmufs calls fail
// (no retry) while a frame is in flight, so the file code waits for the
// screens first (WaitLcdIdle).

int32_t dc_iVmuScreen = DC_VMU_SCREEN_STATUS;

enum { LCD_W = 48, LCD_H = 32, LCD_BYTES = LCD_W * LCD_H / 8 };

// 5x7 digits, one row per byte (low 5 bits, leftmost pixel in bit 4); 10 is '-'
static const unsigned char _aubDigits[11][7] = {
  {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},  // 0
  {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},  // 1
  {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},  // 2
  {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},  // 3
  {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},  // 4
  {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},  // 5
  {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},  // 6
  {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},  // 7
  {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},  // 8
  {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},  // 9
  {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00},  // -
};
enum { BIG_DASH = 10 };

// 3x5 letters and digits (leftmost pixel in bit 2); anything else is a space
static const char _strSmallChars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ%-!/:";
static const unsigned char _aubSmall[][5] = {
  {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,3,1,7}, {5,5,7,1,1},   // 0-4
  {7,4,7,1,7}, {7,4,7,5,7}, {7,1,2,2,2}, {7,5,7,5,7}, {7,5,7,1,7},   // 5-9
  {2,5,7,5,5}, {6,5,6,5,6}, {3,4,4,4,3}, {6,5,5,5,6}, {7,4,6,4,7},   // A-E
  {7,4,6,4,4}, {3,4,5,5,3}, {5,5,7,5,5}, {7,2,2,2,7}, {1,1,1,5,2},   // F-J
  {5,5,6,5,5}, {4,4,4,4,7}, {5,7,7,5,5}, {6,5,5,5,5}, {2,5,5,5,2},   // K-O
  {6,5,6,4,4}, {2,5,5,6,3}, {6,5,6,5,5}, {3,4,2,1,6}, {7,2,2,2,2},   // P-T
  {5,5,5,5,7}, {5,5,5,5,2}, {5,5,7,7,5}, {5,5,2,5,5}, {5,5,2,2,2},   // U-Y
  {7,1,2,4,7}, {5,1,2,4,5}, {0,0,7,0,0}, {2,2,2,0,2}, {1,1,2,4,4}, // Z % - ! /
  {0,2,0,2,0},                                                       // :
};

// icons, leftmost pixel in the highest of the 'w' bits
static const unsigned char _aubHeart[6]  = {0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08};   // 7x6
static const unsigned char _aubShield[6] = {0x1F, 0x11, 0x11, 0x11, 0x0A, 0x04};   // 5x6, hollow
static const unsigned char _aubBullet[7] = {0x2, 0x7, 0x7, 0x7, 0x7, 0x0, 0x7};    // 3x7

static void LcdSet(unsigned char *pub, int x, int y)
{
  if (x < 0 || x >= LCD_W || y < 0 || y >= LCD_H) return;
  pub[y * (LCD_W / 8) + x / 8] |= 0x80 >> (x % 8);
}

// one glyph of 'w' x 'h' pixels, each drawn as a 'scale' x 'scale' block
static void LcdGlyph(unsigned char *pub, const unsigned char *rows, int w, int h, int x0, int y0, int scale)
{
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      if (!((rows[y] >> (w - 1 - x)) & 1)) continue;
      for (int sy = 0; sy < scale; sy++) {
        for (int sx = 0; sx < scale; sx++) LcdSet(pub, x0 + x * scale + sx, y0 + y * scale + sy);
      }
    }
  }
}

// a glyph up to 16 pixels wide
static void LcdGlyph16(unsigned char *pub, const uint16_t *rows, int w, int h, int x0, int y0, int scale)
{
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      if (!((rows[y] >> (w - 1 - x)) & 1)) continue;
      for (int sy = 0; sy < scale; sy++) {
        for (int sx = 0; sx < scale; sx++) LcdSet(pub, x0 + x * scale + sx, y0 + y * scale + sy);
      }
    }
  }
}

// 11x8 envelope (NETRICSA message)
static const uint16_t _auwEnvelope[8] = {
  0x7FF, 0x603, 0x505, 0x489, 0x451, 0x421, 0x401, 0x7FF,
};

static void LcdRect(unsigned char *pub, int x0, int y0, int x1, int y1)
{
  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) LcdSet(pub, x, y);
  }
}

static int LcdTextWidth(const char *str, int scale)
{
  const int ct = (int)strlen(str);
  return ct > 0 ? ct * 4 * scale - scale : 0;
}

static void LcdText(unsigned char *pub, const char *str, int x, int y, int scale)
{
  for (; *str != '\0'; str++, x += 4 * scale) {
    char ch = *str;
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    const char *pch = strchr(_strSmallChars, ch);
    if (pch == NULL) continue;
    LcdGlyph(pub, _aubSmall[pch - _strSmallChars], 3, 5, x, y, scale);
  }
}

static void LcdTextCentred(unsigned char *pub, const char *str, int y, int scale)
{
  LcdText(pub, str, (LCD_W - LcdTextWidth(str, scale)) / 2, y, scale);
}

// digits of a number for the 5x7 font, last digit first; negative is "--"
static int NumberDigits(int value, int *aiDigits)
{
  int ct = 0;
  if (value < 0) {
    aiDigits[ct++] = BIG_DASH;
    aiDigits[ct++] = BIG_DASH;
    return ct;
  }
  if (value > 999) value = 999;
  do {
    aiDigits[ct++] = value % 10;
    value /= 10;
  } while (value > 0);
  return ct;
}

static int LcdNumberWidth(int value, int scale)
{
  int aiDigits[4];
  return NumberDigits(value, aiDigits) * 6 * scale - scale;
}

// a number in the 5x7 digits, its right edge at 'xRight'
static void LcdNumber(unsigned char *pub, int value, int xRight, int y, int scale)
{
  int aiDigits[4];
  const int ct = NumberDigits(value, aiDigits);
  int x = xRight + 1 - 5 * scale;
  for (int i = 0; i < ct; i++, x -= 6 * scale) LcdGlyph(pub, _aubDigits[aiDigits[i]], 5, 7, x, y, scale);
}

// --- the screens

static void DrawStatusScreen(unsigned char *pub, const DCVmuStatus *pst, int bBlinkOff)
{
  // health: heart and three big digits (blinking heart when low)
  if (!bBlinkOff) LcdGlyph(pub, _aubHeart, 7, 6, 1, 6, 1);
  LcdNumber(pub, pst->health, 47, 1, 2);
  // a dotted line
  for (int x = 0; x < LCD_W; x += 2) LcdSet(pub, x, 18);
  // armor after its shield on the left; the current weapon's ammo on the
  // right with a bullet just before it
  LcdGlyph(pub, _aubShield, 5, 6, 0, 23, 1);
  LcdNumber(pub, pst->armor, 7 + LcdNumberWidth(pst->armor, 1) - 1, 22, 1);
  LcdGlyph(pub, _aubBullet, 3, 7, LCD_W - LcdNumberWidth(pst->ammo, 1) - 5, 22, 1);
  LcdNumber(pub, pst->ammo, LCD_W - 1, 22, 1);
}

static void DrawLoadingScreen(unsigned char *pub, float fCompleted)
{
  if (!(fCompleted >= 0.0f)) fCompleted = 0.0f;   // also NaN
  if (fCompleted > 1.0f) fCompleted = 1.0f;
  LcdTextCentred(pub, "LOADING", 1, 1);
  // bar: outline, then the done part inside a 1-pixel gap
  LcdRect(pub, 2, 9, 45, 9);
  LcdRect(pub, 2, 16, 45, 16);
  LcdRect(pub, 2, 9, 2, 16);
  LcdRect(pub, 45, 9, 45, 16);
  const int pixDone = (int)(fCompleted * 40.0f + 0.5f);
  if (pixDone > 0) LcdRect(pub, 4, 11, 4 + pixDone - 1, 14);
  char strPercent[8];
  snprintf(strPercent, sizeof(strPercent), "%d%%", (int)(fCompleted * 100.0f + 0.5f));
  LcdTextCentred(pub, strPercent, 20, 2);
}

static void DrawSecretScreen(unsigned char *pub, int iFound, int iTotal)
{
  LcdTextCentred(pub, "SECRET", 3, 2);
  char str[16];
  if (iTotal > 0) {
    snprintf(str, sizeof(str), "%d/%d", iFound, iTotal);
  } else {
    snprintf(str, sizeof(str), "%d", iFound);
  }
  LcdTextCentred(pub, str, 18, 2);
}

static void DrawMessageScreen(unsigned char *pub)
{
  LcdGlyph16(pub, _auwEnvelope, 11, 8, (LCD_W - 22) / 2, 2, 2);
  LcdTextCentred(pub, "NETRICSA", 21, 1);
  LcdTextCentred(pub, "MESSAGE", 27, 1);
}

// a tombstone with RIP on it, and the level's kills
static void DrawDeathScreen(unsigned char *pub, int iKills)
{
  // stone: 18 wide, rounded top, on a base
  const int x0 = 2, x1 = 19, y0 = 3, y1 = 27;
  for (int x = x0 + 4; x <= x1 - 4; x++) LcdSet(pub, x, y0);
  LcdSet(pub, x0 + 2, y0 + 1); LcdSet(pub, x0 + 3, y0 + 1);
  LcdSet(pub, x1 - 2, y0 + 1); LcdSet(pub, x1 - 3, y0 + 1);
  LcdSet(pub, x0 + 1, y0 + 2); LcdSet(pub, x1 - 1, y0 + 2);
  LcdSet(pub, x0 + 1, y0 + 3); LcdSet(pub, x1 - 1, y0 + 3);
  LcdRect(pub, x0, y0 + 4, x0, y1);
  LcdRect(pub, x1, y0 + 4, x1, y1);
  LcdRect(pub, x0 - 2, y1 + 1, x1 + 2, y1 + 2);
  LcdText(pub, "RIP", x0 + 4, y0 + 7, 1);
  // a little cross under it
  LcdRect(pub, x0 + 9, y0 + 15, x0 + 9, y0 + 21);
  LcdRect(pub, x0 + 7, y0 + 17, x0 + 11, y0 + 17);
  // kills on the right
  LcdText(pub, "KILLS", 26, 6, 1);
  LcdNumber(pub, iKills, LCD_W - 1, 15, 1);
}

// boss fight: the boss's health, or how much of a counted wave is left
static void DrawBossScreen(unsigned char *pub, int iPercent, int iCount)
{
  if (iCount >= 0) {
    LcdTextCentred(pub, "LEFT", 2, 2);
  } else {
    LcdTextCentred(pub, "BOSS", 2, 2);
  }
  LcdRect(pub, 2, 15, 45, 15);
  LcdRect(pub, 2, 24, 45, 24);
  LcdRect(pub, 2, 15, 2, 24);
  LcdRect(pub, 45, 15, 45, 24);
  const int pixFill = (iPercent * 40 + 50) / 100;
  if (pixFill > 0) LcdRect(pub, 4, 17, 4 + pixFill - 1, 22);
  char str[16];
  if (iCount >= 0) {
    snprintf(str, sizeof(str), "%d", iCount);
  } else {
    snprintf(str, sizeof(str), "%d%%", iPercent);
  }
  LcdTextCentred(pub, str, 27, 1);
}

// --- the pause screen: level name (scrolling when too long), kills, secrets
// and time, from the last frame the player was drawn

static char _strLevelName[48] = "";
static int _bGameOn = 0;
static uint64_t _tmPauseStart = 0;   // when the pause screen came up (0: not up)

extern "C" void DCVmu_SetLevelName(const char *strName)
{
  if (strName == NULL || strncmp(strName, _strLevelName, sizeof(_strLevelName) - 1) == 0) return;
  strncpy(_strLevelName, strName, sizeof(_strLevelName) - 1);
  _strLevelName[sizeof(_strLevelName) - 1] = '\0';
}

extern "C" void DCVmu_SetGameOn(int bGameOn)
{
  _bGameOn = bGameOn;
}

// a label on the left, a value right-aligned
static void LcdStatLine(unsigned char *pub, const char *strLabel, const char *strValue, int y)
{
  LcdText(pub, strLabel, 0, y, 1);
  LcdText(pub, strValue, LCD_W - LcdTextWidth(strValue, 1), y, 1);
}

static void DrawPauseScreen(unsigned char *pub, const DCVmuStatus *pst, uint64_t msShown)
{
  // level name: centred, or scrolling right to left when it doesn't fit
  // (a second's wait at each end)
  const int pixName = LcdTextWidth(_strLevelName, 1);
  if (pixName <= LCD_W) {
    LcdTextCentred(pub, _strLevelName, 1, 1);
  } else {
    const int pixScroll = pixName - LCD_W;
    const int ctSteps = (pixScroll + 3) / 4;        // 4 pixels per update
    const int iCycle = ctSteps + 8;                 // + 4 updates' wait at each end
    int iStep = (int)((msShown / 250) % (uint64_t)iCycle) - 4;
    if (iStep < 0) iStep = 0;
    if (iStep > ctSteps) iStep = ctSteps;
    int x = -iStep * 4;
    if (x < -pixScroll) x = -pixScroll;
    LcdText(pub, _strLevelName, x, 1, 1);
  }
  for (int x = 0; x < LCD_W; x += 2) LcdSet(pub, x, 7);

  char str[16];
  snprintf(str, sizeof(str), "%d/%d", pst->kills > 999 ? 999 : pst->kills,
           pst->killsTotal > 999 ? 999 : pst->killsTotal);
  LcdStatLine(pub, "KILLS", str, 10);
  snprintf(str, sizeof(str), "%d/%d", pst->secrets, pst->secretsTotal);
  LcdStatLine(pub, "SECRETS", str, 18);
  int iSec = pst->levelSeconds > 0 ? pst->levelSeconds : 0;
  if (iSec >= 3600) {
    if (iSec > 9 * 3600 + 3599) iSec = 9 * 3600 + 3599;
    snprintf(str, sizeof(str), "%d:%02d:%02d", iSec / 3600, (iSec / 60) % 60, iSec % 60);
  } else {
    snprintf(str, sizeof(str), "%d:%02d", iSec / 60, iSec % 60);
  }
  LcdStatLine(pub, "TIME", str, 26);
}

static void DrawTitleScreen(unsigned char *pub)
{
  LcdTextCentred(pub, "SERIOUS", 2, 1);
  LcdTextCentred(pub, "SAM", 10, 3);
  LcdTextCentred(pub, DC_VMU_SHORT, 27, 1);
}

static void DrawFpsScreen(unsigned char *pub, int iFPS)
{
  if (iFPS > 99) iFPS = 99;
  if (iFPS < 0) iFPS = 0;
  // the number centred at double size, "FPS" under it
  const int pixNumber = iFPS >= 10 ? 22 : 10;
  LcdNumber(pub, iFPS, (LCD_W - pixNumber) / 2 + pixNumber - 1, 2, 2);
  LcdTextCentred(pub, "FPS", 20, 2);
}

// --- sending

// One frame buffer per VMU slot (ports A-D, slots 1-2). The maple driver
// copies it when it builds the next DMA list, so it must stay put until then.
enum { LCD_SLOTS = 4 * 2, LCD_FRAME_STRIDE = 64 };   // a frame is 2 + 48 words at most
static uint32_t _aulLcdFrames[LCD_SLOTS][LCD_FRAME_STRIDE] __attribute__((aligned(32)));
// The screen update in flight on each slot: when it was queued, and the maple
// vblank / DMA counters then (for the log if it goes unanswered).
typedef struct LcdInFlight {
  uint64_t tmQueued;   // 0: none in flight
  int iVbl, iDma;
  int bLogged;         // reported as late
} LcdInFlight;
static LcdInFlight _aifLcd[LCD_SLOTS];
enum { LCD_LATE_MS = 500 };

static int LcdSlot(const maple_device_t *dev)
{
  if (dev->port < 0 || dev->port > 3 || dev->unit < 1 || dev->unit > 2) return -1;
  return dev->port * 2 + dev->unit - 1;
}

static void LcdSentCallback(maple_state_t *st, maple_frame_t *frm)
{
  (void)st;
  maple_frame_unlock(frm);
}

static int IsOurLcdFrame(const maple_frame_t *pfrm, int iSlot)
{
  return pfrm->callback == LcdSentCallback && pfrm->send_buf == _aulLcdFrames[iSlot];
}

// Keeps track of the slot's screen update. Returns 1 if the VMU's frame is
// free.
//
// KallistiOS's maple DMA handler always answers a frame it has sent (calls
// its callback), even when the VMU has been pulled out (the answer is then
// "no response"), so a sent frame is never stuck for good and must not be
// touched: freeing it while the DMA has it is what vmu_draw_lcd()'s timeout
// does, and it lets the late answer unlock a frame queued again since. The
// only update that can wait forever is one never sent (UNSENT, still in the
// queue) if the maple vblank handler stops sending; that one is taken out of
// the queue after 500 ms (with interrupts off, so the handler can't be
// building a DMA list with it).
//
// Late updates are logged once each, with how many maple vblanks and DMAs
// ran meanwhile, to see why the VMU didn't answer.
static int LcdCheckSlot(maple_device_t *dev, uint64_t tmNow)
{
  maple_frame_t *pfrm = &dev->frame;
  const int iSlot = LcdSlot(dev);
  if (iSlot < 0) return pfrm->state == MAPLE_FRAME_VACANT;
  LcdInFlight &ifl = _aifLcd[iSlot];
  if (ifl.tmQueued == 0) return pfrm->state == MAPLE_FRAME_VACANT;
  const char chPort = (char)('A' + dev->port);
  if (pfrm->state == MAPLE_FRAME_VACANT || !IsOurLcdFrame(pfrm, iSlot)) {
    // answered (and maybe taken by someone else since)
    if (ifl.bLogged) {
      dbgio_printf("SSDC: VMU: screen update to %c%d answered after %u ms\n", chPort, dev->unit,
                   (unsigned)MsSince(ifl.tmQueued, tmNow));
    }
    ifl.tmQueued = 0;
    return pfrm->state == MAPLE_FRAME_VACANT;
  }
  if (MsSince(ifl.tmQueued, tmNow) < LCD_LATE_MS) return 0;

  int bTakenBack = 0;
  int iState, bQueued;
  const irq_mask_t mask = irq_disable();   // the maple interrupts can't touch it now
  iState = pfrm->state;
  bQueued = pfrm->queued;
  if (iState == MAPLE_FRAME_UNSENT && bQueued) {
    maple_queue_remove(pfrm);
    pfrm->state = MAPLE_FRAME_VACANT;
    bTakenBack = 1;
  }
  irq_restore(mask);

  if (!ifl.bLogged || bTakenBack) {
    dbgio_printf("SSDC: VMU: screen update to %c%d unanswered for %u ms: frame state %d%s; "
                 "since queued %d vblanks, %d maple DMAs, DMA %s%s\n",
                 chPort, dev->unit, (unsigned)MsSince(ifl.tmQueued, tmNow), iState, bQueued ? " (queued)" : "",
                 maple_state.vbl_cntr - ifl.iVbl, maple_state.dma_cntr - ifl.iDma,
                 maple_state.dma_in_progress ? "in progress" : "idle",
                 bTakenBack ? " - never sent, taken back" : " - waiting for the answer");
    ifl.bLogged = 1;
  }
  if (bTakenBack) ifl.tmQueued = 0;
  return bTakenBack;
}

// 1 if no screen update is in flight on any VMU. Doesn't wait.
static int LcdAllIdle(void)
{
  const uint64_t tmNow = NowMs();
  int bIdle = 1;
  for (int iDev = 0; ; iDev++) {
    maple_device_t *dev = maple_enum_type(iDev, MAPLE_FUNC_LCD);
    if (dev == NULL) break;
    if (!LcdCheckSlot(dev, tmNow)) bIdle = 0;
  }
  return bIdle;
}

// Before vmufs: wait for screen updates in flight (normally answered within
// a maple frame, ~16 ms). 0 if one is still in flight after 600 ms.
static int WaitLcdIdle(void)
{
  const uint64_t tmStart = NowMs();
  while (!LcdAllIdle()) {
    if (MsSince(tmStart, NowMs()) > LCD_LATE_MS + 100) {
      dbgio_printf("SSDC: VMU: a screen update is still on its way - VMU file access skipped\n");
      return 0;
    }
    thd_pass();
  }
  return 1;
}

// One maple command to a VMU without waiting for the answer: the function
// code, one argument word, then 'ctData' bytes. 0 if the VMU is busy.
static int VmuSend(maple_device_t *dev, int iCommand, uint32_t ulFunc, uint32_t ulArg,
                   const unsigned char *pubData, int ctData)
{
  const int iSlot = LcdSlot(dev);
  if (iSlot < 0) return 1;
  if (_bVmuFileBusy) return 0;
  const uint64_t tmNow = NowMs();
  if (!LcdCheckSlot(dev, tmNow)) return 0;
  if (maple_frame_lock(&dev->frame) < 0) return 0;
  uint32_t *pulFrame = _aulLcdFrames[iSlot];
  pulFrame[0] = ulFunc;
  pulFrame[1] = ulArg;
  if (ctData > 0) memcpy(pulFrame + 2, pubData, ctData);
  maple_frame_init(&dev->frame);
  dev->frame.cmd = iCommand;
  dev->frame.dst_port = dev->port;
  dev->frame.dst_unit = dev->unit;
  dev->frame.length = 2 + ctData / 4;
  dev->frame.callback = LcdSentCallback;
  dev->frame.send_buf = pulFrame;
  LcdInFlight &ifl = _aifLcd[iSlot];
  ifl.tmQueued = tmNow | 1;
  ifl.iVbl = maple_state.vbl_cntr;
  ifl.iDma = maple_state.dma_cntr;
  ifl.bLogged = 0;
  maple_queue_frame(&dev->frame);
  return 1;
}

// vmu_draw_lcd() without waiting for the answer
static int LcdQueue(maple_device_t *dev, const unsigned char *pubLcd)
{
  return VmuSend(dev, MAPLE_COMMAND_BWRITE, MAPLE_FUNC_LCD, 0 /* block / phase / partition */,
                 pubLcd, LCD_BYTES);
}

// vmu_beep_raw() without waiting for the answer. The tone plays until the
// next one; 0 stops it.
static int BeepQueue(maple_device_t *dev, uint32_t ulBeep)
{
  return VmuSend(dev, MAPLE_COMMAND_SETCOND, MAPLE_FUNC_CLOCK, ulBeep, NULL, 0);
}

static unsigned char _aubShown[LCD_BYTES];   // the picture on the screens
static int _bShownValid = 0;
static uint64_t _tmShown = 0;

static void ShowPicture(const unsigned char *pubImage)
{
  // the same picture is sent again every two seconds, for a VMU plugged in
  // since (it costs nothing: nothing waits for the answer)
  const uint64_t tmNow = NowMs();
  if (_bShownValid && MsSince(_tmShown, tmNow) < 2000 && memcmp(pubImage, _aubShown, LCD_BYTES) == 0) return;

  // the VMU takes the picture rotated 180 degrees (its first byte is the
  // bottom-right corner): reverse the bytes and the bits in each byte
  unsigned char aubLcd[LCD_BYTES];
  for (int i = 0; i < LCD_BYTES; i++) {
    unsigned char b = pubImage[i], r = 0;
    for (int bit = 0; bit < 8; bit++) r |= ((b >> bit) & 1) << (7 - bit);
    aubLcd[LCD_BYTES - 1 - i] = r;
  }
  int bAllSent = 1;
  for (int iDev = 0; ; iDev++) {
    maple_device_t *dev = maple_enum_type(iDev, MAPLE_FUNC_LCD);
    if (dev == NULL) break;
    if (!LcdQueue(dev, aubLcd)) bAllSent = 0;   // busy: again next frame
  }
  memcpy(_aubShown, pubImage, LCD_BYTES);
  _bShownValid = bAllSent;
  _tmShown = tmNow;
}

// --- what to show

static DCVmuStatus _stStatus;
static uint64_t _tmStatus = 0;        // when the player last sent its state (0: never)
static uint64_t _tmLoading = 0;       // when the loading bar was last drawn
static uint64_t _tmScreenDrawn = 0;   // when the play screen was last drawn

// --- tunes on the beeper: notes of a timer period (0: silence) and length

typedef struct BeepNote {
  unsigned char period;
  unsigned short ms;
} BeepNote;

// secret found: three notes going up
static const BeepNote _abnSecret[] = {{0xF0, 120}, {0xC0, 120}, {0x90, 300}};
// new NETRICSA message: two quick blips
static const BeepNote _abnMessage[] = {{0xA0, 120}, {0, 100}, {0xA0, 120}};
// Sam died: four notes going down
static const BeepNote _abnDeath[] = {{0x90, 220}, {0xB0, 220}, {0xD0, 220}, {0xFF, 600}};

static const BeepNote *_pbnTune = NULL;
static int _ctTuneNotes = 0;
static uint64_t _tmTune = 0;

static void PlayTune(const BeepNote *pbn, int ct, uint64_t tmNow)
{
  _pbnTune = pbn;
  _ctTuneNotes = ct;
  _tmTune = tmNow;
}

// the beeper's tone for the tune playing now (0 when none)
static uint32_t BeepTone(int iPeriod);
static uint32_t TuneBeep(uint64_t tmNow)
{
  if (_pbnTune == NULL) return 0;
  uint64_t ms = MsSince(_tmTune, tmNow);
  for (int i = 0; i < _ctTuneNotes; i++) {
    if (ms < _pbnTune[i].ms) return _pbnTune[i].period ? BeepTone(_pbnTune[i].period) : 0;
    ms -= _pbnTune[i].ms;
  }
  _pbnTune = NULL;   // finished
  return 0;
}

// --- events from the player's state

enum { VMU_EVENT_NONE, VMU_EVENT_SECRET, VMU_EVENT_MESSAGE };
enum { VMU_EVENT_MS = 2500 };   // how long an event screen stays
static int _iEvent = VMU_EVENT_NONE;
static uint64_t _tmEvent = 0;

extern "C" void DCVmu_SetStatus(const DCVmuStatus *pst)
{
  const uint64_t tmNow = NowMs();
  // compare with the last frame only when it was just now: after a load or
  // the menus the counts start over without any event
  if (_tmStatus != 0 && MsSince(_tmStatus, tmNow) < 700) {
    if (pst->dead && !_stStatus.dead) {
      PlayTune(_abnDeath, sizeof(_abnDeath) / sizeof(_abnDeath[0]), tmNow);
      _iEvent = VMU_EVENT_NONE;
    } else if (!pst->dead && pst->secrets > _stStatus.secrets) {
      _iEvent = VMU_EVENT_SECRET;
      _tmEvent = tmNow;
      PlayTune(_abnSecret, sizeof(_abnSecret) / sizeof(_abnSecret[0]), tmNow);
    } else if (!pst->dead && pst->unreadMessages > _stStatus.unreadMessages) {
      _iEvent = VMU_EVENT_MESSAGE;
      _tmEvent = tmNow;
      PlayTune(_abnMessage, sizeof(_abnMessage) / sizeof(_abnMessage[0]), tmNow);
    }
  }
  _stStatus = *pst;
  _tmStatus = tmNow | 1;
}

// --- the Kamikaze warning
//
// A screaming Beheaded Kamikaze charging a local player reports its distance
// each time it steers (Headman.es; every 0.5 s, every 0.1 s within 10 m).
// Within 50 m the VMU screens flash "AAAH!" and the distance, and the VMUs
// beep like a parking sensor: faster as it gets closer, nonstop within 6 m,
// alternating two pitches. The warning ends 800 ms after the last report
// (it blew up, died, or stopped charging).

int32_t dc_bVmuBeep = 1;

enum { KAMIKAZE_WARN_M = 50, KAMIKAZE_TIMEOUT_MS = 800 };
static float _fKamikazeDist = 0.0f;
static uint64_t _tmKamikaze = 0;        // last report (0: none)
static uint64_t _tmKamikazeStart = 0;   // when this warning started

extern "C" void DCVmu_KamikazeNear(float fDistance)
{
  if (!(fDistance >= 0.0f) || fDistance > KAMIKAZE_WARN_M) return;
  const uint64_t tmNow = NowMs();
  const int bActive = _tmKamikaze != 0 && MsSince(_tmKamikaze, tmNow) < KAMIKAZE_TIMEOUT_MS;
  if (!bActive) _tmKamikazeStart = tmNow;
  // with several of them the nearest counts: a farther one only replaces it
  // once the nearest has gone quiet for a moment
  if (!bActive || fDistance < _fKamikazeDist || MsSince(_tmKamikaze, tmNow) > 300) {
    _fKamikazeDist = fDistance;
  }
  _tmKamikaze = tmNow | 1;
}

static int KamikazeWarning(uint64_t tmNow)
{
  return _tmKamikaze != 0 && MsSince(_tmKamikaze, tmNow) < KAMIKAZE_TIMEOUT_MS;
}

// the beeper's tone: period in VMU timer ticks, 50% duty
static uint32_t BeepTone(int iPeriod)
{
  return (uint32_t)(((iPeriod - iPeriod / 2) << 8) | iPeriod);
}

// what the beepers should play now
static uint32_t KamikazeBeep(uint64_t tmNow)
{
  if (!dc_bVmuBeep || !KamikazeWarning(tmNow)) return 0;
  const uint64_t tmIn = MsSince(_tmKamikazeStart, tmNow);
  // 50 m: a beep every 800 ms ... 6 m and closer: nonstop, the pitch
  // wobbling every 120 ms
  const int msCycle = (int)(_fKamikazeDist * 16.0f);
  if (msCycle < 100) return BeepTone(((tmNow / 120) & 1) ? 0xD0 : 0xF0);
  const uint64_t iCycle = tmIn / (uint64_t)msCycle;
  if (tmIn % (uint64_t)msCycle >= (uint64_t)msCycle / 2) return 0;   // the quiet half
  return BeepTone((iCycle & 1) ? 0xD0 : 0xF0);
}

static uint32_t _aulBeepSent[LCD_SLOTS];   // what each VMU's beeper plays

static void UpdateBeepers(uint32_t ulBeep)
{
  for (int iDev = 0; ; iDev++) {
    maple_device_t *dev = maple_enum_type(iDev, MAPLE_FUNC_CLOCK);
    if (dev == NULL) break;
    const int iSlot = LcdSlot(dev);
    if (iSlot < 0 || _aulBeepSent[iSlot] == ulBeep) continue;
    if (BeepQueue(dev, ulBeep)) _aulBeepSent[iSlot] = ulBeep;   // busy: next frame
  }
}

static void DrawKamikazeScreen(unsigned char *pub, float fDistance, int bInverted)
{
  LcdTextCentred(pub, "AAAH!", 1, 2);
  // the distance in metres, under it
  const int iMetres = (int)(fDistance + 0.5f);
  const int pixNumber = LcdNumberWidth(iMetres, 2);
  const int x0 = (LCD_W - (pixNumber + 2 + 5)) / 2;
  LcdNumber(pub, iMetres, x0 + pixNumber - 1, 15, 2);
  LcdText(pub, "M", x0 + pixNumber + 2, 24, 1);
  if (bInverted) {
    for (int i = 0; i < LCD_BYTES; i++) pub[i] = (unsigned char)~pub[i];
  }
}

extern "C" void DCVmu_Loading(float fCompleted)
{
  // no beeping through a level load
  _tmKamikaze = 0;
  _pbnTune = NULL;
  _iEvent = VMU_EVENT_NONE;
  UpdateBeepers(0);
  if (dc_iVmuScreen == DC_VMU_SCREEN_OFF) return;
  // four times a second is plenty, but the start and the end always show
  const uint64_t tmNow = NowMs();
  if (fCompleted > 0.0f && fCompleted < 1.0f && MsSince(_tmLoading, tmNow) < 250) return;
  _tmLoading = tmNow | 1;
  unsigned char aubImage[LCD_BYTES];
  memset(aubImage, 0, sizeof(aubImage));
  DrawLoadingScreen(aubImage, fCompleted);
  ShowPicture(aubImage);
}

static uint64_t _tmFpsStart = 0;
static int _ctFpsFrames = 0;
static int _iFps = -1;

// counts frames; the frame rate is worked out twice a second
static void CountFrame(uint64_t tmNow)
{
  if (_tmFpsStart == 0) {
    _tmFpsStart = tmNow;
    return;
  }
  _ctFpsFrames++;
  const uint64_t tmElapsed = MsSince(_tmFpsStart, tmNow);
  if (tmElapsed < 500) return;
  _iFps = (int)((_ctFpsFrames * 1000ULL + tmElapsed / 2) / tmElapsed);
  _ctFpsFrames = 0;
  _tmFpsStart = tmNow;
}

static void UpdateScreens(void)
{
  const uint64_t tmNow = NowMs();
  CountFrame(tmNow);
  // the loading bar stays up until the game has drawn a second of frames
  if (_tmLoading != 0 && MsSince(_tmLoading, tmNow) < 1000) return;
  // the play screens change at most four times a second (a picture that
  // didn't get through, a VMU busy with a beep, goes again next frame)
  if (_bShownValid && MsSince(_tmScreenDrawn, tmNow) < 250) return;
  _tmScreenDrawn = tmNow;

  unsigned char aubImage[LCD_BYTES];
  memset(aubImage, 0, sizeof(aubImage));
  switch (dc_iVmuScreen) {
  case DC_VMU_SCREEN_OFF:
    break;   // blank
  case DC_VMU_SCREEN_FPS:
    if (KamikazeWarning(tmNow)) {
      DrawKamikazeScreen(aubImage, _fKamikazeDist, (tmNow / 250) & 1);
      break;
    }
    if (_iFps < 0) return;
    DrawFpsScreen(aubImage, _iFps);
    break;
  default: {
    const int bPlaying = _tmStatus != 0 && MsSince(_tmStatus, tmNow) < 700;
    if (bPlaying) _tmPauseStart = 0;
    if (_iEvent != VMU_EVENT_NONE && MsSince(_tmEvent, tmNow) >= VMU_EVENT_MS) _iEvent = VMU_EVENT_NONE;
    if (KamikazeWarning(tmNow)) {
      DrawKamikazeScreen(aubImage, _fKamikazeDist, (tmNow / 250) & 1);
    } else if (bPlaying && _stStatus.dead) {
      DrawDeathScreen(aubImage, _stStatus.kills);
    } else if (bPlaying && _iEvent == VMU_EVENT_SECRET) {
      DrawSecretScreen(aubImage, _stStatus.secrets, _stStatus.secretsTotal);
    } else if (bPlaying && _iEvent == VMU_EVENT_MESSAGE) {
      DrawMessageScreen(aubImage);
    } else if (bPlaying && _stStatus.bossPercent >= 0) {
      DrawBossScreen(aubImage, _stStatus.bossPercent, _stStatus.bossCount);
    } else if (!bPlaying && _bGameOn && _tmStatus != 0) {
      // a game is on but its player isn't drawn: paused, or the menu is up
      if (_tmPauseStart == 0) _tmPauseStart = tmNow | 1;
      DrawPauseScreen(aubImage, &_stStatus, MsSince(_tmPauseStart, tmNow));
    } else if (bPlaying) {
      // the heart blinks when health is low
      const int bLow = _stStatus.health > 0 && _stStatus.health <= 25;
      DrawStatusScreen(aubImage, &_stStatus, bLow && ((tmNow / 400) & 1));
    } else {
      DrawTitleScreen(aubImage);
    }
    break;
  }
  }
  ShowPicture(aubImage);
}

extern "C" int DCVmu_TakeProgressChanged(void)
{
  const int b = _bProgressChanged;
  _bProgressChanged = 0;
  return b;
}

// --- which VMUs are plugged in
//
// Each VMU (or VMU replacement: VM2, VMU Pro...) that appears in a controller
// is logged once with what it reports about itself: name, license text,
// function bits and the per-function data (memory card size, screen format).
// A newer device that identifies itself differently, or advertises more than
// a 48x32 mono screen, shows up here.

static int _abVmuSeen[LCD_SLOTS];
static uint64_t _tmDevicesChecked = 0;

// a fixed-size, space-padded device string, trimmed
static void DevString(char *strOut, int ctOut, const char *strField, int ctField)
{
  int ct = ctField < ctOut - 1 ? ctField : ctOut - 1;
  memcpy(strOut, strField, ct);
  while (ct > 0 && (strOut[ct - 1] == ' ' || strOut[ct - 1] == '\0')) ct--;
  strOut[ct] = '\0';
  for (int i = 0; i < ct; i++) {
    if (strOut[i] < 32 || strOut[i] > 126) strOut[i] = '?';
  }
}

static void CheckDevices(uint64_t tmNow)
{
  if (_tmDevicesChecked != 0 && MsSince(_tmDevicesChecked, tmNow) < 1000) return;
  _tmDevicesChecked = tmNow | 1;
  for (int iPort = 0; iPort < 4; iPort++) {
    for (int iUnit = 1; iUnit <= 2; iUnit++) {
      const int iSlot = iPort * 2 + iUnit - 1;
      maple_device_t *dev = maple_enum_dev(iPort, iUnit);
      if (dev == NULL) {
        _abVmuSeen[iSlot] = 0;
        continue;
      }
      if (_abVmuSeen[iSlot]) continue;
      _abVmuSeen[iSlot] = 1;
      const maple_devinfo_t &di = dev->info;
      char strName[32], strLicense[64];
      DevString(strName, sizeof(strName), di.product_name, sizeof(di.product_name));
      DevString(strLicense, sizeof(strLicense), di.product_license, sizeof(di.product_license));
      dbgio_printf("SSDC: VMU: %c%d is \"%s\" (\"%s\"), functions 0x%08lx, data 0x%08lx 0x%08lx 0x%08lx, "
                   "area 0x%02x, power %u/%u\n",
                   'A' + iPort, iUnit, strName, strLicense, (unsigned long)di.functions,
                   (unsigned long)di.function_data[0], (unsigned long)di.function_data[1],
                   (unsigned long)di.function_data[2], (unsigned)di.area_code,
                   (unsigned)di.standby_power, (unsigned)di.max_power);
    }
  }
}

extern "C" void DCVmu_Poll(void)
{
  CheckDevices(NowMs());
  // the checkpoint goes to the VMU once no screen update is in flight
  // (normally the next frame): no waiting in the game loop
  if (dc_bOptVmuWritesBehind) {
    if (!VmuWriteBehindBusy() && (_bCheckpointDirty || _jobSettings.iKind != JOB_NONE) && LcdAllIdle()) {
      StartQueuedJob();
    }
  } else if (_bCheckpointDirty && LcdAllIdle()) {
    _bCheckpointDirty = 0;
    DCCheckpoint cp = _cpToWrite;
    WriteCheckpoint(&cp, 0);
    // a level start is also when a new level is first reached (.vis)
    CheckProgress();
  }
  // A VMU takes one command at a time, so a beep and a picture can't both go
  // in the same frame. The beepers go first (their timing matters more),
  // except when a picture is still waiting from last frame: then it goes
  // first, so a tune changing note every frame can't hold the screen back.
  const uint64_t tmNow = NowMs();
  uint32_t ulBeep = KamikazeBeep(tmNow);
  const uint32_t ulTune = TuneBeep(tmNow);   // keeps the tune's clock going
  if (!KamikazeWarning(tmNow) && dc_bVmuBeep) ulBeep = ulTune;
  if (!_bShownValid) {
    UpdateScreens();
    UpdateBeepers(ulBeep);
  } else {
    UpdateBeepers(ulBeep);
    UpdateScreens();
  }
}

extern "C" int DCCheckpoint_Load(DCCheckpoint *pcp)
{
  unsigned char *pPayload = NULL;
  int ctPayload = 0;
  if (!VmuReadFile(_strVmuCheckpoint, &pPayload, &ctPayload)) return 0;
  unsigned long ulRaw = 0, ulAdler = 0;
  const int bOK = CheckPayloadHeader(pPayload, ctPayload, KIND_CHECKPOINT, &ulRaw, &ulAdler) &&
                  ulRaw == sizeof(DCCheckpoint) && ctPayload >= (int)(PAYLOAD_HEADER + ulRaw) &&
                  adler32(adler32(0L, Z_NULL, 0), pPayload + PAYLOAD_HEADER, ulRaw) == ulAdler;
  if (bOK) {
    memcpy(pcp, pPayload + PAYLOAD_HEADER, sizeof(DCCheckpoint));
    pcp->level[sizeof(pcp->level) - 1] = '\0';
    _cpWritten = *pcp;
    _bCheckpointWritten = 1;
    dbgio_printf("SSDC: VMU: checkpoint for %s, difficulty %d\n", pcp->level, pcp->difficulty);
  } else {
    dbgio_printf("SSDC: VMU: %s is from another version or damaged - ignored\n", _strVmuCheckpoint);
  }
  free(pPayload);
  return bOK;
}

extern "C" void DCCheckpoint_SetPending(const DCCheckpoint *pcp)
{
  _cpPending = *pcp;
  _bCheckpointPending = 1;
}

extern "C" void DCCheckpoint_ClearPending(void)
{
  _bCheckpointPending = 0;
}

extern "C" int DCCheckpoint_TakePending(const char *level, DCCheckpoint *pcp)
{
  if (!_bCheckpointPending) return 0;
  _bCheckpointPending = 0;
  if (strcasecmp(level, _cpPending.level) != 0) {
    dbgio_printf("SSDC: VMU: checkpoint is for %s, not %s - not applied\n", _cpPending.level, level);
    return 0;
  }
  *pcp = _cpPending;
  return 1;
}
