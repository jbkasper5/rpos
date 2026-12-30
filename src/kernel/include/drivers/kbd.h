#ifndef __KBD_H__
#define __KBD_H__

#include "vfs/pipe.h"
#include "mem/kmalloc.h"
#include "vfs/filesystem.h"
#include "proc/process.h"

struct file_s;

void handle_keyboard_event(char c);
void keyboard_init();

#endif