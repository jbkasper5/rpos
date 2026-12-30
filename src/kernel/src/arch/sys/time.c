#include "arch/syscalls.h"
#include "arch/scheduler.h"
#include "utils/timer.h"

u64 sys_nanosleep(u64 ns, u64, u64, u64, u64, u64){
    // slep
    timer_nanosleep(ns);
    deschedule();
    return 0;
}

u64 sys_clock_gettime(u64 clock, u64 kernel_timespec, u64, u64, u64, u64){
    return 0;
}
