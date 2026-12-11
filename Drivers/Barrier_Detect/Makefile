KERNEL_PATH := /home/lqf/Linux/linux-imx/

DRIVER_PATH := $(shell pwd)
OBJ_NAME	:= BarrierDetect_driver

DEPEND_OBJS	:= 
				
CORE_OBJ	:= barrier_detect.o

$(OBJ_NAME)-objs := $(DEPEND_OBJS) $(CORE_OBJ)
obj-m := $(OBJ_NAME).o

EXTRA_CFLAGS = -I$(DRIVER_PATH)/Inc

.PHONY: driver clean

driver:
	$(MAKE) -C $(KERNEL_PATH) M=$(DRIVER_PATH) modules EXTRA_CFLAGS="$(EXTRA_CFLAGS)"
	cp $(DRIVER_PATH)/*.ko /home/lqf/nfsroot/rootfs/lib/modules/6.18.37 -f

clean:
	rm *.mod.* *.o.* *.o .*.*.* *.symvers *.order -rf
	$(MAKE) -C $(KERNEL_PATH) M=$(DRIVER_PATH) clean
	
