#include "arch/syscalls.h"
#include "drivers/gpio.h"

u64 sys_reboot(u64 magic1, u64 magic2, u64 cmd, u64 arg, u64, u64){
    // example in arch/arm/mach-bcm283x/reset.c, no defined docs
    while(1);
}

u64 sys_pulse_led(u64 pin_num, u64 turn_on, u64, u64, u64, u64){
    pulse(pin_num, !turn_on);
    return 0;
}

u64 sys_get_framebuffer(u64, u64, u64, u64, u64, u64){
    // return frame.fb;
    return 0;
}
