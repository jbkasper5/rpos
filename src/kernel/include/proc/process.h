#ifndef __PROCESS_H__
#define __PROCESS_H__

#include "macros.h"
#include "vfs/filesystem.h"
#include "mem/kmalloc.h"
#include "vfs/ext4/disk.h"
#include "proc/process_types.h"
#include "mem/mmap.h"
#include "vfs/filedescriptors.h"
#include "arch/entry.h"
#include "arch/kernel_types.h"
#include "uabi/rpos/errno.h"
#include "arch/scheduler.h"
#include "mem/memprofiler.h"
#include "asm_utils.h"

#define SET_PCB_REG_NUM(pcb, regnum, val)   (pcb->registers.regs[regnum] = val)
#define SET_PCB_REG(pcb, reg, val)          (pcb->registers.reg = val)

static inline pcb_t* get_current() {
    u64 pcb_addr;
    asm volatile("mrs %0, TPIDR_EL1" : "=r"(pcb_addr));
    return (pcb_t*)pcb_addr;
}

static inline void set_current(pcb_t* pcb) {
    asm volatile("msr TPIDR_EL1, %0" : : "r"(pcb));
}


extern pcb_t* grim_reaper_proc;
extern pcb_t* idle_proc;

#define MAX_PATH                    4096
#define ROOT_PATH                   "/"
#define ROOT_INODE_NUM              2


pcb_t* pcb_allocate();
void pcb_init(pcb_t* pcb, pcb_t* cloneproc);

proc_virt_mem_t* vmem_alloc(bool with_ttbr);
void vmem_free(proc_virt_mem_t* vmem);

u64 ustack_alloc(proc_virt_mem_t* vmem, u64 argv);

int fd_alloc(pcb_t* proc, file_t* file);
u32 atomic_increment(void* address, u32 increment);

void reap(pcb_t* pcb);

void set_state(pcb_t* pcb, enum PROC_STATE state);

#endif
