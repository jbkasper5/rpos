#ifndef __MMAP_H__
#define __MMAP_H__

#include "macros.h"
#include "mem/mmu.h"
#include "mem/virtual_memory.h"
#include "mem/virtual_memory_types.h"
#include "mem/paging.h"
#include "scalar.h"
#include "sync/spinlock.h"
#include "asm_utils.h"
#include "linker_symbols.h"

// virtual memory flags
#define MAP_READ        (1UL << 0)
#define MAP_WRITE       (1UL << 1)
#define MAP_EXEC        (1UL << 2)
#define MAP_USER        (1UL << 3)
#define MAP_KERNEL      (1UL << 4)
#define MAP_DEVICE      (1UL << 5)
#define MAP_NOCACHE     (1UL << 6)
#define MAP_CACHE       (1UL << 7)
#define MAP_WRITE_COMB  (1UL << 8)

// maps a virtual block to a physical block
// physical blocks are expected to be returned from the buddy allocator
bool map(u64 virt_block, u64 phys_block, u8 block_order, u64 flags, proc_virt_mem_t* vmem);
bool map_pages(u64 virt_block, u64 phys_block, u32 blocks, u64 flags, proc_virt_mem_t* vmem);
bool map_blocks(u64 virt_block, u64 phys_block, u32 blocks, u64 flags, proc_virt_mem_t* vmem);
bool update_mapping(u64 virt_start, u64 virt_end, u64 flags, proc_virt_mem_t* vmem);
uintptr_t alloc_page_table();

#endif