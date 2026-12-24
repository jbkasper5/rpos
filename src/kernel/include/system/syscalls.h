#ifndef __SYSCALLS_H__
#define __SYSCALLS_H__

#include "uabi/rpos/syscall_macros.h"
#include "uabi/rpos/clone.h"
#include "macros.h"
#include "types/syscalls_types.h"

#define SYS_ERROR           -1ULL
#define SYS_SUCCESS         0


u64 sys_ioctl(u64 fd, u64 cmd, u64 arg, u64, u64, u64);
u64 sys_chdir(u64 filename, u64, u64, u64, u64, u64);
u64 sys_getcwd(u64 buffer, u64 size, u64, u64, u64, u64);
u64 sys_io_setup(u64, u64, u64, u64, u64, u64);
u64 sys_write(u64 fd, u64 buf, u64 count, u64, u64, u64);
u64 sys_readv(u64 fd, u64 vec,	u64 vlen, u64, u64, u64);
u64 sys_writev(u64 fd, u64 vec,	u64 vlen, u64, u64, u64);
u64 sys_getdents64(u64 fd, u64 dirent, u64 count, u64, u64, u64);
u64 sys_lseek(u64 fd, u64 offset, u64 whence, u64, u64, u64);
u64 sys_read(u64 fd, u64 buf, u64 count, u64, u64, u64);
u64 sys_nanosleep(u64 ns, u64, u64, u64, u64, u64);
u64 sys_getpid(u64, u64, u64, u64, u64, u64);
u64 sys_getppid(u64, u64, u64, u64, u64, u64);
u64 sys_clock_gettime(u64 clock, u64 kernel_timespec, u64, u64, u64, u64);
u64 sys_reboot(u64 magic1, u64 magic2, u64 cmd, u64 arg, u64, u64);
u64 sys_mmap(u64 addr, u64 len, u64 prot, u64 flags, u64 fd, u64 offset);
u64 sys_brk(u64 addr, u64, u64, u64, u64, u64);
u64 sys_munmap(u64 addr, u64 len, u64, u64, u64, u64);
u64 sys_clone3(u64 cl_args, u64 size, u64, u64, u64, u64);
u64 sys_execve(u64 path, u64 argv, u64 envp, u64, u64, u64);
u64 sys_waitid(u64 pid, u64, u64, u64, u64, u64);
u64 sys_futex(u64 addr, u64 op, u64 val, u64 utime, u64 addr2, u64 val2);
u64 sys_exit(u64 status, u64, u64, u64, u64, u64);
u64 sys_exit_group(u64 status, u64, u64, u64, u64, u64);
u64 sys_get_framebuffer(u64, u64, u64, u64, u64, u64);
u64 sys_openat(u64 dirfd, u64 path, u64 flags, u64 mode, u64, u64);
u64 sys_pipe2(u64 fd_rets, u64 flags, u64, u64, u64, u64);
u64 sys_fork(u64, u64, u64, u64, u64, u64);

u64 sys_wait4(u64 pid, u64 start_addr, u64 options, u64 ru, u64, u64);

u64 sys_scratch(u64, u64, u64, u64, u64, u64);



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

#endif