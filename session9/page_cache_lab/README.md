# page_cache_lab — `/proc/page_cache_lab`

Kernel module that inspects the page cache (`address_space`) of a file given by
the `path` module parameter (default `/etc/hostname`).

## What it does

On `cat /proc/page_cache_lab`, the module:

1. Calls `kern_path(path, LOOKUP_FOLLOW, &kpath)` to get the inode (always
   released with `path_put()`).
2. Prints `i_ino`, `i_size`, `mapping->nrpages`, `mapping->host` presence, and
   `mapping->a_ops` presence.
3. Loops over page indices `0..7`, calling `find_get_page(mapping, i)`:
   - If present, prints `present, page_count=N` and releases the reference with
     `put_page()`.
   - If absent, prints `NOT in cache`.

## Files

- `page_cache_lab.c` — the kernel module
- `Makefile` — Kbuild out-of-tree build + load/unload targets
- `test_page_cache_lab.sh` — driver script (drop caches -> read -> drop -> fadvise)
- `README.md` — this file

## Build & run

    cd session9/page_cache_lab
    make
    sudo bash ./test_page_cache_lab.sh

Or manually:

    dd if=/dev/zero of=/var/tmp/pc_test bs=4K count=4
    sync; echo 3 | sudo tee /proc/sys/vm/drop_caches >/dev/null
    sudo insmod page_cache_lab.ko path=/var/tmp/pc_test
    cat /proc/page_cache_lab
    dd if=/var/tmp/pc_test of=/dev/null bs=4K count=4
    cat /proc/page_cache_lab
    sudo rmmod page_cache_lab

## Expected output

After `drop_caches`:

    mapping->nrpages=0
    page[0]: NOT in cache
    ...
    page[7]: NOT in cache

After reading the file (or `posix_fadvise(WILLNEED)`):

    mapping->nrpages=4
    mapping->host present=1
    mapping->a_ops present=1
    page[0]: present, page_count=2
    page[1]: present, page_count=2
    page[2]: present, page_count=2
    page[3]: present, page_count=2
    page[4]: NOT in cache
    ...

## What the output proves

| Observation | Proves |
|---|---|
| `mapping->nrpages=0` after drop | No cached pages in `address_space` |
| `mapping->nrpages=4` after read | Read/fadvise populated `page_tree` (4 pages for 16 KiB file) |
| `page[i]: present, page_count=2` | `find_get_page()` took a reference (+1); base page-cache ref is +1 |
| `page[4]..[7]: NOT in cache` | Offset lookup is exact; beyond EOF / not read = absent |
| `mapping->host present=1` | `address_space` is tied to the inode |
| `mapping->a_ops present=1` | Filesystem provides `readpage`/`writepage` ops |
| `put_page()` after every `find_get_page()` | Prevents refcount leak / page pinned forever |

## Safety / caveats

- `kern_path()` path is always released with `path_put()`.
- Every page from `find_get_page()` is paired with `put_page()`.
- Uses `/var/tmp` (not `/tmp` which is often `tmpfs` and unaffected by `drop_caches`).
- Requires `sudo` for `insmod`/`rmmod`/`drop_caches`.
