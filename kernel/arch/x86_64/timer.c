#include "kernel.h"
extern void pic_eoi(void);
static volatile uint64_t ticks;
uint64_t timer_ticks(void){return ticks;}
__attribute__((interrupt)) void timer_irq_handler(struct interrupt_frame *frame){(void)frame;ticks++;pic_eoi();scheduler_preempt();}
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
void timer_init(uint32_t hz){if(!hz)hz=100;uint32_t div=1193182/hz;outb(0x43,0x36);outb(0x40,div&0xff);outb(0x40,(div>>8)&0xff);outb(0x21,0xfc);__asm__ volatile("sti");log_info("PIT system timer enabled.");}
