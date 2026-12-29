// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 7 combined lab: jiffies + timer_list + kzalloc + get_zeroed_page");

static struct timer_list my_timer;
static unsigned long timer_fired_jiffies;
static int timer_fired;
static struct proc_dir_entry *entry;

/* Linux 6.15 renamed del_timer_sync() -> timer_delete_sync() */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 15, 0)
#define timer_delete_sync_compat(t) timer_delete_sync(t)
#else
#define timer_delete_sync_compat(t) del_timer_sync(t)
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
static void my_timer_fn(struct timer_list *t)
{
    (void)t;
    timer_fired_jiffies = jiffies;
    timer_fired = 1;
    pr_info("time_mem_lab: timer fired at jiffies=%lu\n", jiffies);
}
#else
static void my_timer_fn(unsigned long data)
{
    (void)data;
    timer_fired_jiffies = jiffies;
    timer_fired = 1;
    pr_info("time_mem_lab: timer fired at jiffies=%lu\n", jiffies);
}
#endif

static int time_mem_lab_show(struct seq_file *m, void *v)
{
    unsigned long start, target, elapsed;
    unsigned int elapsed_ms;
    long ret;
    char *kbuf;
    unsigned long zpage;

    seq_printf(m, "HZ=%d USER_HZ=%d jiffies=%lu jiffies_to_clock_t=%lu\n",
               (int)HZ, (int)USER_HZ, jiffies, jiffies_to_clock_t(jiffies));
    seq_printf(m, "sizeof(struct page)=%zu sizeof(unsigned long)=%zu\n",
               sizeof(struct page), sizeof(unsigned long));

    /* 1. jiffies timeout check with schedule_timeout */
    start  = jiffies;
    target = jiffies + HZ / 10;

    set_current_state(TASK_INTERRUPTIBLE);
    ret = schedule_timeout(HZ / 10);

    elapsed = jiffies - start;
    elapsed_ms = jiffies_to_msecs(elapsed);
    seq_printf(m, "scheduled sleep HZ/10 -> ret=%ld elapsed=%u ms time_after_target=%d\n",
               ret, elapsed_ms,
               time_after(jiffies, target) ? 1 : 0);

    /* 2. kzalloc: zero-initialized kernel buffer */
    kbuf = kzalloc(64, GFP_KERNEL);
    if (kbuf) {
        seq_printf(m, "kzalloc(64) ok first_byte_zero=%d\n",
                   kbuf[0] == 0 ? 1 : 0);
        kfree(kbuf);
    } else {
        seq_puts(m, "kzalloc(64) failed\n");
    }

    /* 3. get_zeroed_page */
    zpage = get_zeroed_page(GFP_KERNEL);
    if (zpage) {
        seq_printf(m, "get_zeroed_page ok first_byte_zero=%d\n",
                   *((unsigned char *)zpage) == 0 ? 1 : 0);
        free_page(zpage);
    } else {
        seq_puts(m, "get_zeroed_page failed\n");
    }

    /* 4. timer status (fired before read, so compute delta safely) */
    if (timer_fired) {
        seq_printf(m, "timer_fired=1 (fired %lu jiffies before read; time_after_start=%d)\n",
                   start - timer_fired_jiffies,
                   time_after(start, timer_fired_jiffies) ? 1 : 0);
    } else {
        seq_puts(m, "timer_fired=0\n");
    }

    return 0;
}

static int time_mem_lab_open(struct inode *i, struct file *f)
{
    return single_open(f, time_mem_lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops time_mem_lab_pops = {
    .proc_open    = time_mem_lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations time_mem_lab_fops = {
    .owner   = THIS_MODULE,
    .open    = time_mem_lab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init time_mem_lab_init(void)
{
    timer_fired = 0;
    timer_fired_jiffies = 0;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
    timer_setup(&my_timer, my_timer_fn, 0);
#else
    init_timer(&my_timer);
    my_timer.function = my_timer_fn;
    my_timer.data = 0;
#endif

    mod_timer(&my_timer, jiffies + msecs_to_jiffies(200));

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    entry = proc_create("time_mem_lab", 0444, NULL, &time_mem_lab_pops);
#else
    entry = proc_create("time_mem_lab", 0444, NULL, &time_mem_lab_fops);
#endif
    if (!entry) {
        timer_delete_sync_compat(&my_timer);
        return -ENOMEM;
    }

    pr_info("time_mem_lab: loaded (HZ=%d)\n", HZ);
    return 0;
}

static void __exit time_mem_lab_exit(void)
{
    proc_remove(entry);
    timer_delete_sync_compat(&my_timer);
    pr_info("time_mem_lab: unloaded\n");
}

module_init(time_mem_lab_init);
module_exit(time_mem_lab_exit);