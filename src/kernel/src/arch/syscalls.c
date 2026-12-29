#include "arch/syscalls.h"
#include "arch/scheduler.h"

syscall_fn_t syscall_table[SYS_MAX] = {
    [SYS_IOCTL]             = sys_ioctl,
    [SYS_CHDIR]             = sys_chdir,
    [SYS_IO_SETUP]          = sys_io_setup,
    [SYS_OPENAT]            = sys_openat,
    [SYS_WRITE]             = sys_write,
    [SYS_READV]             = sys_readv,
    [SYS_WRITEV]            = sys_writev,
    [SYS_GETDENTS64]        = sys_getdents64,
    [SYS_LSEEK]             = sys_lseek,
    [SYS_READ]              = sys_read,
    [SYS_MMAP]              = sys_mmap,
    [SYS_BRK]               = sys_brk,
    [SYS_CLONE3]            = sys_clone3,
    [SYS_EXECVE]            = sys_execve,
    [SYS_MUNMAP]            = sys_munmap,
    [SYS_EXIT]              = sys_exit,
    [SYS_EXIT_GROUP]        = sys_exit_group,
    [SYS_NANOSLEEP]         = sys_nanosleep,
    [SYS_GETPID]            = sys_getpid,
    [SYS_GETPPID]           = sys_getppid,
    [SYS_CLOCK_GETTIME]     = sys_clock_gettime,
    [SYS_REBOOT]            = sys_reboot,
    [SYS_GET_FRAMEBUFFER]   = sys_get_framebuffer,
    [SYS_PIPE2]             = sys_pipe2,
    [SYS_FORK]              = sys_fork,
    [SYS_WAITID]            = sys_waitid,
    [SYS_GETCWD]            = sys_getcwd,

    [SYS_WAIT4]             = sys_wait4,

    [SYS_SCRATCH]           = sys_scratch,
};

u64 handle_syscall(u64 x0, u64 x1, u64 x2, u64 x3, u64 x4, u64 x5, u64 syscall_number){
    if(syscall_number != 63) {
        DEBUG("Syscall Number: %d\n", syscall_number);
    }

    if(syscall_number >= SYS_MAX){
        WARNING("unimplemented syscall %d\n", syscall_number);
        return -ENOSYS;
    }

    if(syscall_table[syscall_number]){
        return syscall_table[syscall_number](x0, x1, x2, x3, x4, x5);
    }else{
        return -1;
    }
}
