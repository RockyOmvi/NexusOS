/* ============================================================================
 * NexusOS - Font Renderer Implementation
 * ============================================================================ */

#include "font.h"
#include "../kernel/string.h"

void font_draw_char(int32_t x, int32_t y, char c, color_t fg, color_t bg) {
    uint8_t idx = (uint8_t)c;
    for (int row = 0; row < FONT_HEIGHT; row++) {
        uint8_t bits = font_bitmap[idx][row];
        for (int col = 0; col < FONT_WIDTH; col++) {
            if (bits & (0x80 >> col)) {
                fb_put_pixel(x + col, y + row, fg);
            } else if (color_a(bg) > 0) {
                fb_put_pixel(x + col, y + row, bg);
            }
        }
    }
}

void font_draw_string(int32_t x, int32_t y, const char* str, color_t fg, color_t bg) {
    while (*str) {
        font_draw_char(x, y, *str, fg, bg);
        x += FONT_WIDTH;
        str++;
    }
}

void font_draw_string_transparent(int32_t x, int32_t y, const char* str, color_t fg) {
    font_draw_string(x, y, str, fg, COLOR_TRANSPARENT);
}

uint32_t font_string_width(const char* str) {
    return strlen(str) * FONT_WIDTH;
}
