/* ============================================================================
 * NexusOS - Kernel Main Entry Point
 * ============================================================================
 * This is the C entry point called from boot.asm after the bootloader
 * sets up protected mode. We initialize all subsystems and start the
 * GUI desktop environment.
 * ============================================================================ */

#include "types.h"
#include "io.h"
#include "string.h"
#include "gdt.h"
#include "idt.h"
#include "timer.h"
#include "pmm.h"
#include "heap.h"
#include "../drivers/framebuffer.h"
#include "../drivers/keyboard.h"
#include "../drivers/mouse.h"
#include "../gui/desktop.h"

/* External symbol from linker script */
extern uint32_t _kernel_end;

#define MULTIBOOT_MAGIC 0x2BADB002
#define TIMER_FREQUENCY 100             /* 100 Hz (10ms tick) */
#define HEAP_SIZE       (4 * 1024 * 1024) /* 4 MB heap */
#define BACKBUF_SIZE    (1024 * 768 * 4)   /* 3 MB back buffer (1024x768x32bpp) */
#define TARGET_FPS      30
#define FRAME_TICKS     (TIMER_FREQUENCY / TARGET_FPS) /* ticks per frame */

/* Serial port debug output (COM1) */
static void serial_init(void) {
    outb(0x3F8 + 1, 0x00);             /* Disable interrupts */
    outb(0x3F8 + 3, 0x80);             /* Enable DLAB */
    outb(0x3F8 + 0, 0x03);             /* 38400 baud (divisor lo) */
    outb(0x3F8 + 1, 0x00);             /* (divisor hi) */
    outb(0x3F8 + 3, 0x03);             /* 8 bits, no parity, 1 stop bit */
    outb(0x3F8 + 2, 0xC7);             /* Enable FIFO */
    outb(0x3F8 + 4, 0x0B);             /* IRQs enabled, RTS/DSR set */
}

static void serial_putchar(char c) {
    while (!(inb(0x3F8 + 5) & 0x20));
    outb(0x3F8, c);
}

static void serial_print(const char* str) {
    while (*str) {
        if (*str == '\n') serial_putchar('\r');
        serial_putchar(*str++);
    }
}

static void serial_print_hex(uint32_t val) {
    char buf[16];
    utoa(val, buf, 16);
    serial_print("0x");
    serial_print(buf);
}

/* ============================================================================
 * Kernel Main
 * ============================================================================ */
void kernel_main(uint32_t magic, multiboot_info_t* mboot) {
    /* Initialize serial for debug output */
    serial_init();
    serial_print("\n========================================\n");
    serial_print("  NexusOS Kernel Starting...\n");
    serial_print("========================================\n");

    /* Verify multiboot magic */
    if (magic != MULTIBOOT_MAGIC) {
        serial_print("[FAIL] Invalid multiboot magic: ");
        serial_print_hex(magic);
        serial_print("\n");
        while (1) hlt();
    }
    serial_print("[OK] Multiboot magic verified\n");

    /* ---- Phase 1: Core Kernel Setup ---- */
    serial_print("[..] Initializing GDT...\n");
    gdt_init();
    serial_print("[OK] GDT initialized\n");

    serial_print("[..] Initializing IDT...\n");
    idt_init();
    serial_print("[OK] IDT initialized\n");

    serial_print("[..] Initializing PIT timer...\n");
    timer_init(TIMER_FREQUENCY);
    serial_print("[OK] Timer running at 100 Hz\n");

    /* Enable interrupts */
    sti();
    serial_print("[OK] Interrupts enabled\n");

    /* ---- Phase 2: Memory Management ---- */
    serial_print("[..] Initializing memory manager...\n");

    /* Get total memory from multiboot */
    uint32_t mem_total_kb = 0;
    if (mboot->flags & (1 << 0)) {
        mem_total_kb = mboot->mem_upper + 1024; /* mem_upper is KB above 1MB */
        serial_print("     Total memory: ");
        char buf[16];
        utoa(mem_total_kb / 1024, buf, 10);
        serial_print(buf);
        serial_print(" MB\n");
    } else {
        mem_total_kb = 128 * 1024; /* Assume 128 MB */
        serial_print("     Memory detection failed, assuming 128 MB\n");
    }

    /* Place PMM bitmap after kernel end */
    uint32_t kernel_end = (uint32_t)&_kernel_end;
    kernel_end = (kernel_end + 0xFFF) & ~0xFFF; /* Page-align */

    uint32_t* pmm_bitmap = (uint32_t*)kernel_end;
    pmm_init(mem_total_kb, pmm_bitmap);

    /* Calculate bitmap size and mark available regions */
    uint32_t bitmap_pages = (mem_total_kb / 4 / 32 * 4 + PAGE_SIZE - 1) / PAGE_SIZE;
    uint32_t pmm_end = kernel_end + bitmap_pages * PAGE_SIZE;

    /* Use multiboot memory map if available */
    if (mboot->flags & (1 << 6)) {
        mmap_entry_t* entry = (mmap_entry_t*)mboot->mmap_addr;
        uint32_t mmap_end = mboot->mmap_addr + mboot->mmap_length;

        while ((uint32_t)entry < mmap_end) {
            if (entry->type == 1) { /* Available memory */
                pmm_init_region((uint32_t)entry->addr, (uint32_t)entry->len);
            }
            entry = (mmap_entry_t*)((uint32_t)entry + entry->size + sizeof(uint32_t));
        }
    } else {
        /* Fallback: mark memory above kernel as available */
        pmm_init_region(0x100000, (mem_total_kb - 1024) * 1024);
    }

    /* Reserve kernel + PMM bitmap area */
    pmm_deinit_region(0x0, pmm_end);

    serial_print("[OK] PMM initialized, free pages: ");
    char pbuf[16];
    utoa(pmm_get_free_count(), pbuf, 10);
    serial_print(pbuf);
    serial_print("\n");

    /* ---- Kernel Heap ---- */
    uint32_t heap_start = pmm_end;
    heap_init(heap_start, HEAP_SIZE);

    /* Reserve heap pages from PMM */
    pmm_deinit_region(heap_start, HEAP_SIZE);

    serial_print("[OK] Kernel heap initialized (4 MB)\n");

    /* ---- Phase 3: Device Drivers ---- */
    serial_print("[..] Initializing keyboard...\n");
    keyboard_init();
    serial_print("[OK] PS/2 keyboard ready\n");

    /* ---- Phase 4: Framebuffer & GUI ---- */
    serial_print("[..] Initializing framebuffer...\n");

    uint32_t fb_addr = 0;
    uint32_t fb_width = 1024;
    uint32_t fb_height = 768;
    uint32_t fb_pitch = 0;
    uint8_t  fb_bpp = 32;

    /* Get framebuffer info from multiboot */
    if (mboot->flags & (1 << 12)) {
        fb_addr  = (uint32_t)mboot->framebuffer_addr;
        fb_width = mboot->framebuffer_width;
        fb_height = mboot->framebuffer_height;
        fb_pitch = mboot->framebuffer_pitch;
        fb_bpp   = mboot->framebuffer_bpp;
    } else {
        /* Fallback: try VBE info */
        if (mboot->flags & (1 << 11)) {
            /* VBE mode info at vbe_mode_info */
            uint16_t* vbe_info = (uint16_t*)mboot->vbe_mode_info;
            fb_pitch  = vbe_info[8];   /* bytes per scanline */
            fb_width  = vbe_info[9];   /* width */
            fb_height = vbe_info[10];  /* height */
            fb_bpp    = ((uint8_t*)vbe_info)[25];
            fb_addr   = ((uint32_t*)vbe_info)[10]; /* physical base */
        }
    }

    if (fb_addr == 0) {
        serial_print("[WARN] No framebuffer detected, using default VGA\n");
        fb_addr = 0xFD000000;  /* Common QEMU default */
        fb_pitch = fb_width * 4;
    }

    serial_print("     Framebuffer at: ");
    serial_print_hex(fb_addr);
    serial_print("\n     Resolution: ");
    char wbuf[8], hbuf[8];
    utoa(fb_width, wbuf, 10);
    utoa(fb_height, hbuf, 10);
    serial_print(wbuf);
    serial_print("x");
    serial_print(hbuf);
    serial_print("\n");

    if (fb_pitch == 0) fb_pitch = fb_width * (fb_bpp / 8);

    fb_init(fb_addr, fb_width, fb_height, fb_pitch, fb_bpp);

    /* ---- Allocate double-buffer for flicker-free rendering ---- */
    uint32_t backbuf_start = heap_start + HEAP_SIZE;
    uint32_t backbuf_size = fb_width * fb_height * (fb_bpp / 8);
    pmm_deinit_region(backbuf_start, backbuf_size); /* Reserve from PMM */
    memset((void*)backbuf_start, 0, backbuf_size);
    fb_set_backbuffer((uint32_t*)backbuf_start);
    serial_print("[OK] Double buffer allocated (");
    char szbuf[16];
    utoa(backbuf_size / 1024, szbuf, 10);
    serial_print(szbuf);
    serial_print(" KB)\n");

    /* Initialize mouse with screen dimensions */
    serial_print("[..] Initializing mouse...\n");
    mouse_init(fb_width, fb_height);
    serial_print("[OK] PS/2 mouse ready\n");

    /* ---- Phase 5: Desktop Environment ---- */
    serial_print("[..] Starting desktop environment...\n");
    desktop_init();
    serial_print("[OK] Desktop ready!\n");

    serial_print("========================================\n");
    serial_print("  NexusOS is running!\n");
    serial_print("========================================\n");

    /* ---- Main Event Loop (frame-rate limited) ---- */
    uint32_t last_frame_tick = timer_get_ticks();

    while (1) {
        /* Frame-rate limiting: wait until enough ticks have elapsed */
        uint32_t now = timer_get_ticks();
        if (now - last_frame_tick < FRAME_TICKS) {
            /* Process input events while waiting */
            while (keyboard_has_event()) {
                key_event_t ke = keyboard_get_event();
                uint32_t wc = wm_get_window_count();
                if (wc > 0) {
                    window_t* fw = wm_get_window_at(wc - 1);
                    if (fw && (fw->flags & WIN_FLAG_FOCUSED) && fw->on_key)
                        fw->on_key(fw, ke);
                }
            }
            hlt();
            continue;
        }
        last_frame_tick = now;

        /* Handle mouse input BEFORE drawing */
        mouse_state_t ms = mouse_get_state();
        desktop_handle_mouse(ms.x, ms.y, ms.left_button, ms.right_button);

        /* Draw entire scene to back buffer */
        desktop_draw();
        desktop_draw_cursor(ms.x, ms.y);

        /* Single atomic swap: back buffer → video memory */
        fb_swap();
    }
}
