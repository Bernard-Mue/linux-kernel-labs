obj-m += provider.o
obj-m += consumer.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load:
	sudo insmod provider.ko
	sudo insmod consumer.ko

unload:
	sudo rmmod consumer 2>/dev/null || true
	sudo rmmod provider 2>/dev/null || true

reload: unload load

.PHONY: all clean load unload reload
