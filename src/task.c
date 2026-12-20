#include "../include/task.h"
#include "../include/heap.h"
#include "../include/vga.h"

#define MAX_TASKS 8
#define TASK_STACK_SIZE 4096

typedef struct {
    int id;
    char name[24];
    uint32_t esp;
    uint8_t* stack_base;
    uint8_t active;
} task_t;

static task_t tasks[MAX_TASKS];
static int current_task = 0;
static int tasking_enabled = 0;

extern int editor_is_active(void);
extern volatile int app_running;
extern int cursor_x, cursor_y;

static void tk_strcpy(char* dst, const char* src, int max_len) {
    int i = 0;
    while (src[i] != '\0' && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void tk_print_u32(uint32_t n, uint8_t fg, uint8_t bg) {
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

void tasking_init(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        tasks[i].id = i;
        tasks[i].active = 0;
        tasks[i].esp = 0;
        tasks[i].stack_base = 0;
        tasks[i].name[0] = '\0';
    }

    tk_strcpy(tasks[0].name, "kernel_shell", 24);
    tasks[0].active = 1;
    current_task = 0;
    tasking_enabled = 1;
}

int task_create(const char* name, void (*entry)(void)) {
    __asm__ volatile ("cli");

    int slot = -1;
    for (int i = 1; i < MAX_TASKS; i++) {
        if (!tasks[i].active) {
            slot = i;
            break;
        }
    }

    if (slot == -1) {
        __asm__ volatile ("sti");
        return -1;
    }

    uint8_t* stack = (uint8_t*)kmalloc(TASK_STACK_SIZE);
    if (!stack) {
        __asm__ volatile ("sti");
        return -2;
    }

    uint32_t* sp = (uint32_t*)(stack + TASK_STACK_SIZE);

    *(--sp) = 0x00000202;                // EFLAGS
    *(--sp) = 0x08;                      // CS
    *(--sp) = (uint32_t)(uintptr_t)entry;// EIP

    for (int r = 0; r < 8; r++) {
        *(--sp) = 0;
    }

    tk_strcpy(tasks[slot].name, name, 24);
    tasks[slot].stack_base = stack;
    tasks[slot].esp = (uint32_t)(uintptr_t)sp;
    tasks[slot].active = 1;

    __asm__ volatile ("sti");
    return slot;
}

void task_kill(int id) {
    if (id <= 0 || id >= MAX_TASKS) return;

    __asm__ volatile ("cli");
    if (tasks[id].active) {
        tasks[id].active = 0;
        if (tasks[id].stack_base) {
            kfree(tasks[id].stack_base);
            tasks[id].stack_base = 0;
        }
        int saved_x = cursor_x;
        int saved_y = cursor_y;
        kprint_at("          ", 70, 0, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        cursor_x = saved_x;
        cursor_y = saved_y;
        update_cursor(cursor_x, cursor_y);
    }
    __asm__ volatile ("sti");
}

void task_list(void) {
    kprint("Active Tasks (Multitasking):\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].active) {
            kprint("  PID ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            tk_print_u32(tasks[i].id, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kprint(": ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint(tasks[i].name, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kprint(" [RUNNING]\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        }
    }
}

uint32_t schedule(uint32_t current_esp) {
    if (!tasking_enabled) {
        return current_esp;
    }

    if (editor_is_active() || app_running) {
        return current_esp;
    }
    tasks[current_task].esp = current_esp;

    int next = current_task;
    for (int i = 0; i < MAX_TASKS; i++) {
        next = (next + 1) % MAX_TASKS;
        if (tasks[next].active) {
            current_task = next;
            break;
        }
    }

    return tasks[current_task].esp;
}
