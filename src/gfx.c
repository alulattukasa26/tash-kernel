#include "../include/gfx.h"
#include "../include/ports.h"
#include "../include/heap.h"
#include "../include/vga.h"

#define VGA_AC_INDEX      0x3C0
#define VGA_AC_WRITE      0x3C0
#define VGA_AC_READ       0x3C1
#define VGA_MISC_WRITE    0x3C2
#define VGA_SEQ_INDEX     0x3C4
#define VGA_SEQ_DATA      0x3C5
#define VGA_GC_INDEX      0x3CE
#define VGA_GC_DATA       0x3CF
#define VGA_CRTC_INDEX    0x3D4
#define VGA_CRTC_DATA     0x3D5
#define VGA_INSTAT_READ   0x3DA

static int gfx_active = 0;
static uint8_t* saved_font = 0;

static const uint8_t mode_13h_regs[61] = {
    //MISC//
    0x63,
    //SEQ//
    0x03, 0x01, 0x0F, 0x00, 0x0E,
    //CRTC//
    0x5F, 0x4F, 0x50, 0x82, 0x54, 0x80, 0xBF, 0x1F,
    0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x9C, 0x0E, 0x8F, 0x28, 0x40, 0x96, 0xB9, 0xA3,
    0xFF,
    //GC//
    0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x05, 0x0F,
    0xFF,
    //AC//
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x41, 0x00, 0x0F, 0x00, 0x00
};

static const uint8_t mode_03h_regs[61] = {
    //MISC//
    0x67,
    //SEQ//
    0x03, 0x00, 0x03, 0x00, 0x02,
    //CRTC//
    0x5F, 0x4F, 0x50, 0x82, 0x55, 0x81, 0xBF, 0x1F,
    0x00, 0x4F, 0x0D, 0x0E, 0x00, 0x00, 0x00, 0x50,
    0x9C, 0x0E, 0x8F, 0x28, 0x1F, 0x96, 0xB9, 0xA3,
    0xFF,
    //GC//
    0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x0E, 0x00,
    0xFF,
    //AC//
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x14, 0x07,
    0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x0C, 0x00, 0x0F, 0x08, 0x00
};

static void write_regs(const uint8_t* regs) {
    //Miscellaneous Output
    outb(VGA_MISC_WRITE, *regs++);

    //Sequencer
    for (uint8_t i = 0; i < 5; i++) {
        outb(VGA_SEQ_INDEX, i);
        outb(VGA_SEQ_DATA, *regs++);
    }

    outb(VGA_CRTC_INDEX, 0x03);
    outb(VGA_CRTC_DATA, inb(VGA_CRTC_DATA) | 0x80);
    outb(VGA_CRTC_INDEX, 0x11);
    outb(VGA_CRTC_DATA, inb(VGA_CRTC_DATA) & ~0x80);

    // CRTC
    for (uint8_t i = 0; i < 25; i++) {
        outb(VGA_CRTC_INDEX, i);
        outb(VGA_CRTC_DATA, *regs++);
    }

    //Graphics Controller
    for (uint8_t i = 0; i < 9; i++) {
        outb(VGA_GC_INDEX, i);
        outb(VGA_GC_DATA, *regs++);
    }

    //Attribute Controller
    for (uint8_t i = 0; i < 21; i++) {
        (void)inb(VGA_INSTAT_READ);
        outb(VGA_AC_INDEX, i);
        outb(VGA_AC_WRITE, *regs++);
    }

    (void)inb(VGA_INSTAT_READ);
    outb(VGA_AC_INDEX, 0x20);
}

static void transfer_font(uint8_t* buf, int save) {
    uint8_t seq2, seq4, gc4, gc5, gc6;

    outb(VGA_SEQ_INDEX, 2); seq2 = inb(VGA_SEQ_DATA);
    outb(VGA_SEQ_INDEX, 4); seq4 = inb(VGA_SEQ_DATA);
    outb(VGA_GC_INDEX, 4);  gc4  = inb(VGA_GC_DATA);
    outb(VGA_GC_INDEX, 5);  gc5  = inb(VGA_GC_DATA);
    outb(VGA_GC_INDEX, 6);  gc6  = inb(VGA_GC_DATA);


    outb(VGA_SEQ_INDEX, 2); outb(VGA_SEQ_DATA, 0x04);
    outb(VGA_SEQ_INDEX, 4); outb(VGA_SEQ_DATA, 0x07);
    outb(VGA_GC_INDEX, 4);  outb(VGA_GC_DATA, 0x02);
    outb(VGA_GC_INDEX, 5);  outb(VGA_GC_DATA, 0x00);
    outb(VGA_GC_INDEX, 6);  outb(VGA_GC_DATA, 0x00);

    uint8_t* vmem = (uint8_t*)0xA0000;
    for (int i = 0; i < 8192; i++) {
        if (save) {
            buf[i] = vmem[i];
        } else {
            vmem[i] = buf[i];
        }
    }

    outb(VGA_SEQ_INDEX, 2); outb(VGA_SEQ_DATA, seq2);
    outb(VGA_SEQ_INDEX, 4); outb(VGA_SEQ_DATA, seq4);
    outb(VGA_GC_INDEX, 4);  outb(VGA_GC_DATA, gc4);
    outb(VGA_GC_INDEX, 5);  outb(VGA_GC_DATA, gc5);
    outb(VGA_GC_INDEX, 6);  outb(VGA_GC_DATA, gc6);
}

void gfx_enter_mode13h(void) {
    if (gfx_active) return;

    if (!saved_font) {
        saved_font = (uint8_t*)kmalloc(8192);
    }

    if (saved_font) {
        transfer_font(saved_font, 1);
    }
    write_regs(mode_13h_regs);
    gfx_active = 1;
    gfx_clear(0);
}

void gfx_exit_to_text(void) {
    if (!gfx_active) return;

    write_regs(mode_03h_regs);
    if (saved_font) {
        transfer_font(saved_font, 0);
    }

    gfx_active = 0;
    clear_screen(VGA_COLOR_BLACK);
}

int gfx_is_active(void) {
    return gfx_active;
}

void gfx_clear(uint8_t color) {
    uint8_t* vga = (uint8_t*)0xA0000;
    for (int i = 0; i < GFX_WIDTH * GFX_HEIGHT; i++) {
        vga[i] = color;
    }
}

void gfx_putpixel(int x, int y, uint8_t color) {
    if (x >= 0 && x < GFX_WIDTH && y >= 0 && y < GFX_HEIGHT) {
        uint8_t* vga = (uint8_t*)0xA0000;
        vga[y * GFX_WIDTH + x] = color;
    }
}

void gfx_fill_rect(int x, int y, int w, int h, uint8_t color) {
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            gfx_putpixel(x + dx, y + dy, color);
        }
    }
}

void gfx_line(int x0, int y0, int x1, int y1, uint8_t color) {
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = (y1 > y0) ? (y0 - y1) : (y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (1) {
        gfx_putpixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;

        int e2 = 2 * err;
        if (e2 >= dy) {err += dy; x0 += sx;}
        if (e2 <= dx) {err += dx; y0 += sy;}
    }
}

void gfx_blit(const uint8_t* buffer) {
    uint8_t* vga = (uint8_t*)0xA0000;
    for (int i = 0; i < GFX_WIDTH * GFX_HEIGHT; i++) {
        vga[i] = buffer[i];
    }
}
