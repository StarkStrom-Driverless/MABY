SUMMARY = "MABY reference image for the Raspberry Pi 4 (standard non-RT kernel, same tools as the RT image)"

require recipes-core/images/maby-image.inc

IMAGE_INSTALL += " \
    iproute2 \
    kernel-modules \
    rt-tests \
"
