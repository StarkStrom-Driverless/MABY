SUMMARY = "MABY experimental image for the Raspberry Pi 4 (Dovetail/Cobalt kernel, Xenomai 3 userspace)"

require recipes-core/images/maby-image.inc

IMAGE_INSTALL += " \
    xenomai \
    xenomai-demos \
"
