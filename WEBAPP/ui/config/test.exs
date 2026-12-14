import Config

config :maby_ui, MabyUiWeb.Endpoint, http: [ip: {127, 0, 0, 1}, port: 4002], server: false

# In Tests startet jeder Test sein eigenes Steuergerät (Simulator)
config :maby_ui, :device, start: false
config :logger, level: :warning
