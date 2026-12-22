#include "../include/kcommands.h"
#include "../include/vga.h"
#include "../include/cmos.h"
#include "../include/power.h"
#include "../include/cpuid.h"
#include "../include/timer.h"
#include "../include/multiboot.h"
#include "../include/speaker.h"
#include "../include/pmm.h"
#include "../include/heap.h"
#include "../include/tashfs.h"
#include "../include/editor.h"
#include "../include/script.h"
#include "../include/ata.h"
#include "../include/task.h"
#include "../include/gfx.h"
#include "../include/paging.h"
#include "../include/elf.h"
#include "../include/mouse.h"
#include "../include/vesa.h"
#include <stdint.h>

extern int cursor_x;
extern int cursor_y;
extern volatile int app_running;
extern volatile char last_app_key;
extern void enter_user_mode(uint32_t entry_point, uint32_t user_stack);

static int kstrcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

static int kstrncmp(const char* s1, const char* s2, int n) {
    for (int i = 0; i < n; i++) {
        if (s1[i] != s2[i]) {
            return (unsigned char)s1[i] - (unsigned char)s2[i];
        }
        if (s1[i] == '\0') {
            return 0;
        }
    }
    return 0;
}

static void kprint_uint(uint32_t n, uint8_t fg, uint8_t bg) {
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

static void run_fetch(void) {
    clear_screen(VGA_COLOR_BLACK);
    kprint_at(" _____   _    ____  _   _",   2, 1, VGA_COLOR_LIGHT_RED,   VGA_COLOR_BLACK);
    kprint_at("|_   _| / \\  / ___|| | | |", 2, 2, VGA_COLOR_LIGHT_RED,   VGA_COLOR_BLACK);
    kprint_at("  | |  / _ \\ \\___ \\| |_| |", 2, 3, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint_at("  | | / ___ \\ ___) |  _  |", 2, 4, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint_at("  |_|/_/   \\_\\____/|_| |_|", 2, 5, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);

    int info_x = 32;

    kprint_at("root@tash", info_x, 1, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint_at("---------", info_x, 2, VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    kprint_at("OS:      ", info_x, 3, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint("Tash OS (x86 32-bit)", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    kprint_at("Kernel: ", info_x, 4, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint("v0.6 (", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_uint(mem_get_kernel_kb(), VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint(" KB)", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    char cpu_name[49];
    cpu_get_brand(cpu_name);
    kprint_at("CPU:    ", info_x, 5, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint(cpu_name, VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    uint32_t total_sec = timer_get_ticks() / 100;
    kprint_at("Uptime: ", info_x, 6, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint_uint(total_sec / 60, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint("m ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_uint(total_sec % 60, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint("s", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    kprint_at("Memory: ", info_x, 7, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint_uint(mem_get_kernel_kb(), VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint(" KB / ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_uint(mem_get_total_mb(), VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint(" MB", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    kprint_at("VGA:    ", info_x, 8, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint("80x25 Text Mode", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    kprint_at("   ", info_x,      10, VGA_COLOR_WHITE, VGA_COLOR_LIGHT_RED);
    kprint_at("   ", info_x + 3,  10, VGA_COLOR_WHITE, VGA_COLOR_LIGHT_GREEN);
    kprint_at("   ", info_x + 6,  10, VGA_COLOR_WHITE, VGA_COLOR_LIGHT_CYAN);
    kprint_at("   ", info_x + 9,  10, VGA_COLOR_WHITE, VGA_COLOR_WHITE);

    cursor_x = 0;
    cursor_y = 12;
}

static uint32_t katoi(const char* str) {
    uint32_t res = 0;
    while (*str == ' ') {
        str++;
    }
    while (*str >= '0' && *str <= '9') {
        res = res * 10 + (*str - '0');
        str++;
    }
    return res;
}

static uint32_t parse_hex(const char* str) {
    uint32_t res = 0;
    while (*str == ' ') str++;
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        str += 2;
    }
    while (*str) {
        char c = *str;
        if (c >= '0' && c <= '9') {
            res = (res << 4) | (c - '0');
        } else if (c >= 'a' && c <= 'f') {
            res = (res << 4) | (c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            res = (res << 4) | (c - 'A' + 10);
        } else {
            break;
        }
        str++;
    }
    return res;
}

static void kprint_hex8(uint8_t val, uint8_t fg, uint8_t bg) {
    uint8_t hi = (val >> 4) & 0xF;
    uint8_t lo = val & 0xF;
    kputchar((hi < 10) ? ('0' + hi) : ('A' + hi - 10), fg, bg);
    kputchar((lo < 10) ? ('0' + lo) : ('A' + lo - 10), fg, bg);
}

static void kprint_hex32_addr(uint32_t val, uint8_t fg, uint8_t bg) {
    kprint("0x", fg, bg);
    for (int i = 28; i >= 0; i -= 4) {
        uint8_t nib = (val >> i) & 0xF;
        kputchar((nib < 10) ? ('0' + nib) : ('A' + nib - 10), fg, bg);
    }
}

extern void update_cursor(int x, int y);

static void bg_demo_worker(void) {
    uint32_t counter = 0;
    while (1) {
        char label[11] = "[BG: 0000]";
        uint32_t n = counter;
        label[8] = '0' + (n % 10); n /= 10;
        label[7] = '0' + (n % 10); n /= 10;
        label[6] = '0' + (n % 10); n /= 10;
        label[5] = '0' + (n % 10);

        __asm__ volatile ("cli");
        int saved_x = cursor_x;
        int saved_y = cursor_y;
        kprint_at(label, 70, 0, VGA_COLOR_BLACK, VGA_COLOR_LIGHT_GREEN);
        cursor_x = saved_x;
        cursor_y = saved_y;
        update_cursor(cursor_x, cursor_y);
        __asm__ volatile ("sti");

        counter++;
        sleep_ms(200);
    }
}
static int kstrlen(const char* s) {
    int len = 0;
    while (s[len] != '\0') len++;
    return len;
}

void kprint_int(int val, uint8_t fg, uint8_t bg) {
    if (val < 0) {
        kputchar('-', fg, bg);
        kprint_uint((uint32_t)(-val), fg, bg);
    }
    else {
        kprint_uint((uint32_t)val, fg, bg);
    }
}

void execute_command(const char* cmd) {
    if (cmd[0] == '\0') {
        return;
    }
    if (cmd[0] != '!') {
        kprint("Commands must start with '!'\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        return;
    }

    if (kstrncmp(cmd, "!set ", 5) == 0) {
        const char* p = cmd + 5;
        while (*p == ' ') p++;

        char vname[16];
        int i = 0;
        while (*p && *p != ' ' && *p != '=' && i < 15) {
            vname[i++] = *p++;
        }
        vname[i] = '\0';

        while (*p == ' ' || *p == '=') p++;

        int ok = 1;
        int32_t val = script_eval_expr(p, &ok);
        if (vname[0] == '\0' || !ok) {
            kprint("Usage: !set <var> = <expr>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            script_set_var(vname, val);
        }
        return;
    }

    char expanded_line[256];
    script_expand_vars(cmd, expanded_line, 256);
    cmd = expanded_line;

    if (kstrncmp(cmd, "!write ", 6) == 0) {
        kprint(cmd + 6, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    else if (kstrcmp(cmd, "!write") == 0) {
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    else if (kstrcmp(cmd, "!clear") == 0) {
        clear_screen(VGA_COLOR_BLACK);
    }
    // BLOCK HELP
    else if (kstrcmp(cmd, "!help") == 0) {
        kprint("Available commands:\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint("  !desktop           - enter desktop test mode\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !clear / !write    - clear screen or print text\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !fetch             - show system summary and logo\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !time / !uptime    - show RTC time or system ticks\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !cpuinfo / !meminfo- show CPU and RAM info\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !pmm / !alloc / !free   - manage 4 KB physical pages\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !heap / !kmalloc / !kfree - manage dynamic kernel heap\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !hexdump / !poke   - inspect or patch RAM bytes\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !diskinfo          - show ATA hard drive info\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !diskread <lba>    - dump 128 bytes of disk sector\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !diskpoke <lba> <off> <val> - patch one byte on disk\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !ls / !touch / !rm - list, create or delete files\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !fwrite / !cat     - write text to file or read it\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !edit <file>       - open full-screen text editor\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !run <file>        - run script (!if/!repeat)\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !exec <file>       - execute compiled x86 binary\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !set / !vars       - set or list script variables\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !calc / !wait      - math expression or sleep (ms)\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !ps / !bgdemo / !kill - working with multitasking\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !gfx / !mouse      - run VGA mode test | get info of mouse\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !vmem <addr>       - translate virtual addr to phys\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !map <virt> <phys> - map 4KB virtual page to physical\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("  !reboot / !shutdown / !panic - hardware & power\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    }

    else if (kstrcmp(cmd, "!fetch") == 0) {
        run_fetch();
    }
    else if (kstrcmp(cmd, "!time") == 0) {
        kprint_time();
    }
    else if (kstrcmp(cmd, "!uptime") == 0) {
        uint32_t total_sec = timer_get_ticks() / 100;
        uint32_t hours = total_sec / 3600;
        uint32_t mins  = (total_sec % 3600) / 60;
        uint32_t secs  = total_sec % 60;

        kprint("Uptime: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_uint(hours, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint("h ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_uint(mins, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint("m ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_uint(secs, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint("s (", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_uint(timer_get_ticks(), VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint(" ticks)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    // ===SOUND=== (NOT WORK!!!)
    else if (kstrcmp(cmd, "!beep") == 0) {
        kprint("Beep: 750 Hz\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        beep(750, 200);
    }
    else if (kstrncmp(cmd, "!beep ", 6) == 0) {
        uint32_t freq = katoi(cmd + 6);
        if (freq >= 20 && freq <= 20000) {
            kprint("Beep: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint_uint(freq, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint(" Hz\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            beep(freq, 250);
        } else {
            kprint("Frequency must be between 20 and 20000.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }

    // Get info commands
    else if (kstrcmp(cmd, "!cpuinfo") == 0) {
        cpu_print_info();
    }
    else if (kstrcmp(cmd, "!meminfo") == 0) {
        print_mem_info();
    }
    // byte manipulation
    else if (kstrncmp(cmd, "!hexdump ", 9) == 0) {
        uint32_t addr = parse_hex(cmd + 9);
        uint8_t* ptr = (uint8_t*)(uintptr_t)addr;

        for (int row = 0; row < 8; row++) {
            uint32_t row_addr = addr + row * 16;
            kprint_hex32_addr(row_addr, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint(": ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);

            for (int col = 0; col < 16; col++) {
                kprint_hex8(ptr[row * 16 + col], VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                kputchar(' ', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            }

            kprint("| ", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);

            for (int col = 0; col < 16; col++) {
                uint8_t b = ptr[row * 16 + col];
                if (b >= 32 && b <= 126) {
                    kputchar((char)b, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
                } else {
                    kputchar('.', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                }
            }
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        }
    }
    else if (kstrcmp(cmd, "!mouse") == 0) {
        int mouse_x = mouse_get_x(); int mouse_y = mouse_get_y();
        kprint("Mouse x position: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_int(mouse_x, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kprint("\nMouse y position: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_int(mouse_y, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        uint8_t mouse_buttons = mouse_get_buttons();
        kprint("Mouse buttons: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_uint((uint32_t)mouse_buttons, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    else if (kstrncmp(cmd, "!poke ", 6) == 0) {
        const char* p = cmd + 6;
        while (*p == ' ') p++;

        uint32_t addr = parse_hex(p);

        while (*p && *p != ' ') p++;
        while (*p == ' ') p++;

        if (*p == '\0') {
            kprint("Usage: !poke <addr> <hex_byte>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
            return;
        }

        uint8_t val = (uint8_t)(parse_hex(p) & 0xFF);
        volatile uint8_t* ptr = (volatile uint8_t*)(uintptr_t)addr;
        *ptr = val;

        //kprint("Wrote 0x", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        //kprint_hex8(val, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        //kprint(" to ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        //kprint_hex32_addr(addr, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        //kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    // repeat, if, wait, calc
    else if (kstrncmp(cmd, "!wait ", 6) == 0) {
        int ok = 1;
        int32_t ms = script_eval_expr(cmd + 6, &ok);
        if (ok && ms > 0) {
            sleep_ms((uint32_t)ms);
        }
    }
    else if (kstrncmp(cmd, "!calc ", 6) == 0) {
        int ok = 1;
        int32_t res = script_eval_expr(cmd + 6, &ok);
        if (!ok) {
            kprint("Calc error (invalid expr or div by zero", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            if (res < 0) {
                kputchar('-', VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
                kprint_uint((uint32_t)(-res), VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            } else {
                kprint_uint((uint32_t)res, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            }
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        }
    }

    else if (kstrcmp(cmd, "!vars") == 0) {
        script_list_vars();
    }

    // PMM commands
    else if (kstrcmp(cmd, "!pmm") == 0) {
        kprint("PMM Pages (4 KB each):\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint("  Total: ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_uint(pmm_get_total_pages(), VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint("\n  Used:  ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_uint(pmm_get_used_pages(), VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        kprint("\n  Free:  ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kprint_uint(pmm_get_free_pages(), VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    else if (kstrcmp(cmd, "!alloc") == 0) {
        void* page = pmm_alloc_page();
        if (page) {
            kprint("Allocated 4KB page at ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint_hex32_addr((uint32_t)(uintptr_t)page, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        }
        else {
            kprint("Out of memory!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!free ", 6) == 0) {
        uint32_t addr = parse_hex(cmd + 6);
        pmm_free_page((void*)(uintptr_t)addr);
        kprint("Freed page at ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_hex32_addr(addr & ~0xFFFU, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }

    // ===HEAP COMMANDS===
    else if (kstrcmp(cmd, "!heap") == 0) {
        print_heap_info();
    }
    else if (kstrncmp(cmd, "!kmalloc ", 9) == 0) {
        uint32_t sz = katoi(cmd + 9);
        void* ptr = kmalloc(sz);
        if (ptr) {
            kprint("kmalloc(", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint_uint(sz, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint(") -> ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint_hex32_addr((uint32_t)(uintptr_t)ptr, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        } else {
            kprint("kmalloc failed!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!kfree ", 7) == 0) {
        uint32_t addr = parse_hex(cmd+7);
        kfree((void*)(uintptr_t)addr);
        kprint("Freed heap block at ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        kprint_hex32_addr(addr, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    // ===FILES COMMANDS===
    else if (kstrcmp(cmd, "!ls") == 0) {
        tashfs_list();
    }
    else if (kstrncmp(cmd, "!touch ", 7) == 0) {
        const char* name = cmd + 7;
        while (*name == ' ') name++;
        int res = tashfs_create(name);
        if (res == 0) {
            kprint("Created file: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint(name, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        } else {
            kprint("Failed to create file (exists or full).\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!fwrite ", 8) == 0) {
        const char* p = cmd + 8;
        while (*p == ' ') p++;

        char filename[32];
        int i = 0;
        while (*p && *p != ' ' && i < 31) {
            filename[i++] = *p++;
        }
        filename[i] = '\0';

        while (*p == ' ') p++;
        if (filename[0] == '\0') {
            kprint("Usage: !fwrite <file> <text>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else if (tashfs_write(filename, p) == 0) {
            kprint("Saved to ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint(filename, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        } else {
            kprint("Write error!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!cat ", 5) == 0) {
        const char* name = cmd + 5;
        while (*name == ' ') name++;
        const char* text = tashfs_read(name);
        if (!text) {
            kprint("File not found.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            kprint(text, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!rm ", 4) == 0) {
        const char* name = cmd + 4;
        while (*name == ' ') name++;
        if (tashfs_delete(name) == 0) {
            kprint("Deleted: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint(name, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        } else {
            kprint("File not found.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!run ", 5) == 0) {
        const char* name = cmd + 5;
        while (*name == ' ') name++;
        const char* script = tashfs_read(name);
        if (!script) {
            kprint("Script not found.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            script_run(script);
        }
    }
    else if (kstrncmp(cmd, "!edit ", 6) == 0) {
        const char* name = cmd + 6;
        while (*name == ' ') name++;
        if (*name == '\0') {
            kprint("Usage: !edit <filename>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            editor_open(name);
        }
    }

    else if (kstrncmp(cmd, "!exec ", 6) == 0) {
        const char* name = cmd + 6;
        while (*name == ' ') name++;

        const char* bin_data = tashfs_read(name);
        uint32_t bin_size = tashfs_get_size(name);

        if (!bin_data || bin_size == 0) {
            kprint("Executable file not found or empty.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            uint32_t entry_point = 0;

            if (bin_size >= 4 && *(const uint32_t*)bin_data == ELF_MAGIC) {
                int err = elf_load((const uint8_t*)bin_data, bin_size, &entry_point);
                if (err != 0) {
                    kprint("Invalid or corrupted ELF32 binary!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
                } else {
                    last_app_key = 0;
                    app_running = 1;
                    enter_user_mode(entry_point, 0x0015F000);
                    app_running = 0;
                    last_app_key = 0;
                }
            } else {
                int len = kstrlen(name);
                if (len < 4 || name[len - 4] != '.' || name[len - 3] != 'b' || name[len - 2] != 'i' || name[len - 1] != 'n') {
                    kprint("Error: Not an ELF32 or .bin executable!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
                } else {
                    uint8_t* dst = (uint8_t*)0x00130000;
                    for (uint32_t i = 0; i < bin_size; i++) {
                        dst[i] = (uint8_t)bin_data[i];
                    }
                    last_app_key = 0;
                    app_running = 1;
                    enter_user_mode(0x00130000, 0x0015F000);
                    app_running = 0;
                    last_app_key = 0;
                }
            }
        }
    }
    // ===COMMANDS FOR WORK WITH ATA-DISK===
    else if (kstrcmp(cmd, "!diskinfo") == 0) {
        ata_print_info();
    }

    else if (kstrncmp(cmd, "!diskread ", 10) == 0) {
        int ok = 1;
        uint32_t lba = (uint32_t)script_eval_expr(cmd + 10, &ok);
        uint8_t sec[512];
        if (!ok || ata_read_sector(lba, sec) != 0) {
            kprint("Disk read error!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            for (int row = 0; row < 8; row++) {
                kprint_hex32_addr(lba * 512 + row * 16, VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
                kprint(": ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                for (int col = 0; col < 16; col++) {
                    kprint_hex8(sec[row * 16 + col], VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                    kputchar(' ', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                }
                kprint("| ", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
                for (int col = 0; col < 16; col++) {
                    uint8_t b = sec[row * 16 + col];
                    kputchar((b >= 32 && b <= 126) ? (char)b : '.', VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
                }
                kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            }
        }
    }

    else if (kstrncmp(cmd, "!diskpoke ", 10) == 0) {
        const char* p = cmd + 10;
        char tok1[32], tok2[32], tok3[32];
        int i = 0;

        while (*p == ' ') p++;
        i = 0; while (*p && *p != ' ' && i < 31) tok1[i++] = *p++;
        tok1[i] = '\0';

        while (*p == ' ') p++;
        i = 0; while (*p && *p != ' ' && i < 31) tok2[i++] = *p++;
        tok2[i] = '\0';

        while (*p == ' ') p++;
        i = 0; while (*p && *p != ' ' && i < 31) tok3[i++] = *p++;
        tok3[i] = '\0';

        int ok1 = 1, ok2 = 1, ok3 = 1;
        uint32_t lba = (uint32_t)script_eval_expr(tok1, &ok1);
        uint32_t offset = (uint32_t)script_eval_expr(tok2, &ok2);
        uint8_t val = (uint8_t)(script_eval_expr(tok3, &ok3) & 0xFF);

        if (tok1[0] == '\0' || tok2[0] == '\0' || tok3[0] == '\0' || !ok1 || !ok2 || !ok3 || offset >= 512) {
            kprint("Usage: !diskpoke <lba> <0..511> <byte>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            uint8_t sec[512];
            if (ata_read_sector(lba, sec) != 0) {
                kprint("Disk read error!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
            } else {
                sec[offset] = val;
                if (ata_write_sector(lba, sec) == 0) {
                    kprint("Patched disk sector ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
                    kprint_uint(lba, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                    kprint(" at offset ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
                    kprint_uint(offset, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                    kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                } else {
                    kprint("Disk write error!\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
                }
            }
        }
    }

    else if (kstrcmp(cmd, "!ps") == 0) {
        task_list();
    }
    else if (kstrcmp(cmd, "!bgdemo") == 0) {
        int pid = task_create("bg_counter", bg_demo_worker);
        if (pid > 0) {
            kprint("Started background task PID ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint_uint((uint32_t)pid, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        } else {
            kprint("Failed to create task.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
    }
    else if (kstrncmp(cmd, "!kill ", 6) == 0) {
        int ok = 1;
        int pid = script_eval_expr(cmd + 6, &ok);
        if (!ok || pid <= 0) {
            kprint("Usage: !kill <pid> (cannot kill PID 0)\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            task_kill(pid);
            kprint("Killed task PID ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
            kprint_uint((uint32_t)pid, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint("type 'Enter'\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        }
    }
    else if (kstrcmp(cmd, "!gfx") == 0) {
        gfx_enter_mode13h();

        for (int c = 0; c < 256; c++) {
            int col = c % 32;
            int row = c / 32;
            gfx_fill_rect(col * 10, row * 10, 10, 10, (uint8_t)c);
        }

        gfx_fill_rect(20, 100, 120, 70, 4);
        gfx_fill_rect(180, 100, 120, 70, 1);
        gfx_line(0, 90, 319, 199, 14);
        gfx_line(319, 90, 0, 199, 10);

        last_app_key = 0;
        app_running = 1;
        while (last_app_key == 0) {
            int mx = mouse_get_x(); int my = mouse_get_y();
            uint8_t btn = mouse_get_buttons();
            if (btn & 1) {
                gfx_fill_rect(mx, my, 3, 3, 14);
            } else if (btn & 2) {
                gfx_clear(0);
            } else {
                gfx_fill_rect(mx, my, 4, 4, 15);
            }
            sleep_ms(20);
        }
        app_running = 0;
        last_app_key = 0;

        gfx_exit_to_text();
        kprint("Returned from VGA mode 13h (320x200).\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    }


    else if (kstrncmp(cmd, "!vmem ", 6) == 0) {
        int ok = 1;
        uint32_t virt = (uint32_t)script_eval_expr(cmd + 6, &ok);
        if (!ok) {
            kprint("Usage: !vmem <virt_addr>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        }
        else {
            paging_print_info(virt);
        }
    }

    else if (kstrncmp(cmd, "!map ", 5) == 0) {
        const char* p = cmd + 5;
        char tok1[32], tok2[32];

        int i = 0;
        while (*p == ' ') p++;
        i = 0; while (*p && *p != ' ' && i < 31) tok1[i++] = *p++;
        tok1[i] = '\0';

        while (*p == ' ') p++;
        i = 0; while (*p && *p != ' ' && i < 31) tok2[i++] = *p++;
        tok2[i] = '\0';


        int ok1 = 1, ok2 = 1;
        uint32_t virt = (uint32_t)script_eval_expr(tok1, &ok1);
        uint32_t phys = (uint32_t)script_eval_expr(tok2, &ok2);

        if (tok1[0] == '\0' || tok2[0] == '\0' || !ok1 || !ok2) {
            kprint("Usage: !map <virt_addr> <phys_addr>\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        } else {
            paging_map_page(virt, phys, PAGE_PRESENT | PAGE_WRITE | PAGE_USER);
            kprint("Mapped virtual page -> physical page.\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            paging_print_info(virt);
        }
    }
    else if (kstrncmp(cmd, "!desktop ", 8) == 0 && (cmd[8] == '\0' || cmd[8] == ' ')) {
        vesa_enter_800x600();

        vesa_clear(0x1E1E2E);
        vesa_fill_rect(0, 568, 800, 32, 0x11111B);
        vesa_fill_rect(6, 572, 68, 24, 0x89B4FA);
        vesa_fill_rect(720, 572, 72, 24, 0x313244);

        vesa_fill_rect(140, 80, 520, 380, 0x313244);
        vesa_fill_rect(140, 80, 520, 26, 0x89B4FA);
        vesa_fill_rect(636, 85, 16, 16, 0xF38BA8);

        int old_x = mouse_get_x();
        int old_y = mouse_get_y();
        uint32_t under[12][12];

        for (int dy = 0; dy < 12; dy ++) {
            for (int dx = 0; dx < 12; dx++) {
                under[dy][dx] = 0x1E1E2E;
            }
        }
        last_app_key = 0;
        app_running = 1;
        while (last_app_key == 0) {
            int mx = mouse_get_x();
            int my = mouse_get_y();
            uint8_t btn = mouse_get_buttons();

            if ((btn & 1) && mx >= 636 && mx <= 652 && my >= 85 && my <= 101) {
                break;
            }

            vesa_fill_rect(old_x, old_y, 10, 10, 0x1E1E2E);
            vesa_fill_rect(mx, my, 10, 10, 0x000000);
            vesa_fill_rect(mx + 1, my + 1, 8, 8, 0xFFFFFF);

            old_x = mx;
            old_y = my;
            sleep_ms(15);
        }
        app_running = 0;
        last_app_key = 0;

        vesa_exit_to_text();
        kprint("Returned from tash desktop (800x600x32).\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    }
    // === SYSTEM COMMANDS ===
    else if (kstrcmp(cmd, "!reboot") == 0) {
        system_reboot();
    }
    else if (kstrcmp(cmd, "!shutdown") == 0) {
        system_shutdown();
    }
    else if (kstrcmp(cmd, "!panic") == 0) {
        volatile int a = 1;
        volatile int b = 0;
        volatile int c = a / b;
        (void)c;
    }
    else {
        kprint("Unknown command: ", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        kprint(cmd, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
}
