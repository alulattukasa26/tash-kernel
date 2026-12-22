bits 32

MAGIC    equ 0x1BADB002
FLAGS    equ 0x06               ; bit 1 (mem_info) + bit 2 (video mode VESA VBE)
CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot
align 4
    dd 0x1BADB002
    dd 0x02 ; mem info
    dd -(0x1BADB002 + 0x02)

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
    push ebx        ; second arg: ptr on multiboot_info_t
    push eax        ; first arg: magic 0x2BADB002
    call kmain

.hang:
    cli
    hlt
    jmp .hang
