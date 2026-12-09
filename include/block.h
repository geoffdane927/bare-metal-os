#ifndef NOVA_BLOCK_H
#define NOVA_BLOCK_H
#include <stdint.h>
typedef struct block_device {
    const char *name;
    uint32_t sector_size;
    uint64_t sector_count;
    int (*read)(uint64_t lba,uint32_t sectors,void *buffer);
    int (*write)(uint64_t lba,uint32_t sectors,const void *buffer);
} block_device_t;
int block_register(const block_device_t *device);
const block_device_t *block_primary(void);
int block_read(uint64_t lba,uint32_t sectors,void *buffer);
int block_write(uint64_t lba,uint32_t sectors,const void *buffer);
void block_self_test(void);
#endif
