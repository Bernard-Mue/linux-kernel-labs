// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/rcupdate.h>
#include <linux/slab.h>
#include <linux/atomic.h>
#include <linux/sched.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 6 Lab 4: RCU pointer swap reader/writer demo");

struct rcu_demo {
    int version;
    char tag[32];
};

static struct rcu_demo __rcu *g_cur;
static struct task_struct *writer_task, *reader_task;
static atomic_t read_ok = ATOMIC_INIT(0);

static int writer_fn(void *arg)
{
    int ver = 0;
    (void)arg;

    while (!kthread_should_stop()) {
        struct rcu_demo *new_obj;
        struct rcu_demo *old_obj;

        new_obj = kzalloc(sizeof(*new_obj), GFP_KERNEL);
        if (!new_obj) {
            msleep(100);
            continue;
        }

        new_obj->version = ++ver;
        snprintf(new_obj->tag, sizeof(new_obj->tag), "ver-%d", new_obj->version);

        old_obj = rcu_dereference_protected(g_cur, 1);
        rcu_assign_pointer(g_cur, new_obj);

        pr_info("rcu_lab[writer]: published %s, waiting grace period\n",
                new_obj->tag);
        synchronize_rcu();

        if (old_obj)
            kfree(old_obj);

        msleep(200);
    }

    return 0;
}

static int reader_fn(void *arg)
{
    (void)arg;

    while (!kthread_should_stop()) {
        struct rcu_demo *p;
        int v;
        char tagcopy[32];

        rcu_read_lock();
        p = rcu_dereference(g_cur);
        if (p) {
            v = p->version;
            strscpy(tagcopy, p->tag, sizeof(tagcopy));
        } else {
            v = -1;
            strscpy(tagcopy, "none", sizeof(tagcopy));
        }
        rcu_read_unlock();

        atomic_inc(&read_ok);
        pr_info("rcu_lab[reader]: read version=%d tag=%s (read_ok=%d)\n",
                v, tagcopy, atomic_read(&read_ok));

        msleep(150);
    }

    return 0;
}

static int __init lab_init(void)
{
    struct rcu_demo *init_obj;

    init_obj = kzalloc(sizeof(*init_obj), GFP_KERNEL);
    if (!init_obj)
        return -ENOMEM;

    init_obj->version = 0;
    strscpy(init_obj->tag, "ver-0", sizeof(init_obj->tag));
    rcu_assign_pointer(g_cur, init_obj);

    writer_task = kthread_run(writer_fn, NULL, "rcu-writer");
    if (IS_ERR(writer_task))
        return PTR_ERR(writer_task);

    reader_task = kthread_run(reader_fn, NULL, "rcu-reader");
    if (IS_ERR(reader_task)) {
        kthread_stop(writer_task);
        return PTR_ERR(reader_task);
    }

    pr_info("rcu_lab: loaded\n");
    return 0;
}

static void __exit lab_exit(void)
{
    struct rcu_demo *old;

    if (reader_task && !IS_ERR(reader_task))
        kthread_stop(reader_task);
    if (writer_task && !IS_ERR(writer_task))
        kthread_stop(writer_task);

    synchronize_rcu();
    old = rcu_dereference_protected(g_cur, 1);
    if (old)
        kfree(old);

    pr_info("rcu_lab: unloaded (read_ok=%d)\n", atomic_read(&read_ok));
}

module_init(lab_init);
module_exit(lab_exit);