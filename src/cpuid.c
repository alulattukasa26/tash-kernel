#include "../include/cpuid.h"
#include "../include/vga.h"
#include <stdint.h>

static inline void cpuid(uint32_t leaf, uint32_t subleaf, uint32_t* eax, uint32_t* ebx, uint32_t* ecx, uint32_t* edx)
{
    __asm__ volatile ("cpuid" : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx) : "a"(leaf), "c"(subleaf));
}

static void print_reg_chars(uint32_t reg, uint8_t fg, uint8_t bg) {
    for (int i = 0; i < 4; i++) {
        char c = (char)((reg >> (i * 8)) & 0xFF);
        if (c != '\0') {
            kputchar(c, fg, bg);
        }
    }
}

void cpu_print_info(void) {
    uint32_t eax, ebx, ecx, edx;

    cpuid(0x00000000, 0, &eax, &ebx, &ecx, &edx);
    uint32_t max_leaf = eax;

    kprint("Vendor:   ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    print_reg_chars(ebx, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    print_reg_chars(edx, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    print_reg_chars(ecx, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    cpuid(0x80000000, 0, &eax, &ebx, &ecx, &edx);
    kprint("Brand: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    if (eax >= 0x80000004) {
        for (uint32_t leaf = 0x80000002; leaf <= 0x80000004; leaf++) {
            cpuid(leaf, 0, &eax, &ebx, &ecx, &edx);
            print_reg_chars(eax, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            print_reg_chars(ebx, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            print_reg_chars(ecx, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            print_reg_chars(edx, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        }
    } else {
        kprint("Unknown CPU", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    if (max_leaf >= 1) {
        cpuid(0x00000001, 0, &eax, &ebx, &ecx, &edx);

        kprint("Features: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);

        if (edx & (1 << 0))  kprint("FPU ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 4))  kprint("TSC ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 5))  kprint("MSR ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 6))  kprint("PAE ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 9))  kprint("APIC ", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 23)) kprint("MMX ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 25)) kprint("SSE ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (edx & (1 << 26)) kprint("SSE2 ", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (ecx & (1 << 0))  kprint("SSE3 ", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        if (ecx & (1 << 28)) kprint("AVX ",  VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
}

void cpu_get_brand(char* out_buf) {
    uint32_t max_ext, ebx, ecx, edx;
    cpuid(0x80000000, 0, &max_ext, &ebx, &ecx, &edx);

    if (max_ext >= 0x80000004) {
        char raw[49];
        uint32_t* ptr = (uint32_t*)raw;
        for (uint32_t i = 0; i < 3; i++) {
            cpuid(0x80000002 + i, 0, &ptr[i * 4 + 0], &ptr[i * 4 + 1], &ptr[i * 4 + 2], &ptr[i * 4 + 3]);
        }
        raw[48] = '\0';

        int start = 0;
        while (raw[start] == ' ') start++;

        int j = 0;
        while (raw[start] != '\0' && j < 47) {
            out_buf[j++] = raw[start++];
        }
        out_buf[j] = '\0';
    } else {
        cpuid(0, 0, &max_ext, &ebx, &ecx, &edx);
        *(uint32_t*)(out_buf + 0) = ebx;
        *(uint32_t*)(out_buf + 4) = edx;
        *(uint32_t*)(out_buf + 8) = ecx;
        out_buf[12] = '\0';
    }
}
