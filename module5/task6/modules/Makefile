obj-m += nf.o

KDIR := /lib/modules/$(shell uname -r)/build

.PHONY: all clean

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) CC=x86_64-linux-gnu-gcc-12 modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) CC=x86_64-linux-gnu-gcc-12 clean
