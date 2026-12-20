#include "../include/cmos.h"
#include "../include/ports.h"
#include "../include/vga.h"

#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71

static int get_update_in_progress_flag(void) {
    outb(CMOS_ADDR, 0x0A);
    return (inb(CMOS_DATA) & 0X80);
}

static uint8_t get_rtc_register(int reg) {
    outb(CMOS_ADDR, reg);
    return inb(CMOS_DATA);
}

void cmos_read_time(rtc_time_t* t) {
    uint8_t last_second, last_minute, last_hour, last_day, last_month, last_year;
    uint8_t registerB;

    while (get_update_in_progress_flag());
    t->second = get_rtc_register(0x00);
    t->minute = get_rtc_register(0x02);
    t->hour   = get_rtc_register(0x04);
    t->day    = get_rtc_register(0x07);
    t->month  = get_rtc_register(0x08);
    t->year   = get_rtc_register(0x09);

    do {
        last_second = t->second;
        last_minute = t->minute;
        last_hour   = t->hour;
        last_day    = t->day;
        last_month  = t->month;
        last_year   = (uint8_t)t->year;

        while (get_update_in_progress_flag());
        t->second = get_rtc_register(0x00);
        t->minute = get_rtc_register(0x02);
        t->hour   = get_rtc_register(0x04);
        t->day    = get_rtc_register(0x07);
        t->month  = get_rtc_register(0x08);
        t->year   = get_rtc_register(0x09);
    } while ((last_second != t->second) || (last_minute != t->minute) ||
            (last_hour != t->hour)     || (last_day != t->day) ||
            (last_month != t->month)   || (last_year != (uint8_t)t->year));
    registerB = get_rtc_register(0x0B);

    if(!(registerB & 0x04)) {
        t->second = (t->second & 0x0F) + ((t->second / 16) * 10);
        t->minute = (t->minute & 0x0F) + ((t->minute / 16) * 10);
        t->hour   = ((t->hour & 0x0F) + (((t->hour & 0x70) / 16) * 10)) | (t->hour & 0x80);
        t->day    = (t->day & 0x0F) + ((t->day / 16) * 10);
        t->month  = (t->month & 0x0F) + ((t->month / 16) * 10);
        t->year   = (t->year & 0x0F) + ((t->year / 16) * 10);
    }
    if(!(registerB & 0x02) && (t->hour & 0x80)) {
        t->hour = ((t-> hour & 0x7F) + 12) % 24;
    }
    t->year += 2000;
}

static void kprint_two_digits(uint8_t val, uint8_t fg, uint8_t bg) {
    kputchar('0' + (val / 10), fg, bg);
    kputchar('0' + (val % 10), fg, bg);
}

static void kprint_year(uint16_t year, uint8_t fg, uint8_t bg) {
    kputchar('0' + ((year / 1000) % 10), fg, bg);
    kputchar('0' + ((year / 100) % 10), fg, bg);
    kputchar('0' + ((year / 10) % 10), fg, bg);
    kputchar('0' + (year % 10), fg, bg);
}

void kprint_time(void) {
    rtc_time_t t;
    cmos_read_time(&t);

    kprint("RTC Time (UTC): ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    kprint_two_digits(t.day, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kputchar('.', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_two_digits(t.month, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kputchar('.', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_year(t.year, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kputchar(' ', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_two_digits(t.hour, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kputchar(':', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_two_digits(t.minute, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kputchar(':', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    kprint_two_digits(t.second, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}
