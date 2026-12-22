#ifndef TASH_SDK_H
#define TASH_SDK_H

#include <stdint.h>

#define KEY_UP      0x11
#define KEY_DOWN    0x12
#define KEY_ESC     27

static inline void sys_exit(void) {
    __asm__ volatile ("int $0x80" : : "a"(0));
}

static inline void sys_print(const char* str) {
    __asm__ volatile ("int $0x80" : : "a"(1), "b"(str));
}

static inline void sys_putchar(char c) {
    __asm__ volatile ("int $0x80" : : "a"(2), "b"((uint32_t)(uint8_t)c));
}

static inline void sys_sleep(uint32_t ms) {
    __asm__ volatile ("int $0x80" : : "a"(3), "b"(ms));
}

static inline void sys_clear(void) {
    __asm__ volatile ("int $0x80" : : "a"(4));
}

static inline uint32_t sys_uptime(void) {
    uint32_t ret;
    __asm__ volatile ("int $0x80" : "=a"(ret) : "a"(5));
    return ret;
}

static inline void sys_draw_screen(const char* buf, uint8_t fg) {
    __asm__ volatile ("int $0x80" : : "a"(6), "b"(buf), "c"((uint32_t)fg));
}

static inline char sys_getkey(void) {
    uint32_t ret;
    __asm__ volatile ("int $0x80" : "=a"(ret) : "a"(7));
    return (char)(ret & 0xFF);
}

static inline void sys_print_color(const char* str, uint8_t fg, uint8_t bg) {
    __asm__ volatile ("int $0x80" : : "a"(8), "b"(str), "c"((uint32_t)fg), "d"((uint32_t)bg));
}

static inline void sys_set_cursor(int x, int y) {
    __asm__ volatile ("int $0x80" : : "a"(9), "b"((uint32_t)x), "c"((uint32_t)y));
}

static inline void* sys_kmalloc(uint32_t size) {
    uint32_t ret;
    __asm__ volatile ("int $0x80" : "=a"(ret) : "a"(10), "b"(size));
    return (void*)(uintptr_t)ret;
}

static inline void sys_kfree(void* ptr) {
    __asm__ volatile ("int $0x80" : : "a"(11), "b"(ptr));
}
static inline void sys_gfx_enter(void) {
    __asm__ volatile ("int $0x80" : : "a"(12));
}
static inline void sys_gfx_exit(void) {
    __asm__ volatile ("int $0x80" : : "a"(13));
}
static inline void sys_gfx_blit(const uint8_t* buf) {
    __asm__ volatile ("int $0x80" : : "a"(14), "b"(buf));
}

#endif
