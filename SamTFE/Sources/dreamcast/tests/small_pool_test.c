/* Host test for Engine/Base/Dreamcast/DCSmallPool.c.
 *
 *   cc -O1 -g -fsanitize=address,undefined -I. -o /tmp/small_pool_test \
 *      SamTFE/Sources/dreamcast/tests/small_pool_test.c &&
 *   ASAN_OPTIONS=allocator_may_return_null=1 /tmp/small_pool_test
 *
 * The pool's chunks come from a fake 32 MB "RAM" (so the page bitmap has an
 * address range to cover); everything else from the host malloc. A random
 * workload of mallocs, frees, reallocs and callocs checks every block's
 * contents against a fill pattern, then that freeing everything returns
 * every chunk, and that the switch off passes everything through.
 */
#define DC_SMALLPOOL_HOST_TEST 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>

uintptr_t dc_smallPoolRamBase;
int dc_bOptSmallBlockPool;
int dc_iSmallPoolChunkKB = 64;

enum { RAM = 32 * 1024 * 1024, CH = 64 * 1024 };
static uint8_t *_ram;
static uint8_t _chunkUsed[RAM / CH];
static int _ctRealMalloc, _ctRealFree, _ctChunkFrees, _ctFailChunks;

static int InRam(const void *p) { return (uint8_t *)p >= _ram && (uint8_t *)p < _ram + RAM; }

void *__real_malloc(size_t n) { _ctRealMalloc++; return malloc(n); }
void *__real_calloc(size_t c, size_t n) { _ctRealMalloc++; return calloc(c, n); }
void *__real_realloc(void *p, size_t n) { assert(!InRam(p)); return realloc(p, n); }
void *__real_memalign(size_t a, size_t n)
{
  assert(a == 4096 && (n == 4096 || n == 16384 || n == CH));
  if (_ctFailChunks) return NULL;
  for (int i = 0; i < RAM / CH; i++) if (!_chunkUsed[i]) { _chunkUsed[i] = 1; return _ram + (size_t)i * CH; }
  return NULL;
}
void __real_free(void *p)
{
  if (InRam(p)) {
    size_t off = (uint8_t *)p - _ram;
    assert(off % CH == 0 && _chunkUsed[off / CH]);
    _chunkUsed[off / CH] = 0;
    memset(p, 0xdd, CH);   /* catch use after release */
    _ctChunkFrees++;
    return;
  }
  _ctRealFree++;
  free(p);
}

#include "../../Engine/Base/Dreamcast/DCSmallPool.c"

enum { N = 20000 };
static struct { uint8_t *p; size_t n; uint8_t tag; } _a[N];

static void Fill(int i) { for (size_t k = 0; k < _a[i].n; k++) _a[i].p[k] = (uint8_t)(_a[i].tag + k); }
static void Check(int i)
{
  for (size_t k = 0; k < _a[i].n; k++) {
    if (_a[i].p[k] != (uint8_t)(_a[i].tag + k)) { printf("FAIL: block %d byte %zu\n", i, k); exit(1); }
  }
}
static size_t RandSize(void)
{
  int r = rand() % 100;
  if (r < 85) return 1 + rand() % 64;          /* mostly small, like the census */
  if (r < 95) return 65 + rand() % 200;
  return 0 + rand() % 2;                         /* malloc(0)/1 edge */
}
static unsigned LiveTotal(void) { unsigned t = 0; for (int i = 0; i < 8; i++) t += dc_smallPoolLive[i]; return t; }

int main(int argc, char **argv)
{
  if (argc > 1) dc_iSmallPoolChunkKB = atoi(argv[1]);   /* 4, 16 or 64 */
  _ram = aligned_alloc(4096, RAM);
  dc_smallPoolRamBase = (uintptr_t)_ram;
  srand(1234);

  /* switch off: nothing reaches the pool */
  void *q = DCPoolMalloc(16);
  assert(!IsPoolPointer(q) && dc_smallPoolChunks == 0);
  dc_bOptSmallBlockPool = 1;
  /* a block from before the switch frees through the real heap */
  DCPoolFree(q);

  /* basic contract */
  void *p0 = DCPoolMalloc(0);                         /* malloc(0): real allocator */
  assert(!IsPoolPointer(p0));
  DCPoolFree(p0);
  uint8_t *p8 = DCPoolMalloc(8);
  assert(IsPoolPointer(p8) && ((uintptr_t)p8 & 7) == 0);
  uint8_t *pz = DCPoolCalloc(4, 16);
  for (int k = 0; k < 64; k++) assert(pz[k] == 0);
  assert(IsPoolPointer(pz));
  void *p80 = DCPoolCalloc(5, 16);                    /* 80 B: real */
  assert(!IsPoolPointer(p80));
  DCPoolFree(p80);
  int ctBefore = _ctRealMalloc;
  DCPoolCalloc(SIZE_MAX / 8, 16);                     /* overflow: real calloc decides */
  assert(_ctRealMalloc == ctBefore + 1);
  memset(p8, 0x5a, 8);
  uint8_t *p8b = DCPoolRealloc(p8, 7);                /* same class: stays */
  assert(p8b == p8);
  uint8_t *p40 = DCPoolRealloc(p8b, 40);              /* moves, keeps bytes */
  assert(p40 != p8 && IsPoolPointer(p40));
  for (int k = 0; k < 8; k++) assert(p40[k] == 0x5a);
  uint8_t *pBig = DCPoolRealloc(p40, 500);            /* leaves the pool */
  assert(!IsPoolPointer(pBig));
  for (int k = 0; k < 8; k++) assert(pBig[k] == 0x5a);
  DCPoolFree(pBig);
  assert(DCPoolRealloc(DCPoolMalloc(24), 0) == NULL);
  DCPoolFree(pz);
  DCPoolFree(NULL);
  assert(LiveTotal() == 0);

  /* more than 256 chunks: the chunk index must not wrap (Codex, c6e1d84) */
  {
    enum { M = 30000 };
    static uint8_t *ap[M];
    for (int i = 0; i < M; i++) { ap[i] = DCPoolMalloc(64); memset(ap[i], (uint8_t)i, 64); }
    if (dc_iSmallPoolChunkKB == 4) assert(dc_smallPoolChunks > 256);
    for (int i = 0; i < M; i++) {
      for (int k = 0; k < 64; k++) assert(ap[i][k] == (uint8_t)i);
      DCPoolFree(ap[i]);
    }
    assert(LiveTotal() == 0 && dc_smallPoolChunks <= 8);   /* one kept empty page per class */
  }

  /* random workload */
  for (long step = 0; step < 3000000; step++) {
    int i = rand() % N;
    int op = rand() % 10;
    if (_a[i].p == NULL) {
      size_t n = RandSize();
      _a[i].n = n; _a[i].tag = (uint8_t)rand();
      _a[i].p = (op == 0) ? DCPoolCalloc(1, n ? n : 1) : DCPoolMalloc(n);
      if (op == 0) { if (!n) _a[i].n = 1; for (size_t k = 0; k < _a[i].n; k++) assert(_a[i].p[k] == 0); }
      assert(_a[i].p != NULL);
      if (n && n <= 64 && !_ctFailChunks) assert(IsPoolPointer(_a[i].p));
      Fill(i);
    } else if (op < 3) {
      Check(i);
      size_t n = 1 + RandSize();
      uint8_t *np = DCPoolRealloc(_a[i].p, n);
      assert(np != NULL);
      size_t keep = _a[i].n < n ? _a[i].n : n;
      _a[i].p = np; _a[i].n = keep; Check(i);
      _a[i].n = n; Fill(i);
    } else {
      Check(i);
      DCPoolFree(_a[i].p);
      _a[i].p = NULL;
    }
    if (step == 1500000) _ctFailChunks = 1;   /* chunk allocation fails: fall back */
    if (step == 1700000) _ctFailChunks = 0;
  }
  unsigned peak = dc_smallPoolPeakChunks;
  for (int i = 0; i < N; i++) if (_a[i].p) { Check(i); DCPoolFree(_a[i].p); _a[i].p = NULL; }

  printf("peak chunks %u, chunks freed %u, fallbacks %u, live %u, chunks now %u\n",
         peak, dc_smallPoolChunksFreed, dc_smallPoolFallbacks, LiveTotal(), dc_smallPoolChunks);
  assert(LiveTotal() == 0);
  /* at most one kept empty page per class can hold a chunk */
  assert(dc_smallPoolChunks <= 8);
  for (int c = 0; c < 8; c++) assert(dc_smallPoolPages[c] <= 1);
  assert(dc_smallPoolFallbacks > 0);
  /* bitmap agrees with the pages still held */
  unsigned bits = 0;
  for (int w = 0; w < (int)(sizeof dc_smallPoolPageMap / 4); w++) bits += __builtin_popcount(dc_smallPoolPageMap[w]);
  unsigned pages = 0; for (int c = 0; c < 8; c++) pages += dc_smallPoolPages[c];
  assert(bits == pages);
  printf("PASS\n");
  return 0;
}
