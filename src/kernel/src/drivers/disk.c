#include "filesystem/disk.h"
#include "io/kprintf.h"
#include "macros.h"
#include "memory/mem.h"
#include "memory/kmalloc.h"
#include "filedescriptors/filedescriptors.h"
#include "uabi/rpos/errno.h"

#define INODE_SIZE(node)        ((u64) ((u64) (node)->i_size_high << 32 | (node)->i_size_lo))

static inline u64 file_size(const ext4_inode* node){
    return (((u64) node->i_size_high << 32) | node->i_size_lo);
}

int disk_open(struct file_s* file){
    return TRUE;
}

int disk_read(struct file_s* file, char* buf, u64 count){
    if(!file->inode) return -1;

    ext4_inode* node = file->inode;

    if((node->i_mode & 0xF000) == S_IFDIR){
        ERROR("Reading is not allowed on a directory.\n");
        return -EISDIR;
    }

    u64 f_size = file_size(node);

    if(file->pos >= f_size) return 0;

    int n_read = read(file, buf, MIN(count, f_size - file->pos));
    if(IS_ERR(n_read)){
        ERROR("Could not perform disk read.\n");
    }

    return n_read;
}

int disk_write(struct file_s* file, const char* buf, u64 count){
    WARNING("Disk writing not yet implemented.\n");
    return 0;
}

int disk_ioctl(file_t* fd, u64 cmd, u64 arg){
    return 0;
}

int disk_close(struct file_s* file){
    return 0;
}