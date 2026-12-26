// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/thread_info.h>
#include <linux/rcupdate.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 2: Read-only /proc/proc_inspect (current, thread_info alignment, task list)");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 14, 0)
#define TASK_STATE(t) ((t)->__state)
#else
#define TASK_STATE(t) ((t)->state)
#endif

static struct proc_dir_entry *entry;

static int proc_inspect_show(struct seq_file *m, void *v)
{
    struct task_struct *cur = current;
    unsigned long ti_addr = (unsigned long)task_thread_info(cur);
    unsigned long stack_page = (unsigned long)task_stack_page(cur);
    unsigned long total = 0;

    seq_printf(m, "=== current ===\n");
    seq_printf(m, "comm           : %s\n", cur->comm);
    seq_printf(m, "pid / tgid     : %d / %d\n", cur->pid, cur->tgid);
    seq_printf(m, "real_parent    : pid=%d comm=%s\n",
               cur->real_parent ? cur->real_parent->pid : 0,
               cur->real_parent ? cur->real_parent->comm : "none");
    seq_printf(m, "state          : %ld\n", (long) TASK_STATE(cur));
    seq_printf(m, "flags          : 0x%x (PF_EXITING=%d PF_FORKNOEXEC=%d)\n",
               cur->flags,
               !!(cur->flags & PF_EXITING),
               !!(cur->flags & PF_FORKNOEXEC));
    seq_printf(m, "mm_is_null     : %s\n", cur->mm == NULL ? "yes (kernel thread)" : "no (user process)");
    seq_printf(m, "stack_page_low : 0x%lx (aligned if 0)\n", stack_page & 0xfffUL);
    seq_printf(m, "ti_low_bits    : 0x%lx (thread_info->stack delta)\n",
               (ti_addr - stack_page) & 0xfffUL);

    rcu_read_lock();
    {
        struct task_struct *p;
        for_each_process(p) {
            total++;
        }
    }
    rcu_read_unlock();

    seq_printf(m, "total_tasks    : %lu\n", total);
    return 0;
}

static int proc_inspect_open(struct inode *inode, struct file *file)
{
    return single_open(file, proc_inspect_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_inspect_pops = {
    .proc_open    = proc_inspect_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations proc_inspect_fops = {
    .owner   = THIS_MODULE,
    .open    = proc_inspect_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init proc_inspect_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("proc_inspect", 0444, NULL, &proc_inspect_pops);
#else
    entry = proc_create("proc_inspect", 0444, NULL, &proc_inspect_fops);
#endif
    if (unlikely(!entry)) {
        pr_err("proc_inspect: failed to create /proc/proc_inspect\n");
        return -ENOMEM;
    }
    pr_info("proc_inspect: loaded\n");
    return 0;
}

static void __exit proc_inspect_exit(void)
{
    proc_remove(entry);
    pr_info("proc_inspect: unloaded\n");
}

module_init(proc_inspect_init);
module_exit(proc_inspect_exit);