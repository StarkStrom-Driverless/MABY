# WEBAPP – Mess- und Kalibrieroberfläche (XCP-Master + Weboberfläche)

Läuft auf dem Raspberry Pi CM4 (Nerves) und spricht per XCP on CAN FD mit dem AM263P4
(IDs 0x7F0 Master→Slave, 0x7F1 Slave→Master).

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

Ohne installiertes Elixir unter Linux: `dev/build.sh` baut und startet alles in einem Container mit
Erlang, Elixir, fwup und den Paketen für den Nerves-System-Build (nur Docker nötig):

```bash
cd WEBAPP/dev
./build.sh ui          # Webapp bauen
./build.sh sim         # Webapp gegen die Linux-Emulation von MABY (vcan im Container)
./build.sh can can0    # CAN-Adapter einstellen: CAN FD 1/2 Mbit/s (sudo)
./build.sh serve can0  # Webapp gegen das echte MABY über SocketCAN
./build.sh firmware    # Nerves-Firmware und SD-Karten-Image nerves/firmware/maby.img
```

Details zu `sim` und `serve`: [dev/README.md](dev/README.md).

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

### Zugang zum Pi

- **SSH:** `ssh nerves.local` (Benutzername egal), nur mit einem öffentlichen Schlüssel, der beim
  Bauen in `~/.ssh` lag (`id_ed25519.pub`, `id_ecdsa.pub` oder `id_rsa.pub`). Optional zusätzlich
  Passwort-Login: mit `MABY_SSH_PASSWORD=… mix firmware` bauen, dann `ssh maby@nerves.local`.
  Das Passwort steht im Klartext in der Firmware – Image/`.fw` nicht öffentlich weitergeben.
- **UART:** IEx-Konsole auf GPIO 14 (TXD) / GPIO 15 (RXD), 115200 8N1, 3,3-V-Pegel.
  Am Mac z. B. `screen /dev/tty.usbserial-XXXX 115200` (beenden: Ctrl-A, K).
- Unter Windows wird `nerves.local` oft nicht aufgelöst – dann die IP nehmen
  (über UART: `VintageNet.get(["interface", "eth0", "addresses"])`).

### Bauen unter Linux (x86_64) oder Windows mit WSL2

Nerves baut nur unter Linux oder macOS; unter Windows in WSL2 (Ubuntu).

**1. Einmalig einrichten**

```bash
sudo apt install build-essential automake autoconf git squashfs-tools ssh-askpass \
  pkg-config curl libssl-dev libncurses-dev
# fwup: aktuelles .deb von https://github.com/fwup-home/fwup/releases
sudo apt install ./fwup_*_amd64.deb
# Erlang/OTP 29 + Elixir 1.20.5 (Version steht in nerves/firmware/.tool-versions), z. B. mit mise:
mise use -g erlang@29 elixir@1.20.5-otp-29
mix local.hex --force && mix local.rebar --force
mix archive.install hex nerves_bootstrap
# eigener SSH-Schlüssel – landet automatisch in der Firmware
ls ~/.ssh/id_ed25519.pub || ssh-keygen -t ed25519
```

**2. Nerves-System übernehmen statt selbst bauen**

`nerves/system_cm4` hat keinen Download-Server; ohne fertiges System baut `mix firmware` Kernel
und Buildroot selbst (1–2 h, braucht viele weitere Pakete). Wer das System schon gebaut hat,
exportiert es:

```bash
cd WEBAPP/nerves/firmware
V=$(cat ../system_cm4/VERSION)
ART=~/.nerves/artifacts/maby_system_cm4-portable-$V
NAME=maby_system_cm4-portable-$V-$(head -c 7 "$ART/CHECKSUM")
tar -czf ~/Desktop/$NAME.tar.gz -C "$ART/" .
# → ~/Desktop/maby_system_cm4-portable-<version>-<prüfsumme>.tar.gz
```

(`mix nerves.artifact` geht auf dem Mac nur, solange das Docker-Volume mit dem Buildroot-Baum
noch existiert – nach dem Umzug ins Monorepo ist es leer; daher direkt aus dem Cache packen.)

Die Datei ist unabhängig vom Rechner (macOS/Linux) und kommt beim Bauenden nach `~/.nerves/dl/`.
Sie passt nur, solange `nerves/system_cm4` unverändert ist (die Prüfsumme hängt daran) –
Änderungen an Firmware oder UI sind egal.

**3. Bauen**

```bash
git clone <repo> && cd maby_system_ti && git checkout FB20/WEBAPP
cd WEBAPP/nerves/firmware
export MIX_TARGET=maby_cm4      # MABY_BOARD=maby ist Standard
mix deps.get
mix firmware                    # → _build/maby_cm4_dev/nerves/images/firmware.fw
```

**4. Auf den Pi bringen**

- Linux mit Kartenleser: `mix burn`
- WSL2 sieht keinen Kartenleser: `mix firmware.image maby.img`, die Datei unter Windows mit dem
  Raspberry Pi Imager schreiben („Eigenes Image“, `\\wsl$\Ubuntu\…` oder vorher nach
  `/mnt/c/…` kopieren).
- Läuft auf dem Pi schon eine Firmware mit dem eigenen Schlüssel: `mix upload <IP>`
  (ca. 30 s, ohne SD-Karte). Mit der Firmware eines anderen geht das erst nach einmal SD-Karte
  oder mit Passwort-Login.

## Gegen den echten XCP-Slave (ohne Hardware)

`dev/` startet die Oberfläche zusammen mit dem Slave-Container aus `REALTIME/TOOLS/SIL`
(Linux-Emulation mit Simulink-Modell) oder verbindet den Slave per UDP mit dem Pi, siehe
`dev/README.md`.
