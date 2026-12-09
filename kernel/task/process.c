#include "kernel.h"
typedef struct {
    vm_space_t *space;
    void *kernel_stack;
    uint64_t entry;
    uint64_t user_stack;
} process_t;
extern void enter_user_mode(uint64_t entry,uint64_t user_stack) __attribute__((noreturn));
#define USER_STACK 0x00007fffffffd000ULL
static void process_cleanup(void *arg){
    process_t *p=(process_t *)arg;
    vm_space_destroy(p->space);
    pmm_free_page(p->kernel_stack);
    kfree(p);
    log_info("Ring-3 ELF process exited; user pages and kernel stack reclaimed.");
}
static void process_entry(void *arg){
    process_t *p=(process_t *)arg;
    task_set_kernel_stack_page(p->kernel_stack);
    task_set_cleanup(process_cleanup,p);
    task_set_address_space(p->space);
    vm_space_activate(p->space);
    enter_user_mode(p->entry,p->user_stack);
}
int process_launch(const char *path){
    process_t *p=kmalloc(sizeof(*p));
    if(!p)return -1;
    memset(p,0,sizeof(*p));
    p->space=vm_space_create();
    if(!p->space){kfree(p);return -1;}
    uint8_t *image=kmalloc(2048);
    if(!image){vm_space_destroy(p->space);kfree(p);return -1;}
    int fd=vfs_open(path,0);
    if(fd<0){kfree(image);vm_space_destroy(p->space);kfree(p);return -1;}
    int image_size=vfs_read(fd,image,2048);
    vfs_close(fd);
    int load_result=image_size>0?elf_load(p->space,image,(size_t)image_size,&p->entry):-1;
    kfree(image);
    if(load_result!=0){vm_space_destroy(p->space);kfree(p);return -1;}
    void *stack=pmm_alloc_page();
    p->kernel_stack=pmm_alloc_page();
    if(!stack||!p->kernel_stack){
        if(stack)pmm_free_page(stack);
        if(p->kernel_stack)pmm_free_page(p->kernel_stack);
        vm_space_destroy(p->space);kfree(p);return -1;
    }
    uint64_t stack_flags=VM_FLAG_USER|VM_FLAG_WRITE;
    if(cpu_nx_enabled())stack_flags|=VM_FLAG_NO_EXECUTE;
    if(vm_space_map_page(p->space,USER_STACK,pmm_virt_to_phys(stack),stack_flags)!=0){
        pmm_free_page(stack);pmm_free_page(p->kernel_stack);vm_space_destroy(p->space);kfree(p);return -1;
    }
    p->user_stack=USER_STACK+PAGE_SIZE-16;
    if(task_create("ELF User Process",process_entry,p,1)<0){
        vm_space_destroy(p->space);pmm_free_page(p->kernel_stack);kfree(p);return -1;
    }
    serial_write("Loaded ");serial_write(path);serial_write(" into an isolated ring-3 process.\n");
    return 0;
}

int process_launch_demo(void){
    if(process_launch("/disk/demo.elf")==0)return 0;
    return process_launch("/system/demo.elf");
}

int process_launch_fault_demo(void){
    if(process_launch("/disk/fault.elf")==0)return 0;
    return process_launch("/system/fault.elf");
}
