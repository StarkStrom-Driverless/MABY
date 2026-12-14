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

# Aufrufe wie in tmux_realtime; Arbeitsverzeichnis REALTIME (dort legt die Emulation dev/input,
# dev/output … an). Reihenfolge: zuerst model (legt die Message-Queues neu an).
cd /src/REALTIME
./_BUILD/linux/model --xcp 6 > /var/log/maby_model.log 2>&1 &
sleep 0.5
./_BUILD/linux/can --can-channel 0:1000000:DE --can-channel 1:1000000:DE --can-channel 2:1000000:DE \
  --can-channel 3:1000000:DE --can-channel 4:1000000:DE --canfd-channel 6:1000000:P > /var/log/maby_can.log 2>&1 &
./_BUILD/linux/eth --dest-ip 127.0.0.1 --dest-port 6969 --host-port 6767 > /var/log/maby_eth.log 2>&1 &
echo "XCP-Slave (Simulink-Modell) läuft: CAN FD auf can6, IDs 0x7E0/0x7E1. Logs: /var/log/maby_{model,can,eth}.log"

# Container beenden, sobald eines der Programme endet
wait -n
echo "Ein Programm hat sich beendet:"; tail -n 20 /var/log/maby_model.log /var/log/maby_can.log /var/log/maby_eth.log
exit 1
