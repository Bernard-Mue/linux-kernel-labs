# The openat() path: Python → glibc → ext4, traced with ftrace

## 1. TL;DR

On x86_64 Linux (`7.0.0-48-generic`, `/dev/sda2` ext4 `rw,relatime`), one Python call `open("/home/lein/probe.txt", "w")` crosses from ring 3 to ring 0 via `openat` (`__NR_openat`). `strace` catches 35 `openat` calls during Python startup and isolates the ground-truth syscall:

    openat(AT_FDCWD, "/home/lein/probe.txt", O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0666) = 3

Restricting `ftrace` `function_graph` to the probe PID yields the exact 1,816-line kernel subtree rooted at `do_sys_openat2`: pathname copied via `getname_flags()`, fd reserved under a raw spinlock in `alloc_fd()`, `struct file` allocated from the `filp` slab with cgroup-v2 memcg accounting (`alloc_empty_file()` → `kmem_cache_alloc_noprof()`), path resolved by `link_path_walk()` and `lookup_open.isra.0()`, opened through `vfs_open()` → `do_dentry_open()` → `ext4_file_open()`, and installed by `fd_install()` before returning fd `3` in `rax`.

## 2. Ring-0 crossing diagram

```text
User Space (Ring 3)                               Kernel Space (Ring 0)
───────────────────                               ─────────────────────
Python: open("/home/lein/probe.txt", "w")
  └─► glibc: openat(AT_FDCWD, path, O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0666)
        └─► syscall instruction (__NR_openat = 257)
              │  CPU loads RIP from MSR_LSTAR
              ▼
                    entry_SYSCALL_64 (arch/x86/entry/entry_64.S)
                      ├─► do_syscall_64()
                      └─► sys_call_table[__NR_openat] → __x64_sys_openat
                            └─► do_sys_openat2()
                                  ├─► getname_flags()              [copy_from_user path]
                                  ├─► get_unused_fd_flags()
                                  │     └─► alloc_fd()             [_raw_spin_lock + find_next_fd]
                                  ├─► do_file_open()
                                  │     └─► path_openat()
                                  │           ├─► alloc_empty_file()
                                  │           │     └─► kmem_cache_alloc_noprof() → memcg charging
                                  │           ├─► link_path_walk()
                                  │           ├─► lookup_open.isra.0()
                                  │           └─► vfs_open() → do_dentry_open()
                                  │                             └─► ext4_file_open()
                                  └─► fd_install()                 [struct file* → current->files]
              ▲
              │  sysretq (rax = 3)
  ◄───────────┘
Python receives fd 3
