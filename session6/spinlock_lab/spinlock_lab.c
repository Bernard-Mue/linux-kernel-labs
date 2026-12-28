// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/spinlock.h>
#include <linux/atomic.h>
#include <linux/sched.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 6 Lab 3: race condition demo (plain vs spinlock vs atomic64)");

#define N_ITERS 200000UL

static struct task_struct *t1, *t2;
static unsigned long racy_counter;
static unsigned long locked_counter;
static atomic64_t atomic_counter = ATOMIC64_INIT(0);
static DEFINE_SPINLOCK(counter_lock);
static atomic_t done_count = ATOMIC_INIT(0);

static int worker_fn(void *arg)
{
    unsigned long i;
    (void)arg;

    for (i = 0; i < N_ITERS; i++) {
        /* (a) racy increment: load/add/store not atomic */
        racy_counter++;

        /* (b) spinlock-protected increment */
        {
            unsigned long flags;
            spin_lock_irqsave(&counter_lock, flags);
            locked_counter++;
            spin_unlock_irqrestore(&counter_lock, flags);
        }

        /* (c) atomic64 increment */
        atomic64_inc(&atomic_counter);

        if (need_resched())
            cond_resched();
    }

    atomic_inc(&done_count);

    /* Stay alive until kthread_stop() */
    while (!kthread_should_stop())
        msleep_interruptible(50);

    return 0;
}

static int lab_show(struct seq_file *m, void *v)
{
    seq_printf(m, "racy_counter   = %lu (expected %lu if no lost updates)\n",
               racy_counter, 2UL * N_ITERS);
    seq_printf(m, "locked_counter = %lu (expected %lu)\n",
               locked_counter, 2UL * N_ITERS);
    seq_printf(m, "atomic_counter = %lld (expected %lu)\n",
               (long long)atomic64_read(&atomic_counter), 2UL * N_ITERS);
    seq_printf(m, "done_count     = %d\n", atomic_read(&done_count));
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

static struct proc_dir_entry *entry;

static int __init lab_init(void)
{
    racy_counter = 0;
    locked_counter = 0;
    atomic64_set(&atomic_counter, 0);
    atomic_set(&done_count, 0);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("spinlock_lab", 0444, NULL, &lab_pops);
#else
    entry = proc_create("spinlock_lab", 0444, NULL, &lab_fops);
#endif
    if (!entry)
        return -ENOMEM;

    t1 = kthread_run(worker_fn, NULL, "sl-worker1");
    if (IS_ERR(t1)) {
        proc_remove(entry);
        return PTR_ERR(t1);
    }

    t2 = kthread_run(worker_fn, NULL, "sl-worker2");
    if (IS_ERR(t2)) {
        kthread_stop(t1);
        proc_remove(entry);
        return PTR_ERR(t2);
    }

    pr_info("spinlock_lab: loaded, launched two workers\n");
    return 0;
}

static void __exit lab_exit(void)
{
    if (t1 && !IS_ERR(t1))
        kthread_stop(t1);
    if (t2 && !IS_ERR(t2))
        kthread_stop(t2);
    proc_remove(entry);
    pr_info("spinlock_lab: unloaded (racy=%lu locked=%lu atomic=%lld)\n",
            racy_counter, locked_counter,
            (long long)atomic64_read(&atomic_counter));
}

module_init(lab_init);
module_exit(lab_exit);