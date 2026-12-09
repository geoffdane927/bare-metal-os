#include "kernel.h"
struct idt_entry{uint16_t off0,selector;uint8_t ist,flags;uint16_t off1;uint32_t off2,zero;}__attribute__((packed));
struct idtr{uint16_t limit;uint64_t base;}__attribute__((packed));
static struct idt_entry idt[256] __attribute__((aligned(16)));
extern void *isr_stub_table[32];\nextern void keyboard_irq_handler(struct interrupt_frame *frame);
static void set_gate(int n,void *fn,uint8_t flags){uint64_t a=(uint64_t)fn;idt[n].off0=a&0xffff;idt[n].selector=0x28;idt[n].ist=0;idt[n].flags=flags;idt[n].off1=(a>>16)&0xffff;idt[n].off2=(a>>32);idt[n].zero=0;}
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
void pic_eoi(void){outb(0x20,0x20);}
void interrupts_init(void){
    memset(idt,0,sizeof(idt));
    for(int i=0;i<32;i++)set_gate(i,isr_stub_table[i],0x8e);
    set_gate(32,(void*)timer_irq_handler,0x8e);\n    set_gate(33,(void*)keyboard_irq_handler,0x8e);
    outb(0x20,0x11);outb(0xa0,0x11);
    outb(0x21,0x20);outb(0xa1,0x28);
    outb(0x21,0x04);outb(0xa1,0x02);
    outb(0x21,0x01);outb(0xa1,0x01);
    outb(0x21,0xfc);outb(0xa1,0xff);
    struct idtr r={sizeof(idt)-1,(uint64_t)idt};
    __asm__ volatile("lidt %0"::"m"(r));
    log_info("IDT installed: CPU exceptions 0-31 and PIT IRQ.");
}
