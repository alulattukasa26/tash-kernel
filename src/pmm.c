#include "../include/pmm.h"
#include <stdint.h>

#define MAX_PAGES 32768 // 32768*4096=128MB
#define BITMAP_SIZE (MAX_PAGES / 32)

extern uint32_t kernel_end;

static uint32_t bitmap[BITMAP_SIZE];
static uint32_t total_pages = 0;
static uint32_t used_pages = 0;

static inline void bitmap_set(uint32_t page) {
    if (page < MAX_PAGES) {
        bitmap[page / 32] |= (1U << (page % 32));
    }
}

static inline void bitmap_clear(uint32_t page) {
    if (page < MAX_PAGES) {
        bitmap[page / 32] &= ~(1U << (page % 32));
    }
}

static inline int bitmap_test(uint32_t page) {
    if (page >= MAX_PAGES) return 1;
    return (bitmap[page / 32] & (1U << (page % 32))) != 0;
}

static void pmm_mark_region_free(uint32_t base_addr, uint32_t length) {
    uint32_t start_page = (base_addr + PAGE_SIZE - 1) >> 12;
    uint32_t end_page = (base_addr + length) >> 12;

    if(end_page > MAX_PAGES) {
        end_page = MAX_PAGES;
    }

    for (uint32_t p = start_page; p < end_page; p++) {
        if (bitmap_test(p)) {
            bitmap_clear(p);
            used_pages--;
        }
    }
}

static void pmm_mark_region_used(uint32_t base_addr, uint32_t length) {
    uint32_t start_page = base_addr >> 12;
    uint32_t end_page   = (base_addr + length + PAGE_SIZE - 1) >> 12;

    if (end_page > MAX_PAGES) {
        end_page = MAX_PAGES;
    }

    for (uint32_t p = start_page; p < end_page; p++) {
        if (!bitmap_test(p)) {
            bitmap_set(p);
            used_pages++;
        }
    }
}

void pmm_init(uint32_t magic, multiboot_info_t* mbi) {
    for (uint32_t i = 0; i < BITMAP_SIZE; i++) {
        bitmap[i] = 0xFFFFFFFF;
    }
    total_pages = MAX_PAGES;
    used_pages = MAX_PAGES;

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC || !mbi) {
        return;
    }

    if (mbi->flags & (1<<6)) {
        uint32_t curr = mbi->mmap_addr;
        uint32_t end = mbi->mmap_addr + mbi->mmap_length;

        while (curr < end) {
            multiboot_memory_map_t* entry = (multiboot_memory_map_t*)(uintptr_t)curr;
            if (entry->type == 1 && entry->addr < 0x8000000ULL) {
                uint32_t addr32 = (uint32_t)entry->addr;
                uint32_t len32 = (uint32_t)entry->len;
                pmm_mark_region_free(addr32, len32);
            }
            curr += entry->size + sizeof(entry->size);
        }
    }

    pmm_mark_region_used(0x00000000, 0x00100000);

    uint32_t k_end = (uint32_t)(uintptr_t)&kernel_end;
    if (k_end > 0x00100000) {
        pmm_mark_region_used(0x00100000, k_end - 0x00100000);
    }
}

void* pmm_alloc_page(void) {
    for (uint32_t i = 0; i < BITMAP_SIZE; i++) {
        if (bitmap[i] != 0xFFFFFFFF) {
            for (uint32_t bit = 0; bit < 32; bit++) {
                uint32_t page = i * 32 + bit;
                if (!bitmap_test(page)) {
                    bitmap_set(page);
                    used_pages++;


                    uint32_t addr = page << 12;
                    uint32_t* ptr = (uint32_t*)(uintptr_t)addr;
                    for (uint32_t j = 0; j < PAGE_SIZE / 4; j++) {
                        ptr[j] = 0;
                    }
                    return (void*)(uintptr_t)addr;
                }
            }
        }
    }
    return 0;
}

void pmm_free_page(void* addr) {
    uint32_t a = (uint32_t)(uintptr_t)addr;

    if (a < (uint32_t)(uintptr_t)&kernel_end) {
        return;
    }

    uint32_t page = a >> 22;
    if (bitmap_test(page)) {
        bitmap_clear(page);
        used_pages--;
    }
}

uint32_t pmm_get_total_pages(void) { return total_pages; }
uint32_t pmm_get_used_pages(void) {return used_pages;}
uint32_t pmm_get_free_pages(void) {return total_pages - used_pages;}
