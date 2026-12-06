#include "system/scheduler.h"
#include "utils/timer.h"
#include "io/kprintf.h"
#include "peripherals/gpio.h"
#include "io/gpio.h"
#include "user.h"
#include "memory/mem.h"
#include "memory/mm.h"
#include "memory/mmap.h"
#include "types/kernel_types.h"
#include "memory/memprofiler.h"
#include "filesystem/elf.h"

extern void ret_from_fork();

list_head_t proclist;
static list_head_t runqueue;
static u64 n_processes = 0;
static int memgate = 0;

static pcb_t* idle_proc;
static pcb_t* progenitor_proc;

#define KSTACK_SIZE PAGE_SIZE

static void idle(){
    u64 i = 0;
    while(TRUE){
        INTERRUPT_ENABLE();
        WFI();

        if(memgate){
            // profile(0x0, 0x1000000);
        }

        scheduler();
    }
}

static void* initialize_proc_kstack(){
    // BUG: guard page doesn't actually guard anymore
    u64 range = buddy_alloc(KSTACK_SIZE + PAGE_SIZE);
    // map(range + PAGE_SIZE, va_to_pa(range + PAGE_SIZE), 0, MAP_KERNEL | MAP_READ | MAP_WRITE, L0_TABLE);   

    return range + (KSTACK_SIZE + PAGE_SIZE) - 0x10;
}

static void pre_context_switch(pcb_t* newproc, void* old_sp_buffer){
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

    // switch (and convert virtual table addr to physical, since TTBR needs the physical)
    context_switch(new_sp, old_sp_buffer, va_to_pa(new_ttbr));
}

void scheduler_init(){
    // initialize process list and runqueue
    INIT_LIST_HEAD(&proclist);
    INIT_LIST_HEAD(&runqueue);

    // create pcb and assign it to PID 0
    idle_proc = pcb_allocate();

    if(!idle_proc) panic();

    // create PCB and assign it to PID 1
    progenitor_proc = pcb_allocate();

    if(!progenitor_proc) panic();

    set_current(progenitor_proc);

    memcpy(idle_proc->cwd, ROOT_PATH, MAX_PATH);

    trap_frame_t* tf = BASE_TRAPFRAME(idle_proc->kernel_stack);

    // process 0 is the idle proc
    tf->elr_el1 = &idle;

    // empty out SP and TTBR since the idle process does exactly nothing
    tf->sp_el0 = NULL;

    // set up the idle proc to run in EL1 with interrupts enabled
    tf->spsr_el1 = 0x345;

    // give it a blank vmem for context switching
    idle_proc->vmem = vmem_alloc(TRUE);

    set_state(idle_proc, PROCESS_READY);
    set_state(progenitor_proc, PROCESS_READY);
}

void scheduler(){
    pcb_t* active_process = get_current();
    pcb_t* newproc;

    /*
    Since the runqueue is READY-only, and it's head insert, per RR rules, 
    the next process to get it's quantum is the tail, i.e. head->prev

    We just need to check first if the current process is the only 
    process left to run, and what it's state is
    */

    // if the runqueue is empty, it means the current process is the last one
    if(list_empty(&runqueue)){

        // just exit early if the process is still running
        if(active_process->state == PROCESS_RUNNING){
            prime_physical_timer();
            return;
        }

        // otherwise, context switch in the idle_proc
        pre_context_switch(idle_proc, &active_process->kernel_stack);
        return;
    }else{

        // runqueue isn't empty, so we get the next process off the queue
        newproc = list_entry(runqueue.next, pcb_t, runqueue);
    }

    // HACK: quick guard so that this case is caught and doesn't cause crashes
    if(newproc == active_process){
        ERROR("Scheduler tried to schedule current active process.\n");
        prime_physical_timer();
        return;
    }

    // get the current process's kstack pointer
    u64 old_sp_buffer = &active_process->kernel_stack;

    // remove the new process from the runqeue since it's getting scheduled in
    if(newproc->pid != 0) list_remove(&newproc->runqueue);
    if(active_process->state == PROCESS_RUNNING){
        set_state(active_process, PROCESS_READY);

        // add the active process back to the runqueue since it's getting scheduled out
        if(active_process->pid != 0) list_add(&active_process->runqueue, &runqueue);
    }

    pre_context_switch(newproc, old_sp_buffer);
}

void start_scheduler(){
    // starts as the idle proc
    pcb_t* current = get_current();

    set_state(current, PROCESS_RUNNING);

    set_current(current);

    // pop the pcb from the runqueue so when the scheduler fires again, it doesn't show up
    list_remove(&current->runqueue);
    
    // trapframe: 0xffff80003fff1ee0
    drop_to_user(BASE_TRAPFRAME(current->kernel_stack), va_to_pa(current->vmem->ttbr));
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

// placeholder for now
void reap(pcb_t* proc){
    // mark the process as terminated
    set_state(proc, PROCESS_TERMINATED);

    // remove it from the scheduler
    remove_from_schedule(proc);

    pcb_t* parent = proc->parent;

    // if the parent was waiting on this process, reschedule the parent
    if(parent->waiting_on == proc->pid || parent->waiting_on == WAITING_ALL){
        reschedule(parent);
    }

    // reap the process' cwd buffer
    kfree(proc->cwd);

    // reap the process' vmas
    vma* v = NULL;
    list_head_t* p = proc->vmem->vmas.next;

    // free all the VMAs belonging to the process
    while(p != &proc->vmem->vmas){
        v = list_entry(p, vma, list);
        p = p->next;
        kfree(v);
    }

    // reap the process' file descriptors
    for(int i = 0; i < MAX_OPEN_FILES; i++){
        if(!proc->fds[i]) continue;
        if(!--proc->fds[i]->refcount){
            if(proc->fds[i]->file_ops->close){
                proc->fds[i]->file_ops->close(proc->fds[i]);
            }
            kfree(proc->fds[i]);
        }
    }

    // TODO: re-parent all the children to this process' parent
    memprofiler_result res1, res2;
    memprofiler_cfg cfg = { .pid = proc->pid };

    // before + after check of the memory
    profile(&cfg, &res1);

    reap_virtual_memory(proc->vmem->ttbr, 0);

    profile(&cfg, &res2);

    scheduler();
}

extern TEST_FN void user();
void* user_ptr = (void*)user;

void add_test_section_to_scheduler(){
    pcb_t* proc = pcb_allocate((u64) user_ptr);
    u64 test_phys = get_phys_test_region();
    u64 test_virt = get_virt_test_region();
    u64 test_size = get_test_size();
    u16 order = log2_pow2(test_size / 4096);

    map(test_virt, test_phys, order, MAP_USER | MAP_READ | MAP_EXEC, proc->vmem->ttbr);

    // write the return pointer into the user stack
    trap_frame_t* tf = BASE_TRAPFRAME(proc->kernel_stack);
    tf->elr_el1 = user_ptr;

    add_to_schedule(proc);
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