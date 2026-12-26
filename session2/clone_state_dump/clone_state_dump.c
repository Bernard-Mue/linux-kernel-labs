// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/rculist.h>
#include <linux/rcupdate.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 2: /proc/clone_state_dump - flags, children, sample tasks");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 14, 0)
#define TASK_STATE(t) ((t)->__state)
#else
#define TASK_STATE(t) ((t)->state)
#endif

static int dump_show(struct seq_file *m, void *v)
{
    struct task_struct *p, *child;
    int shown = 0;

    seq_printf(m,
               "current=%s pid=%d tgid=%d flags=0x%x "
               "PF_FORKNOEXEC=%d PF_EXITING=%d real_parent=%d\n",
               current->comm,
               current->pid,
               current->tgid,
               current->flags,
               !!(current->flags & PF_FORKNOEXEC),
               !!(current->flags & PF_EXITING),
               current->real_parent ? current->real_parent->pid : 0);

    rcu_read_lock();

    seq_puts(m, "children:\n");
    list_for_each_entry_rcu(child, &current->children, sibling) {
        seq_printf(m, "  child=%s pid=%d state=%ld\n",
                   child->comm,
                   child->pid,
                   (long)TASK_STATE(child));
    }

    seq_puts(m, "sample tasks:\n");
    for_each_process(p) {
        if (shown++ >= 10)
            break;
        seq_printf(m, "  task=%s pid=%d tgid=%d parent=%d state=%ld\n",
                   p->comm,
                   p->pid,
                   p->tgid,
                   p->real_parent ? p->real_parent->pid : 0,
                   (long)TASK_STATE(p));
    }

    rcu_read_unlock();
    return 0;
}

static int dump_open(struct inode *inode, struct file *file)
{
    return single_open(file, dump_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops dump_pops = {
    .proc_open    = dump_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations dump_fops = {
    .owner   = THIS_MODULE,
    .open    = dump_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static struct proc_dir_entry *entry;

static int __init dump_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("clone_state_dump", 0444, NULL, &dump_pops);
#else
    entry = proc_create("clone_state_dump", 0444, NULL, &dump_fops);
#endif
    if (unlikely(!entry)) {
        pr_err("clone_state_dump: proc_create failed\n");
        return -ENOMEM;
    }
    pr_info("clone_state_dump: loaded\n");
    return 0;
}

static void __exit dump_exit(void)
{
    proc_remove(entry);
    pr_info("clone_state_dump: unloaded\n");
}

module_init(dump_init);
module_exit(dump_exit);