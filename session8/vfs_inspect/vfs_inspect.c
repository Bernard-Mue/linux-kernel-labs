// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/namei.h>
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/uidgid.h>
#include <linux/user_namespace.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 8 Lab 1: inspect VFS inode/dentry/superblock for a path");

static char *path = "/etc/hostname";
module_param(path, charp, 0444);
MODULE_PARM_DESC(path, "Path to inspect");

static struct proc_dir_entry *entry;

static int vfs_inspect_show(struct seq_file *m, void *v)
{
    struct path kpath;
    struct dentry *d;
    struct inode *inode;
    struct super_block *sb;
    const char *dname;
    const char *pname;
    int err;

    err = kern_path(path, LOOKUP_FOLLOW, &kpath);
    if (err) {
        seq_printf(m, "kern_path(%s) failed: %d\n", path, err);
        return 0;
    }

    d = kpath.dentry;
    inode = d_inode(d);
    sb = inode ? inode->i_sb : d->d_sb;

    /* d_name.name is const unsigned char * in modern kernels */
    dname = (const char *)d->d_name.name;
    pname = d->d_parent ? (const char *)d->d_parent->d_name.name : "(none)";

    seq_printf(m, "path          : %s\n", path);
    seq_printf(m, "d_name        : %s\n", dname);
    seq_printf(m, "d_parent name : %s\n", pname);

    if (sb) {
        seq_printf(m, "d_sb id       : %s\n", sb->s_id);
        seq_printf(m, "d_sb blocksize: %lu (bits=%u)\n",
                   (unsigned long)sb->s_blocksize,
                   (unsigned int)sb->s_blocksize_bits);
        seq_printf(m, "d_sb magic    : 0x%lx\n", (unsigned long)sb->s_magic);
    } else {
        seq_puts(m, "d_sb is NULL\n");
    }

    if (inode) {
        seq_printf(m, "i_ino         : %lu\n", inode->i_ino);
        seq_printf(m, "i_mode        : 0%o\n", (unsigned int)inode->i_mode);
        seq_printf(m, "i_size        : %lld\n", (long long)inode->i_size);
        seq_printf(m, "i_uid / i_gid : %u / %u\n",
                   (unsigned int)from_kuid(&init_user_ns, inode->i_uid),
                   (unsigned int)from_kgid(&init_user_ns, inode->i_gid));
        seq_printf(m, "i_nlink       : %u\n", (unsigned int)inode->i_nlink);
        seq_printf(m, "i_op present  : %d\n", inode->i_op ? 1 : 0);
        seq_printf(m, "i_fop present : %d\n", inode->i_fop ? 1 : 0);
    } else {
        seq_puts(m, "inode is NULL (negative dentry or special)\n");
    }

    /* Always release the path reference */
    path_put(&kpath);
    return 0;
}

static int vfs_inspect_open(struct inode *i, struct file *f)
{
    return single_open(f, vfs_inspect_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops vfs_inspect_pops = {
    .proc_open    = vfs_inspect_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations vfs_inspect_fops = {
    .owner   = THIS_MODULE,
    .open    = vfs_inspect_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init vfs_inspect_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("vfs_inspect", 0444, NULL, &vfs_inspect_pops);
#else
    entry = proc_create("vfs_inspect", 0444, NULL, &vfs_inspect_fops);
#endif
    if (!entry)
        return -ENOMEM;

    pr_info("vfs_inspect: loaded (default path=%s)\n", path);
    return 0;
}

static void __exit vfs_inspect_exit(void)
{
    proc_remove(entry);
    pr_info("vfs_inspect: unloaded\n");
}

module_init(vfs_inspect_init);
module_exit(vfs_inspect_exit);