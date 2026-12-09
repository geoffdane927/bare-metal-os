#include "kernel.h"
static bool nx_enabled;
static void cpuid(uint32_t leaf,uint32_t sub,uint32_t *a,uint32_t *b,uint32_t *c,uint32_t *d){
    __asm__ volatile("cpuid":"=a"(*a),"=b"(*b),"=c"(*c),"=d"(*d):"a"(leaf),"c"(sub));
}
bool cpu_nx_enabled(void){return nx_enabled;}
void cpu_init(void){
    uint32_t a,b,c,d;
    cpuid(0,0,&a,&b,&c,&d);
    cpuid(0x80000000,0,&a,&b,&c,&d);
    if(a>=0x80000001){
        cpuid(0x80000001,0,&a,&b,&c,&d);
        if(d&(1u<<20)){
            uint32_t lo,hi;
            __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xc0000080));
            lo|=1u<<11;
            __asm__ volatile("wrmsr"::"a"(lo),"d"(hi),"c"(0xc0000080));
            nx_enabled=true;
        }
    }
    uint64_t cr0,cr4;
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    cr0|=1ULL<<16;
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    __asm__ volatile("mov %%cr4,%0":"=r"(cr4));
    cr4|=1ULL<<5;
    __asm__ volatile("mov %0,%%cr4"::"r"(cr4):"memory");
    log_info(nx_enabled?"CPU initialized; write-protect and NX page protection enabled.":"CPU initialized; write-protect enabled (NX unavailable).");
}
