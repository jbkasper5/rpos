#include "arch/scheduler.h"

list_head_t proclist;
static list_head_t runqueue;
static raw_spinlock_t schedlock;
static u64 n_processes = 0;
static int memgate = 0;

pcb_t* idle_proc;
pcb_t* grim_reaper_proc;

#define KSTACK_SIZE PAGE_SIZE

static void idle(){
    while(TRUE){
        INTERRUPT_ENABLE();
        WFI();

        if(memgate){
            // profile(0x0, 0x1000000);
        }

        scheduler();
    }
}

static void sched_early_exit(u64 daif_state){
    spinlock_release(&schedlock);
    restore_daif_state(daif_state);
}

void post_context_switch(void* old_kernel_stack_buf){
    pcb_t* old_pcb = container_of(old_kernel_stack_buf, pcb_t, kernel_stack);

    if(old_pcb->state == PROCESS_EXITING){
        // after all safe resources are reaped, wake the parent
        pcb_t* parent = old_pcb->parent;
        set_state(old_pcb, PROCESS_ZOMBIE);
        wake_up(&parent->child_wait);
    }

    spinlock_release(&schedlock);
}

static void do_context_switch(pcb_t* newproc, pcb_t* old_proc, u64 daif_state){
    // get new context stack
    u64 new_sp = newproc->kernel_stack;

    // get new base L0 table
    u64 new_ttbr = newproc->vmem->ttbr;

    // switch current process
    set_current(newproc);

    // prime the timer
    prime_physical_timer();

    // set process to running
    set_state(newproc, PROCESS_RUNNING);

    // save the old tpidr_el0 value 
    u64 old_tpidr = READ_SYSREG(tpidr_el0);
    old_proc->tp = old_tpidr;

    // switch in the sysreg for the newproc
    WRITE_SYSREG(tpidr_el0, newproc->tp);

    // switch (and convert virtual table addr to physical, since TTBR needs the physical)
    void* old_kernel_stack_buf = context_switch(new_sp, &old_proc->kernel_stack, va_to_pa(new_ttbr));

    post_context_switch(old_kernel_stack_buf);

    restore_daif_state(daif_state);
}

void scheduler_init(){
    // initialize process list and runqueue
    INIT_LIST_HEAD(&proclist);
    INIT_LIST_HEAD(&runqueue);

    // create pcb and assign it to PID 0
    idle_proc = pcb_allocate();

    if(!idle_proc) panic();

    // create PCB and assign it to PID 1
    grim_reaper_proc = pcb_allocate();

    if(!grim_reaper_proc) panic();

    set_current(grim_reaper_proc);

    memcpy(idle_proc->cwd, ROOT_PATH, MAX_PATH);
    idle_proc->cwd_inode = ROOT_INODE_NUM;

    trap_frame_t* tf = BASE_TRAPFRAME(idle_proc->kernel_stack);

    // process 0 is the idle proc
    tf->elr_el1 = (u64) &idle;
    // empty out SP and TTBR since the idle process does exactly nothing
    tf->sp_el0 = NULL;

    // set up the idle proc to run in EL1 with interrupts enabled
    tf->spsr_el1 = 0x345;

    // give it a blank vmem for context switching
    idle_proc->vmem = vmem_alloc(TRUE);

    set_state(idle_proc, PROCESS_READY);
    set_state(grim_reaper_proc, PROCESS_READY);

    // initialize the lock that protects the scheduler from multicore accesses
    spinlock_init(&schedlock);
}

void scheduler(){
    pcb_t* active_process = get_current();
    pcb_t* newproc;

    u64 daif_state = save_daif_state();

    /*
    Since the runqueue is READY-only, and it's head insert, per RR rules, 
    the next process to get it's quantum is the tail, i.e. head->prev

    We just need to check first if the current process is the only 
    process left to run, and what it's state is
    */

    // disable the IRQs
    irq_disable();

    // acquire the scheduler spinlock
    spinlock_acquire(&schedlock);

    // if the runqueue is empty, it means the current process is the last one
    if(list_empty(&runqueue)){

        // just exit early if the process is still running
        if(active_process->state == PROCESS_RUNNING){
            prime_physical_timer();
            sched_early_exit(daif_state);
            return;
        }

        // otherwise, context switch in the idle_proc
        do_context_switch(idle_proc, active_process, daif_state);
        return;
    }else{

        // runqueue isn't empty, so we get the next process off the queue
        newproc = list_entry(runqueue.next, pcb_t, runqueue);
    }

    // HACK: quick guard so that this case is caught and doesn't cause crashes
    if(newproc == active_process){
        ERROR("Scheduler tried to schedule current active process.\n");
        prime_physical_timer();
        sched_early_exit(daif_state);
        return;
    }

    // remove the new process from the runqeue since it's getting scheduled in
    if(newproc->pid != 0) list_remove(&newproc->runqueue);
    if(active_process->state == PROCESS_RUNNING){
        set_state(active_process, PROCESS_READY);

        // add the active process back to the runqueue since it's getting scheduled out
        if(active_process->pid != 0) list_add(&active_process->runqueue, &runqueue);
    }

    do_context_switch(newproc, active_process, daif_state);
}

void start_scheduler(){
    // starts as the idle proc
    pcb_t* current = get_current();

    set_state(current, PROCESS_RUNNING);

    set_current(current);

    // zero out the thread pointer
    WRITE_SYSREG(tpidr_el0, 0);

    // pop the pcb from the runqueue so when the scheduler fires again, it doesn't show up
    list_remove(&current->runqueue);
    
    // trapframe: 0xffff80003fff1ee0
    drop_to_user((u64) BASE_TRAPFRAME(current->kernel_stack), va_to_pa(current->vmem->ttbr));
}

void deschedule(){
    // move the current running process to the waiting queue
    pcb_t* current = get_current();

    // remove the current from the runqueue before invoking the scheduler
    if(current->state == PROCESS_RUNNING){
        set_state(current, PROCESS_BLOCKED);
        list_remove(&current->runqueue);
    }
    
    scheduler();
}

void reschedule(pcb_t* proc){
    // DEBUG("Rescheduling %d\n", proc->pid);
    set_state(proc, PROCESS_READY);
    list_add(&proc->runqueue, &runqueue);
}

void add_to_schedule(pcb_t* proc){
    set_state(proc, PROCESS_READY);
    list_add(&proc->proclist, &proclist);
    list_add(&proc->runqueue, &runqueue);
    n_processes++;
}

void remove_from_schedule(pcb_t* proc){
    list_remove(&proc->proclist);
    list_remove(&proc->runqueue);
}

void add_shell_to_scheduler(){
    // open the main user binary, for now a simple shell, later a desktop or something
    file_t* f = open("/bin/jsh", NULL);

    pcb_t* pcb = pcb_allocate();
    pcb_init(pcb, NULL);

    // read shell into memory
    elf_image im;
    int err = readelf(f, &im, NULL, NULL);
    if(err != 0){
        ERROR("Could not create new process.\n");
        panic();
    }

    // set return values out of the kernel
    trap_frame_t* tf = BASE_TRAPFRAME(pcb->kernel_stack);
    tf->sp_el0 = im.userstack;
    tf->elr_el1 = im.entrypoint;
    tf->spsr_el1 = 0;

    pcb->vmem = im.vmem;

    // add it to the schedule
    add_to_schedule(pcb);

    // make it the current process
    set_current(pcb);
}

void add_init_to_scheduler(){
    // open the main user binary, for now a simple shell, later a desktop or something
    file_t* f = open("/bin/init", NULL);

    pcb_t* pcb = pcb_allocate();
    pcb_init(pcb, NULL);

    // read shell into memory
    elf_image im;
    int err = readelf(f, &im, NULL, NULL);
    if(err != 0){
        ERROR("Could not create new process.\n");
        panic();
    }

    // set return values out of the kernel
    trap_frame_t* tf = BASE_TRAPFRAME(pcb->kernel_stack);
    tf->sp_el0 = im.userstack;
    tf->elr_el1 = im.entrypoint;
    tf->spsr_el1 = 0;

    pcb->vmem = im.vmem;

    // add it to the schedule
    add_to_schedule(pcb);

    // make it the current process
    set_current(pcb);
}