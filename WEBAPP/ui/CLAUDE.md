# maby_ui

Phoenix-Weboberfläche des ControlDesk-Ersatzes (ohne Datenbank, ohne Asset-Pipeline). Nutzt `maby_core` (`Maby.Device`).

## Aufbau
- `MabyUi.Application`: startet PubSub, `Maby.Device` (Konfiguration `:maby_ui, :device`), `MabyUi.Bridge`, Endpoint
- `MabyUi.Bridge`: Gerät → Browser über PubSub, Messwerte gebündelt 20×/s
- `MabyUiWeb.Router`: Basic Auth; REST `/api/*` und WebSocket `/ws?token=…` (gleiche Schnittstelle wie der Python-Prototyp)
- `priv/static/`: Oberfläche (HTML/JS, uPlot offline), `priv/a2l/maby_sim.a2l`: A2L des Simulators

## Befehle
```sh
mix deps.get
mix test                                   # 6 Tests gegen den Simulator
# Entwicklung ohne Pi:
(cd ../../xcp-prototype && .venv/bin/python -m maby_xcp.simserver --port 29536) &
mix phx.server                             # http://localhost:4000  (maby/maby)
# Entwicklung gegen den Pi (dessen vcan0 über socketcand):
MABY_CAN_HOST=192.168.1.50 mix phx.server
# gegen Maximilians echten XCP-Slave (CAN FD): ../dev, docker compose up --build
```

## Regeln
- Auf dem Gerät kommt die Konfiguration aus `../nerves/firmware/config/` (Poncho-Aufbau), nicht aus `config/` hier.
- Nächster Ausbau: Oberfläche schrittweise auf LiveView umstellen (P2).
