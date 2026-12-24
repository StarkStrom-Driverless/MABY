SUMMARY = "MABY reference image for the Raspberry Pi 4 (standard non-RT kernel, same tools as the RT image)"

require recipes-core/images/core-image-minimal.bb

IMAGE_FEATURES += "ssh-server-openssh"

IMAGE_INSTALL += " \
    can-utils \
    iproute2 \
    kernel-modules \
    rt-tests \
    i2c-tools \
    util-linux-taskset \
    util-linux-chrt \
    stress-ng \
    maby-bench \
"

# dev-network login: root/maby2026, works over UART and SSH. Change/remove
# before this leaves an isolated debug network.
# (EXTRA_USERS_PARAMS/usermod -p mangles a $-heavy crypt hash through its own
# shell re-quoting, so set /etc/shadow directly instead - a single sed call
# we fully control.)
ROOTFS_POSTPROCESS_COMMAND += "maby_set_root_password; maby_enable_root_ssh_login; "
maby_set_root_password () {
    sed -i 's#^root:[^:]*:#root:$6$mabysalt$Hh7AqFjQ6amObsO.kRVq9.7JKzIbn9Q8eWTvbXxvV2obqCIJzU99.6VbpPPCPr9J9W7hcXVPvNOMxMPo1pJYd0:#' ${IMAGE_ROOTFS}/etc/shadow
}
maby_enable_root_ssh_login () {
    sed -i 's/^#\?PermitRootLogin.*/PermitRootLogin yes/' ${IMAGE_ROOTFS}/etc/ssh/sshd_config
}
