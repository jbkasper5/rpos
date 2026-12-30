#ifndef __FILESYSTEM_H__
#define __FILESYSTEM_H__

#include "macros.h"
#include "vfs/ext4/disk.h"
#include "vfs/filesystem_types.h"
#include "mem/kmalloc.h"
#include "mem/mem.h"
#include "utils/datastructures.h"
#include "utils/utils.h"
#include "uabi/rpos/errno.h"
#include "scalar.h"
#include "proc/process.h"
#include "vfs/filedescriptors.h"
#include "vfs/paths.h"

int close(file_t* file);
file_t* open(const char* pathname, u32 flags);
u64 read(file_t* file, void* buf, u64 count);
int seek(file_t* file, u64 offset, int whence);

u64 check_vfs(char* path);

#endif
