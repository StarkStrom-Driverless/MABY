defmodule Firmware.CanDev do
  @moduledoc """
  Entwicklungsaufbau: CAN-Bus über das Netzwerk freigeben.

  Legt beim Start `vcan0` an (mit `fd: true` CAN-FD-fähig, MTU 72) und bindet Slaves auf dem
  Mac an `vcan0` an:

      Python-Simulator (klassisch): Mac ──TCP──► socketcand ◄──► vcan0 ◄── XCP-Master
      Maximilians Slave (CAN FD):   Mac-Container ──UDP──► CanUdpBridge ◄──► vcan0 ◄── XCP-Master

  Der XCP-Master auf dem Pi sieht ganz normalen SocketCAN-Verkehr, genau wie später am
  echten Bus. Sobald die finale Platine da ist, wird diese Komponente abgeschaltet.

  Konfiguration (`config/target.exs`):

      config :firmware, :can_dev, enabled: true, bus: "vcan0", fd: true,
        socketcand: true, listen: "eth0", port: 29536, udp_port: 29540
  """

  use Supervisor
  require Logger

  @defaults [enabled: false, bus: "vcan0", fd: false, socketcand: true, listen: "eth0", port: 29536, udp_port: nil]

  def start_link(opts \\ []), do: Supervisor.start_link(__MODULE__, opts, name: __MODULE__)

  @doc "Aktuelle Einstellungen (Standardwerte + Konfiguration + Optionen)."
  def config(opts \\ []) do
    @defaults |> Keyword.merge(Application.get_env(:firmware, :can_dev, [])) |> Keyword.merge(opts)
  end

  @impl true
  def init(opts) do
    cfg = config(opts)
    :ok = ensure_vcan(cfg[:bus], cfg[:fd])

    children = socketcand_child(cfg) ++ bridge_child(cfg)

    Supervisor.init(children, strategy: :one_for_one)
  end

  # socketcand (TCP, nur klassisches CAN) für den Python-Simulator
  defp socketcand_child(cfg) do
    if cfg[:socketcand] do
      args = ["-i", cfg[:bus], "-l", cfg[:listen], "-p", to_string(cfg[:port]), "-q"]
      Logger.info("[CanDev] socketcand #{Enum.join(args, " ")} – Python-Slave verbinden mit Port #{cfg[:port]}")
      [{MuonTrap.Daemon, ["socketcand", args, [log_output: :info, log_prefix: "socketcand: "]]}]
    else
      []
    end
  end

  # UDP-Brücke (CAN FD) für Maximilians Slave im Container
  defp bridge_child(cfg) do
    if cfg[:udp_port], do: [{Firmware.CanUdpBridge, bus: cfg[:bus], port: cfg[:udp_port]}], else: []
  end

  @doc "Legt ein vcan-Interface an (falls nötig), stellt bei CAN FD die MTU 72 ein und schaltet es ein."
  def ensure_vcan(bus, fd \\ false) do
    unless File.exists?("/sys/class/net/#{bus}") do
      {_, 0} = System.cmd("ip", ["link", "add", "dev", bus, "type", "vcan"], stderr_to_stdout: true)
    end

    # Die MTU lässt sich bei vcan nur im ausgeschalteten Zustand ändern
    {_, 0} = System.cmd("ip", ["link", "set", "down", bus], stderr_to_stdout: true)
    {_, 0} = System.cmd("ip", ["link", "set", bus, "mtu", if(fd, do: "72", else: "16")], stderr_to_stdout: true)
    {_, 0} = System.cmd("ip", ["link", "set", "up", bus], stderr_to_stdout: true)
    :ok
  end

  @doc "Kurzer Status für die IEx-Konsole."
  def status do
    cfg = config()
    ip = with {:ok, addrs} <- :inet.getifaddrs(), do: ipv4_of(addrs, cfg[:listen])

    %{
      bus: cfg[:bus],
      # vcan meldet operstate immer "unknown" – deshalb das IFF_UP-Flag (0x1) prüfen
      bus_up: up?(cfg[:bus]),
      fd: cfg[:fd],
      socketcand: if(Process.whereis(__MODULE__) && cfg[:socketcand], do: :running, else: :stopped),
      python_slave_from_mac: "--interface socketcand --host #{ip} --port #{cfg[:port]} --channel #{cfg[:bus]}",
      slave_from_mac: "cd WEBAPP/dev && MABY_PI_HOST=#{ip} docker compose up slave",
      udp_bridge: if(Process.whereis(Firmware.CanUdpBridge), do: Firmware.CanUdpBridge.stats(), else: :stopped)
    }
  end

  defp up?(bus) do
    case File.read("/sys/class/net/#{bus}/flags") do
      {:ok, "0x" <> hex} -> (String.trim(hex) |> String.to_integer(16) |> Bitwise.band(1)) == 1
      _ -> false
    end
  end

  defp ipv4_of(addrs, ifname) do
    addrs
    |> Enum.find_value("?", fn {name, opts} ->
      if to_string(name) == ifname,
        do: opts |> Keyword.get_values(:addr) |> Enum.find(&(tuple_size(&1) == 4)) |> then(&(&1 && :inet.ntoa(&1)))
    end)
    |> to_string()
  end
end
