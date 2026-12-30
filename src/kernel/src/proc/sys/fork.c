#include "arch/syscalls.h"
#include "arch/scheduler.h"
#include "mem/memprofiler.h"

u64 sys_clone3(u64 cl_args, u64 size, u64, u64, u64, u64){
    return sys_fork(cl_args, size, NULL, NULL, NULL, NULL);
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
