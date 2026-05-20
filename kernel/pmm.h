/* ============================================================================
 * NexusOS - Physical Memory Manager (PMM)
 * ============================================================================
 * Bitmap-based physical page frame allocator.
 * Each bit represents a 4KB page frame.
 * ============================================================================ */

#ifndef PMM_H
#define PMM_H

#include "types.h"

#define PAGE_SIZE 4096

void     pmm_init(uint32_t mem_size, uint32_t* bitmap_addr);
void     pmm_init_region(uint32_t base, uint32_t size);
void     pmm_deinit_region(uint32_t base, uint32_t size);
uint32_t pmm_alloc_page(void);
void     pmm_free_page(uint32_t addr);
uint32_t pmm_get_free_count(void);
uint32_t pmm_get_total_count(void);

#endif /* PMM_H */
