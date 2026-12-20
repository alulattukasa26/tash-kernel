bits 32     ; генерим 32-битный код

section .multiboot
align 4
    dd 0x1BADB002 ; магическое число
    dd 0x00 ; флаги
    dd -(0x1BADB002 + 0x00) ; контроль. сумма

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kmain

_start:
    mov esp, stack_top
    push ebx        ; second arg: magic 0x2BADB002
    push eax        ; first arg: ptr on multiboot_info_t
    call kmain

.hang:
    cli
    hlt
    jmp .hang
