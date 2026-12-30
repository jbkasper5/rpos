#ifndef __IRQ_H__
#define __IRQ_H__

#include "utils/kprintf.h"
#include "arch/entry.h"
#include "drivers/peripherals/irq.h"
#include "drivers/peripherals/aux.h"
#include "drivers/mini_uart.h"
#include "utils/utils.h"
#include "utils/timer.h"
#include "arch/scheduler.h"
#include "drivers/peripherals/gic.h"
#include "arch/gic.h"
#include "drivers/kbd.h"
#include "arch/kernel_types.h"

void irq_init_vectors();
void irq_enable();
void irq_disable(); 
void enable_interrupt_controller();

#endif