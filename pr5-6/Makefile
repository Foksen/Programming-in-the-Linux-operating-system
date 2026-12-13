TARGET_MODULE := simple-module

ifneq ($(KERNELRELEASE),)
$(TARGET_MODULE)-objs := main.o device_file.o
obj-m := $(TARGET_MODULE).o
else
BUILDSYSTEM_DIR := /lib/modules/$(shell uname -r)/build
MODULE_DIR := $(shell pwd)

.PHONY: all clean load unload
all:
	$(MAKE) -C $(BUILDSYSTEM_DIR) M=$(MODULE_DIR) modules
clean:
	$(MAKE) -C $(BUILDSYSTEM_DIR) M=$(MODULE_DIR) clean
load:
	insmod ./$(TARGET_MODULE).ko
unload:
	rmmod simple_module
endif
