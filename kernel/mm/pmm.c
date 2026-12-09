#include "kernel.h"
static uint64_t hhdm_base, next_phys, end_phys, total_pages;
void pmm_init(struct limine_memmap_response *map,uint64_t hhdm){hhdm_base=hhdm;if(!map||!hhdm)panic("Limine memory map or HHDM missing");for(uint64_t i=0;i<map->entry_count;i++){struct limine_memmap_entry *e=map->entries[i];if(e->type==LIMINE_MEMMAP_USABLE){uint64_t start=(e->base+PAGE_SIZE-1)&~(PAGE_SIZE-1);uint64_t end=(e->base+e->length)&~(PAGE_SIZE-1);if(end>start){total_pages+=(end-start)/PAGE_SIZE;if(!next_phys&&end>0x100000){next_phys=start<0x100000?0x100000:start;end_phys=end;}}}}if(!next_phys)panic("No usable physical memory region found");log_info("Physical frame allocator ready (bump allocator; no free yet).");}
void *pmm_alloc_page(void){if(next_phys+PAGE_SIZE>end_phys)return 0;uint64_t p=next_phys;next_phys+=PAGE_SIZE;void *v=(void*)(uintptr_t)(hhdm_base+p);memset(v,0,PAGE_SIZE);return v;}
uint64_t pmm_pages_total(void){return total_pages;}
