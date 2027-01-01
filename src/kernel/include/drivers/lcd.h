#ifndef __LCD_H__
#define __LCD_H__

#include "macros.h"
#include "drivers/peripherals/base.h"
#include "drivers/lcd_types.h"
#include "drivers/mailbox.h"
#include "utils/kprintf.h"
#include "mem/mem.h"
#include "mem/mmap.h"

#define GPU_BUS_TO_ARM(addr) ((addr) & 0x3FFFFFFF)

extern lcd_frame_t lcd_frame;

int panel_ready();
int init_framebuffer();
void write_pixel(u64 idx, u32 argb);

#endif