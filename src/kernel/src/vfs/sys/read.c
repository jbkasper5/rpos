#include "arch/syscalls.h"
#include "arch/scheduler.h"

#include "uabi/rpos/uio.h"

u64 sys_readv(u64 fd, u64 vec, u64 vlen, u64, u64, u64){
    if(vlen > UIO_MAXIOV) return -EINVAL;

    struct iovec* iovector = (struct iovec*) vec;
    u64 total = 0;
    for(int i = 0; i < vlen; i++){
        // read the iovector
        if(!iovector[i].iov_len) continue;

        u64 n_read = sys_read(fd, (u64) iovector[i].iov_base, (u64) iovector[i].iov_len, 0, 0, 0);

        if(IS_ERR(n_read)){
            WARNING("Encountered error during readv: error %d on fd %d.\n", n_read, fd);
            return (total ? total : n_read);
        }

        total += n_read;

        if(n_read < iovector[i].iov_len) return total;
    }

    return total;
}

u64 sys_read(u64 fd, u64 buf, u64 count, u64, u64, u64){
    // deschedule the process until a key press is received over the IRQ
    // deschedule();

    // once we get back here, it means the process was woken by the IRQ handler for the keyboard
    pcb_t* current = get_current();

    // read data from the file descriptor
    if(current->fds[fd] && current->fds[fd]->file_ops->read){
        return (u64) current->fds[fd]->file_ops->read(current->fds[fd], (char*) buf, count);
    }

    return -EINVAL;
}
