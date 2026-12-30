#include "arch/syscalls.h"
#include "arch/scheduler.h"
#include "vfs/paths.h"
#include "drivers/emmc.h"

u64 sys_chdir(u64 filename, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();
    char* fname = (char*) filename;

    path_properties p;
    u64 inode_num = (fname[0] == '/') ? (ROOT_INODE_NUM) : (current->cwd_inode);
    inode_num = resolve_path(fname, inode_num, &p);

    // if inode_num is an error, return it out of the kernel
    if(IS_ERR(inode_num)) return inode_num;

    // if the resolved path is not a directory, don't allow it
    if((p.mode & S_IFMT) != S_IFDIR) return -ENOTDIR;

    char* new_dir_buf = kmalloc(MAX_PATH);

    int new_len = path_join(new_dir_buf, MAX_PATH, current->cwd, fname);
    if(IS_ERR(new_len)) {
        kfree(new_dir_buf);
        return new_len;
    }

    new_len = path_clean(new_dir_buf);
    if(IS_ERR(new_len)) {
        kfree(new_dir_buf);
        return new_len;
    }

    memcpy(current->cwd, new_dir_buf, new_len);
    current->cwd[new_len] = '\0';
    current->cwd_inode = inode_num;

    kfree(new_dir_buf);

    return 0;
}

u64 sys_getdents64(u64 fd, u64 dirent, u64 count, u64, u64, u64){
    DEBUG("sys_getdents() on fd %d\n", fd);
    pcb_t* current = get_current();

    if(fd > MAX_OPEN_FILES) return -EBADF;

    file_t* f = current->fds[fd];
    if(!f) return -EBADF;

    DEBUG("file pointer: 0x%x\n", f);

    // set up the pointer to the dirent
    linux_dirent64* ldiren = (linux_dirent64*) dirent;

    // iterate over the directory entries
    ext4_inode* dirnode = f->inode;

    u64 block_size = 4096;
    u64 dir_size = dirnode->i_size_lo | ((u64) dirnode->i_size_high << 32);

    u64 dirblock = dirnode->i_block[f->pos / block_size];
    u64 dirsector = 0x104000 + dirblock * 8;

    // read the block into the private_data "cache"
    if(!f->private_data){
        f->private_data = (ext4_block*) kmalloc(sizeof(ext4_block));

        emmc_seek_sector(dirsector);
        emmc_read(f->private_data, sizeof(ext4_block));
    }

    u64 bytes_written = 0;
    ext4_dir_entry* entry;

    u64 curr_block = dirblock;

    while(bytes_written < count && f->pos < dir_size){

        dirblock = dirnode->i_block[f->pos / block_size];
        dirsector = 0x104000 + dirblock * 8;

        if(dirblock != curr_block){
            emmc_seek_sector(dirsector);
            emmc_read(f->private_data, sizeof(ext4_block));
            curr_block = dirblock;
        }

        entry = (ext4_dir_entry*) UNSCALED_POINTER_ADD(f->private_data, (f->pos % block_size));

        // skip unused entries
        if (entry->inode == 0) {
            f->pos += entry->rec_len;
            continue;
        }

        // TODO: need to verify that the buffer has enough space for the entry to write
        // if(not enough space) return bytes_written;

        // TODO: copy the data into the ldiren struct
        ldiren->d_ino = dirblock;
        ldiren->d_off = f->pos;
        ldiren->d_reclen = ALIGN_UP(offsetof(linux_dirent64, d_name) + entry->name_len + 1, 8);
        // ldiren->d_type = 
        bytes_written += ldiren->d_reclen;

        // copy and null-terminate the name
        memcpy(ldiren->d_name, entry->name, entry->name_len);
        ldiren->d_name[entry->name_len] = '\0';

        // move to next entry
        ldiren = UNSCALED_POINTER_ADD(ldiren, ldiren->d_reclen);
        f->pos += entry->rec_len;
    }

    return bytes_written;
}

u64 sys_getcwd(u64 buffer, u64 size, u64, u64, u64, u64){
    pcb_t* current = get_current();

    u64 to_write =  MIN(MAX_PATH, size);

    memcpy((void*) buffer, current->cwd, to_write);

    return to_write;
}
