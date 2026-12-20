#ifndef TASHFS_H
#define TASHFS_H

#include <stdint.h>

void tashfs_init(void);
int tashfs_create(const char* name);
int tashfs_write(const char* name, const char* content);
const char* tashfs_read(const char* name);
int tashfs_delete(const char* name);
void tashfs_list(void);

int tashfs_write_bin(const char* name, const uint8_t* data, uint32_t size);
uint32_t tashfs_get_size(const char* name);

#endif
