#include "kernel.h"
#define SYS_WRITE      1
#define SYS_YIELD      2
#define SYS_TICKS      3
#define SYS_EXIT       4
#define SYS_OPEN       5
#define SYS_CLOSE      6
#define SYS_FILE_READ  7
#define SYS_FILE_WRITE 8
#define SYS_SLEEP      9
#define SYS_GETPID     10
#define USER_LIMIT 0x0000800000000000ULL
static uint64_t failure(void){return (uint64_t)(int64_t)-1;}
void syscall_dispatch(void *raw){
    struct syscall_frame {
        uint64_t r15,r14,r13,r12,r11,r10,r9,r8;
        uint64_t rsi,rdi,rbp,rdx,rcx,rbx,rax;
        uint64_t rip,cs,rflags,rsp,ss;
    } *f=(struct syscall_frame *)raw;
    vm_space_t *space=task_current_address_space();
    switch(f->rax){
    case SYS_WRITE:{
        uint64_t address=f->rdi,length=f->rsi;
        if(!space||length>256||address>=USER_LIMIT||!vm_space_access_ok(space,address,(size_t)length,false)){f->rax=failure();break;}
        for(uint64_t i=0;i<length;i++)serial_putc(*(volatile const char *)(uintptr_t)(address+i));
        f->rax=length;break;
    }
    case SYS_YIELD:
        f->rax=0;
        __asm__ volatile("sti");
        task_yield();
        __asm__ volatile("cli");
        break;
    case SYS_TICKS:
        f->rax=timer_ticks();break;
    case SYS_SLEEP:
        f->rax=0;
        __asm__ volatile("sti");
        task_sleep_ticks(f->rdi);
        __asm__ volatile("cli");
        break;
    case SYS_GETPID:
        f->rax=task_current_id();break;
    case SYS_EXIT:
        __asm__ volatile("sti");
        task_exit_current();
    case SYS_OPEN:{
        uint64_t address=f->rdi;
        char path[128];bool terminated=false;
        if(!space||address>=USER_LIMIT){f->rax=failure();break;}
        for(size_t i=0;i<sizeof(path);i++){
            if(!vm_space_access_ok(space,address+i,1,false)){break;}
            char c=*(volatile const char *)(uintptr_t)(address+i);
            if(!c){terminated=true;break;}
            path[i]=c;
        }
        if(!terminated){f->rax=failure();break;}
        int kernel_fd=vfs_open(path,(uint32_t)f->rsi);
        int user_fd=kernel_fd>=0?task_fd_allocate(kernel_fd):-1;
        if(user_fd<0&&kernel_fd>=0)vfs_close(kernel_fd);
        f->rax=(uint64_t)(int64_t)user_fd;
        break;
    }
    case SYS_CLOSE:{
        int kernel_fd=task_fd_close((int)f->rdi);
        f->rax=(uint64_t)(int64_t)(kernel_fd>=0?vfs_close(kernel_fd):-1);break;
    }
    case SYS_FILE_READ:{
        uint64_t address=f->rsi,length=f->rdx;
        int kernel_fd=task_fd_get((int)f->rdi);
        if(kernel_fd<0||!space||length>2048||address>=USER_LIMIT||!vm_space_access_ok(space,address,(size_t)length,true)){f->rax=failure();break;}
        f->rax=(uint64_t)(int64_t)vfs_read(kernel_fd,(void *)(uintptr_t)address,(size_t)length);
        break;
    }
    case SYS_FILE_WRITE:{
        uint64_t address=f->rsi,length=f->rdx;
        int kernel_fd=task_fd_get((int)f->rdi);
        if(kernel_fd<0||!space||length>2048||address>=USER_LIMIT||!vm_space_access_ok(space,address,(size_t)length,false)){f->rax=failure();break;}
        f->rax=(uint64_t)(int64_t)vfs_write(kernel_fd,(const void *)(uintptr_t)address,(size_t)length);
        break;
    }
    default:
        f->rax=failure();break;
    }
}
