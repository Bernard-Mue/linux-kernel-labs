# Session 10 — Devices, Modules, Debugging, Portability & Community (Chapters 17–20)

Hands-on labs covering the three device types, module lifecycle, in-tree vs
out-of-tree builds, `insmod`/`rmmod`/`modprobe`, module parameters,
`EXPORT_SYMBOL`/`EXPORT_SYMBOL_GPL`, the device model (`kobject`/`ktype`/`kset`/sysfs),
debugging (`printk`/oops/`kallsyms`/`BUG_ON`), portability, and community workflow.

## Labs

- `hello_module/` — minimal module (`module_init`/`module_exit`, `MODULE_LICENSE`, `printk`)
- `params_lab/` — `module_param` variants (bool/int/charp/string/array/named) + sysfs `/sys/module/params_lab/parameters/`
- `export_lab/` — two modules: `provider` (`EXPORT_SYMBOL_GPL`) and `consumer` (cross-module call)
- `device_model_lab/` — `kobject`/`sysfs` hierarchy, `kobj_attribute`, `sysfs_emit()`, `sysfs_create_group()`/`remove_group()`
