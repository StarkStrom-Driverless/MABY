defmodule Firmware.CanUdpBridge do
  @moduledoc """
  Entwicklungsaufbau: CAN-FD-Brücke über UDP zwischen `vcan0` auf dem Pi und einem Slave
  auf dem Mac (Maximilians XCP-Slave im Container, `WEBAPP/dev`):

      Pi: XCP-Master ── vcan0 ◄──► CanUdpBridge ──UDP──► Mac: can_udp_bridge.py ◄──► can6 ── XCP-Slave

  Ein UDP-Datagramm = ein SocketCAN-Frame unverändert (`canfd_frame` 72 Byte oder
  `can_frame` 16 Byte). Ersetzt socketcand für CAN FD (socketcand 0.6.1 kann kein FD).

  Die Gegenstelle meldet sich jede Sekunde mit einem leeren Datagramm; an deren Absender
  (auch hinter NAT) gehen die Frames von `vcan0`. Kommt 5 s nichts, wird nichts mehr gesendet.

  Eigene Frames des Sockets empfängt SocketCAN nicht zurück – es entstehen keine Schleifen.
  """

  use GenServer
  require Logger

  @pf_can 29
  @can_raw 1
  @sol_can_raw 101
  @can_raw_fd_frames 5
  @peer_timeout_ms 5_000

  def start_link(opts), do: GenServer.start_link(__MODULE__, opts, name: __MODULE__)

  @doc "Zähler und Gegenstelle für die IEx-Konsole."
  def stats, do: GenServer.call(__MODULE__, :stats)

  @impl true
  def init(opts) do
    bus = Keyword.get(opts, :bus, "vcan0")
    port = Keyword.get(opts, :port, 29540)

    with {:ok, ifindex} <- ifindex(bus),
         {:ok, sock} <- :socket.open(@pf_can, :raw, @can_raw),
         :ok <- :socket.setopt_native(sock, {@sol_can_raw, @can_raw_fd_frames}, <<1::native-32>>),
         :ok <- :socket.bind(sock, Maby.Can.Frame.sockaddr(ifindex)),
         {:ok, udp} <- :gen_udp.open(port, [:binary, active: true]) do
      Logger.info("[CanUdpBridge] #{bus} <-> UDP-Port #{port}, warte auf Gegenstelle")
      state = %{bus: bus, port: port, sock: sock, udp: udp, peer: nil, peer_seen: 0, to_peer: 0, from_peer: 0}
      {:ok, recv_can(state)}
    else
      {:error, reason} -> {:stop, {:can_udp_bridge, bus, reason}}
    end
  end

  @impl true
  def handle_call(:stats, _from, s) do
    peer = if s.peer, do: "#{:inet.ntoa(elem(s.peer, 0))}:#{elem(s.peer, 1)}", else: nil
    {:reply, %{bus: s.bus, udp_port: s.port, peer: peer, peer_active: peer_active?(s), to_peer: s.to_peer, from_peer: s.from_peer}, s}
  end

  @impl true
  def handle_info({:udp, _udp, ip, port, data}, s) do
    if s.peer != {ip, port}, do: Logger.info("[CanUdpBridge] Gegenstelle #{:inet.ntoa(ip)}:#{port}")
    s = %{s | peer: {ip, port}, peer_seen: now()}

    case byte_size(data) do
      n when n in [16, 72] ->
        _ = :socket.send(s.sock, data)
        {:noreply, %{s | from_peer: s.from_peer + 1}}

      _ ->
        {:noreply, s}
    end
  end

  def handle_info({:"$socket", sock, :select, _ref}, %{sock: sock} = s), do: {:noreply, recv_can(s)}
  def handle_info({:"$socket", sock, :abort, info}, %{sock: sock} = s), do: {:stop, {:socket_abort, info}, s}
  def handle_info(_msg, s), do: {:noreply, s}

  @impl true
  def terminate(_reason, s) do
    :socket.close(s.sock)
    :gen_udp.close(s.udp)
  end

  # Alle Frames von vcan0 an die Gegenstelle weiterreichen, dann auf das nächste select warten
  defp recv_can(s) do
    case :socket.recv(s.sock, 72, :nowait) do
      {:ok, frame} ->
        s =
          if peer_active?(s) do
            {ip, port} = s.peer
            _ = :gen_udp.send(s.udp, ip, port, frame)
            %{s | to_peer: s.to_peer + 1}
          else
            s
          end

        recv_can(s)

      {:select, _} ->
        s

      {:error, reason} ->
        exit({:recv_failed, reason})
    end
  end

  defp peer_active?(%{peer: nil}), do: false
  defp peer_active?(s), do: now() - s.peer_seen < @peer_timeout_ms

  defp now, do: System.monotonic_time(:millisecond)

  defp ifindex(bus) do
    case File.read("/sys/class/net/#{bus}/ifindex") do
      {:ok, x} -> {:ok, x |> String.trim() |> String.to_integer()}
      {:error, _} -> {:error, {:no_interface, bus}}
    end
  end
end
