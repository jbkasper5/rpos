#include "arch/syscalls.h"
#include "arch/scheduler.h"

u64 sys_futex(u64 addr, u64 op, u64 val, u64 utime, u64 addr2, u64 val2){
    // pcb_t* current = get_current();

    // u64 cmd = op & 0xFF;

    // if(op & 128){

    // }else if(op & 256){

    // }



    return 0;

    // EACCES, EFAULT, EINVAL, ENOSYS
}
