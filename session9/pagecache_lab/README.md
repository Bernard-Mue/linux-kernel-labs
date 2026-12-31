# pagecache_lab — Cold vs warm reads, `drop_caches`, `fadvise(WILLNEED)`

Shell + C lab demonstrating the Linux page cache in action: dropping caches,
timing cold vs warm `dd` reads, pre-warming via `posix_fadvise(WILLNEED)`, and
observing `Cached:` in `/proc/meminfo`.

## Files

- `fadvise_prewarm.c` — userspace helper issuing `posix_fadvise(fd, 0, 0, WILLNEED)`
- `run_pagecache_lab.sh` — driver script (create 10 MB file, drop caches, cold/warm reads, fadvise pre-warm)
- `Makefile` — builds `fadvise_prewarm` and has `make run` target
- `README.md` — this file

## Build & run

    cd session9/pagecache_lab
    make
    sudo bash ./run_pagecache_lab.sh
    # or: make run

## What each step proves

| Step | Proves |
|---|---|
| `dd if=/dev/urandom of=$FILE bs=1M count=10` + `sync` | Data written through page cache (dirty pages), then flushed to disk |
| `echo 3 > /proc/sys/vm/drop_caches` | Evicts clean page-cache pages (requires root); `Cached:` in `/proc/meminfo` drops |
| Cold read (`dd ... of=/dev/null`) | Cache miss: reads from backing store; `Cached:` rises as pages are brought in |
| Warm read (immediately again) | Cache hit: served from RAM; much lower latency / higher throughput |
| `posix_fadvise(fd, 0, 0, POSIX_FADV_WILLNEED)` | Asynchronous readahead: pre-populates the page cache before the read |
| Read after pre-warm | Fast read (pages already resident in page cache) |

## Notes / caveats

- Requires `sudo` for writing `/proc/sys/vm/drop_caches` and running `sync`.
- On systems where `/tmp` is `tmpfs` (RAM-backed) or the backing disk is NVMe,
  cold vs warm timings can look similar because tmpfs pages are not evicted by
  `drop_caches` and NVMe throughput is already multi-GB/s. Check with `df -T /tmp`.
- `fadvise_prewarm` also supports `DONTNEED`, `SEQUENTIAL`, and `RANDOM` hints.
- Cleans up `/tmp/pagecache_lab_file` at the end.
