bits 32

global load_idt
global irq1_stub
extern keyboard_handler_main

global irq12_stub
extern mouse_handler_main

extern timer_handler_main
extern schedule
global irq0_stub

extern syscall_handler_main
global syscall_stub

extern tss_set_kernel_stack
global gdt_flush
global tss_flush
global enter_user_mode
global exit_user_mode

section .bss
saved_kernel_esp: resd 1

section .text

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

irq12_stub:
    pusha
    call mouse_handler_main
    popa
    iret

syscall_stub:
    pusha
    push esp
    call syscall_handler_main
    add esp, 4
    popa
    iret

gdt_flush:
    mov eax, [esp + 4]
    lgdt [eax]
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    jmp 0x08:.flush_cs
.flush_cs:
    ret

tss_flush:
    mov ax, 0x2B
    ltr ax
    ret

; void enter_user_mode(uint32_t entry_point, uint32_t user_stack)
enter_user_mode:
    push ebp
    push ebx
    push esi
    push edi

    mov [saved_kernel_esp], esp

    push esp
    call tss_set_kernel_stack
    add esp, 4

    mov eax, [esp + 20]
    mov ebx, [esp + 24]

    cli
    mov cx, 0x23
    mov ds, cx
    mov es, cx
    mov fs, cx
    mov gs, cx

    push 0x23
    push ebx
    pushfd
    pop edx
    or edi, 0x200
    push edx
    push 0x1B
    push eax
    iret

exit_user_mode:
    cli
    mov ax, 0x10
    mov dx, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov esp, [saved_kernel_esp]
    pop edi
    pop esi
    pop ebx
    pop ebp
    sti
    ret
