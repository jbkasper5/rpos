#include "arch/syscalls.h"
#include "arch/scheduler.h"
#include "vfs/paths.h"

u64 sys_scratch(u64, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    // size_t offset;

    // // get the disk sector corresponding to the root inode
    // u64 root_sector = inode_to_sector(2, &offset);

    // // read root sector into memory
    // emmc_seek_sector(root_sector);
    // emmc_read(rootfs.block_buf, sizeof(ext4_block));

    // // advance to the offset within the sector provided by inode_to_sector
    // ext4_inode* inode = (ext4_inode*) UNSCALED_POINTER_ADD(rootfs.block_buf, offset);

    // // get the inode block 
    // u32 dirblock = inode->i_block[0];

    // // convert it to a sector and offset it from the start sector
    // u32 dirsector = 0x104000 + dirblock * 8;

    // // read the directory's sector
    // emmc_seek_sector(dirsector);
    // emmc_read(rootfs.block_buf, sizeof(ext4_block));

    // // get the inode number for the `bin` folder, then convert it to a sector
    // u64 bin_inode_num = inode_from_directory((ext4_dir_entry*) rootfs.block_buf, "bin");
    // u64 bin_sector = inode_to_sector(bin_inode_num, &offset);

    // // seek to the new sector and read it into memory
    // emmc_seek_sector(bin_sector);
    // emmc_read(rootfs.block_buf, sizeof(ext4_block));

    // // get the inode for the directory
    // inode = (ext4_inode*) UNSCALED_POINTER_ADD(rootfs.block_buf, offset);


    // dirblock = inode->i_block[0];
    // dirsector = 0x104000 + dirblock * 8;

    // emmc_seek_sector(dirsector);
    // emmc_read(rootfs.block_buf, sizeof(ext4_block));

    // // print it out
    // print_dir((ext4_dir_entry*) rootfs.block_buf);

    path_properties p;
    resolve_path(current->cwd, current->cwd_inode, &p);

    DEBUG("Test complete.\n");

    return 0;
}
