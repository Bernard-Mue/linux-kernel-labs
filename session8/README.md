# Session 8 — The Virtual Filesystem and Block I/O Layer

Hands-on labs covering the VFS abstraction, superblock/inode/dentry/file
objects, custom `file_operations` via a misc char device, userspace `stat`/
`statfs`, and dentry parent-chain walking.

## Labs

- `vfs_inspect/` — Read-only `/proc/vfs_inspect` (path configurable via
  `path=` module parameter): uses `kern_path()` + `path_put()` to report
  dentry name/parent, inode number/mode/size/uid/gid/nlink, superblock id/
  blocksize/magic, and presence of `i_op`/`i_fop`. Negative paths return
  `-ENOENT`.
- `char_lab/` — Misc character device `/dev/char_lab` (mode `0666`) with custom
  `file_operations` (`open`, `read`, `write`, `release`, `llseek`) over a 4KB
  in-memory buffer. Demonstrates `copy_from_user`/`copy_to_user`, `f_pos`
  handling, and `llseek` via `dd skip=`.
- `vfs_dump/` — Userspace C tool calling `stat()` and `statfs()` on a path,
  printing inode metadata and filesystem info (`f_type`, `f_bsize`, `f_blocks`,
  `f_bfree`, `f_files`, `f_ffree`, `f_namelen`), matching kernel `vfs_inspect`
  data and `ls -i`/`stat`/`df -T`/`findmnt`.
- `vfs_walk/` — Writable `/proc/vfs_walk` (root-only writes via `sudo tee`):
  accepts a path, resolves via `kern_path()`, walks `d_parent` chain up to 32
  levels printing each dentry name and inode validity, then releases with
  `path_put()`. Non-existent paths return `-2`.

## Build

```bash
make -C session8/vfs_inspect
make -C session8/char_lab
make -C session8/vfs_dump
make -C session8/vfs_walk