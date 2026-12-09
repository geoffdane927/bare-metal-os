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
    uint64_t flags=irq_save();
    if(!device||!buffer||!count||lba>=device->sector_count||count>device->sector_count-lba){irq_restore(flags);return -1;}
    int result=device->read(device,lba,count,buffer);
    irq_restore(flags);
    return result;
}
int blockdev_write(block_device_t *device,uint64_t lba,uint32_t count,const void *buffer){
    uint64_t flags=irq_save();
    if(!device||!device->write||!buffer||!count||lba>=device->sector_count||count>device->sector_count-lba){irq_restore(flags);return -1;}
    int result=device->write(device,lba,count,buffer);
    irq_restore(flags);
    return result;
}

void blockdev_self_test(void){
    block_device_t *device=blockdev_get("hda");
    if(!device){log_warn("No ATA block device detected; persistent disk unavailable.");return;}
    if(device->sector_size!=512||device->sector_count<=16){log_warn("Disk geometry is unsupported for the sector self-test.");return;}
    uint8_t superblock[512];
    if(blockdev_read(device,0,1,superblock)!=0){log_warn("Cannot inspect disk before self-test.");return;}
    bool blank=true;
    for(size_t i=0;i<sizeof(superblock);i++)if(superblock[i]){blank=false;break;}
    static const char novafs_magic[7]="NOVAFS1";
    if(!blank){
        if(memcmp(superblock,novafs_magic,sizeof(novafs_magic))==0)
            log_info("Existing NovaFS disk found; skipping destructive block self-test.");
        else
            log_warn("Unknown disk format found; skipping destructive block self-test.");
        return;
    }
    uint8_t written[512],readback[512];
    for(size_t i=0;i<sizeof(written);i++)written[i]=(uint8_t)(i*37U+0x5aU);
    if(blockdev_write(device,device->sector_count-1,1,written)!=0||blockdev_read(device,device->sector_count-1,1,readback)!=0)
        panic("ATA block device read/write self-test I/O failed");
    if(memcmp(written,readback,sizeof(written))!=0)
        panic("ATA block device read/write self-test mismatch");
    log_info("ATA block device sector read/write self-test passed (blank disk; final sector reserved).");
}
