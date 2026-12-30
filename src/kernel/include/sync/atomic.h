#ifndef __ATOMIC_H__
#define __ATOMIC_H__

#include "macros.h"
#include "sync/atomic_types.h"

static inline void atomic_store_release(atomic_long_t* p, u64 val) {
    __asm__ volatile("stlr %x1, [%0]" :: "r"(p), "r"(val) : "memory");
}

u64 atomic_swap(atomic_long_t* addr, u64 swap);

#endif
