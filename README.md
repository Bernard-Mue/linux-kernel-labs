# Linux Kernel Development Labs (Sessions 1 & 2)

Hands-on Linux kernel modules and userspace labs covering kernel foundations,
build model, process descriptors, process states, `current`, COW, `clone()`,
kernel threads, termination, zombies, and reparenting.

## Structure

- `session1/` — Kernel foundations, build model, constrained GNU C, `/proc` kstats
  - `hello_kernel/` — minimal safe module (`printk`, `static inline`, `likely/unlikely`, `atomic_t`)
  - `kstats/` — read-only `/proc/kstats` (kernel release, pointer width, endianness, `atomic64_t` reads)
- `session2/` — Process management (Chapter 3)
  - `proc_inspect/` — read-only `/proc/proc_inspect` (`current`, `thread_info` alignment, `task_struct`, RCU `for_each_process`)
  - `kthread_lab/` — kernel thread via `kthread_run`, `kthread_should_stop`, `mm == NULL`, heartbeats
  - `clone_demo/` — userspace raw `clone(CLONE_VM | SIGCHLD)` demonstration
  - `clone_state_dump/` — read-only `/proc/clone_state_dump` (`PF_*` flags, children list via RCU)

## Build

```bash
make