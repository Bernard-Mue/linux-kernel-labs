// SPDX-License-Identifier: GPL-2.0
/*
 * params_lab.c — Session 10 Lab 2
 *
 * Demonstrates module parameters and their sysfs exposure:
 *   - module_param()        (bool, int, charp)
 *   - module_param_string() (fixed-size char array)
 *   - module_param_array()  (int array with count)
 *   - module_param_named()  (renamed parameter)
 *   - perm modes (0644 = root-writable, world-readable)
 *
 * Parameters appear under /sys/module/params_lab/parameters/.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/moduleparam.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Bernard-Mue");
MODULE_DESCRIPTION("Session 10 Lab 2: module parameters and sysfs exposure");

static bool enable_debug = false;
module_param(enable_debug, bool, 0644);
MODULE_PARM_DESC(enable_debug, "Enable debug output (default: false)");

static int verbosity = 1;
module_param(verbosity, int, 0644);
MODULE_PARM_DESC(verbosity, "Verbosity level 0-3 (default: 1)");

static char *label = "hello";
module_param(label, charp, 0644);
MODULE_PARM_DESC(label, "Label string (default: hello)");

static char species[64] = "lupus";
module_param_string(species, species, sizeof(species), 0644);
MODULE_PARM_DESC(species, "Species name (default: lupus)");

static int magic[4] = { 1, 2, 3, 4 };
static int nr_magic = 4;
module_param_array(magic, int, &nr_magic, 0644);
MODULE_PARM_DESC(magic, "Array of up to 4 magic numbers");

/* External name "maximum_line_test" maps to internal max_test */
static unsigned int max_test = 100;
module_param_named(maximum_line_test, max_test, uint, 0644);
MODULE_PARM_DESC(maximum_line_test, "Maximum test value (default: 100)");

static int __init params_lab_init(void)
{
	int i;

	pr_info("params_lab: enable_debug=%d verbosity=%d label='%s' species='%s' max_test=%u\n",
		enable_debug, verbosity, label, species, max_test);
	pr_info("params_lab: nr_magic=%d\n", nr_magic);
	for (i = 0; i < nr_magic && i < 4; i++)
		pr_info("params_lab: magic[%d]=%d\n", i, magic[i]);

	return 0;
}

static void __exit params_lab_exit(void)
{
	pr_info("params_lab: unloaded (verbosity=%d max_test=%u)\n",
		verbosity, max_test);
}

module_init(params_lab_init);
module_exit(params_lab_exit);
