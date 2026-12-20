#include "tash_sdk.h"

#define MAP_W 16
#define MAP_H 16
#define SCREEN_W 80
#define SCREEN_H 25

// Таблица синусов для 64 углов (значения * 256)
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

// Карта уровня 16x16 ('#' — стена, '.' — пустота)
static const char world_map[MAP_H][MAP_W + 1] = {
    "################",
    "#..............#",
    "#..####..####..#",
    "#..#........#..#",
    "#..#...##...#..#",
    "#......##......#",
    "#..............#",
    "###..######..###",
    "#..............#",
    "#...##....##...#",
    "#...##....##...#",
    "#..............#",
    "#..####..####..#",
    "#..............#",
    "#..............#",
    "################"
};

static inline int16_t d_sin(int a) { return sin_tab[a & 63]; }
static inline int16_t d_cos(int a) { return sin_tab[(a + 16) & 63]; }

static void put_txt(char* buf, int x, int y, const char* s) {
    int i = 0;
    while (s[i] != '\0' && (x + i) < SCREEN_W) {
        buf[y * SCREEN_W + x + i] = s[i];
        i++;
    }
}

__attribute__((section(".text.startup")))
void _start(void) {
    char* screen = (char*)0x00140000;

    // Позиция игрока в фиксированной точке (1 клетка = 256 единиц)
    int px = 3 * 256 + 128;
    int py = 3 * 256 + 128;
    int angle = 8; // Угол взгляда (0..63)
    int shoot_timer = 0;

    while (1) {
        char key = sys_getkey();
        if (key == KEY_ESC) break;

        int cos_a = d_cos(angle);
        int sin_a = d_sin(angle);

        // Поворот камеры (A / D)
        if (key == 'a' || key == 'A') {
            angle = (angle - 2) & 63;
        } else if (key == 'd' || key == 'D') {
            angle = (angle + 2) & 63;
        }
        // Шаг вперёд (W) с проверкой коллизии со стеной
        else if (key == 'w' || key == 'W' || key == KEY_UP) {
            int nx = px + (cos_a >> 1);
            int ny = py + (sin_a >> 1);
            if (world_map[ny >> 8][nx >> 8] != '#') {
                px = nx;
                py = ny;
            }
        }
        // Шаг назад (S)
        else if (key == 's' || key == 'S' || key == KEY_DOWN) {
            int nx = px - (cos_a >> 1);
            int ny = py - (sin_a >> 1);
            if (world_map[ny >> 8][nx >> 8] != '#') {
                px = nx;
                py = ny;
            }
        }
        // Выстрел (Пробел)
        else if (key == ' ') {
            shoot_timer = 3;
        }

        // Raycasting для каждого из 80 столбцов экрана
        for (int x = 0; x < SCREEN_W; x++) {
            // Угол луча (поле зрения ~60 градусов: от angle - 5 до angle + 5)
            int ray_angle = (angle - 5 + (x * 10) / SCREEN_W) & 63;
            int r_cos = d_cos(ray_angle);
            int r_sin = d_sin(ray_angle);

            int dist = 0;
            int hit = 0;

            // Шагаем лучом вперёд (шаг = 16 единиц = 1/16 клетки)
            while (!hit && dist < 16 * 256) {
                dist += 16;
                int rx = (px + ((r_cos * dist) >> 8)) >> 8;
                int ry = (py + ((r_sin * dist) >> 8)) >> 8;

                if (rx < 0 || rx >= MAP_W || ry < 0 || ry >= MAP_H) {
                    hit = 1;
                } else if (world_map[ry][rx] == '#') {
                    hit = 1;
                }
            }

            // Вычисляем высоту стены на экране обратно пропорционально расстоянию
            int wall_h = (dist > 0) ? ((SCREEN_H * 220) / dist) : SCREEN_H;
            if (wall_h > SCREEN_H) wall_h = SCREEN_H;

            int ceiling = (SCREEN_H - wall_h) / 2;
            int floor_start = ceiling + wall_h;

            // Подбираем символ текстуры стены по дальности (затенение)
            char wall_char = ' ';
            if (dist < 256 * 2)      wall_char = '@'; // Очень близко
            else if (dist < 256 * 4) wall_char = '#'; // Близко
            else if (dist < 256 * 7) wall_char = '+'; // Средне
            else if (dist < 256 * 11) wall_char = '.'; // Далеко

            for (int y = 0; y < SCREEN_H; y++) {
                if (y < ceiling) {
                    screen[y * SCREEN_W + x] = ' '; // Потолок
                } else if (y < floor_start) {
                    screen[y * SCREEN_W + x] = wall_char; // Стена
                } else {
                    // Пол (ближе к игроку — плотнее)
                    screen[y * SCREEN_W + x] = (y > 19) ? '=' : '-';
                }
            }
        }

        // Рисуем пушку / дробовик по центру снизу
        if (shoot_timer > 0) {
            put_txt(screen, 37, 20, "\\ * /");
            put_txt(screen, 36, 21, "- *** -");
            put_txt(screen, 38, 22, "|#|");
            put_txt(screen, 37, 23, "/###\\");
            shoot_timer--;
        } else {
            put_txt(screen, 38, 22, "| |");
            put_txt(screen, 37, 23, "/###\\");
        }

        // Верхняя полоска HUD
        put_txt(screen, 1, 0, " TASH DOOM 3D | [W/S: Move | A/D: Turn | SPACE: Fire | ESC: Quit] ");

        // Красный оттенок (12) в стиле классического DOOM!
        sys_draw_screen(screen, 12);
        sys_sleep(30);
    }

    sys_clear();
    sys_set_cursor(0, 0);
}
