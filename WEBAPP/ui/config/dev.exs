import Config

# Entwicklung auf dem Mac:
#   gegen den Pi:          MABY_CAN_HOST=192.168.1.50 mix phx.server
#   ohne Pi (Simulator):   python -m maby_xcp.simserver --port 29536   und   mix phx.server
config :maby_ui, MabyUiWeb.Endpoint,
  http: [ip: {0, 0, 0, 0}, port: String.to_integer(System.get_env("PORT", "4000"))],
  server: true,
  debug_errors: true

#   gegen Maximilians XCP-Slave im Container (CAN FD, siehe ../dev):
#     MABY_CAN_INTERFACE=can6 MABY_CAN_FD=1 MABY_A2L=/pfad/maby_stub.a2l MABY_EVENT_CYCLES=model_step=2 mix phx.server
transport =
  case System.get_env("MABY_CAN_INTERFACE") do
    nil ->
      {Maby.Xcp.Transport.Socketcand,
       host: System.get_env("MABY_CAN_HOST", "127.0.0.1"), port: String.to_integer(System.get_env("MABY_CAN_PORT", "29536")), channel: "vcan0"}

    interface ->
      {Maby.Xcp.Transport.SocketCan,
       interface: interface, fd: System.get_env("MABY_CAN_FD") == "1", brs: System.get_env("MABY_CAN_BRS") == "1"}
  end

event_cycles =
  for pair <- String.split(System.get_env("MABY_EVENT_CYCLES", ""), ",", trim: true), into: %{} do
    [name, ms] = String.split(pair, "=")
    {name, String.to_integer(ms)}
  end

config :maby_ui, :device,
  transport: transport,
  fd: System.get_env("MABY_CAN_FD") == "1",
  event_cycles_ms: event_cycles

if a2l = System.get_env("MABY_A2L"), do: config(:maby_ui, :device, a2l: a2l)

# Dashboards woanders ablegen (Docker: in einem Ordner, der das Neubauen übersteht)
if dir = System.get_env("MABY_DASHBOARDS_DIR"), do: config(:maby_ui, :dashboards_dir, dir)

# Ziel für hochgeladene A2L-Dateien (auf dem Pi: /data/maby.a2l, siehe Firmware target.exs)
if path = System.get_env("MABY_A2L_OVERRIDE"), do: config(:maby_ui, :device, a2l_override: path)
