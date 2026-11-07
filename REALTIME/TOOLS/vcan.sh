#!/bin/bash

N=${N:-7}               # Anzahl Kanaele: can0..can<N-1>
FD_CHANNELS=${FD:-6}    # Kanaele mit CAN FD (MTU 72), Leerzeichen-getrennt

is_fd() {
    for c in $FD_CHANNELS; do
        [ "$c" = "$1" ] && return 0
    done
    return 1
}

case "$1" in
    up)
        modprobe vcan || exit 1
        for ((i = 0; i < N; i++)); do
            ip link show can$i &>/dev/null || ip link add dev can$i type vcan
            # vcan ist CAN FD-faehig, sobald die MTU 72 (CANFD_MTU) ist; klassisch ist 16
            if is_fd $i; then
                ip link set can$i mtu 72
            else
                ip link set can$i mtu 16
            fi
            ip link set up can$i
        done
        ip -br link | grep '^can'
        ;;
    down)
        for ((i = 0; i < N; i++)); do
            ip link del can$i 2>/dev/null
        done
        ;;
    test)
        command -v cansend >/dev/null || { echo "cansend fehlt (can-utils installieren)"; exit 1; }
        for ((i = 0; i < N; i++)); do
            if is_fd $i; then
                cansend can$i 123##1DEADBEEF      # CAN FD mit BRS
            else
                cansend can$i 123#DEADBEEF
            fi
        done
        ;;
    *)
        echo "Nutzung: sudo [N=7] [FD=\"6\"] $0 up|down|test"
        exit 1
        ;;
esac
