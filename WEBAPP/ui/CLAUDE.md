# maby_ui

Mess- und Kalibrieroberfläche von MABY (Phoenix LiveView, ohne Datenbank, ohne npm/esbuild). Nutzt `maby_core` (`Maby.Device`, `Maby.Subscriptions`).

## Aufbau
- `MabyUi.Application`: startet PubSub, `Maby.Device` + `Maby.Subscriptions` (Konfiguration `:maby_ui, :device`), `MabyUi.Bridge`, Endpoint
- `MabyUi.Bridge`: Gerätestatus und Meldungen → alle Browser über PubSub (Thema `"maby"`); Messwerte für die klassische Oberfläche
- `MabyUi.Dashboards`: benannte Dashboards als JSON in `:dashboards_dir` (Pi: `/data/dashboards`), Änderungen per PubSub (`"dashboards"`)
- `MabyUi.BuildInfo`: Version `<VERSION>+<commit>`
- `MabyUi.A2lUpload`: A2L über die Seite „Signale & A2L“ hochladen (nur mit Schreibrecht): prüfen, atomar als `a2l_override` ablegen, `Maby.Device.reload_a2l/1`, alle Browser lesen ihre Signale neu (Bridge-Nachricht `type: "a2l"`). `GET /a2l/download` liefert die geladene Datei.
- `MabyUiWeb.WriteAccess` + `WriteAccessController`: Schreibschutz (F-UI-08). Ohne Freischalten nur ansehen; `POST /write/unlock` mit Passwort (`config :maby_ui, :write_access`) legt `"writer_until"` in die signierte Sitzung, `POST /write/lock` nimmt es weg. Geprüft in `DashboardLive`/`ParamsLive` (`check_writer/1`) und in der REST-API (`/api/param`, `/api/flash` → 403).
- LiveViews (`lib/maby_ui_web/live/`), alle in `live_session :default` mit `LiveAuth` (Benutzer aus der Sitzung) und `LiveStatus` (Statusleiste):
  - `DashboardLive` (`/`, `/d/:id?tab=…`): Reiter, Widgets (`value`, `param`, `plot`, `bar`, `table` – bis 40 Signale, Parameter-Zeilen öffnen das Popup), Bearbeitungsmodus, Dialog. Raster 24 Spalten × 28-px-Zeilen; Größe per Ziehen an der Ecke (`resize_to`), Reihenfolge per Ziehen (`reorder`). Parameter (Parameter-Widget oder Zahl/Balken mit einem Parameter): Klick öffnet ein Popup mit Wert, Bereich und Eingabe; gesperrt bietet es das Freischalten an – das Layout ist in beiden Modi gleich. Zeitverlauf mit bis zu 4 y-Achsen (Signal → Achse, Standard: gleiche Einheit = gleiche Achse) und festen Min/Max je Achse. Abonniert bei `Maby.Subscriptions` die Signale des sichtbaren Reiters und reicht sie als Ereignis `samples` an den Browser.
  - `SignalsLive` (`/signals`), `ParamsLive` (`/params`)
- `priv/static/live.js`: LiveSocket, gemeinsamer Messwert-Speicher (`Store`, 60 s) und Hooks `Plot` (uPlot, mehrere Achsen), `Table`, `Value`/`Fit` (Schriftgröße passt sich der Widgetgröße an), `Bar`, `Grid` (Verschieben, Größe ändern). Darstellung Auto/Hell/Dunkel pro Browser (`localStorage`). `live.css`: Farben als CSS-Variablen, helle Variante mit hohem Kontrast für Sonnenlicht.
- Phoenix- und LiveView-JS kommen direkt aus den Paketen (`/assets/phoenix`, `/assets/live_view`, siehe Endpoint) – kein Build-Schritt.
- Bisherige Oberfläche (HTML/JS) unter `/classic` mit REST `/api/*` und WebSocket `/ws?token=…`; Start/Stopp dort steuert das Gerät direkt (übersteuert die Abonnements, nur für den Übergang).

## Befehle
```sh
mix deps.get
mix test                                   # 29 Tests gegen den Simulator (LiveView-Tests brauchen lazy_html)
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
- Formulare an Controller (nicht an die LiveView) bekommen die Klasse `csrf-form`; das CSRF-Token setzt `live.js` aus dem Meta-Tag.
- Neue Farben nur als CSS-Variable mit Wert für Hell und Dunkel.
- Symbole nur über `<.icon name="…" />` (`MabyUiWeb.Icons`, Font Awesome Free als eingebettetes SVG); neues Symbol: Pfad aus dem npm-Paket `@fortawesome/fontawesome-free` (`svgs/solid/*.svg`) in `@icons` eintragen. Keine Emojis als Symbole.
- Der Name „ControlDesk“ kommt in der Software nicht vor.
- Hook-Elemente mit `phx-update="ignore"`; ändert sich die Konfiguration eines Widgets, ändert sich die DOM-ID (`hook_id/2`), damit der Hook neu startet.
- Neue Funktion = LiveView-Test gegen den Simulator (`test/live_test.exs`).
