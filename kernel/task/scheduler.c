#include "kernel.h"
#define MAX_TASKS 32
typedef struct {
    char name[24];
    void (*entry)(void *);
    void *arg;
    uint64_t next;
    uint32_t interval;
    bool active;
    uint64_t saved_rsp;
    uint64_t stack_top;
    void *stack_page;
    uint64_t kernel_stack_top;
    void *kernel_stack_page;
    void (*cleanup)(void *);
    void *cleanup_arg;
    vm_space_t *space;
    int fds[16];
} task_t;
static task_t tasks[MAX_TASKS];
static uint32_t count;
static uint64_t scheduler_rsp;
static uint64_t scheduler_stack_rsp;
static task_t *current_task;
extern void context_switch(uint64_t *old_rsp,uint64_t new_rsp);
static uint64_t save_and_disable_interrupts(void){
    uint64_t flags;__asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");return flags;
}
static void restore_interrupts(uint64_t flags){if(flags&(1ULL<<9))__asm__ volatile("sti":::"memory");}
static void task_trampoline(void) __attribute__((noreturn));
static void task_trampoline(void){
    __asm__ volatile("sti":::"memory");
    for(;;){
        task_t *t=current_task;
        if(!t||!t->active)panic("Invalid task context");
        t->entry(t->arg);
        uint64_t flags=save_and_disable_interrupts();
        vm_space_activate(0);
        tss_set_rsp0(scheduler_stack_rsp);
        context_switch(&t->saved_rsp,scheduler_rsp);
        restore_interrupts(flags);
    }
}
int task_create(const char *name,void(*entry)(void*),void *arg,uint32_t interval){
    uint64_t flags=save_and_disable_interrupts();
    if(!entry){restore_interrupts(flags);return -1;}
    uint32_t slot=0;
    while(slot<count&&tasks[slot].entry)slot++;
    if(slot>=MAX_TASKS){restore_interrupts(flags);return -1;}
    void *stack=pmm_alloc_page();
    if(!stack){restore_interrupts(flags);return -1;}
    task_t *t=&tasks[slot];
    memset(t,0,sizeof(*t));
    for(int fd=0;fd<16;fd++)t->fds[fd]=-1;
    size_t i=0;while(name&&name[i]&&i<23){t->name[i]=name[i];i++;}t->name[i]=0;
    t->entry=entry;t->arg=arg;t->interval=interval?interval:1;t->next=timer_ticks();
    t->stack_page=stack;
    t->stack_top=((uint64_t)(uintptr_t)stack+PAGE_SIZE)&~15ULL;
    t->kernel_stack_top=t->stack_top;
    uint64_t *initial=(uint64_t *)(uintptr_t)(t->stack_top-64);
    for(int n=0;n<6;n++)initial[n]=0;
    initial[6]=(uint64_t)(uintptr_t)task_trampoline;
    t->saved_rsp=(uint64_t)(uintptr_t)initial;
    t->active=true;
    if(slot==count)count++;
    restore_interrupts(flags);
    return (int)slot;
}
void task_set_kernel_stack_page(void *page){
    if(!current_task||!page)return;
    current_task->kernel_stack_page=page;
    current_task->kernel_stack_top=((uint64_t)(uintptr_t)page+PAGE_SIZE)&~15ULL;
}
int task_fd_allocate(int kernel_fd){if(!current_task||kernel_fd<0)return -1;for(int fd=3;fd<16;fd++)if(current_task->fds[fd]<0){current_task->fds[fd]=kernel_fd;return fd;}return -1;}
int task_fd_get(int fd){return current_task&&fd>=3&&fd<16?current_task->fds[fd]:-1;}
int task_fd_close(int fd){if(!current_task||fd<3||fd>=16)return -1;int value=current_task->fds[fd];current_task->fds[fd]=-1;return value;}
void task_set_address_space(vm_space_t *space){if(current_task)current_task->space=space;}
vm_space_t *task_current_address_space(void){return current_task?current_task->space:0;}
void task_set_cleanup(void(*cleanup)(void*),void *arg){
    if(!current_task)return;
    current_task->cleanup=cleanup;current_task->cleanup_arg=arg;
}
void scheduler_init(void){
    memset(tasks,0,sizeof(tasks));count=0;scheduler_rsp=0;scheduler_stack_rsp=0;current_task=0;
    log_info("Preemptive stackful scheduler initialized (per-task kernel stacks).");
}
void task_yield(void){
    if(!current_task)return;
    uint64_t flags=save_and_disable_interrupts();
    vm_space_activate(0);
    tss_set_rsp0(scheduler_stack_rsp);
    context_switch(&current_task->saved_rsp,scheduler_rsp);
    tss_set_rsp0(current_task->kernel_stack_top);
    restore_interrupts(flags);
}
void task_exit_current(void) __attribute__((noreturn));
void task_exit_current(void){
    if(!current_task)panic("No current task to exit");
    current_task->active=false;
    (void)save_and_disable_interrupts();
    vm_space_activate(0);
    tss_set_rsp0(scheduler_stack_rsp);
    context_switch(&current_task->saved_rsp,scheduler_rsp);
    panic("Exited task resumed");
}
void task_sleep_ticks(uint64_t ticks){
    if(!current_task)return;
    uint64_t now=timer_ticks();
    current_task->next=ticks>UINT64_MAX-now?UINT64_MAX:now+ticks;
    task_yield();
}
uint64_t task_current_id(void){return current_task?(uint64_t)(current_task-tasks):UINT64_MAX;}
void scheduler_preempt(void){
    if(!current_task)return;
    task_t *t=current_task;
    vm_space_activate(0);
    tss_set_rsp0(scheduler_stack_rsp);
    context_switch(&t->saved_rsp,scheduler_rsp);
    tss_set_rsp0(t->kernel_stack_top);
}
void scheduler_run_once(void){
    __asm__ volatile("cli":::"memory");
    __asm__ volatile("mov %%rsp,%0":"=r"(scheduler_stack_rsp));
    uint64_t now=timer_ticks();
    for(uint32_t i=0;i<count;i++){
        task_t *t=&tasks[i];
        if(t->active&&now>=t->next){
            t->next=now+t->interval;
            current_task=t;
            vm_space_activate(t->space);
            tss_set_rsp0(t->kernel_stack_top);
            context_switch(&scheduler_rsp,t->saved_rsp);
            vm_space_activate(0);
            tss_set_rsp0(scheduler_stack_rsp);
            current_task=0;
            if(!t->active){
                for(int fd=3;fd<16;fd++)if(t->fds[fd]>=0){vfs_close(t->fds[fd]);t->fds[fd]=-1;}
                if(t->cleanup)t->cleanup(t->cleanup_arg);
                if(t->stack_page)pmm_free_page(t->stack_page);
                memset(t,0,sizeof(*t));
            }
        }
    }
    __asm__ volatile("sti":::"memory");
}

static void task_print_number(uint64_t value){
    char digits[24];size_t n=0;do{digits[n++]=(char)('0'+value%10);value/=10;}while(value&&n<sizeof(digits));
    while(n)serial_putc(digits[--n]);
}
void task_list(void){
    uint64_t flags=save_and_disable_interrupts();
    serial_write("PID STATE NAME\n");
    for(uint32_t i=0;i<count;i++)if(tasks[i].entry){
        task_print_number(i);
        if(!tasks[i].active)serial_write(" EXITING ");
        else if(timer_ticks()<tasks[i].next)serial_write(" SLEEPING ");
        else serial_write(" RUNNABLE ");
        serial_write(tasks[i].name);serial_putc('\n');
    }
    restore_interrupts(flags);
}
