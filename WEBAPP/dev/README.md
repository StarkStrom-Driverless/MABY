# dev – Weboberfläche gegen den echten XCP-Slave

Nutzt den Slave-Container aus `REALTIME/TOOLS/SIL` (Linux-Emulation mit Simulink-Modell,
CAN FD auf `can6`). Vorbereitung (MATLAB-Codegenerierung, MATLAB-Header) siehe dort.

## Lokal unter Linux mit SocketCAN
```sh
./build.sh sim            # Slave als Linux-Emulation auf vcan im Container, http://localhost:4000
```
Gegen das echte Board, z. B. mit PCAN-USB FD an CAN-Kanal 6 (XCP):
```sh
./build.sh can can0       # 1 Mbit/s, Daten 2 Mbit/s, CAN FD (sudo)
./build.sh serve can0     # http://localhost:4000 (maby / maby)
```
`serve` erzeugt die A2L aus `REALTIME/_BUILD/am263p4/<board>/model.out` (braucht `arm-none-eabi-gdb`);
die ELF muss zur geflashten Firmware passen. Anderes Board: `MABY_BOARD=lp`, eigene A2L: `MABY_A2L=<Pfad>`.
`sim` und `serve` belegen beide Port 4000 (`serve` anders: `PORT=4001`). Vor `sim` nach einem
MATLAB-Update `REALTIME/TOOLS/SIL/copy_matlab_headers.sh` ausführen.

## Oberfläche im Container (Mac mit OrbStack oder Docker Desktop)
```sh
cd WEBAPP/dev
docker compose up --build          # Modelländerung = neu bauen
open http://localhost:4000         # maby / maby
```

## Mit dem Pi: Slave im Container, Master auf dem Pi (CAN FD über UDP)
```sh
docker compose up -d --build slave
docker compose cp slave:/shared/maby.a2l .
scp maby.a2l nerves.local:/data/maby.a2l        # wird ohne Neustart geladen
docker compose down
MABY_PI_HOST=192.168.1.50 docker compose up slave   # OHNE die Oberfläche im Container
open http://nerves.local/
```
`MABY_PI_HOST` muss die IP sein (mDNS funktioniert im Container nicht). Die Brücke läuft im
Slave-Container mit; ein Neustart startet beide zusammen neu. Auf dem Pi zeigt
`Firmware.CanDev.status()` die Brücke mit Gegenstelle und Zählern.
```
Pi: XCP-Master ── vcan0 (MTU 72) ◄─► Firmware.CanUdpBridge ──UDP 29540──► Container: can_udp_bridge.py ◄─► can6 ── XCP-Slave
```
Zurück zum Python-Simulator: `ssh nerves.local` und `File.rm("/data/maby.a2l")`.

## Integrationstest ohne vcan (Linux, z. B. CI)
`./test_ti_slave.sh` baut den Slave mit UDP-Testtreiber (`REALTIME/TOOLS/SIL/build_udp.sh`) und
startet `core/test/ti_slave_test.exs` dagegen.

## Dashboards
Die Oberfläche im Container speichert Dashboards in `WEBAPP/ui/data/dashboards` auf dem Mac
(eingebunden als `/data/dashboards`, nicht im Git). Sie überstehen `docker compose up --build`
und `docker compose down` und sind dieselben wie bei `mix phx.server` ohne Docker. Auf den Pi
kopieren: `scp WEBAPP/ui/data/dashboards/*.json nerves.local:/data/dashboards/`.

## Inhalt
| Datei | Zweck |
|---|---|
| `docker-compose.yml` | Slave (aus `REALTIME/TOOLS/SIL`) + Oberfläche im selben Netzwerk-Namespace |
| `Dockerfile.ui`, `Dockerfile.ui.dockerignore` | Oberfläche im Entwicklungsmodus (Build-Kontext: Wurzel des Monorepos, davon nur `VERSION`, `core`, `ui`) |
| `build.sh`, `Dockerfile.build` | Toolchain-Container: Webapp und Firmware bauen, testen, lokal starten |
| `can_udp_bridge.py` | CAN-FD-Brücke `can6` ↔ UDP ↔ Pi (`Firmware.CanUdpBridge`) |
| `test_ti_slave.sh` | Integrationstest von `core` gegen den echten Slave |
