#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

#define KEY_UP 0x11
#define KEY_DOWN 0x12

char scancode_to_ascii(uint8_t scancode);

#endif
