# This file is responsible for configuring your application and its
# dependencies.
#
# This configuration file is loaded before any dependency and is restricted to
# this project.
import Config

# Enable the Nerves integration with Mix
Application.start(:nerves_bootstrap)

# Customize non-Elixir parts of the firmware. See
# https://nerves.hexdocs.pm/advanced-configuration.html for details.

config :nerves, :firmware, rootfs_overlay: "rootfs_overlay"

# Set the SOURCE_DATE_EPOCH date for reproducible builds.
# See https://reproducible-builds.org/docs/source-date-epoch/ for more information

config :nerves, source_date_epoch: "1793632913"

# MABY-Weboberfläche (maby_ui). Im Poncho-Aufbau gilt NUR diese Konfiguration,
# nicht die aus ../../ui/config. Gerätespezifisches steht in target.exs.
config :phoenix, :json_library, Jason

config :maby_ui, MabyUiWeb.Endpoint,
  url: [host: "localhost"],
  adapter: Bandit.PhoenixAdapter,
  render_errors: [formats: [json: MabyUiWeb.ErrorJSON], layout: false],
  pubsub_server: MabyUi.PubSub,
  check_origin: false,
  server: false,
  live_view: [signing_salt: "maby-live"],
  # Signiert Sitzung (LiveView) und WebSocket-Token. Fester Entwicklungswert (kein Zufall:
  # Konfiguration muss zwischen Kompilieren und Release gleich bleiben); fürs Auto per
  # Umgebungsvariable setzen.
  secret_key_base:
    System.get_env("MABY_SECRET_KEY_BASE") ||
      "maby-dev-secret-key-base-nur-fuer-entwicklung-0123456789abcdef0123456789abcdef"

config :maby_ui, :auth,
  user: System.get_env("MABY_UI_USER", "maby"),
  password: System.get_env("MABY_UI_PASSWORD", "maby")

# Parameter schreiben erst nach Freischalten mit diesem Passwort (gilt `minutes` pro Browser)
config :maby_ui, :write_access,
  password: System.get_env("MABY_WRITE_PASSWORD", "parametrieren"),
  minutes: 480

# Auf dem Host (mix test der Firmware) kein Steuergerät
config :maby_ui, :device, start: false, a2l: "a2l/maby_sim.a2l"

# Dashboards (JSON); auf dem Gerät in target.exs: /data/dashboards
config :maby_ui, :dashboards_dir, Path.join(System.tmp_dir!(), "maby_dashboards")

if Mix.target() == :host do
  import_config "host.exs"
else
  import_config "target.exs"
end
