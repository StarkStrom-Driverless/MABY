DESCRIPTION = "Userspace Xenomai (libcobalt)"
SECTION = "xenomai"
DEPENDS = ""
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://include/COPYING;md5=79ed705ccb9481bf9e7026b99f4e2b0e"

SRC_URI = "https://gitlab.com/Xenomai/xenomai3/xenomai/-/archive/v${PV}/xenomai-v${PV}.tar.bz2"
SRC_URI += "file://0001-Updated-xeno-config-.in-use-CC.patch"

SRC_URI[sha256sum] = "898b0f58be8779a56a92f9f5bc90cb5fecc164348dfdb4f6fc991b87cc135465"

S = "${WORKDIR}/xenomai-v${PV}"

inherit autotools pkgconfig

includedir = "/usr/include/xenomai"

PACKAGES += "${PN}-demos"
FILES:${PN}-demos = "/usr/demo"

FILES:${PN}-dev += "/dev"

FILES:${PN} += " \
    /usr/lib/modechk.wrappers \
    /usr/lib/cobalt.wrappers \
    /usr/lib/cobalt-glibc-time64.wrappers \
    /usr/lib/dynlist.ld \
"

FILES:${PN} += "/usr/share/"

EXTRA_OECONF += "--enable-smp --with-core=cobalt"
