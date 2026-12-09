#include "kernel.h"
extern const uint8_t _binary_user_demo_elf_start[],_binary_user_demo_elf_end[];
extern const uint8_t _binary_user_fault_demo_elf_start[],_binary_user_fault_demo_elf_end[];
#define VFS_NAME_MAX 31
#define VFS_PATH_MAX 127
#define VFS_FILE_CAPACITY 2048
#define VFS_MAX_FDS 32
#define VFS_O_CREATE 1
#define VFS_O_TRUNC  2
enum { VFS_DIRECTORY=1,VFS_FILE=2 };
typedef struct vfs_node {
    char name[VFS_NAME_MAX+1];
    uint8_t type;
    struct vfs_node *parent,*child,*next;
    uint8_t *data;
    size_t size,capacity;
} vfs_node_t;
typedef struct {vfs_node_t *node;size_t offset;bool used;bool disk;int disk_fd;} vfs_fd_t;
static vfs_node_t root;
static vfs_fd_t descriptors[VFS_MAX_FDS];
static vfs_node_t *find_child(vfs_node_t *parent,const char *name){
    for(vfs_node_t *n=parent->child;n;n=n->next)if(strcmp(n->name,name)==0)return n;
    return 0;
}
static vfs_node_t *resolve(const char *path){
    if(!path||path[0]!='/')return 0;
    vfs_node_t *node=&root;
    size_t pos=1;
    while(path[pos]){
        while(path[pos]=='/')pos++;
        if(!path[pos])break;
        char part[VFS_NAME_MAX+1];size_t n=0;
        while(path[pos]&&path[pos]!='/'&&n<VFS_NAME_MAX)part[n++]=path[pos++];
        if(path[pos]&&path[pos]!='/')return 0;
        part[n]=0;
        if(!n||node->type!=VFS_DIRECTORY)return 0;
        node=find_child(node,part);
        if(!node)return 0;
    }
    return node;
}
static vfs_node_t *resolve_parent(const char *path,char *name){
    if(!path||path[0]!='/'||strlen(path)>VFS_PATH_MAX)return 0;
    size_t len=strlen(path);while(len>1&&path[len-1]=='/')len--;
    size_t slash=len;while(slash>0&&path[slash-1]!='/')slash--;
    size_t n=len-slash;if(!n||n>VFS_NAME_MAX)return 0;
    memcpy(name,path+slash,n);name[n]=0;
    if(slash<=1)return &root;
    char parent_path[VFS_PATH_MAX+1];memcpy(parent_path,path,slash-1);parent_path[slash-1]=0;
    return resolve(parent_path);
}
static vfs_node_t *create_node(vfs_node_t *parent,const char *name,uint8_t type){
    if(!parent||parent->type!=VFS_DIRECTORY||find_child(parent,name))return 0;
    vfs_node_t *n=kmalloc(sizeof(*n));if(!n)return 0;
    memset(n,0,sizeof(*n));size_t i=0;while(name[i]&&i<VFS_NAME_MAX){n->name[i]=name[i];i++;}
    n->name[i]=0;n->type=type;n->parent=parent;
    if(!parent->child)parent->child=n;else{vfs_node_t *tail=parent->child;while(tail->next)tail=tail->next;tail->next=n;}
    return n;
}
static int vfs_mkdir_impl(const char *path){
    char name[VFS_NAME_MAX+1];vfs_node_t *parent=resolve_parent(path,name);
    if(!parent)return -1;
    if(find_child(parent,name))return -1;
    return create_node(parent,name,VFS_DIRECTORY)?0:-1;
}
static int vfs_create_file_impl(const char *path){
    char name[VFS_NAME_MAX+1];vfs_node_t *parent=resolve_parent(path,name);
    if(!parent)return -1;
    return create_node(parent,name,VFS_FILE)?0:-1;
}
static int vfs_open_impl(const char *path,uint32_t flags){
    if(path&&path[0]=='/'&&path[1]=='d'&&path[2]=='i'&&path[3]=='s'&&path[4]=='k'&&path[5]=='/'){
        int disk_fd=novafs_open(path+6,flags);if(disk_fd<0)return -1;
        for(int fd=3;fd<VFS_MAX_FDS;fd++)if(!descriptors[fd].used){memset(&descriptors[fd],0,sizeof(descriptors[fd]));descriptors[fd].used=true;descriptors[fd].disk=true;descriptors[fd].disk_fd=disk_fd;return fd;}
        novafs_close(disk_fd);return -1;
    }
    vfs_node_t *node=resolve(path);
    if(!node&&(flags&VFS_O_CREATE)){if(vfs_create_file(path)!=0)return -1;node=resolve(path);}
    if(!node||node->type!=VFS_FILE)return -1;
    for(int fd=3;fd<VFS_MAX_FDS;fd++)if(!descriptors[fd].used){
        descriptors[fd].node=node;descriptors[fd].offset=0;descriptors[fd].used=true;
        if(flags&VFS_O_TRUNC)node->size=0;
        return fd;
    }
    return -1;
}
static int vfs_close_impl(int fd){
    if(fd<3||fd>=VFS_MAX_FDS||!descriptors[fd].used)return -1;
    if(descriptors[fd].disk){int result=novafs_close(descriptors[fd].disk_fd);memset(&descriptors[fd],0,sizeof(descriptors[fd]));return result;}
    memset(&descriptors[fd],0,sizeof(descriptors[fd]));return 0;
}
static int vfs_read_impl(int fd,void *buffer,size_t length){
    if(fd<3||fd>=VFS_MAX_FDS||!descriptors[fd].used||!buffer)return -1;
    vfs_fd_t *f=&descriptors[fd];if(f->disk)return novafs_read(f->disk_fd,buffer,length);vfs_node_t *n=f->node;
    size_t remain=n->size>f->offset?n->size-f->offset:0;
    if(length>remain)length=remain;
    if(length)memcpy(buffer,n->data+f->offset,length);
    f->offset+=length;return (int)length;
}
static int vfs_write_impl(int fd,const void *buffer,size_t length){
    if(fd<3||fd>=VFS_MAX_FDS||!descriptors[fd].used||(!buffer&&length))return -1;
    vfs_fd_t *f=&descriptors[fd];if(f->disk)return novafs_write(f->disk_fd,buffer,length);vfs_node_t *n=f->node;
    if(length>VFS_FILE_CAPACITY-f->offset)return -1;
    if(!n->data){n->data=kmalloc(VFS_FILE_CAPACITY);if(!n->data)return -1;n->capacity=VFS_FILE_CAPACITY;}
    if(length)memcpy(n->data+f->offset,buffer,length);
    f->offset+=length;if(f->offset>n->size)n->size=f->offset;return (int)length;
}
static void vfs_list_impl(const char *path){
    if(path&&strcmp(path,"/disk")==0){novafs_list();return;}
    vfs_node_t *dir=resolve(path);if(!dir||dir->type!=VFS_DIRECTORY){serial_write("not a directory\n");return;}
    for(vfs_node_t *n=dir->child;n;n=n->next){serial_write(n->name);if(n->type==VFS_DIRECTORY)serial_putc('/');serial_putc(' ');}
    serial_putc('\n');
}

int vfs_mkdir(const char *path){uint64_t flags=irq_save();int result=vfs_mkdir_impl(path);irq_restore(flags);return result;}
int vfs_create_file(const char *path){uint64_t flags=irq_save();int result=vfs_create_file_impl(path);irq_restore(flags);return result;}
int vfs_open(const char *path,uint32_t flags_arg){uint64_t flags=irq_save();int result=vfs_open_impl(path,flags_arg);irq_restore(flags);return result;}
int vfs_close(int fd){uint64_t flags=irq_save();int result=vfs_close_impl(fd);irq_restore(flags);return result;}
int vfs_read(int fd,void *buffer,size_t length){uint64_t flags=irq_save();int result=vfs_read_impl(fd,buffer,length);irq_restore(flags);return result;}
int vfs_write(int fd,const void *buffer,size_t length){uint64_t flags=irq_save();int result=vfs_write_impl(fd,buffer,length);irq_restore(flags);return result;}
void vfs_list(const char *path){uint64_t flags=irq_save();vfs_list_impl(path);irq_restore(flags);}

static void install_embedded_elf(const char *ram_path,const char *disk_path,const uint8_t *start,const uint8_t *end){
    size_t image_size=(size_t)(end-start);
    if(image_size>VFS_FILE_CAPACITY)panic("Embedded user ELF exceeds RAM filesystem file limit");
    int fd=vfs_open(ram_path,VFS_O_CREATE|VFS_O_TRUNC);
    if(fd<0||vfs_write(fd,start,image_size)!=(int)image_size)panic("Cannot install embedded ELF in RAM filesystem");
    vfs_close(fd);
    fd=vfs_open(disk_path,0);
    if(fd>=0){vfs_close(fd);return;}
    fd=vfs_open(disk_path,VFS_O_CREATE);
    if(fd>=0){
        if(vfs_write(fd,start,image_size)!=(int)image_size)panic("Cannot persist embedded ELF");
        vfs_close(fd);
        serial_write("Installed ");serial_write(disk_path);serial_write(" on persistent storage.\n");
    }else{
        serial_write("Persistent ELF unavailable; using RAM copy: ");serial_write(ram_path);serial_putc('\n');
    }
}
void vfs_init(void){
    memset(&root,0,sizeof(root));memset(descriptors,0,sizeof(descriptors));
    root.name[0]='/';root.name[1]=0;root.type=VFS_DIRECTORY;
    if(vfs_mkdir("/system")||vfs_mkdir("/home")||vfs_mkdir("/tmp")||vfs_mkdir("/disk"))panic("Cannot initialize RAM filesystem directories");
    int fd=vfs_open("/system/motd.txt",VFS_O_CREATE);
    if(fd<0)panic("Cannot create RAM filesystem message");
    static const char welcome[]="Welcome to NovaOS. This is the in-memory filesystem.\n";
    if(vfs_write(fd,welcome,sizeof(welcome)-1)<0)panic("Cannot write RAM filesystem message");
    vfs_close(fd);
    install_embedded_elf("/system/demo.elf","/disk/demo.elf",_binary_user_demo_elf_start,_binary_user_demo_elf_end);
    install_embedded_elf("/system/fault.elf","/disk/fault.elf",_binary_user_fault_demo_elf_start,_binary_user_fault_demo_elf_end);
    log_info("VFS initialized with RAM filesystem and persistent disk mount.");
}
