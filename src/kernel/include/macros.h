#ifndef __MACROS_H__
#define __MACROS_H__

#include "scalar.h"
#include "uabi/rpos/errno.h"

// decomissioned
// double seconds_since_boot();

u64 usec_since_boot();
u64 ticks_since_boot();

extern bool kernel_log_ready;

#define LOG(color, label, ...) do {                                   \
    if (!kernel_log_ready) break;                                     \
    u64 _ts = usec_since_boot();                                      \
    kprintf("[\e[" color "m" label " %d.%06ds\e[0m] ",                \
            _ts / 1000000, _ts % 1000000);                            \
    kprintf(__VA_ARGS__);                                             \
} while(0)

#ifdef CONFIG_DEBUG
#define DEBUG(...)   LOG("35", "DEBUG",   __VA_ARGS__)
#else
#define DEBUG(...)
#endif
#define INFO(...)    LOG("32", "INFO",    __VA_ARGS__)
#define WARNING(...) LOG("33", "WARNING", __VA_ARGS__)
#define ERROR(...)   LOG("31", "ERROR",   __VA_ARGS__)

#ifdef DEEPDEBUG
#define HIDDENDEBUG(fmt, ...) \
    LOG("36", "DEEP", "%s:%d %s(): " fmt, __FILE__, __LINE__, __func__, ##__VA_ARGS__)
#else
#define HIDDENDEBUG(fmt, ...) do {} while(0)
#endif

#ifdef NULL
#undef NULL
#endif

#define NULL        0

#define FALSE       0
#define TRUE        1

#define DEBUG_PIN           17 // pi pin 11, ground pin 9
#define USER_PIN            18 // pi pin 12, ground pin 14
#define USER_PIN_2          11 // pi pin 23, ground pin 25


#define UNSCALED_POINTER_ADD(ptr, val)      ((void*)((char*)ptr + val))
#define UNSCALED_POINTER_SUB(ptr, val)      ((void*)((char*)ptr - val))


#define WFI()       asm volatile("wfi")
#define PACKED      __attribute__((packed))
#define BOOT_FN     __attribute__((section(".text.boot")))
#define BOOT_DATA   __attribute__((section(".boot.data")))
#define BOOT_BSS    __attribute__((section(".boot.bss")))
#define BOOT_RODATA __attribute__((section(".boot.rodata")))

#define TEST_RODATA     __attribute__((section(".test.rodata")))

#define INTERRUPT_ENABLE()        asm volatile("msr daifclr, #0xf")
#define INTERRUPT_DISABLE()       asm volatile("msr daifset, #0xf")

#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#define MIN(x, y) (((x) < (y)) ? (x) : (y))

#define ALIGN(x, a) (((x) + ((a) - 1)) & ~((a) - 1))
#define ALIGN_DOWN(addr, align) ((addr) & ~((align) - 1))
#define ALIGN_UP(addr, align)   (((addr) + ((align) - 1)) & ~((align) - 1))

#define READ_SYSREG(reg) ({                                     \
    u64 _v;                                                     \
    __asm__ volatile("mrs %0, " #reg : "=r"(_v) :: "memory");   \
    _v;                                                         \
})

#define WRITE_SYSREG(reg, val) do {                                         \
    __asm__ volatile("msr " #reg ", %0" :: "r"((u64)(val)) : "memory");     \
} while(0)

#define container_of(ptr, type, member) ((type*)((char*)(ptr) - offsetof(type, member)))

#define MAX_ERRNO       4095
#define IS_ERR(ptr)     ((u64)(ptr) >= (u64) - MAX_ERRNO)
#define PTR_ERR(ptr)    ((i64)(ptr))
#define ERR_PTR(err)    ((void*)(i64)(err))

extern void panic();
extern u64 pa_to_va(u64 pa);
extern u64 va_to_pa(u64 va);

#endif