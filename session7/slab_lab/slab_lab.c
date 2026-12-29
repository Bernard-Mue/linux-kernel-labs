// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/atomic.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 7 Lab 3: custom kmem_cache + alloc/free stats");

struct my_obj {
    unsigned long id;
    char tag[32];
    struct list_head list;
};

static struct kmem_cache *my_cache;
static atomic_t alloc_count = ATOMIC_INIT(0);
static atomic_t free_count  = ATOMIC_INIT(0);
static struct proc_dir_entry *entry;

static int slab_lab_show(struct seq_file *m, void *v)
{
    struct my_obj *objs[5];
    int i;

    for (i = 0; i < 5; i++) {
        objs[i] = kmem_cache_alloc(my_cache, GFP_KERNEL);
        if (objs[i]) {
            objs[i]->id = (unsigned long)(i + 1);
            snprintf(objs[i]->tag, sizeof(objs[i]->tag), "obj-%d", i + 1);
            atomic_inc(&alloc_count);
        }
    }

    for (i = 0; i < 5; i++) {
        if (objs[i]) {
            seq_printf(m, "allocated id=%lu tag=%s\n",
                       objs[i]->id, objs[i]->tag);
            kmem_cache_free(my_cache, objs[i]);
            atomic_inc(&free_count);
        }
    }

    seq_printf(m, "alloc_count=%d free_count=%d\n",
               atomic_read(&alloc_count), atomic_read(&free_count));
    return 0;
}

static int slab_lab_open(struct inode *i, struct file *f)
{
    return single_open(f, slab_lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops slab_lab_pops = {
    .proc_open    = slab_lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations slab_lab_fops = {
    .owner   = THIS_MODULE,
    .open    = slab_lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init slab_lab_init(void)
{
    my_cache = kmem_cache_create("my_obj_cache",
                                 sizeof(struct my_obj),
                                 0,
                                 SLAB_HWCACHE_ALIGN,
                                 NULL);
    if (!my_cache)
        return -ENOMEM;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("slab_lab", 0444, NULL, &slab_lab_pops);
#else
    entry = proc_create("slab_lab", 0444, NULL, &slab_lab_fops);
#endif
    if (!entry) {
        kmem_cache_destroy(my_cache);
        return -ENOMEM;
    }

    pr_info("slab_lab: loaded (obj size=%zu)\n", sizeof(struct my_obj));
    return 0;
}

static void __exit slab_lab_exit(void)
{
    proc_remove(entry);
    kmem_cache_destroy(my_cache);
    pr_info("slab_lab: unloaded (alloc=%d free=%d)\n",
            atomic_read(&alloc_count), atomic_read(&free_count));
}

module_init(slab_lab_init);
module_exit(slab_lab_exit);