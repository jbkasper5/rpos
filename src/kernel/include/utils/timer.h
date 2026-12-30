#ifndef __TIMER_H__
#define __TIMER_H__

#include "macros.h"
#include "utils/datastructures.h"
#include "proc/process.h"
#include "utils/kprintf.h"
#include "drivers/peripherals/timer.h"
#include "drivers/peripherals/irq.h"
#include "drivers/peripherals/aux.h"
#include "arch/scheduler.h"

void prime_physical_timer();
void physical_timer_enable();

void prime_virtual_timer(u64 cycles);
void virtual_timer_enable();

u64 read_physical_timer();
u64 read_virtual_timer();

void clear_virtual_timer();

void timer_init();
void handle_timer_1();
void handle_timer_3();
void handle_physical_timer();
void handle_virtual_timer();
u64 timer_get_ticks();
void timer_sleep(u32 milliseconds);
void timer_nanosleep(u64 nanoseconds);

#endif