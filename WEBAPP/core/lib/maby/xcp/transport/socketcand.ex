defmodule Maby.Xcp.Transport.Socketcand do
  @moduledoc """
  CAN über TCP zu einem socketcand im Raw-Modus (linux-can/socketcand).

  Einsatz: Entwicklung auf dem Mac (z. B. `mix phx.server`) gegen den Pi oder gegen den
  Simulator (`python -m maby_xcp.simserver`), sowie die Tests von maby_core.

  Optionen: `host: "192.168.1.50"`, `port: 29536`, `channel: "vcan0"`, `rx_id: 0x7F1`.
  """

  @behaviour Maby.Xcp.Transport
  use GenServer
  require Logger

  @impl Maby.Xcp.Transport
  def start_link(owner, opts), do: GenServer.start_link(__MODULE__, {owner, opts})

  @impl Maby.Xcp.Transport
  def send_frame(pid, id, data), do: GenServer.call(pid, {:send, id, data})

  @impl GenServer
  def init({owner, opts}) do
    host = opts |> Keyword.get(:host, "127.0.0.1") |> String.to_charlist()
    port = Keyword.get(opts, :port, 29536)
    channel = Keyword.get(opts, :channel, "vcan0")

    with {:ok, sock} <- :gen_tcp.connect(host, port, [:binary, active: false, nodelay: true], 3000),
         {:ok, rest} <- expect(sock, "< hi >", ""),
         :ok <- :gen_tcp.send(sock, "< open #{channel} >"),
         {:ok, rest} <- expect(sock, "< ok >", rest),
         :ok <- :gen_tcp.send(sock, "< rawmode >"),
         {:ok, rest} <- expect(sock, "< ok >", rest) do
      :ok = :inet.setopts(sock, active: true)
      state = %{owner: owner, sock: sock, rx_id: Keyword.get(opts, :rx_id, 0x7F1), buf: ""}
      {:ok, parse(rest, state)}
    else
      {:error, reason} -> {:stop, {:socketcand, "#{host}:#{port}", reason}}
    end
  end

  @impl GenServer
  def handle_call({:send, id, data}, _from, state) do
    ident = if id > 0x7FF, do: hex(id, 8), else: hex(id, 3)
    bytes = data |> :binary.bin_to_list() |> Enum.map_join(" ", &Integer.to_string(&1, 16))
    msg = "< send #{ident} #{Integer.to_string(byte_size(data), 16)} #{bytes} >"
    {:reply, :gen_tcp.send(state.sock, msg), state}
  end

  @impl GenServer
  def handle_info({:tcp, sock, data}, %{sock: sock} = state), do: {:noreply, parse(state.buf <> data, state)}
  def handle_info({:tcp_closed, sock}, %{sock: sock} = state), do: {:stop, :socketcand_closed, state}
  def handle_info({:tcp_error, sock, reason}, %{sock: sock} = state), do: {:stop, {:socketcand_error, reason}, state}
  def handle_info(_msg, state), do: {:noreply, state}

  # Puffer in vollständige "< … >"-Nachrichten zerlegen
  defp parse(buf, state) do
    case :binary.split(buf, ">") do
      [msg, rest] ->
        handle_msg(String.trim(msg), state)
        parse(rest, state)

      [incomplete] ->
        %{state | buf: incomplete}
    end
  end

  defp handle_msg("< frame " <> body, state) do
    case String.split(body, " ", parts: 3) do
      [ident, _ts, hex_data] ->
        id = String.to_integer(ident, 16)
        if id == state.rx_id, do: send(state.owner, {:can_rx, id, Base.decode16!(String.trim(hex_data), case: :mixed)})

      [ident, _ts] ->
        id = String.to_integer(ident, 16)
        if id == state.rx_id, do: send(state.owner, {:can_rx, id, <<>>})

      _ ->
        Logger.warning("[Socketcand] unverständlich: #{body}")
    end
  end

  defp handle_msg(other, _state), do: Logger.debug("[Socketcand] #{other}")

  defp expect(sock, token, buf) do
    case :binary.split(buf, token) do
      [_before, rest] ->
        {:ok, rest}

      [_] ->
        case :gen_tcp.recv(sock, 0, 3000) do
          {:ok, data} -> expect(sock, token, buf <> data)
          {:error, reason} -> {:error, {:handshake, token, reason}}
        end
    end
  end

  defp hex(n, width), do: n |> Integer.to_string(16) |> String.pad_leading(width, "0")
end
