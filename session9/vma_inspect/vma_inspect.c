// SPDX-License-Identifier: GPL-2.0
/*
 * vma_inspect.c — Session 9 Lab 1
 *
 * Read-only /proc/vma_inspect: dumps mm_struct fields and the VMA list of
 * the calling process (current).
 *
 * Output is bounded to the first 64 VMAs. No raw kernel pointers are
 * printed — only VMA ranges (already visible via /proc/self/maps) and the
 * basename of any mapped file.
 *
 * Note on kernel versions:
 *   Linux 6.1 removed the VMA linked list (mm->mmap / vma->vm_next) in
 *   favour of the maple tree (mm->mm_mt). We use VMA_ITERATOR/for_each_vma
 *   on >= 6.1 and the old mm->mmap walk on older kernels.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/mm.h>
#include <linux/mm.h>
#include <linux/mm_types.h>
#include <linux/maple_tree.h>
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/stringify.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 9 Lab 1: /proc/vma_inspect - mm_struct and VMA dump for current");
MODULE_AUTHOR("Bernard-Mue");

#define MAX_VMAS 64

/* mmap_sem was renamed to mmap_lock in Linux 5.8. */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 8, 0)
#define mmap_read_lock_compat(mm)    mmap_read_lock(mm)
#define mmap_read_unlock_compat(mm)  mmap_read_unlock(mm)
#else
#define mmap_read_lock_compat(mm)    down_read(&(mm)->mmap_sem)
#define mmap_read_unlock_compat(mm)  up_read(&(mm)->mmap_sem)
#endif

static struct proc_dir_entry *entry;

static void vma_prot_str(unsigned long flags, char *buf, size_t len)
{
	char r = (flags & VM_READ)   ? 'r' : '-';
	char w = (flags & VM_WRITE)  ? 'w' : '-';
	char x = (flags & VM_EXEC)   ? 'x' : '-';
	char s = (flags & VM_SHARED) ? 's' : 'p';

#ifdef VM_RESERVED
	snprintf(buf, len, "%c%c%c%c%s%s%s%s%s%s%s",
		 r, w, x, s,
		 (flags & VM_GROWSDOWN) ? " gd" : "",
		 (flags & VM_IO)        ? " io" : "",
		 (flags & VM_LOCKED)    ? " lk" : "",
		 (flags & VM_DONTCOPY)  ? " dc" : "",
		 (flags & VM_RESERVED)  ? " res" : "",
		 (flags & VM_SEQ_READ)  ? " seq" : "",
		 (flags & VM_RAND_READ) ? " rand" : "");
#else
	snprintf(buf, len, "%c%c%c%c%s%s%s%s%s%s",
		 r, w, x, s,
		 (flags & VM_GROWSDOWN) ? " gd" : "",
		 (flags & VM_IO)        ? " io" : "",
		 (flags & VM_LOCKED)    ? " lk" : "",
		 (flags & VM_DONTCOPY)  ? " dc" : "",
		 (flags & VM_SEQ_READ)  ? " seq" : "",
		 (flags & VM_RAND_READ) ? " rand" : "");
#endif
}

static void print_vma(struct seq_file *m, struct vm_area_struct *vma)
{
	const char *fname = "(anon)";
	char protbuf[64];

	if (vma->vm_file && vma->vm_file->f_path.dentry)
		fname = vma->vm_file->f_path.dentry->d_name.name;

	vma_prot_str(vma->vm_flags, protbuf, sizeof(protbuf));

	seq_printf(m, "%012lx-%012lx  %-20s  %012lx  %s\n",
		   vma->vm_start, vma->vm_end, protbuf,
		   (unsigned long)vma->vm_pgoff, fname);
}

static int vma_inspect_show(struct seq_file *m, void *v)
{
	struct mm_struct *mm = current->mm;
	struct vm_area_struct *vma;
	int count = 0;
	int map_count;

	if (!mm) {
		seq_puts(m, "current has no mm_struct (kernel thread)\n");
		return 0;
	}

	mmap_read_lock_compat(mm);

	seq_printf(m, "comm=%s pid=%d tgid=%d\n",
		   current->comm, current->pid, current->tgid);
	seq_printf(m, "mm_users=%d mm_count=%d map_count=%d pgd=%s\n",
		   atomic_read(&mm->mm_users),
		   atomic_read(&mm->mm_count),
		   mm->map_count,
		   mm->pgd ? "present" : "NULL");
	seq_printf(m, "start_code=%lx end_code=%lx\n",
		   mm->start_code, mm->end_code);
	seq_printf(m, "start_data=%lx end_data=%lx\n",
		   mm->start_data, mm->end_data);
	seq_printf(m, "start_brk=%lx brk=%lx\n",
		   mm->start_brk, mm->brk);
	seq_printf(m, "start_stack=%lx\n", mm->start_stack);
	seq_printf(m, "total_vm=%lu pages (%lu KiB)\n",
		   mm->total_vm, mm->total_vm << (PAGE_SHIFT - 10));

	seq_puts(m, "\n=== VMAs (first " __stringify(MAX_VMAS) ") ===\n");
	seq_puts(m, "start-end              perms                 pgoff         file\n");

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
	{
		VMA_ITERATOR(vmi, mm, 0);

		for_each_vma(vmi, vma) {
			if (count >= MAX_VMAS)
				break;
			print_vma(m, vma);
			count++;
		}
	}
#else
	for (vma = mm->mmap; vma && count < MAX_VMAS; vma = vma->vm_next) {
		print_vma(m, vma);
		count++;
	}
#endif

	map_count = mm->map_count;
	mmap_read_unlock_compat(mm);

	seq_printf(m, "\n(shown %d of %d VMAs)\n", count, map_count);
	return 0;
}

static int vma_inspect_open(struct inode *inode, struct file *file)
{
	return single_open(file, vma_inspect_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops vma_inspect_pops = {
	.proc_open    = vma_inspect_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};
#else
static const struct file_operations vma_inspect_fops = {
	.owner   = THIS_MODULE,
	.open    = vma_inspect_open,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = single_release,
};
#endif

static int __init vma_inspect_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
	entry = proc_create("vma_inspect", 0444, NULL, &vma_inspect_pops);
#else
	entry = proc_create("vma_inspect", 0444, NULL, &vma_inspect_fops);
#endif
	if (!entry)
		return -ENOMEM;

	pr_info("vma_inspect: loaded\n");
	return 0;
}

static void __exit vma_inspect_exit(void)
{
	proc_remove(entry);
	pr_info("vma_inspect: unloaded\n");
}

module_init(vma_inspect_init);
module_exit(vma_inspect_exit);
