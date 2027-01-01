#ifndef __PROCESS_TYPES_H__
#define __PROCESS_TYPES_H__

#include "macros.h"
#include "utils/datastructures_types.h"
#include "vfs/ext4/disk_types.h"
#include "vfs/filesystem_types.h"
#include "mem/virtual_memory_types.h"
#include "sync/spinlock.h"
#include "sync/wait_types.h"

#define MAX_PROCESSES 64
#define MAX_OPEN_FILES 32

enum PROC_STATE{
    PROCESS_BLOCKED,
    PROCESS_READY,
    PROCESS_RUNNING,
    PROCESS_TERMINATED,
    PROCESS_EXITING,
    PROCESS_ZOMBIE,
    PROCESS_UNINITIALIZED,
};

enum WAIT_STATE{
    WAITING_ALL = -1,
    WAITING_NONE = 0
};

enum EXIT_STATUS{
    EX_OK           = 0,      /* successful termination */
    EX__BASE        = 64,      /* base value for error messages */
    EX_USAGE        = 64,      /* command line usage error */
    EX_DATAERR      = 65,      /* data format error */
    EX_NOINPUT      = 66,      /* cannot open input */
    EX_NOUSER       = 67,      /* addressee unknown */
    EX_NOHOST       = 68,      /* host name unknown */
    EX_UNAVAILABLE  = 69,      /* service unavailable */
    EX_SOFTWARE     = 70,      /* internal software error */
    EX_OSERR        = 71,      /* system error (e.g., can't fork) */
    EX_OSFILE       = 72,      /* critical OS file missing */
    EX_CANTCREAT    = 73,      /* can't create (user) output file */
    EX_IOERR        = 74,      /* input/output error */
    EX_TEMPFAIL     = 75,      /* temp failure; user is invited to retry */
    EX_PROTOCOL     = 76,      /* remote error in protocol */
    EX_NOPERM       = 77,      /* permission denied */
    EX_CONFIG       = 78,      /* configuration error */
};

typedef struct pcb_s {
    u64 kernel_stack;

    enum PROC_STATE state;
    enum EXIT_STATUS exit_status;

    pid_t pid;
    thread_ptr_t tp;

    list_head_t proclist;
    list_head_t runqueue;

    struct pcb_s* parent;
    list_head_t children;
    list_head_t siblings;
    wait_queue_head_t child_wait;

    char* cwd;
    u64 cwd_inode;

    vma* heap_vma;

    proc_virt_mem_t* vmem;       // all virtual memory information

    raw_spinlock_t lock;

    file_t* fds[MAX_OPEN_FILES];
    // file structure information
    // thread information
    // signal information
    // timer information
}pcb_t;

#endif
