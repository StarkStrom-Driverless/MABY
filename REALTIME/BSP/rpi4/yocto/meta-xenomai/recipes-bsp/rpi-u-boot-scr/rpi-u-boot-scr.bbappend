# meta-raspberrypi's boot.cmd.in hardcodes device 0 ("fatload mmc 0:1 ...").
# On this board the real SD card slot (mmc@7e340000) enumerates as MMC
# device 1, not 0 - see the matching note in the u-boot bbappend. Override
# the template with the same script, just targeting device 1.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
