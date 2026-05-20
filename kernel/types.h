/* ============================================================================
 * NexusOS - Common Type Definitions
 * ============================================================================ */

#ifndef TYPES_H
#define TYPES_H

/* Fixed-width integer types */
typedef unsigned char       uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;
typedef signed char         int8_t;
typedef signed short        int16_t;
typedef signed int          int32_t;
typedef signed long long    int64_t;

/* Size type */
typedef uint32_t            size_t;
typedef int32_t             ssize_t;
typedef int32_t             ptrdiff_t;

/* Boolean type */
typedef uint8_t             bool;
#define true  1
#define false 0

/* NULL pointer */
#define NULL ((void*)0)

/* Registers structure pushed by ISR/IRQ stubs */
typedef struct {
    uint32_t ds;                        /* Data segment pushed by us */
    uint32_t edi, esi, ebp, esp;        /* Pushed by pusha */
    uint32_t ebx, edx, ecx, eax;       /* Pushed by pusha */
    uint32_t int_no, err_code;          /* Interrupt number and error code */
    uint32_t eip, cs, eflags;           /* Pushed by CPU */
    uint32_t useresp, ss;               /* Pushed by CPU on privilege change */
} registers_t;

/* Multiboot information structure */
typedef struct {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
    /* VBE info */
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;
    /* Framebuffer info */
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint8_t  framebuffer_bpp;
    uint8_t  framebuffer_type;
} __attribute__((packed)) multiboot_info_t;

/* Memory map entry */
typedef struct {
    uint32_t size;
    uint64_t addr;
    uint64_t len;
    uint32_t type;
} __attribute__((packed)) mmap_entry_t;

#endif /* TYPES_H */
