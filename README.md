# Linux Kernel Development Labs (Sessions 1–10)

Hands-on Linux kernel modules and userspace labs covering kernel foundations,
build model, process management, CFS scheduling, system call ABI, kernel data
structures, interrupts/bottom halves, synchronization, timekeeping/memory
management, and the Virtual Filesystem.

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
- `session5/` — Interrupts & bottom halves (Chapters 7–8)
  - `ctx_inspect/` — `/proc/ctx_inspect` (`in_interrupt()`, `in_hardirq()`, `in_softirq()`, `in_atomic()`, `preempt_count()`, `irqs_disabled()`)
  - `bh_lab/` — tasklet vs workqueue execution context demo (`msleep()` in process-context workqueue)
- `session6/` — Kernel synchronization (Chapters 9–10)
  - `spinlock_lab/` — racy `counter++` vs `spin_lock_irqsave()` vs `atomic64_inc()` (400000 expected)
  - `rcu_lab/` — RCU pointer swap with `rcu_assign_pointer()` + `synchronize_rcu()` + reader `rcu_read_lock()`
  - `irq_view/` — userspace `/proc/interrupts` & `/proc/softirqs` parser
- `session7/` — Timers & memory management (Chapters 11–12)
  - `timer_lab/` — `timer_setup()` + `mod_timer()` re-arm + `timer_delete_sync()` cleanup
  - `gfp_lab/` — `/proc/gfp_lab` (`GFP_KERNEL`, `GFP_ATOMIC`, `get_zeroed_page`, `schedule_timeout`)
  - `slab_lab/` — `/proc/slab_lab` custom `kmem_cache` alloc/free stats
  - `time_mem_lab/` — `/proc/time_mem_lab` combined `jiffies`, timer, `kzalloc`, `get_zeroed_page`, `sizeof(struct page)`
  - `sysinfo_view/` — userspace `/proc/uptime`, `/proc/meminfo`, `/proc/slabinfo`, `sysconf(_SC_CLK_TCK)`
- `session8/` — Virtual Filesystem (Chapters 13–14)
  - `vfs_inspect/` — `/proc/vfs_inspect` (`kern_path()`, dentry/inode/superblock fields, `path_put()`)
  - `char_lab/` — `/dev/char_lab` misc char device with custom `file_operations` (`open`/`read`/`write`/`release`/`llseek`)
  - `vfs_dump/` — userspace `stat()`/`statfs()` tool
  - `vfs_walk/` — writable `/proc/vfs_walk` dentry parent-chain walker
  - `open_trace/` — traced Python `openat`: strace + ftrace `function_graph` (`do_sys_openat2 -> do_file_open -> path_openat -> link_path_walk -> vfs_open -> ext4_file_open -> fd_install`)
    - write-up: https://gist.github.com/Bernard-Mue/ca01a1e585d95a9301a19b45eabef8c3

- `session9/` — Process address space & page cache (Chapters 15–16)
  - `vma_inspect/` — read-only `/proc/vma_inspect` (`mm_struct` fields, VMA iterator, `VM_*` flag decode, `mmap_read_lock()`)
  - `mmap_lab/` — userspace `mmap()` / `MAP_PRIVATE` COW / `mincore()` / anonymous pages
  - `pagecache_lab/` — cold vs warm page-cache reads, `drop_caches`, `fadvise(WILLNEED)`, `/proc/meminfo`
  - `page_cache_lab/` — kernel module `/proc/page_cache_lab` (`address_space`, `nrpages`, `find_get_page()`/`put_page()`)

- `session10/` — Devices, modules, debugging, portability & community (Chapters 17–20)
  - `hello_module/` — minimal module (`module_init`/`module_exit`, `MODULE_LICENSE`, `printk`)
  - `params_lab/` — `module_param` variants (bool/int/charp/string/array/named) + sysfs `/sys/module/params_lab/parameters/`
  - `export_lab/` — two modules: `provider` (`EXPORT_SYMBOL_GPL`) and `consumer` (cross-module call)
  - `device_model_lab/` — `kobject`/`sysfs` hierarchy, `kobj_attribute`, `sysfs_emit()`, `sysfs_create_group()`/`remove_group()`

## Build

```bash
make
