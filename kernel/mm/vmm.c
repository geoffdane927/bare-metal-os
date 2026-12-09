#include "kernel.h"
#define VM_PRESENT 0x001ULL
#define VM_WRITE   0x002ULL
#define VM_USER    0x004ULL
#define VM_HUGE    0x080ULL
#define VM_ADDR    0x000ffffffffff000ULL
struct vm_space { uint64_t *root; uint64_t root_phys; };
static uint64_t hhdm_base;
static uint64_t *kernel_root;
static uint64_t *active_root;
static bool canonical(uint64_t v){uint64_t top=v>>48;return ((v&(1ULL<<47))?top==0xffff:top==0);}
static uint64_t *entry_table(uint64_t entry){return (uint64_t *)(uintptr_t)(hhdm_base+(entry&VM_ADDR));}
static void *phys_to_hhdm(uint64_t phys){return (void *)(uintptr_t)(hhdm_base+(phys&VM_ADDR));}
static uint64_t *walk_next(uint64_t *root,uint16_t index,bool create,bool user){
    uint64_t *entry=&root[index];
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
static int map_on_root(uint64_t *root,uint64_t virt,uint64_t phys,uint64_t flags){
    if(!root||!canonical(virt)||(virt&(PAGE_SIZE-1))||(phys&(PAGE_SIZE-1)))return -1;
    if((flags&VM_FLAG_NO_EXECUTE)&&!cpu_nx_enabled())return -1;
    bool user=(flags&VM_USER)!=0;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t *pdpt=walk_next(root,i4,true,user);if(!pdpt)return -1;
    uint64_t *pd=walk_next(pdpt,i3,true,user);if(!pd)return -1;
    uint64_t *pt=walk_next(pd,i2,true,user);if(!pt)return -1;
    if(pt[i1]&VM_PRESENT)return -1;
    pt[i1]=(phys&VM_ADDR)|(flags&(0xfff|VM_FLAG_NO_EXECUTE))|VM_PRESENT;
    if(root==active_root)__asm__ volatile("invlpg (%0)"::"r"((void *)(uintptr_t)virt):"memory");
    return 0;
}
static uint64_t translate_on_root(uint64_t *root,uint64_t virt){
    if(!root||!canonical(virt))return 0;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t e4=root[i4];if(!(e4&VM_PRESENT))return 0;
    uint64_t *pdpt=entry_table(e4);uint64_t e3=pdpt[i3];if(!(e3&VM_PRESENT))return 0;
    if(e3&VM_HUGE)return (e3&0x000fffffc0000000ULL)|(virt&0x3fffffffULL);
    uint64_t *pd=entry_table(e3);uint64_t e2=pd[i2];if(!(e2&VM_PRESENT))return 0;
    if(e2&VM_HUGE)return (e2&0x000fffffffe00000ULL)|(virt&0x1fffffULL);
    uint64_t *pt=entry_table(e2);uint64_t e1=pt[i1];if(!(e1&VM_PRESENT))return 0;
    return (e1&VM_ADDR)|(virt&(PAGE_SIZE-1));
}
void vm_init(uint64_t hhdm){
    hhdm_base=hhdm;
    uint64_t cr3;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));
    kernel_root=(uint64_t *)(uintptr_t)(hhdm_base+(cr3&VM_ADDR));
    active_root=kernel_root;
    if(!hhdm_base||!kernel_root)panic("Cannot initialize virtual memory manager");
    log_info("Virtual memory manager attached to Limine's active page tables.");
}
int vm_map_page(uint64_t virt,uint64_t phys,uint64_t flags){return map_on_root(active_root,virt,phys,flags);}
int vm_unmap_page(uint64_t virt){
    if(!active_root||!canonical(virt)||(virt&(PAGE_SIZE-1)))return -1;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t *pdpt=walk_next(active_root,i4,false,false);if(!pdpt)return -1;
    uint64_t *pd=walk_next(pdpt,i3,false,false);if(!pd)return -1;
    uint64_t *pt=walk_next(pd,i2,false,false);if(!pt||!(pt[i1]&VM_PRESENT))return -1;
    pt[i1]=0;__asm__ volatile("invlpg (%0)"::"r"((void *)(uintptr_t)virt):"memory");return 0;
}
uint64_t vm_translate(uint64_t virt){return translate_on_root(active_root,virt);}
struct vm_space *vm_space_create(void){
    if(!kernel_root)return 0;
    struct vm_space *space=kmalloc(sizeof(*space));if(!space)return 0;
    uint64_t *root=pmm_alloc_page();if(!root){kfree(space);return 0;}
    for(uint16_t i=256;i<512;i++)root[i]=kernel_root[i];
    space->root=root;space->root_phys=pmm_virt_to_phys(root);
    return space;
}
void vm_space_activate(struct vm_space *space){
    if(!space){active_root=kernel_root;uint64_t cr3=pmm_virt_to_phys(kernel_root);__asm__ volatile("mov %0,%%cr3"::"r"(cr3):"memory");return;}
    active_root=space->root;
    __asm__ volatile("mov %0,%%cr3"::"r"(space->root_phys):"memory");
}
int vm_space_map_page(struct vm_space *space,uint64_t virt,uint64_t phys,uint64_t flags){
    if(!space||virt>=0x0000800000000000ULL||!(flags&VM_USER))return -1;
    return map_on_root(space->root,virt,phys,flags|VM_USER);
}
int vm_space_unmap_page(struct vm_space *space,uint64_t virt,uint64_t *physical_out){
    if(!space||virt>=0x0000800000000000ULL||!canonical(virt)||(virt&(PAGE_SIZE-1)))return -1;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t *pdpt=walk_next(space->root,i4,false,false);if(!pdpt)return -1;
    uint64_t *pd=walk_next(pdpt,i3,false,false);if(!pd)return -1;
    uint64_t *pt=walk_next(pd,i2,false,false);if(!pt||!(pt[i1]&VM_PRESENT))return -1;
    if(physical_out)*physical_out=pt[i1]&VM_ADDR;
    pt[i1]=0;
    if(space->root==active_root)__asm__ volatile("invlpg (%0)"::"r"((void *)(uintptr_t)virt):"memory");
    return 0;
}
uint64_t vm_space_translate(struct vm_space *space,uint64_t virt){return space?translate_on_root(space->root,virt):0;}
static void destroy_user_tables(uint64_t *root){
    for(uint16_t i4=0;i4<256;i4++){
        uint64_t e4=root[i4];if(!(e4&VM_PRESENT))continue;
        uint64_t *pdpt=entry_table(e4);
        for(uint16_t i3=0;i3<512;i3++){
            uint64_t e3=pdpt[i3];if(!(e3&VM_PRESENT)||(e3&VM_HUGE))continue;
            uint64_t *pd=entry_table(e3);
            for(uint16_t i2=0;i2<512;i2++){
                uint64_t e2=pd[i2];if(!(e2&VM_PRESENT)||(e2&VM_HUGE))continue;
                uint64_t *pt=entry_table(e2);
                for(uint16_t i1=0;i1<512;i1++)if(pt[i1]&VM_PRESENT)pmm_free_page(phys_to_hhdm(pt[i1]&VM_ADDR));
                pmm_free_page(pt);
            }
            pmm_free_page(pd);
        }
        pmm_free_page(pdpt);
        root[i4]=0;
    }
}
void vm_space_destroy(struct vm_space *space){
    if(!space)return;
    if(space->root==active_root)vm_space_activate(0);
    destroy_user_tables(space->root);
    pmm_free_page(space->root);
    kfree(space);
}

void vm_self_test(void){
    vm_space_t *space=vm_space_create();
    if(!space)panic("Unable to create test address space");
    void *page=pmm_alloc_page();
    if(!page){vm_space_destroy(space);panic("Unable to allocate test user page");}
    uint64_t phys=pmm_virt_to_phys(page);
    uint64_t flags=VM_FLAG_USER|VM_FLAG_WRITE;
    if(cpu_nx_enabled())flags|=VM_FLAG_NO_EXECUTE;
    if(vm_space_map_page(space,0x00400000,phys,flags)!=0){
        pmm_free_page(page);vm_space_destroy(space);panic("Unable to map test user page");
    }
    if(vm_space_translate(space,0x00400000)!=phys){
        vm_space_destroy(space);panic("User page translation test failed");
    }
    vm_space_activate(space);
    volatile uint64_t *probe=(volatile uint64_t *)(uintptr_t)0x00400000;
    *probe=0x4e4f56414f534f53ULL;
    if(*probe!=0x4e4f56414f534f53ULL)panic("User page read/write test failed");
    vm_space_activate(0);
    vm_space_destroy(space);
    log_info("Virtual address-space create/map/activate/translate/destroy self-test passed.");
}

static uint64_t *leaf_on_root(uint64_t *root,uint64_t virt){
    if(!root||!canonical(virt))return 0;
    uint16_t i4=(virt>>39)&0x1ff,i3=(virt>>30)&0x1ff,i2=(virt>>21)&0x1ff,i1=(virt>>12)&0x1ff;
    uint64_t e4=root[i4];if(!(e4&VM_PRESENT))return 0;
    uint64_t *pdpt=entry_table(e4);uint64_t e3=pdpt[i3];if(!(e3&VM_PRESENT)||(e3&VM_HUGE))return 0;
    uint64_t *pd=entry_table(e3);uint64_t e2=pd[i2];if(!(e2&VM_PRESENT)||(e2&VM_HUGE))return 0;
    uint64_t *pt=entry_table(e2);return &pt[i1];
}
bool vm_space_access_ok(vm_space_t *space,uint64_t virt,size_t length,bool write){
    if(!space||virt>=0x0000800000000000ULL||virt+length<virt||virt+length>0x0000800000000000ULL)return false;
    uint64_t end=virt+length,cur=virt;
    while(cur<end){
        uint64_t *leaf=leaf_on_root(space->root,cur);
        if(!leaf||!(*leaf&VM_PRESENT)||!(*leaf&VM_USER)||(write&&!(*leaf&VM_WRITE)))return false;
        cur=(cur&~(PAGE_SIZE-1))+PAGE_SIZE;
    }
    return true;
}
