#include "../include/mouse.h"
#include "../include/ports.h"
#include "../include/idt.h"
#include <stdint.h>

extern void irq12_stub(void);

static uint8_t mouse_cycle = 0;
static uint8_t mouse_byte[3];
static int mouse_x = 160;
static int mouse_y = 100;
static uint8_t mouse_buttons = 0;

static void mouse_wait(uint8_t type) {
    uint32_t timeout = 100000;

    if (type == 0) {
        while (timeout--) {
            if ((inb(0x64) & 1) != 0) return;
        }
    } else {
        while (timeout--) {
            if ((inb(0x64) & 2) == 0) return;
        }
    }
}

static void mouse_write(uint8_t data) {
    mouse_wait(1);
    outb(0x64, 0xD4);
    mouse_wait(1);
    outb(0x60, data);
    mouse_wait(0);
    (void)inb(0x60);
}

void mouse_init(void) {
    mouse_wait(1); outb(0x64, 0xA8);

    mouse_wait(1); outb(0x64, 0x20);
    mouse_wait(0); uint8_t status = inb(0x60);
    status |= 2;
    status &= ~0x20;
    mouse_wait(1); outb(0x64, 0x60);
    mouse_wait(1); outb(0x60, status);
    mouse_cycle = 0;
    idt_set_gate(44, (uint32_t)(uintptr_t)irq12_stub, 0x08, 0x8E);
    mouse_write(0xF6); mouse_write(0xF4);
    outb(0xA1, inb(0xA1) & ~(1 << 4));
}

void mouse_handler_main(void) {
    uint8_t data = inb(0x60);

    if (mouse_cycle == 0 && (data & 0x08) == 0) {
        outb(0xA0, 0x20);
        outb(0x20, 0x20);
        return;
    }

    mouse_byte[mouse_cycle++] = data;

    if (mouse_cycle == 3) {
        mouse_cycle = 0;

        if ((mouse_byte[0] & 0x08) != 0 && (mouse_byte[0] & 0xC0) == 0) {
            mouse_buttons = mouse_byte[0] & 0x07;

            int dx = (int8_t)mouse_byte[1];
            int dy = (int8_t)mouse_byte[2];

            mouse_x += dx;
            mouse_y -= dy;

            if (mouse_x < 0) mouse_x = 0;
            if (mouse_x > 799) mouse_x = 799;
            if (mouse_y < 0) mouse_y = 0;
            if (mouse_y > 599) mouse_y = 599;
        }
    }

    outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

int mouse_get_x(void) { return mouse_x; }
int mouse_get_y(void) { return mouse_y; }
uint8_t mouse_get_buttons(void) { return mouse_buttons; }
