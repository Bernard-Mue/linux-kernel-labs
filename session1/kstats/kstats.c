// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/atomic.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 1: Read-only /proc/kstats exposing safe portability telemetry");

static struct proc_dir_entry *kstats_entry;
static atomic64_t read_counter = ATOMIC64_INIT(0);

static int kstats_show(struct seq_file *m, void *v)
{
    u64 reads = atomic64_inc_return(&read_counter);

    seq_printf(m, "kernel_release: %s\n", utsname()->release);
    seq_printf(m, "pointer_width_bits: %u\n", (unsigned int)(sizeof(void *) * 8));
    seq_printf(m, "endianness: %s\n",
#if defined(__LITTLE_ENDIAN)
               "little"
#elif defined(__BIG_ENDIAN)
               "big"
#else
               "unknown"
#endif
    );
    seq_printf(m, "read_count: %llu\n", reads);
    return 0;
}

static int kstats_open(struct inode *inode, struct file *file)
{
    return single_open(file, kstats_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops kstats_pops = {
    .proc_open    = kstats_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations kstats_fops = {
    .owner   = THIS_MODULE,
    .open    = kstats_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init kstats_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    kstats_entry = proc_create("kstats", 0444, NULL, &kstats_pops);
#else
    kstats_entry = proc_create("kstats", 0444, NULL, &kstats_fops);
#endif
    if (unlikely(!kstats_entry)) {
        pr_err("kstats: failed to create /proc/kstats\n");
        return -ENOMEM;
    }
    pr_info("kstats: /proc/kstats registered\n");
    return 0;
}

static void __exit kstats_exit(void)
{
    proc_remove(kstats_entry);
    pr_info("kstats: unloaded (reads=%lld)\n", atomic64_read(&read_counter));
}

module_init(kstats_init);
module_exit(kstats_exit);