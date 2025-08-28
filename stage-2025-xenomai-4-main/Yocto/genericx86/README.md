Yocto build for Xenomai 4 with Linux 6.12.30 kernel for genericx86-64 target


-> Add the following lines to  local.conf :

MACHINE = "genericx86-64"

PREFERRED_PROVIDER_virtual/kernel:genericx86-64 = "linux-evl"

PREFERRED_VERSION_linux-evl:genericx86-64 = "6.12.30"

IMAGE_INSTALL:append = " libevl rt-tests kernel-modules libgcc openssh pciutils"

IMAGE_FSTYPES += "hddimg"

do_kernel_configcheck[noexec]="1"

# Serial console to /dev/ttyUSB0

SERIAL_CONSOLES:append = " 115200;ttyUSB0"

# Update syslinux.cfg

SYSLINUX_SERIAL_TTY = "console=ttyUSB0,115200"

-> Add meta-openembeded/meta-oe to bblayers.conf (for libbpf)