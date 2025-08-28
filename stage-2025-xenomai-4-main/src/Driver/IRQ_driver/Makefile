obj-m += evl_irq_driver.o

export KERNEL_SRC=/home/zokri/Desktop/fareco-xenomai-main/build/tmp/work-shared/raspberrypi4-64/kernel-source

all:
	$(MAKE) -C $(KERNEL_SRC) O=/home/zokri/Desktop/fareco-xenomai-main/build/tmp/work/raspberrypi4_64-poky-linux/linux-evl/6.14/linux-raspberrypi4_64-standard-build M=/home/zokri/stage-2025-xenomai-4/src/Driver/IRQ_driver modules

clean:
	$(MAKE) -C $(KERNEL_SRC) M=$(PWD) clean
