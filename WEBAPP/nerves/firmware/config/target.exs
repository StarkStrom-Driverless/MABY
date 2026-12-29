import Config

# Zielplatine, beim Bauen wählen:
#   MABY_BOARD=maby   (Standard) MABY-Platine mit CM4 (Lite: von SD-Karte), CAN FD über MCP2518FD als can0
#   MABY_BOARD=yellow Entwicklungsaufbau auf Home Assistant Yellow: vcan0 + Brücken zum Mac
board = System.get_env("MABY_BOARD", "maby")

unless board in ["maby", "yellow"],
  do: Mix.raise("MABY_BOARD=#{board} unbekannt (maby oder yellow)")

config :nerves, :firmware, fwup_conf: "config/#{board}/fwup.conf"

# Ohne Overlay gibt es kein can0: lieber jetzt abbrechen als ein Image ohne CAN ausliefern
if board == "maby" and
     not (Path.expand("maby/config.txt", __DIR__) |> File.read!() |> String.match?(~r/^dtoverlay=mcp251xfd/m)),
   do:
     Mix.raise("""
     config/maby/config.txt: Zeile dtoverlay=mcp251xfd,… fehlt oder ist auskommentiert.
     Quarzfrequenz und Interrupt-GPIO des MCP2518FD eintragen (siehe Kommentar dort).
     """)

# Use shoehorn to start the main application. See the shoehorn
# library documentation for more control in ordering how OTP
# applications are started and handling failures.

config :shoehorn, init: [:nerves_runtime, :nerves_pack]

# Enable the system startup guard to check that all OTP applications
# started. If they didn't and you're on a Nerves system that supports
# test runs of new firmware, the firmware will automatically roll
# back to the previous version. Delete this if implementing your own
# way of validating that firmware is good.
config :nerves_runtime, startup_guard_enabled: true

# Erlinit can be configured without a rootfs_overlay. See
# https://github.com/nerves-project/erlinit/ for more information on
# configuring erlinit.

# Advance the system clock on devices without a real-time clock.
config :nerves, :erlinit, update_clock: true

# IEx-Konsole auf der seriellen Schnittstelle (115200 8N1):
#   maby:   UART0 an GPIO 14 (TXD) / GPIO 15 (RXD) = ttyAMA0 (miniuart-bt in config/maby/config.txt)
#   yellow: Debug-UART des Home Assistant Yellow = ttyAMA2
config :nerves, :erlinit, ctty: if(board == "maby", do: "ttyAMA0", else: "ttyAMA2")

# Default to not starting so that the console logger isn't started. See
# runtime.exs for logger configuration.
config :logger, :default_handler, false

# Configure the device for SSH IEx prompt access and firmware updates
#
# * See https://nerves-ssh.hexdocs.pm/readme.html for general SSH configuration
# * See https://ssh-subsystem-fwup.hexdocs.pm/readme.html for firmware updates

keys =
  System.user_home!()
  |> Path.join(".ssh/id_{rsa,ecdsa,ed25519}.pub")
  |> Path.wildcard()

if keys == [],
  do:
    Mix.raise("""
    No SSH public keys found in ~/.ssh. An ssh authorized key is needed to
    log into the Nerves device and update firmware on it using ssh.
    See your project's config.exs for this error message.
    """)

# Zusätzlich Passwort-Login, wenn beim Bauen MABY_SSH_PASSWORD gesetzt ist (Benutzer "maby"):
#   MABY_SSH_PASSWORD=… mix firmware   →   ssh maby@nerves.local
# Das Passwort steht im Klartext in der Firmware – nur für den Teamaufbau, nicht weitergeben.
ssh_password = System.get_env("MABY_SSH_PASSWORD")

config :nerves_ssh,
  authorized_keys: Enum.map(keys, &File.read!/1),
  user_passwords: if(ssh_password not in [nil, ""], do: [{"maby", ssh_password}], else: [])

# Configure the network using vintage_net
#
# Update regulatory_domain to your 2-letter country code E.g., "US"
#
# See https://github.com/nerves-networking/vintage_net for more information
config :vintage_net,
  regulatory_domain: "00",
  config: [
    {"usb0", %{type: VintageNetDirect}},
    {"eth0",
     %{
       type: VintageNetEthernet,
       ipv4: %{method: :dhcp}
     }},
    {"wlan0", %{type: VintageNetWiFi}}
  ]

config :mdns_lite,
  # The `hosts` key specifies what hostnames mdns_lite advertises.  `:hostname`
  # advertises the device's hostname.local. For the official Nerves systems, this
  # is "nerves-<4 digit serial#>.local".  The `"nerves"` host causes mdns_lite
  # to advertise "nerves.local" for convenience. If more than one Nerves device
  # is on the network, it is recommended to delete "nerves" from the list
  # because otherwise any of the devices may respond to nerves.local leading to
  # unpredictable behavior.

  hosts: [:hostname, "nerves"],
  ttl: 120,

  # Advertise the following services over mDNS.
  services: [
    %{
      protocol: "ssh",
      transport: "tcp",
      port: 22
    },
    %{
      protocol: "sftp-ssh",
      transport: "tcp",
      port: 22
    },
    %{
      protocol: "http",
      transport: "tcp",
      port: 80
    },
    %{
      protocol: "epmd",
      transport: "tcp",
      port: 4369
    }
  ]

# MABY-Platine: echter Bus can0 mit CAN FD, 1 Mbit/s Arbitrierung, 2 Mbit/s Daten (AM263P4)
config :firmware, :can_link,
  enabled: board == "maby",
  bus: "can0",
  bitrate: 1_000_000,
  dbitrate: 2_000_000,
  fd: true,
  restart_ms: 100

# Entwicklungsaufbau (yellow): vcan0 (CAN FD) anlegen und Slaves auf dem Mac anbinden:
#   Python-Simulator über socketcand (TCP 29536, klassisches CAN)
#   Maximilians Slave im Container über die UDP-Brücke (29540, CAN FD), siehe WEBAPP/dev/README.md
config :firmware, :can_dev,
  enabled: board == "yellow",
  bus: "vcan0",
  fd: true,
  socketcand: true,
  listen: "eth0",
  port: 29536,
  udp_port: 29540

# MABY-Weboberfläche auf Port 80: http://nerves.local/ (Benutzer/Passwort siehe config.exs)
config :maby_ui, MabyUiWeb.Endpoint, http: [ip: {0, 0, 0, 0}, port: 80], server: true

# XCP-Master spricht direkt SocketCAN; bis das Interface läuft, versucht Maby.Device sekündlich
# neu zu verbinden.
# A2L: /data/maby.a2l hat Vorrang (in der Oberfläche unter „Signale & A2L“ hochladen, wird ohne
# Neustart geladen), sonst die des Python-Simulators – deren EPK passt nicht zum AM263P4, Schreiben
# bleibt dann gesperrt. CAN-IDs kommen aus der A2L (sonst 0x7E0/0x7E1).
transport =
  case board do
    # Platine: CAN FD mit Bitratenumschaltung (BRS) für die Datenphase mit 2 Mbit/s
    "maby" ->
      {Maby.Xcp.Transport.SocketCan, interface: "can0", fd: true, brs: true}

    # Entwicklung: kurze Nachrichten klassisch, damit auch der Python-Simulator hinter
    # socketcand (kann kein CAN FD) antwortet; Maximilians Slave nimmt beides an
    "yellow" ->
      {Maby.Xcp.Transport.SocketCan, interface: "vcan0", fd: true, short_as_classic: true}
  end

config :maby_ui, :device,
  start: true,
  a2l: "a2l/maby_sim.a2l",
  a2l_override: "/data/maby.a2l",
  bitrate: 1_000_000,
  fd: true,
  timeout: 200,
  event_cycles_ms: %{"model_step" => 2},
  transport: transport

# Dashboards der Weboberfläche auf der beschreibbaren Datenpartition (übersteht Updates)
config :maby_ui, :dashboards_dir, "/data/dashboards"

# Import target specific config. This must remain at the bottom
# of this file so it overrides the configuration defined above.
# Uncomment to use target specific configurations

# import_config "#{Mix.target()}.exs"
