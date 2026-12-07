/* Optional Flycast allocation trace. The host drains this ring from guest RAM. */
#include <arch/irq.h>
#include <stddef.h>
#include <stdint.h>

enum { DC_TRACE_SLOTS = 8192 };

struct DCAllocationEvent {
  uintptr_t pointer;
  uintptr_t previous;
  size_t size;
  uintptr_t caller;
};

volatile unsigned dc_allocTraceHead;
volatile struct DCAllocationEvent dc_allocTraceEvents[DC_TRACE_SLOTS];

void *__real_malloc(size_t size);
void *__real_realloc(void *previous, size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_memalign(size_t alignment, size_t size);
void __real_free(void *pointer);

#ifdef DC_SMALLPOOL
/* With the small-block pool built in, the trace records what the pool hands
 * out (DCSmallPool.c); a pool slot has no allocator header, so the harness
 * checks dc_smallPoolPageMap before reading one. */
void *DCPoolMalloc(size_t size);
void *DCPoolRealloc(void *previous, size_t size);
void *DCPoolCalloc(size_t count, size_t size);
void *DCPoolMemalign(size_t alignment, size_t size);
void DCPoolFree(void *pointer);
#define ALLOC_MALLOC   DCPoolMalloc
#define ALLOC_REALLOC  DCPoolRealloc
#define ALLOC_CALLOC   DCPoolCalloc
#define ALLOC_MEMALIGN DCPoolMemalign
#define ALLOC_FREE     DCPoolFree
#else
#define ALLOC_MALLOC   __real_malloc
#define ALLOC_REALLOC  __real_realloc
#define ALLOC_CALLOC   __real_calloc
#define ALLOC_MEMALIGN __real_memalign
#define ALLOC_FREE     __real_free
#endif

static void Record(uintptr_t pointer, uintptr_t previous, size_t size, void *caller)
{
  if (pointer == 0 && previous == 0) return;
  const irq_mask_t mask = irq_disable();
  volatile struct DCAllocationEvent *event =
      &dc_allocTraceEvents[dc_allocTraceHead % DC_TRACE_SLOTS];
  event->pointer = pointer;
  event->previous = previous;
  event->size = size;
  event->caller = (uintptr_t)caller;
  ++dc_allocTraceHead;
  irq_restore(mask);
}

void *DCTraceMalloc(size_t size, void *caller)
{
  void *pointer = ALLOC_MALLOC(size);
  Record((uintptr_t)pointer, 0, size, caller);
  return pointer;
}

void *__wrap_malloc(size_t size)
{
  return DCTraceMalloc(size, __builtin_return_address(0));
}

void *DCTraceRealloc(void *previous, size_t size, void *caller)
{
  const uintptr_t oldAddress = (uintptr_t)previous;
  void *pointer = ALLOC_REALLOC(previous, size);
  if (pointer != NULL || size == 0) Record((uintptr_t)pointer, oldAddress, size, caller);
  return pointer;
}

void *__wrap_realloc(void *pointer, size_t size)
{
  return DCTraceRealloc(pointer, size, __builtin_return_address(0));
}

void *__wrap_calloc(size_t count, size_t size)
{
  void *pointer = ALLOC_CALLOC(count, size);
  Record((uintptr_t)pointer, 0, count * size, __builtin_return_address(0));
  return pointer;
}

void *__wrap_memalign(size_t alignment, size_t size)
{
  void *pointer = ALLOC_MEMALIGN(alignment, size);
  Record((uintptr_t)pointer, 0, size, __builtin_return_address(0));
  return pointer;
}

void __wrap_free(void *pointer)
{
  Record(0, (uintptr_t)pointer, 0, NULL);
  ALLOC_FREE(pointer);
}
