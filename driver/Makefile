# Makefile for the driver component of simple-device-driver

# Use the kernel build system
obj-m += simple_device_driver.o

# Specify flags for the module compilation.
EXTRA_CFLAGS+=-I$(CURDIR)
#EXTRA_CFLAGS+=-g -O0

all: modules

modules:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

modules_install:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules_install

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean

# Assume KDIR is passed externally or defined in environment
# Example: export KDIR=/lib/modules/$(shell uname -r)/build
ifndef KDIR
KDIR := /lib/modules/$(shell uname -r)/build
$(warning KDIR not set, using default: $(KDIR))
endif

.PHONY: all modules modules_install clean