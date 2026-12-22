#ifndef VGA_H
#define VGA_H

#include <stdint.h>

enum vga_color {
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_LIGHT_GREEN = 10,
    VGA_COLOR_LIGHT_CYAN = 11,
    VGA_COLOR_LIGHT_RED = 12,
    VGA_COLOR_WHITE = 15,
};

void clear_screen(uint8_t bg);
void kputchar(char c, uint8_t fg, uint8_t bg);
void kprint(const char* str, uint8_t fg, uint8_t bg);
void print_prompt(void);
void kprint_at(const char* str, int x, int y, uint8_t fg, uint8_t bg);
void kprint_int(int val, uint8_t fg, uint8_t bg);

void enable_cursor(uint8_t cursor_start, uint8_t cursor_end);
void update_cursor(int x, int y);

#endif
