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
static void serial_hex(uint64_t value){
    for(int shift=60;shift>=0;shift-=4){
        uint8_t n=(uint8_t)((value>>shift)&15);
        serial_putc((char)(n<10?'0'+n:'a'+n-10));
    }
}
void exception_dispatch(void *raw) {
    struct exception_frame *f=(struct exception_frame *)raw;
    serial_write("\n[FATAL] CPU exception: ");
    if(f->vector<32) serial_write(exception_names[f->vector]); else serial_write("Unknown");
    serial_write(" vector=0x");serial_hex(f->vector);
    serial_write(" error=0x");serial_hex(f->error);
    serial_write(" rip=0x");serial_hex(f->rip);
    serial_write("\n");
    panic("Unhandled processor exception");
}
