#ifndef __MMU_H__
#define __MMU_H__

#include "macros.h"
#include "mem/mem.h"
#include "utils/utils.h"
#include "mem/mmu_types.h"
#include "mem/mm.h"
#include "mem/mmap.h"
#include "mem/virtual_memory.h"
#include "mem/paging.h"
#include "drivers/lcd.h"
#include "drivers/gpio.h"
#include "drivers/peripherals/base.h"
#include "drivers/peripherals/gic.h"
#include "utils/kprintf.h"
#include "asm_utils.h"
#include "mem/paging_types.h"
#include "mem/virtual_memory_types.h"

extern proc_virt_mem_t kernel_vmem;

#define NO_EXECUTE      1
#define ALLOW_EXECUTE   008

#define INVALID_PT_METADATA             -1

// 4 GiB RAM = 2 ^ 32
// 4 KiB pages = 2 ^ 12
// 2 ^ 20 = (1 << 20) pages = (1 << 20) bytes given 1B metadata per page

void mmu_init();
void finish_virtual_mapping();
u64* initialize_page_tables();
u64* create_kernel_identity_mapping();

#endif
