defmodule Firmware.CanSpike do
  @moduledoc """
  Spike S1: SocketCAN unter Nerves mit dem Erlang-Modul `:socket`, ohne C-Code.

  Auf dem Gerät in der IEx-Konsole (per `ssh nerves.local`):

      Firmware.CanSpike.run()

  Jeder Schritt meldet ✅ oder ❌. Das Ergebnis wird zusätzlich als Map zurückgegeben,
  damit es ins ADR übernommen werden kann.

  Für den späteren Einsatz am echten Bus (SPI-zu-CAN-Adapter) mit `run("can0")`.
  """

  import Bitwise

  # Werte aus den Linux-Headern (linux/socket.h, linux/can.h, linux/can/raw.h)
  @pf_can 29
  @can_raw 1
  @sol_can_raw 101
  @can_raw_filter 1
  @can_eff_flag 0x8000_0000
  @can_rtr_flag 0x4000_0000
  @can_sff_mask 0x0000_07FF
  @filter_mask @can_sff_mask ||| @can_eff_flag ||| @can_rtr_flag

  @xcp_master_id 0x7F0
  @frame_size 16

  # ------------------------------------------------------------------ öffentliche API

  @doc "Führt alle Prüfschritte aus und gibt eine Zusammenfassung zurück."
  def run(ifname \\ "vcan0", opts \\ []) do
    burst = Keyword.get(opts, :burst, 10_000)
    bitrate = Keyword.get(opts, :bitrate, 1_000_000)
    IO.puts("\n=== MABY Spike S1: SocketCAN mit :socket auf #{ifname} ===\n")
    otp = System.otp_release()
    kernel = File.read!("/proc/version") |> String.split() |> Enum.at(2, "?")
    IO.puts("OTP #{otp} · Linux #{kernel}\n")

    results =
      with {:ok, _} <- step("1  Kernel hat CAN (/proc/net/can)", fn -> kernel_can() end),
           {:ok, _} <- step("2  Interface #{ifname} vorhanden und aktiv", fn -> ensure_interface(ifname, bitrate) end),
           {:ok, idx} <- step("3  Interface-Index ermitteln", fn -> ifindex(ifname) end),
           {:ok, {tx, rx, bind_mode}} <- step("4  Sockets öffnen und binden", fn -> open_pair(idx) end),
           {:ok, filter} <- step("5  Empfangsfilter setzen (nur 0x7F0)", fn -> set_filter(rx, @xcp_master_id) end),
           {:ok, _} <- step("6  XCP-CONNECT senden und empfangen", fn -> roundtrip(tx, rx, filter) end),
           {:ok, _} <- step("7  Empfang ohne Blockieren (select)", fn -> select_receive(tx, rx) end),
           {:ok, rate} <- step("8  Durchsatz (#{burst} Frames)", fn -> throughput(tx, rx, burst) end) do
        close([tx, rx])
        %{result: :ok, otp: otp, kernel: kernel, ifindex: idx, bind: bind_mode, filter: filter, throughput: rate}
      else
        {:error, reason} -> %{result: :error, otp: otp, kernel: kernel, reason: reason}
      end

    IO.puts("\n=== Ergebnis: #{if results.result == :ok, do: "✅ S1 bestanden", else: "❌ S1 nicht bestanden"} ===\n")
    results
  end

  @doc "Kodiert einen klassischen CAN-Frame (struct can_frame, 16 Byte, Little Endian)."
  def encode_frame(id, data) when is_integer(id) and is_binary(data) and byte_size(data) <= 8 do
    len = byte_size(data)
    <<id::little-32, len, 0, 0, 0, data::binary, 0::size((8 - len) * 8)>>
  end

  @doc "Dekodiert einen klassischen CAN-Frame."
  def decode_frame(<<id::little-32, len, _pad, _res0, _len8_dlc, data::binary-8>>) when len <= 8 do
    {:ok, %{id: id &&& 0x1FFF_FFFF, extended: (id &&& @can_eff_flag) != 0, data: binary_part(data, 0, len)}}
  end

  def decode_frame(other), do: {:error, {:bad_frame, other}}

  @doc """
  Native Adresse für bind/sendto (`struct sockaddr_can`).

  Wichtig: `:socket` setzt das Familienfeld (`can_family`, 2 Byte) selbst und kopiert `addr`
  direkt dahinter. `addr` beginnt deshalb mit den 2 Füllbytes vor `can_ifindex`, NICHT mit
  der Familie. Enthält `addr` die Familie noch einmal, ist alles um 2 Byte verschoben und der
  Kernel liest einen falschen ifindex (→ :enodev bei bind, :enxio bei sendto).
  """
  def sockaddr(ifindex), do: %{family: @pf_can, addr: <<0::16, ifindex::little-32, 0::64, 0::64>>}

  # ------------------------------------------------------------------ Schritte

  defp kernel_can do
    if File.dir?("/proc/net/can"),
      do: {:ok, "CAN-Kern geladen"},
      else: {:error, "kein /proc/net/can – Kernel ohne CONFIG_CAN (Standard-nerves_system_rpi4?)"}
  end

  defp ensure_interface(ifname, bitrate) do
    vcan? = String.starts_with?(ifname, "vcan")

    created =
      cond do
        File.exists?("/sys/class/net/#{ifname}") -> :ok
        vcan? -> ip(["link", "add", "dev", ifname, "type", "vcan"])
        true -> {:error, "#{ifname} existiert nicht (SPI-zu-CAN-Adapter und Overlay aktiv?)"}
      end

    with :ok <- created,
         :ok <- if(vcan?, do: :ok, else: ip(["link", "set", ifname, "type", "can", "bitrate", "#{bitrate}"])),
         :ok <- ip(["link", "set", "up", ifname]) do
      {:ok, "#{ifname} ist aktiv" <> if(vcan?, do: "", else: " (#{bitrate} bit/s)")}
    end
  end

  defp ifindex(ifname) do
    sysfs = "/sys/class/net/#{ifname}/ifindex" |> File.read!() |> String.trim() |> String.to_integer()

    # Gegenprobe zum Problem aus dem Elixir-Forum (:gifindex lieferte dort einen unbrauchbaren Index)
    ioctl =
      with {:ok, s} <- :socket.open(@pf_can, :raw, @can_raw) do
        r = :socket.ioctl(s, :gifindex, String.to_charlist(ifname))
        :socket.close(s)
        r
      end

    {:ok, sysfs, "sysfs=#{sysfs}, :gifindex=#{inspect(ioctl)}"}
  end

  defp open_pair(idx) do
    with {:ok, tx} <- :socket.open(@pf_can, :raw, @can_raw),
         {:ok, rx} <- :socket.open(@pf_can, :raw, @can_raw) do
      _ = :socket.setopt(rx, {:socket, :rcvbuf}, 4 * 1024 * 1024)

      case {:socket.bind(tx, sockaddr(idx)), :socket.bind(rx, sockaddr(idx))} do
        {:ok, :ok} ->
          {:ok, {tx, rx, :ifindex}, "beide Sockets an ifindex #{idx} gebunden"}

        other ->
          # Rückfall: an alle CAN-Interfaces binden (ifindex 0) und mit Zieladresse senden
          close([tx, rx])
          {:ok, tx} = :socket.open(@pf_can, :raw, @can_raw)
          {:ok, rx} = :socket.open(@pf_can, :raw, @can_raw)

          with :ok <- :socket.bind(tx, sockaddr(0)), :ok <- :socket.bind(rx, sockaddr(0)) do
            Process.put(:can_dest, sockaddr(idx))
            {:ok, {tx, rx, :any}, "bind mit ifindex scheiterte (#{inspect(other)}), Rückfall ifindex 0 + sendto"}
          end
      end
    end
  end

  defp set_filter(rx, id) do
    filter = <<id::little-32, @filter_mask::little-32>>

    case :socket.setopt_native(rx, {@sol_can_raw, @can_raw_filter}, filter) do
      :ok -> {:ok, true, "CAN_RAW_FILTER gesetzt"}
      {:error, reason} -> {:ok, false, "Filter nicht möglich (#{inspect(reason)}) – Filterung in Elixir nötig"}
    end
  rescue
    e -> {:ok, false, "setopt_native nicht verfügbar (#{Exception.message(e)}) – Filterung in Elixir nötig"}
  end

  defp roundtrip(tx, rx, filter) do
    connect = encode_frame(@xcp_master_id, <<0xFF, 0x00>>)
    other = encode_frame(0x123, <<1, 2, 3>>)
    with :ok <- send_frame(tx, other) |> tag(:send_0x123),
         :ok <- send_frame(tx, connect) |> tag(:send_connect) do
      check_roundtrip(recv_until(rx, 500, []), filter)
    end
  end

  defp check_roundtrip(received, filter) do
    ids = Enum.map(received, & &1.id)

    cond do
      not Enum.any?(received, &(&1.id == @xcp_master_id and &1.data == <<0xFF, 0x00>>)) ->
        {:error, "CONNECT-Frame nicht empfangen (empfangen: #{inspect(ids)})"}

      filter and 0x123 in ids ->
        {:error, "Filter wirkt nicht: 0x123 wurde trotzdem empfangen"}

      true ->
        {:ok, ids, "empfangen: #{Enum.map_join(ids, ", ", &"0x#{Integer.to_string(&1, 16)}")}"}
    end
  end

  defp select_receive(tx, rx) do
    case :socket.recv(rx, @frame_size, :nowait) do
      {:select, {:select_info, _, handle}} ->
        :ok = send_frame(tx, encode_frame(@xcp_master_id, <<0xFD>>))

        receive do
          {:"$socket", ^rx, :select, ^handle} ->
            {:ok, frame} = :socket.recv(rx, @frame_size, :nowait)
            {:ok, decoded} = decode_frame(frame)
            {:ok, decoded, "Nachricht {:\"$socket\", _, :select, _} erhalten → passt zu GenServer"}
        after
          1000 -> {:error, "keine select-Nachricht innerhalb 1 s"}
        end

      {:ok, frame} ->
        {:ok, frame, "Frame lag bereits im Puffer"}

      other ->
        {:error, "recv(:nowait) lieferte #{inspect(other)}"}
    end
  end

  defp throughput(tx, rx, n) do
    parent = self()

    receiver =
      spawn(fn ->
        count = count_frames(rx, 0, n)
        send(parent, {:received, count})
      end)

    t0 = System.monotonic_time(:microsecond)
    for i <- 1..n, do: :ok = send_frame(tx, encode_frame(@xcp_master_id, <<i::little-32, 0, 0, 0, 0>>))
    t_send = System.monotonic_time(:microsecond) - t0

    count =
      receive do
        {:received, c} -> c
      after
        10_000 ->
          Process.exit(receiver, :kill)
          0
      end

    t_total = System.monotonic_time(:microsecond) - t0
    rate = round(count / (t_total / 1_000_000))
    detail = "#{count}/#{n} empfangen, #{rate} Frames/s (Senden #{div(t_send, 1000)} ms, gesamt #{div(t_total, 1000)} ms)"
    # Klassisches CAN mit 1 Mbit/s schafft max. ca. 8 000 Frames/s – das ist die Messlatte.
    if count >= n * 0.99, do: {:ok, rate, detail}, else: {:error, "Verluste: " <> detail}
  end

  # ------------------------------------------------------------------ Hilfsfunktionen

  defp send_frame(sock, frame) do
    case Process.get(:can_dest) do
      nil -> :socket.send(sock, frame)
      dest -> :socket.sendto(sock, frame, dest)
    end
  end

  defp recv_until(rx, timeout_ms, acc) do
    case :socket.recv(rx, @frame_size, timeout_ms) do
      {:ok, frame} ->
        {:ok, decoded} = decode_frame(frame)
        recv_until(rx, 100, [decoded | acc])

      {:error, :timeout} ->
        Enum.reverse(acc)
    end
  end

  defp count_frames(_rx, count, n) when count >= n, do: count

  defp count_frames(rx, count, n) do
    case :socket.recv(rx, @frame_size, 1000) do
      {:ok, _} -> count_frames(rx, count + 1, n)
      {:error, :timeout} -> count
    end
  end

  defp ip(args) do
    case System.cmd("ip", args, stderr_to_stdout: true) do
      {_, 0} -> :ok
      {out, code} -> {:error, "ip #{Enum.join(args, " ")} → Exit #{code}: #{String.trim(out)}"}
    end
  rescue
    e -> {:error, "Befehl ip nicht ausführbar (iproute2 im System?): #{Exception.message(e)}"}
  end

  defp tag(:ok, _), do: :ok
  defp tag({:error, reason}, what), do: {:error, "#{what}: #{inspect(reason)}"}

  defp close(socks), do: Enum.each(socks, &:socket.close/1)

  defp step(title, fun) do
    result =
      try do
        fun.()
      rescue
        e -> {:error, Exception.message(e)}
      catch
        kind, value -> {:error, "#{kind}: #{inspect(value)}"}
      end

    case result do
      {:ok, value, detail} ->
        IO.puts("✅ #{title} – #{detail}")
        {:ok, value}

      {:ok, detail} ->
        IO.puts("✅ #{title} – #{detail}")
        {:ok, detail}

      {:error, reason} ->
        IO.puts("❌ #{title} – #{inspect(reason)}")
        {:error, {title, reason}}
    end
  end
end
