#include <stddef.h>
extern void console_write(const char *);
extern void console_clear(void);
extern int console_getchar(void);
extern int keyboard_getchar(void);
extern void pci_scan(void);
static char line[80];
static size_t length;
static int equal(const char *a,const char *b) {
    while (*a&&*b&&*a==*b) { ++a; ++b; }
    return *a==0&&*b==0;
}
static void prompt(void) { console_write("nova:/# "); }
static void execute(void) {
    line[length]=0;
    if (equal(line,"help")) {
        console_write("Commands: help, pci, clear, version\r\n");
    } else if (equal(line,"pci")) {
        pci_scan();
    } else if (equal(line,"clear")) {
        console_clear();
    } else if (equal(line,"version")) {
        console_write("NovaOS legacy 32-bit live kernel\r\n");
    } else if (length) {
        console_write("Unknown command. Type help.\r\n");
    }
    length=0;
    line[0]=0;
    prompt();
}
void shell_run(void) {
    console_write("\r\nNovaOS live shell. Type help.\r\n");
    prompt();
    for (;;) {
        int c=console_getchar();
        if (c<0) c=keyboard_getchar();
        if (c<0) { __asm__ volatile ("pause"); continue; }
        if (c=='\r'||c=='\n') {
            console_write("\r\n");
            execute();
        } else if (c==8||c==127) {
            if (length) { --length; line[length]=0; console_write("\b \b"); }
        } else if (c>=32&&c<127&&length<sizeof(line)-1) {
            line[length++]=(char)c;
            char s[2]={(char)c,0}; console_write(s);
        }
    }
}
