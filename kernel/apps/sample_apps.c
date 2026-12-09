#include "kernel.h"
static uint64_t monitor_runs,clock_runs;
void app_system_monitor(void *arg){(void)arg;monitor_runs++;if(monitor_runs==1)log_info("System Monitor background service online.");if(monitor_runs%10==0){serial_write("[monitor] scheduler heartbeat; physical pages detected: ");char b[24];uint64_t n=pmm_pages_total();int i=0;if(!n)b[i++]='0';while(n&&i<20){b[i++]=(char)('0'+n%10);n/=10;}while(i)serial_putc(b[--i]);serial_putc('\n');}}
void app_clock_service(void *arg){(void)arg;clock_runs++;if(clock_runs==1)log_info("Clock Service background task online.");}
