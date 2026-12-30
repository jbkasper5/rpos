#include "arch/syscalls.h"
#include "arch/scheduler.h"

#include "uabi/rpos/uio.h"

u64 sys_write(u64 fd, u64 buf, u64 count, u64, u64, u64){
    // write a buffer to a file descriptor
    // get fd
    pcb_t* current = get_current();
    if(current->fds[fd] && current->fds[fd]->file_ops->write){
        return current->fds[fd]->file_ops->write(current->fds[fd], (char*) buf, count);
    }
    return 0;
}

u64 sys_writev(u64 fd, u64 vec,	u64 vlen, u64, u64, u64){
    if(vlen > UIO_MAXIOV) return -EINVAL;

    struct iovec* iovector = (struct iovec*) vec;
    u64 total = 0;
    for(int i = 0; i < vlen; i++){
        // write the iovector
        if(!iovector[i].iov_len) continue;

        u64 n_written = sys_write(fd, (u64) iovector[i].iov_base, (u64) iovector[i].iov_len, 0, 0, 0);

        // check if we encountered an error on this write
        // if we did, check if we've written anything yet
            // if we have, return the premature count
            // otherwise, return the error code
        if(n_written < 0) return (u64) (total ? total : n_written);

        total += n_written;
    }

    return total;
}
