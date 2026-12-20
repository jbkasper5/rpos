#include "synchronization/wait.h"
#include "system/process.h"
#include "system/scheduler.h"
#include "uabi/rpos/errno.h"

void init_waitqueue_head(wait_queue_head_t* q){
    INIT_LIST_HEAD(&q->head);
    spinlock_init(&q->lock);
} 

void __wake_up(wait_queue_head_t* q, u32 nr){
    spinlock_acquire(&q->lock);
    u32 count = 0;
    while(!list_empty(&q->head)){
        // read the entry from the tail, since it's the oldest
        wait_queue_entry_t* entry = list_entry(q->head.prev, wait_queue_entry_t, entry);

        // remove the waiter from the queue
        list_remove(&entry->entry);

        // call the wait function from the entry
        entry->func(entry);

        // determine how many listeners we've woken (0 for all)
        if(nr && (++count) >= nr) break;
    }
    spinlock_release(&q->lock);
}

void prepare_to_wait(wait_queue_head_t* q, wait_queue_entry_t* entry){
    spinlock_acquire(&q->lock);
    if (list_empty(&entry->entry)) list_add(&entry->entry, &q->head);
    set_state(entry->pcb, PROCESS_BLOCKED);
    spinlock_release(&q->lock);
}

void finish_wait(wait_queue_head_t* q, wait_queue_entry_t* entry){
    set_state(entry->pcb, PROCESS_RUNNING);
    spinlock_acquire(&q->lock);
    if (!list_empty(&entry->entry)) list_remove(&entry->entry);
    spinlock_release(&q->lock);
}

int default_wake_fn(wait_queue_entry_t* entry){
    pcb_t* task_to_wake = entry->pcb;
    reschedule(task_to_wake);
    return TRUE;
}

static void reap_pcb(pcb_t* pcb){
    // unlink the child from the parent
    list_remove(&pcb->siblings);

    // unlink it from the process list
    list_remove(&pcb->proclist);

    // BUG: Need to align the kernel stack to it's actual top 
    buddy_free(pcb->kernel_stack);

    // free the PCB
    kfree(pcb);
}

pid_t do_wait(pcb_t* pcb, pid_t pid, i32* exit_status){
    pcb_t *child, *tmp, *found_child;
    found_child = NULL;
    list_for_each_entry_safe(child, tmp, &pcb->children, siblings){
        if(pid == -1){
            found_child = child;
            if(child->state == PROCESS_ZOMBIE) break;
            continue;
        }else if(child->pid == pid){
            found_child = child;
            break;
        }
    }

    if(!found_child){
        return -ECHILD;
    }

    if(found_child->state == PROCESS_ZOMBIE){    
        // copy exit status
        *exit_status = found_child->exit_status;

        i32 ret = found_child->pid;

        // free up remaining child resources like kstack and PCB
        reap_pcb(found_child);

        return ret;
    }else{
        return 0;
    }
}