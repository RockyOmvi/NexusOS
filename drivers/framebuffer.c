/* ============================================================================
 * NexusOS - Framebuffer Display Driver Implementation
 * ============================================================================
 * Double-buffered framebuffer driver. All drawing goes to the back buffer,
 * then fb_swap() copies it to video memory in one fast operation.
 * ============================================================================ */

#include "framebuffer.h"
#include "../kernel/string.h"

static uint32_t* fb_addr = NULL;        /* Physical framebuffer (video memory) */
static uint32_t* back_buffer = NULL;    /* Back buffer for double buffering */
static uint32_t  fb_width = 0;
static uint32_t  fb_height = 0;
static uint32_t  fb_pitch = 0;          /* Bytes per scanline */
static uint8_t   fb_bpp = 0;
static uint32_t  fb_size_bytes = 0;     /* Total framebuffer size in bytes */

void fb_init(uint32_t addr, uint32_t width, uint32_t height,
              uint32_t pitch, uint8_t bpp) {
    fb_addr   = (uint32_t*)addr;
    fb_width  = width;
    fb_height = height;
    fb_pitch  = pitch;
    fb_bpp    = bpp;
    fb_size_bytes = width * height * (bpp / 8);
    back_buffer = NULL;
}

void fb_set_backbuffer(uint32_t* buffer) {
    back_buffer = buffer;
    /* Clear the back buffer initially */
    if (back_buffer) {
        memset(back_buffer, 0, fb_size_bytes);
    }
}

/* Fast memcpy using x86 rep movsd (copies 4 bytes per iteration) */
static inline void fast_copy_32(uint32_t* dest, const uint32_t* src, uint32_t count) {
    __asm__ volatile (
        "rep movsl"
        : "+D"(dest), "+S"(src), "+c"(count)
        :
        : "memory"
    );
}

/* Fast memset using x86 rep stosd */
static inline void fast_fill_32(uint32_t* dest, uint32_t value, uint32_t count) {
    __asm__ volatile (
        "rep stosl"
        : "+D"(dest), "+c"(count)
        : "a"(value)
        : "memory"
    );
}

void fb_clear(color_t color) {
    uint32_t* buffer = back_buffer ? back_buffer : fb_addr;
    uint32_t pixel_count = fb_width * fb_height;
    fast_fill_32(buffer, color, pixel_count);
}

void fb_put_pixel(int32_t x, int32_t y, color_t color) {
    if (x < 0 || x >= (int32_t)fb_width || y < 0 || y >= (int32_t)fb_height)
        return;

    uint32_t* buffer = back_buffer ? back_buffer : fb_addr;
    uint32_t offset = y * (fb_pitch / 4) + x;

    /* Alpha blending */
    uint8_t alpha = color_a(color);
    if (alpha == 255) {
        buffer[offset] = color;
    } else if (alpha > 0) {
        buffer[offset] = alpha_blend(color, buffer[offset]);
    }
}

color_t fb_get_pixel(int32_t x, int32_t y) {
    if (x < 0 || x >= (int32_t)fb_width || y < 0 || y >= (int32_t)fb_height)
        return COLOR_BLACK;

    uint32_t* buffer = back_buffer ? back_buffer : fb_addr;
    return buffer[y * (fb_pitch / 4) + x];
}

void fb_swap(void) {
    if (back_buffer) {
        /* Use fast x86 rep movsd to copy entire buffer to video memory */
        uint32_t dword_count = fb_size_bytes / 4;
        fast_copy_32(fb_addr, back_buffer, dword_count);
    }
}

uint32_t fb_get_width(void) { return fb_width; }
uint32_t fb_get_height(void) { return fb_height; }
uint32_t* fb_get_backbuffer(void) { return back_buffer; }
