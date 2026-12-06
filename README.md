# rpos

A small operating system for the **Raspberry Pi 4 Model B** (Broadcom BCM2711,
quad-core Cortex-A72, ARMv8-A / AArch64), written from scratch in C and AArch64
assembly. The kernel has no external code and no libc; user programs are
ordinary C linked against **musl libc** and talk to the kernel through a
Linux AArch64-compatible syscall layer. It boots on real hardware and under
QEMU.

It began as a hardware-bring-up exercise and has grown into a real kernel: a
higher-half virtual-memory system, physical and object allocators, processes
with ELF loading, `fork`/`exec`, an ext4 filesystem, a small shell, and a
driver stack for the Pi's peripherals. It's a learning project and actively
developed — some paths (SMP, process reaping/teardown, the process-lifecycle
refactor) are still in progress.

## What it does

**Boot & CPU bring-up**
- `armstub` + boot assembly bring the cores up, drop from EL3 to EL1, set up the
  stack and BSS, install exception vectors, and enable the MMU.
- **Higher-half kernel** — the kernel runs at a high virtual base
  (`0xFFFF800000000000`) via `TTBR1`, with per-process user space in `TTBR0`.

**Memory management** (`src/kernel/src/memory`)
- **Buddy page allocator** over a page-frame array describing physical RAM
  (split/coalesce, order-based free lists, a reserved boot prefix).
- **Slab allocator** (`kmalloc`/`kfree`) layered on the buddy for small objects,
  with per-size caches; large requests fall through to the page allocator.
- **4-level AArch64 virtual memory** — `map`/`map_pages`/`map_blocks` build page
  tables; cacheable RAM and page tables; address-space **clone with
  copy-on-write**, **teardown/reap**, and page **refcounting**.
- **VMAs and demand paging** — user regions (stack, heap, segments) are tracked
  as VMAs and backed lazily on fault; `brk` and basic `mmap` grow the heap.
- A **memory profiler** that reads the page-frame array to visualize usage.

**Processes & scheduling** (`src/kernel/src/system`)
- Process control blocks, a preemptive round-robin run-queue scheduler with
  idle/progenitor bootstrap, and trap-frame save/restore.
- `fork` (copy-on-write) and `execve`; exec builds a **SysV initial stack**
  (`argc`, `argv`, `envp`, auxv) so musl's startup code runs unmodified.
- **ELF loader** that maps program segments and the user stack for on-disk
  binaries.

**Linux AArch64 syscall layer** (`src/kernel/src/system/syscalls.c`)
- Syscalls use the Linux AArch64 numbers and calling convention, so a static
  musl binary runs without changes: `read`/`write`/`writev`, `openat`,
  `getdents64`, `ioctl`, `brk`/`mmap`, `clone` (as fork), `execve`, `exit`/
  `exit_group`, `chdir`/`getcwd`, `getpid`/`getppid`, `nanosleep`,
  `clock_gettime`, `pipe2`, and a few rpos-specific extras.

**Synchronization** (`src/kernel/src/synchronization`)
- Spinlocks, mutexes, wait queues, and LL/SC atomics (`ldaxr`/`stlxr`) on
  cacheable memory.

**Drivers & I/O** (`src/kernel/src/io`, `drivers`, `mailbox`)
- mini-UART with a `kprintf` (ANSI-aware), GPIO, framebuffer/LCD via the VideoCore
  mailbox, GIC interrupt controller, the system timer, a keyboard driver, and I²C.

**Storage & filesystem** (`src/kernel/src/emmc`, `filesystem`, `filedescriptors`)
- An eMMC/SD-card driver and an ext4 filesystem driver (inode lookup, path
  resolution, directory enumeration).
- File descriptors with per-type operations: on-disk files, the UART console,
  pipes, the keyboard, and I²C devices.

**Utilities** (`src/kernel/src/utils`)
- Reusable intrusive data structures (linked lists, priority queues, tries),
  string/assembly helpers, and linker-symbol accessors.

## Userspace

User programs live in `src/user/src/<program>/` and are built as static,
non-PIE AArch64 ELF binaries, then copied into `/bin` on the SD card's ext4
partition, where the kernel loads them with `execve`.

- **`jsh`** — the first process the kernel starts: a small shell that reads a
  line from the serial console, splits it into `argv`, then `fork`s and `exec`s
  `/bin/<command>`.
- **`ls`**, **`pwd`**, **`cd`** — early commands, still being filled in.

Two build flavors share the same sources: **musl** (the default; real libc and
crt startup) and **freestanding** (`FLAVOR=freestanding`; rpos's own
`start.S`/`syscall.S` and a minimal `printf`, from before musl support).

## Testing

`tests/` is a **host test harness**: it compiles the kernel's memory allocators
(buddy + slab) *unmodified* on the host against a simulated-RAM environment and
runs a fast unit / stress / invariant / adversarial suite (`make test`) — no
hardware round-trip. It has crash isolation, a per-test watchdog, and a
`-DDEBUG` syntax gate. **CI** (`.github/workflows/memtests.yml`) runs it on every
pull request. See [`tests/README.md`](tests/README.md).

## Building & running

The kernel requires an AArch64 bare-metal toolchain (`aarch64-none-elf-gcc`,
`ld`, `objcopy`).

```sh
make local        # build prod/kernel8-pi4.img + prod/armstub.bin
make              # build, then copy the image to a mounted SD card and eject
make debug        # clean rebuild with DEBUG=1 (kprintf logging + symbols)
make asm          # disassemble the kernel to objdump.S
make clean
```

User programs require a musl cross toolchain (`aarch64-linux-musl-gcc`), plus
`e2fsprogs` (`debugfs`) to write them onto the ext4 partition.

```sh
cd src/user
make              # build every program in src/ into bin/ (musl)
make build        # build, then deploy bin/* into /bin on the SD card
make build FLAVOR=freestanding   # use the old bare-metal toolchain instead
make clean
```

Serial console over UART:

```sh
screen -L /dev/tty.usbserial-0001 115200
```

For on-hardware JTAG (OpenOCD + J-Link) and QEMU + GDB debugging, plus an AArch64
instruction/register quick-reference, see [`notes.md`](notes.md). GDB helper
scripts live in `debugging/`; `debugging/user.gdb` adds `usersym <prog>` and
`userunsym <prog>` to swap user-program symbol tables (all programs share link
addresses, so load one at a time).

## Layout

```
src/kernel/        the kernel
  src/{boot,memory,system,synchronization,io,drivers,mailbox,
       emmc,filesystem,filedescriptors,utils}/
  include/         headers, incl. types/ (shared type definitions)
                   and uabi/ (syscall numbers shared with user code)
  linker.ld        memory map (phys base, high-half, reserved regions)
src/user/          user programs
  src/<program>/   one directory per binary (jsh, ls, pwd, cd)
  Makefile         musl (default) / freestanding builds + SD deploy
src/armstub/       EL/boot stub for the Pi 4
tests/             host test harness for the memory allocators (+ CI)
debugging/         GDB scripts (page-table walks, user symbols, ...)
scripts/, uscripts/  SD mount/eject, OpenOCD/GDB helpers
notes.md           hardware bring-up + debugging + ARM reference notes
```
