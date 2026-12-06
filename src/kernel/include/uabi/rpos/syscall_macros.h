#ifndef __SYSCALL_MACROS_H__
#define __SYSCALL_MACROS_H__

#define SYS_MAX                     300


#define SYS_IO_SETUP                0
#define SYS_IO_DESTROY              1
#define SYS_IO_SUBMIT               2
#define SYS_IO_CANCEL               3
#define SYS_IO_GETEVENTS            4
#define SYS_SETXATTR                5
#define SYS_LSETXATTR               6

#define SYS_GETCWD                  17

#define SYS_DUP                     23

#define SYS_DUP3                    24

#define SYS_IOCTL                   29

#define SYS_CHDIR                   49

#define SYS_OPENAT                  56

#define SYS_PIPE2                   59

#define SYS_GETDENTS64              61
#define SYS_LSEEK                   62
#define SYS_READ                    63
#define SYS_WRITE                   64
#define SYS_READV                   65
#define SYS_WRITEV                  66

#define SYS_EXIT                    93
#define SYS_EXIT_GROUP              94
#define SYS_WAITID                  95

#define SYS_FUTEX                   98

#define SYS_NANOSLEEP               101

#define SYS_CLOCK_GETTIME           113

#define SYS_KILL                    129

#define SYS_REBOOT                  142

#define SYS_GETPID                  172

#define SYS_GETPPID                 173

#define SYS_BRK                     214
#define SYS_MUNMAP                  215

#define SYS_CLONE3                  220
#define SYS_EXECVE                  221
#define SYS_MMAP                    222

#define SYS_WAIT4                   260

#define SYS_PULSE_LED               292
#define SYS_GET_FRAMEBUFFER         293
#define SYS_FORK                    295

#define SYS_I2C                     296

#define SYS_SCRATCH                 299
#endif