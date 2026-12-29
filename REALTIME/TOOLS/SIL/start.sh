#!/bin/bash
# Startet den XCP-Slave (Linux-Emulation) auf vcan, CAN FD auf can6.
set -e

# Virtuelle CAN-Schnittstellen wie TOOLS/vcan.sh: can0..can5 klassisch, can6 CAN FD (MTU 72)
for i in 0 1 2 3 4 5 6; do
  ip link show can$i >/dev/null 2>&1 || ip link add dev can$i type vcan
  ip link set can$i down
  if [ "$i" = 6 ]; then ip link set can$i mtu 72; else ip link set can$i mtu 16; fi
  ip link set up can$i
done

# Reste eines früheren Laufs entfernen (Shared Memory, Semaphoren der Emulation)
rm -f /dev/shm/maby_shm_1 /dev/shm/sem.ipc_sync_master /dev/shm/sem.ipc_sync_slave

# A2L (mit Adressen aus der ELF) für einen Master bereitstellen
mkdir -p /shared && cp /opt/sil/maby.a2l /shared/maby.a2l

cd /src/REALTIME
echo "XCP-Slave (Simulink-Modell) startet: CAN FD auf can6, IDs 0x7F0/0x7F1. Log: /var/log/maby.log"
exec ./_BUILD/linux/linux/maby > /var/log/maby.log 2>&1
