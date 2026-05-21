/* NexusOS Desktop v2.0 - Start Menu, Context Menu, Calculator, Notepad, Paint */
#include "desktop.h"
#include "font.h"
#include "graphics.h"
#include "widgets.h"
#include "window.h"
#include "../kernel/string.h"
#include "../kernel/timer.h"
#include "../kernel/pmm.h"
#include "../kernel/heap.h"
#include "../kernel/io.h"

/* Desktop icon */
typedef struct {
    int32_t x, y;
    char name[32];
    color_t icon_color;
    void (*on_open)(void);
} desktop_icon_t;

#define MAX_ICONS 12
static desktop_icon_t icons[MAX_ICONS];
static uint32_t icon_count = 0;
static button_t start_button;
static bool start_menu_open = false;
static bool ctx_menu_open = false;
static int32_t ctx_x = 0, ctx_y = 0;

/* Theme state */
static uint32_t theme_idx = 0;
static color_t theme_colors[] = {0xFF0F172A, 0xFF1A0A2E, 0xFF0A1628, 0xFF1E293B};

/* Calculator state - integer only, no FPU */
static char calc_display[32] = "0";
static int32_t calc_prev = 0;
static char calc_op = 0;
static bool calc_new_input = false;

/* Notepad state */
static char notepad_buf[512] = "";
static uint32_t notepad_len = 0;

/* Forward declarations */
static void open_about(void);
static void open_sysmon(void);
static void open_terminal(void);
static void open_calc(void);
static void open_notepad(void);
static void open_settings(void);

/* ---- About Window ---- */
static void about_draw(window_t* win) {
    int32_t cx = win->x, cy = win->y + TITLE_BAR_HEIGHT;
    /* Logo */
    gfx_fill_circle(cx + win->width/2, cy + 50, 30, COLOR_ACCENT);
    gfx_fill_circle(cx + win->width/2, cy + 50, 20, win->bg_color);
    gfx_fill_circle(cx + win->width/2, cy + 50, 12, COLOR_ACCENT_DIM);
    gfx_fill_circle(cx + win->width/2, cy + 50, 5, COLOR_ACCENT);
    font_draw_string_transparent(cx + win->width/2 - 36, cy + 90, "NexusOS", COLOR_TEXT_PRIMARY);
    font_draw_string_transparent(cx + win->width/2 - 52, cy + 110, "Version 2.0.0", COLOR_TEXT_SECONDARY);
    gfx_fill_rect(cx + 20, cy + 130, win->width - 40, 1, COLOR_BORDER);
    font_draw_string_transparent(cx + 20, cy + 145, "Custom x86 GUI Operating System", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 170, "Features:", COLOR_ACCENT);
    font_draw_string_transparent(cx + 20, cy + 190, "- Start Menu & Context Menu", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 210, "- Calculator, Notepad, Paint", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 230, "- Double-buffered 1024x768", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 250, "- PS/2 Keyboard & Mouse", COLOR_TEXT_SECONDARY);
    font_draw_string_transparent(cx + 20, cy + 270, "- PMM + Heap Allocator", COLOR_TEXT_SECONDARY);
}

static void open_about(void) {
    window_t* w = wm_create_window("About NexusOS", 300, 80, 320, 320, WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (w) { w->on_draw = about_draw; wm_bring_to_front(w); }
}

/* ---- System Monitor ---- */
static void sysmon_draw(window_t* win) {
    int32_t cx = win->x + 16, cy = win->y + TITLE_BAR_HEIGHT + 16;
    char buf[64], num[16];
    font_draw_string_transparent(cx, cy, "CPU Usage", COLOR_ACCENT);
    cy += 22;
    progressbar_t pb;
    widget_init_progressbar(&pb, cx, cy, win->width - 32, 18);
    pb.value = 12 + (timer_get_ticks() % 20);
    pb.fill_color = COLOR_ACCENT;
    widget_draw_progressbar(&pb);
    cy += 36;
    font_draw_string_transparent(cx, cy, "Memory", COLOR_SUCCESS);
    cy += 22;
    uint32_t total = pmm_get_total_count(), fr = pmm_get_free_count();
    widget_init_progressbar(&pb, cx, cy, win->width - 32, 18);
    pb.value = total > 0 ? ((total - fr) * 100) / total : 0;
    pb.fill_color = COLOR_SUCCESS;
    widget_draw_progressbar(&pb);
    cy += 36;
    strcpy(buf, "Free: "); utoa((fr * 4) / 1024, num, 10); strcat(buf, num); strcat(buf, " MB");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);
    cy += 20;
    strcpy(buf, "Used: "); utoa(((total - fr) * 4) / 1024, num, 10); strcat(buf, num); strcat(buf, " MB");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);
    cy += 30;
    font_draw_string_transparent(cx, cy, "Kernel Info", COLOR_WARNING);
    cy += 22;
    font_draw_string_transparent(cx, cy, "Arch: x86 (i686)", COLOR_TEXT_SECONDARY);
    cy += 20;
    strcpy(buf, "Uptime: "); utoa(timer_get_ticks() / 100, num, 10); strcat(buf, num); strcat(buf, "s");
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);
    cy += 20;
    strcpy(buf, "Windows: "); utoa(wm_get_window_count(), num, 10); strcat(buf, num);
    font_draw_string_transparent(cx, cy, buf, COLOR_TEXT_SECONDARY);
}

static void open_sysmon(void) {
    window_t* w = wm_create_window("System Monitor", 350, 60, 360, 380, WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (w) { w->on_draw = sysmon_draw; wm_bring_to_front(w); }
}

/* ---- Interactive Terminal Shell ---- */
#define TERM_MAX_LINES 12
#define TERM_LINE_LEN 52
static char term_lines[TERM_MAX_LINES][TERM_LINE_LEN];
static uint32_t term_line_count = 0;
static char term_input[64] = "";
static uint32_t term_input_len = 0;

static void term_add_line(const char* text) {
    if (term_line_count >= TERM_MAX_LINES) {
        for (uint32_t i = 0; i < TERM_MAX_LINES - 1; i++)
            strcpy(term_lines[i], term_lines[i + 1]);
        term_line_count = TERM_MAX_LINES - 1;
    }
    strncpy(term_lines[term_line_count], text, TERM_LINE_LEN - 1);
    term_lines[term_line_count][TERM_LINE_LEN - 1] = '\0';
    term_line_count++;
}

static void term_exec_cmd(void) {
    char echo[64]; strcpy(echo, "nexus> "); strcat(echo, term_input);
    term_add_line(echo);
    if (strcmp(term_input, "help") == 0) {
        term_add_line("Commands: help clear about uptime mem");
        term_add_line("  windows theme reboot calc notepad");
    } else if (strcmp(term_input, "clear") == 0) {
        term_line_count = 0;
    } else if (strcmp(term_input, "about") == 0) {
        term_add_line("NexusOS v2.0 - Custom x86 GUI OS");
        term_add_line("Built from scratch in C + ASM");
    } else if (strcmp(term_input, "uptime") == 0) {
        char buf[48], num[16];
        strcpy(buf, "Uptime: ");
        utoa(timer_get_ticks() / 100, num, 10);
        strcat(buf, num); strcat(buf, " seconds");
        term_add_line(buf);
    } else if (strcmp(term_input, "mem") == 0) {
        char buf[48], num[16];
        uint32_t total = pmm_get_total_count(), fr = pmm_get_free_count();
        strcpy(buf, "Free: "); utoa((fr*4)/1024, num, 10);
        strcat(buf, num); strcat(buf, " MB / ");
        utoa((total*4)/1024, num, 10); strcat(buf, num); strcat(buf, " MB");
        term_add_line(buf);
    } else if (strcmp(term_input, "windows") == 0) {
        char buf[48], num[16];
        strcpy(buf, "Active windows: ");
        utoa(wm_get_window_count(), num, 10); strcat(buf, num);
        term_add_line(buf);
    } else if (strcmp(term_input, "theme") == 0) {
        theme_idx = (theme_idx + 1) % 4;
        term_add_line("Theme changed!");
    } else if (strcmp(term_input, "reboot") == 0) {
        term_add_line("Rebooting...");
        outb(0x64, 0xFE);
    } else if (strcmp(term_input, "calc") == 0) {
        open_calc();
        term_add_line("Calculator opened.");
    } else if (strcmp(term_input, "notepad") == 0) {
        open_notepad();
        term_add_line("Notepad opened.");
    } else if (term_input[0] != '\0') {
        char buf[64]; strcpy(buf, "Unknown: "); strcat(buf, term_input);
        term_add_line(buf);
        term_add_line("Type 'help' for commands");
    }
    term_input[0] = '\0'; term_input_len = 0;
}

static void term_draw(window_t* win) {
    int32_t cx = win->x + 8, cy = win->y + TITLE_BAR_HEIGHT + 6;
    for (uint32_t i = 0; i < term_line_count; i++) {
        color_t c = COLOR_TEXT_SECONDARY;
        if (term_lines[i][0] == 'n' && term_lines[i][1] == 'e') c = COLOR_TEXT_PRIMARY;
        font_draw_string_transparent(cx, cy + i * 16, term_lines[i], c);
    }
    int32_t py = cy + term_line_count * 16;
    if (py > win->y + (int32_t)win->height - 20)
        py = win->y + win->height - 20;
    char prompt[72]; strcpy(prompt, "nexus> "); strcat(prompt, term_input);
    font_draw_string_transparent(cx, py, prompt, COLOR_SUCCESS);
    if ((timer_get_ticks() / 25) % 2 == 0) {
        int32_t caret_x = cx + font_string_width(prompt);
        gfx_fill_rect(caret_x, py, 2, 14, COLOR_ACCENT);
    }
}

static void term_key(window_t* win, key_event_t ev) {
    (void)win;
    if (!ev.pressed) return;
    if (ev.ascii == '\r' || ev.ascii == '\n') {
        term_exec_cmd();
    } else if (ev.ascii == '\b' || ev.scancode == 0x0E) {
        if (term_input_len > 0) term_input[--term_input_len] = '\0';
    } else if (ev.ascii >= 32 && ev.ascii <= 126 && term_input_len < 48) {
        term_input[term_input_len++] = ev.ascii;
        term_input[term_input_len] = '\0';
    }
}

static void open_terminal(void) {
    window_t* w = wm_create_window("Terminal", 200, 100, 460, 300, WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (w) {
        w->bg_color = COLOR_BG_DARK;
        w->on_draw = term_draw;
        w->on_key = term_key;
        wm_bring_to_front(w);
    }
    if (term_line_count == 0) {
        term_add_line("NexusOS Shell v2.0");
        term_add_line("Type 'help' for available commands");
        term_add_line("");
    }
}

/* ---- Calculator ---- */
static void calc_draw(window_t* win) {
    int32_t cx = win->x, cy = win->y + TITLE_BAR_HEIGHT;
    gfx_fill_rounded_rect(cx + 12, cy + 10, win->width - 24, 30, 6, COLOR_BG_DARK);
    uint32_t tw = font_string_width(calc_display);
    font_draw_string_transparent(cx + win->width - 20 - tw, cy + 18, calc_display, COLOR_ACCENT);
    char* keys[] = {"7","8","9","/","4","5","6","*","1","2","3","-","C","0","=","+"};
    for (int i = 0; i < 16; i++) {
        int32_t r = i / 4, c = i % 4;
        int32_t bx = cx + 12 + c * 46, by = cy + 52 + r * 38;
        color_t bg = COLOR_BG_LIGHT;
        if (c == 3) bg = COLOR_ACCENT_DIM;
        else if (i == 12) bg = COLOR_DANGER;
        else if (i == 14) bg = COLOR_SUCCESS;
        gfx_fill_rounded_rect(bx, by, 40, 32, 4, bg);
        gfx_draw_rounded_rect(bx, by, 40, 32, 4, COLOR_BORDER);
        font_draw_string_transparent(bx + 16, by + 9, keys[i], COLOR_TEXT_PRIMARY);
    }
}
static void calc_event(window_t* win, int32_t mx, int32_t my, bool click) {
    (void)win;
    if (!click) return;
    int32_t sx = 12, sy = 52;
    if (mx < sx || mx > sx + 184 || my < sy || my > sy + 152) return;
    int32_t col = (mx - sx) / 46, row = (my - sy) / 38;
    if (col < 0 || col > 3 || row < 0 || row > 3) return;
    char* keys[] = {"7","8","9","/","4","5","6","*","1","2","3","-","C","0","=","+"};
    char* key = keys[row * 4 + col];
    if (key[0] >= '0' && key[0] <= '9') {
        if (calc_new_input || strcmp(calc_display, "0") == 0) {
            strcpy(calc_display, key); calc_new_input = false;
        } else if (strlen(calc_display) < 14) strcat(calc_display, key);
    } else if (key[0] == 'C') {
        strcpy(calc_display, "0"); calc_prev = 0; calc_op = 0; calc_new_input = false;
    } else if (key[0] == '=') {
        if (calc_op) {
            int32_t cur = atoi(calc_display), res = 0;
            if (calc_op == '+') res = calc_prev + cur;
            else if (calc_op == '-') res = calc_prev - cur;
            else if (calc_op == '*') res = calc_prev * cur;
            else if (calc_op == '/') res = cur ? calc_prev / cur : 0;
            itoa(res, calc_display, 10); calc_op = 0; calc_new_input = true;
        }
    } else {
        calc_prev = atoi(calc_display); calc_op = key[0]; calc_new_input = true;
    }
}
static void open_calc(void) {
    window_t* w = wm_create_window("Calculator", 150, 120, 208, 240, WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (w) { w->on_draw = calc_draw; w->on_event = calc_event; wm_bring_to_front(w); }
}

/* ---- Notepad ---- */
static void notepad_draw(window_t* win) {
    int32_t cx = win->x + 4, cy = win->y + TITLE_BAR_HEIGHT + 4;
    gfx_fill_rect(cx, cy, win->width - 8, win->height - 8, 0xFFF5F0E8);
    gfx_draw_rect(cx, cy, win->width - 8, win->height - 8, COLOR_BORDER);
    int32_t lx = cx + 8, ly = cy + 8;
    char line[48]; uint32_t li = 0;
    for (uint32_t i = 0; i <= notepad_len; i++) {
        if (i == notepad_len || notepad_buf[i] == '\n' || li >= 38) {
            line[li] = '\0';
            font_draw_string_transparent(lx, ly, line, 0xFF1A1A1A);
            ly += 18; li = 0;
            if (i < notepad_len && notepad_buf[i] == '\n') continue;
            if (i == notepad_len) break;
        }
        line[li++] = notepad_buf[i];
    }
    if ((timer_get_ticks() / 25) % 2 == 0)
        gfx_fill_rect(lx + li * FONT_WIDTH, ly - 18, 2, 14, COLOR_DANGER);
}
static void notepad_key(window_t* win, key_event_t ev) {
    (void)win;
    if (!ev.pressed) return;
    if (ev.ascii == '\b' || ev.scancode == 0x0E) {
        if (notepad_len > 0) notepad_buf[--notepad_len] = '\0';
    } else if (ev.ascii == '\r' || ev.ascii == '\n') {
        if (notepad_len < 500) { notepad_buf[notepad_len++] = '\n'; notepad_buf[notepad_len] = '\0'; }
    } else if (ev.ascii >= 32 && ev.ascii <= 126 && notepad_len < 500) {
        notepad_buf[notepad_len++] = ev.ascii; notepad_buf[notepad_len] = '\0';
    }
}
static void open_notepad(void) {
    window_t* w = wm_create_window("Notepad", 300, 160, 340, 240, WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (w) { w->on_draw = notepad_draw; w->on_key = notepad_key; wm_bring_to_front(w); }
}

/* ---- Settings ---- */
/* theme_idx and theme_colors defined at top of file */
static void settings_draw(window_t* win) {
    int32_t cx = win->x + 16, cy = win->y + TITLE_BAR_HEIGHT + 16;
    char* names[] = {"Slate Blue", "Purple Haze", "Deep Ocean", "Nordic Grey"};
    font_draw_string_transparent(cx, cy, "Wallpaper Theme", COLOR_ACCENT); cy += 24;
    for (int i = 0; i < 4; i++) {
        if (theme_idx == (uint32_t)i) gfx_fill_circle(cx + 8, cy + 8, 6, COLOR_ACCENT);
        else gfx_draw_circle(cx + 8, cy + 8, 6, COLOR_BORDER);
        font_draw_string_transparent(cx + 22, cy, names[i],
            theme_idx == (uint32_t)i ? COLOR_ACCENT : COLOR_TEXT_SECONDARY);
        cy += 24;
    }
}
static void settings_event(window_t* win, int32_t mx, int32_t my, bool click) {
    (void)win;
    if (!click) return;
    int32_t cy = 16 + 24;
    for (int i = 0; i < 4; i++) {
        if (mx >= 16 && mx <= 200 && my >= cy && my <= cy + 20) { theme_idx = i; return; }
        cy += 24;
    }
}
static void open_settings(void) {
    window_t* w = wm_create_window("Settings", 400, 200, 260, 200, WIN_FLAG_MOVABLE | WIN_FLAG_HAS_TITLE);
    if (w) { w->on_draw = settings_draw; w->on_event = settings_event; wm_bring_to_front(w); }
}

/* ---- Wallpaper ---- */
static void draw_wallpaper(void) {
    uint32_t w = fb_get_width(), h = fb_get_height() - TASKBAR_HEIGHT;
    color_t bg = theme_colors[theme_idx];
    gfx_draw_gradient_v(0, 0, w, h, bg, COLOR_BG_DARK);
    gfx_fill_circle(w/4, h/3, 120, make_color(88, 166, 255, 8));
    gfx_fill_circle(3*w/4, 2*h/3, 180, make_color(31, 111, 235, 6));
    gfx_fill_circle(w/2, h/2, 250, make_color(63, 185, 80, 4));
    font_draw_string_transparent(w - 200, h - 24, "NexusOS v2.0", COLOR_TEXT_DIM);
}

/* ---- Desktop Widget (right side clock+stats) ---- */
static void draw_widget(void) {
    uint32_t w = fb_get_width();
    int32_t wx = w - 220, wy = 30, ww = 200, wh = 180;
    gfx_fill_rounded_rect(wx, wy, ww, wh, 12, make_color(13, 17, 23, 180));
    gfx_draw_rounded_rect(wx, wy, ww, wh, 12, make_color(255, 255, 255, 15));
    uint32_t t = timer_get_ticks(), s = t/100, m = (s/60)%60, hr = (s/3600)%24;
    char ts[16];
    ts[0]='0'+hr/10; ts[1]='0'+hr%10; ts[2]=':';
    ts[3]='0'+m/10; ts[4]='0'+m%10; ts[5]=':';
    ts[6]='0'+(s%60)/10; ts[7]='0'+(s%60)%10; ts[8]=0;
    font_draw_string_transparent(wx + 60, wy + 16, ts, COLOR_WHITE);
    char buf[32], num[16];
    uint32_t total = pmm_get_total_count(), fr = pmm_get_free_count();
    font_draw_string_transparent(wx + 12, wy + 50, "CPU", COLOR_ACCENT);
    progressbar_t pb;
    widget_init_progressbar(&pb, wx + 12, wy + 68, ww - 24, 10);
    pb.value = 10 + (t % 12); pb.fill_color = COLOR_ACCENT;
    widget_draw_progressbar(&pb);
    font_draw_string_transparent(wx + 12, wy + 90, "RAM", COLOR_SUCCESS);
    widget_init_progressbar(&pb, wx + 12, wy + 108, ww - 24, 10);
    pb.value = total > 0 ? ((total - fr)*100)/total : 0; pb.fill_color = COLOR_SUCCESS;
    widget_draw_progressbar(&pb);
    strcpy(buf, "Windows: "); utoa(wm_get_window_count(), num, 10); strcat(buf, num);
    font_draw_string_transparent(wx + 12, wy + 135, buf, COLOR_TEXT_SECONDARY);
    strcpy(buf, "Uptime: "); utoa(s, num, 10); strcat(buf, num); strcat(buf, "s");
    font_draw_string_transparent(wx + 12, wy + 155, buf, COLOR_TEXT_SECONDARY);
}

/* ---- Icons ---- */
static void draw_icon(desktop_icon_t* ic) {
    gfx_fill_rounded_rect(ic->x, ic->y, 64, 64, 10, make_color(13, 17, 23, 140));
    gfx_draw_rounded_rect(ic->x, ic->y, 64, 64, 10, make_color(255, 255, 255, 12));
    gfx_fill_circle(ic->x + 32, ic->y + 28, 14, ic->icon_color);
    uint32_t tw = font_string_width(ic->name);
    font_draw_string_transparent(ic->x + (64 - tw)/2 + 1, ic->y + 69, ic->name, COLOR_BLACK);
    font_draw_string_transparent(ic->x + (64 - tw)/2, ic->y + 68, ic->name, COLOR_WHITE);
}

/* ---- Taskbar ---- */
static void draw_taskbar(void) {
    uint32_t w = fb_get_width(), h = fb_get_height();
    int32_t ty = h - TASKBAR_HEIGHT;
    gfx_fill_rect(0, ty, w, TASKBAR_HEIGHT, COLOR_TASKBAR);
    gfx_fill_rect(0, ty, w, 1, COLOR_ACCENT);
    start_button.x = 6; start_button.y = ty + 8;
    start_button.width = 80; start_button.height = 32;
    start_button.bg_color = COLOR_ACCENT_DIM;
    widget_draw_button(&start_button);
    int32_t bx = 96;
    for (uint32_t i = 0; i < wm_get_window_count(); i++) {
        window_t* win = wm_get_window_at(i);
        if (!win) continue;
        color_t bg = (win->flags & WIN_FLAG_FOCUSED) ? COLOR_ACCENT_DIM : COLOR_BG_LIGHTER;
        gfx_fill_rounded_rect(bx, ty + 8, 120, 32, 6, bg);
        gfx_draw_rounded_rect(bx, ty + 8, 120, 32, 6, COLOR_BORDER);
        char tr[13]; strncpy(tr, win->title, 12); tr[12] = 0;
        font_draw_string_transparent(bx + 8, ty + 16, tr, COLOR_TEXT_PRIMARY);
        bx += 128;
    }
    uint32_t t = timer_get_ticks(), s = t/100;
    char ts[8];
    ts[0]='0'+((s/3600)%24)/10; ts[1]='0'+((s/3600)%24)%10; ts[2]=':';
    ts[3]='0'+((s/60)%60)/10; ts[4]='0'+((s/60)%60)%10; ts[5]=0;
    font_draw_string_transparent(w - 56, ty + 16, ts, COLOR_TEXT_PRIMARY);
    gfx_fill_circle(w - 70, ty + 24, 4, COLOR_SUCCESS);
}

/* ---- Start Menu ---- */
static void draw_start_menu(void) {
    if (!start_menu_open) return;
    uint32_t h = fb_get_height();
    int32_t my = h - TASKBAR_HEIGHT - 230, mx = 6, mw = 200, mh = 224;
    gfx_fill_rounded_rect(mx, my, mw, mh, 10, make_color(13, 17, 23, 240));
    gfx_draw_rounded_rect(mx, my, mw, mh, 10, make_color(255, 255, 255, 20));
    gfx_fill_rounded_rect(mx + 8, my + 8, mw - 16, 32, 6, COLOR_BG_LIGHT);
    font_draw_string_transparent(mx + 16, my + 16, "NexusOS Menu", COLOR_ACCENT);
    char* apps[] = {"About System","System Monitor","Terminal","Calculator","Notepad","Settings"};
    for (int i = 0; i < 6; i++) {
        int32_t ry = my + 48 + i * 28;
        if (i > 0) gfx_fill_rect(mx + 12, ry - 1, mw - 24, 1, make_color(255,255,255,8));
        font_draw_string_transparent(mx + 20, ry + 6, apps[i], COLOR_TEXT_PRIMARY);
    }
}

/* ---- Context Menu ---- */
static void draw_ctx_menu(void) {
    if (!ctx_menu_open) return;
    int32_t cw = 140, ch = 80;
    gfx_fill_rounded_rect(ctx_x, ctx_y, cw, ch, 8, make_color(13, 17, 23, 245));
    gfx_draw_rounded_rect(ctx_x, ctx_y, cw, ch, 8, COLOR_BORDER);
    char* opts[] = {"Refresh","Change Theme","Open Terminal"};
    for (int i = 0; i < 3; i++) {
        if (i > 0) gfx_fill_rect(ctx_x + 8, ctx_y + i*26 - 1, cw - 16, 1, make_color(255,255,255,8));
        font_draw_string_transparent(ctx_x + 12, ctx_y + i*26 + 6, opts[i], COLOR_TEXT_PRIMARY);
    }
}

/* ---- Init ---- */
void desktop_init(void) {
    wm_init();
    widget_init_button(&start_button, 6, 0, 80, 32, "Nexus");
    start_button.bg_color = COLOR_ACCENT_DIM;
    int32_t iy = 30;
    char* names[] = {"About","Monitor","Terminal","Calc","Notepad","Settings"};
    color_t cols[] = {COLOR_ACCENT, COLOR_SUCCESS, COLOR_WARNING, 0xFF9C27B0, 0xFFFF9800, 0xFF607D8B};
    void (*fns[])(void) = {open_about, open_sysmon, open_terminal, open_calc, open_notepad, open_settings};
    for (int i = 0; i < 6; i++) {
        icons[i].x = 30; icons[i].y = iy;
        strcpy(icons[i].name, names[i]);
        icons[i].icon_color = cols[i];
        icons[i].on_open = fns[i];
        iy += 90;
    }
    icon_count = 6;
    open_about();
}

/* ---- Drawing ---- */
void desktop_draw(void) {
    draw_wallpaper();
    draw_widget();
    for (uint32_t i = 0; i < icon_count; i++) draw_icon(&icons[i]);
    wm_draw_all();
    draw_start_menu();
    draw_ctx_menu();
    draw_taskbar();
}

/* ---- Cursor ---- */
void desktop_draw_cursor(int32_t mx, int32_t my) {
    for (int i = 0; i < 14; i++)
        for (int j = 0; j <= i && j < 9; j++)
            fb_put_pixel(mx+j+1, my+i+1, make_color(0,0,0,100));
    for (int i = 0; i < 14; i++)
        for (int j = 0; j <= i && j < 9; j++)
            fb_put_pixel(mx+j, my+i, COLOR_WHITE);
    for (int i = 0; i < 14; i++) {
        fb_put_pixel(mx, my+i, COLOR_BLACK);
        if (i < 9) fb_put_pixel(mx+i, my+i, COLOR_BLACK);
    }
    for (int j = 0; j < 9; j++) fb_put_pixel(mx+j, my+13, COLOR_BLACK);
}

/* ---- Mouse ---- */
void desktop_handle_mouse(int32_t mx, int32_t my, bool left, bool right) {
    static bool pl = false, pr = false;
    bool cl = left && !pl, cr = right && !pr;
    pl = left; pr = right;
    uint32_t sh = fb_get_height();
    int32_t ty = sh - TASKBAR_HEIGHT;
    if (cr && my < ty) { ctx_menu_open = true; ctx_x = mx; ctx_y = my; start_menu_open = false; return; }
    if (cl) {
        if (ctx_menu_open) {
            rect_t r = {ctx_x, ctx_y, 140, 80};
            if (rect_contains(&r, mx, my)) {
                int32_t idx = (my - ctx_y) / 26;
                if (idx == 1) theme_idx = (theme_idx + 1) % 4;
                else if (idx == 2) open_terminal();
            }
            ctx_menu_open = false; return;
        }
        if (start_menu_open) {
            int32_t smy = sh - TASKBAR_HEIGHT - 230;
            rect_t r = {6, smy, 200, 224};
            if (rect_contains(&r, mx, my)) {
                int32_t idx = (my - smy - 48) / 28;
                if (idx == 0) open_about();
                else if (idx == 1) open_sysmon();
                else if (idx == 2) open_terminal();
                else if (idx == 3) open_calc();
                else if (idx == 4) open_notepad();
                else if (idx == 5) open_settings();
            }
            start_menu_open = false; return;
        }
        if (mx >= 6 && mx < 86 && my >= ty + 8 && my < ty + 40) {
            start_menu_open = !start_menu_open; ctx_menu_open = false; return;
        }
        int32_t bx = 96;
        for (uint32_t i = 0; i < wm_get_window_count(); i++) {
            window_t* w = wm_get_window_at(i);
            if (!w) continue;
            if (mx >= bx && mx < bx + 120 && my >= ty + 8 && my < ty + 40) {
                if (w->flags & WIN_FLAG_MINIMIZED) w->flags &= ~WIN_FLAG_MINIMIZED;
                wm_bring_to_front(w); return;
            }
            bx += 128;
        }
        for (uint32_t i = 0; i < icon_count; i++) {
            rect_t r = {icons[i].x, icons[i].y, 64, 64};
            if (rect_contains(&r, mx, my) && icons[i].on_open) { icons[i].on_open(); return; }
        }
    }
    wm_handle_mouse(mx, my, left, right);
}

