#include "kernel.h"
static char line[128];
static size_t line_length;
static void print_number(uint64_t value){
    char digits[24];size_t n=0;
    do{digits[n++]=(char)('0'+value%10);value/=10;}while(value&&n<sizeof(digits));
    while(n)serial_putc(digits[--n]);
}
static void print_signed(int32_t value){if(value<0){serial_putc('-');print_number((uint64_t)(-(int64_t)value));}else print_number((uint32_t)value);}
static void prompt(void){serial_write("nova:/# ");}
static void command_help(void){
    serial_write("Commands: help, ls [path], cat <path>, touch <path>, mkdir <path>, write <path> <text>, apps, run <app>, exec <elf>, ps, mem, uptime, pci, mouse, clear\n");
}
static void execute(char *input){
    char *arg=input;while(*arg&&*arg!=' ')arg++;
    if(*arg){*arg++=0;while(*arg==' ')arg++;}
    if(strcmp(input,"help")==0){command_help();return;}
    if(strcmp(input,"ls")==0){vfs_list(*arg?arg:"/");return;}
    if(strcmp(input,"cat")==0){
        if(!*arg){serial_write("usage: cat /path\n");return;}
        int fd=vfs_open(arg,0);if(fd<0){serial_write("file not found\n");return;}
        char buffer[128];int n;
        while((n=vfs_read(fd,buffer,sizeof(buffer)-1))>0){buffer[n]=0;serial_write(buffer);}
        vfs_close(fd);if(n<0)serial_write("read error\n");return;
    }
    if(strcmp(input,"touch")==0){
        if(!*arg){serial_write("usage: touch /path\n");return;}
        int fd=vfs_open(arg,VFS_OPEN_CREATE);if(fd<0)serial_write("touch failed\n");else{vfs_close(fd);serial_write("created\n");}return;
    }
    if(strcmp(input,"mkdir")==0){
        if(!*arg){serial_write("usage: mkdir /path\n");return;}
        serial_write(vfs_mkdir(arg)==0?"directory created\n":"mkdir failed\n");return;
    }
    if(strcmp(input,"write")==0){
        if(!*arg){serial_write("usage: write /path text\n");return;}
        char *value=arg;while(*value&&*value!=' ')value++;
        if(!*value){serial_write("usage: write /path text\n");return;}
        *value++=0;while(*value==' ')value++;
        int fd=vfs_open(arg,VFS_OPEN_CREATE|VFS_OPEN_TRUNC);
        if(fd<0){serial_write("open failed\n");return;}
        int n=vfs_write(fd,value,strlen(value));vfs_close(fd);
        serial_write(n>=0?"written\n":"write failed\n");return;
    }
    if(strcmp(input,"exec")==0){
        if(!*arg){serial_write("usage: exec /path/program.elf\n");return;}
        int result=process_launch(arg);
        serial_write(result==0?"process started\n":"exec failed\n");return;
    }
    if(strcmp(input,"apps")==0){app_list();return;}
    if(strcmp(input,"ps")==0){task_list();return;}
    if(strcmp(input,"run")==0){
        if(!*arg){serial_write("usage: run <app name>\n");return;}
        if(app_launch(arg)!=0)serial_write("app launch failed\n");
        return;
    }
    if(strcmp(input,"pci")==0){pci_list();return;}
    if(strcmp(input,"mouse")==0){
        mouse_state_t state;ps2_mouse_get_state(&state);
        serial_write("Mouse x=");print_signed(state.x);
        serial_write(" y=");print_signed(state.y);
        serial_write(" buttons=");print_number(state.buttons);serial_putc('\n');return;
    }
    if(strcmp(input,"mem")==0){
        serial_write("Physical pages: ");print_number(pmm_pages_total());
        serial_write(" total, ");print_number(pmm_pages_free());serial_write(" free\n");return;
    }
    if(strcmp(input,"uptime")==0){
        serial_write("Uptime: ");print_number(timer_ticks()/100);serial_write(" seconds\n");return;
    }
    if(strcmp(input,"clear")==0){serial_write("\033[2J\033[H");return;}
    if(!*input)return;
    serial_write("unknown command: ");serial_write(input);serial_putc('\n');
}
void shell_init(void){
    line_length=0;memset(line,0,sizeof(line));
    serial_write("\nNovaOS terminal. Type 'help' for commands.\n");
    prompt();
}
static void handle_character(int c){
    if(c=='\r'||c=='\n'){
        serial_putc('\n');line[line_length]=0;
        uint64_t flags;__asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
        execute(line);
        if(flags&(1ULL<<9))__asm__ volatile("sti":::"memory");
        line_length=0;memset(line,0,sizeof(line));prompt();
    }else if(c==8||c==127){
        if(line_length){line[--line_length]=0;serial_write("\b \b");}
    }else if(c>=32&&c<127&&line_length<sizeof(line)-1){
        line[line_length++]=(char)c;serial_putc((char)c);
    }
}
void shell_poll(void){
    int c;
    while((c=serial_getchar())>=0)handle_character(c);
    while((c=keyboard_getchar())>=0)handle_character(c);
}

void console_task(void *arg){(void)arg;shell_poll();}
