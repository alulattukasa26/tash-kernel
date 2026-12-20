#include "../include/heap.h"
#include "../include/pmm.h"
#include "../include/vga.h"

#define HEAP_PAGES 16 //16*4kb=64kb heap

typedef struct block_header {
    uint32_t size;
    uint8_t is_free;
    struct block_header* next;
} block_header_t;

static block_header_t* heap_head = 0;

static void kprint_u32_heap(uint32_t n, uint8_t fg, uint8_t bg) {
    if (n==0) {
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

static void kprint_hex_heap(uint32_t val, uint8_t fg, uint8_t bg) {
    kprint("0x", fg, bg);
    for (int i = 28; i >= 0; i -= 4) {
        uint8_t nib = (val >> i) & 0xF;
        kputchar((nib < 10) ? ('0' + nib) : ('A' + nib - 10), fg, bg);
    }
}

void heap_init(void) {
    void* first_page = pmm_alloc_page();
    if (!first_page) return;

    for (int i = 1; i < HEAP_PAGES; i++) {
        pmm_alloc_page();
    }

    heap_head = (block_header_t*)first_page;
    heap_head->size = (HEAP_PAGES * PAGE_SIZE) - sizeof(block_header_t);
    heap_head->is_free = 1;
    heap_head->next = 0;
}

void* kmalloc(uint32_t size) {
    if (size == 0 || !heap_head) return 0;

    size = (size + 3) & ~3U;

    block_header_t* curr = heap_head;
    while (curr) {
        if (curr->is_free && curr->size >= size) {
            if (curr->size >= size + sizeof(block_header_t) + 4) {
                block_header_t* next_block = (block_header_t*)((uint8_t*)curr + sizeof(block_header_t) + size);
                next_block->size = curr->size - size - sizeof(block_header_t);
                next_block->is_free = 1;
                next_block->next = curr->next;

                curr->size = size;
                curr->next = next_block;
            }

            curr->is_free = 0;
            uint8_t* data_ptr = (uint8_t*)curr + sizeof(block_header_t);

            for (uint32_t i = 0; i < size; i++) {
                data_ptr[i] = 0;
            }
            return (void*)data_ptr;
        }
        curr = curr->next;
    }

    return 0;
}

void kfree(void* ptr) {
    if (!ptr || !heap_head) return;

    block_header_t* header = (block_header_t*)((uint8_t*)ptr - sizeof(block_header_t));
    header->is_free = 1;
    block_header_t* curr = heap_head;
    while (curr && curr->next) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(block_header_t) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

void print_heap_info(void) {
    if (!heap_head) {
        kprint("Heap not initialized.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        return;
    }

    kprint("Kernel Heap Blocks:\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    block_header_t* curr = heap_head;
    int idx = 0;

    while (curr) {
        kprint("  #", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_u32_heap(idx++, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint(" addr=", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_hex_heap((uint32_t)(uintptr_t)((uint8_t*)curr + sizeof(block_header_t)), VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint(" size=", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_u32_heap(curr->size, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint("B [", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

        if (curr->is_free) {
            kprint("FREE", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        } else {
            kprint("USED", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
        kprint("]\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        curr = curr->next;
    }
}
