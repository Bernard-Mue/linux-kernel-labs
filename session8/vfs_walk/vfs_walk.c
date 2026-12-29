// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/namei.h>
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/uaccess.h>
#include <linux/rculist.h>
#include <linux/rcupdate.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 8 Lab 4: walk dentry parent chain for a user-supplied path");

static char stored_path[256] = "/";
static struct proc_dir_entry *entry;

static ssize_t vfs_walk_write(struct file *f, const char __user *ubuf,
                              size_t count, loff_t *ppos)
{
    size_t n = min(count, sizeof(stored_path) - 1);
    unsigned long ret;

    ret = copy_from_user(stored_path, ubuf, n);
    if (ret)
        return -EFAULT;

    stored_path[n] = '\0';

    /* Strip trailing newline from echo */
    if (n > 0 && stored_path[n - 1] == '\n')
        stored_path[n - 1] = '\0';

    pr_info("vfs_walk: path set to '%s'\n", stored_path);
    return (ssize_t)n;
}

static int vfs_walk_show(struct seq_file *m, void *v)
{
    struct path kpath;
    struct dentry *d;
    int depth = 0;
    int err;

    err = kern_path(stored_path, LOOKUP_FOLLOW, &kpath);
    if (err) {
        seq_printf(m, "kern_path(%s) failed: %d (negative or unreachable)\n",
                   stored_path, err);
        return 0;
    }

    seq_printf(m, "path: %s\n", stored_path);

    d = kpath.dentry;

    rcu_read_lock();
    while (d && depth < 32) {
        const char *name = (const char *)d->d_name.name;
        struct inode *inode = d_inode(d);
        struct dentry *parent;

        seq_printf(m, "  [%02d] name=%s inode=%s\n",
                   depth,
                   name ? name : "(null)",
                   inode ? "valid" : "NULL/negative");

        parent = rcu_dereference(d->d_parent);
        if (!parent || parent == d)
            break;
        d = parent;
        depth++;
    }
    rcu_read_unlock();

    path_put(&kpath);
    return 0;
}

static int vfs_walk_open(struct inode *i, struct file *f)
{
    return single_open(f, vfs_walk_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops vfs_walk_pops = {
    .proc_open    = vfs_walk_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
    .proc_write   = vfs_walk_write,
};
#else
static const struct file_operations vfs_walk_fops = {
    .owner   = THIS_MODULE,
    .open    = vfs_walk_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
    .write   = vfs_walk_write,
};
#endif

static int __init vfs_walk_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("vfs_walk", 0644, NULL, &vfs_walk_pops);
#else
    entry = proc_create("vfs_walk", 0644, NULL, &vfs_walk_fops);
#endif
    if (!entry)
        return -ENOMEM;

    pr_info("vfs_walk: loaded\n");
    return 0;
}

static void __exit vfs_walk_exit(void)
{
    proc_remove(entry);
    pr_info("vfs_walk: unloaded\n");
}

module_init(vfs_walk_init);
module_exit(vfs_walk_exit);