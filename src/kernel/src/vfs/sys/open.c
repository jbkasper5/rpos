#include "arch/syscalls.h"
#include "arch/scheduler.h"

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

    u64 fsize = file_size(inode);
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
            result = (i64) fsize + (i64) offset;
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

u64 sys_io_setup(u64, u64, u64, u64, u64, u64){
    return 0;
}

u64 sys_openat(u64 dirfd, u64 path, u64 flags, u64 mode, u64, u64){
    file_t* fd = (file_t*) check_vfs((char*) path);
    if(fd){
        // requested filedescriptor is a device/from the VFS
        pcb_t* current = get_current();
        file_t* new_fd = (file_t*) kmalloc(sizeof(file_t));

        if(!new_fd){
            return -ENOMEM;
        }

        memcpy(new_fd, fd, sizeof(file_t));
        int fd_index = fd_alloc(current, new_fd);

        if(IS_ERR(fd_index)){
            kfree(new_fd);
            return fd_index;
        }

        current->fds[fd_index] = new_fd;

        // invoke the open procedure for the filedescriptor
        if(new_fd->file_ops && new_fd->file_ops->open) new_fd->file_ops->open(new_fd);
        return fd_index;
    }else{
        // requested file exists on disk
        file_t* f = open((const char*) path, flags);
        if(IS_ERR(f)) return PTR_ERR(f);   
        
        pcb_t* current = get_current();
        int fd_index = fd_alloc(current, f);

        if(IS_ERR(fd_index)){
            kfree(f);
            return fd_index;
        }

        current->fds[fd_index] = f;

        if(f->file_ops && f->file_ops->open) f->file_ops->open(f);
        return fd_index;
    }
}

u64 sys_ioctl(u64 fd, u64 cmd, u64 arg, u64, u64, u64){
    DEBUG("Handling IOCTL Request: fd=%d, cmd=0x%x, arg=0x%x\n", fd, cmd, arg);
    pcb_t* current = get_current();  
    if(current->fds[fd] && current->fds[fd]->file_ops->ioctl){
        return current->fds[fd]->file_ops->ioctl(current->fds[fd], cmd, arg);
    }
    return -ENOTTY;
}

u64 sys_pipe2(u64 fd_rets, u64 flags, u64, u64, u64, u64){
    // allocate a pipe buffer of 64KiB (16 pages)
    // u64* pipe = (u64*) buddy_alloc(16 << PAGE_SHIFT);

    // create 2 new file descriptors from the process's file descriptor list
    // read

    // u64* return_fds = (u64*)fd_rets;

    // return_fds[0] = read_end;
    // return_fds[1] = write_end;

    return 0;
}
