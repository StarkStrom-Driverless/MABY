# WEBAPP / nerves/firmware

Nerves-Starter-App: Prototyp für **Tech-Stack-Variante A** (Nerves/Elixir) der Mess- und Kalibrieroberfläche auf dem CM4. Die Stack-Entscheidung ist noch offen, siehe `CLAUDE.md` im Projektordner.
Stand: generiertes Grundgerüst ohne eigene Logik, noch kein Git-Repo.

## Umgebung
- Elixir 1.20.5 / OTP 29 (`.tool-versions`, asdf/mise)
- Targets: `host` (Standard, für Tests) und `rpi4` (`nerves_system_rpi4`, für den CM4)
- Die Firmware nutzt die eigene `config/yellow/fwup.conf` und `bcm2711-rpi-cm4-ha-yellow.dtb` (eingebunden in `config/target.exs`)

## Targets
- `rpi4`: offizielles `nerves_system_rpi4` (ohne CAN)
- `maby_cm4`: eigenes System `../system_cm4` **mit CAN** (Spike S1, siehe `Notizen/Spike-S1-Nerves-CAN.md`)
- `Firmware.CanSpike.run()` auf dem Gerät prüft SocketCAN über `:socket`

## Befehle
```sh
mix deps.get && mix format && mix test                 # Host
MIX_TARGET=rpi4 mix deps.get && MIX_TARGET=rpi4 mix firmware
MIX_TARGET=rpi4 mix burn                               # nur nach Rückfrage
MIX_TARGET=rpi4 mix upload nerves.local                # nur nach Rückfrage
```

## Besonderheiten
- `config/target.exs` bricht ab, wenn kein SSH-Pubkey in `~/.ssh` liegt. So lassen und keine Keys lesen.
- Netzwerk (vintage_net): `usb0` direkt, `eth0` per DHCP, `wlan0` (der CM4 Lite im Ziel hat kein WLAN)
- Gerät per mDNS erreichbar unter `nerves.local`
- `deps/`, `_build/` und `testSD.img` (generiertes Image) nie von Hand ändern

## MABY-Weboberfläche (seit 22.11.2026)
- Abhängigkeit `{:maby_ui, path: "../../ui"}` (Poncho). Konfiguration von maby_ui steht HIER: `config/config.exs` (Endpoint, Zugang, Host ohne Gerät) und `config/target.exs` (Port 80, SocketCAN auf `vcan0`).
- Oberfläche: `http://nerves.local/` (maby/maby). Simulierter Slave auf dem Mac: `python -m maby_xcp.slave --interface socketcand --host <pi> --channel vcan0`.
- `Maby.Device` startet vor `Firmware.CanDev` und verbindet sich sekündlich neu, bis `vcan0` existiert und der Slave antwortet.
