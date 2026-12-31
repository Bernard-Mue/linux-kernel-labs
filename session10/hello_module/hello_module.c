// SPDX-License-Identifier: GPL-2.0
/*
 * hello_module.c — Session 10 Lab 1
 *
 * Minimal Linux kernel module demonstrating module lifecycle:
 *   - module_init() / module_exit()
 *   - __init / __exit section markers
 *   - MODULE_LICENSE / MODULE_AUTHOR / MODULE_DESCRIPTION
 *   - printk() with KERN_ALERT / KERN_INFO
 */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>

static int __init hello_init(void)
{
	printk(KERN_ALERT "I bear a charmed life.\n");
	printk(KERN_INFO "hello_module: loaded (init returned 0)\n");
	return 0;
}

static void __exit hello_exit(void)
{
	printk(KERN_ALERT "Out, out, brief candle!\n");
	printk(KERN_INFO "hello_module: unloaded (exit returned)\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Bernard-Mue");
MODULE_DESCRIPTION("Session 10 Lab 1: minimal Hello, World kernel module");
