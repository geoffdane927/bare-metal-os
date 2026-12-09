#ifndef NOVA_BOOT_H
#define NOVA_BOOT_H
#include "kernel.h"
struct limine_memmap_response *boot_memmap(void);
uint64_t boot_hhdm(void);
struct limine_framebuffer *boot_framebuffer(void);
#endif
