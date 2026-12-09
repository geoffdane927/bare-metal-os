#include "kernel.h"
#include "block.h"
static const block_device_t *primary_device;
int block_register(const block_device_t *device){
    if(!device||!device->read||!device->write||!device->sector_size||!device->sector_count||primary_device)return -1;
    primary_device=device;
    serial_write("[block] Registered device ");serial_write(device->name);serial_write(" sectors=");
    uint64_t n=device->sector_count;char digits[24];size_t used=0;
    while(n&&used<sizeof(digits)){digits[used++]=(char)('0'+n%10);n/=10;}
    if(!used)digits[used++]='0';while(used)serial_putc(digits[--used]);serial_putc('\n');
    return 0;
}
const block_device_t *block_primary(void){return primary_device;}
int block_read(uint64_t lba,uint32_t sectors,void *buffer){
    if(!primary_device||!buffer||!sectors||lba>primary_device->sector_count||sectors>primary_device->sector_count-lba)return -1;
    return primary_device->read(lba,sectors,buffer);
}
int block_write(uint64_t lba,uint32_t sectors,const void *buffer){
    if(!primary_device||!buffer||!sectors||lba>primary_device->sector_count||sectors>primary_device->sector_count-lba)return -1;
    return primary_device->write(lba,sectors,buffer);
}
void block_self_test(void){
    if(!primary_device){log_warn("No block device detected; persistent storage unavailable.");return;}
    uint8_t written[512],readback[512];
    if(primary_device->sector_size!=512||primary_device->sector_count<=16){log_warn("Block device geometry is unsupported for self-test.");return;}
    for(size_t i=0;i<sizeof(written);i++)written[i]=(uint8_t)(i*37U+0x5aU);
    if(block_write(8,1,written)!=0||block_read(8,1,readback)!=0){panic("Block device read/write self-test I/O failed");}
    if(memcmp(written,readback,sizeof(written))!=0)panic("Block device read/write self-test mismatch");
    log_info("Block device sector read/write self-test passed (LBA 8 reserved).");
}
