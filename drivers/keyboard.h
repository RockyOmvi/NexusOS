/* ============================================================================
 * NexusOS - PS/2 Keyboard Driver
 * ============================================================================ */

#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "../kernel/types.h"

/* Key event structure */
typedef struct {
    uint8_t scancode;
    char    ascii;
    bool    pressed;                    /* true = key down, false = key up */
    bool    shift;
    bool    ctrl;
    bool    alt;
} key_event_t;

/* Keyboard buffer */
#define KEY_BUFFER_SIZE 256

void keyboard_init(void);
bool keyboard_has_event(void);
key_event_t keyboard_get_event(void);
char keyboard_get_char(void);              /* Blocking: wait for a keypress */

#endif /* KEYBOARD_H */
