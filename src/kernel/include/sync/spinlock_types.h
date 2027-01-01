#ifndef __SPINLOCK_TYPES_H__
#define __SPINLOCK_TYPES_H__

#include "macros.h"
#include "sync/atomic_types.h"

typedef struct raw_spinlock_s {
	atomic_long_t	lock;
} raw_spinlock_t;

#endif
