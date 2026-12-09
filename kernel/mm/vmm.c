#include "kernel.h"
#define VM_PRESENT 0x001ULL
#define VM_WRITE   0x002ULL
#define VM_USER    0x004ULL
#define VM_HUGE    0x080ULL
#define VM_ADDR    0x000ffffffffff000ULL
static uint64_t hhdm_base;
static uint64_t *pml4;
static bool canonical(uint64_t v){uint64_t top=v>>48;return ((v&(1ULL<<47))?top==0xffff:top==0);}
static uint64_t *entry_table(uint64_t entry){return (uint64_t *)(uintptr_t)(hhdm_base+(entry&VM_ADDR));}
static uint64_t *walk_next(uint64_t *table,uint16_t index,bool create,bool user){
    uint64_t *entry=&table[index];
    if(!(*entry&VM_PRESENT)){
        if(!create)return 0;
        void *page=pmm_alloc_page();if(!page)return 0;
        *entry=pmm_virt_to_phys(page)|VM_PRESENT|VM_WRITE|(user?VM_USER:0);
    }else{
        if(*entry&VM_HUGE)return 0;
        if(user)*entry|=VM_USER;
    }
    return entry_table(*entry);
}
void vm_init(uint64_t hhdm){
    hhdm_base=hhdm;
    uint64_t cr3;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));
    pml4=(uint64_t *)(uintptr_t)(hhdm_base+(cr3&VM_ADDR));
    if(!hhdm_base||!pml4)panic("Cannot initialize virtual memory manager");
    log_info("Virtual memory manager attached to Limine's active page tables.");
}
int vm_map_page(uint64_t virt,uint64_t phys,uint64_t flags){
    if(!pml4||!canonical(virt)||(virt&(PAGE_SIZE-1))||(phys&(PAGE_SIZE-1)))return -1;
    bool user=(flags&VM_USER)!=0;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t *pdpt=walk_next(pml4,i4,true,user);if(!pdpt)return -1;
    uint64_t *pd=walk_next(pdpt,i3,true,user);if(!pd)return -1;
    uint64_t *pt=walk_next(pd,i2,true,user);if(!pt)return -1;
    if(pt[i1]&VM_PRESENT)return -1;
    pt[i1]=(phys&VM_ADDR)|(flags&(0xfff|VM_FLAG_NO_EXECUTE))|VM_PRESENT;
    __asm__ volatile("invlpg (%0)"::"r"((void *)(uintptr_t)virt):"memory");
    return 0;
}
int vm_unmap_page(uint64_t virt){
    if(!pml4||!canonical(virt)||(virt&(PAGE_SIZE-1)))return -1;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t *pdpt=walk_next(pml4,i4,false,false);if(!pdpt)return -1;
    uint64_t *pd=walk_next(pdpt,i3,false,false);if(!pd)return -1;
    uint64_t *pt=walk_next(pd,i2,false,false);if(!pt||!(pt[i1]&VM_PRESENT))return -1;
    pt[i1]=0;
    __asm__ volatile("invlpg (%0)"::"r"((void *)(uintptr_t)virt):"memory");
    return 0;
}
uint64_t vm_translate(uint64_t virt){
    if(!pml4||!canonical(virt))return 0;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t e4=pml4[i4];if(!(e4&VM_PRESENT))return 0;
    uint64_t *pdpt=entry_table(e4);uint64_t e3=pdpt[i3];if(!(e3&VM_PRESENT))return 0;
    if(e3&VM_HUGE)return (e3&0x000fffffc0000000ULL)|(virt&0x3fffffffULL);
    uint64_t *pd=entry_table(e3);uint64_t e2=pd[i2];if(!(e2&VM_PRESENT))return 0;
    if(e2&VM_HUGE)return (e2&0x000fffffffe00000ULL)|(virt&0x1fffffULL);
    uint64_t *pt=entry_table(e2);uint64_t e1=pt[i1];if(!(e1&VM_PRESENT))return 0;
    return (e1&VM_ADDR)|(virt&(PAGE_SIZE-1));
}
