/* Optional replacement for the four GLdc 1.1.1 aligned-vector entry points.
   Keeps the SDK's ABI and lets newlib grow a buffer in place when possible. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { VectorAlignment = 32, VectorCapacityStep = 256 };

typedef struct DCGLVector {
  _Alignas(VectorAlignment) uint32_t size;
  uint32_t capacity;
  uint32_t stride;
  _Alignas(VectorAlignment) uint8_t *data;
} DCGLVector;

_Static_assert(offsetof(DCGLVector, data) == 32, "GLdc aligned vector layout mismatch");
_Static_assert(sizeof(DCGLVector) == 64, "GLdc aligned vector structure size mismatch");

extern int dbgio_printf(const char *format, ...);

static uint8_t *BackingAllocation(const DCGLVector *vector)
{
  uint8_t *raw = NULL;
  if (vector->data != NULL) memcpy(&raw, vector->data - sizeof(raw), sizeof(raw));
  return raw;
}

static void ResizeStorage(DCGLVector *vector, uint32_t capacity)
{
  uint8_t *raw = BackingAllocation(vector);
  const size_t oldOffset = raw == NULL ? 0 : (size_t)(vector->data - raw);
  const size_t bytes = (size_t)capacity * vector->stride;
  uint8_t *newRaw = realloc(raw, bytes + VectorAlignment);
  if (newRaw == NULL) {
    dbgio_printf("SSDC: GLdc could not grow vertex storage to %lu B\n", (unsigned long)bytes);
    abort();
  }
  uint8_t *data = (uint8_t *)(((uintptr_t)newRaw + VectorAlignment) & ~(uintptr_t)(VectorAlignment - 1));
  if (oldOffset != 0 && data != newRaw + oldOffset) {
    memmove(data, newRaw + oldOffset, (size_t)vector->size * vector->stride);
  }
  memcpy(data - sizeof(newRaw), &newRaw, sizeof(newRaw));
  vector->data = data;
  vector->capacity = capacity;
}

void aligned_vector_init(DCGLVector *vector, uint32_t stride)
{
  vector->size = 0;
  vector->capacity = 0;
  vector->stride = stride;
  vector->data = NULL;
  ResizeStorage(vector, VectorCapacityStep);
}

void *aligned_vector_reserve(DCGLVector *vector, uint32_t count)
{
  if (vector->data != NULL && count < vector->capacity) {
    return vector->data + (size_t)count * vector->stride;
  }
  if (count > UINT32_MAX - VectorCapacityStep + 1) abort();
  const uint32_t capacity = (count + VectorCapacityStep - 1) & ~(VectorCapacityStep - 1u);
  if (vector->stride != 0 && capacity > (SIZE_MAX - VectorAlignment) / vector->stride) abort();
  if (vector->data == NULL || capacity != vector->capacity) ResizeStorage(vector, capacity);
  return vector->data + (size_t)vector->size * vector->stride;
}

void aligned_vector_shrink_to_fit(DCGLVector *vector)
{
  if (vector->size == 0) {
    free(BackingAllocation(vector));
    vector->data = NULL;
    vector->capacity = 0;
  } else if (vector->size < vector->capacity) {
    ResizeStorage(vector, vector->size);
  }
}

void aligned_vector_cleanup(DCGLVector *vector)
{
  vector->size = 0;
  aligned_vector_shrink_to_fit(vector);
}
