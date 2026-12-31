# Session 9 — Process Address Space & Page Cache (Chapters 15–16)

Hands-on labs covering `mm_struct`, `vm_area_struct` (VMAs), page tables,
`address_space`, the page cache, writeback, `mmap()`/`munmap()`, and the
page fault.

## Labs

- `vma_inspect/` — read-only `/proc/vma_inspect` (`mm_struct` fields, VMA iterator, `VM_*` flag decode, `mmap_read_lock()`)
- `mmap_lab/` — userspace `mmap()` / `MAP_PRIVATE` COW / `mincore()` / anonymous pages
- `pagecache_lab/` — cold vs warm page-cache reads, `drop_caches`, `fadvise(WILLNEED)`, `/proc/meminfo`
- `page_cache_lab/` — kernel module `/proc/page_cache_lab` (`address_space`, `nrpages`, `find_get_page()`/`put_page()`)
