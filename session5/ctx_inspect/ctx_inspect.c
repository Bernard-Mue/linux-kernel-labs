// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/preempt.h>
#include <linux/irqflags.h>
#include <linux/interrupt.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 5 Lab 1: /proc/ctx_inspect - execution context detector");

static struct proc_dir_entry *entry;

static int ctx_inspect_show(struct seq_file *m, void *v)
{
    seq_printf(m, "comm            : %s\n", current->comm);
    seq_printf(m, "pid / tgid      : %d / %d\n", current->pid, current->tgid);
    seq_printf(m, "in_interrupt()  : %d\n", in_interrupt() ? 1 : 0);
    seq_printf(m, "in_hardirq()    : %d\n", in_hardirq() ? 1 : 0);
    seq_printf(m, "in_softirq()    : %d\n", in_softirq() ? 1 : 0);
    seq_printf(m, "in_atomic()     : %d\n", in_atomic() ? 1 : 0);
    seq_printf(m, "preempt_count() : %d\n", preempt_count());
    seq_printf(m, "irqs_disabled() : %d\n", irqs_disabled() ? 1 : 0);
    return 0;
}

static int ctx_inspect_open(struct inode *i, struct file *f)
{
    return single_open(f, ctx_inspect_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops ctx_inspect_pops = {
    .proc_open    = ctx_inspect_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations ctx_inspect_fops = {
    .owner   = THIS_MODULE,
    .open    = ctx_inspect_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init ctx_inspect_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("ctx_inspect", 0444, NULL, &ctx_inspect_pops);
#else
    entry = proc_create("ctx_inspect", 0444, NULL, &ctx_inspect_fops);
#endif
    if (unlikely(!entry)) {
        pr_err("ctx_inspect: proc_create failed\n");
        return -ENOMEM;
    }
    pr_info("ctx_inspect: loaded\n");
    return 0;
}

static void __exit ctx_inspect_exit(void)
{
    proc_remove(entry);
    pr_info("ctx_inspect: unloaded\n");
}

module_init(ctx_inspect_init);
module_exit(ctx_inspect_exit);