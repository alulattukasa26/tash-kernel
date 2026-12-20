#include "../include/tashfs.h"
#include "../include/heap.h"
#include "../include/vga.h"
#include "../include/hello_app.h" // will be generated when running make run / make | and also applies to other lines like this that call non-existent variables or files.
#include "../include/cube_app.h"
#include "../include/ata.h"
#include "../include/snake_app.h"
#include "../include/doom_app.h"
#include "../include/blackhole_app.h"

#define MAX_FILES 32
#define MAX_FILENAME 32
#define TASHFS_MAGIC 0x54415348

typedef struct {
    char name[MAX_FILENAME];
    char* data;
    uint32_t size;
    uint8_t used;
} tashfs_file_t;

typedef struct {
    char name[32];
    uint32_t size;
    uint8_t used;
    uint8_t pad[27];
} __attribute__((packed)) disk_file_entry_t;

static tashfs_file_t files[MAX_FILES];



static int fs_strlen(const char* s) {
    int len = 0;
    while (s[len] != '\0') len++;
    return len;
}

static int fs_streq(const char* s1, const char* s2) {
    int i = 0;
    while (s1[i] && s2[i]) {
        if (s1[i] != s2[i]) return 0;
        i++;
    }
    return s1[i] == s2[i];
}

static void fs_strcpy(char* dst, const char* src, int max_len) {
    int i = 0;
    while (src[i] != '\0' && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void fs_print_u32(uint32_t n, uint8_t fg, uint8_t bg) {
    if (n == 0) {
        kputchar('0', fg, bg);
        return;
    }
    char buf[12];
    int i = 0;
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    while (i > 0) {
        kputchar(buf[--i], fg, bg);
    }
}

static int fs_find(const char* name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used && fs_streq(files[i].name, name)) {
            return i;
        }
    }
    return -1;
}

static int tashfs_load_from_disk(void);
static void tashfs_sync(void);

void tashfs_init(void) {
    for (int i = 0; i < MAX_FILES; i++) {
        files[i].used = 0;
        files[i].data = 0;
        files[i].size = 0;
        files[i].name[0] = '\0';
    }


    if (tashfs_load_from_disk()) {
        return;
    }

    tashfs_create("readme.txt");
    tashfs_write("readme.txt", "Welcome to TashFS! Files are saved on ATA disk.");
    tashfs_write_bin("hello.bin", build_hello_bin, build_hello_bin_len); // will be generated when running make run / make | and also applies to other lines like this that call non-existent variables or files.
    tashfs_write_bin("cube.bin", build_cube_bin, build_cube_bin_len); // will be generated when running make run / make | and also applies to other lines like this that call non-existent variables or files.
    tashfs_write_bin("snake.bin", build_snake_bin, build_snake_bin_len); // will be generated when running make run / make | and also applies to other lines like this that call non-existent variables or files.
    tashfs_write_bin("doom.bin", build_doom_bin, build_doom_bin_len);
    tashfs_write_bin("blackhole.bin", build_blackhole_bin, build_blackhole_bin_len);
}

int tashfs_create(const char* name) {
    if (!name || name[0] == '\0') return -1;
    if (fs_find(name) != -1) return -2;

    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].used) {
            fs_strcpy(files[i].name, name, MAX_FILENAME);
            files[i].data = 0;
            files[i].size = 0;
            files[i].used = 1;
            tashfs_sync();
            return 0;
        }
    }
    return -3;
}

int tashfs_write(const char* name, const char* content) {
    int idx = fs_find(name);
    if (idx == -1) {
        if (tashfs_create(name) != 0) return -1;
        idx = fs_find(name);
    }
    if (files[idx].data) {
            kfree(files[idx].data);
            files[idx].data = 0;
    }
    uint32_t len = (uint32_t)fs_strlen(content);
    char* buf = (char*)kmalloc(len + 1);
    if (!buf) return -2;

    for (uint32_t i = 0; i < len; i++) {
        buf[i] = content[i];
    }
    buf[len] = '\0';

    files[idx].data = buf;
    files[idx].size = len;
    tashfs_sync();
    return 0;
}

const char* tashfs_read(const char* name) {
    int idx = fs_find(name);
    if (idx == -1) return 0;
    if (!files[idx].data) return "";
    return files[idx].data;
}

int tashfs_delete(const char* name) {
    int idx = fs_find(name);
    if (idx == -1) return -1;

    if (files[idx].data) {
        kfree(files[idx].data);
        files[idx].data = 0;
    }
    files[idx].used = 0;
    files[idx].size = 0;
    files[idx].name[0] = '\0';
    tashfs_sync();
    return 0;
}

void tashfs_list(void) {
    int count = 0;
    kprint("TashFS files:\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used) {
            kprint("  ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint(files[i].name, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kprint("  (", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            fs_print_u32(files[i].size, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint(" bytes)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            count++;
        }
    }
    if(count == 0) {
        kprint("    (empty)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
}

int tashfs_write_bin(const char* name, const uint8_t* data, uint32_t size) {
    int idx = fs_find(name);
    if (idx == -1) {
        if (tashfs_create(name) != 0) return -1;
        idx = fs_find(name);
    }

    if (files[idx].data) {
        kfree(files[idx].data);
        files[idx].data = 0;
    }

    char* buf = (char*)kmalloc(size + 1);
    if (!buf) return -2;

    for (uint32_t i = 0; i < size; i++) {
        buf[i] = (char)data[i];
    }
    buf[size] = '\0';

    files[idx].data = buf;
    files[idx].size = size;
    tashfs_sync();
    return 0;
}

uint32_t tashfs_get_size(const char* name) {
    int idx = fs_find(name);
    if (idx == -1) return 0;
    return files[idx].size;
}

static void tashfs_sync(void) {
    uint8_t sec[512];


    for (int i = 0; i < 512; i++) sec[i] = 0;
    *(uint32_t*)sec = TASHFS_MAGIC;
    if (ata_write_sector(0, sec) != 0) return;

    for (int s = 0; s < 4; s++) {
        for (int i = 0; i < 512; i++) sec[i] = 0;
        disk_file_entry_t* entries = (disk_file_entry_t*)sec;

        for (int k = 0; k < 8; k++) {
            int idx = s * 8 + k;
            fs_strcpy(entries[k].name, files[idx].name, 32);
            entries[k].size = files[idx].size;
            entries[k].used = files[idx].used;
        }
        ata_write_sector(1 + s, sec);
    }


    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used && files[i].size > 0 && files[i].data) {
            uint32_t sectors_needed = (files[i].size + 511) / 512;
            if (sectors_needed > 16) sectors_needed = 16;

            for (uint32_t st = 0; st < sectors_needed; st++) {
                for (int b = 0; b < 512; b++) sec[b] = 0;
                uint32_t offset = st * 512;
                for (uint32_t b = 0; b < 512 && (offset + b) < files[i].size; b++) {
                    sec[b] = (uint8_t)files[i].data[offset + b];
                }
                ata_write_sector(10 + i * 16 + st, sec);
            }
        }
    }
}

static int tashfs_load_from_disk(void) {
    uint8_t sec[512];
    if (ata_read_sector(0, sec) != 0) return 0;
    if (*(uint32_t*)sec != TASHFS_MAGIC) return 0;

    for (int s = 0; s < 4; s++) {
        if (ata_read_sector(1 + s, sec) != 0) return 0;
        disk_file_entry_t* entries = (disk_file_entry_t*)sec;

        for (int k = 0; k < 8; k++) {
            int idx = s * 8 + k;
            if (entries[k].used) {
                fs_strcpy(files[idx].name, entries[k].name, MAX_FILENAME);
                files[idx].size = entries[k].size;
                files[idx].used = 1;

                char* buf = (char*)kmalloc(files[idx].size + 1);
                if (buf) {
                    uint32_t sectors_needed = (files[idx].size + 511) / 512;
                    if (sectors_needed > 16) sectors_needed = 16;

                    uint8_t data_sec[512];
                    for (uint32_t st = 0; st < sectors_needed; st++) {
                        ata_read_sector(10 + idx * 16 + st, data_sec);
                        uint32_t offset = st * 512;
                        for (uint32_t b = 0; b < 512 && (offset + b) < files[idx].size; b++) {
                            buf[offset + b] = (char)data_sec[b];
                        }
                    }
                    buf[files[idx].size] = '\0';
                    files[idx].data = buf;
                }
            }
        }
    }
    return 1;
}
