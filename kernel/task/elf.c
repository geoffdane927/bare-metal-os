#include "kernel.h"
#define ELF_PT_LOAD 1u
#define ELF_PF_X 1u
#define ELF_PF_W 2u
#define ELF_USER_LIMIT 0x0000800000000000ULL
typedef struct __attribute__((packed)) {
    uint8_t ident[16];
    uint16_t type,machine;
    uint32_t version;
    uint64_t entry,phoff,shoff;
    uint32_t flags;
    uint16_t ehsize,phentsize,phnum,shentsize,shnum,shstrndx;
} elf64_header_t;
typedef struct __attribute__((packed)) {
    uint32_t type,flags;
    uint64_t offset,vaddr,paddr,filesz,memsz,align;
} elf64_program_header_t;
static bool valid_ident(const uint8_t *id){
    return id[0]==0x7f&&id[1]=='E'&&id[2]=='L'&&id[3]=='F'&&id[4]==2&&id[5]==1&&id[6]==1;
}
int elf_load(vm_space_t *space,const void *image,size_t image_size,uint64_t *entry_out){
    if(!space||!image||image_size<sizeof(elf64_header_t)||!entry_out)return -1;
    const uint8_t *bytes=(const uint8_t *)image;
    const elf64_header_t *eh=(const elf64_header_t *)bytes;
    if(!valid_ident(eh->ident)||eh->type!=2||eh->machine!=62||eh->version!=1||eh->ehsize!=sizeof(*eh)||eh->phentsize!=sizeof(elf64_program_header_t)||!eh->phnum||eh->phnum>16)return -1;
    if(eh->phoff>image_size||((uint64_t)eh->phnum*sizeof(elf64_program_header_t))>image_size-eh->phoff)return -1;
    if(eh->entry>=ELF_USER_LIMIT)return -1;
    bool entry_executable=false;
    for(uint16_t i=0;i<eh->phnum;i++){
        const elf64_program_header_t *ph=(const elf64_program_header_t *)(bytes+eh->phoff+(uint64_t)i*sizeof(*ph));
        if(ph->type!=ELF_PT_LOAD)continue;
        if((ph->flags&(ELF_PF_W|ELF_PF_X))==(ELF_PF_W|ELF_PF_X)||ph->filesz>ph->memsz||ph->offset>image_size||ph->filesz>image_size-ph->offset||ph->vaddr< PAGE_SIZE||ph->vaddr+ph->memsz<ph->vaddr||ph->vaddr+ph->memsz>ELF_USER_LIMIT)return -1;
        if(ph->align>1&&((ph->align&(ph->align-1))||((ph->vaddr-ph->offset)&(ph->align-1))))return -1;
        if((ph->flags&ELF_PF_X)&&ph->filesz&&eh->entry>=ph->vaddr&&eh->entry<ph->vaddr+ph->filesz)entry_executable=true;
        uint64_t start=ph->vaddr&~(PAGE_SIZE-1);
        uint64_t end=(ph->vaddr+ph->memsz+PAGE_SIZE-1)&~(PAGE_SIZE-1);
        if(end<start)return -1;
        for(uint64_t va=start;va<end;va+=PAGE_SIZE){
            if(vm_space_translate(space,va))return -1;
            void *frame=pmm_alloc_page();if(!frame)return -1;
            uint64_t flags=VM_FLAG_USER;
            if(ph->flags&ELF_PF_W)flags|=VM_FLAG_WRITE;
            if(!(ph->flags&ELF_PF_X)&&cpu_nx_enabled())flags|=VM_FLAG_NO_EXECUTE;
            if(vm_space_map_page(space,va,pmm_virt_to_phys(frame),flags)!=0){pmm_free_page(frame);return -1;}
            uint64_t copy_start=va>ph->vaddr?va:ph->vaddr;
            uint64_t file_end=ph->vaddr+ph->filesz;
            uint64_t page_end=va+PAGE_SIZE;
            uint64_t copy_end=file_end<page_end?file_end:page_end;
            if(copy_start<copy_end){
                size_t destination=(size_t)(copy_start-va);
                size_t source=(size_t)(ph->offset+copy_start-ph->vaddr);
                size_t amount=(size_t)(copy_end-copy_start);
                memcpy((uint8_t *)frame+destination,bytes+source,amount);
            }
        }
    }
    if(!entry_executable)return -1;
    *entry_out=eh->entry;
    return 0;
}
