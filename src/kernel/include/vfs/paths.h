#ifndef __PATHS_H__
#define __PATHS_H__

#include "macros.h"
#include "uabi/rpos/errno.h"
#include "utils/utils.h"
#include "mem/mem.h"
#include "vfs/path_types.h"
#include "vfs/filesystem_types.h"
#include "proc/process_types.h"
#include "vfs/ext4/disk.h"
#include "mem/kmalloc.h"

// IN-PLACE
i64 path_clean(char* str);

// COPY
i64 path_join(char* dest, size_t dest_size, const char* str1, const char* str2);

// path resolution
u64 resolve_path(const char* path, u64 start_inode, path_properties* p);

// IDK yet
// void path_sep();

#endif