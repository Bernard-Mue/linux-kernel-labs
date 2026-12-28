# Session 5 — Interrupts and Bottom Halves

Hands-on labs covering interrupt context, top/bottom halves, tasklets, and
workqueues.

## Labs

- `ctx_inspect/` — Read-only `/proc/ctx_inspect`: exposes execution context flags
  (`in_interrupt()`, `in_hardirq()`, `in_softirq()`, `in_atomic()`,
  `preempt_count()`, `irqs_disabled()`) for the task reading the file.
- `bh_lab/` — Schedules a tasklet (softirq context) and a workqueue (process
  context) from a safe kthread trigger. Logs `in_interrupt`/`in_hardirq`/
  `in_softirq`/`in_atomic`/`preempt_count` from both handlers and calls
  `msleep(50)` inside the workqueue handler to prove process context.

## Build

```bash
make -C session5/ctx_inspect
make -C session5/bh_lab