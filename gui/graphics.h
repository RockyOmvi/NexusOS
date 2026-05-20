/* ============================================================================
 * NexusOS - 2D Graphics Primitives
 * ============================================================================ */

#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "../kernel/types.h"
#include "../drivers/framebuffer.h"

/* Rectangle structure */
typedef struct {
    int32_t x, y;
    uint32_t width, height;
} rect_t;

/* Drawing primitives */
void gfx_draw_rect(int32_t x, int32_t y, uint32_t w, uint32_t h, color_t color);
void gfx_fill_rect(int32_t x, int32_t y, uint32_t w, uint32_t h, color_t color);
void gfx_draw_rounded_rect(int32_t x, int32_t y, uint32_t w, uint32_t h,
                            uint32_t radius, color_t color);
void gfx_fill_rounded_rect(int32_t x, int32_t y, uint32_t w, uint32_t h,
                            uint32_t radius, color_t color);
void gfx_draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, color_t color);
void gfx_draw_circle(int32_t cx, int32_t cy, int32_t r, color_t color);
void gfx_fill_circle(int32_t cx, int32_t cy, int32_t r, color_t color);
void gfx_draw_gradient_v(int32_t x, int32_t y, uint32_t w, uint32_t h,
                          color_t top, color_t bottom);
void gfx_draw_gradient_h(int32_t x, int32_t y, uint32_t w, uint32_t h,
                          color_t left, color_t right);

/* Utility */
bool rect_contains(rect_t* r, int32_t px, int32_t py);
bool rect_intersects(rect_t* a, rect_t* b);

#endif /* GRAPHICS_H */
