#include "utils/kprintf.h"
#include "drivers/peripherals/timer.h"
#include "drivers/peripherals/irq.h"
#include "drivers/peripherals/aux.h"
#include "arch/scheduler.h"
#include "utils/timer.h"

const u32 interval_1 = CLOCKHZ;
u32 curr_val_1 = 0;

const u32 interval_3 = CLOCKHZ / 4;
u32 curr_val_3 = 0;

pqnode_t heap_storage[MAX_PROCESSES];
pq_t sleep_timer_queue = {
    .heap = heap_storage,
    .size = MAX_PROCESSES,
    .items = 0
};

void timer_init(){
    curr_val_1 = REGS_TIMER->counter_lo;
    curr_val_1 += interval_1;
    REGS_TIMER->compare[1] = curr_val_1;

    curr_val_3 = REGS_TIMER->counter_lo;
    curr_val_3 += interval_3;
    REGS_TIMER->compare[3] = curr_val_3;
}

void handle_timer_1(){
    curr_val_1 += interval_1;
    REGS_TIMER->compare[1] = curr_val_1;
    REGS_TIMER->control_status |= SYS_TIMER_IRQ_1;

    DEBUG("Timer 1 received.\n");
}

void handle_timer_3(){
    curr_val_3 += interval_3;
    REGS_TIMER->compare[3] = curr_val_3;
    REGS_TIMER->control_status |= SYS_TIMER_IRQ_3;

    DEBUG("Timer 3 received.\n");
}

void handle_physical_timer(){
    prime_physical_timer();
    DEBUG("Physical timer received.\n");
}

void handle_virtual_timer(){
    // pop node from top of the queue
    // priority contains the timer that just completed
    // element is the integer proclist index that finished the timer request
    pqnode_t node = pq_pop(&sleep_timer_queue);

    reschedule((pcb_t*) node.element);

    if(sleep_timer_queue.items){
        DEBUG("Items remaining in queue: %d\n", sleep_timer_queue.items);
        // prime the next request, if there is one
        prime_virtual_timer(pq_peek(&sleep_timer_queue).priority);
    }else{
        // otherwise, disable the timer until someone else makes the nanosleep syscall
        DEBUG("No more sleep requests, clearing virtual timer. \n");
        clear_virtual_timer();
    }
}

u64 timer_get_ticks(){
    u32 hi = REGS_TIMER->counter_hi;
    u32 lo = REGS_TIMER->counter_lo;

    if(hi != REGS_TIMER->counter_hi){
        hi = REGS_TIMER->counter_hi;
        lo = REGS_TIMER->counter_lo;
    }

    return ((u64) hi << 32) | lo;
}

void timer_sleep(u32 milliseconds){
    u64 start = timer_get_ticks();
    while(timer_get_ticks() < start + (milliseconds * 1000));
}

void timer_nanosleep(u64 nanoseconds){
    // TODO: CLOCKHZ needs tuning, nanoseconds don't properly convert to seconds
    u64 timer_request = ((nanoseconds * CLOCKHZ) / 1000000000ULL) + read_virtual_timer();

    // priority = absolute timer request, element = active process
    pq_add(&sleep_timer_queue, timer_request, (uintptr_t) get_current());

    // in case the incoming request is less than that of the existing request, reprogram
    // the timer, since the queue always has the earliest deadline first

    timer_request = pq_peek(&sleep_timer_queue).priority;
    DEBUG("Timer request value: 0x%x\n", timer_request);
    prime_virtual_timer(timer_request);
}