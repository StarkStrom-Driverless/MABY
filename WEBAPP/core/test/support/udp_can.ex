defmodule Maby.Xcp.Transport.UdpCan do
  @moduledoc """
  NUR FÜR TESTS: CAN FD über UDP auf localhost, Gegenstück zum UDP-Testtreiber für
  Maximilians Linux-Emulation (`REALTIME/TOOLS/SIL/test_udp`). Damit lässt sich der
  echte XCP-Slave (XCPlite) ohne `vcan` testen, z. B. in CI.

  Ein Datagramm = `struct canfd_frame` (72 Byte). Kanal n: der Slave empfängt auf
  `base + n` und sendet an `base + 100 + n`.

  Optionen: `base: 29700`, `channel: 6`, `rx_id: 0x7E1`, `pad: 0x55`.
  """

  @behaviour Maby.Xcp.Transport
  use GenServer

  alias Maby.Can.Frame

  @impl Maby.Xcp.Transport
  def start_link(owner, opts), do: GenServer.start_link(__MODULE__, {owner, opts})

  @impl Maby.Xcp.Transport
  def send_frame(pid, id, data), do: GenServer.call(pid, {:send, id, data})

  @impl GenServer
  def init({owner, opts}) do
    base = Keyword.get(opts, :base, 29700)
    ch = Keyword.get(opts, :channel, 6)

    case :gen_udp.open(base + 100 + ch, [
           :binary,
           active: true,
           ip: {127, 0, 0, 1},
           reuseaddr: true
         ]) do
      {:ok, sock} ->
        {:ok,
         %{
           owner: owner,
           sock: sock,
           dest: base + ch,
           rx_id: Keyword.get(opts, :rx_id, 0x7E1),
           pad: Keyword.get(opts, :pad, 0x55)
         }}

      {:error, reason} ->
        {:stop, {:udp, reason}}
    end
  end

  @impl GenServer
  def handle_call({:send, id, data}, _from, s) do
    {:reply, :gen_udp.send(s.sock, {127, 0, 0, 1}, s.dest, Frame.encode_fd(id, data, pad: s.pad)),
     s}
  end

  @impl GenServer
  def handle_info({:udp, _sock, _ip, _port, bin}, s) do
    with {:ok, %{id: id, data: data}} when id == s.rx_id <- Frame.decode(bin),
         do: send(s.owner, {:can_rx, id, data})

    {:noreply, s}
  end

  def handle_info(_msg, s), do: {:noreply, s}

  @impl GenServer
  def terminate(_reason, s), do: :gen_udp.close(s.sock)
end
