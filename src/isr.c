#include "../include/isr.h"
#include "../include/idt.h"
#include "../include/vga.h"
#include <stdint.h>

extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);
extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);
extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);
extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);
extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);

static const char* exception_messages[32] = {
    "Division By Zero (#DE)",
    "Debug (#DB)",
    "Non Maskable Interrupt",
    "Breakpoint (#BP)",
    "Overflow (#OF)",
    "Bound Range Exceeded (#BR)",
    "Invalid Opcode (#UD)",
    "Device Not Available (#NM)",
    "Double Fault (#DF)",
    "Coprocessor Segment Overrun",
    "Invalid TSS (#TS)",
    "Segment Not Present (#NP)",
    "Stack-Segment Fault (#SS)",
    "General Protection Fault (#GP)",
    "Page Fault (#PF)",
    "Reserved",
    "x87 Floating-Point Exception (#MF)",
    "Alignment Check (#AC)",
    "Machine Check (#MC)",
    "SIMD Floating-Point Exception (#XM)",
    "Virtualization Exception (#VE)",
    "Control Protection Exception (#CP)",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved"
};
static void kprint_hex(uint32_t n, uint8_t fg, uint8_t bg) {
    kprint("0x", fg, bg);
    for (int i = 28; i >= 0; i -= 4) {
        uint8_t nibble = (n >> i) & 0xF;
        char c = (nibble < 10) ? ('0' + nibble) : ('A' + (nibble - 10));
        kputchar(c, fg, bg);
    }
}

void isr_install(void) {
    idt_set_gate(0, (uint32_t)(uintptr_t)isr0, 0x08, 0x8E);
    idt_set_gate(1,  (uint32_t)(uintptr_t)isr1,  0x08, 0x8E);
    idt_set_gate(2,  (uint32_t)(uintptr_t)isr2,  0x08, 0x8E);
    idt_set_gate(3,  (uint32_t)(uintptr_t)isr3,  0x08, 0x8E);
    idt_set_gate(4,  (uint32_t)(uintptr_t)isr4,  0x08, 0x8E);
    idt_set_gate(5,  (uint32_t)(uintptr_t)isr5,  0x08, 0x8E);
    idt_set_gate(6,  (uint32_t)(uintptr_t)isr6,  0x08, 0x8E);
    idt_set_gate(7,  (uint32_t)(uintptr_t)isr7,  0x08, 0x8E);
    idt_set_gate(8,  (uint32_t)(uintptr_t)isr8,  0x08, 0x8E);
    idt_set_gate(9,  (uint32_t)(uintptr_t)isr9,  0x08, 0x8E);
    idt_set_gate(10, (uint32_t)(uintptr_t)isr10, 0x08, 0x8E);
    idt_set_gate(11, (uint32_t)(uintptr_t)isr11, 0x08, 0x8E);
    idt_set_gate(12, (uint32_t)(uintptr_t)isr12, 0x08, 0x8E);
    idt_set_gate(13, (uint32_t)(uintptr_t)isr13, 0x08, 0x8E);
    idt_set_gate(14, (uint32_t)(uintptr_t)isr14, 0x08, 0x8E);
    idt_set_gate(15, (uint32_t)(uintptr_t)isr15, 0x08, 0x8E);
    idt_set_gate(16, (uint32_t)(uintptr_t)isr16, 0x08, 0x8E);
    idt_set_gate(17, (uint32_t)(uintptr_t)isr17, 0x08, 0x8E);
    idt_set_gate(18, (uint32_t)(uintptr_t)isr18, 0x08, 0x8E);
    idt_set_gate(19, (uint32_t)(uintptr_t)isr19, 0x08, 0x8E);
    idt_set_gate(20, (uint32_t)(uintptr_t)isr20, 0x08, 0x8E);
    idt_set_gate(21, (uint32_t)(uintptr_t)isr21, 0x08, 0x8E);
    idt_set_gate(22, (uint32_t)(uintptr_t)isr22, 0x08, 0x8E);
    idt_set_gate(23, (uint32_t)(uintptr_t)isr23, 0x08, 0x8E);
    idt_set_gate(24, (uint32_t)(uintptr_t)isr24, 0x08, 0x8E);
    idt_set_gate(25, (uint32_t)(uintptr_t)isr25, 0x08, 0x8E);
    idt_set_gate(26, (uint32_t)(uintptr_t)isr26, 0x08, 0x8E);
    idt_set_gate(27, (uint32_t)(uintptr_t)isr27, 0x08, 0x8E);
    idt_set_gate(28, (uint32_t)(uintptr_t)isr28, 0x08, 0x8E);
    idt_set_gate(29, (uint32_t)(uintptr_t)isr29, 0x08, 0x8E);
    idt_set_gate(30, (uint32_t)(uintptr_t)isr30, 0x08, 0x8E);
    idt_set_gate(31, (uint32_t)(uintptr_t)isr31, 0x08, 0x8E);
}

void isr_handler(registers_t* regs) {
    __asm__ volatile("cli");

    uint8_t bg = VGA_COLOR_BLACK;
    uint8_t title_fg = VGA_COLOR_LIGHT_RED;
    uint8_t text_fg = VGA_COLOR_WHITE;
    uint8_t val_fg = VGA_COLOR_LIGHT_CYAN;

    clear_screen(bg);

    kprint("=== TASH KERNEL PANIC ===\n\n", title_fg, bg);

    kprint("Exception: ", text_fg, bg);
    if (regs->int_no < 32) {
        kprint(exception_messages[regs->int_no], title_fg, bg);
    } else {
        kprint("Unknown Exception", title_fg, bg);
    }
    kprint("\nError Code: ", text_fg, bg);
    kprint_hex(regs->err_code, val_fg, bg);
    kprint("\n\n", text_fg, bg);

    kprint("EAX: ", text_fg, bg); kprint_hex(regs->eax, val_fg, bg);
    kprint("  EBX: ", text_fg, bg); kprint_hex(regs->ebx, val_fg, bg);
    kprint("  ECX: ", text_fg, bg); kprint_hex(regs->ecx, val_fg, bg);
    kprint("  EDX: ", text_fg, bg); kprint_hex(regs->edx, val_fg, bg);
    kprint("\n", text_fg, bg);

    kprint("ESI: ", text_fg, bg); kprint_hex(regs->esi, val_fg, bg);
    kprint("  EDI: ", text_fg, bg); kprint_hex(regs->edi, val_fg, bg);
    kprint("  EBP: ", text_fg, bg); kprint_hex(regs->ebp, val_fg, bg);
    kprint("  ESP: ", text_fg, bg); kprint_hex(regs->esp, val_fg, bg);
    kprint("\n", text_fg, bg);

    kprint("EIP: ", text_fg, bg); kprint_hex(regs->eip, val_fg, bg);
    kprint("  CS:  ", text_fg, bg); kprint_hex(regs->cs, val_fg, bg);
    kprint("  EFLAGS: ", text_fg, bg); kprint_hex(regs->eflags, val_fg, bg);
    kprint("\n\nSystem halted.", title_fg, bg);
    while (1) {
        __asm__ volatile("hlt");
    }
}
