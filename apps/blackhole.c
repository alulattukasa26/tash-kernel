#include "tash_sdk.h"

#define W 80
#define H 25

// Целочисленный квадратный корень
static int isqrt(int n) {
    if (n <= 0) return 0;
    int x = n;
    int y = (x + 1) >> 1;
    while (y < x) {
        x = y;
        y = (x + n / x) >> 1;
    }
    return x;
}

__attribute__((section(".text.startup")))
void _start(void) {
    uint16_t* vga = (uint16_t*)0xB8000;
    int tick = 0;

    while (1) {
        char key = sys_getkey();
        if (key == 'w' || key == 'W' || key == KEY_ESC) {
            break;
        }

        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                // Центрируем координаты относительно (40, 12), учитывая высоту символов (* 2)
                int dx = x - 40;
                int dy = (y - 12) * 2;

                // Расстояние до центра чёрной дыры
                int dist_sq = dx * dx + dy * dy;
                int r = isqrt(dist_sq);

                // Эллиптический сплюснутый аккреционный диск (наклонённая плоскость)
                int disk_dy = (y - 12) * 5;
                int disk_r = isqrt(dx * dx + disk_dy * disk_dy);

                // Закручивание спирали (угловая фаза + вращение по времени)
                int swirl = (dx + dy * 2 + tick * 2);
                int wave = (swirl & 7);

                char ch = ' ';
                uint8_t color = 0x00;

                // 1. Горизонт событий (абсолютно чёрная сфера в центре)
                if (r < 6) {
                    ch = ' ';
                    color = 0x00;
                }
                // 2. Тонкое фотонное кольцо прямо вокруг горизонта событий
                else if (r == 6) {
                    ch = (wave < 4) ? '@' : '*';
                    color = 0x0F; // Ярко-белый
                }
                // 3. Гравитационное линзирование (верхняя и нижняя дуги диска над/под дырой)
                else if (r >= 7 && r <= 11 && (dy < -4 || dy > 4) && dx > -14 && dx < 14) {
                    if (r <= 8) {
                        ch = (wave < 4) ? '#' : '@';
                        color = 0x0E; // Ярко-жёлтый
                    } else if (r <= 10) {
                        ch = (wave < 4) ? '+' : '~';
                        color = 0x06; // Оранжево-золотой
                    } else {
                        ch = '.';
                        color = 0x04; // Тёмно-красный
                    }
                }
                // 4. Широкий горизонтальный аккреционный диск
                else if (disk_r >= 6 && disk_r <= 34 && (y >= 9 && y <= 15)) {
                    // Эффект Доплера: левая часть диска летит на нас (ярче), правая от нас (тусклее)
                    int doppler = (dx < 0) ? -2 : 2;
                    int eff_r = disk_r + doppler;

                    if (eff_r < 13) {
                        ch = (wave < 4) ? '@' : '#';
                        color = 0x0F; // Раскалённый белый
                    } else if (eff_r < 21) {
                        ch = (wave < 4) ? '#' : '*';
                        color = 0x0E; // Ярко-жёлтый
                    } else if (eff_r < 28) {
                        ch = (wave < 4) ? '~' : '+';
                        color = 0x06; // Оранжевый
                    } else {
                        ch = (wave < 3) ? '.' : '-';
                        color = 0x04; // Красный шлейф
                    }
                }
                // 5. Далёкие звёзды на фоне космоса
                else {
                    uint32_t star_hash = (uint32_t)(x * 73 + y * 151);
                    if ((star_hash % 67) == 0) {
                        ch = ((star_hash + (uint32_t)tick) & 8) ? '.' : '+';
                        color = ((star_hash & 1) == 0) ? 0x07 : 0x08;
                    }
                }

                vga[y * W + x] = ((uint16_t)color << 8) | (uint8_t)ch;
            }
        }

        // Подсказка в самом низу (строка 24)
        const char* hint = " GARGANTUA BLACK HOLE | Press [W] to return to terminal ";
        for (int i = 0; hint[i] != '\0'; i++) {
            vga[24 * W + 12 + i] = (0x08 << 8) | (uint8_t)hint[i];
        }

        tick++;
        sys_sleep(50);
    }

    sys_clear();
    sys_set_cursor(0, 0);
    sys_exit();
}
