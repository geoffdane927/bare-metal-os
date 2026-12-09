#include "kernel.h"
extern void pic_eoi(void);
static volatile uint64_t ticks;
uint64_t timer_ticks(void){return ticks;}
void timer_irq_handler(struct interrupt_frame_placeholder *frame) __attribute__((interrupt));
struct timer_frame{uint64_t rip,cs,flags,rsp,ss;};
__attribute__((interrupt)) void timer_irq_handler(struct timer_frame *frame){(void)frame;ticks++;pic_eoi();}
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
void timer_init(uint32_t hz){if(!hz)hz=100;uint32_t div=1193182/hz;outb(0x43,0x36);outb(0x40,div&0xff);outb(0x40,(div>>8)&0xff);__asm__ volatile("sti");log_info("PIT system timer enabled.");}
