#ifndef __UABI_WAIT_H__
#define __UABI_WAIT_H__

/*
 * Option bits for wait4/waitid. These values are fixed by the Linux syscall
 * ABI: musl compiles them into user binaries, so they must not change.
 */

/* wait4 options */
#define WNOHANG         0x00000001  /* return 0 instead of blocking if no child is ready */
#define WUNTRACED       0x00000002  /* also report stopped children */
#define WCONTINUED      0x00000008  /* also report children continued by SIGCONT */

/* waitid options (WSTOPPED shares WUNTRACED's bit) */
#define WSTOPPED        0x00000002
#define WEXITED         0x00000004
#define WNOWAIT         0x01000000  /* report the child but leave it waitable */

/* Linux-specific modifiers, accepted by both */
#define __WNOTHREAD     0x20000000  /* don't wait on children of other threads in the group */
#define __WALL          0x40000000  /* wait on all children, regardless of type */
#define __WCLONE        0x80000000  /* wait only on "clone" children */

/* waitid idtype_t */
#define P_ALL           0
#define P_PID           1
#define P_PGID          2
#define P_PIDFD         3

#endif
