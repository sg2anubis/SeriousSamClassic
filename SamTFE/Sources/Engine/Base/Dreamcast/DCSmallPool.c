/* Small-block pool: allocations of 1-64 bytes kept in their own pages.
 *
 * Why: at the Karnak temple the heap had 134,944 B free in 538 pieces and
 * still couldn't give the minigun one 52,920 B frame array. 51,409 live
 * blocks of 64 B or less (77% of them born during the level load) sit
 * between the big blocks and stop the holes from merging. Here those small
 * blocks live packed in chunks of their own instead, so the rest of the heap keeps
 * big, mergeable holes. Sizing: benchmarks/karnak-small-block-pool-sizing.md.
 *
 * How it hooks in: the link wraps malloc/free/realloc/calloc/memalign
 * (-Wl,--wrap=..., like the heap guard and the allocation trace), so every
 * allocation in the program - engine, operator new, newlib, KOS, GLdc -
 * goes through here. That matters for the free side: a block can be made by
 * one path and freed by another, and a pool slot handed to the real free()
 * would corrupt the heap. Here a free first looks the address up in a page
 * bitmap (one bit per 4 KB page of RAM): set means a pool page, otherwise
 * the block goes to the real allocator as before.
 *
 * Layout: a chunk is 4, 16 or 64 KB from the real allocator (memalign 4096),
 * split into pages of 4 KB. A page serves one size class (8, 16, ... 64 B):
 * a 32 B header, then slots. Free slots form a list threaded through the
 * slots themselves; slots never used yet are handed out by a bump index so
 * a new page costs nothing to set up. Each class keeps a list of pages with
 * room. A page that empties goes back to its chunk (one empty page per class
 * is kept, so a block made and freed every frame doesn't take and return a
 * page every frame), and a chunk whose pages are all back is freed.
 *
 * Switch: "smallblockpool" in DCOPTS.TXT. Off, every call passes straight
 * to the real allocator. Blocks made before the switch was read stay in the
 * real heap; that is fine, since the bitmap tells the two kinds apart.
 * Same contract as the real malloc: 8-byte alignment, malloc(0) and
 * memalign go to the real allocator, realloc(p, 0) frees and returns NULL.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef DC_SMALLPOOL_HOST_TEST
/* host unit test (dreamcast/tests/small_pool_test.c) supplies these */
typedef int irq_mask_t;
static irq_mask_t irq_disable(void) { return 0; }
static void irq_restore(irq_mask_t m) { (void)m; }
extern uintptr_t dc_smallPoolRamBase;
#define DC_POOL_RAM_BASE dc_smallPoolRamBase
#else
#include <arch/irq.h>
#define DC_POOL_RAM_BASE ((uintptr_t)0x8c000000u)
#endif

void *__real_malloc(size_t size);
void *__real_realloc(void *previous, size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_memalign(size_t alignment, size_t size);
void __real_free(void *pointer);

extern int dc_bOptSmallBlockPool;   /* DCPosix.cpp: "smallblockpool" */
/* Chunk size: "smallblockpool" 64 KB, "smallblockpool=16" or "=4". Smaller
 * chunks go back to the real heap sooner (a 4 KB chunk is one page, freed as
 * soon as its last block is), at the cost of more memalign calls. Read once,
 * when the first chunk is made. */
extern int dc_iSmallPoolChunkKB;

enum {
  POOL_MAX_SIZE   = 64,
  POOL_CLASSES    = 8,                 /* 8, 16, ... 64 B */
  POOL_PAGE       = 4096,
  POOL_PAGE_SHIFT = 12,
  POOL_MAX_CHUNK_PAGES = 16,           /* 64 KB chunks at most (freePages is 16 bits) */
  POOL_MAX_CHUNKS = 1024,              /* 4 MB of 4 KB chunks, then real malloc */
  POOL_HEADER     = 32,
  POOL_RAM_SIZE   = 32 * 1024 * 1024,  /* covers the 32 MB dev consoles/emulators */
  POOL_RAM_PAGES  = POOL_RAM_SIZE / POOL_PAGE,
};

typedef struct PoolPage {
  struct PoolPage *next, *prev;   /* in its class's list of pages with room */
  void *freeList;                 /* freed slots, linked through the slots */
  uint16_t used;                  /* slots handed out */
  uint16_t bump;                  /* slots ever handed out from the top */
  uint16_t capacity;
  uint16_t cls : 3;               /* size class */
  uint16_t chunk : 13;            /* index in _aChunks */
} PoolPage;
typedef char PoolChunkIndexFits[POOL_MAX_CHUNKS <= 8192 ? 1 : -1];
typedef char PoolPageHeaderFits[sizeof(PoolPage) <= POOL_HEADER ? 1 : -1];

typedef struct PoolChunk {
  uint8_t *base;                  /* NULL: slot unused */
  uint16_t freePages;             /* bit i set: page i is not in use */
} PoolChunk;

/* Exported for the Flycast memory harness and the log: a pool slot has no
 * allocator chunk header, so the harness must check this bitmap first. */
volatile uint32_t dc_smallPoolPageMap[POOL_RAM_PAGES / 32];
volatile uint32_t dc_smallPoolLive[POOL_CLASSES];     /* live slots per class */
volatile uint32_t dc_smallPoolPages[POOL_CLASSES];    /* pages per class */
volatile uint32_t dc_smallPoolChunks;                 /* chunks held now */
volatile uint32_t dc_smallPoolPeakChunks;
volatile uint32_t dc_smallPoolChunksFreed;
volatile uint32_t dc_smallPoolFallbacks;
static unsigned _ctChunkPages;                         /* pages per chunk, set at first chunk */
static unsigned _ctChunksWithFree;                     /* chunks with an unused page */
static unsigned _iFreeSlotHint;                        /* where AddChunk starts looking */              /* <=64 B requests the pool couldn't take */

static PoolChunk _aChunks[POOL_MAX_CHUNKS];
static PoolPage *_apPartial[POOL_CLASSES];            /* pages with a free slot */
static uint8_t _actEmptyKept[POOL_CLASSES];           /* empty pages kept in that list */

static inline int ClassOf(size_t size) { return (int)((size - 1) >> 3); }
static inline size_t ClassSize(int cls) { return (size_t)(cls + 1) << 3; }

static inline int PageIndex(const void *p, uintptr_t *pIndex)
{
  const uintptr_t off = (uintptr_t)p - DC_POOL_RAM_BASE;   /* wraps if below */
  if (off >= (uintptr_t)POOL_RAM_SIZE) return 0;
  *pIndex = off >> POOL_PAGE_SHIFT;
  return 1;
}

static inline int IsPoolPointer(const void *p)
{
  uintptr_t i;
  if (!PageIndex(p, &i)) return 0;
  return (dc_smallPoolPageMap[i >> 5] >> (i & 31)) & 1;
}

static inline void MarkPage(const void *page, int on)
{
  uintptr_t i;
  if (!PageIndex(page, &i)) return;
  if (on) dc_smallPoolPageMap[i >> 5] |= 1u << (i & 31);
  else    dc_smallPoolPageMap[i >> 5] &= ~(1u << (i & 31));
}

static inline PoolPage *PageOf(const void *p)
{
  return (PoolPage *)((uintptr_t)p & ~(uintptr_t)(POOL_PAGE - 1));
}

static void ListRemove(PoolPage *pg)
{
  if (pg->prev) pg->prev->next = pg->next; else _apPartial[pg->cls] = pg->next;
  if (pg->next) pg->next->prev = pg->prev;
  pg->next = pg->prev = NULL;
}

static void ListPush(PoolPage *pg)
{
  pg->prev = NULL;
  pg->next = _apPartial[pg->cls];
  if (pg->next) pg->next->prev = pg;
  _apPartial[pg->cls] = pg;
}

/* A free page from the chunk with the fewest free pages, so lightly used
 * chunks get the chance to empty and go back. Called with interrupts off. */
static PoolPage *TakePage(int cls)
{
  if (_ctChunksWithFree == 0) return NULL;   /* always so with one-page chunks */
  int iBest = -1, ctBest = POOL_MAX_CHUNK_PAGES + 1;
  for (int i = 0; i < POOL_MAX_CHUNKS; i++) {
    if (_aChunks[i].base == NULL || _aChunks[i].freePages == 0) continue;
    const int ct = __builtin_popcount(_aChunks[i].freePages);
    if (ct < ctBest) { ctBest = ct; iBest = i; }
  }
  if (iBest < 0) return NULL;
  PoolChunk *pc = &_aChunks[iBest];
  const int iPage = __builtin_ctz(pc->freePages);
  pc->freePages &= (uint16_t)~(1u << iPage);
  if (pc->freePages == 0) _ctChunksWithFree--;
  PoolPage *pg = (PoolPage *)(pc->base + (size_t)iPage * POOL_PAGE);
  pg->next = pg->prev = NULL;
  pg->freeList = NULL;
  pg->used = 0;
  pg->bump = 0;
  pg->cls = (uint8_t)cls;
  pg->chunk = (uint16_t)iBest;   /* 13-bit field: up to 1024 chunks (a uint8_t cast wrapped at 256) */
  pg->capacity = (uint16_t)((POOL_PAGE - POOL_HEADER) / ClassSize(cls));
  MarkPage(pg, 1);
  dc_smallPoolPages[cls]++;
  return pg;
}

/* Give a page back to its chunk; returns the chunk's memory if the whole
 * chunk is now free (the caller frees it with interrupts back on). */
static void *ReturnPage(PoolPage *pg)
{
  PoolChunk *pc = &_aChunks[pg->chunk];
  const int iPage = (int)(((uint8_t *)pg - pc->base) / POOL_PAGE);
  MarkPage(pg, 0);
  dc_smallPoolPages[pg->cls]--;
  if (pc->freePages == 0) _ctChunksWithFree++;
  pc->freePages |= (uint16_t)(1u << iPage);
  if (pc->freePages == (uint16_t)((1u << _ctChunkPages) - 1)) {
    _ctChunksWithFree--;
    if ((unsigned)pg->chunk < _iFreeSlotHint) _iFreeSlotHint = pg->chunk;
    void *base = pc->base;
    pc->base = NULL;
    pc->freePages = 0;
    dc_smallPoolChunks--;
    dc_smallPoolChunksFreed++;
    return base;
  }
  return NULL;
}

static int AddChunk(void)
{
  /* the real allocator may block on its lock: interrupts stay on here */
  if (_ctChunkPages == 0) {
    const int kb = dc_iSmallPoolChunkKB;
    _ctChunkPages = (kb == 4 || kb == 16) ? (unsigned)kb / 4 : POOL_MAX_CHUNK_PAGES;
  }
  uint8_t *base = (uint8_t *)__real_memalign(POOL_PAGE, (size_t)_ctChunkPages * POOL_PAGE);
  if (base == NULL) return 0;
  const irq_mask_t mask = irq_disable();
  for (unsigned i = _iFreeSlotHint; i < POOL_MAX_CHUNKS; i++) {
    if (_aChunks[i].base != NULL) continue;
    _iFreeSlotHint = i + 1;
    _aChunks[i].base = base;
    _aChunks[i].freePages = (uint16_t)((1u << _ctChunkPages) - 1);
    _ctChunksWithFree++;
    dc_smallPoolChunks++;
    if (dc_smallPoolChunks > dc_smallPoolPeakChunks) dc_smallPoolPeakChunks = dc_smallPoolChunks;
    irq_restore(mask);
    return 1;
  }
  irq_restore(mask);
  __real_free(base);   /* table full */
  return 0;
}

/* NULL if the pool can't take it (caller falls back to the real heap). */
static void *PoolAlloc(size_t size)
{
  const int cls = ClassOf(size);
  for (int iTry = 0; iTry < 2; iTry++) {
    const irq_mask_t mask = irq_disable();
    PoolPage *pg = _apPartial[cls];
    if (pg == NULL) {
      pg = TakePage(cls);
      if (pg != NULL) ListPush(pg);
    }
    if (pg != NULL) {
      void *p;
      /* an empty page that has been used before is the class's kept page */
      if (pg->used == 0 && pg->bump > 0) _actEmptyKept[cls] = 0;
      if (pg->freeList != NULL) {
        p = pg->freeList;
        pg->freeList = *(void **)p;
      } else {
        p = (uint8_t *)pg + POOL_HEADER + (size_t)pg->bump * ClassSize(cls);
        pg->bump++;
      }
      pg->used++;
      if (pg->used == pg->capacity) ListRemove(pg);
      dc_smallPoolLive[cls]++;
      irq_restore(mask);
      return p;
    }
    irq_restore(mask);
    if (iTry == 0 && !AddChunk()) break;
  }
  dc_smallPoolFallbacks++;
  return NULL;
}

static void PoolFree(void *p)
{
  void *pvChunk = NULL;
  const irq_mask_t mask = irq_disable();
  PoolPage *pg = PageOf(p);
  const int cls = pg->cls;
  *(void **)p = pg->freeList;
  pg->freeList = p;
  if (pg->used == pg->capacity) ListPush(pg);   /* was full: has room again */
  pg->used--;
  dc_smallPoolLive[cls]--;
  if (pg->used == 0) {
    if (_actEmptyKept[cls] == 0) {
      _actEmptyKept[cls] = 1;                     /* keep one empty page per class */
    } else {
      ListRemove(pg);
      pvChunk = ReturnPage(pg);
    }
  }
  irq_restore(mask);
  if (pvChunk != NULL) __real_free(pvChunk);
}

/* ---- the allocator entry points ----------------------------------------- */

void *DCPoolMalloc(size_t size)
{
  if (dc_bOptSmallBlockPool && size - 1 < POOL_MAX_SIZE) {   /* 1..64 */
    void *p = PoolAlloc(size);
    if (p != NULL) return p;
  }
  return __real_malloc(size);
}

void DCPoolFree(void *p)
{
  if (p == NULL) return;
  if (IsPoolPointer(p)) PoolFree(p);
  else __real_free(p);
}

void *DCPoolRealloc(void *p, size_t size)
{
  if (p == NULL) return DCPoolMalloc(size);
  if (!IsPoolPointer(p)) return __real_realloc(p, size);
  if (size == 0) { PoolFree(p); return NULL; }
  const int cls = PageOf(p)->cls;
  if (size <= POOL_MAX_SIZE && ClassOf(size) == cls) return p;   /* fits its slot */
  void *pNew = DCPoolMalloc(size);
  if (pNew == NULL) return NULL;            /* old block untouched, like realloc */
  const size_t ctOld = ClassSize(cls);
  memcpy(pNew, p, ctOld < size ? ctOld : size);
  PoolFree(p);
  return pNew;
}

void *DCPoolCalloc(size_t count, size_t size)
{
  if (dc_bOptSmallBlockPool && count != 0 && size != 0 &&
      size <= POOL_MAX_SIZE && count <= POOL_MAX_SIZE / size) {
    void *p = PoolAlloc(count * size);
    if (p != NULL) { memset(p, 0, count * size); return p; }
  }
  return __real_calloc(count, size);
}

void *DCPoolMemalign(size_t alignment, size_t size)
{
  return __real_memalign(alignment, size);   /* aligned blocks stay in the real heap */
}

/* Free bytes inside pool pages (slots not handed out), for the memory log:
 * mallinfo counts the whole chunk as in use. */
size_t DCPoolFreeBytes(void)
{
  size_t ct = 0;
  for (int cls = 0; cls < POOL_CLASSES; cls++) {
    const size_t slots = (size_t)dc_smallPoolPages[cls] * ((POOL_PAGE - POOL_HEADER) / ClassSize(cls));
    ct += (slots - dc_smallPoolLive[cls]) * ClassSize(cls);
  }
  for (int i = 0; i < POOL_MAX_CHUNKS; i++) {
    if (_aChunks[i].base) ct += (size_t)__builtin_popcount(_aChunks[i].freePages) * POOL_PAGE;
  }
  return ct;
}

#ifndef DC_SMALLPOOL_NO_WRAPPERS
/* Default build: the pool is the wrapper. (The allocation trace build has
 * its own wrappers, which call the DCPool* functions above.) */
void *__wrap_malloc(size_t size)                   { return DCPoolMalloc(size); }
void __wrap_free(void *p)                          { DCPoolFree(p); }
void *__wrap_realloc(void *p, size_t size)         { return DCPoolRealloc(p, size); }
void *__wrap_calloc(size_t count, size_t size)     { return DCPoolCalloc(count, size); }
void *__wrap_memalign(size_t alignment, size_t sz) { return DCPoolMemalign(alignment, sz); }
#endif
