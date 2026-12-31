# hello_module — minimal kernel module

Minimal Linux kernel module demonstrating the module lifecycle: `module_init()`,
`module_exit()`, `__init`/`__exit` markers, `MODULE_*` metadata, and `printk()`.

## Files

- `hello_module.c` — the module
- `Makefile` — Kbuild out-of-tree build + load/unload/reload targets
- `README.md` — this file

## Build & run

    cd session10/hello_module
    make
    modinfo hello_module.ko
    sudo insmod hello_module.ko
    sudo dmesg | tail -n 5
    sudo rmmod hello_module
    sudo dmesg | tail -n 5

Or via Makefile targets:

    sudo make load
    sudo make unload
    sudo make reload

## Expected output

`modinfo hello_module.ko`:

    filename:       .../session10/hello_module/hello_module.ko
    description:    Session 10 Lab 1: minimal Hello, World kernel module
    author:         Bernard-Mue
    license:        GPL
    depends:
    name:           hello_module

`dmesg` on load:

    I bear a charmed life.
    hello_module: loaded (init returned 0)

`dmesg` on unload:

    Out, out, brief candle!
    hello_module: unloaded (exit returned)

## What the output proves

| Observation | Proves |
|---|---|
| `modinfo` prints license/author/description | `MODULE_*` macros embed metadata into `.modinfo` |
| `license: GPL` | Non-GPL would taint the kernel and block `EXPORT_SYMBOL_GPL` |
| `I bear a charmed life.` on insmod | `module_init(hello_init)` ran and returned 0 |
| `Out, out, brief candle!` on rmmod | `module_exit(hello_exit)` ran when the module was removed |
| No `Unknown symbol` / `Operation not permitted` | Module linked cleanly against the running kernel |

## Safety / caveats

- `hello_init` returns 0 on success; nonzero would abort loading and trigger cleanup.
- `hello_exit` must undo everything `init` did (here nothing was allocated).
- `printk(KERN_ALERT ...)` is level 0/1 so it prints to console and log; `KERN_INFO` goes to the log buffer (visible via `dmesg`).
