#include "kernel.h"
void cpu_init(void){uint32_t a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0));(void)a;(void)b;(void)c;(void)d;log_info("CPU initialized in x86-64 long mode.");}
