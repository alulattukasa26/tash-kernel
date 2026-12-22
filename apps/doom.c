#include "tash_sdk.h"

#define MAP_W 16
#define MAP_H 16
#define SCREEN_W 320
#define SCREEN_H 200
#define MAX_ENEMIES 5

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

// '#' — стена, 'E' — зелёная дверь выхода из уровня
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
    "#.............E#",
    "################"
};

typedef struct {
    int x, y;
    int hp;
    int hurt_timer;
} enemy_t;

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

static int iabs(int v) { return (v < 0) ? -v : v; }

static int isqrt_d(int n) {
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
    uint8_t* screen = (uint8_t*)0x00140000;
    int z_buf[SCREEN_W];

    int px = 1 * 256 + 128;
    int py = 1 * 256 + 128;
    int angle = 4;
    int player_hp = 100;
    int shoot_timer = 0;
    int damage_flash = 0;
    int win = 0;

    enemy_t enemies[MAX_ENEMIES] = {
        { 6 * 256 + 128,  1 * 256 + 128, 3, 0 },
        { 12 * 256 + 128, 4 * 256 + 128, 3, 0 },
        { 4 * 256 + 128,  8 * 256 + 128, 3, 0 },
        { 11 * 256 + 128, 11 * 256 + 128, 3, 0 },
        { 13 * 256 + 128, 13 * 256 + 128, 3, 0 }
    };

    sys_gfx_enter();

    while (1) {
        char key = sys_getkey();
        if (key == KEY_ESC) break;

        int cos_a = d_cos(angle);
        int sin_a = d_sin(angle);
        int just_shot = 0;

        if (key == 'a' || key == 'A') {
            angle = (angle - 2) & 63;
        } else if (key == 'd' || key == 'D') {
            angle = (angle + 2) & 63;
        } else if (key == 'w' || key == 'W' || key == KEY_UP) {
            int nx = px + (cos_a >> 1);
            int ny = py + (sin_a >> 1);
            char tile = world_map[ny >> 8][nx >> 8];
            if (tile == '.') {
                px = nx; py = ny;
            } else if (tile == 'E') {
                win = 1; break;
            }
        } else if (key == 's' || key == 'S' || key == KEY_DOWN) {
            int nx = px - (cos_a >> 1);
            int ny = py - (sin_a >> 1);
            if (world_map[ny >> 8][nx >> 8] == '.') {
                px = nx; py = ny;
            }
        } else if (key == ' ' && shoot_timer == 0) {
            shoot_timer = 4;
            just_shot = 1;
        }

        // 1. Рендер 2.5D стен и заполнение Z-буфера (высота поля 176 px, снизу 24 px под HUD)
        int view_h = 176;
        for (int x = 0; x < SCREEN_W; x++) {
            int ray_angle = (angle - 5 + (x * 10) / SCREEN_W) & 63;
            int r_cos = d_cos(ray_angle);
            int r_sin = d_sin(ray_angle);

            int dist = 0, hit = 0, side = 0;
            char hit_tile = '#';
            int prev_rx = px >> 8;

            while (!hit && dist < 16 * 256) {
                dist += 12;
                int rx = (px + ((r_cos * dist) >> 8)) >> 8;
                int ry = (py + ((r_sin * dist) >> 8)) >> 8;

                if (rx < 0 || rx >= MAP_W || ry < 0 || ry >= MAP_H) {
                    hit = 1;
                } else if (world_map[ry][rx] != '.') {
                    hit = 1;
                    hit_tile = world_map[ry][rx];
                    side = (rx != prev_rx) ? 1 : 0;
                }
                prev_rx = rx;
            }

            z_buf[x] = dist;

            int wall_h = (dist > 0) ? ((view_h * 220) / dist) : view_h;
            if (wall_h > view_h) wall_h = view_h;

            int ceiling = (view_h - wall_h) / 2;
            int floor_start = ceiling + wall_h;

            uint8_t wall_col = (hit_tile == 'E') ? 10 : 40; // Зелёная дверь выхода или красная стена
            if (hit_tile == '#') {
                if (dist >= 256 * 7)      wall_col = 184;
                else if (dist >= 256 * 4) wall_col = 112;
                if (side == 1) wall_col += 2;
            }

            for (int y = 0; y < view_h; y++) {
                if (y < ceiling)          screen[y * SCREEN_W + x] = 17;
                else if (y < floor_start) screen[y * SCREEN_W + x] = wall_col;
                else                      screen[y * SCREEN_W + x] = (y > 145) ? 22 : 20;
            }
        }

        // 2. ИИ врагов, проверка попадания выстрелом и отрисовка спрайтов с учётом Z-буфера
        int alive_count = 0;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].hp <= 0) continue;
            alive_count++;

            int dx = enemies[i].x - px;
            int dy = enemies[i].y - py;
            int dist = isqrt_d(dx * dx + dy * dy);

            // Если враг видит игрока (ближе 7 клеток) — идёт на него
            if (dist < 7 * 256 && dist > 160) {
                int step_x = (dx * 14) / dist;
                int step_y = (dy * 14) / dist;
                if (world_map[(enemies[i].y + step_y) >> 8][(enemies[i].x + step_x) >> 8] == '.') {
                    enemies[i].x += step_x;
                    enemies[i].y += step_y;
                }
            } else if (dist <= 160) {
                // Враг вплотную бьёт игрока
                player_hp -= 2;
                damage_flash = 2;
            }

            // Переводим позицию врага в систему координат камеры игрока
            int cam_fwd   = (dx * cos_a + dy * sin_a) >> 8;
            int cam_right = (-dx * sin_a + dy * cos_a) >> 8;

            if (cam_fwd > 40) {
                int screen_x = (SCREEN_W / 2) + (cam_right * 260) / cam_fwd;
                int spr_h = (view_h * 180) / cam_fwd;
                if (spr_h > view_h) spr_h = view_h;
                int spr_w = spr_h / 2;

                // Проверяем попадание при выстреле (враг в прицеле и не закрыт стеной)
                if (just_shot && iabs(screen_x - 160) < (spr_w / 2 + 12)) {
                    if (screen_x >= 0 && screen_x < SCREEN_W && cam_fwd < z_buf[screen_x]) {
                        enemies[i].hp--;
                        enemies[i].hurt_timer = 3;
                        just_shot = 0; // Дробовик поражает ближайшую цель на линии огня
                    }
                }

                // Рисуем пиксельный спрайт демона столбец за столбцом, сверяясь с z_buf
                int left = screen_x - spr_w / 2;
                int top  = (view_h - spr_h) / 2 + 6;
                uint8_t body_col = (enemies[i].hurt_timer > 0) ? 15 : 42; // Белый при попадании, оранжево-красный обычно
                if (enemies[i].hurt_timer > 0) enemies[i].hurt_timer--;

                for (int sx = left; sx < left + spr_w; sx++) {
                    if (sx < 0 || sx >= SCREEN_W) continue;
                    if (cam_fwd < z_buf[sx]) {
                        buf_rect(screen, sx, top, 1, spr_h, body_col);
                        // Светящиеся жёлтые глаза демона
                        if (iabs(sx - (screen_x - spr_w / 6)) <= 1 || iabs(sx - (screen_x + spr_w / 6)) <= 1) {
                            buf_rect(screen, sx, top + spr_h / 5, 1, spr_h / 10 + 1, 14);
                        }
                    }
                }
            }
        }

        if (player_hp <= 0) {
            player_hp = 0;
            break;
        }

        // 3. Прицел и дробовик
        buf_rect(screen, 156, 88, 9, 1, 15);
        buf_rect(screen, 160, 84, 1, 9, 15);

        if (shoot_timer > 0) {
            buf_rect(screen, 148, 110, 24, 18, 42);
            buf_rect(screen, 153, 114, 14, 10, 14);
            shoot_timer--;
        }
        buf_rect(screen, 152, 128, 16, 26, 7);
        buf_rect(screen, 146, 154, 28, 22, 8);

        // Красная рамка по краям экрана при получении урона
        if (damage_flash > 0) {
            buf_rect(screen, 0, 0, SCREEN_W, 4, 4);
            buf_rect(screen, 0, view_h - 4, SCREEN_W, 4, 4);
            damage_flash--;
        }

        // 4. Нижний статус-бар (HUD: полоска здоровья HP и индикаторы оставшихся врагов)
        buf_rect(screen, 0, 176, SCREEN_W, 24, 8);   // Тёмно-серая панель HUD
        buf_rect(screen, 10, 182, 104, 12, 0);        // Рамка полоски HP
        if (player_hp > 0) {
            buf_rect(screen, 12, 184, player_hp, 8, (player_hp > 30) ? 4 : 42); // Полоска HP
        }

        // Индикаторы живых врагов справа на панели (красные квадратики = живые, зелёные = убиты)
        for (int e = 0; e < MAX_ENEMIES; e++) {
            uint8_t ind_col = (enemies[e].hp > 0) ? 4 : 10;
            buf_rect(screen, 230 + e * 16, 184, 10, 8, ind_col);
        }

        sys_gfx_blit(screen);
        sys_sleep(25);
    }

    // Финальный экран победы (зелёный) или поражения (красный) на 1.2 секунды
    if (win) {
        buf_rect(screen, 0, 0, SCREEN_W, SCREEN_H, 10);
        sys_gfx_blit(screen);
        sys_sleep(1200);
    } else if (player_hp == 0) {
        buf_rect(screen, 0, 0, SCREEN_W, SCREEN_H, 4);
        sys_gfx_blit(screen);
        sys_sleep(1200);
    }

    sys_gfx_exit();
    sys_set_cursor(0, 0);
    sys_exit();
}
