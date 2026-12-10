#include "kernel.h"
#include "mouse.h"
#define PS2_STATUS 0x64
#define PS2_COMMAND 0x64
#define PS2_DATA 0x60
static volatile uint8_t packet[3];
static volatile uint8_t packet_index;
static volatile int32_t mouse_x,mouse_y;
static volatile uint8_t mouse_buttons;
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static int wait_input_clear(void){
    for(uint32_t i=0;i<100000;i++)if(!(inb(PS2_STATUS)&2))return 0;
    return -1;
}
static int wait_output_full(void){
    for(uint32_t i=0;i<100000;i++)if(inb(PS2_STATUS)&1)return 0;
    return -1;
}
void mouse_irq_handler(struct interrupt_frame *frame) __attribute__((interrupt));
void mouse_irq_handler(struct interrupt_frame *frame){
    (void)frame;
    uint8_t value=inb(PS2_DATA);
    if(packet_index==0){
        if(value&0x08)packet[packet_index++]=value;
    }else{
        packet[packet_index++]=value;
        if(packet_index==3){
            uint8_t flags=packet[0];
            if(!(flags&0xc0)){
                mouse_x+=(int8_t)packet[1];
                mouse_y-=(int8_t)packet[2];
            }
            mouse_buttons=flags&0x07;
            packet_index=0;
        }
    }
    pic_eoi_irq(12);
}
void ps2_mouse_init(void){
    packet_index=0;mouse_x=0;mouse_y=0;mouse_buttons=0;
    if(wait_input_clear()!=0){log_warn("PS/2 mouse controller busy; mouse disabled.");return;}
    outb(PS2_COMMAND,0xa8);
    if(wait_input_clear()!=0){log_warn("PS/2 mouse enable timed out.");return;}
    outb(PS2_COMMAND,0x20);
    if(wait_output_full()!=0){log_warn("PS/2 mouse configuration read timed out.");return;}
    uint8_t config=inb(PS2_DATA);
    config=(uint8_t)((config|0x02)&~0x20);
    if(wait_input_clear()!=0)return;
    outb(PS2_COMMAND,0x60);
    if(wait_input_clear()!=0)return;
    outb(PS2_DATA,config);
    if(wait_input_clear()!=0)return;
    outb(PS2_COMMAND,0xd4);
    if(wait_input_clear()!=0)return;
    outb(PS2_DATA,0xf4);
    if(wait_output_full()!=0){log_warn("PS/2 mouse did not acknowledge enable.");return;}
    uint8_t ack=inb(PS2_DATA);
    if(ack!=0xfa){log_warn("PS/2 mouse returned an invalid enable response.");return;}
    outb(0xa1,0xef);
    outb(0x21,0xf9);
    log_info("PS/2 mouse enabled (three-byte relative packets).");
}
void ps2_mouse_get_state(mouse_state_t *state){
    if(!state)return;
    uint64_t flags=irq_save();
    state->x=mouse_x;state->y=mouse_y;state->buttons=mouse_buttons;
    irq_restore(flags);
}
