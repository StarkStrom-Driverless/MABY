#!/usr/bin/env python3
"""CAN-FD-Brücke über UDP: can6 im Slave-Container <-> vcan0 auf dem Pi.

Ein UDP-Datagramm = ein SocketCAN-Frame unverändert (`struct canfd_frame`, 72 Byte, oder
`struct can_frame`, 16 Byte). Gegenstück auf dem Pi: `Firmware.CanUdpBridge`.

Der Container schickt jede Sekunde ein leeres Datagramm als Lebenszeichen; daran erkennt der Pi
die Gegenstelle (auch durch NAT von Docker/OrbStack) und antwortet an diese Adresse.

Umgebung: MABY_PI_HOST (IP des Pi, Pflicht – mDNS geht im Container nicht),
          MABY_BRIDGE_PORT (29540), MABY_CAN_IFACE (can6)
"""
import os
import select
import socket
import sys
import time

SOL_CAN_RAW = 101
CAN_RAW_FD_FRAMES = 5
FRAME_SIZES = (16, 72)


def resolve(host, port):
    while True:
        try:
            return (socket.gethostbyname(host), port)
        except OSError as exc:
            print(f"Pi '{host}' nicht auflösbar ({exc}), neuer Versuch …", flush=True)
            time.sleep(2)


def main():
    host = os.environ.get("MABY_PI_HOST")
    if not host:
        sys.exit("MABY_PI_HOST fehlt (IP-Adresse des Pi)")
    port = int(os.environ.get("MABY_BRIDGE_PORT", "29540"))
    iface = os.environ.get("MABY_CAN_IFACE", "can6")

    can = socket.socket(socket.AF_CAN, socket.SOCK_RAW, socket.CAN_RAW)
    can.setsockopt(SOL_CAN_RAW, CAN_RAW_FD_FRAMES, 1)
    can.bind((iface,))
    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.bind(("0.0.0.0", 0))
    peer = resolve(host, port)
    print(f"Brücke {iface} <-> {peer[0]}:{peer[1]} (UDP) läuft", flush=True)

    to_pi = from_pi = 0
    last_alive = last_stats = 0.0
    seen_pi = False
    while True:
        now = time.monotonic()
        if now - last_alive >= 1.0:
            udp.sendto(b"", peer)  # Lebenszeichen, damit der Pi uns kennt
            last_alive = now
        if now - last_stats >= 30.0 and (to_pi or from_pi):
            print(f"Frames: zum Pi {to_pi}, vom Pi {from_pi}", flush=True)
            last_stats = now

        readable, _, _ = select.select([can, udp], [], [], 0.5)
        if can in readable:
            frame = can.recv(72)
            udp.sendto(frame, peer)
            to_pi += 1
        if udp in readable:
            data, _addr = udp.recvfrom(128)
            if len(data) in FRAME_SIZES:
                try:
                    can.send(data)
                    from_pi += 1
                except OSError as exc:  # z. B. ENOBUFS, wenn niemand liest – nicht abbrechen
                    print(f"can6: Frame verworfen ({exc})", flush=True)
                if not seen_pi:
                    print("Erster Frame vom Pi empfangen – Verbindung steht", flush=True)
                    seen_pi = True


if __name__ == "__main__":
    main()
