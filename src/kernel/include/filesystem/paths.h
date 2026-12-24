#ifndef __PATHS_H__
#define __PATHS_H__

#include "macros.h"
#include "uabi/rpos/errno.h"
#include "utils/utils.h"
#include "memory/mem.h"

// IN-PLACE
i64 path_clean(char* str);

// COPY
i64 path_join(char* dest, size_t dest_size, const char* str1, const char* str2);

// IDK yet
// void path_sep();

#endif