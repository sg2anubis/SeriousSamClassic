/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast heap guard (debugging aid, enabled by DC_MEMGUARD in CMake).
//
// The game was hanging inside malloc() itself, walking a free list that had
// been corrupted: something writes to memory it doesn't own. This catches the
// two usual culprits and names the code that allocated and freed the block:
//
//  * writing past the end of a block (overflow): every block gets a 16-byte
//    header and a 4-byte marker after it, checked when the block is freed;
//  * writing to a block after freeing it (use after free): freed blocks are
//    filled with a pattern and kept back ("quarantined") for a while; the
//    pattern is checked every frame and when the block is finally released.
//
// The link uses -Wl,--wrap=malloc etc., so every malloc/free in the program
// (engine, GLdc, KallistiOS, libstdc++) comes through here. operator new and
// delete are replaced too, so the caller recorded is the real call site.
// Blocks that didn't come from here (memalign) are recognised by their missing
// header and passed straight through.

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
void *__real_realloc(void *p, size_t size);
void *__real_calloc(size_t n, size_t size);
void *__wrap_malloc(size_t size);
void  __wrap_free(void *p);
void *__wrap_realloc(void *p, size_t size);
void *__wrap_calloc(size_t n, size_t size);
void *DCGuardAlloc(size_t size, void *pvCaller);
void  DCGuardCheckQuarantine(void);
}

#define MAGIC_LIVE  0x5A5AC0DEu
#define MAGIC_FREED 0xDEADF4EEu
#define TAIL_MAGIC  0xB0B0FACEu
#define FILL_BYTE   0xDD

struct GuardHeader {
  uint32_t magic;     // MAGIC_LIVE or MAGIC_FREED
  uint32_t size;      // user size
  uint32_t caller;    // who allocated it
  uint32_t check;     // magic ^ size ^ caller, to tell real headers from junk
};

static inline GuardHeader *HeaderOf(void *p) { return ((GuardHeader *)p) - 1; }
static inline unsigned char *TailOf(GuardHeader *ph) { return ((unsigned char *)(ph + 1)) + ph->size; }

static inline uint32_t ReadTail(GuardHeader *ph)
{
  uint32_t ul;
  memcpy(&ul, TailOf(ph), 4);   // tail may be unaligned
  return ul;
}

static inline bool IsGuarded(void *p, uint32_t magic)
{
  GuardHeader *ph = HeaderOf(p);
  return ph->magic == magic && ph->check == (ph->magic ^ ph->size ^ ph->caller);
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

struct QEntry { GuardHeader *ph; uint32_t freer; };
static QEntry  _aq[QUARANTINE_SLOTS];
static int     _iqHead = 0, _ctq = 0;
static size_t  _slqBytes = 0;

// returns the offset of the first modified byte, or -1 if the fill is intact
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

static void ReportUseAfterFree(GuardHeader *ph, uint32_t freer, long lOffset)
{
  const unsigned char *pub = (const unsigned char *)(ph + 1);
  dbgio_printf("\n*** SSDC: heap: USE AFTER FREE - block %p (%lu bytes) was written to after being freed\n",
               (void *)(ph + 1), (unsigned long)ph->size);
  dbgio_printf("*** SSDC:   allocated by %08lx, freed by %08lx, first changed byte at offset %ld (now %02x)\n",
               (unsigned long)ph->caller, (unsigned long)freer, lOffset, (unsigned)pub[lOffset]);
  Halt();
}

// release the oldest quarantined block (call with interrupts disabled; returns
// the block to free so the caller can free it after re-enabling them)
static GuardHeader *PopOldest(uint32_t *pfreer)
{
  int i = (_iqHead - _ctq + QUARANTINE_SLOTS) % QUARANTINE_SLOTS;
  GuardHeader *ph = _aq[i].ph;
  *pfreer = _aq[i].freer;
  _ctq--;
  _slqBytes -= ph->size;
  return ph;
}

static void Quarantine(GuardHeader *ph, uint32_t freer)
{
  memset(ph + 1, FILL_BYTE, ph->size);
  ph->magic = MAGIC_FREED;
  ph->check = ph->magic ^ ph->size ^ ph->caller;

  GuardHeader *aphRelease[8];
  uint32_t aulFreer[8];
  int ctRelease = 0;

  irq_mask_t old = irq_disable();
  while (ctRelease < 8 && _ctq > 0 &&
         (_ctq >= QUARANTINE_SLOTS || _slqBytes + ph->size > QUARANTINE_BYTES)) {
    aphRelease[ctRelease] = PopOldest(&aulFreer[ctRelease]);
    ctRelease++;
  }
  bool bKeep = _ctq < QUARANTINE_SLOTS;
  if (bKeep) {
    _aq[_iqHead].ph = ph;
    _aq[_iqHead].freer = freer;
    _iqHead = (_iqHead + 1) % QUARANTINE_SLOTS;
    _ctq++;
    _slqBytes += ph->size;
  }
  irq_restore(old);

  for (int i = 0; i < ctRelease; i++) {
    long lOffset = FindDamage(aphRelease[i]);
    if (lOffset >= 0) ReportUseAfterFree(aphRelease[i], aulFreer[i], lOffset);
    __real_free(aphRelease[i]);
  }
  if (!bKeep) {
    __real_free(ph);
  }
}

// checks every quarantined block; called once per frame
void DCGuardCheckQuarantine(void)
{
  irq_mask_t old = irq_disable();
  int ct = _ctq;
  int iFirst = (_iqHead - _ctq + QUARANTINE_SLOTS) % QUARANTINE_SLOTS;
  for (int i = 0; i < ct; i++) {
    QEntry &qe = _aq[(iFirst + i) % QUARANTINE_SLOTS];
    long lOffset = FindDamage(qe.ph);
    if (lOffset >= 0) {
      irq_restore(old);
      ReportUseAfterFree(qe.ph, qe.freer, lOffset);
    }
  }
  irq_restore(old);
}

// ---------------------------------------------------------------- alloc/free

void *DCGuardAlloc(size_t size, void *pvCaller)
{
  GuardHeader *ph = (GuardHeader *)__real_malloc(sizeof(GuardHeader) + size + 4);
  if (ph == NULL) {
    dbgio_printf("*** SSDC: heap: out of memory allocating %lu bytes (caller %08lx)\n",
                 (unsigned long)size, (unsigned long)(uintptr_t)pvCaller);
    return NULL;
  }
  ph->magic = MAGIC_LIVE;
  ph->size = (uint32_t)size;
  ph->caller = (uint32_t)(uintptr_t)pvCaller;
  ph->check = ph->magic ^ ph->size ^ ph->caller;
  uint32_t ulTail = TAIL_MAGIC;
  memcpy(TailOf(ph), &ulTail, 4);
  return ph + 1;
}

static void GuardFree(void *p, void *pvFreer)
{
  if (p == NULL) return;
  if (IsGuarded(p, MAGIC_FREED)) {
    GuardHeader *ph = HeaderOf(p);
    dbgio_printf("\n*** SSDC: heap: DOUBLE FREE of block %p (%lu bytes), allocated by %08lx, freed again by %08lx\n",
                 p, (unsigned long)ph->size, (unsigned long)ph->caller, (unsigned long)(uintptr_t)pvFreer);
    Halt();
  }
  if (!IsGuarded(p, MAGIC_LIVE)) {
    __real_free(p);   // not ours (memalign etc.)
    return;
  }
  GuardHeader *ph = HeaderOf(p);
  if (ReadTail(ph) != TAIL_MAGIC) {
    dbgio_printf("\n*** SSDC: heap: OVERFLOW - something wrote past the end of block %p (%lu bytes)\n",
                 p, (unsigned long)ph->size);
    dbgio_printf("*** SSDC:   allocated by %08lx, being freed by %08lx\n",
                 (unsigned long)ph->caller, (unsigned long)(uintptr_t)pvFreer);
    Halt();
  }
  Quarantine(ph, (uint32_t)(uintptr_t)pvFreer);
}

extern "C" void *__wrap_malloc(size_t size)
{
  return DCGuardAlloc(size, __builtin_return_address(0));
}

extern "C" void *__wrap_calloc(size_t n, size_t size)
{
  if (size != 0 && n > (size_t)-1 / size) return NULL;
  void *p = DCGuardAlloc(n * size, __builtin_return_address(0));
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
  if (p == NULL) return DCGuardAlloc(size, pvCaller);
  if (size == 0) { GuardFree(p, pvCaller); return NULL; }
  if (!IsGuarded(p, MAGIC_LIVE)) {
    if (IsGuarded(p, MAGIC_FREED)) {
      dbgio_printf("\n*** SSDC: heap: REALLOC OF FREED block %p, called from %08lx\n",
                   p, (unsigned long)(uintptr_t)pvCaller);
      Halt();
    }
    return __real_realloc(p, size);
  }
  GuardHeader *ph = HeaderOf(p);
  void *pNew = DCGuardAlloc(size, (void *)(uintptr_t)ph->caller);
  if (pNew == NULL) return NULL;
  memcpy(pNew, p, ph->size < size ? ph->size : size);
  GuardFree(p, pvCaller);
  return pNew;
}

// ---------------------------------------------------------------- new/delete

void *operator new(size_t size)
{
  void *p = DCGuardAlloc(size ? size : 1, __builtin_return_address(0));
  if (p == NULL) Halt();
  return p;
}
void *operator new[](size_t size)
{
  void *p = DCGuardAlloc(size ? size : 1, __builtin_return_address(0));
  if (p == NULL) Halt();
  return p;
}
void *operator new(size_t size, const std::nothrow_t &) noexcept
{
  return DCGuardAlloc(size ? size : 1, __builtin_return_address(0));
}
void *operator new[](size_t size, const std::nothrow_t &) noexcept
{
  return DCGuardAlloc(size ? size : 1, __builtin_return_address(0));
}
void operator delete(void *p) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete[](void *p) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete(void *p, size_t) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete[](void *p, size_t) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete(void *p, const std::nothrow_t &) noexcept { GuardFree(p, __builtin_return_address(0)); }
void operator delete[](void *p, const std::nothrow_t &) noexcept { GuardFree(p, __builtin_return_address(0)); }
