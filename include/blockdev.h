#ifndef NOVA_BLOCKDEV_H
#define NOVA_BLOCKDEV_H
#include <stdint.h>
#include <stddef.h>
typedef struct block_device block_device_t;
typedef int (*blockdev_read_fn)(block_device_t *,uint64_t,uint32_t,void *);
typedef int (*blockdev_write_fn)(block_device_t *,uint64_t,uint32_t,const void *);
struct block_device {
    char name[16];
    uint32_t sector_size;
    uint64_t sector_count;
    void *private_data;
    blockdev_read_fn read;
    blockdev_write_fn write;
};
int blockdev_register(block_device_t *device);
block_device_t *blockdev_get(const char *name);
size_t blockdev_count(void);
int blockdev_read(block_device_t *device,uint64_t lba,uint32_t count,void *buffer);
int blockdev_write(block_device_t *device,uint64_t lba,uint32_t count,const void *buffer);
void blockdev_self_test(void);
#endif
