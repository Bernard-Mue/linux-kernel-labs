// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/cpumask.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 3 Lab: Read-only /proc/sched_inspect CFS scheduler state");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 16, 0)
#define TASK_CPUMASK(t) (&((t)->cpus_mask))
#else
#define TASK_CPUMASK(t) (&((t)->cpus_allowed))
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 14, 0)
#define TASK_STATE(t) ((t)->__state)
#else
#define TASK_STATE(t) ((t)->state)
#endif

static const char *policy_name(unsigned int policy)
{
    switch (policy) {
    case SCHED_NORMAL:   return "SCHED_NORMAL (CFS)";
    case SCHED_FIFO:     return "SCHED_FIFO";
    case SCHED_RR:       return "SCHED_RR";
    case SCHED_BATCH:    return "SCHED_BATCH";
    case SCHED_IDLE:     return "SCHED_IDLE";
#ifdef SCHED_DEADLINE
    case SCHED_DEADLINE: return "SCHED_DEADLINE";
#endif
    default:             return "unknown";
    }
}

static int sched_inspect_show(struct seq_file *m, void *v)
{
    struct task_struct *cur = current;
    char maskbuf[64];

    seq_printf(m, "comm           : %s\n", cur->comm);
    seq_printf(m, "pid / tgid     : %d / %d\n", cur->pid, cur->tgid);
    seq_printf(m, "state          : %ld\n", (long)TASK_STATE(cur));
    seq_printf(m, "policy         : %u (%s)\n",
               cur->policy, policy_name(cur->policy));
    seq_printf(m, "rt_priority    : %u\n", cur->rt_priority);
    seq_printf(m, "static_prio    : %d (nice=%d)\n",
               cur->static_prio, task_nice(cur));
    seq_printf(m, "prio           : %d\n", cur->prio);
    seq_printf(m, "se.on_rq       : %u\n", cur->se.on_rq);
    seq_printf(m, "se.load.weight : %llu\n",
               (unsigned long long)cur->se.load.weight);
    seq_printf(m, "se.vruntime    : %llu ns\n",
               (unsigned long long)cur->se.vruntime);
    seq_printf(m, "se.sum_exec_runtime : %llu ns\n",
               (unsigned long long)cur->se.sum_exec_runtime);
    seq_printf(m, "se.exec_start  : %llu ns\n",
               (unsigned long long)cur->se.exec_start);

    snprintf(maskbuf, sizeof(maskbuf), "%*pbl",
             cpumask_pr_args(TASK_CPUMASK(cur)));
    seq_printf(m, "cpus_allowed   : %s\n", maskbuf);
    return 0;
}

static int sched_inspect_open(struct inode *inode, struct file *file)
{
    return single_open(file, sched_inspect_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops sched_inspect_pops = {
    .proc_open    = sched_inspect_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations sched_inspect_fops = {
    .owner   = THIS_MODULE,
    .open    = sched_inspect_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static struct proc_dir_entry *entry;

static int __init sched_inspect_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("sched_inspect", 0444, NULL, &sched_inspect_pops);
#else
    entry = proc_create("sched_inspect", 0444, NULL, &sched_inspect_fops);
#endif
    if (unlikely(!entry)) {
        pr_err("sched_inspect: proc_create failed\n");
        return -ENOMEM;
    }
    pr_info("sched_inspect: loaded\n");
    return 0;
}

static void __exit sched_inspect_exit(void)
{
    proc_remove(entry);
    pr_info("sched_inspect: unloaded\n");
}

module_init(sched_inspect_init);
module_exit(sched_inspect_exit);