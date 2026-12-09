#include "kernel.h"
#include "boot.h"
void kmain(void){serial_init();log_info("NovaOS kernel booting.");if(!boot_memmap())panic("Limine did not provide a memory map");if(!boot_hhdm())panic("Limine did not provide HHDM");framebuffer_init(boot_framebuffer());framebuffer_splash();pmm_init(boot_memmap(),boot_hhdm());heap_init();cpu_init();interrupts_init();timer_init(100);scheduler_init();apps_init();app_list();app_launch("System Monitor");app_launch("Clock Service");log_info("Kernel initialization complete. Entering background scheduler.");for(;;){scheduler_run_once();__asm__ volatile("hlt");}}
