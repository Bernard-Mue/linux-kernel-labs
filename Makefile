# Root Makefile for linux-kernel-labs
# Builds all kernel modules and userspace demos across Sessions 1-10

KDIR ?= /lib/modules/$(shell uname -r)/build

MODULE_DIRS := \
	session1/hello_kernel \
	session1/kstats \
	session2/proc_inspect \
	session2/kthread_lab \
	session2/clone_state_dump \
	session3/sched_inspect \
	session3/cfs_ratio \
	session3/waitlab \
	session4/list_lab \
	session4/kfifo_idr_lab \
	session4/rbtree_lab \
	session4/safe_copy_lab \
	session5/ctx_inspect \
	session5/bh_lab \
	session6/spinlock_lab \
	session6/rcu_lab \
	session7/timer_lab \
	session7/gfp_lab \
	session7/slab_lab \
	session7/time_mem_lab \
	session8/vfs_inspect \
	session8/char_lab \
	session8/vfs_walk \
	session9/vma_inspect \
	session9/page_cache_lab \
	session10/hello_module \
	session10/params_lab \
	session10/export_lab \
	session10/device_model_lab

USER_DIRS := \
	session2/clone_demo \
	session3/sched_demo \
	session4/syscall_abi_demo \
	session6/irq_view \
	session7/sysinfo_view \
	session8/vfs_dump \
	session9/mmap_lab \
	session9/pagecache_lab

all:
	@for d in $(MODULE_DIRS); do \
		echo "==> Building $$d"; \
		$(MAKE) -C $$d KDIR=$(KDIR) || exit 1; \
	done
	@for d in $(USER_DIRS); do \
		echo "==> Building $$d"; \
		$(MAKE) -C $$d || exit 1; \
	done

clean:
	@for d in $(MODULE_DIRS) $(USER_DIRS); do \
		echo "==> Cleaning $$d"; \
		$(MAKE) -C $$d clean || true; \
	done

.PHONY: all clean
