// SPDX-License-Identifier: GPL-2.0
/*
 * page_cache_lab.c — Session 9 Lab 4
 *
 * Exposes /proc/page_cache_lab: inspects the page cache for a file given by
 * the module parameter `path` (default: /etc/hostname).
 *
 * Prints:
 *   - inode->i_ino, inode->i_size
 *   - inode->i_mapping->nrpages
 *   - mapping->host presence, mapping->a_ops presence
 *   - for page indices 0..7: whether find_get_page() found it, and its
 *     page_count() refcount (released via put_page()).
 *
 * Safety:
 *   - kern_path() result is always released with path_put().
 *   - Every page returned by find_get_page() is released with put_page().
 *   - No raw kernel pointers are printed.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/namei.h>
#include <linux/fs.h>
#include <linux/pagemap.h>
#include <linux/mm.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 9 Lab 4: /proc/page_cache_lab - inspect page cache for a file");
MODULE_AUTHOR("Bernard-Mue");

static char *path = "/etc/hostname";
module_param(path, charp, 0444);
MODULE_PARM_DESC(path, "Path of the file to inspect");

static struct proc_dir_entry *entry;

static int page_cache_lab_show(struct seq_file *m, void *v)
{
	struct path kpath;
	struct inode *inode;
	struct address_space *mapping;
	int err;
	int i;

	err = kern_path(path, LOOKUP_FOLLOW, &kpath);
	if (err) {
		seq_printf(m, "kern_path(%s) failed: %d\n", path, err);
		return 0;
	}

	inode = d_inode(kpath.dentry);
	if (!inode) {
		seq_puts(m, "inode is NULL\n");
		path_put(&kpath);
		return 0;
	}

	mapping = inode->i_mapping;
	if (!mapping) {
		seq_puts(m, "inode->i_mapping is NULL\n");
		path_put(&kpath);
		return 0;
	}

	seq_printf(m, "path=%s\n", path);
	seq_printf(m, "i_ino=%lu\n", inode->i_ino);
	seq_printf(m, "i_size=%lld\n", (long long)inode->i_size);
	seq_printf(m, "mapping->nrpages=%lu\n", (unsigned long)mapping->nrpages);
	seq_printf(m, "mapping->host present=%d\n", mapping->host ? 1 : 0);
	seq_printf(m, "mapping->a_ops present=%d\n", mapping->a_ops ? 1 : 0);

	seq_puts(m, "first pages (index -> present? -> page_count):\n");
	for (i = 0; i < 8; i++) {
		struct page *page;

		page = find_get_page(mapping, i);
		if (page) {
			int refcount = page_count(page);
			seq_printf(m, "  page[%d]: present, page_count=%d\n",
				   i, refcount);
			/* Release the reference taken by find_get_page() */
			put_page(page);
		} else {
			seq_printf(m, "  page[%d]: NOT in cache\n", i);
		}
	}

	path_put(&kpath);
	return 0;
}

static int page_cache_lab_open(struct inode *inode, struct file *file)
{
	return single_open(file, page_cache_lab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops page_cache_lab_pops = {
	.proc_open    = page_cache_lab_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};
#else
static const struct file_operations page_cache_lab_fops = {
	.owner   = THIS_MODULE,
	.open    = page_cache_lab_open,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = single_release,
};
#endif

static int __init page_cache_lab_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
	entry = proc_create("page_cache_lab", 0444, NULL, &page_cache_lab_pops);
#else
	entry = proc_create("page_cache_lab", 0444, NULL, &page_cache_lab_fops);
#endif
	if (!entry)
		return -ENOMEM;

	pr_info("page_cache_lab: loaded (default path=%s)\n", path);
	return 0;
}

static void __exit page_cache_lab_exit(void)
{
	proc_remove(entry);
	pr_info("page_cache_lab: unloaded\n");
}

module_init(page_cache_lab_init);
module_exit(page_cache_lab_exit);
