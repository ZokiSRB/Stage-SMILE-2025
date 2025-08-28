Yocto Build for Xenomai 4 with Linux 6.14 Kernel on Raspberry Pi 4

To build a Yocto image with Xenomai 4 and the 6.14 kernel for Raspberry Pi 4, follow these steps:
1. Clone the required repositories

Clone the following repositories:

    git clone https://github.com/openembedded/meta-openembedded.git
    git clone https://git.yoctoproject.org/git/meta-raspberrypi
    git clone git://git.yoctoproject.org/poky 

2. Switch to the correct Yocto branch

Make sure to switch to the scarthgap branch on every directory cloned:

    git switch scarthgap

3. Initialize the build environment

After cloning, initialize the build environment:

    source poky/oe-init-build-env

4. Add required layers

Add the following layers to your build environment:

    bitbake-layers add-layer meta-xenomai4/
    bitbake-layers add-layer meta-raspberrypi/
    bitbake-layers add-layer meta-openembedded/meta-oe/

5. Configure local.conf

Go to the build/conf/ directory and edit the local.conf file to customize it for the Raspberry Pi 4:

Set the target machine:
    MACHINE ??= "raspberrypi4-64"

Add the following at the end of the file:

    PREFERRED_PROVIDER_virtual/kernel:raspberrypi4-64 = "linux-evl"
    PREFERRED_VERSION_linux-evl:raspberrypi4-64 = "6.14"
    IMAGE_INSTALL:append = " libevl rt-tests kernel-modules libgcc openssh"
    KERNEL_DEVICETREE = " \
        broadcom/bcm2711-rpi-4-b.dtb \
        broadcom/bcm2711-rpi-400.dtb \
        broadcom/bcm2711-rpi-cm4-io.dtb \
    "
    IMAGE_FSTYPES += 'wic wic.bmap'
    ENABLE_UART='1'
    SERIAL_CONSOLES ?= '115200;ttyS1'
    CMDLINE_SERIAL = 'console=ttyS1,115200'
    do_kernel_configcheck[noexec]="1"

6. Build the image

You can now start the build process:

    bitbake core-image-minimal

7. Flash the Image to the SD Card

Once the build is successful, navigate to the deployment directory:

    cd tmp/deploy/images/raspberrypi4-64/

Then flash the image to a microSD card using bmaptool (replace /dev/sdX with your actual SD card device):

    sudo bmaptool copy core-image-minimal-raspberrypi4-64.rootfs.wic /dev/sdX

8. Building the SDK

To build and install the SDK:

    bitbake core-image-minimal -c populate_sdk

Once completed, go to build/tmp/deploy/sdk and execute the .sh and then source the SDK environment script:

    source /opt/poky/5.0.9/environment-setup-cortexa72-poky-linux

This sets up the cross-compilation environment, including the toolchain and environment variables.