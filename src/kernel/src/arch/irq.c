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

// #define IRQ_DEBUG

// keyboard flag for redirecting keypress IRQs
u8 kbd_flag = 0;


const char entry_error_messages[16][32] = {
	"SYNC_INVALID_EL1t",
	"IRQ_INVALID_EL1t",		
	"FIQ_INVALID_EL1t",		
	"ERROR_INVALID_EL1T",		

	"SYNC_INVALID_EL1h",
	"IRQ_INVALID_EL1h",		
	"FIQ_INVALID_EL1h",		
	"ERROR_INVALID_EL1h",		

	"SYNC_INVALID_EL0_64",		
	"IRQ_INVALID_EL0_64",		
	"FIQ_INVALID_EL0_64",		
	"ERROR_INVALID_EL0_64",	

	"SYNC_INVALID_EL0_32",		
	"IRQ_INVALID_EL0_32",		
	"FIQ_INVALID_EL0_32",		
	"ERROR_INVALID_EL0_32"	
};

void show_invalid_entry_message(u32 type, u64 esr, u64 instruction, u64 address){
	pcb_t* current = get_current();
	trap_frame_t* frame = BASE_TRAPFRAME(current->kernel_stack);
	ERROR("%s\n\n", entry_error_messages[type]);
	ERROR("Procnum: %d\n", current->pid);
	ERROR("\tTTBR: 0x%x\n", READ_SYSREG(ttbr0_el1));
	ERROR("\tException: 0x%x\n", esr);
	ERROR("\tFaulting instruction: 0x%x\n", instruction);
	ERROR("\tAddress causing fault: 0x%x\n", address);
	// ERROR("\tReturn address: ")
	if ((esr >> 26) == 0x3C && (esr & 0xFFFF) == 0xBEEF) {
		ERROR("PANIC!\n");
	}
}

void enable_interrupt_controller() {
	// enable CPU interface for GIC
	// interrupts have already been enabled in EL3 before dropping into kernel init
	REGS_GICC->gicc_ctlr = 0x1;
	REGS_BCMIRQ->irq0_enable_0 = AUX_IRQ;


}


void handle_irq(u64 reg_addr, u8 el){
    u32 irq = REGS_BCMIRQ->irq0_pending_0;
	u32 gic_irq = REGS_GICC->gicc_iar;

	#ifdef IRQ_DEBUG
	DEBUG("Handling IRQ from EL %d\n", el);
	DEBUG("Handling IRQ (context: 0x%x)...\n", reg_addr);
	DEBUG("BCM IRQ: %d, GIC IRQ: %d\n", irq, gic_irq);
	#endif
	
    while(irq){
        if(irq & AUX_IRQ){
            irq &= ~AUX_IRQ;

            // while((REGS_AUX->mu_iir & 4) == 4){
            //     DEBUG("UART Recv BCM: ");
            //     uart_putc(uart_getc());
            //     DEBUG("\n");
            // }
        }

		if (irq & SYS_TIMER_IRQ_1){
			irq &= ~SYS_TIMER_IRQ_1;

			handle_timer_1();
		}

		if (irq & SYS_TIMER_IRQ_3){
			irq &= ~SYS_TIMER_IRQ_3;

			handle_timer_3();
		}
    }

	// DEBUG("GIC IRQ: %d\n", gic_irq);
	bool invoke_scheduler = FALSE;
    if (gic_irq < 1020) {  // 1020 = spurious interrupt ID threshold
        if (gic_irq == 30) {
			#ifdef IRQ_DEBUG
			DEBUG("Handling interrupt 30...\n");
			#endif
			invoke_scheduler = TRUE;
        }else if(gic_irq == 27){
			DEBUG("Handling interrupt 27...\n");
			
			// handle the timer sleep stack
			handle_virtual_timer();
		}else if(gic_irq == 125){
			uint32_t iir = REGS_AUX->mu_iir;
			char c = REGS_AUX->mu_io & 0xFF;  // read clears the interrupt
			// DEBUG("Mini UART Recieved interrupt 125: %c\n", c);	

			// keyboard events now get routed here
			if(kbd_flag){
				handle_keyboard_event(c);
				invoke_scheduler = TRUE;
			}
			
		}else if(gic_irq == 89){
			DEBUG("Mini UART Recv: ");
			uart_putc(uart_getc());
			DEBUG("\n");
		}
        // Acknowledge end of interrupt
        REGS_GICC->gicc_eoir = gic_irq;
		if(invoke_scheduler) scheduler();
    }
}