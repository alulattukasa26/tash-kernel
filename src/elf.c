#include "../include/elf.h"
#include "../include/paging.h"
#include "../include/pmm.h"
#include <stdint.h>

int elf_load(const uint8_t *data, uint32_t size, uint32_t *out_entry) {
    if (!data || size < sizeof(elf32_ehdr_t)) return -1;

    const elf32_ehdr_t* ehdr = (const elf32_ehdr_t*)data;

    if (ehdr->magic != ELF_MAGIC) return -2;
    if (ehdr->bits != 1 || ehdr->endian != 1) return -3;
    if (ehdr->type != ET_EXEC || ehdr->machine != EM_386) return -4;

    if (ehdr->phoff + (uint32_t)ehdr->phnum * sizeof(elf32_phdr_t) > size) {
        return -5;
    }

    const elf32_phdr_t* phdrs = (const elf32_phdr_t*)(data + ehdr->phoff);

    for (uint16_t i = 0; i < ehdr->phnum; i++) {
        if (phdrs[i].type != PT_LOAD) continue;
        if (phdrs[i].offset + phdrs[i].filesz > size) return -6;
        if (phdrs[i].memsz == 0) continue;

        uint32_t start_page = phdrs[i].vaddr & 0xFFFFF000;
        uint32_t end_page   = (phdrs[i].vaddr + phdrs[i].memsz + 0xFFF) & 0xFFFFF000;

        for (uint32_t page = start_page; page < end_page; page += 4096) {
            if (page < 0x00130000 || page >= 0x00160000) {
                uint32_t phys = paging_get_phys(page);
                if (phys == 0xFFFFFFFF) {
                    void* new_phys = pmm_alloc_page();
                    if (!new_phys) return -7;
                    phys = (uint32_t)(uintptr_t)new_phys;
                }
                paging_map_page(page, phys, PAGE_PRESENT | PAGE_WRITE | PAGE_USER);
            }
        }

        uint8_t* dst = (uint8_t*)(uintptr_t)phdrs[i].vaddr;
        const uint8_t* src = data + phdrs[i].offset;
        for (uint32_t b = 0; b < phdrs[i].filesz; b++) {
            dst[b] = src[b];
        }

        for (uint32_t b = phdrs[i].filesz; b < phdrs[i].memsz; b++) {
            dst[b] = 0;
        }
    }
    *out_entry = ehdr->entry;
    return 0;
}
