// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 4 Lab 4: safe copy_from_user /proc write interface");

static char stored[128];
static size_t stored_len;
static struct proc_dir_entry *entry;

static ssize_t lab_write(struct file *f, const char __user *ubuf,
                         size_t count, loff_t *ppos)
{
    char kbuf[64];
    size_t n = min(count, sizeof(kbuf) - 1);

    /* Never dereference ubuf directly: use copy_from_user */
    if (copy_from_user(kbuf, ubuf, n))
        return -EFAULT;

    kbuf[n] = '\0';
    strscpy(stored, kbuf, sizeof(stored));
    stored_len = strlen(stored);

    pr_info("safe_copy_lab: stored '%s' (%zu bytes)\n", stored, stored_len);
    return (ssize_t)n;
}

static int lab_show(struct seq_file *m, void *v)
{
    seq_printf(m, "stored_len=%zu stored='%s'\n", stored_len, stored);
    return 0;
}

static int lab_open(struct inode *i, struct file *f)
{
    return single_open(f, lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops lab_pops = {
    .proc_open    = lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
    .proc_write   = lab_write,
};
#else
static const struct file_operations lab_fops = {
    .owner   = THIS_MODULE,
    .open    = lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
    .write   = lab_write,
};
#endif

static int __init lab_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("safe_copy_lab", 0666, NULL, &lab_pops);
#else
    entry = proc_create("safe_copy_lab", 0666, NULL, &lab_fops);
#endif
    if (!entry)
        return -ENOMEM;

    pr_info("safe_copy_lab: loaded\n");
    return 0;
}

static void __exit lab_exit(void)
{
    proc_remove(entry);
    pr_info("safe_copy_lab: unloaded\n");
}

module_init(lab_init);
module_exit(lab_exit);