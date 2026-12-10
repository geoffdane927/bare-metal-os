#include <stdint.h>
extern void console_init(void);
extern void console_write(const char *);
extern void pci_scan(void);
#define MB2_MAGIC 0x36D76289u
#define MB2_TAG_END 0
#define MB2_TAG_MMAP 6
static void report_memory(uint32_t info) {
    console_write("Memory map: ");
    if (!info) { console_write("unavailable\r\n"); return; }
    uint32_t total=0, size=*(uint32_t *)(uintptr_t)info;
    uint8_t *p=(uint8_t *)(uintptr_t)(info+8), *end=(uint8_t *)(uintptr_t)(info+size);
    while (p+16<=end) {
        uint32_t type=*(uint32_t *)(p), tag_size=*(uint32_t *)(p+4);
        if (type==MB2_TAG_END || tag_size<8) break;
        if (type==MB2_TAG_MMAP && tag_size>=16) {
            uint32_t es=*(uint32_t *)(p+8); uint8_t *e=p+16;
            while (es>=24 && e+es<=p+tag_size) {
                uint64_t len=*(uint64_t *)(e+8); uint32_t kind=*(uint32_t *)(e+16);
                if (kind==1) total+=(uint32_t)(len/(1024u*1024u));
                e+=es;
            }
        }
        p+=(tag_size+7u)&~7u;
    }
    char d[12]; uint32_t n=0,v=total;
    do { d[n++]=(char)('0'+v%10); v/=10; } while(v && n<sizeof(d));
    while(n) { char c[2]={d[--n],0}; console_write(c); }
    console_write(" MiB usable (approx)\r\n");
}
void legacy_main(uint32_t magic,uint32_t info) {
    console_init();
    console_write("Boot path: GRUB Multiboot2 / 32-bit protected mode\r\n");
    if (magic!=MB2_MAGIC) { console_write("ERROR: invalid boot handoff\r\n"); for (;;) __asm__ volatile("cli; hlt"); }
    report_memory(info);
    pci_scan();
    console_write("\r\nLegacy kernel reached successfully.\r\n");
    console_write("Live mode only: no disk writes and no installation.\r\n");
    console_write("USB and disk drivers are not in this bring-up image yet.\r\n");
    for (;;) __asm__ volatile("hlt");
}
