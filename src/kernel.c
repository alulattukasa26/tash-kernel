#include <stdint.h>
#include "../include/idt.h"
#include "../include/ports.h"
#include "../include/keyboard.h"
#include "../include/vga.h"
#include "../include/kcommands.h"
#include "../include/timer.h"
#include "../include/multiboot.h"
#include "../include/pmm.h"
#include "../include/heap.h"
#include "../include/tashfs.h"
#include "../include/editor.h"
#include "../include/syscall.h"
#include "../include/ata.h"
#include "../include/task.h"
#include "../include/paging.h"
#include "../include/gdt.h"
#include "../include/mouse.h"
#include "../include/vesa.h"

volatile uint16_t* const VGA_BUFFER = (uint16_t*)0xB8000;
const int VGA_WIDTH = 80;
const int VGA_HEIGHT = 25;

int cursor_x = 0;
int cursor_y = 0;
const int PROMPT_LEN = 8;

char input_buffer[256];
int input_len = 0;
volatile int command_ready = 0;
volatile int app_running = 0;
volatile char last_app_key = 0;

static inline uint16_t vga_entry(char c, uint8_t fg, uint8_t bg) {
    uint16_t color = (bg << 4) | fg;
    return (uint16_t)c | (color << 8);
}

void enable_cursor(uint8_t cursor_start, uint8_t cursor_end) {
    outb(0x3D4, 0x0A);
    outb(0x3D5, (inb(0x3D5) & 0xC0) | cursor_start);
    outb(0x3D4, 0x0B);
    outb(0x3D5, (inb(0x3D5) & 0xE0) | cursor_end);
}

void update_cursor(int x, int y) {
    uint16_t pos = y * VGA_WIDTH + x;

    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

void clear_screen(uint8_t bg) {
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_BUFFER[y * VGA_WIDTH + x] = vga_entry(' ', VGA_COLOR_WHITE, bg);
        }
    }
    cursor_x = 0;
    cursor_y = 0;
}

void scroll(uint8_t bg) {
    for (int y = 1; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_BUFFER[(y - 1) * VGA_WIDTH + x] = VGA_BUFFER[y * VGA_WIDTH + x];
        }
    }

    for (int x = 0; x < VGA_WIDTH; x++) {
        VGA_BUFFER[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = vga_entry(' ', VGA_COLOR_WHITE, bg);
    }

    cursor_y = VGA_HEIGHT - 1;
}

void kputchar(char c, uint8_t fg, uint8_t bg) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT) {
            scroll(bg);
        }
        return;
    }

    if (c == '\b') {
        if (cursor_x > PROMPT_LEN) {
            cursor_x--;
            VGA_BUFFER[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(' ', fg, bg);
            update_cursor(cursor_x, cursor_y);
        }
        return;
    }

    VGA_BUFFER[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(c, fg, bg);
    cursor_x++;
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }
    if (cursor_y >= VGA_HEIGHT) {
        scroll(bg);
    }
    update_cursor(cursor_x, cursor_y);
}

void kprint(const char* str, uint8_t fg, uint8_t bg) {
    for (int i = 0; str[i] != '\0'; i++) {
        kputchar(str[i], fg, bg);
    }
}

void kprint_at(const char* str, int x, int y, uint8_t fg, uint8_t bg) {
    cursor_x = x;
    cursor_y = y;
    kprint(str, fg, bg);
}

void print_acsii_banner(void) {
    kprint("  _______  _______  _______  __   __ \n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    kprint(" |       ||   _   ||       ||  | |  |\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    kprint(" |_     _||  |_|  ||  _____||  |_|  |\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    kprint("   |   |  |       || |_____ |       |\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint("   |   |  |       ||_____  ||       |\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint("   |   |  |   _   | _____| ||   _   |\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint("   |___|  |__| |__||_______||__| |__|\n\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);

    kprint("    Welcome to Tash! (v0.5)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint("  Type ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint("!help", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint(" to see available commands.\n\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

void print_prompt(void) {
    kprint("Tash ", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint("^> ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

#define HISTORY_MAX 10
char history[HISTORY_MAX][256];
int history_count = 0;
int history_pos = 0;

static void kstrcpy(char* dst, const char* src) {
    int i = 0;
    while (src[i] != '\0' && i < 255) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static int kstreq(const char* s1, const char* s2) {
    int i = 0;
    while (s1[i] && s2[i]) {
        if (s1[i] != s2[i]) return 0;
        i++;
    }
    return s1[i] == s2[i];
}

static void history_add(const char* cmd) {
    if (cmd[0] == '\0') return;
    if (history_count > 0 && kstreq(history[history_count - 1], cmd)) {
        history_pos = history_count;
        return;
    }

    if (history_count < HISTORY_MAX) {
        kstrcpy(history[history_count], cmd);
        history_count++;
    } else {
        for (int i = 1; i < HISTORY_MAX; i++) {
            kstrcpy(history[i - 1], history[i]);
        }
        kstrcpy(history[HISTORY_MAX - 1], cmd);
    }
    history_pos = history_count;
}

void keyboard_handler_main(void) {
    uint8_t scancode = inb(0x60);
    char c = scancode_to_ascii(scancode);

    if (c != 0) {
        if (editor_is_active()) {
            editor_handle_key(c);
            outb(0x20, 0x20);
            return;
        }
        if (app_running) {
            last_app_key = c;
            outb(0x20, 0x20);
            return;
        }
        if (c == '\n') {
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            input_buffer[input_len] = '\0';
            history_add(input_buffer);
            input_len = 0;

            outb(0x20, 0x20);
            execute_command(input_buffer);

            if (!editor_is_active()) {
                print_prompt();
            }
            return;
        }
        else if (c == '\b') {
            if (input_len > 0) {
                input_len--;
                kputchar('\b', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            }
        }
        else if (c == KEY_UP) {
            if (history_pos > 0) {
                history_pos--;
                while (input_len > 0) {
                    input_len--;
                    kputchar('\b', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                }
                kstrcpy(input_buffer, history[history_pos]);
                while (input_buffer[input_len] != '\0') {
                    kputchar(input_buffer[input_len], VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                    input_len++;
                }
            }
        }
        else if (c == KEY_DOWN) {
            if (history_pos < history_count) {
                history_pos++;
                while (input_len > 0) {
                    input_len--;
                    kputchar('\b', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                }
                if (history_pos < history_count) {
                    kstrcpy(input_buffer, history[history_pos]);
                    while (input_buffer[input_len] != '\0') {
                        kputchar(input_buffer[input_len], VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                        input_len++;
                    }
                } else {
                    input_buffer[0] = '\0';
                }
            }
        }
        else {
            if (input_len < 255) {
                input_buffer[input_len] = c;
                input_len++;
                kputchar(c, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            }
        }
    }

    outb(0x20, 0x20);
}

void kmain(uint32_t magic, multiboot_info_t* mbi) {
    mem_init(magic, mbi); // memory initialization
    pmm_init(magic, mbi); // pmm init
    heap_init(); // heap init
    paging_init();
    ata_init(); //ata disk init
    tashfs_init(); //virtual memory init
    enable_cursor(14, 15);
    clear_screen(VGA_COLOR_BLACK);

    print_acsii_banner(); // show acsii logo
    timer_init(100);
    gdt_init();
    idt_init();
    syscall_init();
    mouse_init();

    print_prompt();
    tasking_init();
    vesa_clear(0x1E1E2E);
    vesa_fill_rect(0, 568, 800, 32, 0x11111B);
    vesa_fill_rect(6, 572, 64, 24, 0x89B4FA);
    vesa_fill_rect(120, 90, 420, 280, 0x313244);
    vesa_fill_rect(120, 90, 420, 24, 0x89B4FA);
    while (1) {
        if (command_ready) {
            execute_command(input_buffer);
            input_len = 0;
            command_ready = 0;
            print_prompt();
        }
        __asm__ volatile ("hlt");
    }
}
