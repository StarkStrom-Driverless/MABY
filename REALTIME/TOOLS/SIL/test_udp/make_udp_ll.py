#!/usr/bin/env python3
"""Baut aus Maximilians SocketCAN-Treiber (BSP/linux/can_ll bzw. canfd_ll) die UDP-Testvariante.

Aufruf: make_udp_ll.py <maby_can_ll.c|maby_canfd_ll.c>   (ändert die Datei, nur in der Build-Kopie)

Statt einer fest abgelegten Kopie wird der aktuelle Treiber umgeschrieben – so bleiben
Änderungen von Maximilian (Lesen, Flags, Fehlerbehandlung) erhalten. Ersetzt werden nur:
  * Öffnen des CAN-Sockets (socket/ioctl/bind) -> udp_can_open(channel)
  * write(hdl->fd, …)                            -> udp_can_send(hdl->fd, hdl->channel, …)
"""
import re
import sys

path = sys.argv[1]
s = open(path, encoding="utf-8").read()

s = s.replace('#include "maby_mem.h"\n', '#include "maby_mem.h"\n#include "udp_ll.inc"\n', 1)
for decl in ("    struct ifreq ifr = {0};\n", "    struct sockaddr_can addr = { .can_family = AF_CAN };\n", "    int enable = 1;\n"):
    s = s.replace(decl, "")

start = s.index("    hdl->fd = socket(PF_CAN")
end = s.index("    MABY_PRINT(MABY_LOG_DEBUG", start)
s = s[:start] + "    hdl->fd = udp_can_open(channel);\n    if (hdl->fd < 0) goto err_2;\n\n" + s[end:]
s = re.sub(r"err_3:\n    close\(hdl->fd\);\n", "", s)

s, n = re.subn(r"write\(hdl->fd, &raw, sizeof\(raw\)\) != sizeof\(raw\)",
               "udp_can_send(hdl->fd, hdl->channel, &raw, sizeof(raw)) != (ssize_t)sizeof(raw)", s)
if n != 1:
    sys.exit(f"{path}: write-Aufruf nicht gefunden – Treiber geändert? Skript anpassen.")
open(path, "w", encoding="utf-8").write("/* UDP-Testvariante, erzeugt von make_udp_ll.py */\n" + s)
print(f"{path}: auf UDP umgestellt")
