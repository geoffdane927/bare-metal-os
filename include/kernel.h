#ifndef NOVA_KERNEL_H
#define NOVA_KERNEL_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "blockdev.h"
#include "mouse.h"
#define PAGE_SIZE 4096UL
#define ARRAY_LEN(a) (sizeof(a)/sizeof((a)[0]))
#define VM_FLAG_WRITE 0x002ULL
#define VM_FLAG_USER 0x004ULL
#define VM_FLAG_CACHE_DISABLE 0x010ULL
#define VM_FLAG_NO_EXECUTE (1ULL<<63)
#define VFS_OPEN_CREATE 1u
#define VFS_OPEN_TRUNC 2u
struct interrupt_frame { uint64_t rip,cs,flags,rsp,ss; };
void timer_irq_handler(struct interrupt_frame *frame) __attribute__((interrupt));
extern void *isr_stub_table[32];
void exception_dispatch(void *frame) __attribute__((noreturn));
uint64_t irq_save(void); void irq_restore(uint64_t flags);
void pic_eoi(void); void pic_eoi_irq(uint8_t irq); void keyboard_init(void); int keyboard_getchar(void);
void keyboard_irq_handler(struct interrupt_frame *frame) __attribute__((interrupt));
void ata_init(void); void pci_init(void); size_t pci_device_count(void); void pci_list(void);
void serial_init(void); int serial_getchar(void); void serial_write(const char *s); void serial_putc(char c);
void log_info(const char *s); void log_warn(const char *s); void panic(const char *s) __attribute__((noreturn));
void framebuffer_init(struct limine_framebuffer *fb); void framebuffer_splash(void);
uint64_t pmm_virt_to_phys(const void *ptr); void pmm_free_phys_page(uint64_t phys);
typedef struct vm_space vm_space_t;
void vm_init(uint64_t hhdm); void vm_self_test(void);
vm_space_t *vm_space_create(void); void vm_space_activate(vm_space_t *space); int vm_space_map_page(vm_space_t *space,uint64_t virt,uint64_t phys,uint64_t flags); int vm_space_unmap_page(vm_space_t *space,uint64_t virt,uint64_t *physical_out); uint64_t vm_space_translate(vm_space_t *space,uint64_t virt); bool vm_space_access_ok(vm_space_t *space,uint64_t virt,size_t length,bool write); void vm_space_destroy(vm_space_t *space); int vm_map_page(uint64_t virt,uint64_t phys,uint64_t flags); int vm_unmap_page(uint64_t virt); uint64_t vm_translate(uint64_t virt);
void pmm_init(struct limine_memmap_response *map,uint64_t hhdm); void *pmm_alloc_page(void); void pmm_free_page(void *page); uint64_t pmm_pages_total(void); uint64_t pmm_pages_free(void);
void blockdev_self_test(void); void heap_init(void); void *kmalloc(size_t n); void kfree(void *p);
void gdt_init(void); void tss_set_rsp0(uint64_t stack_top);
bool cpu_nx_enabled(void); void cpu_init(void); void interrupts_init(void); void timer_init(uint32_t hz); uint64_t timer_ticks(void);
void scheduler_init(void); void task_yield(void); void task_set_kernel_stack_page(void *page); void task_set_cleanup(void (*cleanup)(void *),void *arg); void task_exit_current(void) __attribute__((noreturn)); int task_create(const char *name,void (*entry)(void *),void *arg,uint32_t interval); void scheduler_run_once(void); void task_list(void); void scheduler_preempt(void); void task_sleep_ticks(uint64_t ticks); uint64_t task_current_id(void);
int task_fd_allocate(int kernel_fd); int task_fd_get(int fd); int task_fd_close(int fd); void task_set_address_space(vm_space_t *space); vm_space_t *task_current_address_space(void); int process_launch(const char *path); int process_launch_demo(void); int process_launch_fault_demo(void);
int elf_load(vm_space_t *space,const void *image,size_t image_size,uint64_t *entry_out);
int vfs_mkdir(const char *path); int vfs_create_file(const char *path); void novafs_init(block_device_t *device); bool novafs_ready(void); int novafs_open(const char *name,uint32_t flags); int novafs_close(int fd); int novafs_read(int fd,void *buffer,size_t length); int novafs_write(int fd,const void *buffer,size_t length); void novafs_list(void);
void vfs_init(void); int vfs_open(const char *path,uint32_t flags); int vfs_close(int fd); int vfs_read(int fd,void *buffer,size_t length); int vfs_write(int fd,const void *buffer,size_t length); void vfs_list(const char *path);
void ata_init(void);
void shell_init(void); void shell_poll(void);
void apps_init(void); int app_launch(const char *name); void app_list(void);
void *memset(void *d,int c,size_t n); void *memcpy(void *d,const void *s,size_t n); size_t strlen(const char *s); int strcmp(const char *a,const char *b); int strncmp(const char *a,const char *b,size_t n); int memcmp(const void *a,const void *b,size_t n);
#endif
