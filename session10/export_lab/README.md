# export_lab — `EXPORT_SYMBOL_GPL` provider & consumer

Two-module example demonstrating symbol exports across loadable kernel modules:
`provider.ko` exports `provider_get_value()` with `EXPORT_SYMBOL_GPL()`, and
`consumer.ko` calls it.

## Files

- `provider.h` — shared prototype for `provider_get_value(int)`
- `provider.c` — exports `provider_get_value()` via `EXPORT_SYMBOL_GPL()`
- `consumer.c` — calls `provider_get_value(42)` in `consumer_init()`
- `Makefile` — builds both `provider.ko` and `consumer.ko`, plus load/unload helpers
- `README.md` — this file

## Build & run

    cd session10/export_lab
    make

    # Verify consumer cannot load before provider
    sudo insmod consumer.ko || echo "failed as expected"

    # Load in dependency order
    sudo insmod provider.ko
    sudo insmod consumer.ko
    sudo dmesg | tail -n 5

    # Inspect exported symbol
    grep provider_get_value /proc/kallsyms

    # Unload in reverse order
    sudo rmmod consumer
    sudo rmmod provider
    sudo dmesg | tail -n 4

Or via Makefile targets:

    sudo make load
    sudo make unload

## Expected output

Loading `consumer.ko` first:

    insmod: ERROR: could not insert module consumer.ko: Unknown symbol in module

`dmesg` after loading `provider.ko` then `consumer.ko`:

    provider: loaded (base_value=100)
    consumer: provider_get_value(42) = 142

`/proc/kallsyms`:

    0000000000000000 r __kstrtab_provider_get_value [provider]
    0000000000000000 r __kstrtabns_provider_get_value [provider]
    0000000000000000 r __ksymtab_provider_get_value [provider]

`dmesg` after reverse-order unload:

    consumer: unloaded
    provider: unloaded

## What the output proves

| Observation | Proves |
|---|---|
| `consumer.ko` alone fails with `Unknown symbol provider_get_value` | Unresolved GPL-only symbol blocks module insertion |
| `provider` then `consumer` succeeds | Dynamic linking against exported symbols works at load time |
| `provider_get_value(42) = 142` | Base value `100` + `42` — function executed across module boundary |
| `__ksymtab_provider_get_value [provider]` in kallsyms | Symbol is exported in provider's ksymtab |
| `rmmod consumer` before `rmmod provider` succeeds | Consumer released its reference when unloaded |
| `MODULE_LICENSE("GPL")` in both | Required to link against `EXPORT_SYMBOL_GPL()` |

## Safety / caveats

- Must unload consumer before provider (`provider` is in use while `consumer` references it).
- `EXPORT_SYMBOL` (without `_GPL`) would allow non-GPL modules, but taint the kernel if used by a proprietary module.
- Never export raw pointers/structures without a clear lifecycle contract.
