#include "kernel.h"
#define PMM_MAX_PHYS (8ULL * 1024ULL * 1024ULL * 1024ULL)
#define PMM_MAX_PAGES (PMM_MAX_PHYS / PAGE_SIZE)
#define PMM_BITMAP_BYTES (PMM_MAX_PAGES / 8)
static uint8_t frame_bitmap[PMM_BITMAP_BYTES];
static const uint8_t bit_masks[8]={1,2,4,8,16,32,64,128};
static uint64_t hhdm_base, free_pages, total_pages, search_hint;
static inline bool bit_used(uint64_t p){return (frame_bitmap[p>>3]&bit_masks[p&7])!=0;}
static inline void set_used(uint64_t p){frame_bitmap[p>>3]|=bit_masks[p&7];}
static inline void set_free(uint64_t p){frame_bitmap[p>>3]&=(uint8_t)~bit_masks[p&7];}
static uint8_t count_bits(uint8_t v){
    v=(uint8_t)((v&0x55)+((v>>1)&0x55));
    v=(uint8_t)((v&0x33)+((v>>2)&0x33));
    return (uint8_t)((v+(v>>4))&0x0f);
}
void pmm_init(struct limine_memmap_response *map,uint64_t hhdm){
    hhdm_base=hhdm;
    if(!map||!hhdm)panic("Limine memory map or HHDM missing");
    memset(frame_bitmap,0xff,sizeof(frame_bitmap));
    free_pages=0;total_pages=0;search_hint=256;
    for(uint64_t i=0;i<map->entry_count;i++){
        struct limine_memmap_entry *e=map->entries[i];
        if(!e||e->type!=LIMINE_MEMMAP_USABLE||e->length==0)continue;
        uint64_t first=(e->base+PAGE_SIZE-1)/PAGE_SIZE;
        uint64_t last=(e->base+e->length)/PAGE_SIZE;
        if(last>PMM_MAX_PAGES)last=PMM_MAX_PAGES;
        if(first<256)first=256;
        if(first>=last)continue;
        while(first<last&&(first&7)){
            if(bit_used(first)){set_free(first);free_pages++;total_pages++;}
            first++;
        }
        uint64_t full_end=last&~7ULL;
        if(full_end<first)full_end=first;
        for(uint64_t b=first>>3;b<(full_end>>3);b++){
            uint8_t used=frame_bitmap[b];
            uint8_t count=count_bits(used);
            free_pages+=count;total_pages+=count;frame_bitmap[b]=0;
        }
        for(uint64_t p=full_end;p<last;p++){
            if(bit_used(p)){set_free(p);free_pages++;total_pages++;}
        }
    }
    if(!free_pages)panic("No usable physical frames below 8 GiB");
    log_info("Physical frame allocator ready (bitmap allocator with free support).");
}
void *pmm_alloc_page(void){
    uint64_t flags=irq_save();
    if(!free_pages){irq_restore(flags);return 0;}
    for(uint64_t pass=0;pass<2;pass++){
        uint64_t begin=pass?256:search_hint;
        uint64_t end=pass?search_hint:PMM_MAX_PAGES;
        for(uint64_t p=begin;p<end;p++)if(!bit_used(p)){
            set_used(p);free_pages--;search_hint=p+1;
            void *v=(void *)(uintptr_t)(hhdm_base+p*PAGE_SIZE);
            memset(v,0,PAGE_SIZE);
            irq_restore(flags);
            return v;
        }
    }
    irq_restore(flags);
    return 0;
}
void pmm_free_page(void *page){
    if(!page)return;
    uint64_t flags=irq_save();
    uint64_t v=(uint64_t)(uintptr_t)page;
    if(v<hhdm_base){irq_restore(flags);return;}
    uint64_t phys=v-hhdm_base;
    if((phys&(PAGE_SIZE-1))||phys>=PMM_MAX_PHYS){irq_restore(flags);return;}
    uint64_t p=phys/PAGE_SIZE;
    if(p<256||!bit_used(p)){irq_restore(flags);return;}
    set_free(p);free_pages++;if(p<search_hint)search_hint=p;
    irq_restore(flags);
}
void pmm_free_phys_page(uint64_t phys){if(phys<PMM_MAX_PHYS)pmm_free_page((void *)(uintptr_t)(hhdm_base+phys));}
uint64_t pmm_virt_to_phys(const void *ptr){uint64_t v=(uint64_t)(uintptr_t)ptr;return v>=hhdm_base?v-hhdm_base:0;}
uint64_t pmm_pages_total(void){return total_pages;}
uint64_t pmm_pages_free(void){return free_pages;}
