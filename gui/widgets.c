/* ============================================================================
 * NexusOS - Widget Toolkit Implementation
 * ============================================================================ */

#include "widgets.h"
#include "../kernel/string.h"

/* Draw a styled button with hover/press effects */
void widget_draw_button(button_t* btn) {
    color_t bg = btn->bg_color;
    if (btn->pressed) {
        bg = COLOR_ACCENT_DIM;
    } else if (btn->hovered) {
        bg = btn->hover_color;
    }

    /* Button body with rounded corners */
    gfx_fill_rounded_rect(btn->x, btn->y, btn->width, btn->height, 6, bg);

    /* Button border */
    gfx_draw_rounded_rect(btn->x, btn->y, btn->width, btn->height, 6, COLOR_BORDER);

    /* Center text */
    uint32_t text_w = font_string_width(btn->label);
    int32_t tx = btn->x + (btn->width - text_w) / 2;
    int32_t ty = btn->y + (btn->height - FONT_HEIGHT) / 2;
    font_draw_string_transparent(tx, ty, btn->label, btn->text_color);
}

/* Draw a text label */
void widget_draw_label(label_t* lbl) {
    font_draw_string_transparent(lbl->x, lbl->y, lbl->text, lbl->color);
}

/* Draw a progress bar */
void widget_draw_progressbar(progressbar_t* pb) {
    /* Background */
    gfx_fill_rounded_rect(pb->x, pb->y, pb->width, pb->height, 4, pb->bg_color);

    /* Fill */
    if (pb->value > 0) {
        uint32_t fill_w = (pb->width * pb->value) / 100;
        if (fill_w > 0) {
            gfx_fill_rounded_rect(pb->x, pb->y, fill_w, pb->height, 4, pb->fill_color);
        }
    }

    /* Border */
    gfx_draw_rounded_rect(pb->x, pb->y, pb->width, pb->height, 4, COLOR_BORDER);
}

/* Draw a text box */
void widget_draw_textbox(textbox_t* tb) {
    /* Background */
    gfx_fill_rounded_rect(tb->x, tb->y, tb->width, tb->height, 4, tb->bg_color);

    /* Border (highlight when focused) */
    color_t border = tb->focused ? COLOR_ACCENT : tb->border_color;
    gfx_draw_rounded_rect(tb->x, tb->y, tb->width, tb->height, 4, border);

    /* Text */
    int32_t tx = tb->x + 8;
    int32_t ty = tb->y + (tb->height - FONT_HEIGHT) / 2;
    font_draw_string_transparent(tx, ty, tb->text, tb->text_color);

    /* Cursor */
    if (tb->focused) {
        int32_t cx = tx + tb->cursor_pos * FONT_WIDTH;
        gfx_fill_rect(cx, ty, 2, FONT_HEIGHT, COLOR_ACCENT);
    }
}

void widget_init_button(button_t* btn, int32_t x, int32_t y, uint32_t w,
                        uint32_t h, const char* label) {
    btn->x = x;
    btn->y = y;
    btn->width = w;
    btn->height = h;
    strncpy(btn->label, label, 31);
    btn->bg_color = COLOR_BG_LIGHTER;
    btn->text_color = COLOR_TEXT_PRIMARY;
    btn->hover_color = COLOR_ACCENT_DIM;
    btn->hovered = false;
    btn->pressed = false;
    btn->on_click = NULL;
    btn->click_data = NULL;
}

void widget_init_label(label_t* lbl, int32_t x, int32_t y, const char* text,
                       color_t color) {
    lbl->x = x;
    lbl->y = y;
    strncpy(lbl->text, text, 127);
    lbl->color = color;
}

void widget_init_progressbar(progressbar_t* pb, int32_t x, int32_t y,
                             uint32_t w, uint32_t h) {
    pb->x = x;
    pb->y = y;
    pb->width = w;
    pb->height = h;
    pb->value = 0;
    pb->bg_color = COLOR_BG_DARK;
    pb->fill_color = COLOR_ACCENT;
}

bool widget_button_contains(button_t* btn, int32_t mx, int32_t my) {
    return mx >= btn->x && mx < btn->x + (int32_t)btn->width &&
           my >= btn->y && my < btn->y + (int32_t)btn->height;
}
