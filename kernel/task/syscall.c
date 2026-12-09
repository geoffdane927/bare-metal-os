#include "kernel.h"
#define SYS_WRITE 1
#define SYS_YIELD 2
#define SYS_TICKS 3
#define SYS_EXIT  4
#define USER_LIMIT 0x0000800000000000ULL
struct syscall_frame {
    uint64_t r15,r14,r13,r12,r11,r10,r9,r8;
    uint64_t rsi,rdi,rbp,rdx,rcx,rbx,rax;
    uint64_t rip,cs,rflags,rsp,ss;
};
static vm_space_t *current_space;
void syscall_set_current_space(vm_space_t *space){current_space=space;}
void syscall_dispatch(void *raw){
    struct syscall_frame *f=(struct syscall_frame *)raw;
    switch(f->rax){
    case SYS_WRITE:{
        uint64_t address=f->rdi,length=f->rsi;
        if(!current_space||length>256||address>=USER_LIMIT||address+length<address||address+length>USER_LIMIT){f->rax=(uint64_t)-1;break;}
        bool valid=true;
        for(uint64_t i=0;i<length;i++)if(!vm_space_translate(current_space,address+i)){valid=false;break;}
        if(!valid){f->rax=(uint64_t)-1;break;}
        for(uint64_t i=0;i<length;i++)serial_putc(*(volatile const char *)(uintptr_t)(address+i));
        f->rax=length;
        break;
    }
    case SYS_YIELD:
        f->rax=0;
        __asm__ volatile("sti");
        task_yield();
        __asm__ volatile("cli");
        break;
    case SYS_TICKS:
        f->rax=timer_ticks();
        break;
    case SYS_EXIT:
        __asm__ volatile("sti");
        task_exit_current();
    default:
        f->rax=(uint64_t)-1;
        break;
    }
}
