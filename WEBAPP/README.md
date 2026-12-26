# WEBAPP – Mess- und Kalibrieroberfläche (XCP-Master + Weboberfläche)

Läuft auf dem Raspberry Pi CM4 (Nerves) und spricht per XCP on CAN FD mit dem AM263P4
(IDs 0x7E0 Master→Slave, 0x7E1 Slave→Master).

| Ordner               | Mix-App           | Inhalt |
|----------------------|-------------------|--------|
| `core`               | `:maby_core`      | XCP-Master ohne Abhängigkeiten: CAN-FD-Frames, SocketCAN, A2L-Parser, DAQ, `Maby.Device`, `Maby.Subscriptions` (gemeinsame Messung mehrerer Browser) |
| `ui`                 | `:maby_ui`        | Phoenix-LiveView-Oberfläche: Dashboards mit Reitern und Widgets, Signal- und Parameterliste; nutzt `../core` |
| `nerves/firmware`    | `:firmware`       | Dünne Firmware-Hülle für den Pi: Gerätekonfiguration, Netzwerk, vcan0, CAN-UDP-Brücke; bindet `../../ui` ein |
| `nerves/system_cm4`  | `:maby_system_cm4`| Nerves-System (Buildroot, Kernel mit CAN-Treibern); ändert sich selten, Build dauert lange |
| `dev`                | –                 | Docker-Entwicklungsumgebung: Oberfläche gegen den echten Slave, UDP-Brücke zum Pi |

Alle Teile sind eigenständige Mix-Projekte (Poncho-Aufbau); `_build/`, `deps/` und `.nerves/`
sind über die jeweiligen `.gitignore` ausgeschlossen.

## Schnellstart (Host)

```bash
cd WEBAPP/core && mix test
cd WEBAPP/ui   && mix deps.get && mix phx.server   # http://localhost:4000
```

Die Tests gegen das simulierte Steuergerät erwarten `xcp-prototype` neben dem Monorepo
(`git/xcp-prototype`) oder einen Pfad in `MABY_XCP_PROTOTYPE`. Die Tests gegen den echten
Slave aus `REALTIME/` laufen nur mit `MABY_TI_SLAVE=<Pfad zu REALTIME>`.

## Mehrere Nutzer gleichzeitig

Das Steuergerät kennt nur eine DAQ-Konfiguration. Jeder Browser-Tab abonniert die Signale der
Widgets im sichtbaren Reiter; gemessen wird die Vereinigung im schnellsten Raster, das unter die
Buslast-Grenze passt (`Maby.Subscriptions`). Es gibt kein Start/Stopp mehr: Geschlossene Tabs
geben ihre Signale frei, ohne Abonnenten ruht die Messung. Ein Abonnement, das nicht mehr auf
den Bus passt, wird abgelehnt; alle anderen messen weiter. Dashboards liegen auf dem Pi
(`/data/dashboards`) und gelten für alle.

## Firmware (Pi)

Zwei Zielplatinen (`MABY_BOARD`, Standard `maby`):

| `MABY_BOARD` | Hardware | CAN |
|---|---|---|
| `maby` | MABY-Platine, CM4 Lite bootet von der SD-Karte | MCP2518FD an SPI0/CE0 (INT GPIO 25, 40 MHz) → `can0`, CAN FD 1 Mbit/s / 2 Mbit/s |
| `yellow` | Home Assistant Yellow (Entwicklung) | `vcan0` + Brücken zum Mac (`dev/`) |

```bash
cd WEBAPP/nerves/firmware
export MIX_TARGET=maby_cm4
MABY_WRITE_PASSWORD=… mix deps.get && MABY_WRITE_PASSWORD=… mix firmware
mix burn                        # SD-Karte im Kartenleser beschreiben
mix firmware.image maby.img     # oder Image-Datei, z. B. für Raspberry Pi Imager / balenaEtcher
```

Ein CM4 Lite aus der Verpackung bootet ohne weitere Einstellungen von der SD-Karte (kein
`rpiboot` nötig, das braucht nur ein CM4 mit eMMC). Nach dem Start per Ethernet (DHCP) unter
`http://nerves.local` erreichbar. Spätere Updates ohne SD-Karte: `mix upload nerves.local`
(SSH-Schlüssel des Bauenden sind in der Firmware). Auf dem Pi zeigt `Firmware.CanLink.status()`
den Zustand von `can0`.

## Gegen den echten XCP-Slave (ohne Hardware)

`dev/` startet die Oberfläche zusammen mit dem Slave-Container aus `REALTIME/TOOLS/SIL`
(Linux-Emulation mit Simulink-Modell) oder verbindet den Slave per UDP mit dem Pi, siehe
`dev/README.md`.
