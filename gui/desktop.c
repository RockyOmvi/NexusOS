/* ============================================================================
 * NexusOS - Desktop Environment Implementation
 * ============================================================================
 * Provides the desktop wallpaper, taskbar, system tray, mouse cursor,
 * and built-in application windows.
 * ============================================================================ */

#include "desktop.h"
#include "font.h"
#include "graphics.h"
#include "widgets.h"
#include "window.h"
#include "../kernel/string.h"
#include "../kernel/timer.h"
#include "../kernel/pmm.h"
#include "../kernel/heap.h"

/* Desktop icon structure */
typedef struct {
    int32_t x, y;
    char name[32];
    color_t icon_color;
    void (*on_open)(void);
} desktop_icon_t;

#define MAX_ICONS 8
static desktop_icon_t icons[MAX_ICONS];
static uint32_t icon_count = 0;

/* Taskbar buttons */
#define MAX_TASKBAR_BTNS 8
static button_t start_button;

/* ---- Desktop Wallpaper ---- */
static void draw_wallpaper(void) {
    uint32_t w = fb_get_width();
    uint32_t h = fb_get_height() - TASKBAR_HEIGHT;

    /* Dark gradient background */
    gfx_draw_gradient_v(0, 0, w, h, COLOR_GRADIENT_START, COLOR_GRADIENT_END);

    /* Subtle decorative circles (ambient background effect) */
    gfx_fill_circle(w / 4, h / 3, 120, make_color(88, 166, 255, 8));
    gfx_fill_circle(3 * w / 4, 2 * h / 3, 180, make_color(31, 111, 235, 6));
    gfx_fill_circle(w / 2, h / 2, 250, make_color(63, 185, 80, 4));

    /* NexusOS branding watermark */
    font_draw_string_transparent(w / 2 - 40, h - 30, "NexusOS v1.0", COLOR_TEXT_DIM);
}

/* ---- Desktop Icons ---- */
static void draw_icon(desktop_icon_t* icon) {
    /* Icon background (rounded square) */
    gfx_fill_rounded_rect(icon->x, icon->y, 64, 64, 12, make_color(30, 36, 45, 180));
    gfx_draw_rounded_rect(icon->x, icon->y, 64, 64, 12, COLOR_BORDER);

    /* Simple icon symbol (colored circle) */
    gfx_fill_circle(icon->x + 32, icon->y + 28, 16, icon->icon_color);

    /* Icon label */
    uint32_t tw = font_string_width(icon->name);
    int32_t tx = icon->x + (64 - tw) / 2;
    font_draw_string_transparent(tx, icon->y + 68, icon->name, COLOR_TEXT_SECONDARY);
}

static void draw_all_icons(void) {
    for (uint32_t i = 0; i < icon_count; i++) {
        draw_icon(&icons[i]);
    }
}

/* ---- Taskbar ---- */
static void draw_taskbar(void) {
    uint32_t w = fb_get_width();
    uint32_t h = fb_get_height();
    int32_t ty = h - TASKBAR_HEIGHT;

    /* Taskbar background with slight transparency */
    gfx_fill_rect(0, ty, w, TASKBAR_HEIGHT, COLOR_TASKBAR);

    /* Top border line (accent) */
    gfx_fill_rect(0, ty, w, 1, COLOR_ACCENT_DIM);

    /* Start button */
    start_button.x = 6;
    start_button.y = ty + 6;
    start_button.width = 80;
    start_button.height = 32;
    widget_draw_button(&start_button);

    /* Taskbar window buttons */
    int32_t btn_x = 96;
    for (uint32_t i = 0; i < wm_get_window_count(); i++) {
        window_t* win = wm_get_window_at(i);
        if (!win) continue;

        color_t bg = (win->flags & WIN_FLAG_FOCUSED) ? COLOR_ACCENT_DIM : COLOR_BG_LIGHTER;
        gfx_fill_rounded_rect(btn_x, ty + 6, 140, 32, 6, bg);
        gfx_draw_rounded_rect(btn_x, ty + 6, 140, 32, 6, COLOR_BORDER);

        /* Truncate title if needed */
        char truncated[16];
        strncpy(truncated, win->title, 15);
        truncated[15] = '\0';
        font_draw_string_transparent(btn_x + 10, ty + 14, truncated, COLOR_TEXT_PRIMARY);

        btn_x += 148;
    }

    /* System tray - clock */
    uint32_t ticks = timer_get_ticks();
    uint32_t seconds = ticks / 100;
    uint32_t minutes = (seconds / 60) % 60;
    uint32_t hours = (seconds / 3600) % 24;

    char time_str[16];
    time_str[0] = '0' + (hours / 10);
    time_str[1] = '0' + (hours % 10);
    time_str[2] = ':';
    time_str[3] = '0' + (minutes / 10);
    time_str[4] = '0' + (minutes % 10);
    time_str[5] = '\0';
    font_draw_string_transparent(w - 60, ty + 14, time_str, COLOR_TEXT_SECONDARY);

    /* Memory indicator */
    char mem_str[32] = "MEM: ";
    char num_buf[16];
    uint32_t free_pages = pmm_get_free_count();
    uint32_t free_mb = (free_pages * 4) / 1024;
    utoa(free_mb, num_buf, 10);
    strcat(mem_str, num_buf);
    strcat(mem_str, "MB");
    font_draw_string_transparent(w - 180, ty + 14, mem_str, COLOR_TEXT_DIM);
}

/* ---- Built-in Applications ---- */

/* About window draw callback */
static void about_draw(window_t* win) {
    int32_t cx = win->x;
    int32_t cy = win->y + TITLE_BAR_HEIGHT;

    /* NexusOS logo area */
    gfx_fill_circle(cx + win->width / 2, cy + 60, 40, COLOR_ACCENT);
    gfx_fill_circle(cx + win->width / 2, cy + 60, 30, win->bg_color);
    gfx_fill_circle(cx + win->width / 2, cy + 60, 20, COLOR_ACCENT_DIM);

    /* Title */
    font_draw_string_transparent(cx + win->width / 2 - 40, cy + 115,
                                  "NexusOS", COLOR_TEXT_PRIMARY);

    /* Version */
    font_draw_string_transparent(cx + win->width / 2 - 56, cy + 140,
                                  "Version 1.0.0", COLOR_TEXT_SECONDARY);

    /* Description */
    font_draw_string_transparent(cx + 20, cy + 180,
                                  "A custom operating system", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 200,
                                  "built entirely from scratch.", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 230,
                                  "Features:", COLOR_ACCENT);
    font_draw_string_transparent(cx + 20, cy + 250,
                                  "- Custom kernel (x86)", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 270,
                                  "- GUI window manager", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 290,
                                  "- PS/2 keyboard & mouse", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 310,
                                  "- Heap memory allocator", COLOR_TEXT_SECONDARY);
}

/* System monitor draw callback */
static void sysmon_draw(window_t* win) {
    int32_t cx = win->x + 16;
    int32_t cy = win->y + TITLE_BAR_HEIGHT + 16;

    /* CPU usage (simulated) */
    font_draw_string_transparent(cx, cy, "CPU Usage", COLOR_ACCENT);
    cy += 24;
    progressbar_t cpu_bar;
    widget_init_progressbar(&cpu_bar, cx, cy, win->width - 32, 20);
    uint32_t ticks = timer_get_ticks();
    cpu_bar.value = 15 + (ticks % 30);  /* Simulated */
    cpu_bar.fill_color = COLOR_ACCENT;
    widget_draw_progressbar(&cpu_bar);

    /* Memory usage */
    cy += 40;
    font_draw_string_transparent(cx, cy, "Memory Usage", COLOR_SUCCESS);
    cy += 24;
    progressbar_t mem_bar;
    widget_init_progressbar(&mem_bar, cx, cy, win->width - 32, 20);
    uint32_t total = pmm_get_total_count();
    uint32_t free = pmm_get_free_count();
    mem_bar.value = total > 0 ? ((total - free) * 100) / total : 0;
    mem_bar.fill_color = COLOR_SUCCESS;
    widget_draw_progressbar(&mem_bar);

    /* Memory details */
    cy += 36;
    char buf[64] = "Total: ";
    char num[16];
    utoa((total * 4) / 1024, num, 10);
    strcat(buf, num);
    strcat(buf, " MB");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);

    cy += 20;
    strcpy(buf, "Free:  ");
    utoa((free * 4) / 1024, num, 10);
    strcat(buf, num);
    strcat(buf, " MB");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);

    cy += 20;
    strcpy(buf, "Used:  ");
    utoa(((total - free) * 4) / 1024, num, 10);
    strcat(buf, num);
    strcat(buf, " MB");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);

    /* Kernel info */
    cy += 40;
    font_draw_string_transparent(cx, cy, "Kernel Info", COLOR_WARNING);
    cy += 24;
    font_draw_string_transparent(cx, cy, "Arch: x86 (i686)", COLOR_TEXT_SECONDARY);
    cy += 20;
    strcpy(buf, "Uptime: ");
    utoa(timer_get_ticks() / 100, num, 10);
    strcat(buf, num);
    strcat(buf, "s");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);
    cy += 20;
    strcpy(buf, "Windows: ");
    utoa(wm_get_window_count(), num, 10);
    strcat(buf, num);
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);
}

/* Simple terminal draw callback */
static char terminal_buffer[24][80];
static uint32_t term_lines = 0;

static void terminal_draw(window_t* win) {
    int32_t cx = win->x + 8;
    int32_t cy = win->y + TITLE_BAR_HEIGHT + 8;

    for (uint32_t i = 0; i < term_lines && i < 20; i++) {
        color_t c = (i == 0) ? COLOR_ACCENT : COLOR_TEXT_SECONDARY;
        font_draw_string_transparent(cx, cy + i * 18, terminal_buffer[i], c);
    }

    /* Cursor prompt */
    int32_t prompt_y = cy + term_lines * 18;
    font_draw_string_transparent(cx, prompt_y, "nexus> _", COLOR_SUCCESS);
}

void desktop_open_about(void) {
    window_t* win = wm_create_window("About NexusOS", 300, 100, 340, 360,
                                      WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (win) {
        win->on_draw = about_draw;
        wm_bring_to_front(win);
    }
}

void desktop_open_sysmon(void) {
    window_t* win = wm_create_window("System Monitor", 350, 80, 380, 400,
                                      WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (win) {
        win->on_draw = sysmon_draw;
        wm_bring_to_front(win);
    }
}

void desktop_open_terminal(void) {
    /* Initialize terminal buffer */
    strcpy(terminal_buffer[0], "NexusOS Terminal v1.0");
    strcpy(terminal_buffer[1], "Type 'help' for commands.");
    strcpy(terminal_buffer[2], "");
    term_lines = 3;

    window_t* win = wm_create_window("Terminal", 200, 150, 520, 380,
                                      WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (win) {
        win->bg_color = COLOR_BG_DARK;
        win->on_draw = terminal_draw;
        wm_bring_to_front(win);
    }
}

/* ---- Desktop Init ---- */
void desktop_init(void) {
    wm_init();

    /* Start button */
    widget_init_button(&start_button, 6, 0, 80, 32, "Nexus");
    start_button.bg_color = COLOR_ACCENT_DIM;
    start_button.hover_color = COLOR_ACCENT;

    /* Desktop icons */
    icons[0].x = 30; icons[0].y = 30;
    strcpy(icons[0].name, "About");
    icons[0].icon_color = COLOR_ACCENT;
    icons[0].on_open = desktop_open_about;

    icons[1].x = 30; icons[1].y = 130;
    strcpy(icons[1].name, "System");
    icons[1].icon_color = COLOR_SUCCESS;
    icons[1].on_open = desktop_open_sysmon;

    icons[2].x = 30; icons[2].y = 230;
    strcpy(icons[2].name, "Terminal");
    icons[2].icon_color = COLOR_WARNING;
    icons[2].on_open = desktop_open_terminal;

    icon_count = 3;

    /* Open About window by default */
    desktop_open_about();
}

/* ---- Desktop Drawing ---- */
void desktop_draw(void) {
    draw_wallpaper();
    draw_all_icons();
    wm_draw_all();
    draw_taskbar();
}

/* ---- Mouse Cursor ---- */
void desktop_draw_cursor(int32_t mx, int32_t my) {
    /* Arrow cursor (12x19 pixels) */
    /* Simple triangular arrow shape */
    color_t white = COLOR_WHITE;
    color_t black = COLOR_BLACK;

    /* Cursor shadow */
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j <= i && j < 8; j++) {
            fb_put_pixel(mx + j + 1, my + i + 1, make_color(0, 0, 0, 128));
        }
    }

    /* White fill */
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j <= i && j < 8; j++) {
            fb_put_pixel(mx + j, my + i, white);
        }
    }

    /* Black outline */
    for (int i = 0; i < 12; i++) {
        fb_put_pixel(mx, my + i, black);       /* Left edge */
        if (i < 8) fb_put_pixel(mx + i, my + i, black);  /* Diagonal */
    }
    /* Bottom edge */
    for (int j = 0; j < 8; j++) {
        fb_put_pixel(mx + j, my + 11, black);
    }
}

/* ---- Mouse Handling ---- */
void desktop_handle_mouse(int32_t mx, int32_t my, bool left, bool right) {
    /* Check icon clicks */
    static bool prev_left = false;
    bool just_clicked = left && !prev_left;
    prev_left = left;

    if (just_clicked) {
        for (uint32_t i = 0; i < icon_count; i++) {
            rect_t ir = {icons[i].x, icons[i].y, 64, 64};
            if (rect_contains(&ir, mx, my)) {
                if (icons[i].on_open) icons[i].on_open();
                return;
            }
        }

        /* Check taskbar start button */
        uint32_t h = fb_get_height();
        int32_t ty = h - TASKBAR_HEIGHT;
        if (mx >= 6 && mx < 86 && my >= ty + 6 && my < ty + 38) {
            desktop_open_about();
            return;
        }

        /* Check taskbar window buttons */
        int32_t btn_x = 96;
        for (uint32_t i = 0; i < wm_get_window_count(); i++) {
            window_t* win = wm_get_window_at(i);
            if (!win) continue;
            if (mx >= btn_x && mx < btn_x + 140 && my >= ty + 6 && my < ty + 38) {
                if (win->flags & WIN_FLAG_MINIMIZED) {
                    win->flags &= ~WIN_FLAG_MINIMIZED;
                }
                wm_bring_to_front(win);
                return;
            }
            btn_x += 148;
        }
    }

    /* Forward to window manager */
    wm_handle_mouse(mx, my, left, right);
}
