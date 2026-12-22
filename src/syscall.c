#include "../include/syscall.h"
#include "../include/idt.h"
#include "../include/vga.h"
#include "../include/timer.h"
#include "../include/heap.h"
#include "../include/gfx.h"
#include <stdint.h>

extern void syscall_stub(void);
extern int cursor_x;
extern int cursor_y;
extern void update_cursor(int x, int y);
extern volatile char last_app_key;
extern void exit_user_mode(void);

void syscall_init(void) {
    idt_set_gate(0x80, (uint32_t)(uintptr_t)syscall_stub, 0x08, 0xEE);
}

void syscall_handler_main(syscall_regs_t *regs) {
    switch (regs->eax) {
        case 0:
            exit_user_mode();
            break;
        case 1:
            if (regs->ebx) {
                kprint((const char*)(uintptr_t)regs->ebx, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            }
            break;
        case 2:
            kputchar((char)(regs->ebx & 0xFF), VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            break;
        case 3:
            sleep_ms(regs->ebx);
            break;
        case 4:
            clear_screen(VGA_COLOR_BLACK);
            break;
        case 5:
            regs->eax = timer_get_ticks();
            break;
        case 6:
            if (regs->ebx) {
                const char* src = (const char*)(uintptr_t)regs->ebx;
                uint8_t fg = (uint8_t)(regs->ecx & 0x0F);
                uint16_t* vga = (uint16_t*)0xB8000;
                uint16_t attr = (uint16_t)fg << 8;

                for (int i = 0; i < 80 * 25; i++) {
                    vga[i] = attr | (uint8_t)src[i];
                }
            }
            break;
        case 7:
            regs->eax = (uint32_t)(uint8_t)last_app_key;
            last_app_key = 0;
            break;
        case 8:
            if (regs->ebx) {
                kprint((const char*)(uintptr_t)regs->ebx, (uint8_t)(regs->ecx & 0x0F), (uint8_t)(regs->edx & 0x0F));
            }
            break;
        case 9:
            if (regs->ebx < 80 && regs->ecx < 25) {
                cursor_x = (int)regs->ebx;
                cursor_y = (int)regs->ecx;
                update_cursor(cursor_x, cursor_y);
            }
            break;
        case 10: // sys_kmalloc(EBX = size)
            regs->eax = (uint32_t)(uintptr_t)kmalloc(regs->ebx);
            break;

        case 11: // sys_kfree(EBX = ptr)
            kfree((void*)(uintptr_t)regs->ebx);
            break;
        case 12:
            gfx_enter_mode13h();
            break;
        case 13:
            gfx_exit_to_text();
            break;
        case 14:
            if (regs->ebx) {
                gfx_blit((const uint8_t*)(uintptr_t)regs->ebx);
            }
            break;
        default:
            kprint("Unknown syscall!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
            break;
    }
}
