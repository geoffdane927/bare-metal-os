#include "kernel.h"
#define PCI_CONFIG_ADDRESS 0x0cf8
#define PCI_CONFIG_DATA 0x0cfc
#define PCI_MAX_DEVICES 256
typedef struct {
    uint8_t bus,slot,function,class_code,subclass,programming_interface,revision,header_type;
    uint16_t vendor_id,device_id;
    uint32_t bars[6];
} pci_device_t;
static pci_device_t devices[PCI_MAX_DEVICES];
static size_t device_count;
static inline void outl(uint16_t port,uint32_t value){__asm__ volatile("outl %0,%1"::"a"(value),"Nd"(port));}
static inline uint32_t inl(uint16_t port){uint32_t value;__asm__ volatile("inl %1,%0":"=a"(value):"Nd"(port));return value;}
static uint32_t config_read(uint8_t bus,uint8_t slot,uint8_t function,uint8_t offset){
    uint32_t address=0x80000000U|((uint32_t)bus<<16)|((uint32_t)slot<<11)|((uint32_t)function<<8)|(offset&0xfc);
    outl(PCI_CONFIG_ADDRESS,address);
    return inl(PCI_CONFIG_DATA);
}
static uint16_t read16(uint32_t value,uint8_t offset){return (uint16_t)(value>>((offset&2)*8));}
static void print_hex16(uint16_t value){
    static const char digits[]="0123456789ABCDEF";
    serial_putc(digits[(value>>12)&15]);serial_putc(digits[(value>>8)&15]);
    serial_putc(digits[(value>>4)&15]);serial_putc(digits[value&15]);
}
void pci_init(void){
    device_count=0;
    for(uint16_t bus=0;bus<256;bus++){
        for(uint8_t slot=0;slot<32;slot++){
            uint32_t id=config_read((uint8_t)bus,slot,0,0);
            if(read16(id,0)==0xffff)continue;
            uint8_t header=(uint8_t)(config_read((uint8_t)bus,slot,0,0x0c)>>16);
            uint8_t functions=(header&0x80)?8:1;
            for(uint8_t fn=0;fn<functions;fn++){
                id=config_read((uint8_t)bus,slot,fn,0);
                uint16_t vendor=read16(id,0);
                if(vendor==0xffff)continue;
                uint32_t classreg=config_read((uint8_t)bus,slot,fn,0x08);
                uint32_t hdrreg=config_read((uint8_t)bus,slot,fn,0x0c);
                if(device_count<PCI_MAX_DEVICES){
                    pci_device_t *d=&devices[device_count++];
                    d->bus=(uint8_t)bus;d->slot=slot;d->function=fn;
                    d->vendor_id=vendor;d->device_id=read16(id,2);
                    d->revision=(uint8_t)classreg;
                    d->programming_interface=(uint8_t)(classreg>>8);
                    d->subclass=(uint8_t)(classreg>>16);
                    d->class_code=(uint8_t)(classreg>>24);
                    d->header_type=(uint8_t)(hdrreg>>16);
                    for(uint8_t bar=0;bar<6;bar++)d->bars[bar]=config_read((uint8_t)bus,slot,fn,(uint8_t)(0x10+bar*4));
                }
            }
        }
    }
    serial_write("[pci] Enumeration complete; devices found: ");
    char digits[8];size_t n=0;size_t count=device_count;
    if(!count)digits[n++]='0';
    while(count&&n<sizeof(digits)){digits[n++]=(char)('0'+count%10);count/=10;}
    while(n)serial_putc(digits[--n]);
    serial_putc('\n');
}
size_t pci_device_count(void){return device_count;}
const pci_device_t *pci_device_at(size_t index){return index<device_count?&devices[index]:0;}
void pci_list(void){
    for(size_t i=0;i<device_count;i++){
        const pci_device_t *d=&devices[i];
        serial_write("PCI ");serial_putc("0123456789ABCDEF"[d->bus>>4]);serial_putc("0123456789ABCDEF"[d->bus&15]);
        serial_putc(':');serial_putc("0123456789ABCDEF"[d->slot>>4]);serial_putc("0123456789ABCDEF"[d->slot&15]);
        serial_putc('.');serial_putc("0123456789ABCDEF"[d->function&15]);
        serial_write(" vendor=");print_hex16(d->vendor_id);
        serial_write(" device=");print_hex16(d->device_id);
        serial_write(" class=");serial_putc("0123456789ABCDEF"[d->class_code>>4]);serial_putc("0123456789ABCDEF"[d->class_code&15]);
        serial_putc(':');serial_putc("0123456789ABCDEF"[d->subclass>>4]);serial_putc("0123456789ABCDEF"[d->subclass&15]);
        serial_putc('\n');
    }
}
