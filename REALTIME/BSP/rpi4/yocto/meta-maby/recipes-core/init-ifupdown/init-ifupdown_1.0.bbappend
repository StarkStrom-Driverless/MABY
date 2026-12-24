FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

do_install:append () {
    if [ -z "${MABY_IP}" ]; then
        bbfatal "MABY_IP is empty, set MABY_IP_${MABY_OS} in kas/<board>.yml"
    fi
    sed -i 's/@MABY_IP@/${MABY_IP}/' ${D}${sysconfdir}/network/interfaces
}
