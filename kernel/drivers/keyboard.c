#include "kernel.h"
#define KEY_QUEUE_SIZE 128
static volatile uint8_t queue[KEY_QUEUE_SIZE];
static volatile uint32_t qhead,qtail;
static volatile bool shift_down,caps_lock;
static const char normal_map[128]={
    0,27,'1','2','3','4','5','6','7','8','9','0','-','=','\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,'a','s',
    'd','f','g','h','j','k','l',';','\'','`',0,'\\','z','x','c','v','b','n','m',',','.','/',0,'*',0,' '
};
static const char shift_map[128]={
    0,27,'!','@','#','$','%','^','&','*','(',')','_','+','\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n',0,'A','S',
    'D','F','G','H','J','K','L',':','"','~',0,'|','Z','X','C','V','B','N','M','<','>','?',0,'*',0,' '
};
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
void keyboard_irq_handler(struct interrupt_frame *frame) __attribute__((interrupt));
void keyboard_irq_handler(struct interrupt_frame *frame){
    (void)frame;
    uint8_t code=inb(0x60);
    if(code==0x2a||code==0x36){shift_down=true;pic_eoi();return;}
    if(code==0xaa||code==0xb6){shift_down=false;pic_eoi();return;}
    if(code==0x3a){caps_lock=!caps_lock;pic_eoi();return;}
    if(code&0x80){pic_eoi();return;}
    if(code<128){
        char c=shift_down?shift_map[code]:normal_map[code];
        if(c>='a'&&c<='z'&&caps_lock!=shift_down)c=(char)(c-'a'+'A');
        if(c){
            uint32_t next=(qhead+1)%KEY_QUEUE_SIZE;
            if(next!=qtail){queue[qhead]=(uint8_t)c;qhead=next;}
        }
    }
    pic_eoi();
}
void keyboard_init(void){
    qhead=qtail=0;shift_down=false;caps_lock=false;
    for(uint32_t n=0;n<100000&& (inb(0x64)&2);n++){}
    outb(0x64,0xae);
    for(uint32_t n=0;n<100000&& (inb(0x64)&2);n++){}
    outb(0x60,0xf4);
    outb(0x21,0xfd);\n    log_info("PS/2 keyboard enabled (set-1 scancode translation).");
}
int keyboard_getchar(void){
    if(qtail==qhead)return -1;
    uint8_t c=queue[qtail];qtail=(qtail+1)%KEY_QUEUE_SIZE;return c;
}
