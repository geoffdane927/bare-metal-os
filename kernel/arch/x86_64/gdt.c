#include "kernel.h"
struct gdtr { uint16_t limit; uint64_t base; } __attribute__((packed));
struct tss64 {
    uint32_t reserved0;
    uint64_t rsp0,rsp1,rsp2;
    uint64_t reserved1;
    uint64_t ist1,ist2,ist3,ist4,ist5,ist6,ist7;
    uint64_t reserved2;
    uint16_t reserved3,iomap_base;
} __attribute__((packed));
static uint64_t gdt[7] __attribute__((aligned(16)));
static struct tss64 tss;
static uint8_t privilege_stack[16384] __attribute__((aligned(16)));
static uint8_t double_fault_stack[16384] __attribute__((aligned(16)));
extern void gdt_load(const struct gdtr *descriptor);
void gdt_init(void) {
    memset(gdt,0,sizeof(gdt));
    memset(&tss,0,sizeof(tss));
    gdt[1]=0x00af9a000000ffffULL;
    gdt[2]=0x00cf92000000ffffULL;
    gdt[3]=0x00cff2000000ffffULL;
    gdt[4]=0x00affa000000ffffULL;
    tss.rsp0=(uint64_t)(uintptr_t)(privilege_stack+sizeof(privilege_stack));
    tss.ist1=(uint64_t)(uintptr_t)(double_fault_stack+sizeof(double_fault_stack));
    tss.iomap_base=sizeof(tss);
    uint64_t base=(uint64_t)(uintptr_t)&tss;
    uint64_t limit=sizeof(tss)-1;
    gdt[5]=(limit&0xffff)|((base&0xffffff)<<16)|(0x89ULL<<40)|((limit&0xf0000)<<32)|((base&0xff000000)<<32);
    gdt[6]=base>>32;
    struct gdtr descriptor={(uint16_t)(sizeof(gdt)-1),(uint64_t)(uintptr_t)gdt};
    gdt_load(&descriptor);
    log_info("Kernel GDT and TSS installed; dedicated ring-transition and double-fault stacks ready.");
}
void tss_set_rsp0(uint64_t stack_top){if(stack_top)tss.rsp0=stack_top;}
