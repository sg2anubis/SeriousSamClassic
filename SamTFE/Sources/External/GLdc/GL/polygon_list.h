#pragma once

#include "types.h"

/* Blocks are submitted as one stream, so polygon and scissor state carry
 * across boundaries. */
typedef struct PolyListBlock {
    struct PolyListBlock* next;
    uint32_t size;
    uint32_t capacity;
    ListVertex vertices[] __attribute__((aligned(32)));
} PolyListBlock;

typedef struct {
    unsigned int list_type;
    PolyListBlock* first;
    PolyListBlock* current;
    uint32_t previous_size;
} PolyList;

void polylist_init(PolyList* list, uint32_t initial_capacity);
void polylist_clear(PolyList* list);
void polylist_destroy(PolyList* list);
PolyListBlock* polylist_append(PolyList* list, uint32_t count);
#ifdef GLDC_COMPACT_VERTICES
ListVertex* polylist_append_chunk(PolyList* list, uint32_t* count);
#endif

static inline uint32_t polylist_size(const PolyList* list) {
    return list->previous_size + list->current->size;
}
