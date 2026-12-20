#include "../include/speaker.h"
#include "../include/ports.h"
#include "../include/timer.h"
#include <stdint.h>

void speaker_play(uint32_t freq) {
    if (freq == 0) {
        return;
    }
    uint32_t divisor = 1193182 / freq;

    outb(0x43, 0xB6);
    outb(0x42, (uint8_t)(divisor & 0xFF));
    outb(0x42, (uint8_t)((divisor >> 8) & 0xFF));

    uint8_t tmp = inb(0x61);

    if ((tmp & 0x03) != 0x03) {
        outb(0x61, tmp | 0x03);
    }
}

void speaker_stop(void) {
    uint8_t tmp = inb(0x61) & 0xFC;
    outb(0x61, tmp);
}

void beep(uint32_t freq, uint32_t duration_ms) {
    speaker_play(freq);
    sleep_ms(duration_ms);
    speaker_stop();
}
