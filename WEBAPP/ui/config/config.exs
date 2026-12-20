import Config

config :maby_ui, MabyUiWeb.Endpoint,
  url: [host: "localhost"],
  adapter: Bandit.PhoenixAdapter,
  render_errors: [formats: [json: MabyUiWeb.ErrorJSON], layout: false],
  pubsub_server: MabyUi.PubSub,
  # Entwicklungswert – auf dem Gerät in config/target.exs der Firmware überschreiben
  secret_key_base: "maby-dev-secret-key-base-only-for-development-0123456789abcdef0123456789abcdef",
  live_view: [signing_salt: "maby-live"],
  check_origin: false

# Dashboards (JSON-Dateien); auf dem Pi /data/dashboards (siehe Firmware config/target.exs)
config :maby_ui, :dashboards_dir, Path.expand("../data/dashboards", __DIR__)

# Zugang zur Weboberfläche (HTTP Basic Auth, F-UI-07)
config :maby_ui, :auth, user: "maby", password: "maby"

# Parameter schreiben nur nach Freischalten mit diesem Passwort (F-UI-08); gilt für
# `minutes` Minuten pro Browser. Ohne Freischalten ist die Oberfläche nur zum Ansehen.
config :maby_ui, :write_access, password: "parametrieren", minutes: 480

# Steuergerät: A2L (relativ zu priv/ von maby_ui oder absolut) und Transport zum CAN-Bus
config :maby_ui, :device,
  start: true,
  a2l: "a2l/maby_sim.a2l",
  bitrate: 1_000_000,
  timeout: 200,
  transport: {Maby.Xcp.Transport.Socketcand, host: "127.0.0.1", port: 29536, channel: "vcan0"}

config :logger, :console, format: "$time $metadata[$level] $message\n"
config :phoenix, :json_library, Jason

import_config "#{config_env()}.exs"
