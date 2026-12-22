# Tash Kernel (x86 32-bit)

## ENG
**Tash** (meaning "stone" in Bashkir) is a small 32-bit monolithic x86 kernel written from scratch in pure C (`-ffreestanding -nostdlib`) and NASM assembly without any standard libraries.

I'm building this project to get hands-on experience with how bare-metal hardware works without an OS: interrupts, memory management, raw sector-level disk I/O, multitasking, and running compiled user binaries. Basically, it's a sandbox for testing low-level ideas before building my main Rust-based OS, **Ulaiv**.

---

### What's Working So Far

* **Boot & CPU:** Boots via Multiboot 1 into 32-bit Protected Mode. Sets up the Interrupt Descriptor Table (IDT), remaps the 8259 PIC, and catches all 32 CPU exceptions (dividing by zero or running `!panic` triggers a Kernel Panic screen with a register dump).
* **Timers, Clock & Hardware:** 100 Hz PIT system timer, real-time clock reading from CMOS/RTC, CPU detection via `CPUID`, power control (keyboard-controller reset and ACPI shutdown), and a PC Speaker driver.
* **Memory Management:** Parses the bootloader memory map, implements a bitmap-based Physical Memory Manager (PMM) with 4 KB pages, and provides a dynamic kernel heap (`kmalloc` / `kfree`) with adjacent free-block coalescing.
* **Disk & File System (TashFS):** ATA PIO hard drive driver capable of reading and writing 512-byte sectors via I/O ports `0x1F0–0x1F7`. Files and directory entries are automatically synced to `disk.img` and persist across reboots.
* **Terminal, Editor & Scripting:** 80×25 VGA text console with scrolling and a hardware cursor, PS/2 keyboard driver with arrow-key command history, a full-screen text editor (`!edit`, save and exit with `Esc`), and a `.sh` script runner supporting variables, conditionals, and loops.
* **User Programs & Multitasking:** `int 0x80` syscall interface (`apps/tash_sdk.h`) and flat binary execution (`!exec`). A spinning 3D wireframe cube (`cube.bin`), and a playable console Snake game (`snake.bin`). Includes preemptive Round-Robin multitasking driven by the PIT timer (`!bgdemo`, `!ps`, `!kill`).
* **GFX pixel graphics** Pixel graphics has been added, and doom.bin has been switched to 2.5D mode (to test the pixel graphics, type the command '!gfx').
* **User Mode and ELF:**
* **Physical and virtual memory (paging):**
* **Doom update**
---

### Project Structure

```text
tash_kernel/
├── apps/          # External programs (NASM & C) + int 0x80 SDK
├── include/       # Kernel header files
├── src/           # Core kernel source files
├── linker.ld      # Linker script
└── Makefile       # Builds the kernel, apps, and disk image
```

---

### Terminal Commands

All commands start with `!`:

* **System & Info:** `!help`, `!clear`, `!write <text>`, `!fetch`, `!time`, `!uptime`, `!cpuinfo`, `!meminfo`
* **Memory (RAM):**
  * `!pmm`, `!alloc`, `!free <addr>` — manage 4 KB physical pages
  * `!heap`, `!kmalloc <bytes>`, `!kfree <addr>` — allocate and free kernel heap blocks
  * `!hexdump <addr>`, `!poke <addr> <byte>` — inspect and patch raw bytes directly in RAM
* **Hard Drive (ATA):**
  * `!diskinfo` — show attached drive info
  * `!diskread <sector>` — dump a disk sector in hex
  * `!diskpoke <sector> <offset> <byte>` — patch a single byte on disk
* **Files & Scripts (TashFS):**
  * `!ls`, `!touch <file>`, `!fwrite <file> <text>`, `!cat <file>`, `!rm <file>`
  * `!edit <file>` — open a file in the text editor (`Esc` to save & exit)
  * `!run <file>` — run a script (supports `$variables`, `!if`/`!endif`, `!repeat`/`!end`)
  * `!set`, `!vars`, `!calc`, `!wait <ms>` — script variables, math evaluator, and delays
* **Programs & Tasks:**
  * `!exec <file>` — run a compiled binary (`cube.bin`, `snake.bin`)
  * `!ps`, `!bgdemo`, `!kill <pid>` — list tasks and spawn/kill a background worker
* **Hardware & Tests:** `!reboot`, `!shutdown`, `!panic`
* **GFX pixel graphics** '!gfx'
---

### Build & Run

You'll need `nasm`, `gcc` (with `-m32` support), `make`, `xxd`, and `qemu-system-i386`. On Arch / CachyOS:

```bash
sudo pacman -S nasm gcc make qemu-system-i386 xxd
```

Build and boot in QEMU:

```bash
make run
```

The `Makefile` automatically compiles the apps in `apps/`, creates a blank 10 MB `disk.img` drive image, and boots the kernel.

---

### Roadmap

* **v0.6 — Graphical User Interface (GUI) & PS/2 Mouse:**
  * Implement a PS/2 mouse driver (`IRQ12`) with hardware/software cursor rendering.
  * Switch to high-resolution true-color graphics via VESA VBE linear framebuffer and build a basic window manager.
* **v0.7 — Sound & Audio Visualization:**
  * Add PCI bus enumeration and a sound card driver (`Sound Blaster 16` / `AC'97`) with runtime device selection.
  * Add microphone input support and a real-time FFT spectrogram app capable of revealing hidden `TASH` patterns in audio files.
* **v0.8 — Per-Process Virtual Memory & File System:**
  * Give each process its own isolated Page Directory (`CR3`).
  * Add nested directories to `TashFS` and read/write support for standard `FAT32` volumes.
* **v0.9 — Networking & Ulaiv Rust Port:**
  * Implement a NIC driver (`RTL8139` or `E1000` in QEMU) and a minimal `ARP / IPv4 / ICMP` network stack (`!ping`).
  * Port the proven kernel architecture to the main Rust-based **Ulaiv** OS project.
