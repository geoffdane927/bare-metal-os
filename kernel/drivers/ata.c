#include "kernel.h"
#include "block.h"
#define ATA_DATA 0x1f0
#define ATA_ERROR 0x1f1
#define ATA_SECCOUNT 0x1f2
#define ATA_LBA0 0x1f3
#define ATA_LBA1 0x1f4
#define ATA_LBA2 0x1f5
#define ATA_DRIVE 0x1f6
#define ATA_STATUS 0x1f7
#define ATA_COMMAND 0x1f7
#define ATA_ALTSTATUS 0x3f6
#define ATA_CMD_IDENTIFY 0xec
#define ATA_CMD_READ 0x20
#define ATA_CMD_WRITE 0x30
#define ATA_CMD_FLUSH 0xe7
#define ATA_STATUS_ERR 0x01
#define ATA_STATUS_DRQ 0x08
#define ATA_STATUS_BSY 0x80
static uint64_t disk_sectors;
static block_device_t primary_master;
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void insw(uint16_t port,void *buffer,uint32_t words){
    __asm__ volatile("cld; rep insw":"+D"(buffer),"+c"(words):"d"(port):"memory");
}
static inline void outsw(uint16_t port,const void *buffer,uint32_t words){
    __asm__ volatile("cld; rep outsw":"+S"(buffer),"+c"(words):"d"(port));
}
static void delay_400ns(void){(void)inb(ATA_ALTSTATUS);(void)inb(ATA_ALTSTATUS);(void)inb(ATA_ALTSTATUS);(void)inb(ATA_ALTSTATUS);}
static int wait_not_busy(void){
    for(uint32_t i=0;i<1000000;i++){
        uint8_t status=inb(ATA_STATUS);
        if(status==0||status==0xff)return -1;
        if(!(status&ATA_STATUS_BSY))return (status&ATA_STATUS_ERR)?-1:0;
    }
    return -1;
}
static int wait_drq(void){
    for(uint32_t i=0;i<1000000;i++){
        uint8_t status=inb(ATA_STATUS);
        if(status==0||status==0xff||(status&ATA_STATUS_ERR))return -1;
        if(!(status&ATA_STATUS_BSY)&&(status&ATA_STATUS_DRQ))return 0;
    }
    return -1;
}
static int ata_transfer(uint64_t lba,uint32_t sectors,void *buffer,bool write){
    if(!buffer||!sectors||sectors>255||lba>=disk_sectors||sectors>disk_sectors-lba||lba+sectors>0x10000000ULL)return -1;
    uint8_t *bytes=(uint8_t *)buffer;
    for(uint32_t s=0;s<sectors;s++){
        uint32_t current=(uint32_t)(lba+s);
        if(wait_not_busy()!=0)return -1;
        outb(ATA_DRIVE,(uint8_t)(0xe0|((current>>24)&0x0f)));
        delay_400ns();
        outb(ATA_SECCOUNT,1);
        outb(ATA_LBA0,(uint8_t)current);
        outb(ATA_LBA1,(uint8_t)(current>>8));
        outb(ATA_LBA2,(uint8_t)(current>>16));
        outb(ATA_COMMAND,write?ATA_CMD_WRITE:ATA_CMD_READ);
        if(wait_drq()!=0)return -1;
        if(write){
            outsw(ATA_DATA,bytes+s*512,256);
            if(wait_not_busy()!=0)return -1;
            outb(ATA_COMMAND,ATA_CMD_FLUSH);
            if(wait_not_busy()!=0)return -1;
        }else{
            insw(ATA_DATA,bytes+s*512,256);
        }
    }
    return 0;
}
static int ata_read(uint64_t lba,uint32_t sectors,void *buffer){return ata_transfer(lba,sectors,buffer,false);}
static int ata_write(uint64_t lba,uint32_t sectors,const void *buffer){return ata_transfer(lba,sectors,(void *)buffer,true);}
static block_device_t primary_master={
    .name="ata-primary-master",.sector_size=512,.sector_count=0,
    .read=ata_read,.write=ata_write
};
void ata_init(void){
    outb(ATA_DRIVE,0xa0);delay_400ns();
    outb(ATA_SECCOUNT,0);outb(ATA_LBA0,0);outb(ATA_LBA1,0);outb(ATA_LBA2,0);
    outb(ATA_COMMAND,ATA_CMD_IDENTIFY);
    uint8_t status=inb(ATA_STATUS);
    if(status==0||status==0xff){log_warn("No ATA primary-master disk detected.");return;}
    if(wait_not_busy()!=0||wait_drq()!=0){log_warn("ATA primary-master IDENTIFY failed.");return;}
    uint16_t identify[256];insw(ATA_DATA,identify,256);
    disk_sectors=(uint64_t)identify[60]|((uint64_t)identify[61]<<16);
    if(!disk_sectors){log_warn("ATA disk has no LBA28 capacity.");return;}
    primary_master.sector_count=disk_sectors;
    if(block_register(&primary_master)!=0){log_warn("Could not register ATA block device.");return;}
    log_info("ATA PIO primary-master driver initialized (LBA28, 512-byte sectors).");
}
