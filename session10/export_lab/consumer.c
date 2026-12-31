// SPDX-License-Identifier: GPL-2.0
/*
 * consumer.c — Session 10 Lab 3 (module B)
 *
 * Calls provider_get_value(), an EXPORT_SYMBOL_GPL() symbol exported by
 * provider.ko. Must be loaded AFTER provider.ko and must be GPL-licensed.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include "provider.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Bernard-Mue");
MODULE_DESCRIPTION("Session 10 Lab 3: consumer of exported GPL symbol");

static int __init consumer_init(void)
{
	int v = provider_get_value(42);

	pr_info("consumer: provider_get_value(42) = %d\n", v);
	return 0;
}

static void __exit consumer_exit(void)
{
	pr_info("consumer: unloaded\n");
}

module_init(consumer_init);
module_exit(consumer_exit);
