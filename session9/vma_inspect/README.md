# vma_inspect — `/proc/vma_inspect`

Read-only `/proc` kernel module that dumps the current process's `mm_struct`
fields and its VMA list.

## What it does

`cat /proc/vma_inspect` runs `show()` against `current` (the `cat` process) and prints:

1. `mm_struct` summary: `comm`/`pid`/`tgid`, `mm_users`, `mm_count`,
   `map_count`, `pgd`, `start_code`/`end_code`, `start_data`/`end_data`,
   `start_brk`/`brk`, `start_stack`, `total_vm`.
2. VMA table: each VMA's `[vm_start, vm_end)`, decoded `vm_flags`, `vm_pgoff`,
   and `vm_file` basename (or `(anon)`).

Bounded to the first 64 VMAs. No raw kernel pointers are printed.

## Concepts demonstrated

- `mm_struct` fields and two-level refcounts (`mm_users`, `mm_count`)
- `vm_area_struct` fields (`vm_start`, `vm_end`, `vm_flags`, `vm_file`, `vm_pgoff`)
- `[vm_start, vm_end)` half-open interval convention
- `VM_*` flag decoding (`r/w/x/p/s`, `gd`, `io`, `lk`, `dc`, `seq`, `rand`)
- VMA iteration: `VMA_ITERATOR` + `for_each_vma` (maple tree, >= 6.1) or `mm->mmap` + `vm_next` (< 6.1)
- `mmap_read_lock()` (rwsem read side) around the VMA walk
- `/proc` + `seq_file` (`proc_create`, `single_open`, `seq_printf`)
- `LINUX_VERSION_CODE` shims (`mmap_read_lock` >= 5.8, `proc_ops` >= 5.6)

## Build & run

    cd session9/vma_inspect
    make
    sudo insmod vma_inspect.ko
    cat /proc/vma_inspect
    sudo rmmod vma_inspect
    sudo dmesg | tail -n 3

## Expected output

Addresses and `map_count` vary per run/binary:

- `comm=cat pid=... tgid=...`
- `mm_users=1 mm_count=1 map_count=55 pgd=present`
- `start_code=...` / `end_code=...` / `start_data=...` / `end_data=...`
- `start_brk=... brk=... start_stack=... total_vm=... pages (... KiB)`
- VMA table for `cat`, `libc.so.6`, `ld-linux-x86-64.so.2`, `(anon)`
- `rw-p gd` on the stack VMA (`VM_GROWSDOWN`)
- `(shown 55 of 55 VMAs)`

## What the output proves

| Observation | Proves |
|---|---|
| `mm_users=1` | Single-threaded `cat` using this `mm_struct` |
| `mm_count>=1` | Structural refcount on the `mm_struct` itself |
| `pgd=present` | `current` has its own page tables |
| `start_code < ... < start_stack` | text -> data -> heap -> stack layout |
| `rw-p gd` on stack | `VM_GROWSDOWN` decoded |
| `r--p io` on `[vvar]` | `VM_IO` decoded |
| Anon `vm_pgoff = vm_start >> PAGE_SHIFT` | kernel pseudo file-offset for anon VMAs |
| Matches `/proc/self/maps` | `mm->mmap` / maple tree is what `/proc/<pid>/maps` walks |

## Safety / caveats

- VMA walk holds `mmap_read_lock()` (rwsem read side); `mmap`/`munmap` take write side.
- Only `d_name.name` string and VMA ranges are printed (no raw pointers).
- `VM_RESERVED` removed in 3.7 — decode is `#ifdef`-guarded.
- `current->mm == NULL` (kernel thread) prints one line and returns safely.
- `MAX_VMAS = 64` bounds output.

## Cross-checks

    cat /proc/$$/maps
    cat /proc/$$/smaps
    grep -E 'VmSize|VmRSS' /proc/$$/status

## What it does not show

- Another process's VMAs (`show()` inspects `current`; arbitrary-PID needs `get_task_mm()` + `mmput()`).
- Page-table contents (`pgd=present` checks non-NULL only).
- Maple-tree / rbtree internals (uses public iterator only).
