#ifndef __PATH_TYPES_H__
#define __PATH_TYPES_H__

#include "macros.h"
#include "types/scalar.h"

typedef struct {
    size_t size;
    u32 inode;
    u64 mode;           // following ext4, encodes permissions and file type
} path_properties;

#endif