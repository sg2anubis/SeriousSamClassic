/* Shared filename pool: see DCFilenamePool.h.
 *
 * One open-addressed table (linear probing, power-of-two size, at most 3/4
 * full) holds a pointer to every pooled string, placed by the hash of its
 * bytes. Acquire looks the text up and adds a reference or a new entry;
 * Release finds the pointer by hashing the text it points to, drops a
 * reference and, at zero, removes the entry (backward-shift delete, so no
 * tombstones) and frees it. The game thread is the only user of CTString
 * filenames, so there is no lock.
 *
 * Counts for the log and the harness: dc_ctFilenamePoolEntries (distinct
 * strings), dc_ctFilenamePoolRefs (references), dc_ctFilenamePoolBytes
 * (bytes in pooled blocks, header included), dc_ctFilenamePoolTableBytes.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "DCFilenamePool.h"

extern "C" int dc_bOptSharedFilenames;   // DCPosix.cpp: "sharedfilenames"

extern "C" {
unsigned dc_ctFilenamePoolEntries = 0;
unsigned dc_ctFilenamePoolRefs = 0;
unsigned dc_ctFilenamePoolBytes = 0;
unsigned dc_ctFilenamePoolTableBytes = 0;
}

enum { POOL_MAX_REFS = 0xFFFF };   // a string this popular is kept for good

static char **_apTable = NULL;
static unsigned _ctSlots = 0;      // power of two, or 0 before first use

static inline uint32_t HashText(const char *s)
{
  uint32_t h = 2166136261u;        // FNV-1a over the bytes, as the census compared them
  while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
  return h;
}

static inline unsigned Refs(const char *p)
{
  return (unsigned)(unsigned char)p[-4] | ((unsigned)(unsigned char)p[-3] << 8);
}
static inline void SetRefs(char *p, unsigned n)
{
  p[-4] = (char)(n & 0xFF);
  p[-3] = (char)(n >> 8);
}

static int Grow(void)
{
  const unsigned ctNew = _ctSlots ? _ctSlots * 2 : 1024;
  char **apNew = (char **)calloc(ctNew, sizeof(char *));
  if (apNew == NULL) return 0;
  for (unsigned i = 0; i < _ctSlots; i++) {
    char *p = _apTable[i];
    if (p == NULL) continue;
    unsigned j = HashText(p) & (ctNew - 1);
    while (apNew[j] != NULL) j = (j + 1) & (ctNew - 1);
    apNew[j] = p;
  }
  free(_apTable);
  _apTable = apNew;
  _ctSlots = ctNew;
  dc_ctFilenamePoolTableBytes = ctNew * sizeof(char *);
  return 1;
}

// table slot holding exactly this pointer, or -1
static int FindPointer(const char *p)
{
  if (_ctSlots == 0) return -1;
  for (unsigned i = HashText(p) & (_ctSlots - 1); _apTable[i] != NULL; i = (i + 1) & (_ctSlots - 1)) {
    if (_apTable[i] == p) return (int)i;
  }
  return -1;
}

extern "C" char *DCFilenamePool_Acquire(const char *text)
{
  if (!dc_bOptSharedFilenames || text[0] == 0) return NULL;
  // (a filename copied from a pooled one finds its own entry: same pointer)
  if ((dc_ctFilenamePoolEntries + 1) * 4 > _ctSlots * 3 && !Grow()) return NULL;
  unsigned i = HashText(text) & (_ctSlots - 1);
  for (; _apTable[i] != NULL; i = (i + 1) & (_ctSlots - 1)) {
    char *p = _apTable[i];
    if (strcmp(p, text) == 0) {
      const unsigned n = Refs(p);
      if (n < POOL_MAX_REFS) { SetRefs(p, n + 1); dc_ctFilenamePoolRefs++; }
      return p;
    }
  }
  const size_t ctLen = strlen(text);
  char *pchBlock = (char *)malloc(ctLen + 5);
  if (pchBlock == NULL) return NULL;
  char *p = pchBlock + 4;
  memcpy(p, text, ctLen + 1);
  SetRefs(p, 1);
  p[-2] = (char)0xF7;
  p[-1] = (char)0x5E;
  _apTable[i] = p;
  dc_ctFilenamePoolEntries++;
  dc_ctFilenamePoolRefs++;
  dc_ctFilenamePoolBytes += (unsigned)(ctLen + 5);
  return p;
}

extern "C" int DCFilenamePool_Release(char *p)
{
  const int iFound = FindPointer(p);
  if (iFound < 0) return 0;            // the magic bytes were a coincidence
  const unsigned i = (unsigned)iFound;
  const unsigned n = Refs(p);
  if (n == POOL_MAX_REFS) return 1;    // kept for good
  dc_ctFilenamePoolRefs--;
  if (n > 1) { SetRefs(p, n - 1); return 1; }
  // last reference: take it out of the table, closing the gap behind it
  unsigned iHole = i;
  for (unsigned j = (i + 1) & (_ctSlots - 1); _apTable[j] != NULL; j = (j + 1) & (_ctSlots - 1)) {
    const unsigned iHome = HashText(_apTable[j]) & (_ctSlots - 1);
    // move the entry back if its home is not inside (iHole, j]
    const int bInside = (iHole <= j) ? (iHole < iHome && iHome <= j)
                                     : (iHole < iHome || iHome <= j);
    if (!bInside) { _apTable[iHole] = _apTable[j]; iHole = j; }
  }
  _apTable[iHole] = NULL;
  dc_ctFilenamePoolEntries--;
  dc_ctFilenamePoolBytes -= (unsigned)(strlen(p) + 5);
  p[-2] = 0;   // no stale magic for whoever gets this memory next
  free(p - 4);
  return 1;
}
