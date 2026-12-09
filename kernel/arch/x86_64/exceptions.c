#include "kernel.h"
struct exception_frame {
    uint64_t r15,r14,r13,r12,r11,r10,r9,r8;
    uint64_t rsi,rdi,rbp,rdx,rcx,rbx,rax;
    uint64_t vector,error,rip,cs,rflags;
};
static const char *const exception_names[32]={
    "Divide Error","Debug","Non-maskable Interrupt","Breakpoint",
    "Overflow","Bound Range","Invalid Opcode","Device Not Available",
    "Double Fault","Coprocessor Segment Overrun","Invalid TSS",
    "Segment Not Present","Stack-Segment Fault","General Protection",
    "Page Fault","Reserved","x87 Floating-Point","Alignment Check",
    "Machine Check","SIMD Floating-Point","Virtualization","Control Protection",
    "Reserved","Reserved","Reserved","Reserved","Reserved","Reserved",
    "Hypervisor Injection","VMM Communication","Security Exception","Reserved"
};
static void write_hex(uint64_t value) {
    static const char digits[]="0123456789abcdef";
    char out[19]="0x0000000000000000";
    for(int i=0;i<16;i++) out[17-i]=digits[(value>>(i*4))&15];
    serial_write(out);
}
void exception_dispatch(void *raw) {\n    struct exception_frame *f=(struct exception_frame *)raw;
    serial_write("\n[FATAL] CPU exception: ");
    if(f->vector<32) serial_write(exception_names[f->vector]); else serial_write("Unknown");
    serial_write("\n vector="); write_hex(f->vector);
    serial_write(" error="); write_hex(f->error);
    serial_write(" rip="); write_hex(f->rip);
    serial_write(" cs="); write_hex(f->cs);
    serial_write(" flags="); write_hex(f->rflags);
    serial_write("\n");
    panic("Unhandled processor exception");
}
