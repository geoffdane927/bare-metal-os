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
void exception_dispatch(void *raw) {
    struct exception_frame *f=(struct exception_frame *)raw;
    serial_write("\n[FATAL] CPU exception: ");
    if(f->vector<32) serial_write(exception_names[f->vector]); else serial_write("Unknown");
    serial_write("\n");
    panic("Unhandled processor exception");
}
