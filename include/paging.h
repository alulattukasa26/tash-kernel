#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>

#define PAGE_PRESENT    0x1
#define PAGE_WRITE      0x2
#define PAGE_USER       0x4

void paging_init(void);
void paging_map_page(uint32_t virt, uint32_t phys, uint32_t flags);
uint32_t paging_get_phys(uint32_t virt);
void paging_print_info(uint32_t virt);

#endif
