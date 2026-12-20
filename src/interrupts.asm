bits 32

global load_idt
global irq1_stub
extern keyboard_handler_main

extern timer_handler_main
extern schedule
global irq0_stub

extern syscall_handler_main
global syscall_stub

load_idt:
    mov edx, [esp + 4]
    lidt [edx]
    ret

irq1_stub:
    pusha
    call keyboard_handler_main
    popa
    iretd

irq0_stub:
    pusha
    call timer_handler_main

    push esp
    call schedule
    mov esp, eax

    popa
    iret

syscall_stub:
    pusha
    push esp
    call syscall_handler_main
    add esp, 4
    popa
    iret
