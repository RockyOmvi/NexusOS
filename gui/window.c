/* ============================================================================
 * NexusOS - Window Manager Implementation
 * ============================================================================ */

#include "window.h"
#include "font.h"
#include "../kernel/string.h"
#include "../kernel/heap.h"

static window_t* windows[MAX_WINDOWS];
static uint32_t  window_count = 0;
static uint32_t  next_id = 1;

/* Drag state */
static wm_state_t wm_state = WM_IDLE;
static window_t*  drag_window = NULL;
static int32_t    drag_offset_x = 0;
static int32_t    drag_offset_y = 0;
static bool       prev_left = false;

void wm_init(void) {
    for (int i = 0; i < MAX_WINDOWS; i++) {
        windows[i] = NULL;
    }
    window_count = 0;
    next_id = 1;
}

window_t* wm_create_window(const char* title, int32_t x, int32_t y,
                            uint32_t w, uint32_t h, uint32_t flags) {
    if (window_count >= MAX_WINDOWS) return NULL;

    window_t* win = (window_t*)kmalloc(sizeof(window_t));
    if (!win) return NULL;

    memset(win, 0, sizeof(window_t));
    win->id = next_id++;
    strncpy(win->title, title, 63);
    win->x = x;
    win->y = y;
    win->width = w;
    win->height = h;
    win->flags = flags | WIN_FLAG_VISIBLE;
    win->bg_color = COLOR_WINDOW_BODY;
    win->on_draw = NULL;
    win->on_event = NULL;
    win->on_key = NULL;
    win->user_data = NULL;

    windows[window_count++] = win;
    return win;
}

void wm_destroy_window(window_t* win) {
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i] == win) {
            kfree(win);
            /* Shift remaining windows */
            for (uint32_t j = i; j < window_count - 1; j++) {
                windows[j] = windows[j + 1];
            }
            windows[--window_count] = NULL;
            return;
        }
    }
}

void wm_bring_to_front(window_t* win) {
    /* Find window */
    int idx = -1;
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i] == win) { idx = i; break; }
        windows[i]->flags &= ~WIN_FLAG_FOCUSED;
    }
    if (idx < 0) return;

    /* Move to end (top of z-order) */
    for (uint32_t i = idx; i < window_count - 1; i++) {
        windows[i] = windows[i + 1];
        windows[i]->flags &= ~WIN_FLAG_FOCUSED;
    }
    windows[window_count - 1] = win;
    win->flags |= WIN_FLAG_FOCUSED;
}

/* Draw a single window's title bar and border */
static void draw_window_chrome(window_t* win) {
    bool focused = (win->flags & WIN_FLAG_FOCUSED) != 0;
    bool has_title = (win->flags & WIN_FLAG_HAS_TITLE) != 0;

    int32_t wx = win->x;
    int32_t wy = win->y;
    uint32_t ww = win->width;
    uint32_t total_h = win->height + (has_title ? TITLE_BAR_HEIGHT : 0);

    /* Window shadow */
    gfx_fill_rect(wx + 4, wy + 4, ww, total_h, make_color(0, 0, 0, 80));

    /* Window body background */
    gfx_fill_rect(wx, wy + (has_title ? TITLE_BAR_HEIGHT : 0), ww, win->height, win->bg_color);

    if (has_title) {
        /* Title bar with gradient */
        color_t title_bg = focused ? COLOR_WINDOW_TITLE : COLOR_BG_LIGHT;
        gfx_fill_rect(wx, wy, ww, TITLE_BAR_HEIGHT, title_bg);

        /* Title bar bottom line */
        gfx_fill_rect(wx, wy + TITLE_BAR_HEIGHT - 1, ww, 1, COLOR_BORDER);

        /* Title text */
        color_t text_color = focused ? COLOR_TEXT_PRIMARY : COLOR_TEXT_SECONDARY;
        font_draw_string_transparent(wx + 12, wy + 8, win->title, text_color);

        /* Close button (red circle) */
        int32_t btn_x = wx + ww - 24;
        int32_t btn_y = wy + 9;
        gfx_fill_circle(btn_x, btn_y, CLOSE_BTN_SIZE / 2, COLOR_DANGER);

        /* Minimize button (yellow circle) */
        btn_x -= 22;
        gfx_fill_circle(btn_x, btn_y, MIN_BTN_SIZE / 2, COLOR_WARNING);

        /* Maximize button (green circle) */
        btn_x -= 22;
        gfx_fill_circle(btn_x, btn_y, MAX_BTN_SIZE / 2, COLOR_SUCCESS);
    }

    /* Border */
    color_t border = focused ? COLOR_ACCENT_DIM : COLOR_BORDER;
    gfx_draw_rect(wx, wy, ww, total_h, border);
}

void wm_draw_all(void) {
    /* Draw all windows bottom to top */
    for (uint32_t i = 0; i < window_count; i++) {
        window_t* win = windows[i];
        if (!(win->flags & WIN_FLAG_VISIBLE)) continue;
        if (win->flags & WIN_FLAG_MINIMIZED) continue;

        draw_window_chrome(win);

        /* Call window's custom draw callback */
        if (win->on_draw) {
            win->on_draw(win);
        }
    }
}

void wm_handle_mouse(int32_t mx, int32_t my, bool left, bool right) {
    (void)right;
    bool just_pressed = left && !prev_left;
    bool just_released = !left && prev_left;
    prev_left = left;

    if (wm_state == WM_DRAGGING) {
        if (left && drag_window) {
            drag_window->x = mx - drag_offset_x;
            drag_window->y = my - drag_offset_y;
            /* Keep window on screen */
            if (drag_window->y < 0) drag_window->y = 0;
        }
        if (just_released) {
            wm_state = WM_IDLE;
            drag_window = NULL;
        }
        return;
    }

    if (just_pressed) {
        /* Find the topmost window under the cursor (iterate from top) */
        for (int32_t i = window_count - 1; i >= 0; i--) {
            window_t* win = windows[i];
            if (!(win->flags & WIN_FLAG_VISIBLE)) continue;
            if (win->flags & WIN_FLAG_MINIMIZED) continue;

            bool has_title = (win->flags & WIN_FLAG_HAS_TITLE) != 0;
            uint32_t total_h = win->height + (has_title ? TITLE_BAR_HEIGHT : 0);

            rect_t wr = {win->x, win->y, win->width, total_h};
            if (!rect_contains(&wr, mx, my)) continue;

            /* Bring to front */
            wm_bring_to_front(win);

            /* Check if click is on title bar */
            if (has_title && my < win->y + (int32_t)TITLE_BAR_HEIGHT) {
                /* Check close button */
                int32_t close_x = win->x + win->width - 24;
                int32_t close_y = win->y + 9;
                int32_t dx = mx - close_x;
                int32_t dy = my - close_y;
                if (dx * dx + dy * dy <= (CLOSE_BTN_SIZE/2) * (CLOSE_BTN_SIZE/2)) {
                    wm_destroy_window(win);
                    return;
                }

                /* Check minimize button */
                int32_t min_x = close_x - 22;
                dx = mx - min_x;
                dy = my - close_y;
                if (dx * dx + dy * dy <= (MIN_BTN_SIZE/2) * (MIN_BTN_SIZE/2)) {
                    win->flags |= WIN_FLAG_MINIMIZED;
                    return;
                }

                /* Start dragging */
                if (win->flags & WIN_FLAG_MOVABLE) {
                    wm_state = WM_DRAGGING;
                    drag_window = win;
                    drag_offset_x = mx - win->x;
                    drag_offset_y = my - win->y;
                }
            } else {
                /* Click in window content area */
                if (win->on_event) {
                    int32_t content_y = win->y + (has_title ? TITLE_BAR_HEIGHT : 0);
                    win->on_event(win, mx - win->x, my - content_y, true);
                }
            }
            return;
        }
    }
}

window_t* wm_get_window(uint32_t id) {
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i]->id == id) return windows[i];
    }
    return NULL;
}

uint32_t wm_get_window_count(void) { return window_count; }

window_t* wm_get_window_at(uint32_t index) {
    if (index < window_count) return windows[index];
    return NULL;
}
