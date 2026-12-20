#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdint.h>

typedef struct {
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
} __attribute__((packed)) syscall_regs_t;

void syscall_init(void);
void syscall_handler_main(syscall_regs_t* regs);

#endif
