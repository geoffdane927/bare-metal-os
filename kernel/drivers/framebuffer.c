#include "kernel.h"
static struct limine_framebuffer *fb;
static inline void pixel(uint64_t x,uint64_t y,uint32_t c){if(!fb||x>=fb->width||y>=fb->height||fb->bpp!=32)return;*(volatile uint32_t*)((uint8_t*)fb->address+y*fb->pitch+x*4)=c;}
void framebuffer_init(struct limine_framebuffer *f){fb=f;if(!f||f->memory_model!=LIMINE_FRAMEBUFFER_RGB||f->bpp!=32){log_warn("No compatible 32-bit RGB framebuffer; serial mode only.");fb=0;return;}log_info("Framebuffer initialized.");}
void framebuffer_splash(void){if(!fb)return;for(uint64_t y=0;y<fb->height;y++){uint32_t shade=(uint32_t)(12+(y*12/(fb->height?fb->height:1)));for(uint64_t x=0;x<fb->width;x++)pixel(x,y,((shade+((x*8)/(fb->width?fb->width:1)))<<16)|((shade+8)<<8)|(shade+28));}
int64_t cx=(int64_t)(fb->width/2),cy=(int64_t)(fb->height/2);for(int r=0;r<5;r++)for(int y=-42;y<=42;y++)for(int x=-42;x<=42;x++){int d=x*x+y*y;if(d<(42-r*5)*(42-r*5)&&d>(34-r*5)*(34-r*5))pixel((uint64_t)(cx+x),(uint64_t)(cy+y),0x0034d8ff);}
for(int y=-3;y<=3;y++)for(int x=-70;x<=70;x++)pixel((uint64_t)(cx+x),(uint64_t)(cy+62+y),0x007c5cff);
}
