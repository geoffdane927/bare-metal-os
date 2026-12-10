#include <stdint.h>
#include <stddef.h>
#define VGA ((volatile uint16_t *)0xB8000)
#define VGA_COLS 80
#define VGA_ROWS 25
static size_t cursor;
static inline void outb(uint16_t port,uint8_t value) { __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port)); }
static inline uint8_t inb(uint16_t port) { uint8_t v; __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static void serial_init(void) {
    outb(0x3F9,0); outb(0x3FB,0x80); outb(0x3F8,1); outb(0x3F9,0);
    outb(0x3FB,3); outb(0x3FA,0xC7); outb(0x3FC,0x0B);
}
static void serial_char(char c) {
    for (uint32_t n=0;n<100000;n++) if (inb(0x3FD)&0x20) break;
    outb(0x3F8,(uint8_t)c);
}
int console_getchar(void) {
    if (!(inb(0x3FD)&1)) return -1;
    return inb(0x3F8);
}
void console_clear(void) {
    for (size_t i=0;i<VGA_COLS*VGA_ROWS;i++) VGA[i]=0x0720;
    cursor=0;
}
void console_write(const char *s) {
    while (*s) {
        char c=*s++; serial_char(c);
        if (c=='\r') continue;
        if (c=='\n') cursor=((cursor/VGA_COLS)+1)*VGA_COLS;
        else {
            if (cursor<VGA_COLS*VGA_ROWS) VGA[cursor]=(uint16_t)(0x0700u|(uint8_t)c);
            ++cursor;
        }
        if (cursor>=VGA_COLS*VGA_ROWS) cursor=0;
    }
}
void console_init(void) { serial_init(); console_clear(); console_write("NovaOS Legacy 32-bit\r\n----------------------\r\n"); }
