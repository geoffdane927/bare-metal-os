#include "kernel.h"
#define HEAP_MAGIC 0x4e4f564148454150ULL
typedef struct heap_block { uint64_t magic; size_t size; bool free; struct heap_block *next; } heap_block_t;
static heap_block_t *blocks;
static bool heap_add_page(void){
    uint8_t *page=pmm_alloc_page();
    if(!page)return false;
    heap_block_t *b=(heap_block_t *)page;
    b->magic=HEAP_MAGIC;b->size=PAGE_SIZE-sizeof(*b);b->free=true;b->next=blocks;blocks=b;
    return true;
}
void heap_init(void){log_info("[heap] entering heap_init");blocks=0;if(!heap_add_page())panic("Cannot initialize heap");log_info("Kernel heap initialized (reusable page-backed allocator).");}
void *kmalloc(size_t n){
    if(!n)n=1;
    n=(n+15)&~(size_t)15;
    if(n>PAGE_SIZE-sizeof(heap_block_t))return 0;
    if(!blocks)heap_init();
    for(;;){
        for(heap_block_t *b=blocks;b;b=b->next){
            if(b->magic!=HEAP_MAGIC)panic("Kernel heap metadata corrupted");
            if(!b->free||b->size<n)continue;
            if(b->size>=n+sizeof(heap_block_t)+16){
                heap_block_t *split=(heap_block_t *)((uint8_t *)(b+1)+n);
                split->magic=HEAP_MAGIC;split->size=b->size-n-sizeof(*split);split->free=true;split->next=b->next;b->next=split;b->size=n;
            }
            b->free=false;return (void *)(b+1);
        }
        if(!heap_add_page())return 0;
    }
}
void kfree(void *p){
    if(!p)return;
    heap_block_t *b=((heap_block_t *)p)-1;
    if(b->magic!=HEAP_MAGIC||b->free)panic("Invalid or duplicate kernel heap free");
    b->free=true;
}
