#ifndef __PAGING_H__
#define __PAGING_H__

#include "utils/datastructures.h"
#include "macros.h"
#include "utils/kprintf.h"
#include "mem/mmu.h"
#include "mem/paging_types.h"
#include "mem/virtual_memory.h"
#include "mem/mem.h"
#include "mem/mmap.h"
#include "asm_utils.h"
#include "scalar.h"
#include "sync/spinlock.h"


void* buddy_alloc(u64 bytes);
void buddy_free(void* page);

void* buddy_alloc_pt();
u64 initialize_page_frame_array();
u8 get_block_order(u64 addr);
void* head_from_page(void* page_addr);
page_state get_page_owner(void* page_addr);
void set_page_owner(void* page_addr, page_state new_owner);

void* clone_virtual_memory(pte* parent_table);

u64 decrement_ref(void* addr);

#endif
