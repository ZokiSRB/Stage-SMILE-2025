SUMMARY = "Linux kernel"
SECTION = "kernel"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=6bc538ed5bd9a7fc9398086aedcd7e46"

require recipes-kernel/linux/linux-yocto.inc

LINUX_VERSION = "6.12.30"
PV = "${LINUX_VERSION}"
SRCREV = "254b50d92035a91c567bd44f2fa0b67899c43f32"

SRC_URI = "git://github.com/ZokiSRB/evl_6.12_copy.git;protocol=https;branch=main"
SRC_URI += "file://evl.cfg"
SRC_URI += "file://gpio.cfg"
SRC_URI += "file://imx6q.cfg"

S = "${WORKDIR}/git"

KCONFIG_MODE = "alldefconfig"
KBUILD_DEFCONFIG = "imx_v6_v7_defconfig"

DEPENDS += "xz-native bc-native rsync-native"

KERNEL_FEATURES:remove = "cfg/fs/vfat.scc"
KERNEL_FEATURES:remove = "cfg/efi.scc"










