/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast user files: RAM disk path flattening, settings and level-start
// checkpoints on the VMU. See DCVmu.h.

#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include <arch/timer.h>
#include <kos/dbgio.h>

#include <Engine/zlib/zlib.h>
#include <Engine/Base/Dreamcast/DCVmu.h>

#ifdef FIRST_ENCOUNTER
#define DC_VMU_GAME  "SSAMTFE"
#define DC_VMU_TITLE "SERIOUS SAM TFE"
#else
#define DC_VMU_GAME  "SSAMTSE"
#define DC_VMU_TITLE "SERIOUS SAM TSE"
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

// 32x32 icon, 4 bits per pixel (left pixel in the high nibble), ARGB4444
// palette: "SS" in orange on dark red
static void DrawIcon(unsigned char *pal, unsigned char *icon)
{
  static const unsigned char aubS[8] = {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00};
  memset(pal, 0, 32);
  PutLE16(pal + 0, 0xF400);   // 0: dark red
  PutLE16(pal + 2, 0xFFA0);   // 1: orange
  memset(icon, 0, VMS_ICON);
  for (int y = 0; y < 32; y++) {
    for (int x = 0; x < 32; x++) {
      // two 8x8 glyphs, doubled to 16x16, in rows 8..23
      int c = 0;
      if (y >= 8 && y < 24) {
        const int gy = (y - 8) / 2;
        const int gx = (x % 16) / 2;
        c = (aubS[gy] >> (7 - gx)) & 1;
      }
      unsigned char &b = icon[y * 16 + x / 2];
      b |= (x & 1) ? c : (c << 4);
    }
  }
}

static maple_device_t *FindVmu(void)
{
  return maple_enum_type(0, MAPLE_FUNC_MEMCARD);
}

static uint64_t NowMs(void) { return timer_us_gettime64() / 1000; }

static int VmuWriteFile(const char *name, const char *descLong, const unsigned char *data, int size)
{
  maple_device_t *dev = FindVmu();
  if (dev == NULL) {
    dbgio_printf("SSDC: VMU: no memory card found - %s not saved\n", name);
    return 0;
  }
  const int total = VMS_HEADER + VMS_ICON + size;
  unsigned char *buf = (unsigned char *)calloc(1, total);
  if (buf == NULL) {
    dbgio_printf("SSDC: VMU: no RAM to build %s (%d B)\n", name, total);
    return 0;
  }
  PadText(buf + 0x00, 16, DC_VMU_TITLE);
  PadText(buf + 0x10, 32, descLong);
  PadText(buf + 0x30, 16, "SERIOUSSAMDC");
  PutLE16(buf + 0x40, 1);        // one icon frame
  PutLE16(buf + 0x42, 0);        // animation speed
  PutLE16(buf + 0x44, 0);        // no eyecatch
  PutLE16(buf + 0x46, 0);        // checksum, filled in below
  PutLE32(buf + 0x48, size);
  DrawIcon(buf + 0x60, buf + VMS_HEADER);
  memcpy(buf + VMS_HEADER + VMS_ICON, data, size);
  PutLE16(buf + 0x46, VmsCrc(buf, total));

  const uint64_t tmStart = NowMs();
  const int iResult = vmufs_write(dev, name, buf, total, VMUFS_OVERWRITE);
  free(buf);
  if (iResult < 0) {
    dbgio_printf("SSDC: VMU: writing %s (%d blocks) failed; %d blocks free on %c%d\n",
                 name, (total + 511) / 512, vmufs_free_blocks(dev), 'A' + dev->port, dev->unit);
    return 0;
  }
  dbgio_printf("SSDC: VMU: saved %s (%d blocks) on %c%d in %u ms\n", name, (total + 511) / 512,
               'A' + dev->port, dev->unit, (unsigned)(NowMs() - tmStart));
  return 1;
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
  if (vmufs_read(dev, name, &pvFile, &ctFile) < 0 || pvFile == NULL) {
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

static int _bSettingsKnown = 0;              // the VMU's settings match these:
static unsigned long _ulSettingsAdler = 0;
static unsigned long _ulSettingsSize = 0;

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
  int ctRestored = 0;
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
    } else {
      dbgio_printf("SSDC: VMU: could not write %s to the RAM disk\n", strPath);
    }
    i += ulSize;
  }
  free(pRaw);
  _bSettingsKnown = 1;
  _ulSettingsAdler = ulAdler;
  _ulSettingsSize = ulRaw;
  dbgio_printf("SSDC: VMU: restored %d settings files from %s\n", ctRestored, _strVmuSettings);
}

extern "C" void DCVmu_SaveSettings(void)
{
  // collect the files
  unsigned char *apData[CT_SETTINGS_FILES];
  long actData[CT_SETTINGS_FILES];
  unsigned long ulRaw = 1;   // the end marker
  for (int iFile = 0; iFile < CT_SETTINGS_FILES; iFile++) {
    char strPath[DC_RAMDISK_DIR_LEN + 256];
    if (!ReadWholeFile(RamUserPath(_astrSettingsFiles[iFile], strPath, sizeof(strPath)),
                       &apData[iFile], &actData[iFile])) {
      apData[iFile] = NULL;
      actData[iFile] = 0;
      continue;
    }
    ulRaw += 1 + strlen(_astrSettingsFiles[iFile]) + 4 + actData[iFile];
  }

  unsigned char *pRaw = (unsigned char *)malloc(ulRaw);
  unsigned long i = 0;
  if (pRaw != NULL) {
    for (int iFile = 0; iFile < CT_SETTINGS_FILES; iFile++) {
      if (apData[iFile] == NULL) continue;
      const unsigned ctName = (unsigned)strlen(_astrSettingsFiles[iFile]);
      pRaw[i++] = (unsigned char)ctName;
      memcpy(pRaw + i, _astrSettingsFiles[iFile], ctName);
      i += ctName;
      PutLE32(pRaw + i, actData[iFile]);
      i += 4;
      memcpy(pRaw + i, apData[iFile], actData[iFile]);
      i += actData[iFile];
    }
    pRaw[i++] = 0;
  }
  for (int iFile = 0; iFile < CT_SETTINGS_FILES; iFile++) free(apData[iFile]);
  if (pRaw == NULL) {
    dbgio_printf("SSDC: VMU: no RAM to collect the settings\n");
    return;
  }

  // skip the write if the VMU already has these settings
  const unsigned long ulAdler = adler32(adler32(0L, Z_NULL, 0), pRaw, ulRaw);
  if (_bSettingsKnown && ulAdler == _ulSettingsAdler && ulRaw == _ulSettingsSize) {
    free(pRaw);
    return;
  }

  unsigned long ulPacked = ulRaw + ulRaw / 100 + 64;
  unsigned char *pPayload = (unsigned char *)malloc(PAYLOAD_HEADER + ulPacked);
  int bOK = pPayload != NULL && Deflate(pRaw, ulRaw, pPayload + PAYLOAD_HEADER, &ulPacked);
  free(pRaw);
  if (bOK) {
    PutPayloadHeader(pPayload, KIND_SETTINGS, ulRaw, ulAdler);
    bOK = VmuWriteFile(_strVmuSettings, "Settings and controls", pPayload, PAYLOAD_HEADER + ulPacked);
  } else {
    dbgio_printf("SSDC: VMU: could not compress the settings (%lu B)\n", ulRaw);
  }
  free(pPayload);
  if (bOK) {
    _bSettingsKnown = 1;
    _ulSettingsAdler = ulAdler;
    _ulSettingsSize = ulRaw;
  }
}

// ---------------------------------------------------------------------------
// Level-start checkpoint

static DCCheckpoint _cpToWrite;
static int _bCheckpointDirty = 0;
static DCCheckpoint _cpWritten;
static int _bCheckpointWritten = 0;
static DCCheckpoint _cpPending;
static int _bCheckpointPending = 0;

extern "C" void DCCheckpoint_Store(const DCCheckpoint *pcp)
{
  if (_bCheckpointWritten && memcmp(pcp, &_cpWritten, sizeof(DCCheckpoint)) == 0) return;
  _cpToWrite = *pcp;
  _bCheckpointDirty = 1;
}

static void WriteCheckpoint(const DCCheckpoint *pcp)
{
  unsigned char aubPayload[PAYLOAD_HEADER + sizeof(DCCheckpoint)];
  memcpy(aubPayload + PAYLOAD_HEADER, pcp, sizeof(DCCheckpoint));
  PutPayloadHeader(aubPayload, KIND_CHECKPOINT, sizeof(DCCheckpoint),
                   adler32(adler32(0L, Z_NULL, 0), (const Bytef *)pcp, sizeof(DCCheckpoint)));
  // the long description shows the level's file name, e.g. "02_SandCanyon"
  const char *strLevel = strrchr(pcp->level, '/');
  strLevel = strLevel != NULL ? strLevel + 1 : pcp->level;
  char strDesc[40];
  snprintf(strDesc, sizeof(strDesc), "Start: %s", strLevel);
  char *pchExt = strrchr(strDesc, '.');
  if (pchExt != NULL) *pchExt = '\0';
  if (VmuWriteFile(_strVmuCheckpoint, strDesc, aubPayload, sizeof(aubPayload))) {
    _cpWritten = *pcp;
    _bCheckpointWritten = 1;
  }
}

// ---------------------------------------------------------------------------
// Frame rate on the VMU screens: big digits with "FPS" under them, refreshed
// twice a second and only sent when the number changes.

enum { LCD_W = 48, LCD_H = 32, LCD_BYTES = LCD_W * LCD_H / 8 };

// 5x7 digits, one row per byte (low 5 bits, leftmost pixel in bit 4)
static const unsigned char _aubDigits[10][7] = {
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
};
// 3x5 letters F, P, S (leftmost pixel in bit 2)
static const unsigned char _aubFPS[3][5] = {
  {0x7, 0x4, 0x6, 0x4, 0x4},  // F
  {0x6, 0x5, 0x6, 0x4, 0x4},  // P
  {0x3, 0x4, 0x2, 0x1, 0x6},  // S
};

// pixel (x, y) from the top-left, row-major with the leftmost pixel in the
// high bit of each byte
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

static void DrawFpsOnVmus(int iFPS)
{
  if (iFPS > 99) iFPS = 99;
  if (iFPS < 0) iFPS = 0;
  unsigned char aubImage[LCD_BYTES];
  memset(aubImage, 0, sizeof(aubImage));
  // the number: 5x7 digits at double size (10x14), centred, rows 2..15
  const int ctDigits = iFPS >= 10 ? 2 : 1;
  const int pixNumber = ctDigits * 10 + (ctDigits - 1) * 2;
  int x = (LCD_W - pixNumber) / 2;
  if (ctDigits == 2) {
    LcdGlyph(aubImage, _aubDigits[iFPS / 10], 5, 7, x, 2, 2);
    x += 12;
  }
  LcdGlyph(aubImage, _aubDigits[iFPS % 10], 5, 7, x, 2, 2);
  // "FPS": 3x5 letters at double size (6x10), centred, rows 20..29
  for (int i = 0; i < 3; i++) LcdGlyph(aubImage, _aubFPS[i], 3, 5, 10 + i * 10, 20, 2);

  // vmu_draw_lcd() takes the picture rotated 180 degrees (its first byte is
  // the bottom-right corner): reverse the bytes and the bits in each byte
  unsigned char aubLcd[LCD_BYTES] __attribute__((aligned(4)));
  for (int i = 0; i < LCD_BYTES; i++) {
    unsigned char b = aubImage[i], r = 0;
    for (int bit = 0; bit < 8; bit++) r |= ((b >> bit) & 1) << (7 - bit);
    aubLcd[LCD_BYTES - 1 - i] = r;
  }
  for (int iDev = 0; ; iDev++) {
    maple_device_t *dev = maple_enum_type(iDev, MAPLE_FUNC_LCD);
    if (dev == NULL) break;
    vmu_draw_lcd(dev, aubLcd);   // MAPLE_EAGAIN just means "next time"
  }
}

static uint64_t _tmFpsStart = 0;
static int _ctFpsFrames = 0;
static int _iFpsShown = -1;

static void UpdateVmuFps(void)
{
  const uint64_t tmNow = NowMs();
  if (_tmFpsStart == 0) {
    _tmFpsStart = tmNow;
    return;
  }
  _ctFpsFrames++;
  const uint64_t tmElapsed = tmNow - _tmFpsStart;
  if (tmElapsed < 500) return;
  const int iFPS = (int)((_ctFpsFrames * 1000ULL + tmElapsed / 2) / tmElapsed);
  _ctFpsFrames = 0;
  _tmFpsStart = tmNow;
  if (iFPS == _iFpsShown) return;
  _iFpsShown = iFPS;
  DrawFpsOnVmus(iFPS);
}

extern "C" void DCVmu_Poll(void)
{
  UpdateVmuFps();
  if (!_bCheckpointDirty) return;
  _bCheckpointDirty = 0;
  DCCheckpoint cp = _cpToWrite;
  WriteCheckpoint(&cp);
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
