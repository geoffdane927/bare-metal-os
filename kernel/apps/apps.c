#include "kernel.h"
#define MAX_APPS 16
typedef struct{const char*name;void(*start)(void);} app_t;
static app_t registry[MAX_APPS];static uint32_t app_count;
extern void app_system_monitor(void *arg);extern void app_clock_service(void *arg);extern void console_task(void *arg);
static void app_monitor_start(void){task_create("system-monitor",app_system_monitor,0,100);}
static void app_clock_start(void){task_create("clock-service",app_clock_service,0,100);}
static void app_console_start(void){task_create("kernel-console",console_task,0,1);}
static void register_app(const char*n,void(*fn)(void)){if(app_count<MAX_APPS)registry[app_count++]=(app_t){n,fn};}
void apps_init(void){app_count=0;register_app("System Monitor",app_monitor_start);register_app("Clock Service",app_clock_start);register_app("Kernel Console",app_console_start);log_info("Built-in application registry ready.");}
int app_launch(const char*n){for(uint32_t i=0;i<app_count;i++)if(!strcmp(n,registry[i].name)){registry[i].start();log_info("Application launched.");return 0;}log_warn("Requested app was not found.");return -1;}
void app_list(void){serial_write("Installed built-in apps:\n");for(uint32_t i=0;i<app_count;i++){serial_write(" - ");serial_write(registry[i].name);serial_putc('\n');}}
