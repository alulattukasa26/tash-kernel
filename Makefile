ASM = nasm
CC = gcc
LD = ld
QEMU = qemu-system-i386

ASMFLAGS = -f elf32
CFLAGS = -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -Iinclude -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld
QEMUFLAGS = -kernel tash.bin -hda disk.img -usb -device usb-tablet

OBJS = build/boot.asm.o build/interrupts.asm.o build/isr.asm.o build/kernel.c.o build/idt.c.o build/keyboard.c.o build/kcommands.c.o build/isr.c.o build/cmos.c.o build/power.c.o build/cpuid.c.o build/timer.c.o build/mem.c.o build/speaker.c.o build/pmm.c.o build/heap.c.o build/tashfs.c.o build/editor.c.o build/script.c.o build/syscall.c.o build/ata.c.o build/task.c.o build/gfx.c.o build/paging.c.o build/gdt.c.o build/elf.c.o build/mouse.c.o build/vesa.c.o

all: include/cube_app.h include/snake_app.h include/doom_app.h include/blackhole_app.h include/elftest_app.h disk.img tash.bin

disk.img:
	dd if=/dev/zero of=disk.img bs=1M count=10

include/cube_app.h: apps/cube.c
	@mkdir -p build
	$(CC) -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -O1 -c apps/cube.c -o build/cube.o
	$(LD) -m elf_i386 -Ttext=0x00130000 --section-start=.rodata=0x00130800 -e _start --oformat binary build/cube.o -o build/cube.bin
	xxd -i build/cube.bin > include/cube_app.h

include/snake_app.h: apps/snake.c apps/tash_sdk.h
	@mkdir -p build
	$(CC) -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -O1 -c apps/snake.c -o build/snake.o
	$(LD) -m elf_i386 -Ttext=0x00130000 --section-start=.rodata=0x00130C00 -e _start --oformat binary build/snake.o -o build/snake.bin
	xxd -i build/snake.bin > include/snake_app.h

include/doom_app.h: apps/doom.c apps/tash_sdk.h
	@mkdir -p build
	$(CC) -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -O1 -c apps/doom.c -o build/doom.o
	$(LD) -m elf_i386 -Ttext=0x00130000 --section-start=.rodata=0x00130D00 -e _start --oformat binary build/doom.o -o build/doom.bin
	xxd -i build/doom.bin > include/doom_app.h

include/blackhole_app.h: apps/blackhole.c apps/tash_sdk.h
	@mkdir -p build
	$(CC) -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -O1 -c apps/blackhole.c -o build/blackhole.o
	$(LD) -m elf_i386 -Ttext=0x00130000 --section-start=.rodata=0x00130A00 -e _start --oformat binary build/blackhole.o -o build/blackhole.bin
	xxd -i build/blackhole.bin > include/blackhole_app.h

include/elftest_app.h: apps/elftest.c apps/tash_sdk.h
	@mkdir -p build
	$(CC) -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -O1 -c apps/elftest.c -o build/elftest.o
	$(LD) -m elf_i386 -Ttext=0x08048000 -e _start build/elftest.o -o build/elftest.elf
	xxd -i build/elftest.elf > include/elftest_app.h

tash.bin: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

build/%.asm.o: src/%.asm
	@mkdir -p build
	$(ASM) $(ASMFLAGS) $< -o $@

build/%.c.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	$(QEMU) $(QEMUFLAGS)

clean:
	rm -rf build tash.bin include/cube_app.h include/snake_app.h include/doom_app.h include/blackhole_app.h include/elftest_app.h
