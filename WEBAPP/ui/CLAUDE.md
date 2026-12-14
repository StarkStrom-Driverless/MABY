# maby_ui

Phoenix-Weboberfläche des ControlDesk-Ersatzes (LiveView, ohne Datenbank, ohne npm/esbuild). Nutzt `maby_core` (`Maby.Device`, `Maby.Subscriptions`).

## Aufbau
- `MabyUi.Application`: startet PubSub, `Maby.Device` + `Maby.Subscriptions` (Konfiguration `:maby_ui, :device`), `MabyUi.Bridge`, Endpoint
- `MabyUi.Bridge`: Gerätestatus und Meldungen → alle Browser über PubSub (Thema `"maby"`); Messwerte für die klassische Oberfläche
- `MabyUi.Dashboards`: benannte Dashboards als JSON in `:dashboards_dir` (Pi: `/data/dashboards`), Änderungen per PubSub (`"dashboards"`)
- `MabyUi.BuildInfo`: Version `<VERSION>+<commit>`
- LiveViews (`lib/maby_ui_web/live/`), alle in `live_session :default` mit `LiveAuth` (Benutzer aus der Sitzung) und `LiveStatus` (Statusleiste):
  - `DashboardLive` (`/`, `/d/:id?tab=…`): Reiter, Widgets (`value`, `param`, `plot`, `bar`), Bearbeitungsmodus, Dialog. Abonniert bei `Maby.Subscriptions` die Signale des sichtbaren Reiters und reicht sie als Ereignis `samples` an den Browser.
  - `SignalsLive` (`/signals`), `ParamsLive` (`/params`)
- `priv/static/live.js`: LiveSocket, gemeinsamer Messwert-Speicher (`Store`, 60 s) und Hooks `Plot` (uPlot), `Value`, `Bar`, `Reorder` (Ziehen im Bearbeitungsmodus). `live.css`: Aussehen.
- Phoenix- und LiveView-JS kommen direkt aus den Paketen (`/assets/phoenix`, `/assets/live_view`, siehe Endpoint) – kein Build-Schritt.
- Bisherige Oberfläche (HTML/JS) unter `/classic` mit REST `/api/*` und WebSocket `/ws?token=…`; Start/Stopp dort steuert das Gerät direkt (übersteuert die Abonnements, nur für den Übergang).

## Befehle
```sh
mix deps.get
mix test                                   # 18 Tests gegen den Simulator (LiveView-Tests brauchen lazy_html)
# Entwicklung ohne Pi:
(cd ../../../xcp-prototype && .venv/bin/python -m maby_xcp.simserver --port 29536) &
mix phx.server                             # http://localhost:4000  (maby/maby)
# Entwicklung gegen den Pi (dessen vcan0 über socketcand):
MABY_CAN_HOST=192.168.1.50 mix phx.server
# gegen Maximilians echten XCP-Slave (CAN FD): ../dev, docker compose up --build
```

## Regeln
- Auf dem Gerät kommt die Konfiguration aus `../nerves/firmware/config/` (Poncho-Aufbau), nicht aus `config/` hier – neue Einstellungen dort ebenfalls eintragen.
- Messwerte nie über Assigns rendern (500 Hz): nur `push_event` an die Hooks; der Server rendert Aufbau und Formulare.
- Hook-Elemente mit `phx-update="ignore"`; ändert sich die Konfiguration eines Widgets, ändert sich die DOM-ID (`hook_id/2`), damit der Hook neu startet.
- Neue Funktion = LiveView-Test gegen den Simulator (`test/live_test.exs`).
