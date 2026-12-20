#include <stdint.h>
#include "../include/power.h"
#include "../include/ports.h"
#include "../include/vga.h"

void system_reboot(void) {
    __asm__ volatile ("cli");

    kprint("Rebooting Tash...", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);

    uint8_t good = 0x02;
    while (good & 0x02) {
        good = inb(0x64);
    }
    outb(0x64, 0xFE);

    outb(0xCF9, 0x02);
    outb(0xCF9, 0x06);

    struct {
        uint16_t limit;
        uint32_t base;
    } __attribute__((packed)) null_idtr = {0, 0};

    __asm__ volatile ("lidt %0; int $0x03" : : "m"(null_idtr));

    while (1) {
        __asm__ volatile ("hlt");
    }
}

void system_shutdown(void) {
    __asm__ volatile ("cli");

    outw(0x604, 0x2000); //qemu
    outw(0xB004, 0x2000); // bochs / old qemu
    outw(0x4004, 0x3400); // virtual box

    kprint("ACPI shutdown failed. It is now safe to turn off your computer.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    while (1) {
        __asm__ volatile ("hlt");
    }
}
