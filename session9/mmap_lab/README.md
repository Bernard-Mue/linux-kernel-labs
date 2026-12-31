# mmap_lab — `mmap`, COW, `mincore`, and anonymous pages

Userspace C program demonstrating file-backed `mmap`, `MAP_PRIVATE` copy-on-write,
`mincore()` page-cache residency, `MAP_ANONYMOUS` zero-page behavior, and the
resulting VMAs in `/proc/self/maps`.

## What it does

1. Creates `/tmp/mmap_lab_data` and writes a test string.
2. `mmap(..., PROT_READ, MAP_SHARED, fd, 0)` and prints the first/last bytes.
3. Calls `mincore()` on the mapping to see which pages are resident in the page cache.
4. `mmap(..., PROT_READ|PROT_WRITE, MAP_PRIVATE, fd, 0)`, modifies byte 2 (`'l' -> 'L'`),
   and re-reads the file with `pread()` to prove COW left the file unchanged.
5. `mmap(..., MAP_PRIVATE|MAP_ANONYMOUS, -1, 0)`: reads byte 0 (zero page), writes
   to it, and reads back.
6. Dumps an excerpt of `/proc/self/maps` showing the `mmap_lab`, `[heap]`,
   `/tmp/mmap_lab_data`, and `[stack]` VMAs.

## Concepts demonstrated

- File-backed VMA creation via `mmap(MAP_SHARED)`
- Page-cache residency check via `mincore()` (1 = page in cache)
- `MAP_PRIVATE` + write = COW fault (mapping changed, file unchanged)
- `MAP_ANONYMOUS` first read = global zero page; first write = real zeroed page
- `/proc/self/maps` userspace view of `mm_struct->mmap`

## Build & run

    cd session9/mmap_lab
    make
    ./mmap_lab

## Expected output

    [shared] first byte = 'H', last content byte = '.'
    [shared] text = Hello MMAP world! The quick br
    [mincore] resident pages: 1  (1=resident in page cache, 0=not loaded)

    [private] byte 2 before write = 'l'
    [private] byte 2 after write  = 'L' (mapped view)
    [private] file byte 2 on disk/cache = 'l' (unchanged: COW)

    [anon] byte 0 before write = 0 (zero page)
    [anon] after write: anon[0]='Z', anon[last]='A'

    === /proc/self/maps excerpt ... ===
    ... /session9/mmap_lab/mmap_lab
    ... [heap]
    ... /tmp/mmap_lab_data
    ... [stack]

## What the output proves

| Observation | Proves |
|---|---|
| `[shared]` reads the file text | File-backed VMA (`vm_file` points to the file) |
| `[mincore] resident pages: 1` | Page 0 was written + `fsync()`ed, so it is in the page cache |
| `[private]` `'l'` -> `'L'` but file still `'l'` | `MAP_PRIVATE` write triggered a COW fault; file's page-cache copy untouched |
| `[anon]` read `0` before write | Anonymous VMA backed by the read-only zero page until first write |
| `[anon]` write succeeds and reads back | First write fault allocated a real zeroed page (COW-style break) |
| `/proc/self/maps` shows `/tmp/mmap_lab_data` | The shared/private mappings created real VMAs visible in `mm->mmap` |
| `/proc/self/maps` shows `[heap]` and `[stack]` | Standard process layout alongside our custom mappings |

## Safety / caveats

- Requires a writable `/tmp` and removes `/tmp/mmap_lab_data` on exit.
- `size` is rounded up to a page boundary before `mmap`/`mincore`/`munmap`.
- `mincore` vector is sized dynamically (`size / PAGE`); bounded to 16 in the print loop.
- `MAP_PRIVATE` + write never modifies the file on disk.

## Cross-checks

- Run `session9/vma_inspect` (`cat /proc/vma_inspect`) while `mmap_lab` is paused,
  or compare the `/proc/self/maps` lines printed above with `cat /proc/$$/maps`.
- `mincore()` answers "is this page in the page cache?" without reading page data.
