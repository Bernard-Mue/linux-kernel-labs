# open_trace — Python open() traced from syscall ABI to ext4 VFS

## Why this artifact exists

Session 4 ends at the syscall ABI: registers, syscall number, return value.
Session 8 starts at the VFS: struct path, dentry, inode, struct file,
file_operations, address_space.

Nothing in the repo traced one syscall across that boundary. This does:
one Python open() is followed from strace in userland to
ext4_file_open() in the kernel on the lab kernel (7.0.0-48-generic, ext4).

## Files

- probe_open.py — performs exactly one open(path, "w")
- trace_open.sh — runs strace + ftrace function_graph
- openat.strace — generated userland ground truth (ignored by git)
- function_graph.txt — generated kernel call subtree (ignored by git)
- README.md — this file

## Part A — userland ground truth (strace)

    cd session8/open_trace
    strace -f -e trace=openat -o openat.strace \
        python3 probe_open.py "$HOME/probe.txt"
    grep -c 'openat(' openat.strace
    grep -F "$HOME/probe.txt" openat.strace

Measured on the lab machine:

    findmnt -T "$HOME"  ->  /dev/sda2 ext4 rw,relatime
    Total openat calls: 35   (Python stdlib imports)
    Target line:
    64624 openat(AT_FDCWD, "/home/lein/probe.txt",
                 O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0666) = 3

Meaning of the ground-truth line:
- openat          — real x86_64 syscall wrapper (__x64_sys_openat -> do_sys_openat2)
- AT_FDCWD        — relative to current working directory
- pathname        — user pointer copied by getname_flags()
- flags           — O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC bitmask
- 0666            — creation mode masked by umask
- = 3             — returned fd in rax (0,1,2 are stdin/stdout/stderr)

## Part B — kernel trace (ftrace function_graph)

    sudo bash trace_open.sh "$HOME/probe.txt"

The script sets:
- current_tracer = function_graph
- set_graph_function = do_sys_openat2
- set_ftrace_pid = the probe Python PID (so Python startup imports are excluded)
- options/funcgraph-irqs = 0

Result: function_graph.txt (1816 lines) with measured durations.

Measured chain (7.0.0-48-generic):

    do_sys_openat2() {
      ...
      getname_flags() ... + 14.193 us      copy pathname from user memory
      get_unused_fd_flags() {
        alloc_fd() {
          _raw_spin_lock();                0.892 us
          find_next_fd();                  1.198 us
          _raw_spin_unlock();              0.486 us
        }
      }
      do_file_open() {                     (was do_filp_open before 6.17/7.0)
        path_openat() {
          alloc_empty_file() {
            kmem_cache_alloc_noprof() {    struct file from "filp" slab
              __memcg_slab_post_alloc_hook() {
                obj_cgroup_charge_account() {
                  obj_cgroup_charge_pages() {
                    __rcu_read_lock();     0.487 us
                    __rcu_read_unlock();   0.511 us
                    try_charge_memcg() {
                      propagate_protected_usage();  0.5 us each
                    }
                    refill_stock() { drain_stock() { page_counter_uncharge() ... } }
                  }
                }
              }
            }
          }
          link_path_walk() {
            lookup_open.isra.0() {
              vfs_open() {
                do_dentry_open() {
                  ext4_file_open() {
                  }
                }
              }
            }
          }
        }
      }
      fd_install();                        0.642 us
    }

Note: on 7.0 the old do_filp_open() is do_file_open(); lookup_open is
cloned by the compiler as lookup_open.isra.0().

## Function key (what every string performs)

- do_sys_openat2 — common implementation of open/openat/openat2; builds
  open_flags, copies filename, allocates fd, resolves path, installs file.
- getname_flags — copies the user pathname into kernel memory
  (copy_from_user boundary); +14.193 us here.
- get_unused_fd_flags — reserve the lowest free fd number.
- alloc_fd — fd allocator; takes files->file_lock (raw spinlock) and calls
  find_next_fd() (bitmap scan for free fd).
- _raw_spin_lock/unlock — protects the fd table bitmap.
- do_file_open — wrapper around path_openat() (former do_filp_open).
- path_openat — namei entry: initializes nameidata, resolves path, handles
  final component, opens it.
- alloc_empty_file — allocates struct file from the filp kmem_cache.
- kmem_cache_alloc_noprof — slab allocator (no profiling variant).
- __memcg_slab_post_alloc_hook / obj_cgroup_charge_account /
  obj_cgroup_charge_pages / try_charge_memcg / propagate_protected_usage /
  refill_stock / drain_stock / page_counter_uncharge — cgroup v2 memory
  accounting for the newly allocated struct file slab object.
- __rcu_read_lock / __rcu_read_unlock — protect memcg pointer traversal.
- link_path_walk — walks path components; handles ., .., symlinks, mounts,
  permissions.
- lookup_open.isra.0 — final component lookup / creation helper (compiler
  clone of lookup_open).
- vfs_open — generic open of resolved path.
- do_dentry_open — initializes struct file, checks permissions, calls
  f_op->open.
- ext4_file_open — ext4 file_operations->open (proof filesystem layer hit).
- fd_install — installs struct file * into current->files at allocated fd.

## How this closes Session 4 -> Session 8

Session 4 (ABI)               -> Session 8 (VFS)
- openat syscall number/args  -> __x64_sys_openat / do_sys_openat2
- user pointer copy           -> getname_flags()
- return value in rax         -> fd_install() + return fd
- errno negative return       -> error path skips fd_install()
- struct path/dentry/inode    -> path_openat / link_path_walk / lookup
- struct file & f_op          -> alloc_empty_file / do_dentry_open / ext4_file_open
- fd table                    -> alloc_fd / fd_install

## Caveats

- Use ext4 ($HOME), not tmpfs; on tmpfs ext4_file_open would be shmem_file_open.
- open() does not read data; page cache is exercised on read/write/mmap fault (Session 9).
- ftrace option is options/funcgraph-irqs (not nofuncgraph-irq).
- Static/inlined helpers may show as .isra.0 clones or be absent.

## Published write-up (Public Gist)

- Full traced report: https://gist.github.com/Bernard-Mue/ca01a1e585d95a9301a19b45eabef8c3
- Trimmed evidence committed in this folder: `openat.strace.excerpt`, `function_graph.trimmed.txt`
