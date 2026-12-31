obj-m += params_lab.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load:
	sudo insmod params_lab.ko

unload:
	sudo rmmod params_lab

reload: unload load

.PHONY: all clean load unload reload
