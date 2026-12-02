#include "polygon_list.h"

#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>

/* 8 KiB blocks whatever the record size (64-byte Vertex or 32-byte
 * CompactVertex records) */
enum { BLOCK_RECORDS = 8192 / sizeof(ListVertex), CAPACITY_STEP = 64 };

_Static_assert(sizeof(ListVertex) == 64 || sizeof(ListVertex) == 32, "PowerVR list record size");
_Static_assert(sizeof(PolyListBlock) == 32, "PowerVR list block alignment");

static PolyListBlock* allocate_block(uint32_t capacity) {
    const size_t max_records = (SIZE_MAX - sizeof(PolyListBlock)) / sizeof(ListVertex);
    if(capacity > max_records) abort();
    const size_t bytes = sizeof(PolyListBlock) + capacity * sizeof(ListVertex);
    PolyListBlock* block = memalign(32, bytes);
    if(!block) {
        fprintf(stderr, "GLdc: cannot allocate %lu B for a polygon block\n", (unsigned long)bytes);
        abort();
    }
    block->next = NULL;
    block->size = 0;
    block->capacity = capacity;
    return block;
}

void polylist_init(PolyList* list, uint32_t initial_capacity) {
    list->first = allocate_block(initial_capacity);
    list->current = list->first;
    list->previous_size = 0;
}

void polylist_clear(PolyList* list) {
    for(PolyListBlock* block = list->first; block; block = block->next) block->size = 0;
    list->current = list->first;
    list->previous_size = 0;
}

void polylist_destroy(PolyList* list) {
    while(list->first) {
        PolyListBlock* block = list->first;
        list->first = block->next;
        free(block);
    }
    list->current = NULL;
    list->previous_size = 0;
}

PolyListBlock* polylist_append(PolyList* list, uint32_t count) {
    PolyListBlock* current = list->current;
    if(count > current->capacity - current->size) {
        /* Reuse a spare block from an earlier frame when it fits the draw. */
        PolyListBlock** spare = &current->next;
        while(*spare && (*spare)->capacity < count) spare = &(*spare)->next;
        PolyListBlock* next = *spare;
        if(next) {
            *spare = next->next;
        } else {
            if(count > UINT32_MAX - CAPACITY_STEP + 1) abort();
            const uint32_t rounded = (count + CAPACITY_STEP - 1) & ~(CAPACITY_STEP - 1u);
            next = allocate_block(rounded > BLOCK_RECORDS ? rounded : BLOCK_RECORDS);
        }
        next->next = current->next;
        current->next = next;
        list->previous_size += current->size;
        list->current = current = next;
    }
    current->size += count;
    return current;
}
