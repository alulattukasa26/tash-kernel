#include "tash_sdk.h"

static const char* msg = "Hello from real ELF32 binary at 0x08048000 in Ring 3!\n";
static int bss_check_array[16]; // Проверка, что ELF Loader правильно занулил секцию .bss

void _start(void) {
    sys_print_color(msg, 11, 0); // Голубой текст

    if (bss_check_array[0] == 0 && bss_check_array[15] == 0) {
        sys_print_color("ELF .bss section zeroed properly!\n", 10, 0); // Зелёный текст
    }

    sys_exit();
}
