# Session 7 — Timers and Memory Management

Hands-on labs covering kernel timekeeping (`HZ`, `jiffies`, wraparound),
dynamic timers, `gfp_mask` allocation flags, slab caches, high-level timing
combined with memory APIs, and userspace `/proc` inspection.

## Labs

- `timer_lab/` — Modern `timer_list` API (`timer_setup()`), re-arming with
  `mod_timer()` every 500 ms for 5 ticks, measuring elapsed `jiffies` with
  `jiffies_to_msecs()` and `time_after()`, and clean teardown with
  `timer_delete_sync()` (6.15+) / `del_timer_sync()` (older kernels).
- `gfp_lab/` — Read-only `/proc/gfp_lab`: `kmalloc(GFP_KERNEL)` vs
  `kmalloc(GFP_ATOMIC)`, `get_zeroed_page(GFP_KERNEL)` proving zero-filled
  memory, and `schedule_timeout(HZ/4)` with wraparound-safe `jiffies`
  measurement.
- `slab_lab/` — Custom `kmem_cache` (`kmem_cache_create` with
  `SLAB_HWCACHE_ALIGN`), allocating/freeing 5 `struct my_obj` objects via
  `kmem_cache_alloc`/`kmem_cache_free`, reported via `/proc/slab_lab`, destroyed
  on unload.
- `time_mem_lab/` — Combined lab: `/proc/time_mem_lab` reports `HZ`, `USER_HZ`,
  `jiffies`, `jiffies_to_clock_t()`, `sizeof(struct page)`, `schedule_timeout`,
  `kzalloc`/`get_zeroed_page` zero-check, one-shot timer via `timer_setup()`
  + `mod_timer()`, and `timer_delete_sync()` cleanup.
- `sysinfo_view/` — Userspace tool reading `/proc/uptime`, `/proc/meminfo`,
  `/proc/slabinfo` and `sysconf(_SC_CLK_TCK)` (matching `USER_HZ = 100`).

## Build

```bash
make -C session7/timer_lab
make -C session7/gfp_lab
make -C session7/slab_lab
make -C session7/time_mem_lab
make -C session7/sysinfo_view