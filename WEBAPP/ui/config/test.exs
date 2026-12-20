import Config

config :maby_ui, MabyUiWeb.Endpoint, http: [ip: {127, 0, 0, 1}, port: 4002], server: false

# In Tests startet jeder Test sein eigenes Steuergerät (Simulator)
config :maby_ui, :device, start: false
config :maby_ui, :write_access, password: "geheim", minutes: 60
config :maby_ui, :dashboards_dir, Path.join(System.tmp_dir!(), "maby_dashboards_test")
config :logger, level: :warning
