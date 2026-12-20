#include "../include/multiboot.h"
#include "../include/vga.h"

extern uint32_t kernel_end;

static uint32_t total_ram_kb = 0;
static uint32_t usable_ram_kb = 0;
static uint32_t kernel_size_kb = 0;
static int mmap_valid = 0;

static void kprint_u32(uint32_t n, uint8_t fg, uint8_t bg) {
    if (n == 0) {
        kputchar('0', fg, bg);
        return;
    }
    char buf[12];
    int i = 0;
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    while (i > 0) {
        kputchar(buf[--i], fg, bg);
    }
}

void mem_init(uint32_t magic, multiboot_info_t* mbi) {
    uint32_t k_end_addr = (uint32_t)(uintptr_t)&kernel_end;
    kernel_size_kb = (k_end_addr - 0x100000) >> 10;

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC || !mbi) {
        return;
    }
    if (mbi->flags & (1 << 0)) {
        total_ram_kb = mbi->mem_lower + mbi->mem_upper + 1024;
    }

    if (mbi->flags & (1 << 6)) {
        mmap_valid = 1;
        uint32_t usable_bytes_kb = 0;

        uint32_t curr = mbi->mmap_addr;
        uint32_t end = mbi->mmap_addr + mbi->mmap_length;

        while (curr < end) {
            multiboot_memory_map_t* entry = (multiboot_memory_map_t*)(uintptr_t)curr;
            if (entry->type == 1) {
                usable_bytes_kb += (uint32_t)(entry->len >> 10);
            }
            curr += entry->size + sizeof(entry->size);
        }
        usable_ram_kb = usable_bytes_kb;
    }
}

uint32_t mem_get_total_mb(void) {
    return (total_ram_kb + 512) >> 10;
}
uint32_t mem_get_kernel_kb(void) {
    return kernel_size_kb;
}

void print_mem_info(void) {
    if (total_ram_kb == 0) {
        kprint("Memory info unavailable.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        return;
    }

    kprint("Total RAM:   ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint_u32(mem_get_total_mb(), VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint(" MB (", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_u32(total_ram_kb, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint(" KB)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    if (mmap_valid) {
        kprint("Usable RAM:  ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_u32((usable_ram_kb + 512) >> 10, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint(" MB (", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_u32(usable_ram_kb, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint(" KB)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }

    kprint("Kernel Size: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint_u32(kernel_size_kb, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint(" KB (loaded at 1mb)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}
