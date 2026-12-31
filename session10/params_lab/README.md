# params_lab — module parameters & sysfs

Kernel module demonstrating `module_param()`, `module_param_string()`,
`module_param_array()`, `module_param_named()`, `MODULE_PARM_DESC()`, and
runtime parameter updates via `/sys/module/params_lab/parameters/`.

## Files

- `params_lab.c` — the module (bool, int, charp, string, int array, renamed uint)
- `Makefile` — Kbuild out-of-tree build + load/unload/reload targets
- `README.md` — this file

## Build & run

    cd session10/params_lab
    make

    sudo insmod params_lab.ko \
        enable_debug=1 verbosity=3 label="custom" species="canis" \
        magic=10,20,30 maximum_line_test=42
    sudo dmesg | tail -n 8

    ls -l /sys/module/params_lab/parameters/
    for p in enable_debug verbosity label species magic maximum_line_test; do
        printf "%-20s = %s\n" "$p" "$(cat /sys/module/params_lab/parameters/$p)"
    done

    echo 2 | sudo tee /sys/module/params_lab/parameters/verbosity
    echo 99 | sudo tee /sys/module/params_lab/parameters/maximum_line_test
    echo abc | sudo tee /sys/module/params_lab/parameters/verbosity  # fails EINVAL

    sudo rmmod params_lab
    sudo dmesg | tail -n 3

## Expected output

On load with custom parameters:

    params_lab: enable_debug=1 verbosity=3 label='custom' species='canis' max_test=42
    params_lab: nr_magic=3
    params_lab: magic[0]=10
    params_lab: magic[1]=20
    params_lab: magic[2]=30

Sysfs:

    -rw-r--r-- ... enable_debug
    -rw-r--r-- ... label
    -rw-r--r-- ... magic
    -rw-r--r-- ... maximum_line_test
    -rw-r--r-- ... species
    -rw-r--r-- ... verbosity

    enable_debug         = Y
    verbosity            = 3
    label                = custom
    species              = canis
    magic                = 10,20,30
    maximum_line_test    = 42

After runtime writes and `rmmod`:

    params_lab: unloaded (verbosity=2 max_test=99)

## What the output proves

| Observation | Proves |
|---|---|
| `enable_debug=1 ... max_test=42` in `dmesg` | Load-time parameters parsed and assigned before `init()` runs |
| `nr_magic=3`, `magic[0..2]=10,20,30` | `module_param_array()` sets the count pointer and fills the array |
| `maximum_line_test` file in sysfs, `max_test` variable in code | `module_param_named()` renames the external sysfs name |
| `-rw-r--r--` (0644) | `perm` argument controls sysfs mode (world-read, root-write) |
| `echo 2 > .../verbosity` updates `cat` immediately | Generic param handler writes directly to the kernel variable |
| `echo abc > .../verbosity` returns EINVAL | Param parser enforces type checking on sysfs writes |
| `rmmod` prints `verbosity=2 max_test=99` | Sysfs writes mutated the live in-memory variables |

## Safety / caveats

- `perm = 0` would hide the parameter from sysfs (load-time only).
- `0644` allows root writes; unprivileged users can read but not write.
- `module_param_string()` copies into a fixed buffer (bounds-safe); `charp` holds a pointer.
- Array count `nr_magic` is updated by the kernel to the number of supplied values.
