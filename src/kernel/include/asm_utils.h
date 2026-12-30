#ifndef __ASM_UTILS_H__
#define __ASM_UTILS_H__

#include <stdint.h>

extern void delay_lo(u64 ms);
extern void enable_mmu();

extern u64 page_frame_array_start();
extern u64 page_frame_array_end();

extern u64 static_page_region_start();
extern u64 static_page_region_end();
extern u64 static_page_region_pages();
extern u64 static_page_region_start_phys();

extern u64 virt_base();
extern u64 virt_base_lo();

extern u64 kernel_start();
extern u64 kernel_end();
extern u64 kernel_high_start();
extern u64 kernel_high_end();

extern u64 get_device_tree_start();

extern u64 kernel_src_end();

extern u64 get_core_pcb();

#endif