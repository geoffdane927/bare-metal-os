#include "kernel.h"
#define CONSOLE_LINE_MAX 127
static char line[CONSOLE_LINE_MAX+1];
static size_t line_length;
static bool prompt_shown;
static void print_number(uint64_t value){
    char digits[24];size_t n=0;
    if(!value)digits[n++]='0';
    while(value&&n<sizeof(digits)){digits[n++]=(char)('0'+value%10);value/=10;}
    while(n)serial_putc(digits[--n]);
}
static void prompt(void){serial_write("NovaOS> ");prompt_shown=true;}
static void command_help(void){
    serial_write("Commands: help, ls [path], cat <path>, mem, ticks, pci, apps, run <app>, echo <text>, clear\n");
}
static void command_execute(void){
    line[line_length]=0;
    char *cmd=line;
    while(*cmd==' ')cmd++;
    if(!*cmd)return;
    if(!strcmp(cmd,"help"))command_help();
    else if(!strcmp(cmd,"ls"))vfs_list("/");
    else if(!strncmp(cmd,"ls ",3))vfs_list(cmd+3);
    else if(!strncmp(cmd,"cat ",4)){
        int fd=vfs_open(cmd+4,0);
        if(fd<0)serial_write("cat: file not found\n");
        else{
            char buffer[96];int got;
            while((got=vfs_read(fd,buffer,sizeof(buffer)))>0)
                for(int i=0;i<got;i++)serial_putc(buffer[i]);
            vfs_close(fd);
            if(got<0)serial_write("\ncat: read error\n");
            else if(!got)serial_putc('\n');
        }
    }else if(!strcmp(cmd,"mem")){
        serial_write("Physical pages total=");print_number(pmm_pages_total());
        serial_write(" free=");print_number(pmm_pages_free());serial_putc('\n');
    }else if(!strcmp(cmd,"ticks")){
        serial_write("Timer ticks: ");print_number(timer_ticks());serial_putc('\n');
    }else if(!strcmp(cmd,"pci"))pci_list();
    else if(!strcmp(cmd,"apps"))app_list();
    else if(!strncmp(cmd,"run ",4)){
        if(app_launch(cmd+4)!=0)serial_write("run: unable to launch app\n");
    }else if(!strncmp(cmd,"echo ",5)){
        serial_write(cmd+5);serial_putc('\n');
    }else if(!strcmp(cmd,"clear"))serial_write("\033[2J\033[H");
    else serial_write("Unknown command. Type help.\n");
}
void console_task(void *arg){
    (void)arg;
    if(!prompt_shown){
        serial_write("\nNovaOS kernel console. Type help for commands.\n");
        prompt();
    }
    for(;;){
        int c=serial_getchar();
        if(c<0)c=keyboard_getchar();
        if(c<0)break;
        if(c=='\r'||c=='\n'){
            serial_putc('\n');
            command_execute();
            line_length=0;
            prompt_shown=false;
            prompt();
        }else if(c==8||c==127){
            if(line_length){line_length--;serial_write("\b \b");}
        }else if(c>=32&&c<127){
            if(line_length<CONSOLE_LINE_MAX){line[line_length++]=(char)c;serial_putc((char)c);}
            else serial_putc('\a');
        }
    }
}
