obj-m += nl_chardev.o
KDIR ?= /lib/modules/$(shell uname -r)/build
all: ; $(MAKE) -C $(KDIR) M=$(PWD) CC=x86_64-linux-gnu-gcc-12 modules
clean: ; $(MAKE) -C $(KDIR) M=$(PWD) CC=x86_64-linux-gnu-gcc-12 clean
