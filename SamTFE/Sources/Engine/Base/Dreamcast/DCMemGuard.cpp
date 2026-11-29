/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast heap guard (debugging aid, enabled by DC_MEMGUARD in CMake).
//
// The game hangs and reboots because malloc's own bookkeeping gets damaged.
// This wraps every allocation in the program (the link uses -Wl,--wrap= for
// malloc, free, realloc, calloc and memalign, and replaces operator new and
// delete) so it can catch:
//
//  * writing past the end of a block (a marker after every block, checked
//    when the block is freed);
//  * writing to a block after freeing it (freed blocks are filled with a
//    pattern and held back for a while; the pattern is checked every frame);
//  * freeing a block twice, even long after the first free;
//  * freeing a pointer that never came from malloc at all.
//
// Each report names the code that allocated and freed the block, then halts.
// A walker (DCHeapCheck) also checks malloc's chunk list directly.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <new>
#include <arch/irq.h>
#include <kos/thread.h>

extern "C" {
int dbgio_printf(const char *fmt, ...);
void *__real_malloc(size_t size);
void  __real_free(void *p);
void *__wrap_malloc(size_t size);
void  __wrap_free(void *p);
void *__wrap_realloc(void *p, size_t size);
void *__wrap_calloc(size_t n, size_t size);
void *__wrap_memalign(size_t align, size_t size);
void *DCGuardAlloc(size_t size, void *pvCaller);
void  DCGuardCheckQuarantine(void);
void  DCHeapCheck(const char *strWhere, uint32_t ulCaller);
void *mm_sbrk(unsigned long increment);
}

#define MAGIC_LIVE     0x5A5AC0DEu   // in use
#define MAGIC_FREED    0xDEADF4EEu   // freed, held in quarantine
#define MAGIC_RELEASED 0x0DEAD0FFu   // freed and given back to malloc
#define TAIL_MAGIC     0xB0B0FACEu
#define FILL_BYTE      0xDD

// 32 bytes right before the user's pointer. malloc writes its free-list links
// into the first 8 bytes of a freed block, so the fields still needed after
// the block is released (magic, check) sit at the end.
struct GuardHeader {
  uint32_t reserved[2];  // malloc's fd/bk land here once released
  uint32_t caller;       // who allocated it
  uint32_t size;         // user size
  uint32_t offset;       // user pointer - pointer malloc returned
  uint32_t freer;        // who freed it
  uint32_t check;        // magic ^ caller ^ size ^ offset
  uint32_t magic;
};

static inline GuardHeader *HeaderOf(void *p) { return ((GuardHeader *)p) - 1; }
static inline unsigned char *TailOf(GuardHeader *ph) { return ((unsigned char *)(ph + 1)) + ph->size; }
static inline uint32_t CheckOf(GuardHeader *ph) { return ph->magic ^ ph->caller ^ ph->size ^ ph->offset; }
static inline void SetMagic(GuardHeader *ph, uint32_t magic) { ph->magic = magic; ph->check = CheckOf(ph); }

static inline uint32_t ReadTail(GuardHeader *ph)
{
  uint32_t ul;
  memcpy(&ul, TailOf(ph), 4);   // tail may be unaligned
  return ul;
}

static inline bool InRam(uintptr_t ul) { return ul >= 0x8c000000u && ul < 0x8d000000u; }

// KallistiOS sometimes hands out the uncached (P2, 0xAC...) alias of a block,
// e.g. for DMA buffers; look at blocks through the normal cached address
static inline void *ToP1(void *p)
{
  uintptr_t ul = (uintptr_t)p;
  if ((ul & 0xe0000000u) == 0xa0000000u) ul = (ul & 0x1fffffffu) | 0x80000000u;
  return (void *)ul;
}

// is p a pointer we handed out, currently in state 'magic'? (safe for any p)
static bool IsGuarded(void *p, uint32_t magic)
{
  uintptr_t ul = (uintptr_t)p;
  if ((ul & 3) != 0 || !InRam(ul - sizeof(GuardHeader)) || !InRam(ul)) return false;
  GuardHeader *ph = HeaderOf(p);
  return ph->magic == magic && ph->check == CheckOf(ph);
}

static void Halt(void)
{
  dbgio_printf("*** SSDC: heap guard halted the game. Run sh-elf-addr2line on the addresses above.\n");
  for (;;) thd_sleep(1000);
}

// ---------------------------------------------------------------- quarantine

#define QUARANTINE_SLOTS 512
#define QUARANTINE_BYTES (384 * 1024)
#define CHECK_LIMIT      4096   // bytes checked at each end of big blocks

static GuardHeader *_aphQ[QUARANTINE_SLOTS];
static int     _iqHead = 0, _ctq = 0;
static size_t  _slqBytes = 0;

// offset of the first modified byte, or -1 if the fill is intact
static long FindDamage(GuardHeader *ph)
{
  const unsigned char *pub = (const unsigned char *)(ph + 1);
  size_t sl = ph->size;
  size_t i;
  if (sl <= 2 * CHECK_LIMIT) {
    for (i = 0; i < sl; i++) if (pub[i] != FILL_BYTE) return (long)i;
  } else {
    for (i = 0; i < CHECK_LIMIT; i++) if (pub[i] != FILL_BYTE) return (long)i;
    for (i = sl - CHECK_LIMIT; i < sl; i++) if (pub[i] != FILL_BYTE) return (long)i;
  }
  return -1;
}

static void ReportUseAfterFree(GuardHeader *ph, long lOffset)
{
  const unsigned char *pub = (const unsigned char *)(ph + 1);
  dbgio_printf("\n*** SSDC: heap: USE AFTER FREE - block %p (%lu bytes) was written to after being freed\n",
               (void *)(ph + 1), (unsigned long)ph->size);
  dbgio_printf("*** SSDC:   allocated by %08lx, freed by %08lx, first changed byte at offset %ld (now %02x)\n",
               (unsigned long)ph->caller, (unsigned long)ph->freer, lOffset, (unsigned)pub[lOffset]);
  Halt();
}

// give a block back to malloc for real
static void Release(GuardHeader *ph)
{
  long lOffset = FindDamage(ph);
  if (lOffset >= 0) ReportUseAfterFree(ph, lOffset);
  SetMagic(ph, MAGIC_RELEASED);
  __real_free((unsigned char *)(ph + 1) - ph->offset);
}

static void Quarantine(GuardHeader *ph)
{
  memset(ph + 1, FILL_BYTE, ph->size);
  SetMagic(ph, MAGIC_FREED);

  GuardHeader *aphRelease[8];
  int ctRelease = 0;

  irq_mask_t old = irq_disable();
  while (ctRelease < 8 && _ctq > 0 &&
         (_ctq >= QUARANTINE_SLOTS || _slqBytes + ph->size > QUARANTINE_BYTES)) {
    int i = (_iqHead - _ctq + QUARANTINE_SLOTS) % QUARANTINE_SLOTS;
    aphRelease[ctRelease++] = _aphQ[i];
    _ctq--;
    _slqBytes -= _aphQ[i]->size;
  }
  bool bKeep = _ctq < QUARANTINE_SLOTS;
  if (bKeep) {
    _aphQ[_iqHead] = ph;
    _iqHead = (_iqHead + 1) % QUARANTINE_SLOTS;
    _ctq++;
    _slqBytes += ph->size;
  }
  irq_restore(old);

  for (int i = 0; i < ctRelease; i++) Release(aphRelease[i]);
  if (!bKeep) Release(ph);
}

// checks every quarantined block; called once per frame
void DCGuardCheckQuarantine(void)
{
  irq_mask_t old = irq_disable();
  int ct = _ctq;
  int iFirst = (_iqHead - _ctq + QUARANTINE_SLOTS) % QUARANTINE_SLOTS;
  for (int i = 0; i < ct; i++) {
    GuardHeader *ph = _aphQ[(iFirst + i) % QUARANTINE_SLOTS];
    long lOffset = FindDamage(ph);
    if (lOffset >= 0) {
      irq_restore(old);
      ReportUseAfterFree(ph, lOffset);
    }
  }
  irq_restore(old);
}

// ---------------------------------------------------------------- alloc/free

static uintptr_t _ulFirstChunk = 0;   // for the heap walker
static int _ctCalls = 0;

static inline void PeriodicCheck(void *pvCaller)
{
  if ((++_ctCalls & 63) == 0) DCHeapCheck("malloc/free from", (uint32_t)(uintptr_t)pvCaller);
}

static void *GuardAllocAligned(size_t size, size_t align, void *pvCaller)
{
  PeriodicCheck(pvCaller);
  if (align < 8) align = 8;
  size_t slExtra = (align > 8) ? align : 0;
  unsigned char *pubRaw = (unsigned char *)__real_malloc(sizeof(GuardHeader) + size + 4 + slExtra);
  if (pubRaw == NULL) {
    dbgio_printf("*** SSDC: heap: out of memory allocating %lu bytes (caller %08lx)\n",
                 (unsigned long)size, (unsigned long)(uintptr_t)pvCaller);
    return NULL;
  }
  if (_ulFirstChunk == 0) _ulFirstChunk = (uintptr_t)pubRaw - 8;
  uintptr_t ulUser = (uintptr_t)pubRaw + sizeof(GuardHeader);
  ulUser = (ulUser + align - 1) & ~(uintptr_t)(align - 1);
  GuardHeader *ph = HeaderOf((void *)ulUser);
  ph->caller = (uint32_t)(uintptr_t)pvCaller;
  ph->size = (uint32_t)size;
  ph->offset = (uint32_t)(ulUser - (uintptr_t)pubRaw);
  ph->freer = 0;
  SetMagic(ph, MAGIC_LIVE);
  uint32_t ulTail = TAIL_MAGIC;
  memcpy(TailOf(ph), &ulTail, 4);
  return (void *)ulUser;
}

void *DCGuardAlloc(size_t size, void *pvCaller)
{
  return GuardAllocAligned(size, 8, pvCaller);
}

static void ReportBadFree(const char *strWhat, void *p, void *pvFreer)
{
  dbgio_printf("\n*** SSDC: heap: %s %p, called from %08lx\n", strWhat, p, (unsigned long)(uintptr_t)pvFreer);
  uintptr_t ul = (uintptr_t)p;
  if ((ul & 3) == 0 && InRam(ul - sizeof(GuardHeader)) && InRam(ul)) {
    GuardHeader *ph = HeaderOf(p);
    dbgio_printf("*** SSDC:   (block was %lu bytes, allocated by %08lx, first freed by %08lx)\n",
                 (unsigned long)ph->size, (unsigned long)ph->caller, (unsigned long)ph->freer);
  }
  Halt();
}

static void GuardFree(void *p, void *pvFreer)
{
  if (p == NULL) return;
  p = ToP1(p);
  PeriodicCheck(pvFreer);
  if (!IsGuarded(p, MAGIC_LIVE)) {
    if (IsGuarded(p, MAGIC_FREED))    ReportBadFree("DOUBLE FREE (block still in quarantine)", p, pvFreer);
    if (IsGuarded(p, MAGIC_RELEASED)) ReportBadFree("DOUBLE FREE (block freed long ago)", p, pvFreer);
    ReportBadFree("FREE OF A POINTER THAT DID NOT COME FROM MALLOC", p, pvFreer);
  }
  GuardHeader *ph = HeaderOf(p);
  if (ReadTail(ph) != TAIL_MAGIC) {
    dbgio_printf("\n*** SSDC: heap: OVERFLOW - something wrote past the end of block %p (%lu bytes)\n",
                 p, (unsigned long)ph->size);
    dbgio_printf("*** SSDC:   allocated by %08lx, being freed by %08lx\n",
                 (unsigned long)ph->caller, (unsigned long)(uintptr_t)pvFreer);
    Halt();
  }
  ph->freer = (uint32_t)(uintptr_t)pvFreer;
  Quarantine(ph);
}

extern "C" void *__wrap_malloc(size_t size)
{
  return GuardAllocAligned(size, 8, __builtin_return_address(0));
}

extern "C" void *__wrap_memalign(size_t align, size_t size)
{
  return GuardAllocAligned(size, align, __builtin_return_address(0));
}

extern "C" void *__wrap_calloc(size_t n, size_t size)
{
  if (size != 0 && n > (size_t)-1 / size) return NULL;
  void *p = GuardAllocAligned(n * size, 8, __builtin_return_address(0));
  if (p != NULL) memset(p, 0, n * size);
  return p;
}

extern "C" void __wrap_free(void *p)
{
  GuardFree(p, __builtin_return_address(0));
}

extern "C" void *__wrap_realloc(void *p, size_t size)
{
  void *pvCaller = __builtin_return_address(0);
  if (p == NULL) return GuardAllocAligned(size, 8, pvCaller);
  if (size == 0) { GuardFree(p, pvCaller); return NULL; }
  p = ToP1(p);
  if (!IsGuarded(p, MAGIC_LIVE)) {
    if (IsGuarded(p, MAGIC_FREED) || IsGuarded(p, MAGIC_RELEASED)) {
      ReportBadFree("REALLOC OF A FREED BLOCK", p, pvCaller);
    }
    ReportBadFree("REALLOC OF A POINTER THAT DID NOT COME FROM MALLOC", p, pvCaller);
  }
  GuardHeader *ph = HeaderOf(p);
  void *pNew = GuardAllocAligned(size, 8, (void *)(uintptr_t)ph->caller);
  if (pNew == NULL) return NULL;
  memcpy(pNew, p, ph->size < size ? ph->size : size);
  GuardFree(p, pvCaller);
  return pNew;
}

// ---------------------------------------------------------------- new/delete

void *operator new(size_t size)
{
  void *p = GuardAllocAligned(size ? size : 1, 8, __builtin_return_address(0));
  if (p == NULL) Halt();
  return p;
}
void *operator new[](size_t size)
{
  void *p = GuardAllocAligned(size ? size : 1, 8, __builtin_return_address(0));
  if (p == NULL) Halt();
  return p;
}
void *operator new(size_t size, const std::nothrow_t &) noexcept
{
  return GuardAllocAligned(size ? size : 1, 8, __builtin_return_address(0));
}
void *operator new[](size_t size, const std::nothrow_t &) noexcept
{
  return GuardAllocAligned(size ? size : 1, 8, __builtin_return_address(0));
}
void operator delete(void *p) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete[](void *p) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete(void *p, size_t) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete[](void *p, size_t) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete(void *p, const std::nothrow_t &) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete[](void *p, const std::nothrow_t &) noexcept { GuardFree(p, __builtin_return_address(0)); }

// ---------------------------------------------------------------- heap walk
//
// Walks every malloc chunk and checks the bookkeeping KallistiOS's malloc
// (dlmalloc) keeps between blocks: sizes that add up, and free chunks whose
// list links point back at them. Runs every frame, at loading checkpoints and
// every 64 mallocs/frees. The first failure names where it ran, the last
// place that passed, and who owned the memory around the damage.

static const char *_strLastGood = "start";
static uint32_t    _ulLastGoodCaller = 0;
static bool        _bChecking = false;

static uintptr_t WalkHeap(uintptr_t *pulPrev, const char **pstrWhy)
{
  uintptr_t ulTop = (uintptr_t)mm_sbrk(0);
  uintptr_t p = _ulFirstChunk, pPrev = 0;
  if (p == 0) return 0;
  while (p + 16 <= ulTop) {
    uint32_t ulSize = ((uint32_t *)p)[1] & ~7u;
    if (ulSize < 16 || p + ulSize > ulTop) {
      *pulPrev = pPrev; *pstrWhy = "chunk size is garbage"; return p;
    }
    uintptr_t pNext = p + ulSize;
    if (pNext + 8 > ulTop) break;   // the top chunk
    bool bInUse = (((uint32_t *)pNext)[1] & 1u) != 0;
    if (!bInUse) {
      uint32_t fd = ((uint32_t *)p)[2], bk = ((uint32_t *)p)[3];
      if (((uint32_t *)pNext)[0] != ulSize) {
        *pulPrev = pPrev; *pstrWhy = "free chunk's size not repeated after it"; return p;
      }
      if (!InRam(fd) || ((uint32_t *)fd)[3] != p) {
        *pulPrev = pPrev; *pstrWhy = "free chunk's forward link (fd) is broken"; return p;
      }
      if (!InRam(bk) || ((uint32_t *)bk)[2] != p) {
        *pulPrev = pPrev; *pstrWhy = "free chunk's back link (bk) is broken"; return p;
      }
    }
    pPrev = p;
    p = pNext;
  }
  return 0;
}

static uintptr_t ChunkBefore(uintptr_t pTarget)
{
  uintptr_t ulTop = (uintptr_t)mm_sbrk(0);
  uintptr_t p = _ulFirstChunk, pPrev = 0;
  while (p != 0 && p + 16 <= ulTop && p < pTarget) {
    uint32_t ulSize = ((uint32_t *)p)[1] & ~7u;
    if (ulSize < 16) return 0;
    pPrev = p;
    p += ulSize;
  }
  return p == pTarget ? pPrev : 0;
}

static void DescribeChunk(const char *strName, uintptr_t p)
{
  if (p == 0) { dbgio_printf("*** SSDC:   %s: (none)\n", strName); return; }
  uint32_t *pul = (uint32_t *)p;
  dbgio_printf("*** SSDC:   %s chunk %08lx: words %08lx %08lx | %08lx %08lx %08lx %08lx\n", strName,
               (unsigned long)p, (unsigned long)pul[0], (unsigned long)pul[1], (unsigned long)pul[2],
               (unsigned long)pul[3], (unsigned long)pul[4], (unsigned long)pul[5]);
  // a plain block's user pointer sits right after the chunk header and ours
  void *pUser = (void *)(p + 8 + sizeof(GuardHeader));
  const char *strState = NULL;
  if (IsGuarded(pUser, MAGIC_LIVE)) strState = "live";
  else if (IsGuarded(pUser, MAGIC_FREED)) strState = "quarantined";
  else if (IsGuarded(pUser, MAGIC_RELEASED)) strState = "freed";
  if (strState != NULL) {
    GuardHeader *ph = HeaderOf(pUser);
    dbgio_printf("*** SSDC:     = %s block %p, %lu bytes, allocated by %08lx, freed by %08lx, tail %s\n",
                 strState, pUser, (unsigned long)ph->size, (unsigned long)ph->caller,
                 (unsigned long)ph->freer, ReadTail(ph) == TAIL_MAGIC ? "intact" : "OVERWRITTEN");
  }
}

static void DescribeLink(const char *strName, uint32_t ulLink)
{
  if (!InRam(ulLink)) { dbgio_printf("*** SSDC:   %s = %08lx (not even in RAM)\n", strName, (unsigned long)ulLink); return; }
  if (ulLink < _ulFirstChunk) {
    dbgio_printf("*** SSDC:   %s = %08lx (malloc's own bin list, outside the heap)\n", strName, (unsigned long)ulLink);
    return;
  }
  DescribeChunk(strName, ulLink);
  DescribeChunk("  physically before it", ChunkBefore(ulLink));
}

extern "C" void DCHeapCheck(const char *strWhere, uint32_t ulCaller)
{
  if (_bChecking) return;
  _bChecking = true;
  uintptr_t pPrev = 0;
  const char *strWhy = "";
  irq_mask_t old = irq_disable();
  uintptr_t pBad = WalkHeap(&pPrev, &strWhy);
  irq_restore(old);
  if (pBad != 0) {
    // another thread may have been half-way through a malloc: look again
    thd_sleep(20);
    old = irq_disable();
    pBad = WalkHeap(&pPrev, &strWhy);
    irq_restore(old);
  }
  if (pBad != 0) {
    dbgio_printf("\n*** SSDC: HEAP DAMAGED: %s\n", strWhy);
    dbgio_printf("*** SSDC:   found at: %s %08lx\n", strWhere, (unsigned long)ulCaller);
    dbgio_printf("*** SSDC:   last check that passed: %s %08lx\n", _strLastGood, (unsigned long)_ulLastGoodCaller);
    DescribeChunk("block before the damage", pPrev);
    DescribeChunk("damaged", pBad);
    DescribeLink("its fd", ((uint32_t *)pBad)[2]);
    DescribeLink("its bk", ((uint32_t *)pBad)[3]);
    Halt();
  }
  _strLastGood = strWhere;
  _ulLastGoodCaller = ulCaller;
  _bChecking = false;
}
