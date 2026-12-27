// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kfifo.h>
#include <linux/idr.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 4 Lab 2: kfifo producer/consumer + idr UID->ptr map");

struct id_obj {
    int uid;
    char tag[32];
};

static struct kfifo my_fifo;
static DEFINE_IDR(my_idr);
static struct proc_dir_entry *entry;

/* Returns allocated UID (>= 0) on success, or negative error code */
static int alloc_and_insert(int tag_id)
{
    struct id_obj *obj = kzalloc(sizeof(*obj), GFP_KERNEL);
    int id;

    if (!obj)
        return -ENOMEM;

    snprintf(obj->tag, sizeof(obj->tag), "obj-%d", tag_id);

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 15, 0)
    {
        int ret;
        do {
            if (!idr_pre_get(&my_idr, GFP_KERNEL)) {
                kfree(obj);
                return -ENOSPC;
            }
            ret = idr_get_new(&my_idr, obj, &id);
        } while (ret == -EAGAIN);

        if (ret) {
            kfree(obj);
            return ret;
        }
    }
#else
    id = idr_alloc(&my_idr, obj, 0, 0, GFP_KERNEL);
    if (id < 0) {
        kfree(obj);
        return id;
    }
#endif

    obj->uid = id;
    pr_info("kfifo_idr_lab: inserted uid=%d tag=%s\n", id, obj->tag);
    return id;
}

static int lab_show(struct seq_file *m, void *v)
{
    unsigned int val;
    int ret;
    int i;

    seq_puts(m, "=== kfifo demo ===\n");
    for (i = 0; i < 8; i++) {
        if (kfifo_avail(&my_fifo) < sizeof(i))
            break;
        kfifo_in(&my_fifo, &i, sizeof(i));
    }

    seq_printf(m, "after enqueue: size=%u len=%u avail=%u\n",
               kfifo_size(&my_fifo), kfifo_len(&my_fifo), kfifo_avail(&my_fifo));

    /* Modern kfifo_out_peek(fifo, buf, n) - peeks from head (3 arguments) */
    ret = kfifo_out_peek(&my_fifo, &val, sizeof(val));
    if (ret == sizeof(val))
        seq_printf(m, "peek head val=%u\n", val);

    seq_puts(m, "dequeue order: ");
    while (!kfifo_is_empty(&my_fifo)) {
        ret = kfifo_out(&my_fifo, &val, sizeof(val));
        if (ret != sizeof(val))
            break;
        seq_printf(m, "%u ", val);
    }
    seq_puts(m, "\n");

    seq_puts(m, "=== idr demo ===\n");
    for (i = 100; i < 103; i++) {
        int uid = alloc_and_insert(i);
        if (uid >= 0) {
            struct id_obj *found = idr_find(&my_idr, uid);
            seq_printf(m, "lookup uid=%d -> %s\n", uid,
                       found ? found->tag : "NULL (not found / invalid)");
        }
    }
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
};
#else
static const struct file_operations lab_fops = {
    .owner   = THIS_MODULE,
    .open    = lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init lab_init(void)
{
    int ret = kfifo_alloc(&my_fifo, PAGE_SIZE, GFP_KERNEL);
    if (ret)
        return ret;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("kfifo_idr_lab", 0444, NULL, &lab_pops);
#else
    entry = proc_create("kfifo_idr_lab", 0444, NULL, &lab_fops);
#endif
    if (!entry) {
        kfifo_free(&my_fifo);
        return -ENOMEM;
    }

    pr_info("kfifo_idr_lab: loaded\n");
    return 0;
}

static void __exit lab_exit(void)
{
    void *entry_obj;
    int id;

    idr_for_each_entry(&my_idr, entry_obj, id) {
        kfree(entry_obj);
    }
    idr_destroy(&my_idr);
    kfifo_free(&my_fifo);
    proc_remove(entry);
    pr_info("kfifo_idr_lab: unloaded\n");
}

module_init(lab_init);
module_exit(lab_exit);