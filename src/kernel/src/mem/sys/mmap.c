#include "arch/syscalls.h"
#include "arch/scheduler.h"

#include "uabi/rpos/mman.h"

u64 sys_mmap(u64 addr, u64 len, u64 prot, u64 flags, u64 fd, u64 offset){
    u64 start_addr = ALIGN_DOWN(addr, PAGE_SIZE);
    u64 end_addr = ALIGN_UP(addr + len, PAGE_SIZE);
    pcb_t* current = get_current();

    vma* found_vma = NULL;
    for (list_head_t* p = current->vmem->vmas.next; p != &current->vmem->vmas; p = p->next){
        vma* v = list_entry(p, vma, list);

        // start address lies within an existing VMA
        if(v->start < addr && v->end > addr){
            DEBUG("Found VMA containing requested mem.\n");
            found_vma = v;
        }
    }

    if(!found_vma){
        found_vma = (vma*) kmalloc(sizeof(vma));

        found_vma->start = start_addr;
        found_vma->end = end_addr;

        // BUG: need to check for prot incompatibilities (i.e. write/exec)
        if(prot & PROT_NONE) prot = 0;
        if((prot & PROT_WRITE) && (prot & PROT_EXEC)){
            WARNING("user requested WX memory. Defaulting to RW.\n");
            prot = PROT_READ | PROT_WRITE;
        }

        found_vma->permissions = prot;
        list_add(&found_vma->list, &current->vmem->vmas);
    }else{
        DEBUG("Attempting to modify existing VMA to fit request...\n");
    }

    return found_vma->start;
}

u64 sys_brk(u64 addr, u64, u64, u64, u64, u64){
    pcb_t* current = get_current();

    u64 brk = current->vmem->brk;

    // get the heap VMA, if it exists
    vma* heap_vma = current->vmem->heap_vma;

    if(!heap_vma){
        DEBUG("Heap VMA not initialized.\n");

        heap_vma = (vma*) kmalloc(sizeof(vma));

        heap_vma->start = current->vmem->start_brk;
        heap_vma->end = brk;
        heap_vma->permissions = VMA_USER | VMA_READ | VMA_WRITE;

        list_add(&heap_vma->list, &current->vmem->vmas);

        current->vmem->heap_vma = heap_vma;
    }else{
        DEBUG("Found heap VMA with [0x%x, 0x%x]\n", heap_vma->start, heap_vma->end);

        // force the address to lie on a page boundary
        addr = ALIGN_UP(addr, PAGE_SIZE);

        // disallow shrinking of the heap
        if(addr < heap_vma->end){
            return heap_vma->end;
        }

        for (list_head_t* p = current->vmem->vmas.next; p != &current->vmem->vmas; p = p->next){
            vma* v = list_entry(p, vma, list);

            if(v == heap_vma) continue;

            // if the requested address falls within the boundary of a different VMA, deny the request
            if(v->start < addr && v->end > addr){
                return heap_vma->end;
            }
        }

        // if we found no issues, then extend the heap
        heap_vma->end = addr;
    }

    return heap_vma->end;
}

u64 sys_munmap(u64 addr, u64 len, u64, u64, u64, u64){
    // unmap a chunk of memory starting from addr
    return 0;
}
