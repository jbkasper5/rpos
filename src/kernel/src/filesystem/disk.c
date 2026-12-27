#include "filesystem/disk.h"
#include "io/kprintf.h"
#include "memory/mem.h"
#include "memory/kmalloc.h"

#include "uabi/rpos/errno.h"

fs rootfs;


void print_partitions(mbr* mbr){
    kprintf("Parsed MBR: \n");
    for(int i = 0; i < 4; i++){
        kprintf("  Partition %d: \n", i);
        if(mbr->partitions[i].type){
            kprintf("    Status:  0x%x\n", mbr->partitions[i].status);
            kprintf("    Type:    0x%x\n", mbr->partitions[i].type);
            kprintf("    LBA:     0x%x\n", mbr->partitions[i].first_lba_sector);
            kprintf("    Sectors: 0x%x\n", mbr->partitions[i].num_sectors);
        }else{
            kprintf("    EMPTY/UNUSED\n");
        }
    }
    kprintf("END MBR.\n");
}

void print_fat32_directory(sector* s){
    fat32_directory_entry* dir = (fat32_directory_entry*) s->data;
    
    for(int i = 0; i < 16; i++){
        if(!(*((char*) dir))) break;

        // 0xE5 means deleted entry
        if((*((char*) dir)) == 0xE5 || dir->attributes == 0xF){
            dir++;
            continue;
        }
        for(int i = 0; i < 8; i++) kprintf("%c", dir->filename[i]);
        kprintf(" | ");
        for(int i = 0; i < 3; i++) kprintf("%c", dir->extension[i]);
        kprintf(" | ");
        if(dir->attributes & 0x08){
            kprintf("VOLUME LABEL\n");
        }else{
            kprintf("ATTRIBUTES: 0x%x\n", dir->attributes);
        }
        dir++;
    }
}

#define FS_START_SECTOR 0x104000
#define ROOT_SUPERBLOCK_SECTOR 0x104002
#define GROUP_DESC_SECTOR 0x104008

static size_t block_size;
static size_t inode_size;
static size_t inodes_per_group;
static size_t gc_descriptor_size;

static ext4_group_desc_t* group_descriptor_table;

void print_dir(ext4_dir_entry* dir){
    u32 offset = 0;
    while (offset < 4096) {
        ext4_dir_entry *entry = (char*)dir + offset;

        // skip unused entries
        if (entry->inode == 0) {
            offset += entry->rec_len;
            continue;
        }

        // read the filename safely
        char name[256];
        if (entry->name_len >= sizeof(name)) {
            // truncate if too long
            memcpy(name, entry->name, sizeof(name) - 1);
            name[sizeof(name)-1] = '\0';
        } else {
            memcpy(name, entry->name, entry->name_len);
            name[entry->name_len] = '\0';
        }

        // process the entry
        DEBUG("%s\n", name);

        // move to next entry
        offset += entry->rec_len;
    }
}

size_t inode_to_sector(size_t inode_num, size_t* offset){
    u32 group = (inode_num - 1) / inodes_per_group;
    u32 index = (inode_num - 1) % inodes_per_group;

    u64 inode_offset = index * inode_size;
    u64 inode_block_offset = inode_offset / block_size;
    u64 inode_offset_in_block = inode_offset % block_size;

    *offset = inode_offset_in_block;

    ext4_group_desc_t* ptr = group_descriptor_table + group;
    u32 inode_table_block = ptr->bg_inode_table_lo;
    size_t inode_sector = FS_START_SECTOR + ((inode_table_block + inode_block_offset) * 8);

    return inode_sector;

    // emmc_seek_sector(inode_sector);
    // emmc_read(block_buf, sizeof(ext4_block));
    // ext4_inode* inode = (ext4_inode*) UNSCALED_POINTER_ADD(block_buf, inode_offset_in_block);

    // // ignore for now -> but do necessary inode iblock parsing
    // u32 dirblock = inode->i_block[0];
    // u32 dirsector = FS_START_SECTOR + dirblock * 8;
}   


/**
 * @brief Reads the superblock and returns the sector of the inode table
 * @return Sector of the inode table
 */
static size_t read_superblock(){
    // each block is 8 sectors, so this should be block 1
    u64 root_block = rootfs.root_inode[1].i_block[0];
    u64 root_dir_start_sector = (FS_START_SECTOR) + (root_block * 8);

    emmc_seek_sector(root_dir_start_sector);
    emmc_read((u8*)rootfs.block_buf, sizeof(ext4_block));

    ext4_dir_entry* dir = (ext4_dir_entry*) rootfs.block_buf;

    DEBUG("\n\n> ls\n");

    print_dir(dir);

    return root_dir_start_sector;
}

size_t read_dir(size_t sector_num){
    size_t lib_inode = 7340033;

    size_t offset;
    size_t inode_sector = inode_to_sector(lib_inode, &offset);

    emmc_seek_sector(inode_sector);
    emmc_read(rootfs.block_buf, sizeof(ext4_block));

    ext4_inode* inode = (ext4_inode*) UNSCALED_POINTER_ADD(rootfs.block_buf, offset);

    u32 dirblock = inode->i_block[0];
    u32 dirsector = FS_START_SECTOR + dirblock * 8;

    emmc_seek_sector(dirsector);
    emmc_read(rootfs.block_buf, sizeof(ext4_block));

    DEBUG("\n\n> ls /lib\n");

    print_dir((ext4_dir_entry*) rootfs.block_buf);
}


void read_block(void* buf, u32 block_num){
    u64 block_start_sector = FS_START_SECTOR + (block_num * 8);
    emmc_seek_sector(block_start_sector);
    emmc_read((u8*)buf, sizeof(ext4_block));
}

i64 read_inode(void* buf, u32 inode_num){
    size_t offset;
    size_t inode_sector = inode_to_sector(inode_num, &offset);

    i64 err = emmc_seek_sector(inode_sector);

    if(IS_ERR(err)) return err;

    err = emmc_read(rootfs.block_buf, sizeof(ext4_block));

    if(IS_ERR(err)) return err;

    ext4_inode* inode = (ext4_inode*) UNSCALED_POINTER_ADD(rootfs.block_buf, offset);
    
    memcpy(buf, inode, inode_size);

    return 0;
}

u64 inode_from_directory(ext4_dir_entry* dir, const char* name){
    u32 offset = 0;
    while (offset < 4096) {
        ext4_dir_entry *entry = (char*)dir + offset;

        if(!entry->rec_len) return NULL;

        // skip unused entries
        if (entry->inode == 0) {
            offset += entry->rec_len;
            continue;
        }

        // read the filename safely
        char entry_name[256];
        if (entry->name_len >= sizeof(entry_name)) {
            // truncate if too long
            memcpy(entry_name, entry->name, sizeof(entry_name) - 1);
            entry_name[sizeof(entry_name)-1] = '\0';
        } else {
            memcpy(entry_name, entry->name, entry->name_len);
            entry_name[entry->name_len] = '\0';
        }

        // compare names
        if(strcmp(entry_name, name) == 0){
            return entry->inode;
        }

        // move to next entry
        offset += entry->rec_len;
    }
    return NULL;
}

/**
 * @brief Reads the superblock and returns the sector of the inode table. Overwrites dirnode
 * @return Sector of the inode table
 */
u64 lookup(ext4_inode* dirnode, char* name){
    DEBUG("Looking up '%s'...\n", name);

    for(int i = 0; i < 15; i++){
        u64 block = dirnode->i_block[i];

        // if block is 0, try the next one
        if(!block) continue;

        HIDDENDEBUG("lookup('%s'): i_block[%d]=0x%x (dirnode=0x%x, &i_block[%d]=0x%x)\n",
                  name, i, block, dirnode, i, &dirnode->i_block[i]);

        read_block(rootfs.block_buf, block);
        u64 inode_num = inode_from_directory((ext4_dir_entry*)rootfs.block_buf, name);
        if(inode_num != NULL){
            DEBUG("Found inode number: %d\n", inode_num);
            return inode_num;
        }
    }
    return -ENOENT;
}

void filesystem_init(){

    // 1 page
    u64 test = (u64) kmalloc(sizeof(ext4_block));
    rootfs.block_buf = (ext4_block*) test;

    // sector is 1/8th of a page
    rootfs.superblock = (ext_superblock*) kmalloc(sizeof(sector) * 2);

    // 8 page descriptor table
    group_descriptor_table = (ext4_group_desc_t*) kmalloc(sizeof(ext4_block) * 8);

    emmc_seek_sector(ROOT_SUPERBLOCK_SECTOR);

    // read root superblock into memory, 1KiB 
    int result = emmc_read(rootfs.superblock, sizeof(sector) * 2);

    ext_superblock* sb = (ext_superblock*) rootfs.superblock;
    block_size = 1024 << sb->s_log_block_size;
    inode_size = sb->s_inode_size;
    inodes_per_group = sb->s_inodes_per_group;
    gc_descriptor_size = sb->s_desc_size ? sb->s_desc_size : 32;

    rootfs.root_inode = (ext4_inode*) kmalloc(inode_size);

    // read the sectors as a superblock
    INFO("Parsing ext4 filesystem...\n");
    INFO("SUPERBLOCK VOLUME: \e[36m%s\e[0m\n", sb->s_volume_name);
    INFO("SUPERBLOCK MAGIC: 0x%x\n", sb->s_magic);
    DEBUG("BLOCK SIZE: 0x%x\n", block_size);
    DEBUG("INODE SIZE: 0x%x\n", inode_size);
    DEBUG("INODES PER BLOCK: %d\n", block_size / inode_size);

    emmc_seek_sector(GROUP_DESC_SECTOR);
    emmc_read((u8*)group_descriptor_table, sizeof(ext4_block) * 8);

    // 8 sectors per block
    u64 inode_start_sector = (FS_START_SECTOR) + (group_descriptor_table->bg_inode_table_lo * 8);

    emmc_seek_sector(inode_start_sector);
    emmc_read((u8*)rootfs.block_buf, sizeof(ext4_block));
    memcpy(rootfs.root_inode, UNSCALED_POINTER_ADD(rootfs.block_buf, inode_size), inode_size);
}
/*
    inode_start_sector = 0x106108
    root_dir_start_sector = 0x10e108
*/
