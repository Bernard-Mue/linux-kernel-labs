# The openat() path: Python → glibc → ext4, traced with ftrace

## 1. TL;DR

On x86_64 Linux (`7.0.0-56-generic`, `/dev/sda2` ext4 `rw,relatime`), one Python call `open("/home/lein/probe.txt", "w")` crosses from ring 3 to ring 0 via `openat` (`__NR_openat`). `strace` catches 35 `openat` calls during Python startup and isolates the ground-truth syscall:

    openat(AT_FDCWD, "/home/lein/probe.txt", O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0666) = 3

Restricting `ftrace` `function_graph` to the probe PID yields the exact 1,816-line kernel subtree rooted at `do_sys_openat2` (`594.463 us` end-to-end): pathname copied via `getname_flags()` (`+14.193 us`), fd reserved under a raw spinlock in `alloc_fd()` (`7.352 us`), `struct file` allocated from the `filp` slab with cgroup-v2 memcg accounting (`alloc_empty_file()` → `kmem_cache_alloc_noprof()`), path resolved by `link_path_walk()` (`19.387 us`) and `lookup_open.isra.0()`, opened through `vfs_open()` (`25.520 us`) → `do_dentry_open()` (`20.456 us`) → `ext4_file_open()` (`4.193 us`), and installed by `fd_install()` (`0.642 us`) before returning fd `3` in `rax`.

## 2. Ring-0 crossing diagram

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

## 3. Environment and method

- Kernel: `Linux lein-ThinkPad-X250 7.0.0-56-generic #56-Ubuntu SMP PREEMPT_DYNAMIC Mon Dec 7 15:38:14 UTC 2026 x86_64 GNU/Linux`
- Filesystem: `findmnt -T "$HOME"` → `/dev/sda2 ext4 rw,relatime` (on `tmpfs` you would see `shmem_file_open`, not `ext4_file_open`)

Commands:

    # Part A — userland ground truth
    cd ~/Projects/linux-kernel-labs/session8/open_trace
    strace -f -e trace=openat -o openat.strace \
        python3 probe_open.py "$HOME/probe.txt"
    grep -c 'openat(' openat.strace
    grep -F "$HOME/probe.txt" openat.strace

    # Part B — kernel function_graph restricted to probe PID
    sudo bash -c '
    cd /sys/kernel/tracing
    echo 0 > tracing_on
    echo nop > current_tracer
    echo > set_graph_function
    echo > set_ftrace_pid
    echo > trace

    echo function_graph > current_tracer
    echo do_sys_openat2 > set_graph_function
    [ -e options/funcgraph-irqs ] && echo 0 > options/funcgraph-irqs

    python3 /home/lein/Projects/linux-kernel-labs/session8/open_trace/probe_open.py /home/lein/probe.txt 2.0 &
    PY_PID=$!
    sleep 1.0
    echo "$PY_PID" > set_ftrace_pid
    echo 1 > tracing_on
    wait "$PY_PID"
    echo 0 > tracing_on

    cat trace > /home/lein/Projects/linux-kernel-labs/session8/open_trace/function_graph.txt
    '

Why `ftrace function_graph` instead of `bpftrace` or `perf`: `function_graph` yields the entire call subtree with per-function durations for free, whereas a kprobe/bpftrace approach would require manually enumerating every function in the open chain.

## 4. Evidence — raw output (trimmed)

Userland (`openat.strace.excerpt`):

    Total openat calls: 35
    64624 openat(AT_FDCWD, "/home/lein/probe.txt", O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0666) = 3

Kernel (`function_graph.trimmed.txt`, 1,816 lines total):

    21) + 14.193 us   |    } /* getname_flags */
    22)               |    get_unused_fd_flags() {
    23)               |      alloc_fd() {
    24)   0.892 us    |        _raw_spin_lock();
    25)   1.198 us    |        find_next_fd();
    26)   0.486 us    |        _raw_spin_unlock();
    27)   5.663 us    |      }
    28)   7.352 us    |    }
    29)               |    do_file_open() {
    30)               |      path_openat() {
    31)               |        alloc_empty_file() {
    32)               |          kmem_cache_alloc_noprof() {
    33)               |            __memcg_slab_post_alloc_hook() {
    34)               |              obj_cgroup_charge_account() {
    35)               |                obj_cgroup_charge_pages() {
    36)   0.487 us    |                  __rcu_read_lock();
    37)   0.481 us    |                  __rcu_read_lock();
    38)   0.517 us    |                  __rcu_read_unlock();
    39)   0.511 us    |                  __rcu_read_unlock();
    40)               |                  try_charge_memcg() {
    41)               |                    page_counter_try_charge() {
    42)   0.547 us    |                      propagate_protected_usage();
    ...
    48) + 10.669 us   |                    }
    49)               |                    refill_stock() {
    50)               |                      drain_stock() {
    51)               |                        page_counter_uncharge() {
    ...
                    |        link_path_walk() {
                    |          lookup_open.isra.0() {
                    |            vfs_open() {
                    |              do_dentry_open() {
                    |                ext4_file_open() {
                    |                }
                    |              }
                    |            }
                    |          }
                    |        }
                    |      }
                    |    }
    0)    0.642 us    |    fd_install();

Measured timings: `do_sys_openat2` end-to-end `594.463 us` (ftrace flags `!` for exceeding threshold); longest child `link_path_walk` `19.387 us`; `vfs_open` `25.520 us`; `do_dentry_open` `20.456 us`; `ext4_file_open` `4.193 us`; `fd_install` `0.642 us`.

Caveat: `function_graph` adds instrumentation overhead on every traced function entry/exit, so treat absolute durations as inflated; relative proportions and call order are the signal.

## 5. Explanation — the 14 stations

| # | Function | Source file | What it does | Repo lab |
|---|---|---|---|---|
| 1 | `entry_SYSCALL_64` / `__x64_sys_openat` | `arch/x86/entry/entry_64.S`, `fs/open.c` | CPU switches ring 3 → ring 0 via `MSR_LSTAR`, saves registers, dispatches `sys_call_table[__NR_openat]`. | `session4/syscall_abi_demo`, `session5/ctx_inspect` |
| 2 | `do_sys_openat2` | `fs/open.c` | Common implementation for `open`/`openat`/`openat2`; builds flags, copies name, allocates fd, opens file, installs fd. | `session4/syscall_abi_demo`, `session8/open_trace` |
| 3 | `getname_flags` | `fs/namei.c` | Copies user pathname pointer into kernel `struct filename` (`copy_from_user`; measured `+14.193 us`). | `session4/safe_copy_lab`, `session8/open_trace` |
| 4 | `get_unused_fd_flags` | `fs/file.c` | Reserves lowest free fd before path resolution. | `session2/proc_inspect`, `session8/open_trace` |
| 5 | `alloc_fd` | `fs/file.c` | Takes `files->file_lock` (`_raw_spin_lock` 0.892 us), scans bitmap with `find_next_fd()` (1.198 us), unlocks (0.486 us). | `session6/spinlock_lab`, `session8/open_trace` |
| 6 | `do_file_open` | `fs/namei.c` | Path-open wrapper (replaces former `do_filp_open` on 7.0); delegates to `path_openat()`. | `session8/vfs_inspect`, `session8/open_trace` |
| 7 | `path_openat` | `fs/namei.c` | Initializes `nameidata`, runs resolution, opens final dentry. | `session8/vfs_walk`, `session8/vfs_inspect` |
| 8 | `alloc_empty_file` | `fs/file_table.c` | Allocates `struct file` from `filp` slab cache. | `session7/slab_lab`, `session7/gfp_lab` |
| 9 | `kmem_cache_alloc_noprof` → memcg hooks | `mm/slub.c`, `mm/memcontrol.c` | Slab allocation + cgroup-v2 memory accounting (`obj_cgroup_charge_pages`, `try_charge_memcg`, `refill_stock`). | `session7/slab_lab`, `session7/gfp_lab` |
| 10 | `link_path_walk` | `fs/namei.c` | Walks path components (`home` → `lein` → `probe.txt`), handling `.`/`..`, symlinks, mounts, permissions. | `session8/vfs_walk`, `session8/vfs_dump` |
| 11 | `lookup_open.isra.0` | `fs/namei.c` | Final component lookup/creation (`O_CREAT`); compiler `.isra.0` clone of `lookup_open()`. | `session8/vfs_inspect`, `session8/vfs_walk` |
| 12 | `vfs_open` → `do_dentry_open` | `fs/open.c` | Checks permissions, binds `file->f_op`, invokes filesystem `->open`. | `session8/char_lab`, `session8/vfs_inspect` |
| 13 | `ext4_file_open` | `fs/ext4/file.c` | ext4 `file_operations->open`; proves ext4 layer reached without reading data. | `session8/vfs_inspect`, `session9/page_cache_lab` |
| 14 | `fd_install` | `fs/file.c` | Installs `struct file *` into `current->files` at reserved fd (`0.642 us`); syscall returns fd in `rax`. | `session2/clone_state_dump`, `session4/syscall_abi_demo`, `session8/open_trace` |

## 6. Verified vs. read

| Topic | What Love’s LKD / classic docs say | What I measured on `7.0.0-56-generic` |
|---|---|---|
| Syscall entry | `system_call` / `sys_open` | x86_64 enters via `entry_SYSCALL_64` (`MSR_LSTAR`) → `__x64_sys_openat` → `do_sys_openat2` |
| VFS wrapper name | `do_filp_open()` | 7.0 trace shows `do_file_open()` calling `path_openat()` directly; `do_filp_open` is gone/inlined |
| `struct file` allocation | `get_empty_filp()` | Actual call: `alloc_empty_file()` → `kmem_cache_alloc_noprof()` + cgroup-v2 memcg charging (`obj_cgroup_charge_pages`, `try_charge_memcg`, `refill_stock`) |
| fd reservation order | Often blurred with `do_sys_open` | Measured before path resolution: `get_unused_fd_flags()` → `alloc_fd()` (`_raw_spin_lock`, `find_next_fd`, `_raw_spin_unlock`) |
| Compiler artifacts | Not discussed | `lookup_open` appears as `lookup_open.isra.0()` (ISRA clone) |
| ftrace irq option | Notes often write `nofuncgraph-irq` | `echo nofuncgraph-irq > trace_options` returned `EINVAL` (singular spelling rejected); `echo 0 > options/funcgraph-irqs` succeeded |
| `open()` vs page cache | `open()` does not read file data | Confirmed: chain stops at `ext4_file_open`; page cache is exercised later on `read()`/`write()`/`mmap()` fault |

## 7. Links and what’s next

- **Repository:** `https://github.com/Bernard-Mue/linux-kernel-labs`
- **Trace lab:** `session8/open_trace/` (`probe_open.py`, `trace_open.sh`, trimmed evidence)
- **Related labs:** `session9/` (VMA inspect, mmap/COW, page cache) and `session10/` (modules, params, exports, device model)

Building kernel labs proves you can build; a traced, verifiable explanation proves judgment. Next: Session 9 traces the `read()` path into the page cache — the territory `open()` never touches.
