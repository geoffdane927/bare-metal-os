#include "kernel.h"
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
void serial_init(void){outb(0x3f9,0);outb(0x3fb,0x80);outb(0x3f8,3);outb(0x3f9,0);outb(0x3fb,3);outb(0x3fa,0xc7);outb(0x3fc,0x0b);}
void serial_putc(char c){for(uint32_t n=0;n<1000000 && !(inb(0x3fd)&0x20);n++);outb(0x3f8,(uint8_t)c);}
int serial_getchar(void){return (inb(0x3fd)&1)?(int)inb(0x3f8):-1;}
void serial_write(const char *s){while(*s){if(*s=='\n')serial_putc('\r');serial_putc(*s++);}}
