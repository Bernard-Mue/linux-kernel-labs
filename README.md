# Linux Kernel Development Labs (Sessions 1–4)

Hands-on Linux kernel modules and userspace labs covering kernel foundations,
build model, process management, CFS scheduling, system call ABI, and kernel
data structures (`list_head`, `kfifo`, `idr`, rbtree).

## Structure

- `session1/` — Kernel foundations, build model, constrained GNU C, `/proc` kstats
  - `hello_kernel/` — minimal module (`printk`, `static inline`, `likely/unlikely`, `atomic_t`)
  - `kstats/` — read-only `/proc/kstats` (release, pointer width, endianness, `atomic64_t`)
- `session2/` — Process management (Chapter 3)
  - `proc_inspect/` — `/proc/proc_inspect` (`current`, `thread_info`, RCU `for_each_process`)
  - `kthread_lab/` — kernel thread (`kthread_run`, `kthread_should_stop`, `mm == NULL`)
  - `clone_demo/` — userspace raw `clone(CLONE_VM | SIGCHLD)`
  - `clone_state_dump/` — `/proc/clone_state_dump` (`PF_*` flags, children via RCU)
- `session3/` — Process scheduling (CFS, Chapter 4)
  - `sched_inspect/` — `/proc/sched_inspect` (policy, nice, `se.load.weight`, `se.vruntime`, `cpus_allowed`)
  - `cfs_ratio/` — pinned `kthread_create_on_cpu()` workers proving nice 0 vs nice 5 ≈ 3:1 CFS ratio
  - `waitlab/` — race-free wait queue + `TASK_INTERRUPTIBLE` wakeup
  - `sched_demo/` — userspace affinity, `SCHED_FIFO`, `nice()`, `sched_yield()`
- `session4/` — Syscalls & kernel data structures (Chapters 5–6)
  - `list_lab/` — embedded `list_head` + `container_of` + safe removal
  - `kfifo_idr_lab/` — `kfifo` FIFO + `idr` UID→pointer map
  - `rbtree_lab/` — custom rbtree comparison walk + `rb_insert_color`/`rb_erase`
  - `safe_copy_lab/` — `/proc/safe_copy_lab` using `copy_from_user`
  - `syscall_abi_demo/` — raw `syscall()`, `errno`, `ENOSYS`

## Build

```bash
make