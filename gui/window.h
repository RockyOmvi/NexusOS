/* ============================================================================
 * NexusOS - Window Manager
 * ============================================================================ */

#ifndef WINDOW_H
#define WINDOW_H

#include "../kernel/types.h"
#include "../drivers/framebuffer.h"
#include "../drivers/keyboard.h"
#include "graphics.h"

#define MAX_WINDOWS 32
#define TITLE_BAR_HEIGHT 32
#define WINDOW_BORDER 1
#define CLOSE_BTN_SIZE 14
#define MIN_BTN_SIZE 14
#define MAX_BTN_SIZE 14

/* Window flags */
#define WIN_FLAG_VISIBLE    (1 << 0)
#define WIN_FLAG_MOVABLE    (1 << 1)
#define WIN_FLAG_RESIZABLE  (1 << 2)
#define WIN_FLAG_HAS_TITLE  (1 << 3)
#define WIN_FLAG_FOCUSED    (1 << 4)
#define WIN_FLAG_MINIMIZED  (1 << 5)
#define WIN_FLAG_MAXIMIZED  (1 << 6)

/* Forward declaration */
struct window;

/* Window draw callback */
typedef void (*window_draw_fn)(struct window* win);
typedef void (*window_event_fn)(struct window* win, int32_t mx, int32_t my, bool click);
typedef void (*window_key_fn)(struct window* win, key_event_t event);

/* Window structure */
typedef struct window {
    uint32_t id;
    char     title[64];
    int32_t  x, y;
    uint32_t width, height;
    uint32_t flags;
    color_t  bg_color;

    /* Callbacks */
    window_draw_fn  on_draw;
    window_event_fn on_event;
    window_key_fn   on_key;
    void*    user_data;

    /* For restore after maximize */
    int32_t  restore_x, restore_y;
    uint32_t restore_w, restore_h;
} window_t;

/* Window manager state */
typedef enum {
    WM_IDLE,
    WM_DRAGGING,
    WM_RESIZING
} wm_state_t;

void      wm_init(void);
window_t* wm_create_window(const char* title, int32_t x, int32_t y,
                            uint32_t w, uint32_t h, uint32_t flags);
void      wm_destroy_window(window_t* win);
void      wm_draw_all(void);
void      wm_handle_mouse(int32_t mx, int32_t my, bool left, bool right);
void      wm_bring_to_front(window_t* win);
window_t* wm_get_window(uint32_t id);
uint32_t  wm_get_window_count(void);
window_t* wm_get_window_at(uint32_t index);

#endif /* WINDOW_H */
