/* ============================================================================
 * NexusOS - Physical Memory Manager (PMM) Implementation
 * ============================================================================ */

#include "pmm.h"
#include "string.h"

static uint32_t* pmm_bitmap = 0;
static uint32_t  pmm_bitmap_size = 0;  /* Number of uint32_t entries */
static uint32_t  pmm_total_pages = 0;
static uint32_t  pmm_used_pages = 0;

/* Set a bit (mark page as used) */
static inline void bitmap_set(uint32_t bit) {
    pmm_bitmap[bit / 32] |= (1 << (bit % 32));
}

/* Clear a bit (mark page as free) */
static inline void bitmap_clear(uint32_t bit) {
    pmm_bitmap[bit / 32] &= ~(1 << (bit % 32));
}

/* Test a bit */
static inline bool bitmap_test(uint32_t bit) {
    return pmm_bitmap[bit / 32] & (1 << (bit % 32));
}

/* Find the first free page */
static int32_t bitmap_first_free(void) {
    for (uint32_t i = 0; i < pmm_bitmap_size; i++) {
        if (pmm_bitmap[i] != 0xFFFFFFFF) {
            for (int j = 0; j < 32; j++) {
                if (!(pmm_bitmap[i] & (1 << j))) {
                    return (int32_t)(i * 32 + j);
                }
            }
        }
    }
    return -1; /* No free pages */
}

void pmm_init(uint32_t mem_size_kb, uint32_t* bitmap_addr) {
    pmm_total_pages = mem_size_kb / 4;  /* 4KB per page */
    pmm_bitmap_size = pmm_total_pages / 32;
    if (pmm_total_pages % 32) pmm_bitmap_size++;
    pmm_bitmap = bitmap_addr;

    /* Mark all memory as used initially */
    memset(pmm_bitmap, 0xFF, pmm_bitmap_size * sizeof(uint32_t));
    pmm_used_pages = pmm_total_pages;
}

void pmm_init_region(uint32_t base, uint32_t size) {
    uint32_t start_page = base / PAGE_SIZE;
    uint32_t num_pages = size / PAGE_SIZE;

    for (uint32_t i = 0; i < num_pages; i++) {
        bitmap_clear(start_page + i);
        pmm_used_pages--;
    }

    /* First page (0x0) is always reserved */
    bitmap_set(0);
}

void pmm_deinit_region(uint32_t base, uint32_t size) {
    uint32_t start_page = base / PAGE_SIZE;
    uint32_t num_pages = size / PAGE_SIZE;

    for (uint32_t i = 0; i < num_pages; i++) {
        bitmap_set(start_page + i);
        pmm_used_pages++;
    }
}

uint32_t pmm_alloc_page(void) {
    int32_t frame = bitmap_first_free();
    if (frame < 0) return 0; /* Out of memory */

    bitmap_set((uint32_t)frame);
    pmm_used_pages++;
    return (uint32_t)frame * PAGE_SIZE;
}

void pmm_free_page(uint32_t addr) {
    uint32_t frame = addr / PAGE_SIZE;
    bitmap_clear(frame);
    pmm_used_pages--;
}

uint32_t pmm_get_free_count(void) {
    return pmm_total_pages - pmm_used_pages;
}

uint32_t pmm_get_total_count(void) {
    return pmm_total_pages;
}
