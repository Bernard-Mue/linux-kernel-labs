// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/atomic.h>
#include <linux/sched.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 2: Kernel thread lifecycle demo");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 14, 0)
#define TASK_STATE(t) ((t)->__state)
#else
#define TASK_STATE(t) ((t)->state)
#endif

static struct task_struct *worker_task;
static atomic64_t heartbeats = ATOMIC64_INIT(0);

static int worker_fn(void *data)
{
    (void)data;
    pr_info("kthread_lab[%s]: started pid=%d mm_is_null=%s\n",
            current->comm, current->pid,
            current->mm == NULL ? "yes" : "no");

    if (current->mm != NULL)
        pr_warn("kthread_lab: unexpected mm pointer!\n");

    while (!kthread_should_stop()) {
        u64 n = atomic64_inc_return(&heartbeats);
        if ((n % 5) == 1)
            pr_info("kthread_lab: heartbeat=%llu state=%ld\n",
                    n, (long)TASK_STATE(current));
        msleep_interruptible(500);
    }

    pr_info("kthread_lab[%s]: stopping cleanly (heartbeats=%lld)\n",
            current->comm, atomic64_read(&heartbeats));
    return 0;
}

static int __init kthread_lab_init(void)
{
    worker_task = kthread_run(worker_fn, NULL, "openpace-kworker");
    if (IS_ERR(worker_task)) {
        pr_err("kthread_lab: kthread_run failed (%ld)\n", PTR_ERR(worker_task));
        return PTR_ERR(worker_task);
    }
    pr_info("kthread_lab: created %s pid=%d\n",
            worker_task->comm, worker_task->pid);
    return 0;
}

static void __exit kthread_lab_exit(void)
{
    if (worker_task && !IS_ERR(worker_task)) {
        kthread_stop(worker_task);
        pr_info("kthread_lab: worker reaped (heartbeats=%lld)\n",
                atomic64_read(&heartbeats));
    }
}

module_init(kthread_lab_init);
module_exit(kthread_lab_exit);