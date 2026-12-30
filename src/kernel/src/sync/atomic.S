/*
    x0 - address to perform the atomic swap on
    x1 - the value to attempt to store in the address
*/

// BUG: Need to switch to 32 bit
.globl atomic_swap
atomic_swap:
1:  ldaxr   x2, [x0]        // load-acquire-exclusive: read *ptr, tag the address
    stlxr   w3, x1, [x0]    // store-release-exclusive: try to write w1
    cbnz    w3, 1b          // w3 nonzero = monitor lost (race) -> retry
    mov     x0, x2          // return old value
    ret

.section .text

// u32 atomic_increment(void* address, u32 increment)
.globl atomic_increment
atomic_increment:
1:  ldaxr   w2, [x0]        // w2 = old value, tag the address exclusive
    add     w4, w2, w1      // w4 = old + increment
    stlxr   w3, w4, [x0]    // try to store the new value; w3 = 0 on success
    cbnz    w3, 1b          // lost the monitor -> retry
    mov     w0, w2          // return old value (same as ldaddal)
    ret
