# Security & Safety Policy — Linux Kernel Labs

These modules are educational Linux kernel development labs for local learning.

## Rules
- Test only inside a VM or disposable test machine/container with snapshots.
- Never load experimental modules on production systems.
- Never leak kernel pointers to unprivileged users (`%px`/`%p`/`kallsyms`);
  these `/proc` modules expose only safe metadata (release, endianness, PID, comm, counters, state).
- `/proc` interfaces are read-only (`0444`) and use `seq_file` with bounded output.
- All kernel code runs in kernel space (no memory protection); bugs cause oops or panic.
  Review `dmesg` after every load/unload.
- Kernel modules use GNU C without libc; no floating point, tiny fixed stack (4–8 KB),
  and strict concurrency rules (`atomic64_t`, RCU, spinlocks).