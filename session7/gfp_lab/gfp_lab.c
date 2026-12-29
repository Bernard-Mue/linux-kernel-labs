// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/gfp.h>
#include <linux/mm.h>
#include <linux/jiffies.h>
#include <linux/sched.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 7 Lab 2: GFP_KERNEL, GFP_ATOMIC, get_zeroed_page, schedule_timeout");

static struct proc_dir_entry *entry;

static int gfp_lab_show(struct seq_file *m, void *v)
{
    char *kptr, *aptr;
    unsigned long page;
    unsigned long start, target;
    unsigned long elapsed;
    unsigned int elapsed_ms;
    long ret;

    /* 1. GFP_KERNEL allocation in process context: can sleep */
    kptr = kmalloc(128, GFP_KERNEL);
    if (!kptr) {
        seq_puts(m, "kmalloc(GFP_KERNEL) failed\n");
    } else {
        seq_printf(m, "kmalloc(GFP_KERNEL) -> ok\n");
        kfree(kptr);
    }

    /* 2. GFP_ATOMIC allocation: cannot sleep */
    aptr = kmalloc(128, GFP_ATOMIC);
    if (!aptr) {
        seq_puts(m, "kmalloc(GFP_ATOMIC) failed\n");
    } else {
        seq_printf(m, "kmalloc(GFP_ATOMIC) -> ok\n");
        kfree(aptr);
    }

    /* 3. get_zeroed_page: zero-filled page (security for user-visible memory) */
    page = get_zeroed_page(GFP_KERNEL);
    if (!page) {
        seq_puts(m, "get_zeroed_page(GFP_KERNEL) failed\n");
    } else {
        unsigned char *p = (unsigned char *)page;
        int all_zero = 1;
        int i;
        for (i = 0; i < 16; i++) {
            if (p[i] != 0) {
                all_zero = 0;
                break;
            }
        }
        seq_printf(m, "get_zeroed_page -> ok first16_zero=%d\n", all_zero);
        free_page(page);
    }

    /* 4. schedule_timeout(HZ/4) with jiffies measurement */
    start  = jiffies;
    target = jiffies + HZ / 4;

    set_current_state(TASK_INTERRUPTIBLE);
    ret = schedule_timeout(HZ / 4);

    elapsed = jiffies - start;
    elapsed_ms = jiffies_to_msecs(elapsed);

    seq_printf(m, "schedule_timeout(HZ/4=%lu): ret=%ld elapsed=%u ms time_after_target=%d\n",
               (unsigned long)(HZ / 4), ret, elapsed_ms,
               time_after(jiffies, target) ? 1 : 0);

    return 0;
}

static int gfp_lab_open(struct inode *i, struct file *f)
{
    return single_open(f, gfp_lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops gfp_lab_pops = {
    .proc_open    = gfp_lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations gfp_lab_fops = {
    .owner   = THIS_MODULE,
    .open    = gfp_lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init gfp_lab_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("gfp_lab", 0444, NULL, &gfp_lab_pops);
#else
    entry = proc_create("gfp_lab", 0444, NULL, &gfp_lab_fops);
#endif
    if (!entry)
        return -ENOMEM;

    pr_info("gfp_lab: loaded (HZ=%d USER_HZ=%d)\n", HZ, USER_HZ);
    return 0;
}

static void __exit gfp_lab_exit(void)
{
    proc_remove(entry);
    pr_info("gfp_lab: unloaded\n");
}

module_init(gfp_lab_init);
module_exit(gfp_lab_exit);