defmodule Firmware.CanLink do
  @moduledoc """
  Echter CAN-FD-Bus auf der MABY-Platine: MCP2518FD am SPI (Treiber `mcp251xfd`, Overlay in
  `config/maby/config.txt`) als `can0`.

  Stellt Bitraten und CAN FD ein und schaltet das Interface ein. Fehlt `can0` (Overlay falsch,
  Chip nicht bestückt) oder schlägt `ip` fehl, wird alle 2 s erneut versucht, statt die
  Firmware anzuhalten – die Weboberfläche bleibt erreichbar und zeigt „Steuergerät getrennt“.
  Nach einem Bus-off startet der Treiber den Controller nach `restart_ms` selbst neu.

  Konfiguration (`config/target.exs`):

      config :firmware, :can_link, bus: "can0", bitrate: 1_000_000, dbitrate: 2_000_000,
        fd: true, restart_ms: 100
  """

  use GenServer
  require Logger

  @defaults [bus: "can0", bitrate: 1_000_000, dbitrate: 2_000_000, fd: true, restart_ms: 100]
  @retry_ms 2_000

  def start_link(opts \\ []), do: GenServer.start_link(__MODULE__, opts, name: __MODULE__)

  def config(opts \\ []),
    do: @defaults |> Keyword.merge(Application.get_env(:firmware, :can_link, [])) |> Keyword.merge(opts)

  @doc "Argumente für `ip link set <bus> type can …` (ohne up/down)."
  def type_args(cfg) do
    base = ["link", "set", cfg[:bus], "type", "can", "bitrate", to_string(cfg[:bitrate])]
    fd = if cfg[:fd], do: ["dbitrate", to_string(cfg[:dbitrate]), "fd", "on"], else: ["fd", "off"]
    base ++ fd ++ ["restart-ms", to_string(cfg[:restart_ms])]
  end

  @doc "Zustand für die IEx-Konsole: Einstellungen, ob `can0` existiert und läuft, `ip -details`."
  def status, do: GenServer.call(__MODULE__, :status)

  @impl true
  def init(opts) do
    send(self(), :setup)
    {:ok, %{cfg: config(opts), up: false, last_error: nil}}
  end

  @impl true
  def handle_info(:setup, s) do
    case setup(s.cfg) do
      :ok ->
        Logger.info("[CanLink] #{s.cfg[:bus]} läuft: #{Enum.join(type_args(s.cfg), " ")}")
        {:noreply, %{s | up: true, last_error: nil}}

      {:error, msg} ->
        if msg != s.last_error, do: Logger.error("[CanLink] #{s.cfg[:bus]}: #{msg} – neuer Versuch alle 2 s")
        Process.send_after(self(), :setup, @retry_ms)
        {:noreply, %{s | up: false, last_error: msg}}
    end
  end

  @impl true
  def handle_call(:status, _from, s) do
    {details, _} = System.cmd("ip", ["-details", "-statistics", "link", "show", s.cfg[:bus]], stderr_to_stdout: true)
    {:reply, %{config: s.cfg, up: s.up, last_error: s.last_error, ip: details}, s}
  end

  defp setup(cfg) do
    bus = cfg[:bus]

    cond do
      not File.exists?("/sys/class/net/#{bus}") ->
        {:error, "Interface fehlt (Overlay mcp251xfd in config.txt, SPI, Interrupt-Pin, Quarz prüfen)"}

      true ->
        with :ok <- ip(["link", "set", "down", bus]),
             :ok <- ip(type_args(cfg)),
             :ok <- ip(["link", "set", "up", bus]) do
          :ok
        end
    end
  end

  defp ip(args) do
    case System.cmd("ip", args, stderr_to_stdout: true) do
      {_, 0} -> :ok
      {out, code} -> {:error, "ip #{Enum.join(args, " ")} → #{code}: #{String.trim(out)}"}
    end
  end
end
