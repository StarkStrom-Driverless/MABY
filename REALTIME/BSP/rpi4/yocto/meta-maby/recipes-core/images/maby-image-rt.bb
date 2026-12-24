SUMMARY = "MABY real-time image for the Raspberry Pi 4 (PREEMPT_RT kernel, CAN + RT diagnostic tools)"

require recipes-core/images/maby-image.inc

IMAGE_INSTALL += " \
    iproute2 \
    kernel-modules \
    rt-tests \
"
