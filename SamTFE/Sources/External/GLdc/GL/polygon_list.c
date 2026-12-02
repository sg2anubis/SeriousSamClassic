#include "polygon_list.h"

#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdlib.h>

/* 8 KiB blocks whatever the record size (64-byte Vertex or 32-byte
 * CompactVertex records) */
enum { BLOCK_RECORDS = 8192 / sizeof(ListVertex), CAPACITY_STEP = 64 };

_Static_assert(sizeof(ListVertex) == 64 || sizeof(ListVertex) == 32, "PowerVR list record size");
_Static_assert(sizeof(PolyListBlock) == 32, "PowerVR list block alignment");

extern PolyList OP_LIST, PT_LIST, TR_LIST;
extern int dc_bOptShareGLBlocks;
extern int dc_bVerboseLog;

static PolyListBlock* take_best_spare(PolyList* list, uint32_t count) {
    PolyList* const lists[] = {list, &OP_LIST, &PT_LIST, &TR_LIST};
    PolyListBlock** best = NULL;
    const PolyList* donor = NULL;
    for(size_t i = 0; i < sizeof(lists) / sizeof(lists[0]); ++i) {
        PolyList* other = lists[i];
        if((i != 0 && other == list) || !other->current) continue;
        for(PolyListBlock** link = &other->current->next; *link; link = &(*link)->next) {
            PolyListBlock* candidate = *link;
            if(candidate->size == 0 && candidate->capacity >= count &&
               (!best || candidate->capacity < (*best)->capacity)) {
                best = link;
                donor = other;
                if(candidate->capacity == count) break;
            }
        }
        if(best && (*best)->capacity == count) break;
    }
    if(!best) return NULL;

    PolyListBlock* block = *best;
    *best = block->next;
    static unsigned int reports;
    if(dc_bVerboseLog && donor != list && reports < 24) {
        fprintf(stderr, "SSDC: GLdc shared polygon block: list %u -> %u, %lu B for %lu B\n",
                donor->list_type, list->list_type, (unsigned long)(block->capacity * sizeof(ListVertex)),
                (unsigned long)(count * sizeof(ListVertex)));
        ++reports;
    }
    return block;
}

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
        PolyListBlock* next;
        if(dc_bOptShareGLBlocks) {
            next = take_best_spare(list, count);
        } else {
            PolyListBlock** spare = &current->next;
            while(*spare && (*spare)->capacity < count) spare = &(*spare)->next;
            next = *spare;
            if(next) *spare = next->next;
        }
        if(!next) {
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

#ifdef GLDC_COMPACT_VERTICES
ListVertex* polylist_append_chunk(PolyList* list, uint32_t* count) {
    const PolyListBlock* current = list->current;
    const uint32_t remaining = current->capacity - current->size;
    const uint32_t limit = remaining ? remaining : BLOCK_RECORDS;
    if(*count > limit) *count = limit;
    PolyListBlock* block = polylist_append(list, *count);
    return block->vertices + block->size - *count;
}
#endif
