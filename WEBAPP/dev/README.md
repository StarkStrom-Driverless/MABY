# dev – Weboberfläche gegen den echten XCP-Slave

Nutzt den Slave-Container aus `REALTIME/TOOLS/SIL` (Linux-Emulation mit Simulink-Modell,
CAN FD auf `can6`). Vorbereitung (MATLAB-Codegenerierung, MATLAB-Header) siehe dort.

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
| `can_udp_bridge.py` | CAN-FD-Brücke `can6` ↔ UDP ↔ Pi (`Firmware.CanUdpBridge`) |
| `test_ti_slave.sh` | Integrationstest von `core` gegen den echten Slave |
