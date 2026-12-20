defmodule Maby.Xcp.Transport.SocketCan do
  @moduledoc """
  SocketCAN über das Erlang-Modul `:socket` (ohne C-Code), geprüft in Spike S1.

  Optionen:
    * `interface: "vcan0"`, `rx_id: 0x7E1`
    * `fd: true` – CAN FD (Socket-Option CAN_RAW_FD_FRAMES, Frames bis 64 Byte); bei `vcan`
      muss die Schnittstelle dafür MTU 72 haben (`ip link set can6 mtu 72`)
    * `pad: 0x55` – Füllbyte bis zur nächsten gültigen FD-Länge, `brs: true` – Bitratenumschaltung
    * `short_as_classic: true` – Nachrichten bis 8 Byte als klassische Frames senden (nur
      Entwicklungsaufbau: dann versteht auch ein klassischer Slave hinter socketcand den Master;
      CAN-FD-Knoten nehmen klassische Frames ohnehin an)

  Der Kernel filtert auf `rx_id` (CAN_RAW_FILTER), empfangen wird ohne Blockieren (select).
  """

  @behaviour Maby.Xcp.Transport
  use GenServer
  import Bitwise
  require Logger

  alias Maby.Can.Frame

  @pf_can 29
  @can_raw 1
  @sol_can_raw 101
  @can_raw_filter 1
  @can_raw_fd_frames 5
  @filter_mask 0x7FF ||| 0x8000_0000 ||| 0x4000_0000

  @impl Maby.Xcp.Transport
  def start_link(owner, opts), do: GenServer.start_link(__MODULE__, {owner, opts})

  @impl Maby.Xcp.Transport
  def send_frame(pid, id, data), do: GenServer.call(pid, {:send, id, data})

  @impl GenServer
  def init({owner, opts}) do
    interface = Keyword.get(opts, :interface, "vcan0")
    rx_id = Keyword.get(opts, :rx_id, 0x7E1)
    fd = Keyword.get(opts, :fd, false)

    with {:ok, ifindex} <- ifindex(interface),
         {:ok, sock} <- :socket.open(@pf_can, :raw, @can_raw),
         :ok <- enable_fd(sock, fd),
         :ok <- big_receive_buffer(sock),
         :ok <- :socket.bind(sock, Frame.sockaddr(ifindex)),
         :ok <-
           :socket.setopt_native(
             sock,
             {@sol_can_raw, @can_raw_filter},
             <<rx_id::little-32, @filter_mask::little-32>>
           ) do
      fd_opts = [
        pad: Keyword.get(opts, :pad, 0x55),
        flags: if(Keyword.get(opts, :brs, false), do: Frame.brs_flag(), else: 0)
      ]

      state = %{
        owner: owner,
        sock: sock,
        interface: interface,
        fd: fd,
        fd_opts: fd_opts,
        short_classic: Keyword.get(opts, :short_as_classic, false)
      }

      {:ok, recv_next(state)}
    else
      {:error, reason} -> {:stop, {:socketcan, interface, reason}}
    end
  end

  @impl GenServer
  def handle_call({:send, id, data}, _from, state) do
    frame =
      cond do
        not state.fd -> Frame.encode(id, data)
        state.short_classic and byte_size(data) <= 8 -> Frame.encode(id, data)
        true -> Frame.encode_fd(id, data, state.fd_opts)
      end

    {:reply, :socket.send(state.sock, frame), state}
  end

  @impl GenServer
  def handle_info({:"$socket", sock, :select, _ref}, %{sock: sock} = state),
    do: {:noreply, recv_next(state)}

  def handle_info({:"$socket", sock, :abort, info}, %{sock: sock} = state),
    do: {:stop, {:socket_abort, info}, state}

  def handle_info(_msg, state), do: {:noreply, state}

  @impl GenServer
  def terminate(_reason, state), do: :socket.close(state.sock)

  # Alle vorhandenen Frames abholen, danach auf die nächste select-Nachricht warten
  defp recv_next(state) do
    case :socket.recv(state.sock, if(state.fd, do: 72, else: 16), :nowait) do
      {:ok, bin} ->
        with {:ok, %{id: id, data: data}} <- Frame.decode(bin),
             do: send(state.owner, {:can_rx, id, data})

        recv_next(state)

      {:select, _info} ->
        state

      {:error, reason} ->
        Logger.error("[SocketCan] recv: #{inspect(reason)}")
        exit({:recv_failed, reason})
    end
  end

  defp enable_fd(_sock, false), do: :ok

  defp enable_fd(sock, true),
    do: :socket.setopt_native(sock, {@sol_can_raw, @can_raw_fd_frames}, <<1::native-32>>)

  # Großer Empfangspuffer (1 MiB): Kurze Pausen der BEAM (GC, viel Last in der Oberfläche)
  # dürfen keine CAN-Frames kosten – bei 500 Hz und CAN FD kommen über 1000 Frames/s.
  # SO_RCVBUFFORCE (braucht root, auf dem Pi gegeben) umgeht die Grenze net.core.rmem_max;
  # klappt das nicht, bleibt es beim normalen SO_RCVBUF (vom Kernel begrenzt).
  @sol_socket 1
  @so_rcvbufforce 33
  @rcvbuf 1_048_576
  defp big_receive_buffer(sock) do
    case :socket.setopt_native(sock, {@sol_socket, @so_rcvbufforce}, <<@rcvbuf::native-32>>) do
      :ok -> :ok
      {:error, _} -> with({:error, _} <- :socket.setopt(sock, {:socket, :rcvbuf}, @rcvbuf), do: :ok)
    end
  end

  defp ifindex(interface) do
    case File.read("/sys/class/net/#{interface}/ifindex") do
      {:ok, s} -> {:ok, s |> String.trim() |> String.to_integer()}
      {:error, _} -> {:error, {:no_interface, interface}}
    end
  end
end
