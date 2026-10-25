#!/bin/bash

N=${N:-6}

case "$1" in
    up)
        modprobe vcan || exit 1
        for ((i = 0; i < N; i++)); do
            ip link show can$i &>/dev/null || ip link add dev can$i type vcan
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
            cansend can$i 123#DEADBEEF
        done
        ;;
    *)
        echo "Nutzung: sudo $0 up|down|test"
        exit 1
        ;;
esac
