#include "kernel.h"
#define MAX_TASKS 32
typedef struct{char name[24];void(*entry)(void*);void*arg;uint64_t next;uint32_t interval;bool active;} task_t;
static task_t tasks[MAX_TASKS];static uint32_t count;static uint64_t cycles;
int task_create(const char *name,void(*entry)(void*),void *arg,uint32_t interval){if(!entry||count>=MAX_TASKS)return -1;task_t*t=&tasks[count];size_t i=0;while(name&&name[i]&&i<23){t->name[i]=name[i];i++;}t->name[i]=0;t->entry=entry;t->arg=arg;t->interval=interval?interval:1;t->next=timer_ticks();t->active=true;return (int)count++;}
void scheduler_init(void){memset(tasks,0,sizeof(tasks));count=0;cycles=0;log_info("Cooperative task scheduler initialized.");}
void scheduler_run_once(void){uint64_t now=timer_ticks();for(uint32_t i=0;i<count;i++){task_t*t=&tasks[i];if(t->active&&now>=t->next){t->next=now+t->interval;t->entry(t->arg);}}cycles++;}
