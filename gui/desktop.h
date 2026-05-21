#ifndef DESKTOP_H
#define DESKTOP_H
#include "../kernel/types.h"
#include "../drivers/framebuffer.h"
#include "window.h"
#define TASKBAR_HEIGHT 48
void desktop_init(void);
void desktop_draw(void);
void desktop_handle_mouse(int32_t mx, int32_t my, bool left, bool right);
void desktop_draw_cursor(int32_t mx, int32_t my);
#endif
