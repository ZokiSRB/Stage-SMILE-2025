SUMMARY = "LibEVL - Real-time user-space API for Xenomai 4"
HOMEPAGE = "https://evlproject.org/"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=2500c28da9dacbee31a3f4d4f69b74d0"

SRC_URI = "git://source.denx.de/Xenomai/xenomai4/libevl.git;branch=master;protocol=https"
SRCREV = "c39165fc47042f3b98a32e709e8e244dc79fe165"
# Pour 6.12 SRCREV = "448812181400ff33800add14d9a7b3e9e8627f60"

PV = "master"
S = "${WORKDIR}/git"

DEPENDS = "meson ninja python3-native libbpf virtual/kernel"
do_compile[depends] += "virtual/kernel:do_deploy"


inherit meson pkgconfig

EXTRA_OEMESON = "--buildtype=release --prefix=/usr -Duapi=${STAGING_KERNEL_DIR}"

do_install() {
    DESTDIR=${D} ninja install 
}

do_compile[depends] += "virtual/kernel:do_deploy"
EXTRA_OEMESON = "-Duapi=${STAGING_KERNEL_DIR}"

do_install:append() {
    install -d ${D}${includedir}/uapi/evl
    cp -r ${STAGING_KERNEL_DIR}/include/uapi/evl/* ${D}${includedir}/evl/
    # Pour 6.12 install -d ${D}${includedir}/evl/net
    #cp -rL ${S}/include/evl/net/* ${D}${includedir}/evl/net/
}

FILES:${PN} = "\
    ${bindir}/evl \
    ${bindir}/latmus \
    ${bindir}/hectic \
    ${bindir}/oob-spi \
    ${bindir}/oob-net-icmp \
    ${bindir}/oob-net-udp \
    ${libdir}/libevl.so.* \
    ${libexecdir}/evl \
    ${prefix}/tests \
    "

FILES:${PN}-dev = "\
    ${libdir}/libevl.so \
    ${libdir}/pkgconfig/evl.pc \
    ${includedir}/evl \
    ${includedir}/uapi/evl \
    "

FILES:${PN}-dbg = "\
    ${libdir}/.debug/libevl.so \
    "
