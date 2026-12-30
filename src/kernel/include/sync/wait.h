#ifndef __WAIT_H__
#define __WAIT_H__

#include "sync/spinlock.h"
#include "utils/datastructures.h"
#include "proc/process.h"
#include "arch/scheduler.h"
#include "sync/wait_types.h"
#include "uabi/rpos/errno.h"
#include "macros.h"

int default_wake_fn(wait_queue_entry_t* entry);

void init_waitqueue_head(wait_queue_head_t* q);

void prepare_to_wait(wait_queue_head_t* q, wait_queue_entry_t* entry);
void finish_wait(wait_queue_head_t* q, wait_queue_entry_t* entry);
void __wake_up(wait_queue_head_t* q, u32 nr);
pid_t do_wait(pcb_t* pcb, pid_t pid, i32* exit_status);

#define WAKE_ALL     0

static inline void wake_up_one(wait_queue_head_t* q) { __wake_up(q, 1); }
static inline void wake_up(wait_queue_head_t* q) { __wake_up(q, WAKE_ALL); }


#define DEFINE_WAIT(name)                                          \
    wait_queue_entry_t name = {                                    \
        .pcb = get_current(),                                      \
        .func    = default_wake_fn,                                \
        .entry   = { &(name).entry, &(name).entry }                \
    }

#define wait_event(q, condition)                       \
    do {                                               \
        DEFINE_WAIT(__w);                              \
        for (;;) {                                     \
            prepare_to_wait(&(q), &__w);               \
            if (condition) break;                      \
            deschedule();                              \
        }                                              \
        finish_wait(&(q), &__w);                       \
    } while (0)
    

#endif