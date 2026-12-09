#include "kernel.h"
#include "blockdev.h"
#define BLOCKDEV_MAX 8
static block_device_t *devices[BLOCKDEV_MAX];
static size_t device_count;
int blockdev_register(block_device_t *device){
    if(!device||!device->name[0]||!device->sector_size||!device->sector_count||!device->read)return -1;
    if(device_count>=BLOCKDEV_MAX||blockdev_get(device->name))return -1;
    devices[device_count++]=device;
    serial_write("Block device registered: ");serial_write(device->name);serial_putc('\n');
    return 0;
}
block_device_t *blockdev_get(const char *name){
    if(!name)return 0;
    for(size_t i=0;i<device_count;i++)if(strcmp(devices[i]->name,name)==0)return devices[i];
    return 0;
}
size_t blockdev_count(void){return device_count;}
int blockdev_read(block_device_t *device,uint64_t lba,uint32_t count,void *buffer){
    if(!device||!buffer||!count||lba>=device->sector_count||count>device->sector_count-lba)return -1;
    return device->read(device,lba,count,buffer);
}
int blockdev_write(block_device_t *device,uint64_t lba,uint32_t count,const void *buffer){
    if(!device||!device->write||!buffer||!count||lba>=device->sector_count||count>device->sector_count-lba)return -1;
    return device->write(device,lba,count,buffer);
}
