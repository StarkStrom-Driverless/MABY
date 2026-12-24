DESCRIPTION = "Linux kernel with Dovetail/Cobalt (Xenomai 3) support for the Raspberry Pi 4"
SECTION = "kernel"
LICENSE = "GPL-2.0-only"

require recipes-kernel/linux/linux-yocto.inc

LIC_FILES_CHKSUM = "file://COPYING;md5=6bc538ed5bd9a7fc9398086aedcd7e46"

LINUX_VERSION ?= "6.12.96"
PV = "${LINUX_VERSION}+git${SRCPV}"

# Xenomai release matched to this kernel's Dovetail revision (both the
# kernel-side prepare-kernel.sh injection and libcobalt must come from the
# same Xenomai tarball so the Cobalt ABI matches on both sides).
XENO_V = "v3.3.3"

# v6.12.96-cip28-dovetail2-rebase / yocto-kernel-cache yocto-6.12 HEAD
SRCREV = "826e7b4d0c2700220f95fc30b987dbe26890b509"
SRCREV_meta = "c2c79110dc202f883e29a94004ce346b6dd0ccb7"

SRC_URI = "git://gitlab.com/xenomai/linux-dovetail.git;protocol=https;branch=v6.12.y-cip-dovetail-rebase;nobranch=1 \
           file://xenomai-fragment.cfg \
           file://rpi4-board.cfg"
SRC_URI += "git://git.yoctoproject.org/yocto-kernel-cache;type=kmeta;name=meta;branch=yocto-6.12;destsuffix=${KMETA};protocol=https"
KMETA = "kernel-meta"

SRC_URI += "https://gitlab.com/Xenomai/xenomai3/xenomai/-/archive/${XENO_V}/xenomai-${XENO_V}.tar.bz2"
SRC_URI[sha256sum] = "898b0f58be8779a56a92f9f5bc90cb5fecc164348dfdb4f6fc991b87cc135465"

KBUILD_DEFCONFIG = "defconfig"
# With an in-tree defconfig, kernel-yocto merges fragments on top of
# "allnoconfig" unless told otherwise, which silently turns off every
# default-y option the defconfig doesn't list (BINFMT_ELF, CLK_BCM2835,
# MMC_BLOCK, ...) - the kernel then boots but can't even exec init.
KCONFIG_MODE = "--alldefconfig"

COMPATIBLE_MACHINE = "raspberrypi4-64"

do_xenomai_prepare_kernel () {
    ${WORKDIR}/xenomai-${XENO_V}/scripts/prepare-kernel.sh --arch=arm64 --linux=${S}
}
addtask xenomai_prepare_kernel after do_patch before do_configure

# Yocto's own kconfiglib-based audit tool chokes on the $(VERSION)/$(PATCHLEVEL)
# macro-expansion syntax used by drivers/xenomai/net/drivers/Kconfig (injected
# by prepare-kernel.sh) - it's a lint step, not part of the real kernel build
# (do_configure, which uses the kernel's own Kconfig/mconf, already succeeds).
do_kernel_configcheck[noexec] = "1"
