#include "synchronization/mutex.h"
#include "synchronization/spinlock.h"
#include "memory/kmalloc.h"
#include "system/scheduler.h"

#define ACQUIRE(mutex, current) (atomic_swap(&mutex->owner, current) == 0)

struct pcb_s;

mutex_t* mutex_init(){
    mutex_t* m = (mutex_t*) kmalloc(sizeof(mutex_t));
    if(!m) return NULL;

    init_waitqueue_head(&m->wait_list);
    m->owner = MUTEX_UNLOCKED;
    return m;
}

void mutex_acquire(mutex_t* mutex){
    pcb_t* current = get_current();

    DEBUG("Process %d attempting to acquire mutex at 0x%x...\n", current->pid, mutex);

    // early release path
    if (ACQUIRE(mutex, (u64)current)) return;

    wait_event(mutex->wait_list, ACQUIRE(mutex, (u64)current));
}

void mutex_release(mutex_t* mutex){
    // release the mutex
    atomic_store_release(&mutex->owner, MUTEX_UNLOCKED);

    // lock on the waitlist handles race conditions
    wake_up_one(&mutex->wait_list);

    // invoke the scheduler to allow the processes released by this mutex 
    // to acquire it before this process acquires it again
    scheduler();
}
