#include <stdint.h>
static inline void outl(uint16_t port,uint32_t value) { __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port)); }
static inline uint32_t inl(uint16_t port) { uint32_t v; __asm__ volatile ("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static uint32_t pci_read(uint8_t bus,uint8_t slot,uint8_t fn,uint8_t off) {
    uint32_t a=0x80000000u|((uint32_t)bus<<16)|((uint32_t)slot<<11)|((uint32_t)fn<<8)|(off&0xFC);
    outl(0xCF8,a); return inl(0xCFC);
}
static void hex8(uint8_t v) {
    static const char h[]="0123456789ABCDEF"; char s[3]={h[v>>4],h[v&15],0};
    extern void console_write(const char *); console_write(s);
}
void pci_scan(void) {
    extern void console_write(const char *);
    console_write("\r\nPCI devices (B:S.F vendor:device class/subclass)\r\n");
    uint32_t found=0;
    for (uint16_t b=0;b<256;b++) for (uint8_t s=0;s<32;s++) {
        uint32_t id=pci_read((uint8_t)b,s,0,0);
        if ((uint16_t)id==0xFFFF) continue;
        uint8_t hdr=(uint8_t)(pci_read((uint8_t)b,s,0,0x0C)>>16);
        uint8_t count=(hdr&0x80)?8:1;
        for (uint8_t f=0;f<count;f++) {
            id=pci_read((uint8_t)b,s,f,0); if ((uint16_t)id==0xFFFF) continue;
            uint32_t cls=pci_read((uint8_t)b,s,f,8);
            console_write("  "); hex8((uint8_t)b); console_write(":"); hex8(s); console_write("."); hex8(f);
            console_write(" "); hex8((uint8_t)(id>>16)); hex8((uint8_t)(id>>24));
            console_write(":"); hex8((uint8_t)(id>>8)); hex8((uint8_t)(id>>16));
            console_write(" class "); hex8((uint8_t)(cls>>24)); console_write("/");
            hex8((uint8_t)(cls>>16)); console_write("\r\n"); ++found;
        }
    }
    console_write("PCI scan complete. Devices found: ");
    hex8((uint8_t)(found>>8)); hex8((uint8_t)found); console_write("\r\n");
}
