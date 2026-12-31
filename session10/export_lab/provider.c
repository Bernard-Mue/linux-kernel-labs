// SPDX-License-Identifier: GPL-2.0
/*
 * provider.c — Session 10 Lab 3 (module A)
 *
 * Exports provider_get_value() via EXPORT_SYMBOL_GPL(), making it callable
 * only by GPL-licensed modules.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include "provider.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Bernard-Mue");
MODULE_DESCRIPTION("Session 10 Lab 3: exported symbol provider");

static int base_value = 100;

int provider_get_value(int input)
{
	return base_value + input;
}
EXPORT_SYMBOL_GPL(provider_get_value);

static int __init provider_init(void)
{
	pr_info("provider: loaded (base_value=%d)\n", base_value);
	return 0;
}

static void __exit provider_exit(void)
{
	pr_info("provider: unloaded\n");
}

module_init(provider_init);
module_exit(provider_exit);
