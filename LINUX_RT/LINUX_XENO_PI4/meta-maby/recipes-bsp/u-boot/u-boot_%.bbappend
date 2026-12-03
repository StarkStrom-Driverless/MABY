# The real bug (not the GPIO power-cycle we tried earlier - that turned
# out to be a dead end, confirmed on hardware): this board's real SD card
# slot (mmc@7e340000, the bcm2711 emmc2 controller) enumerates as MMC
# device 1, not 0 ("MMC: mmc@7e300000: 0, mmc@7e340000: 1" in the boot
# log). U-Boot defaults to device 0 for its own environment ("Loading
# Environment from FAT... Card did not respond to voltage select!" /
# "Bad device specification mmc 0"), which is a different, empty
# controller - manually running "mmc dev 1; mmc info; mmc part" at the
# U-Boot prompt worked perfectly, proving the card and controller were
# fine all along. See also rpi-u-boot-scr's boot.cmd.in override, which
# has the matching fix for the boot script itself (also hardcoded to
# device 0 upstream).
do_configure:append() {
    sed -i '/^CONFIG_SYS_MMC_ENV_DEV=/d' "${B}/.config"
    echo "CONFIG_SYS_MMC_ENV_DEV=1" >> ${B}/.config
}
