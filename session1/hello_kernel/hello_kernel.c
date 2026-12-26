// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/atomic.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("Session 1: Safe Hello Kernel Module with constrained GNU C features");
MODULE_VERSION("1.0");

static atomic_t init_counter = ATOMIC_INIT(0);

/* Small, time-critical helper: static inline */
static inline int validate_magic(int magic)
{
    return magic == 0x4B45524E; /* 'KERN' */
}

static int __init hello_init(void)
{
    int magic = 0x4B45524E;
    int count;

    if (unlikely(!validate_magic(magic))) {
        printk(KERN_ERR "hello_kernel: invalid magic\n");
        return -EINVAL;
    }

    count = atomic_inc_return(&init_counter);
    printk(KERN_INFO "hello_kernel: loaded (count=%d)\n", count);
    return 0;
}

static void __exit hello_exit(void)
{
    printk(KERN_INFO "hello_kernel: unloading (total inits=%d)\n",
           atomic_read(&init_counter));
}

module_init(hello_init);
module_exit(hello_exit);