// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/rbtree.h>
#include <linux/slab.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 4 Lab 3: custom rbtree keyed by unsigned long");

struct rb_item {
    unsigned long key;
    char name[32];
    struct rb_node node;
};

static struct rb_root root = RB_ROOT;
static struct proc_dir_entry *entry;

/* User-defined search (Linux rbtree has no generic search routine) */
static struct rb_item *rb_search(unsigned long key)
{
    struct rb_node *n = root.rb_node;
    while (n) {
        struct rb_item *it = rb_entry(n, struct rb_item, node);
        if (key < it->key)
            n = n->rb_left;
        else if (key > it->key)
            n = n->rb_right;
        else
            return it;
    }
    return NULL;
}

/* User-defined insert: descend, link, rebalance */
static int rb_insert(unsigned long key, const char *name)
{
    struct rb_node **link = &root.rb_node;
    struct rb_node *parent = NULL;
    struct rb_item *it;

    while (*link) {
        parent = *link;
        it = rb_entry(parent, struct rb_item, node);
        if (key < it->key)
            link = &parent->rb_left;
        else if (key > it->key)
            link = &parent->rb_right;
        else
            return -EEXIST;
    }

    it = kzalloc(sizeof(*it), GFP_KERNEL);
    if (!it)
        return -ENOMEM;
    it->key = key;
    strscpy(it->name, name, sizeof(it->name));

    rb_link_node(&it->node, parent, link);
    rb_insert_color(&it->node, &root);
    return 0;
}

static void rb_remove_key(unsigned long key)
{
    struct rb_item *it = rb_search(key);
    if (!it)
        return;
    rb_erase(&it->node, &root);
    kfree(it);
}

static int rbtree_lab_show(struct seq_file *m, void *v)
{
    struct rb_node *node;

    seq_puts(m, "=== In-order traversal via rb_first/rb_next ===\n");
    for (node = rb_first(&root); node; node = rb_next(node)) {
        struct rb_item *it = rb_entry(node, struct rb_item, node);
        seq_printf(m, "  key=%lu name=%s\n", it->key, it->name);
    }

    seq_puts(m, "removing key=20\n");
    rb_remove_key(20);

    seq_puts(m, "=== After removal ===\n");
    for (node = rb_first(&root); node; node = rb_next(node)) {
        struct rb_item *it = rb_entry(node, struct rb_item, node);
        seq_printf(m, "  key=%lu name=%s\n", it->key, it->name);
    }
    return 0;
}

static int rbtree_lab_open(struct inode *i, struct file *f)
{
    return single_open(f, rbtree_lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops rbtree_lab_pops = {
    .proc_open    = rbtree_lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations rbtree_lab_fops = {
    .owner   = THIS_MODULE,
    .open    = rbtree_lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init rbtree_lab_init(void)
{
    rb_insert(20, "twenty");
    rb_insert(10, "ten");
    rb_insert(30, "thirty");
    rb_insert(25, "twenty-five");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("rbtree_lab", 0444, NULL, &rbtree_lab_pops);
#else
    entry = proc_create("rbtree_lab", 0444, NULL, &rbtree_lab_fops);
#endif
    if (!entry)
        return -ENOMEM;

    pr_info("rbtree_lab: loaded\n");
    return 0;
}

static void __exit rbtree_lab_exit(void)
{
    struct rb_node *node, *next;

    for (node = rb_first(&root); node; node = next) {
        struct rb_item *it = rb_entry(node, struct rb_item, node);
        next = rb_next(node);
        rb_erase(node, &root);
        kfree(it);
    }
    proc_remove(entry);
    pr_info("rbtree_lab: unloaded\n");
}

module_init(rbtree_lab_init);
module_exit(rbtree_lab_exit);