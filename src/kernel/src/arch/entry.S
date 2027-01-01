#include "arch/entry.h"

.section .rodata
my_string:
    .asciz "ELR_EL1: 0x%x\n"
my_string_2:
    .asciz "Coming from EL: %d\n"
my_string_3:
    .asciz "IRQ from EL: %d\n"
pc_string:
    .asciz "Return PC: 0x%x\n"

.section .text
.macro ventry label
.align 7
    b   \label
.endm

.macro handle_invalid_entry type
    kernel_entry
    mov x0, #\type
    mrs x1, esr_el1
    mrs x2, elr_el1
    mrs x3, far_el1
    bl show_invalid_entry_message
.endm

.macro kernel_entry
    sub sp, sp, #S_FRAME_SIZE
    stp x0, x1, [sp, #16 * 0]
    stp x2, x3, [sp, #16 * 1]
    stp x4, x5, [sp, #16 * 2]
    stp x6, x7, [sp, #16 * 3]
    stp x8, x9, [sp, #16 * 4]
    stp x10, x11, [sp, #16 * 5]
    stp x12, x13, [sp, #16 * 6]
    stp x14, x15, [sp, #16 * 7]
    stp x16, x17, [sp, #16 * 8]
    stp x18, x19, [sp, #16 * 9]
    stp x20, x21, [sp, #16 * 10]
    stp x22, x23, [sp, #16 * 11]
    stp x24, x25, [sp, #16 * 12]
    stp x26, x27, [sp, #16 * 13]
    stp x28, x29, [sp, #16 * 14]

    /*
    stp v0, v1
    
    */

    // save SP_EL0 context
    mrs x0, SP_EL0
    stp x30, x0, [sp, #16 * 15]

    // THIS IS FINE
    mrs x0, ELR_EL1
    mrs x1, SPSR_EL1
    stp x0, x1, [sp, #16 * 16]

    // reload x0 and x1 to preserve the parameters passed to the kernel
    ldp x0, x1, [sp, #16 * 0]
.endm

.macro kernel_exit
    ldp x2, x3, [sp, #16 * 1]
    ldp x4, x5, [sp, #16 * 2]
    ldp x6, x7, [sp, #16 * 3]
    ldp x8, x9, [sp, #16 * 4]
    ldp x10, x11, [sp, #16 * 5]
    ldp x12, x13, [sp, #16 * 6]
    ldp x14, x15, [sp, #16 * 7]
    ldp x16, x17, [sp, #16 * 8]
    ldp x18, x19, [sp, #16 * 9]
    ldp x20, x21, [sp, #16 * 10]
    ldp x22, x23, [sp, #16 * 11]
    ldp x24, x25, [sp, #16 * 12]
    ldp x26, x27, [sp, #16 * 13]
    ldp x28, x29, [sp, #16 * 14]
    ldp x30, x0, [sp, #16 * 15]

    // write value back into stack pointer
    msr SP_EL0, x0

    // restore user program counter and processor state
    ldp x0, x1, [sp, #16 * 16]
    msr ELR_EL1, x0
    msr SPSR_EL1, x1

    ldp x0, x1, [sp, #16 * 0]
    add sp, sp, #S_FRAME_SIZE
.endm

.align 11
.globl vectors
vectors:
    ventry sync_invalid_el1t
    ventry irq_invalid_el1t
    ventry fiq_invalid_el1t
    ventry error_invalid_el1t

    ventry sync_invalid_el1h
    ventry handle_el1_irq
    ventry fiq_invalid_el1h
    ventry error_invalid_el1h

    # system calls from user processes
    ventry handle_el0_svc
    ventry handle_el0_irq
    ventry fiq_invalid_el0_64
    ventry error_invalid_el0_64

    ventry sync_invalid_el0_32
    ventry irq_invalid_el0_32
    ventry fiq_invalid_el0_32
    ventry error_invalid_el0_32


sync_invalid_el1t:
    handle_invalid_entry SYNC_INVALID_EL1T
    b err_hang

irq_invalid_el1t:
    handle_invalid_entry IRQ_INVALID_EL1T
    b err_hang

fiq_invalid_el1t:
    handle_invalid_entry FIQ_INVALUD_EL1T
    b err_hang

error_invalid_el1t:
    handle_invalid_entry ERROR_INVALID_EL1T
    b err_hang

# ERROR HANDLER FOR KERNEL MODE
sync_invalid_el1h:
    # handle_invalid_entry SYNC_INVALID_EL1H
    mrs x10, esr_el1
    mrs x11, far_el1
    mrs x12, elr_el1
    handle_invalid_entry SYNC_INVALID_EL1H
sync_invalid_el1h_hold:
    wfi
    b sync_invalid_el1h_hold   // halt here for GDB to inspect

# IRQ HANDLER FOR KERNEL MODE
handle_el1_irq:
    kernel_entry

    // move context into first param
    mov x0, sp

    mrs x1, SPSR_EL1
    lsr x1, x1, #2
    and x1, x1, #3         // x1 = EL (0, 1, etc.)

    bl handle_irq
    kernel_exit
    eret


fiq_invalid_el1h:
    handle_invalid_entry FIQ_INVALUD_EL1H
    b err_hang

error_invalid_el1h:
    handle_invalid_entry ERROR_INVALID_EL1H
    b err_hang

# SYSTEM CALL HANDLER FOR USER MODE
handle_el0_svc:
    # disable interrupts while we're handling the system call
    # msr daifset, #0xf

    // backup all user registers and processor state
    kernel_entry

    # msr daifclr, #0xf

    #ifdef CONFIG_DEBUG
    # mrs x1, SPSR_EL1
    # lsr x1, x1, #2
    # and x1, x1, #3         // x1 = EL (0, 1, etc.)

    # ldr x0, =my_string_2
    # bl kprintf
    #endif

    mrs x0, esr_el1

    // extract the exception class from ESR
    lsr x1, x0, #26

    // 0x24 is data abort
    cmp x1, #0x24
    b.eq handle_el0_fault_staging

    // 0x20 is an instruction abort
    cmp x1, #0x20
    b.eq handle_el0_fault_staging

    // prepare arguments for the system call
    ldp x0, x1, [sp, #16 * 0]
    ldp x2, x3, [sp, #16 * 1]
    ldp x4, x5, [sp, #16 * 2]    
    ldr x8, [sp, #16 * 4]

    // since x8 contains the syscall number, move it into parameter register 7 to call
    // the syscall handler
    mov x6, x8

    // sp contains the register file for the user process
    mov x7, sp

    // handle the system call
    bl handle_syscall

    // write the return value from handle_syscall into the x0 value of the 
    str x0, [sp, #16 * 0]

    // jump to the exit label
    b handle_el0_irq_exit

handle_el0_fault_staging:
    // move the faulting address into the parameter register
    mrs x0, far_el1

    // move the exception status into x1
    mrs x1, esr_el1

    mrs x2, sp_el0        // ground truth at fault time

    // branch and link to the fault handler
    bl handle_el0_fault

handle_el0_irq_exit:
    // restore registers and processor state
    kernel_exit

    // eret will handle the re-enabling of interrupts with the SPSR register
    eret


# IRQ HANDLER FOR USER MODE
handle_el0_irq:
    kernel_entry

    #ifdef CONFIG_DEBUG
    # mrs x1, SPSR_EL1
    # lsr x1, x1, #2
    # and x1, x1, #3         // x1 = EL (0, 1, etc.)

    # ldr x0, =my_string_3
    # bl kprintf
    #endif

    // put the register file pointer into x0
    mov x0, sp

    // reload EL into x1
    mrs x1, SPSR_EL1
    lsr x1, x1, #2
    and x1, x1, #3         // x1 = EL (0, 1, etc.)

    bl handle_irq

    kernel_exit
    
    eret



fiq_invalid_el0_64:
    handle_invalid_entry FIQ_INVALUD_EL0_64
    b err_hang

error_invalid_el0_64:
    handle_invalid_entry ERROR_INVALID_EL0_64
    b err_hang

sync_invalid_el0_32:
    handle_invalid_entry SYNC_INVALID_EL0_32
    b err_hang

irq_invalid_el0_32:
    handle_invalid_entry IRQ_INVALID_EL0_32
    b err_hang


fiq_invalid_el0_32:
    handle_invalid_entry FIQ_INVALUD_EL0_32
    b err_hang

error_invalid_el0_32:
    handle_invalid_entry ERROR_INVALID_EL0_32
    b err_hang



.globl ret_from_fork
.globl ret_from_fork_no_cs
ret_from_fork:

    bl post_context_switch

ret_from_fork_no_cs:
    kernel_exit

    eret
    

.globl err_hang
err_hang:
    b err_hang
