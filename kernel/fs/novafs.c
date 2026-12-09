#include "kernel.h"
#include "blockdev.h"
#define NOVAFS_MAGIC "NOVAFS1"
#define NOVAFS_MAX_SECTORS 32768u
#define NOVAFS_BITMAP_SECTORS 8u
#define NOVAFS_INODE_SECTORS 8u
#define NOVAFS_INODE_COUNT 64u
#define NOVAFS_FILE_SECTORS 4u
#define NOVAFS_FILE_CAPACITY (NOVAFS_FILE_SECTORS*512u)
typedef struct __attribute__((packed)) {
    char magic[8];
    uint32_t version,sector_size,total_sectors;
    uint32_t bitmap_start,bitmap_sectors,inode_start,inode_sectors,data_start,root_inode;
    uint8_t reserved[468];
} novafs_super_t;
typedef struct __attribute__((packed)) {
    uint8_t used,type;
    uint16_t parent;
    char name[28];
    uint32_t size,start_sector,sector_count;
    uint8_t reserved[20];
} novafs_inode_t;
typedef struct {uint16_t inode;uint32_t offset;bool used;} novafs_fd_t;
static block_device_t *disk;
static uint32_t total_sectors;
static uint8_t bitmap[NOVAFS_BITMAP_SECTORS*512];
static novafs_inode_t inodes[NOVAFS_INODE_COUNT];
static novafs_fd_t descriptors[16];
static bool mounted;
static bool bit_used(uint32_t sector){return (bitmap[sector>>3]&(1u<<(sector&7)))!=0;}
static void bit_set(uint32_t sector){bitmap[sector>>3]|=(uint8_t)(1u<<(sector&7));}
static int save_metadata(void){
    if(blockdev_write(disk,1,NOVAFS_BITMAP_SECTORS,bitmap)!=0)return -1;
    if(blockdev_write(disk,9,NOVAFS_INODE_SECTORS,inodes)!=0)return -1;
    return 0;
}
static int format_disk(void){
    memset(bitmap,0,sizeof(bitmap));memset(inodes,0,sizeof(inodes));
    for(uint32_t i=0;i<17;i++)bit_set(i);
    bit_set(total_sectors-1);
    inodes[0].used=1;inodes[0].type=2;inodes[0].parent=0;memcpy(inodes[0].name,"/",2);
    novafs_super_t sb;memset(&sb,0,sizeof(sb));memcpy(sb.magic,NOVAFS_MAGIC,7);
    sb.version=1;sb.sector_size=512;sb.total_sectors=total_sectors;
    sb.bitmap_start=1;sb.bitmap_sectors=NOVAFS_BITMAP_SECTORS;
    sb.inode_start=9;sb.inode_sectors=NOVAFS_INODE_SECTORS;sb.data_start=17;sb.root_inode=0;
    if(blockdev_write(disk,0,1,&sb)!=0||save_metadata()!=0)return -1;
    log_info("NovaFS formatted persistent disk.");
    return 0;
}
static int mount_disk(void){
    novafs_super_t sb;
    if(blockdev_read(disk,0,1,&sb)!=0)return -1;
    bool blank=true;
    const uint8_t *raw=(const uint8_t *)&sb;
    for(size_t i=0;i<sizeof(sb);i++)if(raw[i]){blank=false;break;}
    if(blank)return 1;
    if(sb.magic[0]!='N'||sb.magic[1]!='O'||sb.magic[2]!='V'||sb.magic[3]!='A'||sb.magic[4]!='F'||sb.magic[5]!='S'||sb.magic[6]!='1')return -1;
    if(sb.version!=1||sb.sector_size!=512||sb.total_sectors<17+NOVAFS_FILE_SECTORS||sb.total_sectors>total_sectors||sb.bitmap_start!=1||sb.bitmap_sectors!=NOVAFS_BITMAP_SECTORS||sb.inode_start!=9||sb.inode_sectors!=NOVAFS_INODE_SECTORS||sb.data_start!=17||sb.root_inode!=0)return -1;
    total_sectors=sb.total_sectors;
    if(blockdev_read(disk,1,NOVAFS_BITMAP_SECTORS,bitmap)!=0||blockdev_read(disk,9,NOVAFS_INODE_SECTORS,inodes)!=0)return -1;
    if(!inodes[0].used||inodes[0].type!=2)return -1;
    for(uint32_t i=0;i<17;i++)if(!bit_used(i))return -1;
    for(uint16_t i=1;i<NOVAFS_INODE_COUNT;i++){
        novafs_inode_t *node=&inodes[i];
        if(!node->used)continue;
        if(node->type!=1||node->parent!=0||node->size>NOVAFS_FILE_CAPACITY||
           node->sector_count!=NOVAFS_FILE_SECTORS||node->start_sector<17||
           node->start_sector>total_sectors-1-node->sector_count)return -1;
        size_t name_length=0;
        while(name_length<sizeof(node->name)&&node->name[name_length])name_length++;
        if(!name_length||name_length==sizeof(node->name))return -1;
        for(size_t n=0;n<name_length;n++)if(node->name[n]=='/')return -1;
        for(uint16_t j=1;j<i;j++)if(inodes[j].used){\n            if(strcmp(inodes[j].name,node->name)==0)return -1;\n            uint32_t other_start=inodes[j].start_sector;\n            uint32_t other_end=other_start+inodes[j].sector_count;\n            uint32_t this_end=node->start_sector+node->sector_count;\n            if(node->start_sector<other_end&&other_start<this_end)return -1;\n        }
        for(uint32_t s=0;s<node->sector_count;s++)if(!bit_used(node->start_sector+s))return -1;
    }
    bit_set(total_sectors-1);
    if(save_metadata()!=0)return -1;
    return 0;
}
void novafs_init(block_device_t *device){
    disk=0;mounted=false;memset(descriptors,0,sizeof(descriptors));
    if(!device||device->sector_size!=512){log_warn("NovaFS: no compatible block device; /disk is unavailable.");return;}
    disk=device;total_sectors=(uint32_t)(device->sector_count<NOVAFS_MAX_SECTORS?device->sector_count:NOVAFS_MAX_SECTORS);
    if(total_sectors<17+NOVAFS_FILE_SECTORS){log_warn("NovaFS: disk is too small.");disk=0;return;}
    int mount_result=mount_disk();
    bool recovered=mount_result==0;
    if(mount_result>0){
        if(format_disk()!=0){log_warn("NovaFS: initial format failed.");disk=0;return;}
    }else if(mount_result<0){
        log_warn("NovaFS: disk contains an unknown or corrupt filesystem; refusing to format it.");
        disk=0;return;
    }
    mounted=true;
    if(recovered)log_info("NovaFS recovered existing filesystem from disk.");
    log_info("NovaFS mounted on persistent block device.");
}
bool novafs_ready(void){return mounted;}
static int find_inode(const char *name){
    for(uint16_t i=1;i<NOVAFS_INODE_COUNT;i++)if(inodes[i].used&&inodes[i].type==1&&inodes[i].parent==0&&strcmp(inodes[i].name,name)==0)return (int)i;
    return -1;
}
static int allocate_sectors(uint32_t *start){
    for(uint32_t s=17;s+NOVAFS_FILE_SECTORS<=total_sectors;s++){
        bool free=true;for(uint32_t j=0;j<NOVAFS_FILE_SECTORS;j++)if(bit_used(s+j)){free=false;break;}
        if(free){for(uint32_t j=0;j<NOVAFS_FILE_SECTORS;j++)bit_set(s+j);*start=s;return 0;}
    }
    return -1;
}
int novafs_open(const char *name,uint32_t flags){
    if(!mounted||!name||!name[0]||strlen(name)>27)return -1;
    for(const char *p=name;*p;p++)if(*p=='/')return -1;
    int inode=find_inode(name);
    if(inode<0&&(flags&VFS_OPEN_CREATE)){
        for(uint16_t i=1;i<NOVAFS_INODE_COUNT;i++)if(!inodes[i].used){
            uint32_t start;if(allocate_sectors(&start)!=0)return -1;
            memset(&inodes[i],0,sizeof(inodes[i]));inodes[i].used=1;inodes[i].type=1;inodes[i].parent=0;
            size_t n=strlen(name);memcpy(inodes[i].name,name,n);inodes[i].name[n]=0;
            inodes[i].start_sector=start;inodes[i].sector_count=NOVAFS_FILE_SECTORS;
            if(save_metadata()!=0)return -1;
            inode=(int)i;break;
        }
    }
    if(inode<0)return -1;
    if(flags&VFS_OPEN_TRUNC){inodes[inode].size=0;if(save_metadata()!=0)return -1;}
    for(uint16_t i=0;i<16;i++)if(!descriptors[i].used){descriptors[i].used=true;descriptors[i].inode=(uint16_t)inode;descriptors[i].offset=0;return (int)i;}
    return -1;
}
int novafs_close(int fd){
    if(fd<0||fd>=16||!descriptors[fd].used)return -1;
    memset(&descriptors[fd],0,sizeof(descriptors[fd]));return 0;
}
int novafs_read(int fd,void *buffer,size_t length){
    if(fd<0||fd>=16||!descriptors[fd].used||!buffer)return -1;
    novafs_fd_t *f=&descriptors[fd];novafs_inode_t *node=&inodes[f->inode];
    size_t remain=node->size>f->offset?node->size-f->offset:0;if(length>remain)length=remain;
    uint8_t sector[512];size_t done=0;
    while(done<length){
        uint32_t sector_index=(uint32_t)(f->offset/512);size_t offset=f->offset%512;
        size_t chunk=512-offset;if(chunk>length-done)chunk=length-done;
        if(blockdev_read(disk,node->start_sector+sector_index,1,sector)!=0)return -1;
        memcpy((uint8_t *)buffer+done,sector+offset,chunk);done+=chunk;f->offset+=chunk;
    }
    return (int)done;
}
int novafs_write(int fd,const void *buffer,size_t length){
    if(fd<0||fd>=16||!descriptors[fd].used||(!buffer&&length))return -1;
    novafs_fd_t *f=&descriptors[fd];novafs_inode_t *node=&inodes[f->inode];
    if(length>NOVAFS_FILE_CAPACITY-f->offset)return -1;
    uint8_t sector[512];size_t done=0;
    while(done<length){
        uint32_t sector_index=(uint32_t)(f->offset/512);size_t offset=f->offset%512;
        size_t chunk=512-offset;if(chunk>length-done)chunk=length-done;
        if(offset||chunk<512){if(blockdev_read(disk,node->start_sector+sector_index,1,sector)!=0)return -1;}
        else memset(sector,0,sizeof(sector));
        memcpy(sector+offset,(const uint8_t *)buffer+done,chunk);
        if(blockdev_write(disk,node->start_sector+sector_index,1,sector)!=0)return -1;
        done+=chunk;f->offset+=chunk;
    }
    if(f->offset>node->size)node->size=f->offset;
    if(save_metadata()!=0)return -1;
    return (int)done;
}
void novafs_list(void){
    if(!mounted){serial_write("no persistent disk mounted\n");return;}
    for(uint16_t i=1;i<NOVAFS_INODE_COUNT;i++)if(inodes[i].used&&inodes[i].type==1){serial_write(inodes[i].name);serial_putc(' ');}
    serial_putc('\n');
}
