#include "../include/paging.h"
#include "../include/pmm.h"
#include "../include/vga.h"
#include <stdint.h>

static uint32_t* page_directory = 0;

static void pg_print_hex32(uint32_t val, uint8_t fg, uint8_t bg) {
    const char* hex = "0123456789ABCDEF";
    for (int i = 28; i >= 0; i -= 4) {
        kputchar(hex[(val >> i) & 0xF], fg, bg);
    }
}

static void pg_memset(void* ptr, uint8_t val, uint32_t size) {
    uint8_t* p= (uint8_t*)ptr;
    for (uint32_t i = 0; i < size; i++) {
        p[i] = val;
    }
}

void paging_map_page(uint32_t virt, uint32_t phys, uint32_t flags) {
    uint32_t pd_idx = (virt >> 22) & 0x3FF;
    uint32_t pt_idx = (virt >> 12) & 0x3FF;

    uint32_t* page_table;

    if (!(page_directory[pd_idx] & PAGE_PRESENT)) {
        page_table = (uint32_t*)pmm_alloc_page();
        if (!page_table) return;
        pg_memset(page_table, 0, 4096);
        page_directory[pd_idx] = ((uint32_t)(uintptr_t)page_table) | PAGE_PRESENT | PAGE_WRITE | (flags & PAGE_USER);
    } else {
        page_table = (uint32_t*)(uintptr_t)(page_directory[pd_idx] & 0xFFFFF000);
        if (flags & PAGE_USER) {
            page_directory[pd_idx] |= PAGE_USER;
        }
    }
    page_table[pt_idx] = (phys & 0xFFFFF000) | (flags & 0xFFF) | PAGE_PRESENT;
    __asm__ volatile ("invlpg (%0)" : : "r"(virt) : "memory");
}

uint32_t paging_get_phys(uint32_t virt) {
    uint32_t pd_idx = (virt >> 22) & 0x3FF;
    uint32_t pt_idx = (virt >> 12) & 0x3FF;
    uint32_t offset = virt & 0xFFF;

    if (!(page_directory[pd_idx] & PAGE_PRESENT)) return 0xFFFFFFFF;

    uint32_t* page_table = (uint32_t*)(uintptr_t)(page_directory[pd_idx] & 0xFFFFF000);
    if (!(page_table[pt_idx] & PAGE_PRESENT)) return 0xFFFFFFFF;

    return (page_table[pt_idx] & 0xFFFFF000) + offset;
}

void paging_init(void) {
    page_directory = (uint32_t*)pmm_alloc_page();
    if (!page_directory) return;

    pg_memset(page_directory, 0, 4096);

    for (uint32_t addr = 0; addr < 0x01000000; addr += 4096) {
        uint32_t flags = PAGE_PRESENT | PAGE_WRITE;
        if (addr >= 0x00130000 && addr < 0x00160000) {
            flags |= PAGE_USER;
        }
        paging_map_page(addr, addr, flags);
    }

    void* demo_phys = pmm_alloc_page();
    if (demo_phys) {
        pg_memset(demo_phys, 0, 4096);
        paging_map_page(0x08048000, (uint32_t)(uintptr_t)demo_phys, PAGE_PRESENT | PAGE_WRITE | PAGE_USER);
    }

    uint32_t cr0;
    __asm__ volatile ("mov %0, %%cr3" : : "r"(page_directory));
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0));
}

void paging_print_info(uint32_t virt) {
    uint32_t phys = paging_get_phys(virt);
    kprint("Virtual:  0x", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    pg_print_hex32(virt, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    if (phys == 0xFFFFFFFF) {
        kprint("Physical: UNMAPPED (Page Fault on access!)\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    } else {
        kprint("Physical: 0x", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        pg_print_hex32(phys, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint(" [MAPPED]\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    }
}
