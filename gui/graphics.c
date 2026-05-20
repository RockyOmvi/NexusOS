/* ============================================================================
 * NexusOS - 2D Graphics Primitives Implementation
 * ============================================================================ */

#include "graphics.h"

/* Draw rectangle outline */
void gfx_draw_rect(int32_t x, int32_t y, uint32_t w, uint32_t h, color_t color) {
    /* Top and bottom */
    for (uint32_t i = 0; i < w; i++) {
        fb_put_pixel(x + i, y, color);
        fb_put_pixel(x + i, y + h - 1, color);
    }
    /* Left and right */
    for (uint32_t i = 0; i < h; i++) {
        fb_put_pixel(x, y + i, color);
        fb_put_pixel(x + w - 1, y + i, color);
    }
}

/* Fill rectangle */
void gfx_fill_rect(int32_t x, int32_t y, uint32_t w, uint32_t h, color_t color) {
    for (uint32_t j = 0; j < h; j++) {
        for (uint32_t i = 0; i < w; i++) {
            fb_put_pixel(x + i, y + j, color);
        }
    }
}

/* Helper to draw horizontal line for rounded rect */
static void draw_hline(int32_t x, int32_t y, uint32_t w, color_t color) {
    for (uint32_t i = 0; i < w; i++) {
        fb_put_pixel(x + i, y, color);
    }
}

/* Draw rounded rectangle outline */
void gfx_draw_rounded_rect(int32_t x, int32_t y, uint32_t w, uint32_t h,
                            uint32_t r, color_t color) {
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;

    /* Horizontal lines */
    for (uint32_t i = r; i < w - r; i++) {
        fb_put_pixel(x + i, y, color);
        fb_put_pixel(x + i, y + h - 1, color);
    }
    /* Vertical lines */
    for (uint32_t i = r; i < h - r; i++) {
        fb_put_pixel(x, y + i, color);
        fb_put_pixel(x + w - 1, y + i, color);
    }
    /* Corners using midpoint circle algorithm */
    int32_t cx, cy, d;
    cx = 0; cy = r; d = 1 - r;
    while (cx <= cy) {
        /* Top-left */
        fb_put_pixel(x + r - cx, y + r - cy, color);
        fb_put_pixel(x + r - cy, y + r - cx, color);
        /* Top-right */
        fb_put_pixel(x + w - 1 - r + cx, y + r - cy, color);
        fb_put_pixel(x + w - 1 - r + cy, y + r - cx, color);
        /* Bottom-left */
        fb_put_pixel(x + r - cx, y + h - 1 - r + cy, color);
        fb_put_pixel(x + r - cy, y + h - 1 - r + cx, color);
        /* Bottom-right */
        fb_put_pixel(x + w - 1 - r + cx, y + h - 1 - r + cy, color);
        fb_put_pixel(x + w - 1 - r + cy, y + h - 1 - r + cx, color);

        if (d < 0) { d += 2 * cx + 3; }
        else { d += 2 * (cx - cy) + 5; cy--; }
        cx++;
    }
}

/* Fill rounded rectangle */
void gfx_fill_rounded_rect(int32_t x, int32_t y, uint32_t w, uint32_t h,
                            uint32_t r, color_t color) {
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;

    /* Fill center rectangle */
    gfx_fill_rect(x + r, y, w - 2 * r, h, color);
    /* Fill left and right rectangles */
    gfx_fill_rect(x, y + r, r, h - 2 * r, color);
    gfx_fill_rect(x + w - r, y + r, r, h - 2 * r, color);

    /* Fill corners using midpoint circle */
    int32_t cx = 0, cy = r, d = 1 - r;
    while (cx <= cy) {
        draw_hline(x + r - cx, y + r - cy, cx, color);
        draw_hline(x + w - r, y + r - cy, cx, color);
        draw_hline(x + r - cy, y + r - cx, cy, color);
        draw_hline(x + w - r, y + r - cx, cy, color);
        draw_hline(x + r - cx, y + h - 1 - r + cy, cx, color);
        draw_hline(x + w - r, y + h - 1 - r + cy, cx, color);
        draw_hline(x + r - cy, y + h - 1 - r + cx, cy, color);
        draw_hline(x + w - r, y + h - 1 - r + cx, cy, color);

        if (d < 0) { d += 2 * cx + 3; }
        else { d += 2 * (cx - cy) + 5; cy--; }
        cx++;
    }
}

/* Bresenham's line algorithm */
void gfx_draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, color_t color) {
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t sx = dx > 0 ? 1 : -1;
    int32_t sy = dy > 0 ? 1 : -1;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    int32_t err = dx - dy;

    while (1) {
        fb_put_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

/* Midpoint circle algorithm - outline */
void gfx_draw_circle(int32_t cx, int32_t cy, int32_t r, color_t color) {
    int32_t x = 0, y = r, d = 1 - r;
    while (x <= y) {
        fb_put_pixel(cx + x, cy + y, color);
        fb_put_pixel(cx - x, cy + y, color);
        fb_put_pixel(cx + x, cy - y, color);
        fb_put_pixel(cx - x, cy - y, color);
        fb_put_pixel(cx + y, cy + x, color);
        fb_put_pixel(cx - y, cy + x, color);
        fb_put_pixel(cx + y, cy - x, color);
        fb_put_pixel(cx - y, cy - x, color);
        if (d < 0) { d += 2 * x + 3; }
        else { d += 2 * (x - y) + 5; y--; }
        x++;
    }
}

/* Filled circle */
void gfx_fill_circle(int32_t cx, int32_t cy, int32_t r, color_t color) {
    int32_t x = 0, y = r, d = 1 - r;
    while (x <= y) {
        draw_hline(cx - x, cy + y, 2 * x + 1, color);
        draw_hline(cx - x, cy - y, 2 * x + 1, color);
        draw_hline(cx - y, cy + x, 2 * y + 1, color);
        draw_hline(cx - y, cy - x, 2 * y + 1, color);
        if (d < 0) { d += 2 * x + 3; }
        else { d += 2 * (x - y) + 5; y--; }
        x++;
    }
}

/* Vertical gradient */
void gfx_draw_gradient_v(int32_t x, int32_t y, uint32_t w, uint32_t h,
                          color_t top, color_t bottom) {
    for (uint32_t j = 0; j < h; j++) {
        uint8_t r = color_r(top) + (color_r(bottom) - color_r(top)) * j / h;
        uint8_t g = color_g(top) + (color_g(bottom) - color_g(top)) * j / h;
        uint8_t b = color_b(top) + (color_b(bottom) - color_b(top)) * j / h;
        uint8_t a = color_a(top) + (color_a(bottom) - color_a(top)) * j / h;
        color_t c = make_color(r, g, b, a);
        for (uint32_t i = 0; i < w; i++) {
            fb_put_pixel(x + i, y + j, c);
        }
    }
}

/* Horizontal gradient */
void gfx_draw_gradient_h(int32_t x, int32_t y, uint32_t w, uint32_t h,
                          color_t left, color_t right) {
    for (uint32_t i = 0; i < w; i++) {
        uint8_t r = color_r(left) + (color_r(right) - color_r(left)) * i / w;
        uint8_t g = color_g(left) + (color_g(right) - color_g(left)) * i / w;
        uint8_t b = color_b(left) + (color_b(right) - color_b(left)) * i / w;
        uint8_t a = color_a(left) + (color_a(right) - color_a(left)) * i / w;
        color_t c = make_color(r, g, b, a);
        for (uint32_t j = 0; j < h; j++) {
            fb_put_pixel(x + i, y + j, c);
        }
    }
}

bool rect_contains(rect_t* r, int32_t px, int32_t py) {
    return px >= r->x && px < r->x + (int32_t)r->width &&
           py >= r->y && py < r->y + (int32_t)r->height;
}

bool rect_intersects(rect_t* a, rect_t* b) {
    return a->x < b->x + (int32_t)b->width &&
           a->x + (int32_t)a->width > b->x &&
           a->y < b->y + (int32_t)b->height &&
           a->y + (int32_t)a->height > b->y;
}
