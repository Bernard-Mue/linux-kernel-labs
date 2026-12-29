// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 7 Lab 1: timer_list + mod_timer re-arm + timer_delete_sync/del_timer_sync cleanup");

static struct timer_list my_timer;
static unsigned long start_jiffies;
static int ticks_done;

#define MAX_TICKS  5
#define PERIOD_MS  500

/* Linux 6.15 renamed del_timer_sync() -> timer_delete_sync() */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 15, 0)
#define timer_delete_sync_compat(t) timer_delete_sync(t)
#else
#define timer_delete_sync_compat(t) del_timer_sync(t)
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
static void my_timer_fn(struct timer_list *t)
{
    unsigned long elapsed = jiffies - start_jiffies;
    unsigned int elapsed_ms = jiffies_to_msecs(elapsed);
    (void)t;

    ticks_done++;
    pr_info("timer_lab: tick %d at jiffies=%lu elapsed=%u ms time_after_start=%d\n",
            ticks_done, jiffies, elapsed_ms,
            time_after(jiffies, start_jiffies) ? 1 : 0);

    if (ticks_done < MAX_TICKS) {
        /* Re-arm safely with mod_timer() */
        mod_timer(&my_timer, jiffies + msecs_to_jiffies(PERIOD_MS));
    } else {
        pr_info("timer_lab: finished %d ticks\n", ticks_done);
    }
}
#else
static void my_timer_fn(unsigned long data)
{
    unsigned long elapsed = jiffies - start_jiffies;
    unsigned int elapsed_ms = jiffies_to_msecs(elapsed);
    (void)data;

    ticks_done++;
    pr_info("timer_lab: tick %d at jiffies=%lu elapsed=%u ms time_after_start=%d\n",
            ticks_done, jiffies, elapsed_ms,
            time_after(jiffies, start_jiffies) ? 1 : 0);

    if (ticks_done < MAX_TICKS)
        mod_timer(&my_timer, jiffies + msecs_to_jiffies(PERIOD_MS));
    else
        pr_info("timer_lab: finished %d ticks\n", ticks_done);
}
#endif

static int __init timer_lab_init(void)
{
    start_jiffies = jiffies;
    ticks_done = 0;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
    timer_setup(&my_timer, my_timer_fn, 0);
#else
    init_timer(&my_timer);
    my_timer.function = my_timer_fn;
    my_timer.data = 0;
#endif

    mod_timer(&my_timer, jiffies + msecs_to_jiffies(PERIOD_MS));
    pr_info("timer_lab: loaded (HZ=%d), armed for %d ms\n", HZ, PERIOD_MS);
    return 0;
}

static void __exit timer_lab_exit(void)
{
    timer_delete_sync_compat(&my_timer);
    pr_info("timer_lab: unloaded after %d ticks\n", ticks_done);
}

module_init(timer_lab_init);
module_exit(timer_lab_exit);