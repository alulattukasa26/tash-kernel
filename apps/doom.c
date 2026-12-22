#include "tash_sdk.h"

#define MAP_W 16
#define MAP_H 16
#define SCREEN_W 320
#define SCREEN_H 200

static const int16_t sin_tab[64] = {
       0,   25,   50,   74,   98,  121,  142,  162,
     181,  198,  213,  226,  237,  245,  251,  255,
     256,  255,  251,  245,  237,  226,  213,  198,
     181,  162,  142,  121,   98,   74,   50,   25,
       0,  -25,  -50,  -74,  -98, -121, -142, -162,
    -181, -198, -213, -226, -237, -245, -251, -255,
    -256, -255, -251, -245, -237, -226, -213, -198,
    -181, -162, -142, -121,  -98,  -74,  -50,  -25
};

static const char world_map[MAP_H][MAP_W + 1] = {
    "################",
    "#..............#",
    "#..##########..#",
    "#..#........#..#",
    "#..#...##...#..#",
    "#..##..##......#",
    "#..............#",
    "###..######..###",
    "#..............#",
    "#...##....##...#",
    "#...##....##...#",
    "#..............#",
    "#..####..####..#",
    "#..............#",
    "#.....####.....#",
    "################"
};

static inline int16_t d_sin(int a) { return sin_tab[a & 63]; }
static inline int16_t d_cos(int a) { return sin_tab[(a + 16) & 63]; }

static void buf_rect(uint8_t* buf, int x, int y, int w, int h, uint8_t col) {
    for (int dy = 0; dy < h; dy++) {
        int py = y + dy;
        if (py < 0 || py >= SCREEN_H) continue;
        for (int dx = 0; dx < w; dx++) {
            int px = x + dx;
            if (px >= 0 && px < SCREEN_W) {
                buf[py * SCREEN_W + px] = col;
            }
        }
    }
}

__attribute__((section(".text.startup")))
void _start(void) {
    uint8_t* screen = (uint8_t*)0x00140000;

    int px = 1 * 256 + 128;
    int py = 1 * 256 + 128;
    int angle = 4;
    int shoot_timer = 0;

    sys_gfx_enter();

    while (1) {
        char key = sys_getkey();
        if (key == KEY_ESC) break;

        int cos_a = d_cos(angle);
        int sin_a = d_sin(angle);

        if (key == 'a' || key == 'A') {
            angle = (angle - 2) & 63;
        } else if (key == 'd' || key == 'D') {
            angle = (angle + 2) & 63;
        } else if (key == 'w' || key == 'W' || key == KEY_UP) {
            int nx = px + (cos_a >> 1);
            int ny = py + (sin_a >> 1);
            if (world_map[ny >> 8][nx >> 8] != '#') {
                px = nx;
                py = ny;
            }
        } else if (key == 's' || key == 'S' || key == KEY_DOWN) {
            int nx = px - (cos_a >> 1);
            int ny = py - (sin_a >> 1);
            if (world_map[ny >> 8][nx >> 8] != '#') {
                px = nx;
                py = ny;
            }
        } else if (key == ' ') {
            shoot_timer = 4;
        }

        // Raycasting для всех 320 столбцов экрана
        for (int x = 0; x < SCREEN_W; x++) {
            int ray_angle = (angle - 5 + (x * 10) / SCREEN_W) & 63;
            int r_cos = d_cos(ray_angle);
            int r_sin = d_sin(ray_angle);

            int dist = 0;
            int hit = 0;
            int side = 0;
            int prev_rx = px >> 8;

            while (!hit && dist < 16 * 256) {
                dist += 12;
                int rx = (px + ((r_cos * dist) >> 8)) >> 8;
                int ry = (py + ((r_sin * dist) >> 8)) >> 8;

                if (rx < 0 || rx >= MAP_W || ry < 0 || ry >= MAP_H) {
                    hit = 1;
                } else if (world_map[ry][rx] == '#') {
                    hit = 1;
                    side = (rx != prev_rx) ? 1 : 0;
                }
                prev_rx = rx;
            }

            int wall_h = (dist > 0) ? ((SCREEN_H * 220) / dist) : SCREEN_H;
            if (wall_h > SCREEN_H) wall_h = SCREEN_H;

            int ceiling = (SCREEN_H - wall_h) / 2;
            int floor_start = ceiling + wall_h;

            // Цвет стены с затенением по дальности и стороне
            uint8_t wall_col = 40; // Ярко-красный вблизи
            if (dist >= 256 * 7)      wall_col = 184; // Тёмный вдали
            else if (dist >= 256 * 4) wall_col = 112; // Средний
            if (side == 1) wall_col += 2;             // Боковая грань чуть темнее

            for (int y = 0; y < SCREEN_H; y++) {
                if (y < ceiling) {
                    screen[y * SCREEN_W + x] = 17;       // Тёмно-синий потолок
                } else if (y < floor_start) {
                    screen[y * SCREEN_W + x] = wall_col; // Стена
                } else {
                    screen[y * SCREEN_W + x] = (y > 165) ? 22 : 20; // Пол с перспективой
                }
            }
        }

        // Прицел по центру экрана (160, 100)
        buf_rect(screen, 156, 100, 9, 1, 15);
        buf_rect(screen, 160, 96, 1, 9, 15);

        // Вспышка выстрела и спрайт дробовика внизу
        if (shoot_timer > 0) {
            buf_rect(screen, 148, 134, 24, 18, 42); // Оранжевая вспышка
            buf_rect(screen, 153, 138, 14, 10, 14); // Жёлтое ядро вспышки
            shoot_timer--;
        }
        buf_rect(screen, 152, 152, 16, 26, 7);  // Ствол
        buf_rect(screen, 146, 178, 28, 22, 8);  // Цевьё / приклад

        sys_gfx_blit(screen);
        sys_sleep(25);
    }

    sys_gfx_exit();
    sys_set_cursor(0, 0);
    sys_exit();
}
