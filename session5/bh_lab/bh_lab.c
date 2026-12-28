// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/hardirq.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/kthread.h>
#include <linux/atomic.h>
#include <linux/sched.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 5 Lab 2: tasklet vs workqueue execution context demo");

struct bh_demo {
    struct work_struct my_work;
    struct tasklet_struct my_tasklet;
    atomic_t tasklet_runs;
    atomic_t work_runs;
};

static struct bh_demo demo;
static struct task_struct *trigger_thread;

static void log_context(const char *tag)
{
    pr_info("bh_lab[%s]: in_interrupt=%d in_hardirq=%d in_softirq=%d in_atomic=%d preempt=%d\n",
            tag,
            in_interrupt() ? 1 : 0,
            in_hardirq() ? 1 : 0,
            in_softirq() ? 1 : 0,
            in_atomic() ? 1 : 0,
            preempt_count());
}

static void my_tasklet_fn(unsigned long data)
{
    (void)data;
    log_context("tasklet");
    /* softirq/interrupt context: NO sleeping */
    atomic_inc(&demo.tasklet_runs);
}

static void my_work_fn(struct work_struct *work)
{
    struct bh_demo *d = container_of(work, struct bh_demo, my_work);

    log_context("workqueue");
    /* process context: sleeping is allowed */
    msleep(50);
    atomic_inc(&d->work_runs);
}

static int trigger_fn(void *arg)
{
    (void)arg;

    pr_info("bh_lab: scheduling tasklet and workqueue\n");
    tasklet_schedule(&demo.my_tasklet);
    schedule_work(&demo.my_work);

    /* Stay alive until kthread_stop(): never return early */
    while (!kthread_should_stop())
        msleep_interruptible(100);

    return 0;
}

static int __init bh_lab_init(void)
{
    atomic_set(&demo.tasklet_runs, 0);
    atomic_set(&demo.work_runs, 0);

    tasklet_init(&demo.my_tasklet, my_tasklet_fn, 0);
    INIT_WORK(&demo.my_work, my_work_fn);

    trigger_thread = kthread_run(trigger_fn, NULL, "bh-trigger");
    if (IS_ERR(trigger_thread))
        return PTR_ERR(trigger_thread);

    pr_info("bh_lab: loaded\n");
    return 0;
}

static void __exit bh_lab_exit(void)
{
    if (trigger_thread && !IS_ERR(trigger_thread))
        kthread_stop(trigger_thread);

    tasklet_kill(&demo.my_tasklet);
    cancel_work_sync(&demo.my_work);

    pr_info("bh_lab: unloaded (tasklet_runs=%d work_runs=%d)\n",
            atomic_read(&demo.tasklet_runs), atomic_read(&demo.work_runs));
}

module_init(bh_lab_init);
module_exit(bh_lab_exit);