#ifndef __ELF_H__
#define __ELF_H__

#include "macros.h"
#include "vfs/filesystem.h"
#include "vfs/ext4/disk.h"
#include "mem/kmalloc.h"
#include "proc/process.h"
#include "mem/paging.h"
#include "mem/mmap.h"
#include "arch/scheduler.h"
#include "proc/elf_types.h"
#include "arch/entry.h"
#include "arch/kernel_types.h"
#include "utils/utils.h"
#include "uabi/rpos/errno.h"

// 0x7f 'E' 'L' 'F', backwards for endianness
#define ELF_MAGIC   0x464c457f




int readelf(file_t* file, elf_image* ret, u64 argv, u64 envp);

#endif
