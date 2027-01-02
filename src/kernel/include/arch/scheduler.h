#ifndef __SCHEDULER_H__
#define __SCHEDULER_H__

#include "arch/scheduler_constants.h"
#include "proc/process.h"
#include "macros.h"
#include "utils/timer.h"
#include "utils/kprintf.h"
#include "drivers/peripherals/gpio.h"
#include "drivers/gpio.h"
#include "mem/mem.h"
#include "mem/mm.h"
#include "mem/mmap.h"
#include "arch/kernel_types.h"
#include "mem/memprofiler.h"
#include "proc/elf.h"
#include "arch/irq.h"

extern void drop_to_user(u64 kstack, u64 ttbr);

void scheduler_init();
void start_scheduler();
void add_to_schedule(pcb_t* proc);
void scheduler();
void deschedule();
void reschedule(pcb_t* proc);

void remove_from_schedule(pcb_t* proc);

void add_shell_to_scheduler();
void add_init_to_scheduler();

extern void* context_switch();
extern void switch_user_tlb(u64);
extern void ret_from_fork();

#endif
