bits 32

start:
    pusha

    call get_eip

get_eip:
    pop esi
    mov eax, 1
    lea ebx, [esi + (msg1 - get_eip)]
    int 0x80

    mov eax, 3
    mov ebx, 500
    int 0x80

    mov eax, 1
    lea ebx, [esi + (msg2 - get_eip)]
    int 0x80

    popa
    ret

msg1: db "Hello from compiled x86 Machine code!", 10, 0
msg2: db "syscall int0x80 works perfectly!", 10, 0
