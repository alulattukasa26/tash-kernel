#include "../include/idt.h"
#include "../include/ports.h"
#include "../include/isr.h"

struct idt_entry idt[256];
struct idt_ptr idtp;

extern void load_idt(uint32_t);
extern void irq1_stub(void);
extern void irq0_stub(void);

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_low = (base & 0xFFFF);
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].sel    = sel;
    idt[num].always0 = 0;
    idt[num].flags = flags;
}

void pic_remap(void) {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);

    outb(0x21, 0xFC);
    outb(0xA1, 0xFF);
}

void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base = (uint32_t)(uintptr_t)&idt;
    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0, 0);
    }
    pic_remap();
    isr_install();
    idt_set_gate(32, (uint32_t)(uintptr_t)irq0_stub, 0x08, 0x8E);
    idt_set_gate(33, (uint32_t)(uintptr_t)irq1_stub, 0x08, 0x8E);
    load_idt((uint32_t)(uintptr_t)&idtp);

    __asm__ volatile ("sti");
}
