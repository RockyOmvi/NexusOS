/* ============================================================================
 * NexusOS - Global Descriptor Table (GDT)
 * ============================================================================
 * Sets up memory segmentation for protected mode. We use a flat memory model
 * with segments spanning the entire 4GB address space.
 * ============================================================================ */

#ifndef GDT_H
#define GDT_H

#include "types.h"

/* GDT entry structure */
typedef struct {
    uint16_t limit_low;                 /* Lower 16 bits of the limit */
    uint16_t base_low;                  /* Lower 16 bits of the base */
    uint8_t  base_middle;               /* Next 8 bits of the base */
    uint8_t  access;                    /* Access flags */
    uint8_t  granularity;               /* Granularity + upper 4 bits of limit */
    uint8_t  base_high;                 /* Last 8 bits of the base */
} __attribute__((packed)) gdt_entry_t;

/* GDT pointer structure (for lgdt instruction) */
typedef struct {
    uint16_t limit;                     /* Size of GDT - 1 */
    uint32_t base;                      /* Base address of GDT */
} __attribute__((packed)) gdt_ptr_t;

void gdt_init(void);

#endif /* GDT_H */
