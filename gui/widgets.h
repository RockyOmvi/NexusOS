/* ============================================================================
 * NexusOS - Widget Toolkit
 * ============================================================================ */

#ifndef WIDGETS_H
#define WIDGETS_H

#include "../kernel/types.h"
#include "../drivers/framebuffer.h"
#include "graphics.h"
#include "font.h"

/* Button widget */
typedef struct {
    int32_t  x, y;
    uint32_t width, height;
    char     label[32];
    color_t  bg_color;
    color_t  text_color;
    color_t  hover_color;
    bool     hovered;
    bool     pressed;
    void     (*on_click)(void* data);
    void*    click_data;
} button_t;

/* Label widget */
typedef struct {
    int32_t  x, y;
    char     text[128];
    color_t  color;
} label_t;

/* Progress bar widget */
typedef struct {
    int32_t  x, y;
    uint32_t width, height;
    uint32_t value;                     /* 0-100 */
    color_t  bg_color;
    color_t  fill_color;
} progressbar_t;

/* Text box (simple single-line) */
typedef struct {
    int32_t  x, y;
    uint32_t width, height;
    char     text[256];
    uint32_t cursor_pos;
    bool     focused;
    color_t  bg_color;
    color_t  text_color;
    color_t  border_color;
} textbox_t;

/* Drawing functions */
void widget_draw_button(button_t* btn);
void widget_draw_label(label_t* lbl);
void widget_draw_progressbar(progressbar_t* pb);
void widget_draw_textbox(textbox_t* tb);

/* Initialization helpers */
void widget_init_button(button_t* btn, int32_t x, int32_t y, uint32_t w,
                        uint32_t h, const char* label);
void widget_init_label(label_t* lbl, int32_t x, int32_t y, const char* text,
                       color_t color);
void widget_init_progressbar(progressbar_t* pb, int32_t x, int32_t y,
                             uint32_t w, uint32_t h);

/* Interaction */
bool widget_button_contains(button_t* btn, int32_t mx, int32_t my);

#endif /* WIDGETS_H */
