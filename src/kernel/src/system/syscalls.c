#include "system/syscalls.h"
#include "system/scheduler.h"
#include "io/kprintf.h"
#include "io/gpio.h"
#include "utils/timer.h"
#include "io/lcd.h"
#include "memory/mem.h"
#include "uabi/rpos/fb.h"
#include "memory/mmap.h"
#include "synchronization/mutex.h"
#include "filesystem/disk.h"
#include "filesystem/elf.h"
#include "memory/memprofiler.h"
#include "types/filesystem_types.h"
#include "types/kernel_types.h"
#include "synchronization/wait.h"
#include "filesystem/paths.h"

#include "uabi/rpos/ioctls.h"
#include "uabi/rpos/mman.h"
#include "uabi/rpos/errno.h"
#include "uabi/rpos/uio.h"
#include "uabi/rpos/wait.h"

extern void switch_user_tlb(u64);

u64 handle_syscall(u64 x0, u64 x1, u64 x2, u64 x3, u64 x4, u64 x5, u64 syscall_number){
    if(syscall_number != 63) {
        DEBUG("Syscall Number: %d\n", syscall_number);
    }

    if(syscall_number >= SYS_MAX){
        WARNING("unimplemented syscall %d\n", syscall_number);
        return -ENOSYS;
    }

    if(syscall_table[syscall_number]){
        return syscall_table[syscall_number](x0, x1, x2, x3, x4, x5);
    }else{
        return -1;
    }
}


u64 sys_chdir(u64 filename, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    size_t offset;

    // get the disk sector corresponding to the root inode
    u64 root_sector = inode_to_sector(2, &offset);

    // read root sector into memory
    emmc_seek_sector(root_sector);
    emmc_read(rootfs.block_buf, sizeof(ext4_block));

    file_t* f = open(filename, NULL);

    if(!IS_ERR(f)){
        char* new_dir_buf = kmalloc(MAX_PATH);

        int new_len = path_join(new_dir_buf, MAX_PATH, current->cwd, filename);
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

        kfree(new_dir_buf);

        return 0;
    }else{
        return -ENOENT;
    }
}

u64 sys_write(u64 fd, u64 buf, u64 count, u64, u64, u64){
    // write a buffer to a file descriptor
    // get fd
    pcb_t* current = get_current();
    if(current->fds[fd] && current->fds[fd]->file_ops->write){
        return current->fds[fd]->file_ops->write(current->fds[fd], buf, count);
    }
    return 0;
}

u64 sys_readv(u64 fd, u64 vec, u64 vlen, u64, u64, u64){
    if(vlen > UIO_MAXIOV) return -EINVAL;

    struct iovec* iovector = (struct iovec*) vec;
    u64 total = 0;
    for(int i = 0; i < vlen; i++){
        // read the iovector
        if(!iovector[i].iov_len) continue;

        u64 n_read = sys_read(fd, iovector[i].iov_base, iovector[i].iov_len, 0, 0, 0);

        if(IS_ERR(n_read)){
            WARNING("Encountered error during readv: error %d on fd %d.\n", n_read, fd);
            return (total ? total : n_read);
        }

        total += n_read;

        if(n_read < iovector[i].iov_len) return total;
    }

    return total;
}

u64 sys_writev(u64 fd, u64 vec,	u64 vlen, u64, u64, u64){
    if(vlen > UIO_MAXIOV) return -EINVAL;

    struct iovec* iovector = (struct iovec*) vec;
    u64 total = 0;
    for(int i = 0; i < vlen; i++){
        // write the iovector
        if(!iovector[i].iov_len) continue;

        u64 n_written = sys_write(fd, iovector[i].iov_base, iovector[i].iov_len, 0, 0, 0);

        // check if we encountered an error on this write
        // if we did, check if we've written anything yet
            // if we have, return the premature count
            // otherwise, return the error code
        if(n_written < 0) return (total ? total : n_written);

        total += n_written;
    }

    return total;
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

        entry = (char*)f->private_data + (f->pos % block_size);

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

u64 sys_lseek(u64 fd, u64 offset, u64 whence, u64, u64, u64){
    pcb_t* current = get_current();

    if(fd > MAX_OPEN_FILES || !current->fds[fd]){
        WARNING("File descriptor '%d' is not valid.\n", fd);
        return -EBADF;
    }

    ext4_inode* inode = current->fds[fd]->inode;

    if(!inode){
        WARNING("Attempted to seek on a non-seekable file.\n");
        return -ESPIPE;
    }

    u64 file_size = (u64) (inode->i_size_high << 32) | (u64) inode->i_size_lo;
    i64 signed_pos = (i64) current->fds[fd]->pos;
    i64 result = 0;

    switch(whence){
        case SEEK_SET:
            result = (i64) offset;
            break;
        case SEEK_CUR:
            result = signed_pos + (i64) offset;
            break;
        case SEEK_END:
            result = (i64) file_size + (i64) offset;
            break;
        case SEEK_DATA:
            WARNING("SEEK_DATA not implemented yet.\n");
            return -EINVAL;
            break;
        case SEEK_HOLE:
            WARNING("SEEK_HOLE not implemented yet.\n");
            return -EINVAL;
            break;
        default:
            WARNING("Whence '%d' is invalid.\n", whence);
            return -EINVAL;
    }

    if(result < 0){
        WARNING("Cannot assign a negative file position: %d.\n", result);
        return -EINVAL;
    }

    current->fds[fd]->pos = result;

    return result;
}

u64 sys_read(u64 fd, u64 buf, u64 count, u64, u64, u64){
    // deschedule the process until a key press is received over the IRQ
    // deschedule();

    // once we get back here, it means the process was woken by the IRQ handler for the keyboard
    pcb_t* current = get_current();

    // read data from the file descriptor
    if(current->fds[fd] && current->fds[fd]->file_ops->read){
        return current->fds[fd]->file_ops->read(current->fds[fd], buf, count);
    }
}

u64 sys_nanosleep(u64 ns, u64, u64, u64, u64, u64){
    // slep
    timer_nanosleep(ns);
    deschedule();
    return 0;
}

u64 sys_getpid(u64, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();
    if(current && current->pid > 0) return current->pid;
    else return -1;
}

u64 sys_getppid(u64, u64, u64, u64, u64, u64){
    pcb_t* parent = get_current()->parent;
    if(parent && parent->pid > 0) return parent->pid;
    else return -1;
}

u64 sys_clock_gettime(u64 clock, u64 kernel_timespec, u64, u64, u64, u64){
    return 0;
}

u64 sys_reboot(u64 magic1, u64 magic2, u64 cmd, u64 arg, u64, u64){
    // example in arch/arm/mach-bcm283x/reset.c, no defined docs
    while(1);
}

u64 sys_mmap(u64 addr, u64 len, u64 prot, u64 flags, u64 fd, u64 offset){
    u64 start_addr = ALIGN_DOWN(addr, PAGE_SIZE);
    u64 end_addr = ALIGN_UP(addr + len, PAGE_SIZE);
    pcb_t* current = get_current();

    vma* found_vma = NULL;
    for (list_head_t* p = current->vmem->vmas.next; p != &current->vmem->vmas; p = p->next){
        vma* v = list_entry(p, vma, list);

        // start address lies within an existing VMA
        if(v->start < addr && v->end > addr){
            DEBUG("Found VMA containing requested mem.\n");
            found_vma = v;
        }
    }

    if(!found_vma){
        found_vma = (vma*) kmalloc(sizeof(vma));

        found_vma->start = start_addr;
        found_vma->end = end_addr;

        // BUG: need to check for prot incompatibilities (i.e. write/exec)
        if(prot & PROT_NONE) prot = 0;
        if((prot & PROT_WRITE) && (prot & PROT_EXEC)){
            WARNING("user requested WX memory. Defaulting to RW.\n");
            prot = PROT_READ | PROT_WRITE;
        }

        found_vma->permissions = prot;
        list_add(&found_vma->list, &current->vmem->vmas);
    }else{
        DEBUG("Attempting to modify existing VMA to fit request...\n");
    }

    return found_vma->start;
}

u64 sys_brk(u64 addr, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    u64 brk = current->vmem->brk;

    // get the heap VMA, if it exists
    vma* heap_vma = current->vmem->heap_vma;

    if(!heap_vma){
        DEBUG("Heap VMA not initialized.\n");

        heap_vma = (vma*) kmalloc(sizeof(vma));

        heap_vma->start = current->vmem->start_brk;
        heap_vma->end = brk;
        heap_vma->permissions = VMA_USER | VMA_READ | VMA_WRITE;

        list_add(&heap_vma->list, &current->vmem->vmas);

        current->vmem->heap_vma = heap_vma;
    }else{
        DEBUG("Found heap VMA with [0x%x, 0x%x]\n", heap_vma->start, heap_vma->end);

        // force the address to lie on a page boundary
        addr = ALIGN_UP(addr, PAGE_SIZE);

        // disallow shrinking of the heap
        if(addr < heap_vma->end){
            return heap_vma->end;
        }

        for (list_head_t* p = current->vmem->vmas.next; p != &current->vmem->vmas; p = p->next){
            vma* v = list_entry(p, vma, list);

            if(v == heap_vma) continue;

            // if the requested address falls within the boundary of a different VMA, deny the request
            if(v->start < addr && v->end > addr){
                return heap_vma->end;
            }
        }

        // if we found no issues, then extend the heap
        heap_vma->end = addr;
    }

    return heap_vma->end;
}

u64 sys_munmap(u64 addr, u64 len, u64, u64, u64, u64){
    // unmap a chunk of memory starting from addr
    return 0;
}

u64 sys_execve(u64 path, u64 argv, u64 envp, u64, u64, u64){
    file_t* f = open(path, NULL);

    if(!IS_ERR(f)){
        // begin ELF parsing
        elf_image im;
        int err = readelf(f, &im, argv, envp);

        if(err != 0){
            ERROR("Could not allocate virtual memory for process.\n");
            // close(f);
            return err;
        }

        pcb_t* current = get_current();
        proc_virt_mem_t* vmem_to_free = current->vmem;
        current->vmem = im.vmem;
        switch_user_tlb(va_to_pa(im.vmem->ttbr));

        vmem_free(vmem_to_free);

        trap_frame_t* tf = BASE_TRAPFRAME(current->kernel_stack);
        tf->sp_el0 = im.userstack;
        tf->elr_el1 = im.entrypoint;
        tf->spsr_el1 = 0;

        // memprofiler_result* res;
        // profile(&(memprofiler_cfg){ .pid = get_current()->pid }, NULL);
        
        return 0;
    }else{
        return -ENOEXEC;
    }
}

u64 sys_pulse_led(u64 pin_num, u64 turn_on, u64, u64, u64, u64){
    pulse(pin_num, !turn_on);
    return 0;
}

u64 sys_io_setup(u64, u64, u64, u64, u64, u64){
    return 0;
}

u64 sys_getcwd(u64 buffer, u64 size, u64, u64, u64, u64){
    pcb_t* current = get_current();

    u64 to_write =  MIN(MAX_PATH, size);

    memcpy(buffer, current->cwd, to_write);

    return to_write;
}

u64 sys_exit(u64 status, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    if(current->pid == 1) panic();

    DEBUG("Current running process number: %d\n", current->pid);
    reap(current);
    return SYS_SUCCESS;
}

u64 sys_exit_group(u64 status, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    if(current->pid == 1) panic();

    DEBUG("Current running process number: %d\n", current->pid);
    reap(current);
    return SYS_SUCCESS;
}

u64 sys_get_framebuffer(u64, u64, u64, u64, u64, u64){
    // return frame.fb;
    return 0;
}

u64 sys_openat(u64 dirfd, u64 path, u64 flags, u64 mode, u64, u64){
    file_t* fd = (file_t*) check_vfs((char*) path);
    if(fd){
        // requested filedescriptor is a device/from the VFS
        pcb_t* current = get_current();
        file_t* new_fd = (file_t*) kmalloc(sizeof(file_t));
        memcpy(new_fd, fd, sizeof(file_t));
        int fd_index = fd_alloc(current, new_fd);
        current->fds[fd_index] = new_fd;

        // invoke the open procedure for the filedescriptor
        if(new_fd->file_ops && new_fd->file_ops->open) new_fd->file_ops->open(new_fd);
        return fd_index;
    }else{
        // requested file exists on disk
        file_t* f = open((const char*) path, flags);
        if(IS_ERR(f)){
            ERROR("Could not open file.\n");
            return -ENOENT;   
        }else{
            pcb_t* current = get_current();
            int fd_index = fd_alloc(current, f);
            current->fds[fd_index] = f;

            if(f->file_ops && f->file_ops->open) f->file_ops->open(f);
            return fd_index;
        }
    }
    return -ENOENT;
}

u64 sys_ioctl(u64 fd, u64 cmd, u64 arg, u64, u64, u64){
    DEBUG("Handling IOCTL Request: fd=%d, cmd=0x%x, arg=0x%x\n", fd, cmd, arg);
    pcb_t* current = get_current();  
    if(current->fds[fd] && current->fds[fd]->file_ops->ioctl){
        return current->fds[fd]->file_ops->ioctl(current->fds[fd], cmd, arg);
    }
    return -ENOTTY;
}

u64 sys_clone3(u64 cl_args, u64 size, u64, u64, u64, u64){
    return sys_fork(cl_args, size, NULL, NULL, NULL, NULL);
}

u64 sys_pipe2(u64 fd_rets, u64 flags, u64, u64, u64, u64){
    // allocate a pipe buffer of 64KiB (16 pages)
    u64* pipe = buddy_alloc(16 << PAGE_SHIFT);

    // create 2 new file descriptors from the process's file descriptor list
    // read

    u64* return_fds = (u64*)fd_rets;

    // return_fds[0] = read_end;
    // return_fds[1] = write_end;

    return 0;
}

u64 sys_fork(u64, u64, u64, u64, u64, u64){  
    // also now need to clone the kstack from the old to the new process
    pcb_t* current = get_current();

    // pcb_allocate
    pcb_t* newproc = pcb_allocate();
    pcb_init(newproc, current);

    // add cloned process to the scheduler
    add_to_schedule(newproc);

    pid_t pid = newproc->pid;

    // add the new child into the parent's children list
    list_add(&newproc->siblings, &current->children);

    memprofiler_cfg cfg = { .pcb = current };


    DEBUG("Parent process memprofile: \n");
    profile(&cfg, NULL);

    cfg.pcb = newproc;

    DEBUG("New child process memprofile: \n");
    profile(&cfg, NULL);

    // return child pid
    return pid;
}

u64 sys_waitid(u64 pid, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();
    i32 exit_status;
    return do_wait(current, pid, &exit_status);
}

u64 sys_wait4(u64 pid, u64 start_addr, u64 options, u64 ru, u64, u64){
    pcb_t* current = get_current();

    // either -ECHILD (not found), 0 (found, not reaped), pid (found + reaped)
    pid_t p;
    i32 exit_status;
    i32 ops = (i32) options;

    if(ops & WNOHANG){
        p = do_wait(current, (pid_t) pid, &exit_status);
    }else{
        wait_event(current->child_wait, (p = do_wait(current, (pid_t) pid, &exit_status)));
    }
    
    return p;
}

u64 sys_futex(u64 addr, u64 op, u64 val, u64 utime, u64 addr2, u64 val2){
    pcb_t* current = get_current();

    u64 cmd = op & 0xFF;

    if(op & 128){

    }else if(op & 256){

    }



    return 0;

    // EACCES, EFAULT, EINVAL, ENOSYS
}

u64 sys_scratch(u64, u64, u64, u64, u64, u64){
    // pcb_t* current = get_current();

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



    char str1[] = "/..";
    char str2[] = "/a/..";
    char str3[] = "/a/b/../c";
    char str4[] = "/a/./b/";
    char str5[] = "/...";
    char str6[] = "//a//";


    path_clean(str1);
    DEBUG("STR1 after: %s\n", str1);
    path_clean(str2);
    DEBUG("STR2 after: %s\n", str2);
    path_clean(str3);
    DEBUG("STR3 after: %s\n", str3);
    path_clean(str4);
    DEBUG("STR4 after: %s\n", str4);
    path_clean(str5);
    DEBUG("STR5 after: %s\n", str5);
    path_clean(str6);
    DEBUG("STR6 after: %s\n", str6);

    DEBUG("Test complete.\n");
}