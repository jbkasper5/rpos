#include "memory/memprofiler.h"
#include "memory/paging.h"
#include "types/paging_types.h"
#include "types/process_types.h"
#include "types/mmu_types.h"
#include "asm_utils.h"
#include "memory/virtual_memory.h"

extern list_head_t proclist;


static void walk_virtual_memory(pte* parent_table, u8 level){
    // pte* child_table = NULL;
    u32 n_entries = PAGE_SIZE / 8;
    page_frame_t* base = (page_frame_t*) page_frame_array_start();
    for(int i = 0; i < n_entries; i++){
        if(!parent_table[i].md.valid) continue;

        if(level < 3 && parent_table[i].td.type == 1) {
            // This is a table, recurse!
            walk_virtual_memory((pte*) pa_to_va(parent_table[i].td.address << 12), level + 1);
        }else{
            u64 addr = parent_table[i].md.address << 12;
            page_frame_t* curr = base + parent_table[i].md.address;
            kprintf("\tlv %d: Leaf node address: 0x%x\n", level, addr);
            if(curr->flags.bits.state == PAGE_RESERVED){
                kprintf("\t\tAddr 0x%x: [RESERVED]\n", addr);
            }else{
                kprintf("\t\tAddr 0x%x: [.ref = %d, .order = 0x%x, .state = 0x%x, .flags = 0x%x, cow = %d]\n", addr, curr->refcount, curr->order, curr->flags.bits.state, curr->flags.bits.flags, parent_table[i].md.cow);
            }
        }
    }
    return;
}

static void profile_pid(u64 pid){
    if(list_empty(&proclist)){
        ERROR("Could not find pid '%d' to profile.\n", pid);
    }

    pcb_t* proc = NULL;

    // iterate over processes to match pids
    for (list_head_t* p = proclist.next; p != &proclist; p = p->next){
        pcb_t* lp = list_entry(p, pcb_t, proclist);
        if(lp->pid == pid){
            proc = lp;
            break;
        }
    }

    if(!proc){
        ERROR("Could not find pid '%d' to profile.\n", pid);
    }else{
        kprintf("Profiling memory starting from L0 '0x%x'\n", proc->vmem->ttbr);
        walk_virtual_memory((pte*) proc->vmem->ttbr, 0);
    }
}

static void get_percent_free(memprofiler_result* res){
    page_frame_t* curr = page_frame_array_start();
    page_frame_t* end = page_frame_array_end();

    u64 blocks_free = 0;
    u64 total_blocks = 0;
    while(curr != end){
        blocks_free += (curr->flags.bits.state == PAGE_FREE) ? (1 << curr->order) : 0;
        total_blocks += (1 << curr->order);
        curr += (1 << curr->order);
    }

    u64 pct = (blocks_free * 100000000ULL) / total_blocks;

    kprintf("Pages free: [%d/%d] | %d.%06d%%\n", blocks_free, total_blocks, pct / 1000000, pct % 1000000);
    
    if(res){
        res->total_pages = total_blocks;
        res->pages_free = blocks_free;
    }
}


void profile(memprofiler_cfg* cfg, memprofiler_result* res){
    if(cfg->pid) profile_pid(cfg->pid);

    page_frame_t* base = (page_frame_t*) page_frame_array_start();
    page_frame_t* base_end = (page_frame_t*) page_frame_array_end();
    page_frame_t* start = base + cfg->start_pfn;
    u64 n_pages = (cfg->count) ? cfg->count : base_end - start;
    // kprintf("Profiling %d pages...\n", n_pages);

    // u64 start_addr = (start - base) << 12;
    // page_frame_t* curr = start;
    // for(int i = 0; i < n_pages; i++){
    //     kprintf("   Addr 0x%x: [.order = 0x%x, .state = 0x%x, .flags = 0x%x]\n", start_addr, curr->order, curr->flags.bits.state, curr->flags.bits.flags);
    //     start_addr += (1 << 12);
    //     curr++;
    // }
    get_percent_free(res);
}

void ram_profile(){

}
