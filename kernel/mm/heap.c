#include "kernel.h"
struct heap_block{size_t size;struct heap_block *next;};
static uint8_t *heap_cursor;static uint8_t *heap_end;
void heap_init(void){heap_cursor=pmm_alloc_page();if(!heap_cursor)panic("Cannot initialize heap");heap_end=heap_cursor+PAGE_SIZE;log_info("Kernel heap initialized (page-backed bump allocator).");}
void *kmalloc(size_t n){if(!n)n=1;n=(n+15)&~(size_t)15;if(!heap_cursor)heap_init();if(heap_cursor+n>heap_end){uint8_t *p=pmm_alloc_page();if(!p)return 0;heap_cursor=p;heap_end=p+PAGE_SIZE;}void *r=heap_cursor;heap_cursor+=n;return r;}
void kfree(void *p){(void)p;/* Free-list support will be added with the virtual memory manager. */}
