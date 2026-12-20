#include "../include/editor.h"
#include "../include/tashfs.h"
#include "../include/vga.h"
#include <stdint.h>

#define EDITOR_MAX_BUF 2048

extern int cursor_x;
extern int cursor_y;
void update_cursor(int x, int y);

static int active = 0;
static char current_file[32];
static char edit_buf[EDITOR_MAX_BUF];
static int edit_len = 0;

static void editor_redraw(void) {
    clear_screen(VGA_COLOR_BLACK);

    for (int x = 0; x < 80; x++) {
        kprint_at(" ", x, 0, VGA_COLOR_BLACK, VGA_COLOR_LIGHT_CYAN);
    }
    kprint_at(" TASH EDITOR | File: ", 0, 0, VGA_COLOR_BLACK, VGA_COLOR_LIGHT_CYAN);
    kprint(current_file, VGA_COLOR_BLACK, VGA_COLOR_LIGHT_CYAN);
    kprint_at("[ESC: Save & Exit]", 61, 0, VGA_COLOR_BLACK, VGA_COLOR_LIGHT_CYAN);

    int total_lines = 1;
    for (int i = 0; i < edit_len; i++) {
        if (edit_buf[i] == '\n') total_lines++;
    }

    int visible_rows = 22;
    int skip_lines = (total_lines > visible_rows) ? (total_lines - visible_rows) : 0;

    int start_idx = 0;
    while (skip_lines > 0 && start_idx < edit_len) {
        if (edit_buf[start_idx] == '\n') {
            skip_lines--;
        }
        start_idx++;
    }


    cursor_x = 0;
    cursor_y = 2;

    for (int i = start_idx; i < edit_len; i++) {
        char c = edit_buf[i];
        if (c == '\n') {
            cursor_x = 0;
            cursor_y++;
        } else {
            char tmp[2];
            tmp[0] = c;
            tmp[1] = '\0';
            kprint_at(tmp, cursor_x, cursor_y, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            cursor_x++;
            if (cursor_x >= 80) {
                cursor_x = 0;
                cursor_y++;
            }
        }
        if (cursor_y >= 24) break;
    }

    update_cursor(cursor_x, cursor_y);
}


void editor_open(const char* filename) {
    int i = 0;
    while (filename[i] != '\0' && i < 31) {
        current_file[i] = filename[i];
        i++;
    }
    current_file[i] = '\0';

    edit_len = 0;
    const char* existing = tashfs_read(current_file);
    if (existing) {
        while (existing[edit_len] != '\0' && edit_len < EDITOR_MAX_BUF - 1) {
            edit_buf[edit_len] = existing[edit_len];
            edit_len++;
        }
    }
    edit_buf[edit_len] = '\0';

    active = 1;
    editor_redraw();
}

int editor_is_active(void) {
    return active;
}

void editor_handle_key(char c) {
    if (!active) return;

    if (c == 27) {
        edit_buf[edit_len] = '\0';
        tashfs_write(current_file, edit_buf);
        active = 0;
        clear_screen(VGA_COLOR_BLACK);
        kprint("Saved ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint(current_file, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint(".\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        print_prompt();
        return;
    }
    if (c == '\b') {
        if (edit_len > 0) {
            edit_len--;
            edit_buf[edit_len] = '\0';
            editor_redraw();
        }
        return;
    }

    if (c == 0x11 || c == 0x12) {
        return;
    }
    if (edit_len < EDITOR_MAX_BUF - 1) {
        edit_buf[edit_len++] = c;
        edit_buf[edit_len] = '\0';
        editor_redraw();
    }
}
