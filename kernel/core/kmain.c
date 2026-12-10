#include "kernel.h"
#include "boot.h"
void kmain(void){
    serial_init();
    log_info("NovaOS kernel booting.");
    if(!boot_protocol_supported())panic("Bootloader does not support requested Limine base revision");
    if(!boot_memmap())panic("Limine did not provide a memory map");
    if(!boot_hhdm())panic("Limine did not provide HHDM");
    framebuffer_init(boot_framebuffer());
    framebuffer_splash();
    pmm_init(boot_memmap(),boot_hhdm());
    vm_init(boot_hhdm());
    cpu_init();
    gdt_init();
    interrupts_init();
    pci_init();
    ata_init();
    blockdev_self_test();
    novafs_init(blockdev_get("hda"));
    heap_init();
    vm_self_test();
    vfs_init();
    vfs_list("/");
    keyboard_init();
    ps2_mouse_init();
    timer_init(100);
    shell_init();
    scheduler_init();
    apps_init();
    app_list();
    app_launch("System Monitor");
    app_launch("Clock Service");
    app_launch("Kernel Console");
    if(process_launch_demo()!=0)log_warn("Ring-3 demo process could not be created.");
    if(process_launch_fault_demo()!=0)log_warn("Ring-3 fault test process could not be created.");
    log_info("Kernel initialization complete. Entering background scheduler.");
    for(;;){scheduler_run_once();__asm__ volatile("hlt");}
}
