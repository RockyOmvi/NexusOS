/* ============================================================================
 * NexusOS - PS/2 Keyboard Driver Implementation
 * ============================================================================ */

#include "keyboard.h"
#include "../kernel/idt.h"
#include "../kernel/io.h"

/* Modifier key states */
static bool shift_pressed = false;
static bool ctrl_pressed  = false;
static bool alt_pressed   = false;
static bool caps_lock     = false;

/* Circular key event buffer */
static key_event_t key_buffer[KEY_BUFFER_SIZE];
static uint32_t buffer_head = 0;
static uint32_t buffer_tail = 0;

/* US keyboard scancode to ASCII mapping (lowercase) */
static const char scancode_to_ascii[128] = {
    0,   27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0,   '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0,   ' ', 0,   0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, '-', 0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

/* Shifted ASCII mapping */
static const char scancode_to_ascii_shift[128] = {
    0,   27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0,   ' ', 0,   0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, '-', 0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

/* Add event to the buffer */
static void buffer_push(key_event_t event) {
    uint32_t next = (buffer_head + 1) % KEY_BUFFER_SIZE;
    if (next != buffer_tail) { /* Don't overwrite */
        key_buffer[buffer_head] = event;
        buffer_head = next;
    }
}

/* Keyboard interrupt handler (IRQ1) */
static void keyboard_callback(registers_t* regs) {
    (void)regs;
    uint8_t scancode = inb(0x60);

    key_event_t event;
    event.scancode = scancode & 0x7F;
    event.pressed = !(scancode & 0x80);

    /* Handle modifier keys */
    switch (event.scancode) {
        case 0x2A: /* Left Shift */
        case 0x36: /* Right Shift */
            shift_pressed = event.pressed;
            return;
        case 0x1D: /* Ctrl */
            ctrl_pressed = event.pressed;
            return;
        case 0x38: /* Alt */
            alt_pressed = event.pressed;
            return;
        case 0x3A: /* Caps Lock */
            if (event.pressed) caps_lock = !caps_lock;
            return;
    }

    event.shift = shift_pressed;
    event.ctrl = ctrl_pressed;
    event.alt = alt_pressed;

    /* Get ASCII character */
    bool use_shift = shift_pressed ^ caps_lock;
    if (use_shift) {
        event.ascii = scancode_to_ascii_shift[event.scancode];
    } else {
        event.ascii = scancode_to_ascii[event.scancode];
    }

    buffer_push(event);
}

void keyboard_init(void) {
    register_interrupt_handler(33, keyboard_callback);

    /* Enable keyboard: clear output buffer */
    while (inb(0x64) & 1) {
        inb(0x60);
    }
}

bool keyboard_has_event(void) {
    return buffer_head != buffer_tail;
}

key_event_t keyboard_get_event(void) {
    key_event_t event = {0};
    if (buffer_head != buffer_tail) {
        event = key_buffer[buffer_tail];
        buffer_tail = (buffer_tail + 1) % KEY_BUFFER_SIZE;
    }
    return event;
}

char keyboard_get_char(void) {
    while (1) {
        if (keyboard_has_event()) {
            key_event_t event = keyboard_get_event();
            if (event.pressed && event.ascii) {
                return event.ascii;
            }
        }
        hlt();
    }
}
