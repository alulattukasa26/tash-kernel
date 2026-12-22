#ifndef GFX_H
#define GFX_H

#include <stdint.h>

#define GFX_WIDTH   320
#define GFX_HEIGHT  200

void gfx_enter_mode13h(void);
void gfx_exit_to_text(void);
int gfx_is_active(void);

void gfx_clear(uint8_t color);
void gfx_putpixel(int x, int y, uint8_t color);
void gfx_fill_rect(int x, int y, int w, int h, uint8_t color);
void gfx_line(int x0, int y0, int x1, int y1, uint8_t color);
void gfx_blit(const uint8_t* buffer);

#endif
