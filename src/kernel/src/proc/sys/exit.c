#include "arch/syscalls.h"
#include "arch/scheduler.h"
#include "sync/wait.h"

#include "uabi/rpos/wait.h"

u64 sys_exit(u64 status, u64, u64, u64, u64, u64){
    return sys_exit_group(status, NULL, NULL, NULL, NULL, NULL);
}

u64 sys_exit_group(u64 status, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    if(current->pid == 1) panic();

    current->exit_status = status;

    DEBUG("Current running process number: %d\n", current->pid);
    reap(current);
    return SYS_SUCCESS;
}

u64 sys_waitid(u64 pid, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();
    i32 exit_status;
    return do_wait(current, pid, &exit_status);
}

u64 sys_wait4(u64 pid, u64 status_addr, u64 options, u64 ru, u64, u64){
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

    if(status_addr){
        // BUG: need user address validation before copying
        i32* status_ptr = (i32*) status_addr;
        *status_ptr = exit_status;
    }

    return p;
}
