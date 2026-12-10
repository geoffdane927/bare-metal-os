#include "kernel.h"
#define KEY_QUEUE_SIZE 128
static volatile uint8_t queue[KEY_QUEUE_SIZE];
static volatile uint32_t qhead,qtail;
static volatile bool shift_down,caps_lock;
static const uint8_t normal_map[128]={
    0,27,49,50,51,52,53,54,55,56,57,48,45,61,8,9,
    113,119,101,114,116,121,117,105,111,112,91,93,13,0,97,115,
    100,102,103,104,106,107,108,59,39,96,0,92,122,120,99,118,98,110,109,44,46,47,0,42,0,32
};
static const uint8_t shift_map[128]={
    0,27,33,64,35,36,37,94,38,42,40,41,95,43,8,9,
    81,87,69,82,84,89,85,73,79,80,123,125,13,0,65,83,
    68,70,71,72,74,75,76,58,34,126,0,124,90,88,67,86,66,78,77,60,62,63,0,42,0,32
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
        uint8_t c=shift_down?shift_map[code]:normal_map[code];
        if(c>='a'&&c<='z'&&caps_lock!=shift_down)c=(uint8_t)(c-'a'+'A');
        if(c){
            uint32_t next=(qhead+1)%KEY_QUEUE_SIZE;
            if(next!=qtail){queue[qhead]=c;qhead=next;}
        }
    }
    pic_eoi();
}
void keyboard_init(void){
    qhead=qtail=0;shift_down=false;caps_lock=false;
    for(uint32_t n=0;n<100000&&(inb(0x64)&2);n++){}
    outb(0x64,0xae);
    for(uint32_t n=0;n<100000&&(inb(0x64)&2);n++){}
    outb(0x60,0xf4);
    for(uint32_t n=0;n<100000;n++)if(inb(0x64)&1){(void)inb(0x60);break;}
    outb(0x21,0xf9);
    log_info("PS/2 keyboard enabled (set-1 scancode translation).");
}
int keyboard_getchar(void){
    if(qtail==qhead)return -1;
    uint8_t c=queue[qtail];qtail=(qtail+1)%KEY_QUEUE_SIZE;return c;
}
