#ifndef VESA_H
#define VESA_H

#include <stdint.h>
#include "multiboot.h"

void vesa_enter_800x600(void);
void vesa_exit_to_text(void);
void vesa_putpixel(int x, int y, uint32_t color);
void vesa_fill_rect(int x, int y, int w, int h, uint32_t color);
void vesa_clear(uint32_t color);
int vesa_get_width(void);
int vesa_get_heigth(void);

#endif
