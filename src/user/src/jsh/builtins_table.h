#ifndef __BUILTINS_TABLE_H__
#define __BUILTINS_TABLE_H__

#include "builtins.h"

typedef int (*builtin_fn)(int, char**);

char* const builtins[] = { "cd", "exit" };

builtin_fn builtin_table[sizeof(builtins) / sizeof(builtins[0])] = {
    [0] = bi_cd,
    [1] = bi_exit,
};

#endif