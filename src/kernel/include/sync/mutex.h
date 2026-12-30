#ifndef __MUTEX_H__
#define __MUTEX_H__

#include "spinlock.h"
#include "utils/datastructures.h"
#include "sync/atomic.h"
#include "sync/wait.h"
#include "sync/mutex_types.h"
#include "sync/spinlock.h"
#include "mem/kmalloc.h"
#include "arch/scheduler.h"

/*
#define __MUTEX_INITIALIZER(lockname) \
		{ .owner = ATOMIC_LONG_INIT(0) \
		, .wait_lock = __RAW_SPIN_LOCK_UNLOCKED(lockname.wait_lock) \
		, .wait_list = LIST_HEAD_INIT(lockname.wait_list) \
		__DEBUG_MUTEX_INITIALIZER(lockname) \
		__DEP_MAP_MUTEX_INITIALIZER(lockname) }

#define DEFINE_MUTEX(mutexname) \
	struct mutex mutexname = __MUTEX_INITIALIZER(mutexname)
*/

#define MUTEX_UNLOCKED 		0

mutex_t* mutex_init();
void mutex_acquire(mutex_t* mutex);
void mutex_release(mutex_t* mutex);

#endif