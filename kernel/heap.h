/* ============================================================================
 * NexusOS - Kernel Heap Allocator
 * ============================================================================
 * Simple linked-list based heap allocator with first-fit strategy.
 * ============================================================================ */

#ifndef HEAP_H
#define HEAP_H

#include "types.h"

void  heap_init(uint32_t start, uint32_t size);
void* kmalloc(size_t size);
void* kcalloc(size_t count, size_t size);
void* krealloc(void* ptr, size_t size);
void  kfree(void* ptr);

#endif /* HEAP_H */
