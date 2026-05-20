/* ============================================================================
 * NexusOS - Bitmap Font Renderer
 * ============================================================================ */

#ifndef FONT_H
#define FONT_H

#include "../kernel/types.h"
#include "../drivers/framebuffer.h"

#define FONT_WIDTH  8
#define FONT_HEIGHT 16

void font_draw_char(int32_t x, int32_t y, char c, color_t fg, color_t bg);
void font_draw_string(int32_t x, int32_t y, const char* str, color_t fg, color_t bg);
void font_draw_string_transparent(int32_t x, int32_t y, const char* str, color_t fg);
uint32_t font_string_width(const char* str);

/* Font bitmap data (defined in font_data.c) */
extern const uint8_t font_bitmap[256][16];

#endif /* FONT_H */
