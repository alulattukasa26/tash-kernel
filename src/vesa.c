#include "../include/vesa.h"
#include "../include/paging.h"
#include "../include/gfx.h"

#define VBE_DISPI_IOPORT_INDEX 0x01CE
#define VBE_DISPI_IOPORT_DATA  0x01CF

#define VBE_DISPI_INDEX_ID          0x0
#define VBE_DISPI_INDEX_XRES        0x1
#define VBE_DISPI_INDEX_YRES        0x2
#define VBE_DISPI_INDEX_BPP         0x3
#define VBE_DISPI_INDEX_ENABLE      0x4
#define VBE_DISPI_INDEX_VIRT_WIDTH  0x6
#define VBE_DISPI_INDEX_VIRT_HEIGHT 0x7

#define VBE_DISPI_DISABLED    0x00
#define VBE_DISPI_ENABLED     0x01
#define VBE_DISPI_LFB_ENABLED 0x40

static uint32_t* fb_ptr = 0;
static int fb_w = 800;
static int fb_h = 600;

static inline void vbe_outw(uint16_t port, uint16_t val) {
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline void pci_outl(uint16_t port, uint32_t val) {
    __asm__ volatile ("outl %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint32_t pci_inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static void vbe_write(uint16_t index, uint16_t val) {
    vbe_outw(VBE_DISPI_IOPORT_INDEX, index);
    vbe_outw(VBE_DISPI_IOPORT_DATA, val);
}

static uint32_t pci_find_vga_lfb(void) {
    for (uint8_t slot = 0; slot < 32; slot++) {
        uint32_t addr = (1U << 31) | ((uint32_t)slot << 11);
        pci_outl(0xCF8, addr);
        uint32_t id = pci_inl(0xCFC);

        if ((id & 0xFFFF) == 0x1234 || (id & 0xFFFF) == 0x1013) {
            pci_outl(0xCF8, addr | 0x10);
            uint32_t bar0 = pci_inl(0xCFC);
            return bar0 & 0xFFFFFFF0;
        }
    }
    return 0xFD000000;
}

void vesa_enter_800x600(void) {
    uint32_t lfb_addr = pci_find_vga_lfb();
    fb_ptr = (uint32_t*)(uintptr_t)lfb_addr;
    fb_w = 800;
    fb_h = 600;

    for (uint32_t offset = 0; offset < 0x200000; offset += 4096) {
        paging_map_page(lfb_addr + offset, lfb_addr + offset, PAGE_PRESENT | PAGE_WRITE);
    }

    vbe_write(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_DISABLED);
    vbe_write(VBE_DISPI_INDEX_XRES, 800);
    vbe_write(VBE_DISPI_INDEX_YRES, 600);
    vbe_write(VBE_DISPI_INDEX_BPP, 32);
    vbe_write(VBE_DISPI_INDEX_VIRT_WIDTH, 800);
    vbe_write(VBE_DISPI_INDEX_VIRT_HEIGHT, 600);
    vbe_write(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_ENABLED | VBE_DISPI_LFB_ENABLED);
}

void vesa_exit_to_text(void) {
    vbe_write(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_DISABLED);
    vbe_write(VBE_DISPI_INDEX_XRES, 0);
    vbe_write(VBE_DISPI_INDEX_YRES, 0);
    vbe_write(VBE_DISPI_INDEX_BPP, 0);
    gfx_exit_to_text();
}

void vesa_putpixel(int x, int y, uint32_t color) {
    if (!fb_ptr || x < 0 || x >= fb_w || y < 0 || y >= fb_h) return;
    fb_ptr[y * fb_w + x] = color;
}

void vesa_fill_rect(int x, int y, int w, int h, uint32_t color) {
    if (!fb_ptr) return;
    for (int dy = 0; dy < h; dy++) {
        int py = y + dy;
        if (py < 0 || py >= fb_h) continue;
        for (int dx = 0; dx < w; dx++) {
            int px = x + dx;
            if (px >= 0 && px < fb_w) {
                fb_ptr[py * fb_w + px] = color;
            }
        }
    }
}

void vesa_clear(uint32_t color) {
    vesa_fill_rect(0, 0, fb_w, fb_h, color);
}

int vesa_get_width(void)  { return fb_w; }
int vesa_get_height(void) { return fb_h; }
