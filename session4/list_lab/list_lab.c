// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 4 Lab 1: embedded list_head + container_of + safe self-removal");

struct lab_item {
    unsigned long id;
    char name[32];
    struct list_head list;
};

static LIST_HEAD(lab_list);
static struct proc_dir_entry *entry;

static void add_item(unsigned long id, const char *name)
{
    struct lab_item *it = kzalloc(sizeof(*it), GFP_KERNEL);
    if (!it)
        return;
    it->id = id;
    strscpy(it->name, name, sizeof(it->name));
    INIT_LIST_HEAD(&it->list);
    list_add_tail(&it->list, &lab_list);
}

static int list_lab_show(struct seq_file *m, void *v)
{
    struct lab_item *it, *tmp;

    seq_puts(m, "=== Forward list (list_for_each_entry) ===\n");
    list_for_each_entry(it, &lab_list, list) {
        seq_printf(m, "  id=%lu name=%s\n", it->id, it->name);
    }

    seq_puts(m, "=== Safe removal of even ids ===\n");
    list_for_each_entry_safe(it, tmp, &lab_list, list) {
        if ((it->id % 2) == 0) {
            seq_printf(m, "  removing even id=%lu name=%s\n", it->id, it->name);
            list_del_init(&it->list);
            kfree(it);
        }
    }

    seq_puts(m, "=== After safe removal ===\n");
    list_for_each_entry(it, &lab_list, list) {
        seq_printf(m, "  id=%lu name=%s\n", it->id, it->name);
    }
    return 0;
}

static int list_lab_open(struct inode *i, struct file *f)
{
    return single_open(f, list_lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops list_lab_pops = {
    .proc_open    = list_lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations list_lab_fops = {
    .owner   = THIS_MODULE,
    .open    = list_lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init list_lab_init(void)
{
    add_item(1, "alpha");
    add_item(2, "beta");
    add_item(3, "gamma");
    add_item(4, "delta");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("list_lab", 0444, NULL, &list_lab_pops);
#else
    entry = proc_create("list_lab", 0444, NULL, &list_lab_fops);
#endif
    if (!entry)
        return -ENOMEM;

    pr_info("list_lab: loaded\n");
    return 0;
}

static void __exit list_lab_exit(void)
{
    struct lab_item *it, *tmp;

    list_for_each_entry_safe(it, tmp, &lab_list, list) {
        list_del_init(&it->list);
        kfree(it);
    }
    proc_remove(entry);
    pr_info("list_lab: unloaded\n");
}

module_init(list_lab_init);
module_exit(list_lab_exit);