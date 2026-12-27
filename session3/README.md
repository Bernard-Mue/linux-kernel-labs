# Session 3 — Process Scheduling (CFS)

Hands-on labs demonstrating Linux's Completely Fair Scheduler (CFS), nice weights,
virtual runtime (`vruntime`), wait queues, and scheduler syscalls.

## Labs

- `sched_inspect/` — Read-only `/proc/sched_inspect`: exposes `current` policy,
  static_prio/nice, `se.load.weight`, `se.vruntime`, `se.sum_exec_runtime`,
  `se.exec_start`, and `cpus_allowed` bitmask.
- `cfs_ratio/` — Two `kthread_create_on_cpu()` workers bound to the same CPU
  with nice 0 vs nice 5; proves CFS geometric weight ratio (~3:1 runtime share,
  weights `1048576 : 343040`).
- `waitlab/` — Race-free wait queue using `prepare_to_wait()` / `schedule()` /
  `finish_wait()` in `TASK_INTERRUPTIBLE`; a waker kthread wakes `/proc/waitlab`
  after ~2 seconds; handles `signal_pending()`.
- `sched_demo/` — Userspace demo of `sched_getscheduler()`, `sched_getaffinity()`,
  `sched_setaffinity()` (hard affinity), `sched_setscheduler(SCHED_FIFO)` (needs
  root/`CAP_SYS_NICE`), `nice(5)`, and `sched_yield()`.

## Build

```bash
make -C session3/sched_inspect
make -C session3/cfs_ratio
make -C session3/waitlab
make -C session3/sched_demo