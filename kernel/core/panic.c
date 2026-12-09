#include "kernel.h"
void panic(const char *s){__asm__ volatile("cli");serial_write("\n*** NOVAOS KERNEL PANIC ***\n");serial_write(s);serial_write("\nSystem halted.\n");for(;;)__asm__ volatile("hlt");}
