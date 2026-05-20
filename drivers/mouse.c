/* ============================================================================
 * NexusOS - PS/2 Mouse Driver Implementation
 * ============================================================================ */

#include "mouse.h"
#include "../kernel/idt.h"
#include "../kernel/io.h"

static mouse_state_t mouse_state;
static uint8_t mouse_cycle = 0;
static int8_t  mouse_bytes[3];
static uint32_t screen_w = 1024;
static uint32_t screen_h = 768;
static bool updated = false;

/* Wait for the mouse controller to be ready */
static void mouse_wait(uint8_t type) {
    uint32_t timeout = 100000;
    if (type == 0) {
        /* Wait for data (bit 0 of status) */
        while (timeout--) {
            if (inb(0x64) & 1) return;
        }
    } else {
        /* Wait for signal (bit 1 of status clear) */
        while (timeout--) {
            if (!(inb(0x64) & 2)) return;
        }
    }
}

/* Write to the mouse */
static void mouse_write(uint8_t data) {
    mouse_wait(1);
    outb(0x64, 0xD4);                  /* Tell controller we want to talk to mouse */
    mouse_wait(1);
    outb(0x60, data);
}

/* Read from the mouse */
static uint8_t mouse_read(void) {
    mouse_wait(0);
    return inb(0x60);
}

/* Mouse interrupt handler (IRQ12) */
static void mouse_callback(registers_t* regs) {
    (void)regs;
    uint8_t status = inb(0x64);
    if (!(status & 0x20)) return;       /* Not mouse data */

    int8_t data = (int8_t)inb(0x60);

    switch (mouse_cycle) {
        case 0:
            mouse_bytes[0] = data;
            if (data & 0x08) mouse_cycle++;  /* Bit 3 must be set */
            break;
        case 1:
            mouse_bytes[1] = data;
            mouse_cycle++;
            break;
        case 2:
            mouse_bytes[2] = data;
            mouse_cycle = 0;

            /* Parse mouse packet */
            mouse_state.left_button   = mouse_bytes[0] & 0x01;
            mouse_state.right_button  = mouse_bytes[0] & 0x02;
            mouse_state.middle_button = mouse_bytes[0] & 0x04;

            mouse_state.dx = mouse_bytes[1];
            mouse_state.dy = -mouse_bytes[2]; /* Invert Y axis */

            /* Update absolute position with bounds checking */
            mouse_state.x += mouse_state.dx;
            mouse_state.y += mouse_state.dy;

            if (mouse_state.x < 0) mouse_state.x = 0;
            if (mouse_state.y < 0) mouse_state.y = 0;
            if (mouse_state.x >= (int32_t)screen_w) mouse_state.x = screen_w - 1;
            if (mouse_state.y >= (int32_t)screen_h) mouse_state.y = screen_h - 1;

            updated = true;
            break;
    }
}

void mouse_init(uint32_t sw, uint32_t sh) {
    screen_w = sw;
    screen_h = sh;
    mouse_state.x = sw / 2;
    mouse_state.y = sh / 2;

    /* Enable auxiliary mouse device */
    mouse_wait(1);
    outb(0x64, 0xA8);

    /* Enable interrupts */
    mouse_wait(1);
    outb(0x64, 0x20);                  /* Get compaq status byte */
    mouse_wait(0);
    uint8_t status = inb(0x60) | 2;    /* Enable IRQ12 */
    mouse_wait(1);
    outb(0x64, 0x60);                  /* Set compaq status */
    mouse_wait(1);
    outb(0x60, status);

    /* Use default settings */
    mouse_write(0xF6);
    mouse_read();                       /* Acknowledge */

    /* Enable data reporting */
    mouse_write(0xF4);
    mouse_read();                       /* Acknowledge */

    register_interrupt_handler(44, mouse_callback);
}

mouse_state_t mouse_get_state(void) {
    return mouse_state;
}

bool mouse_has_update(void) {
    return updated;
}

void mouse_clear_update(void) {
    updated = false;
}
