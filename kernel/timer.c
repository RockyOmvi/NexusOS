/* ============================================================================
 * NexusOS - Programmable Interval Timer (PIT) Implementation
 * ============================================================================ */

#include "timer.h"
#include "idt.h"
#include "io.h"

static uint32_t tick_count = 0;
static uint32_t timer_freq = 0;

static void timer_callback(registers_t* regs) {
    (void)regs;
    tick_count++;
}

uint32_t timer_get_ticks(void) {
    return tick_count;
}

void timer_sleep(uint32_t ms) {
    uint32_t target = tick_count + (ms * timer_freq / 1000);
    while (tick_count < target) {
        hlt();
    }
}

void timer_init(uint32_t frequency) {
    timer_freq = frequency;
    register_interrupt_handler(32, timer_callback);

    /* PIT operates at 1193180 Hz */
    uint32_t divisor = 1193180 / frequency;

    /* Send command byte: channel 0, lobyte/hibyte, rate generator */
    outb(0x43, 0x36);

    /* Send divisor */
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}
