// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/ktime.h>
#include <linux/atomic.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/cpumask.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 3 Lab: sustained CFS nice 0 vs nice 5 ratio on one CPU");

static struct task_struct *t0, *t5;
static atomic_t t0_done = ATOMIC_INIT(0), t5_done = ATOMIC_INIT(0);
static u64 start0, start5, exec0, exec5, w0, w5;
static int target_cpu = -1;

#define RUN_NS (2000ULL * 1000ULL * 1000ULL) /* 2s common wall-clock window */

static int busy_worker(void *arg)
{
    int nice_val = (int)(long)arg;
    struct task_struct *me = current;
    u64 deadline = ktime_get_ns() + RUN_NS;

    pr_info("cfs_ratio[%s]: running nice=%d prio=%d weight=%llu cpu=%d\n",
            me->comm, task_nice(me), me->static_prio,
            (unsigned long long)me->se.load.weight,
            raw_smp_processor_id());

    if (nice_val == 0)
        WRITE_ONCE(start0, me->se.sum_exec_runtime);
    else
        WRITE_ONCE(start5, me->se.sum_exec_runtime);

    while (!kthread_should_stop() && ktime_get_ns() < deadline) {
        cpu_relax();
        if (need_resched())
            cond_resched();
    }

    if (nice_val == 0) {
        WRITE_ONCE(exec0, me->se.sum_exec_runtime);
        WRITE_ONCE(w0, me->se.load.weight);
        smp_wmb();
        atomic_set(&t0_done, 1);
    } else {
        WRITE_ONCE(exec5, me->se.sum_exec_runtime);
        WRITE_ONCE(w5, me->se.load.weight);
        smp_wmb();
        atomic_set(&t5_done, 1);
    }

    /* Stay alive until kthread_stop() */
    while (!kthread_should_stop())
        msleep_interruptible(100);

    return 0;
}

static int cfs_ratio_show(struct seq_file *m, void *v)
{
    u64 d0 = READ_ONCE(exec0) - READ_ONCE(start0);
    u64 d5 = READ_ONCE(exec5) - READ_ONCE(start5);
    u64 ww0 = READ_ONCE(w0), ww5 = READ_ONCE(w5);
    u64 ratio = d5 ? ((d0 + d5 / 2) / d5) : 0;

    seq_puts(m, "=== CFS sustained nice 0 vs nice 5 (pinned same CPU) ===\n");
    seq_printf(m, "target_cpu     : %d\n", target_cpu);
    seq_printf(m, "t0(nice=0) delta_exec=%llu ns weight=%llu\n",
               (unsigned long long)d0, (unsigned long long)ww0);
    seq_printf(m, "t5(nice=5) delta_exec=%llu ns weight=%llu\n",
               (unsigned long long)d5, (unsigned long long)ww5);
    seq_printf(m, "done flags: t0=%d t5=%d\n",
               atomic_read(&t0_done), atomic_read(&t5_done));
    seq_printf(m, "observed sustained ratio t0:t5 = %llu : %llu (approx %llu : 1)\n",
               (unsigned long long)d0, (unsigned long long)d5,
               (unsigned long long)ratio);
    seq_printf(m, "weight ratio w0:w5 = %llu : %llu\n",
               (unsigned long long)ww0, (unsigned long long)ww5);
    return 0;
}

static int cfs_ratio_open(struct inode *i, struct file *f)
{
    return single_open(f, cfs_ratio_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops cfs_ratio_pops = {
    .proc_open    = cfs_ratio_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations cfs_ratio_fops = {
    .owner   = THIS_MODULE,
    .open    = cfs_ratio_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static struct proc_dir_entry *entry;

static int __init cfs_ratio_init(void)
{
    int last_cpu = cpumask_last(cpu_online_mask);
    target_cpu = (last_cpu > 0 && last_cpu < nr_cpu_ids) ? last_cpu : 0;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("cfs_ratio", 0444, NULL, &cfs_ratio_pops);
#else
    entry = proc_create("cfs_ratio", 0444, NULL, &cfs_ratio_fops);
#endif
    if (!entry)
        return -ENOMEM;

    /* kthread_create_on_cpu() binds permanently to target_cpu */
    t0 = kthread_create_on_cpu(busy_worker, (void *)0L, target_cpu, "cfs-nice0");
    if (IS_ERR(t0)) {
        proc_remove(entry);
        return PTR_ERR(t0);
    }

    t5 = kthread_create_on_cpu(busy_worker, (void *)5L, target_cpu, "cfs-nice5");
    if (IS_ERR(t5)) {
        kthread_stop(t0);
        proc_remove(entry);
        return PTR_ERR(t5);
    }

    set_user_nice(t0, 0);
    set_user_nice(t5, 5);

    wake_up_process(t0);
    wake_up_process(t5);

    pr_info("cfs_ratio: launched nice0/nice5 bound to CPU %d\n", target_cpu);
    return 0;
}

static void __exit cfs_ratio_exit(void)
{
    if (t0 && !IS_ERR(t0)) kthread_stop(t0);
    if (t5 && !IS_ERR(t5)) kthread_stop(t5);
    proc_remove(entry);
    pr_info("cfs_ratio: unloaded\n");
}

module_init(cfs_ratio_init);
module_exit(cfs_ratio_exit);