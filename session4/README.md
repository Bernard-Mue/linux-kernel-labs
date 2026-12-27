# Session 4 — System Calls & Kernel Data Structures

Hands-on labs covering the Linux system call boundary, safe user-pointer copying,
and the kernel's core data structures (`list_head`, `kfifo`, `idr`, rbtree).

## Labs

- `list_lab/` — Read-only `/proc/list_lab`: embedded `struct list_head`,
  `container_of`/`list_entry` via `list_for_each_entry`, and safe self-removal
  with `list_for_each_entry_safe` + `list_del_init` + `kfree`.
- `kfifo_idr_lab/` — Read-only `/proc/kfifo_idr_lab`:
  - `kfifo_alloc(PAGE_SIZE, GFP_KERNEL)` enqueue, 3-arg `kfifo_out_peek`,
    FIFO `kfifo_out` dequeue order.
  - `idr` UID→pointer map using modern `idr_alloc()` (with legacy
    `idr_pre_get`/`idr_get_new` guarded for `< 4.15`), `idr_find`, and
    `idr_for_each_entry` cleanup.
- `rbtree_lab/` — Read-only `/proc/rbtree_lab`: custom comparison walk and
  insertion using `rb_link_node` + `rb_insert_color`, in-order traversal with
  `rb_first`/`rb_next`, and deletion with `rb_erase`.
- `safe_copy_lab/` — Writable `/proc/safe_copy_lab` (`0666`): uses
  `copy_from_user()` in `.proc_write` to safely copy user data into a kernel
  buffer and returns `-EFAULT` on bad user pointers.
- `syscall_abi_demo/` — Userspace demo: raw `syscall(__NR_getpid)`,
  negative kernel return → `-1` + `errno` (`EBADF`), and `ENOSYS` for an
  unassigned syscall number (`syscall(9999)`).

## Build

```bash
make -C session4/list_lab
make -C session4/kfifo_idr_lab
make -C session4/rbtree_lab
make -C session4/safe_copy_lab
make -C session4/syscall_abi_demo