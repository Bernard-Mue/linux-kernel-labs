obj-m += page_cache_lab.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load:
	sudo insmod page_cache_lab.ko path=$(PATH_FILE)

unload:
	sudo rmmod page_cache_lab

.PHONY: all clean load unload
