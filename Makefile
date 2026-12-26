# Root Makefile for linux-kernel-labs
# Builds all kernel modules and userspace demos

KDIR ?= /lib/modules/$(shell uname -r)/build

MODULE_DIRS := session1/hello_kernel session1/kstats session2/proc_inspect session2/kthread_lab session2/clone_state_dump
USER_DIRS   := session2/clone_demo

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