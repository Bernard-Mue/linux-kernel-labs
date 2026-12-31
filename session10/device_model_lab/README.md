# device_model_lab — kobject, sysfs attributes & device model

Kernel module demonstrating the Linux device model:
`kobject_create_and_add()` parent/child hierarchy under
`/sys/kernel/device_model_lab/`, `struct kobj_attribute`, `sysfs_emit()`,
the one-value-per-file rule, read/write permissions, and clean teardown with
`sysfs_remove_group()` + `kobject_put()`.

## Files

- `device_model_lab.c` — the module (root + child kobjects, 3 sysfs attributes)
- `Makefile` — Kbuild build + load/unload/reload helpers
- `README.md` — this file

## Build & run

    cd session10/device_model_lab
    make
    sudo insmod device_model_lab.ko

    ls -la /sys/kernel/device_model_lab/
    ls -la /sys/kernel/device_model_lab/child/

    cat /sys/kernel/device_model_lab/counter
    cat /sys/kernel/device_model_lab/greeting
    cat /sys/kernel/device_model_lab/child/id

    echo 7 | sudo tee /sys/kernel/device_model_lab/counter
    echo "new-world" | sudo tee /sys/kernel/device_model_lab/greeting

    echo "notanint" | sudo tee /sys/kernel/device_model_lab/counter   # EINVAL
    echo "hacked" | sudo tee /sys/kernel/device_model_lab/child/id    # EACCES (0444)

    sudo rmmod device_model_lab
    sudo dmesg | tail -n 5

## Expected output

Sysfs layout:

    /sys/kernel/device_model_lab/
    ├── counter    (-rw-r--r--, 0644)
    ├── greeting   (-rw-r--r--, 0644)
    └── child/
        └── id     (-r--r--r--, 0444)

Default reads:

    counter : 1
    greeting: hello-sysfs
    child id: child-42

After writes:

    counter : 7
    greeting: new-world

`dmesg`:

    device_model_lab: loaded (/sys/kernel/device_model_lab/)
    device_model_lab: counter set to 7
    device_model_lab: greeting set to 'new-world'
    device_model_lab: unloaded

## What the output proves

| Observation | Proves |
|---|---|
| `/sys/kernel/device_model_lab/` exists | `kobject_create_and_add(..., kernel_kobj)` created a sysfs directory |
| `child/` subdirectory | Parent pointer (`root_kobj`) places child kobject in parent's directory |
| `cat counter` → `1` | `show()` called with `sysfs_emit()` writes one value + newline |
| `echo 7 > counter` updates read immediately | `store()` called, parses int, updates `counter` variable |
| `echo notanint` → `Invalid argument` | `kstrtoint()` rejected input, `store()` returned `-EINVAL` |
| `echo hacked > child/id` → `Permission denied` | Attribute mode `0444` blocks writes; no `store()` defined |
| `dmesg` shows `counter set to 7` / `greeting set to ...` | Module code executed on every sysfs write |
| `sysfs entry cleaned up OK` after `rmmod` | `sysfs_remove_group()` + `kobject_put()` released all references |

## Safety / caveats

- Every `kobject_create_and_add()` must be paired with `kobject_put()` on exit; otherwise the kobject refcount leaks.
- `sysfs_remove_group()` before `kobject_put()` avoids attribute files outliving their kobject.
- Child kobject is released before its parent so the hierarchy unwinds cleanly.
- `sysfs_emit()` is preferred over `sprintf()` — it respects `PAGE_SIZE` bounds.
- One value per file: scripts do `cat` / `echo`, not parse tables.
