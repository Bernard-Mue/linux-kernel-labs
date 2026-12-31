// SPDX-License-Identifier: GPL-2.0
/*
 * device_model_lab.c — Session 10 Lab 4
 *
 * Demonstrates the Linux device model & sysfs:
 *   - kobject hierarchy under /sys/kernel/device_model_lab/
 *   - child kobject (/sys/kernel/device_model_lab/child/)
 *   - kobj_attribute with show()/store()
 *   - one-value-per-file rule + sysfs_emit()
 *   - attribute group create/remove + kobject_put() teardown
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/string.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Bernard-Mue");
MODULE_DESCRIPTION("Session 10 Lab 4: kobject, sysfs attributes, device model basics");

static struct kobject *root_kobj;
static struct kobject *child_kobj;

static int counter = 1;
static char greeting[64] = "hello-sysfs";

static ssize_t counter_show(struct kobject *kobj,
			    struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", counter);
}

static ssize_t counter_store(struct kobject *kobj,
			     struct kobj_attribute *attr,
			     const char *buf, size_t count)
{
	int val;

	if (kstrtoint(buf, 10, &val) != 0)
		return -EINVAL;
	if (val < 0)
		return -EINVAL;

	counter = val;
	pr_info("device_model_lab: counter set to %d\n", counter);
	return count;
}

static ssize_t greeting_show(struct kobject *kobj,
			     struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%s\n", greeting);
}

static ssize_t greeting_store(struct kobject *kobj,
			      struct kobj_attribute *attr,
			      const char *buf, size_t count)
{
	size_t len = count;

	if (len > 0 && buf[len - 1] == '\n')
		len--;
	if (len >= sizeof(greeting))
		len = sizeof(greeting) - 1;

	memcpy(greeting, buf, len);
	greeting[len] = '\0';
	pr_info("device_model_lab: greeting set to '%s'\n", greeting);
	return count;
}

static struct kobj_attribute counter_attr = __ATTR(counter, 0644,
						   counter_show, counter_store);
static struct kobj_attribute greeting_attr = __ATTR(greeting, 0644,
						    greeting_show, greeting_store);

static struct attribute *root_attrs[] = {
	&counter_attr.attr,
	&greeting_attr.attr,
	NULL,
};

static const struct attribute_group root_group = {
	.attrs = root_attrs,
};

static ssize_t child_id_show(struct kobject *kobj,
			     struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "child-42\n");
}

static struct kobj_attribute child_id_attr = __ATTR(id, 0444,
						    child_id_show, NULL);

static struct attribute *child_attrs[] = {
	&child_id_attr.attr,
	NULL,
};

static const struct attribute_group child_group = {
	.attrs = child_attrs,
};

static int __init device_model_lab_init(void)
{
	int ret;

	root_kobj = kobject_create_and_add("device_model_lab", kernel_kobj);
	if (!root_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(root_kobj, &root_group);
	if (ret) {
		kobject_put(root_kobj);
		return ret;
	}

	child_kobj = kobject_create_and_add("child", root_kobj);
	if (!child_kobj) {
		sysfs_remove_group(root_kobj, &root_group);
		kobject_put(root_kobj);
		return -ENOMEM;
	}

	ret = sysfs_create_group(child_kobj, &child_group);
	if (ret) {
		kobject_put(child_kobj);
		sysfs_remove_group(root_kobj, &root_group);
		kobject_put(root_kobj);
		return ret;
	}

	pr_info("device_model_lab: loaded (/sys/kernel/device_model_lab/)\n");
	return 0;
}

static void __exit device_model_lab_exit(void)
{
	/*
	 * Drop child first (parent holds a reference while child exists),
	 * remove attribute groups before dropping the last kobject refs.
	 */
	if (child_kobj) {
		sysfs_remove_group(child_kobj, &child_group);
		kobject_put(child_kobj);
		child_kobj = NULL;
	}
	if (root_kobj) {
		sysfs_remove_group(root_kobj, &root_group);
		kobject_put(root_kobj);
		root_kobj = NULL;
	}

	pr_info("device_model_lab: unloaded\n");
}

module_init(device_model_lab_init);
module_exit(device_model_lab_exit);
