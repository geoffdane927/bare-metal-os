#include "kernel.h"
typedef struct {
    vm_space_t *space;
    void *kernel_stack;
} demo_process_t;
extern const uint8_t user_blob_start[],user_blob_end[];
extern void enter_user_mode(uint64_t entry,uint64_t user_stack) __attribute__((noreturn));
#define USER_CODE  0x00400000ULL
#define USER_STACK 0x00007fffffffd000ULL
static void process_cleanup(void *arg){
    demo_process_t *p=(demo_process_t *)arg;
    syscall_set_current_space(0);
    vm_space_destroy(p->space);
    pmm_free_page(p->kernel_stack);
    kfree(p);
    log_info("Ring-3 process exited; user pages and kernel stack reclaimed.");
}
static void process_entry(void *arg){
    demo_process_t *p=(demo_process_t *)arg;
    task_set_kernel_stack_page(p->kernel_stack);
    task_set_cleanup(process_cleanup,p);
    syscall_set_current_space(p->space);
    vm_space_activate(p->space);
    enter_user_mode(USER_CODE,USER_STACK+PAGE_SIZE-16);
}
int process_launch_demo(void){
    demo_process_t *p=kmalloc(sizeof(*p));
    if(!p)return -1;
    memset(p,0,sizeof(*p));
    p->space=vm_space_create();
    if(!p->space){kfree(p);return -1;}
    void *code=pmm_alloc_page();
    void *stack=pmm_alloc_page();
    p->kernel_stack=pmm_alloc_page();
    if(!code||!stack||!p->kernel_stack){
        if(code)pmm_free_page(code);
        if(stack)pmm_free_page(stack);
        if(p->kernel_stack)pmm_free_page(p->kernel_stack);
        vm_space_destroy(p->space);kfree(p);return -1;
    }
    size_t code_size=(size_t)(user_blob_end-user_blob_start);
    if(code_size>PAGE_SIZE){pmm_free_page(code);pmm_free_page(stack);pmm_free_page(p->kernel_stack);vm_space_destroy(p->space);kfree(p);return -1;}
    memcpy(code,user_blob_start,code_size);
    uint64_t code_flags=VM_FLAG_USER;
    uint64_t stack_flags=VM_FLAG_USER|VM_FLAG_WRITE;
    if(cpu_nx_enabled())stack_flags|=VM_FLAG_NO_EXECUTE;
    if(vm_space_map_page(p->space,USER_CODE,pmm_virt_to_phys(code),code_flags)!=0){
        pmm_free_page(code);pmm_free_page(stack);pmm_free_page(p->kernel_stack);vm_space_destroy(p->space);kfree(p);return -1;
    }
    if(vm_space_map_page(p->space,USER_STACK,pmm_virt_to_phys(stack),stack_flags)!=0){
        pmm_free_page(stack);pmm_free_page(p->kernel_stack);vm_space_destroy(p->space);kfree(p);return -1;
    }
    if(task_create("Ring-3 Demo",process_entry,p,1)<0){
        vm_space_destroy(p->space);pmm_free_page(p->kernel_stack);kfree(p);return -1;
    }
    log_info("Created isolated ring-3 demo process.");
    return 0;
}
