SUMMARY = "MABY latency benchmark and core isolation switch"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://maby-bench file://maby-isolation"
S = "${WORKDIR}"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${WORKDIR}/maby-bench ${D}${bindir}/maby-bench
    install -m 0755 ${WORKDIR}/maby-isolation ${D}${bindir}/maby-isolation
}

# cyclictest (rt-tests) or latency (xenomai) comes from the image itself.
RDEPENDS:${PN} = "perf stress-ng"
