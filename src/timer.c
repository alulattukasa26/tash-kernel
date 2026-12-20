#include "../include/timer.h"
#include "../include/ports.h"

static volatile uint32_t ticks = 0;
static uint32_t timer_freq = 100;

void timer_init(uint32_t frequency) {
    timer_freq = frequency;
    uint32_t divisor = 1193182 / frequency;

    outb(0x43, 0x36);

    uint8_t low = (uint8_t)(divisor & 0xFF);
    uint8_t high = (uint8_t)((divisor >> 8) & 0xFF);

    outb(0x40, low);
    outb(0x40, high);
}

void timer_handler_main(void) {
    ticks++;
    outb(0x20, 0x20);
}

uint32_t timer_get_ticks(void) {
    return ticks;
}

void sleep_ms(uint32_t ms) {
    uint32_t target_ticks = ticks + (ms * timer_freq) / 1000;
    __asm__ volatile ("sti");
    while (ticks < target_ticks) {
        __asm__ volatile ("hlt");
    }
}
