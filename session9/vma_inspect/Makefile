obj-m += vma_inspect.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load:
	sudo insmod vma_inspect.ko

unload:
	sudo rmmod vma_inspect

reload: unload load

.PHONY: all clean load unload reload
