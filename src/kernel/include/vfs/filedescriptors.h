#ifndef __FILE_DESCRIPTORS_H__
#define __FILE_DESCRIPTORS_H__

#include <stdint.h>
#include "vfs/filesystem.h"
#include "uabi/rpos/fds.h"
#include "vfs/pipe.h"
#include "mem/kmalloc.h"
#include "drivers/gpio.h"
#include "drivers/peripherals/bsc.h"
#include "uabi/rpos/ioctls.h"
#include "uabi/rpos/errno.h"
#include "uabi/rpos/fb.h"

int pipe_write(struct file_s* file, const char* buf, u64 count);
int pipe_read(struct file_s* file, char* buf, u64 count);
int pipe_open(struct file_s* file);
int pipe_close(struct file_s* file);

int i2c_open(file_t* fd);
int i2c_read(file_t* fd, char* buf, u64 count);
int i2c_write(file_t* fd, const char* buf, u64 count);
int i2c_ioctl(file_t* fd, u32 cmd, u64 arg);

int keyboard_open(struct file_s* file);
int keyboard_close(struct file_s* file);

int uart_write(struct file_s* file, const char* buf, u64 count);
int uart_read(struct file_s* file, char* buf, u64 count);
int uart_ioctl(file_t* fd, u32 cmd, u64 arg);

int disk_open(struct file_s* file);
int disk_write(struct file_s* file, const char* buf, u64 count);
int disk_read(struct file_s* file, char* buf, u64 count);
int disk_ioctl(file_t* fd, u32 cmd, u64 arg);
int disk_close(struct file_s* file);


static const fileops_t stdout_ops = {
    .write = uart_write,
    .read  = uart_read,
    .close = NULL,
    .ioctl = uart_ioctl,
};

static const fileops_t pipe_ops = {
    .write = pipe_write,
    .read  = pipe_read,
    .open  = pipe_open,
    .ioctl = NULL,
    .close = pipe_close,
};

static const fileops_t keyboard_ops = {
    .open  = keyboard_open,        /* this is what does the extra work */
    .read  = pipe_read,       /* generic pipe drainage */
    .write = NULL,            /* keyboards don't accept writes from userspace */
    .close = keyboard_close,
    .ioctl = NULL,
};

static const fileops_t i2c_ops = {
    .open  = i2c_open,
    .read  = i2c_read,
    .write = i2c_write,
    .close = NULL,
    .ioctl = i2c_ioctl,
};

static const fileops_t disk_ops = {
    .write = disk_write,
    .read  = disk_read,
    .open  = disk_open,
    .ioctl = disk_ioctl,
    .close = disk_close,
};

static const file_t stdio_file = {
    .file_ops     = &stdout_ops,
    .flags        = 0,
    .inode        = NULL,
    .pos          = 0,
    .private_data = NULL,
    .refcount     = 1,
};

static const file_t pipe_file = {
    .file_ops     = &pipe_ops,
    .flags        = 0,
    .inode        = NULL,
    .pos          = 0,
    .private_data = NULL,
    .refcount     = 1,
};

static const file_t keyboard_file = {
    .file_ops     = &keyboard_ops,
    .flags        = 0,
    .inode        = NULL,
    .pos          = 0,
    .private_data = NULL,
    .refcount     = 1,
};

static const file_t i2c_file = {
    .file_ops     = &i2c_ops,
    .flags        = 0,
    .inode        = NULL,
    .pos          = 0,
    .private_data = NULL,
    .refcount     = 1,
};

#endif