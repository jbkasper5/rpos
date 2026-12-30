#ifndef __MEMPROFILER_H__

#include "scalar.h"
#include "utils/kprintf.h"
#include "proc/process_types.h"
#include "mem/paging.h"
#include "mem/paging_types.h"
#include "mem/mmu_types.h"
#include "asm_utils.h"
#include "mem/virtual_memory.h"


typedef struct {
    // WHAT to scan
    u64 start_pfn;    // default 0
    u64 count;        // 0 => whole covered PFA
    u32 stride;       // pages per glyph; 0/1 => one page each

    // HOW to render
    // profile_lens lens;   // default LENS_STATE

    // FILTER (optional)
    u8   state_mask;  // 0 => all; else (1<<PAGE_BUDDY)|... to restrict
    bool only_shared; // refcount > 1 only
    pcb_t*  pcb;         // NULL = All, otherwise specified PCB

    // LAYOUT
    u32  per_line;    // 0 => 64
    bool legend;
    bool summary;     // totals at the end
} memprofiler_cfg;

typedef struct {
    u64 pages_free;
    u64 total_pages;
} memprofiler_result;


void profile(memprofiler_cfg* cfg, memprofiler_result* res);
void ram_profile();

#define __MEMPROFILER_H__
#endif