#include "macros.h"
#include "utils/kprintf.h"
#include "arch/irq.h"
#include "utils/utils.h"
#include "utils/timer.h"
#include "drivers/gpio.h"
#include "drivers/peripherals/gic.h"
#include "arch/scheduler.h"
#include "mem/mmu.h"
#include "drivers/mailbox.h"
#include "drivers/lcd.h"
#include "drivers/cli.h"
#include "drivers/emmc.h"
#include "vfs/ext4/disk.h"
#include "vfs/filesystem.h"
#include "mem/kmalloc.h"
#include "proc/elf.h"
#include "drivers/dt.h"
#include "drivers/kbd.h"
#include "mem/memprofiler.h"

void hardware_init(){

    finish_virtual_mapping();

    // load the font for the CLI
    load_font();

    // change memory attributes for things the mailbox needs, can't be cacheable
    mailbox_init();

    // INFO("Enabling LCD panel...\n");
    // init_framebuffer();

    INFO("Enabling interrupt controller...\n");
    enable_interrupt_controller();

    INFO("Enabling system timers...\n");
    timer_init();

    INFO("Enabling SD...\n");
    if(!emmc_init()){
        ERROR("SD card initialization failed.\n");
        while(1);
    }

    INFO("Initializing kernel heap...\n");
    kheap_init();

    INFO("Enabling system scheduler...\n");
    scheduler_init();

    INFO("Initializing filesystem...\n");
    filesystem_init();

    INFO("Initializing device drivers...\n");
    device_tree_init();

    INFO("Initializing keyboard handler...\n");
    keyboard_init();

    INFO("Enabling physical timer...\n");
    physical_timer_enable();

    INFO("Enabling virtual timer...\n");
    virtual_timer_enable();

    INFO("Priming physical timer...\n");
    prime_physical_timer();

    // INFO("Enabling IRQ interrupts...\n");
    // irq_enable();

    INFO("Hardware initialization complete.\n\n");
}

int kernel_main(){
    hardware_init();

    // proper drop into user land
    // add_shell_to_scheduler();

    add_init_to_scheduler();

    start_scheduler();
    return 0;
}