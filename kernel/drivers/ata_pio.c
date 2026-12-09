#include "kernel.h"
#include "blockdev.h"
#define ATA_DATA 0x1f0
#define ATA_SECCOUNT 0x1f2
#define ATA_LBA0 0x1f3
#define ATA_LBA1 0x1f4
#define ATA_LBA2 0x1f5
#define ATA_DRIVE 0x1f6
#define ATA_STATUS 0x1f7
#define ATA_COMMAND 0x1f7
#define ATA_ALTSTATUS 0x3f6
#define ATA_BSY 0x80
#define ATA_DRQ 0x08
#define ATA_ERR 0x01
static block_device_t primary_master;
static inline void outb(uint16_t port,uint8_t value){__asm__ volatile("outb %0,%1"::"a"(value),"Nd"(port));}
static inline uint8_t inb(uint16_t port){uint8_t value;__asm__ volatile("inb %1,%0":"=a"(value):"Nd"(port));return value;}
static inline void outw(uint16_t port,uint16_t value){__asm__ volatile("outw %0,%1"::"a"(value),"Nd"(port));}
static inline uint16_t inw(uint16_t port){uint16_t value;__asm__ volatile("inw %1,%0":"=a"(value):"Nd"(port));return value;}
static void ata_delay(void){for(int i=0;i<4;i++)(void)inb(ATA_ALTSTATUS);}
static int ata_wait(bool need_drq){
    for(uint32_t i=0;i<1000000;i++){
        uint8_t status=inb(ATA_STATUS);
        if(status==0||status==0xff)return -1;
        if(!(status&ATA_BSY)){
            if(status&ATA_ERR)return -1;
            if(!need_drq||(status&ATA_DRQ))return 0;
        }
    }
    return -1;
}
static int ata_transfer_read(block_device_t *dev,uint64_t lba,uint32_t count,void *buffer){
    (void)dev;
    if(lba+count>primary_master.sector_count||lba+count>0x10000000ULL)return -1;
    uint16_t *words=(uint16_t *)buffer;
    for(uint32_t s=0;s<count;s++,lba++){
        if(ata_wait(false)!=0)return -1;
        outb(ATA_DRIVE,(uint8_t)(0xe0|((lba>>24)&0x0f)));ata_delay();
        outb(ATA_SECCOUNT,1);outb(ATA_LBA0,(uint8_t)lba);outb(ATA_LBA1,(uint8_t)(lba>>8));outb(ATA_LBA2,(uint8_t)(lba>>16));
        outb(ATA_COMMAND,0x20);
        if(ata_wait(true)!=0)return -1;
        for(uint32_t i=0;i<256;i++)*words++=inw(ATA_DATA);
        if(ata_wait(false)!=0)return -1;
    }
    return 0;
}
static int ata_transfer_write(block_device_t *dev,uint64_t lba,uint32_t count,const void *buffer){
    (void)dev;
    if(lba+count>primary_master.sector_count||lba+count>0x10000000ULL)return -1;
    const uint16_t *words=(const uint16_t *)buffer;
    for(uint32_t s=0;s<count;s++,lba++){
        if(ata_wait(false)!=0)return -1;
        outb(ATA_DRIVE,(uint8_t)(0xe0|((lba>>24)&0x0f)));ata_delay();
        outb(ATA_SECCOUNT,1);outb(ATA_LBA0,(uint8_t)lba);outb(ATA_LBA1,(uint8_t)(lba>>8));outb(ATA_LBA2,(uint8_t)(lba>>16));
        outb(ATA_COMMAND,0x30);
        if(ata_wait(true)!=0)return -1;
        for(uint32_t i=0;i<256;i++)outw(ATA_DATA,*words++);
        if(ata_wait(false)!=0)return -1;
    }
    outb(ATA_COMMAND,0xe7);
    return ata_wait(false);
}
void ata_init(void){
    uint16_t identify[256];
    outb(ATA_DRIVE,0xa0);ata_delay();
    outb(ATA_SECCOUNT,0);outb(ATA_LBA0,0);outb(ATA_LBA1,0);outb(ATA_LBA2,0);
    outb(ATA_COMMAND,0xec);
    uint8_t status=inb(ATA_STATUS);
    if(!status||status==0xff||ata_wait(true)!=0){log_warn("Primary ATA master not detected.");return;}
    for(uint32_t i=0;i<256;i++)identify[i]=inw(ATA_DATA);
    if(!(identify[49]&(1u<<9))){log_warn("Primary ATA device does not support LBA.");return;}
    uint64_t sectors=(uint64_t)identify[60]|((uint64_t)identify[61]<<16);
    if(sectors>0x10000000ULL)sectors=0x10000000ULL;
    if(!sectors){log_warn("Primary ATA device has no LBA28 capacity.");return;}
    memset(&primary_master,0,sizeof(primary_master));
    memcpy(primary_master.name,"hda",4);
    primary_master.sector_size=512;primary_master.sector_count=sectors;
    primary_master.read=ata_transfer_read;primary_master.write=ata_transfer_write;
    if(blockdev_register(&primary_master)==0){
        serial_write("ATA PIO primary master: ");serial_write("LBA28 sectors=");
        char digits[24];size_t n=0;do{digits[n++]=(char)('0'+sectors%10);sectors/=10;}while(sectors&&n<sizeof(digits));
        while(n){serial_putc(digits[--n]);}
        serial_putc('\n');
    }
}
