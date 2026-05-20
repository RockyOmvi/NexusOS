/* ============================================================================
 * NexusOS - Kernel Heap Allocator Implementation
 * ============================================================================
 * First-fit linked list allocator with block coalescing.
 * ============================================================================ */

#include "heap.h"
#include "string.h"

/* Block header for tracking allocations */
typedef struct block_header {
    uint32_t size;                      /* Size of this block (excluding header) */
    bool     is_free;                   /* Whether this block is free */
    struct block_header* next;          /* Next block in the list */
} block_header_t;

#define HEADER_SIZE sizeof(block_header_t)
#define MIN_BLOCK_SIZE 16               /* Minimum allocation size */
#define ALIGNMENT 8                     /* Memory alignment */

static block_header_t* heap_start = NULL;
static uint32_t heap_end = 0;

/* Align a value up to ALIGNMENT boundary */
static inline uint32_t align_up(uint32_t value) {
    return (value + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
}

void heap_init(uint32_t start, uint32_t size) {
    /* Align start address */
    start = align_up(start);
    size -= (start - (start & ~(ALIGNMENT - 1)));

    heap_start = (block_header_t*)start;
    heap_end = start + size;

    /* Create one large free block */
    heap_start->size = size - HEADER_SIZE;
    heap_start->is_free = true;
    heap_start->next = NULL;
}

/* Split a block if it's large enough */
static void split_block(block_header_t* block, uint32_t size) {
    if (block->size >= size + HEADER_SIZE + MIN_BLOCK_SIZE) {
        block_header_t* new_block = (block_header_t*)((uint8_t*)block + HEADER_SIZE + size);
        new_block->size = block->size - size - HEADER_SIZE;
        new_block->is_free = true;
        new_block->next = block->next;

        block->size = size;
        block->next = new_block;
    }
}

/* Coalesce adjacent free blocks */
static void coalesce(void) {
    block_header_t* current = heap_start;
    while (current && current->next) {
        if (current->is_free && current->next->is_free) {
            current->size += HEADER_SIZE + current->next->size;
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}

void* kmalloc(size_t size) {
    if (size == 0) return NULL;

    size = align_up(size);
    if (size < MIN_BLOCK_SIZE) size = MIN_BLOCK_SIZE;

    /* First-fit search */
    block_header_t* current = heap_start;
    while (current) {
        if (current->is_free && current->size >= size) {
            split_block(current, size);
            current->is_free = false;
            return (void*)((uint8_t*)current + HEADER_SIZE);
        }
        current = current->next;
    }

    return NULL; /* Out of memory */
}

void* kcalloc(size_t count, size_t size) {
    size_t total = count * size;
    void* ptr = kmalloc(total);
    if (ptr) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void* krealloc(void* ptr, size_t size) {
    if (!ptr) return kmalloc(size);
    if (size == 0) {
        kfree(ptr);
        return NULL;
    }

    block_header_t* block = (block_header_t*)((uint8_t*)ptr - HEADER_SIZE);
    if (block->size >= size) return ptr;

    void* new_ptr = kmalloc(size);
    if (new_ptr) {
        memcpy(new_ptr, ptr, block->size);
        kfree(ptr);
    }
    return new_ptr;
}

void kfree(void* ptr) {
    if (!ptr) return;

    block_header_t* block = (block_header_t*)((uint8_t*)ptr - HEADER_SIZE);
    block->is_free = true;

    coalesce();
}
