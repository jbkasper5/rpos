#ifndef __DISK_H__
#define __DISK_H__

#include "macros.h"
#include "vfs/ext4/disk_types.h"
#include "drivers/emmc.h"
#include "utils/kprintf.h"
#include "mem/mem.h"
#include "mem/kmalloc.h"
#include "uabi/rpos/errno.h"

#define USER_FILESYSTEM_BASE 0x104000

extern fs rootfs;


void filesystem_init();
void print_partitions(mbr* master_boot_record);
void print_fat32_directory(sector* s);
void read_block(void* buf, u32 block_num);

// all originally static
size_t inode_to_sector(size_t inode_num, size_t* offset);
u64 inode_from_directory(ext4_dir_entry* dir, const char* name);
void print_dir(ext4_dir_entry* dir);

i64 read_inode(void* buf, u32 inode_num);

u64 lookup(ext4_inode* dirnode, char* name);

static inline u64 file_size(const ext4_inode* node){
    return (((u64) node->i_size_high << 32) | node->i_size_lo);
}

#endif
