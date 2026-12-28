# Session 6 — Kernel Synchronization

Hands-on labs covering race conditions, spinlocks, atomics, RCU, and observing
interrupt/softirq activity from userspace.

## Labs

- `spinlock_lab/` — Two kthreads each perform 200,000 increments of three shared
  counters: plain `racy_counter++` (loses updates), `spin_lock_irqsave()`
  protected counter (exact), and `atomic64_inc()` counter (exact). Exposes
  results via `/proc/spinlock_lab`.
- `rcu_lab/` — Writer kthread publishes new `struct rcu_demo *` every ~200 ms
  using `rcu_assign_pointer()` + `synchronize_rcu()` before freeing old;
  reader kthread reads consistent snapshots inside `rcu_read_lock()` /
  `rcu_dereference()` / `rcu_read_unlock()`.
- `irq_view/` — Userspace C tool that parses `/proc/interrupts` and
  `/proc/softirqs`, printing per-CPU interrupt/softirq lines and numeric totals.

## Build

```bash
make -C session6/spinlock_lab
make -C session6/rcu_lab
make -C session6/irq_view