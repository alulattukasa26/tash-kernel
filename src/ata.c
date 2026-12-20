#include "../include/ata.h"
#include "../include/ports.h"
#include "../include/vga.h"

#define ATA_DATA        0x1F0
#define ATA_ERROR       0x1F1
#define ATA_SEC_COUNT   0x1F2
#define ATA_LBA_LOW     0x1F3
#define ATA_LBA_MID     0x1F4
#define ATA_LBA_HIGH    0x1F5
#define ATA_DRIVE_HEAD  0x1F6
#define ATA_STATUS      0x1F7
#define ATA_COMMAND     0x1F7

#define ATA_SR_BSY      0x80
#define ATA_SR_DRQ      0x08
#define ATA_SR_ERR      0x01

#define ATA_CMD_READ    0x20
#define ATA_CMD_WRITE   0x30
#define ATA_CMD_FLUSH   0xE7
#define ATA_CMD_IDENT   0xEC

static int ata_present = 0;
static uint32_t total_sectors = 0;

static void ata_wait_bsy(void) {
    while (inb(ATA_STATUS) & ATA_SR_BSY);
}

static int ata_wait_drq(void) {
    while (1) {
        uint8_t status = inb(ATA_STATUS);
        if (status & ATA_SR_ERR) return -1;
        if (!(status & ATA_SR_BSY) && (status & ATA_SR_DRQ)) return 0;
    }
}

int ata_init(void) {
    outb(ATA_DRIVE_HEAD, 0xA0);
    outb(ATA_SEC_COUNT, 0);
    outb(ATA_LBA_LOW, 0);
    outb(ATA_LBA_MID, 0);
    outb(ATA_LBA_HIGH, 0);
    outb(ATA_COMMAND, ATA_CMD_IDENT);

    uint8_t status = inb(ATA_STATUS);
    if (status == 0) {
        ata_present = 0;
        return 0;
    }
    ata_wait_bsy();
    if (inb(ATA_LBA_MID) != 0 || inb(ATA_LBA_HIGH) != 0) {
        ata_present = 0;
        return 0;
    }
    if (ata_wait_drq() != 0) {
        ata_present = 0;
        return 0;
    }

    uint16_t ident[256];
    for (int i = 0; i < 256; i++) {
        ident[i] = inw(ATA_DATA);
    }

    total_sectors = ((uint32_t)ident[61] << 16) | ident[60];
    ata_present = 1;
    return 1;
}

int ata_read_sector(uint32_t lba, uint8_t* buffer) {
    if (!ata_present) return -1;

    ata_wait_bsy();
    outb(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_SEC_COUNT, 1);
    outb(ATA_LBA_LOW,  (uint8_t)(lba & 0xFF));
    outb(ATA_LBA_MID,  (uint8_t)((lba >> 8) & 0xFF));
    outb(ATA_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_COMMAND, ATA_CMD_READ);

    if (ata_wait_drq() != 0) return -2;

    uint16_t* ptr = (uint16_t*)buffer;
    for (int i = 0; i < 256; i++) {
        ptr[i] = inw(ATA_DATA);
    }
    return 0;
}

int ata_write_sector(uint32_t lba, const uint8_t* buffer) {
    if (!ata_present) return -1;

    ata_wait_bsy();
    outb(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_SEC_COUNT, 1);
    outb(ATA_LBA_LOW,  (uint8_t)(lba & 0xFF));
    outb(ATA_LBA_MID,  (uint8_t)((lba >> 8) & 0xFF));
    outb(ATA_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_COMMAND, ATA_CMD_WRITE);

    if (ata_wait_drq() != 0) return -2;

    const uint16_t* ptr = (const uint16_t*)buffer;
    for (int i = 0; i < 256; i++) {
        outw(ATA_DATA, ptr[i]);
    }

    outb(ATA_COMMAND, ATA_CMD_FLUSH);
    ata_wait_bsy();
    return 0;
}

static void ata_print_u32(uint32_t n, uint8_t fg, uint8_t bg) {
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

void ata_print_info(void) {
    if (!ata_present) {
        kprint("ATA Primary Master: Not Detected.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        return;
    }
    kprint("ATA Primary Master: Detected\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint("  Sectors: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    ata_print_u32(total_sectors, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint(" (", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    ata_print_u32((total_sectors * 512) >> 10, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kprint(" KB)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}
