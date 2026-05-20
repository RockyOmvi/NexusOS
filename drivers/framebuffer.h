/* ============================================================================
 * NexusOS - Framebuffer Display Driver
 * ============================================================================
 * Provides direct access to the VESA/VBE linear framebuffer for pixel-level
 * rendering. Supports double-buffering for flicker-free graphics.
 * ============================================================================ */

#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "../kernel/types.h"

/* Color type: 0xAARRGGBB */
typedef uint32_t color_t;

/* Common colors */
#define COLOR_BLACK         0xFF000000
#define COLOR_WHITE         0xFFFFFFFF
#define COLOR_RED           0xFFFF0000
#define COLOR_GREEN         0xFF00FF00
#define COLOR_BLUE          0xFF0000FF
#define COLOR_TRANSPARENT   0x00000000

/* NexusOS Theme Colors - Modern dark theme */
#define COLOR_BG_DARK       0xFF0D1117
#define COLOR_BG_MEDIUM     0xFF161B22
#define COLOR_BG_LIGHT      0xFF21262D
#define COLOR_BG_LIGHTER    0xFF30363D
#define COLOR_ACCENT        0xFF58A6FF
#define COLOR_ACCENT_HOVER  0xFF79C0FF
#define COLOR_ACCENT_DIM    0xFF1F6FEB
#define COLOR_SUCCESS       0xFF3FB950
#define COLOR_WARNING       0xFFD29922
#define COLOR_DANGER        0xFFF85149
#define COLOR_TEXT_PRIMARY  0xFFC9D1D9
#define COLOR_TEXT_SECONDARY 0xFF8B949E
#define COLOR_TEXT_DIM      0xFF484F58
#define COLOR_BORDER        0xFF30363D
#define COLOR_TASKBAR       0xE6161B22
#define COLOR_WINDOW_TITLE  0xFF1C2128
#define COLOR_WINDOW_BODY   0xF2161B22
#define COLOR_GRADIENT_START 0xFF1A1E2E
#define COLOR_GRADIENT_END  0xFF0D1117

/* Make a color from RGBA components */
static inline color_t make_color(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

/* Extract color components */
static inline uint8_t color_r(color_t c) { return (c >> 16) & 0xFF; }
static inline uint8_t color_g(color_t c) { return (c >> 8) & 0xFF; }
static inline uint8_t color_b(color_t c) { return c & 0xFF; }
static inline uint8_t color_a(color_t c) { return (c >> 24) & 0xFF; }

/* Alpha blend two colors */
static inline color_t alpha_blend(color_t fg, color_t bg) {
    uint8_t a = color_a(fg);
    if (a == 255) return fg;
    if (a == 0) return bg;

    uint8_t r = (color_r(fg) * a + color_r(bg) * (255 - a)) / 255;
    uint8_t g = (color_g(fg) * a + color_g(bg) * (255 - a)) / 255;
    uint8_t b = (color_b(fg) * a + color_b(bg) * (255 - a)) / 255;
    return make_color(r, g, b, 255);
}

void     fb_init(uint32_t addr, uint32_t width, uint32_t height,
                  uint32_t pitch, uint8_t bpp);
void     fb_set_backbuffer(uint32_t* buffer); /* Enable double buffering */
void     fb_clear(color_t color);
void     fb_put_pixel(int32_t x, int32_t y, color_t color);
color_t  fb_get_pixel(int32_t x, int32_t y);
void     fb_swap(void);                /* Swap back buffer to screen */
uint32_t fb_get_width(void);
uint32_t fb_get_height(void);
uint32_t* fb_get_backbuffer(void);

#endif /* FRAMEBUFFER_H */
