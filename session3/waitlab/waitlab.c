// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/wait.h>
#include <linux/sched/signal.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/atomic.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 3 Lab: race-free wait queue + TASK_INTERRUPTIBLE wakeup");

static DECLARE_WAIT_QUEUE_HEAD(waitlab_wq);
static atomic_t event_ready = ATOMIC_INIT(0);
static struct task_struct *waker;

static int waker_fn(void *arg)
{
    (void)arg;
    while (!kthread_should_stop()) {
        msleep_interruptible(2000);
        if (kthread_should_stop())
            break;
        atomic_set(&event_ready, 1);
        wake_up_interruptible(&waitlab_wq);
        pr_info("waitlab: waker set event_ready=1 and woke waiters\n");
    }
    return 0;
}

static int waitlab_show(struct seq_file *m, void *v)
{
    DEFINE_WAIT(wait);
    bool interrupted = false;

    while (!atomic_read(&event_ready)) {
        prepare_to_wait(&waitlab_wq, &wait, TASK_INTERRUPTIBLE);
        if (signal_pending(current)) {
            interrupted = true;
            break;
        }
        schedule();
    }
    finish_wait(&waitlab_wq, &wait);

    if (interrupted) {
        seq_printf(m, "waitlab: interrupted by signal (pid=%d comm=%s)\n",
                   current->pid, current->comm);
    } else {
        atomic_set(&event_ready, 0);
        seq_printf(m, "waitlab: woken by waker (pid=%d comm=%s)\n",
                   current->pid, current->comm);
    }
    return 0;
}

static int waitlab_open(struct inode *inode, struct file *file)
{
    return single_open(file, waitlab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops waitlab_pops = {
    .proc_open    = waitlab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations waitlab_fops = {
    .owner   = THIS_MODULE,
    .open    = waitlab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static struct proc_dir_entry *entry;

static int __init waitlab_init(void)
{
    atomic_set(&event_ready, 0);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("waitlab", 0444, NULL, &waitlab_pops);
#else
    entry = proc_create("waitlab", 0444, NULL, &waitlab_fops);
#endif
    if (!entry)
        return -ENOMEM;

    waker = kthread_run(waker_fn, NULL, "waitlab-waker");
    if (IS_ERR(waker)) {
        proc_remove(entry);
        return PTR_ERR(waker);
    }

    pr_info("waitlab: loaded\n");
    return 0;
}

static void __exit waitlab_exit(void)
{
    if (waker && !IS_ERR(waker))
        kthread_stop(waker);
    proc_remove(entry);
    pr_info("waitlab: unloaded\n");
}

module_init(waitlab_init);
module_exit(waitlab_exit);