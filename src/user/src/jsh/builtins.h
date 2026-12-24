#ifndef __BUILTINS_H__
#define __BUILTINS_H__

#include "usermacros.h"
#include "userlib.h"

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <dirent.h>

int check_builtin(char* cmd);
int do_builtin(int builtin_no, int argc, char** argbuf);

int bi_cd(int argc, char** argv);
int bi_exit(int argc, char** argv);

#endif