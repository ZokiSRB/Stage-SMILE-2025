Yocto Build for Xenomai 4 with Linux 6.14 Kernel on BD-SL-i.MX6

To build a Yocto image with Xenomai 4 and the 6.14 kernel for BD-SL-i.MX6, follow these steps:
1. Clone the required repositories

Clone the following repositories:

    git clone https://github.com/openembedded/meta-openembedded.git
    git clone https://github.com/Freescale/meta-freescale.git
    git clone https://github.com/Freescale/meta-freescale-3rdparty.git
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
    bitbake-layers add-layer meta-freescale/
    bitbake-layers add-layer meta-freescale-3rdparty/
    bitbake-layers add-layer meta-openembedded/meta-oe/

5. Configure local.conf

Go to the build/conf/ directory and edit the local.conf file to customize it for the BD-SL-i.MX6:

Set the target machine:
    MACHINE ??= "nitrogen6x"

Add the following at the end of the file:

    PREFERRED_PROVIDER_virtual/kernel = "linux-evl"
    PREFERRED_VERSION_linux-evl: = "6.14"
    IMAGE_INSTALL:append = " libevl rt-tests kernel-modules libgcc openssh"
    IMAGE_FSTYPES += 'wic wic.bmap'
    KERNEL_DEVICETREE:nitrogen6x= "nxp/imx/imx6q-sabrelite.dtb"                        
    ENABLE_UART='1'
    SERIAL_CONSOLES ?= '115200;ttymxc0'
    CMDLINE_SERIAL = 'console=ttymxc0,115200'
    do_kernel_configcheck[noexec]="1"

if you want to build for 6.12 simply replace 6.14 with 6.12.30. This also aplly for the libevl.bb you need to uncomment the 6.12 part in order to work.

Before the build process, if you need to put specific config in your kernel you can do: 

    bitbake -c menuconfig linux-evl

For example if you want to put OOB support for FEC
    
    Go to Device Drivers > Network devicd support > Ethernet device support  and then check Out-of-band support for FEC

6. Build the image

You can now start the build process:

    bitbake core-image-minimal

7. Flash the Image to the SD Card

Once the build is successful, navigate to the deployment directory:

    cd tmp/deploy/images/nitrogen6x/

Then flash the image to a microSD card using bmaptool (replace /dev/sdX with your actual SD card device):

    sudo bmaptool copy core-image-minimal-nitrogen6x.rootfs.wic /dev/sdX

8. Building the SDK

To build and install the SDK:

    bitbake core-image-minimal -c populate_sdk

Once completed, go to build/tmp/deploy/sdk and execute the .sh and then source the SDK environment script:

    source /opt/poky/5.0.10/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi 

This sets up the cross-compilation environment, including the toolchain and environment variables.