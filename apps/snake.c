#include "tash_sdk.h"

#define WIDTH 80
#define HEIGHT 25
#define MAX_LEN 300

static uint32_t rand_seed = 12345;

static uint32_t next_rand(void) {
    rand_seed = rand_seed * 1103515245 + 12345;
    return (rand_seed >> 16) & 0x7FFF;
}

static void put_str(char* buf, int x, int y, const char* s) {
    int i = 0;
    while (s[i] != '\0' && (x + i) < WIDTH) {
        buf[y * WIDTH + x + i] = s[i];
        i++;
    }
}

static void put_num(char* buf, int x, int y, int num) {
    if (num == 0) {
        buf[y * WIDTH + x] = '0';
        return;
    }
    char tmp[12];
    int i = 0;
    while (num > 0) {
        tmp[i++] = '0' + (num % 10);
        num /= 10;
    }
    int pos = 0;
    while (i > 0) {
        buf[y * WIDTH + x + pos] = tmp[--i];
        pos++;
    }
}

__attribute__((section(".text.startup")))
void _start(void) {
    char* screen = (char*)0x00140000;
    int sx[MAX_LEN];
    int sy[MAX_LEN];

    rand_seed = sys_uptime() + 777;

    int len = 4;
    for (int i = 0; i < len; i++) {
        sx[i] = 40 - i;
        sy[i] = 12;
    }

    int dx = 1, dy = 0;
    int food_x = 55, food_y = 12;
    int score = 0;
    int delay_ms = 110;
    int game_over = 0;

    while (1) {
        char key = sys_getkey();
        if (key == KEY_ESC) {
            break;
        }
        if ((key == 'w' || key == 'W' || key == KEY_UP) && dy == 0) {
            dx = 0; dy = -1;
        } else if ((key == 's' || key == 'S' || key == KEY_DOWN) && dy == 0) {
            dx = 0; dy = 1;
        } else if ((key == 'a' || key == 'A') && dx == 0) {
            dx = -1; dy = 0;
        } else if ((key == 'd' || key == 'D') && dx == 0) {
            dx = 1; dy = 0;
        }

        for (int i = len - 1; i > 0; i--) {
            sx[i] = sx[i - 1];
            sy[i] = sy[i - 1];
        }
        sx[0] += dx;
        sy[0] += dy;

        if (sx[0] <= 0 || sx[0] >= WIDTH - 1 || sy[0] <= 1 || sy[0] >= HEIGHT - 1) {
            game_over = 1;
        }

        for (int i = 1; i < len; i++) {
            if (sx[0] == sx[i] && sy[0] == sy[i]) {
                game_over = 1;
            }
        }

        if (game_over) {
            put_str(screen, 34, 12, " GAME OVER! ");
            sys_draw_screen(screen, 12);
            sys_sleep(1500);
            break;
        }

        if (sx[0] == food_x && sy[0] == food_y) {
            if (len < MAX_LEN) {
                sx[len] = sx[len - 1];
                sy[len] = sy[len - 1];
                len++;
            }
            score += 10;
            if (delay_ms > 45) delay_ms -= 4;

            food_x = 2 + (next_rand() % (WIDTH - 4));
            food_y = 3 + (next_rand() % (HEIGHT - 5));
        }

        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            screen[i] = ' ';
        }

        put_str(screen, 1, 0, "TASH SNAKE | SCORE: ");
        put_num(screen, 21, 0, score);
        put_str(screen, 53, 0, "[WASD: Move | ESC: Quit]");

        for (int x = 0; x < WIDTH; x++) {
            screen[1 * WIDTH + x] = '#';
            screen[(HEIGHT - 1) * WIDTH + x] = '#';
        }
        for (int y = 1; y < HEIGHT; y++) {
            screen[y * WIDTH + 0] = '#';
            screen[y * WIDTH + (WIDTH - 1)] = '#';
        }

        screen[food_y * WIDTH + food_x] = '*';

        for (int i = 1; i < len; i++) {
            screen[sy[i] * WIDTH + sx[i]] = 'o';
        }
        screen[sy[0] * WIDTH + sx[0]] = 'O';


        sys_draw_screen(screen, 10);
        sys_sleep(delay_ms);
    }

    sys_clear();
    sys_set_cursor(0, 0);
    sys_exit();
}
