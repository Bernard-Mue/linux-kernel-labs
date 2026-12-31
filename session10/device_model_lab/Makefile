obj-m += device_model_lab.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load:
	sudo insmod device_model_lab.ko

unload:
	sudo rmmod device_model_lab

reload: unload load

.PHONY: all clean load unload reload
