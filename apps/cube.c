#include <stdint.h>

static const int16_t sin_table[64] = {
       0,   25,   50,   74,   98,  121,  142,  162,
     181,  198,  213,  226,  237,  245,  251,  255,
     256,  255,  251,  245,  237,  226,  213,  198,
     181,  162,  142,  121,   98,   74,   50,   25,
       0,  -25,  -50,  -74,  -98, -121, -142, -162,
    -181, -198, -213, -226, -237, -245, -251, -255,
    -256, -255, -251, -245, -237, -226, -213, -198,
    -181, -162, -142, -121,  -98,  -74,  -50,  -25
};

static const int8_t vx[8] = {-1,  1,  1, -1, -1,  1,  1, -1};
static const int8_t vy[8] = {-1, -1,  1,  1, -1, -1,  1,  1};
static const int8_t vz[8] = {-1, -1, -1, -1,  1,  1,  1,  1};

static const uint8_t e1[12] = {0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3};
static const uint8_t e2[12] = {1, 2, 3, 0, 5, 6, 7, 4, 4, 5, 6, 7};
static const uint8_t colors[4] = {11, 10, 12, 15};

static inline int16_t ksin(int a) { return sin_table[a & 63]; }
static inline int16_t kcos(int a) { return sin_table[(a + 16) & 63]; }

static void sys_sleep(uint32_t ms) {
    __asm__ volatile ("int $0x80" : : "a"(3), "b"(ms));
}

static void sys_draw_screen(const char* buf, uint8_t color) {
    __asm__ volatile ("int $0x80" : : "a"(6), "b"(buf), "c"((uint32_t)color));
}

static void sys_clear(void) {
    __asm__ volatile ("int $0x80" : : "a"(4));
}

static void draw_line(char* buf, int x0, int y0, int x1, int y1, char ch) {
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = (y1 > y0) ? (y0 - y1) : (y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (1) {
        if (x0 >= 0 && x0 < 80 && y0 >= 0 && y0 < 25) {
            buf[y0 * 80 + x0] = ch;
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

__attribute__((section(".text.startup")))
void _start(void) {
    char* screen = (char*)0x00140000;
    int px[8], py[8];

    int angle_x = 0;
    int angle_y = 0;

    for (int frame = 0; frame < 140; frame++) {
        for (int i = 0; i < 80 * 25; i++) {
            screen[i] = ' ';
        }

        int16_t sx = ksin(angle_x), cx = kcos(angle_x);
        int16_t sy = ksin(angle_y), cy = kcos(angle_y);

        for (int i = 0; i < 8; i++) {
            int x = vx[i] * 100;
            int y = vy[i] * 100;
            int z = vz[i] * 100;

            int x1 = (x * cy + z * sy) >> 8;
            int z1 = (-x * sy + z * cy) >> 8;

            int y2 = (y * cx - z1 * sx) >> 8;
            int z2 = (y * sx + z1 * cx) >> 8;

            int dist = 480 + z2;
            px[i] = 40 + (x1 * 65) / dist;
            py[i] = 12 + (y2 * 32) / dist;
        }

        for (int e = 0; e < 12; e++) {
            draw_line(screen, px[e1[e]], py[e1[e]], px[e2[e]], py[e2[e]], '#');
        }

        for (int i = 0; i < 8; i++) {
            if (px[i] >= 0 && px[i] < 80 && py[i] >= 0 && py[i] < 25) {
                screen[py[i] * 80 + px[i]] = '@';
            }
        }

        sys_draw_screen(screen, colors[(frame / 35) & 3]);

        angle_x += 1;
        angle_y += 2;
        sys_sleep(40);
    }

    sys_clear();
}
