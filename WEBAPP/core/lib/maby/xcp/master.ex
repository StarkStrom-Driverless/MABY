defmodule Maby.Xcp.Master do
  @moduledoc """
  XCP-Master auf CAN (ein Slave, eine DAQ-Liste).

  Der Prozess besitzt den Transport, schickt Befehle, ordnet Antworten zu und dekodiert
  DAQ-Daten. Abgeschlossene Abtastungen gehen als `{:xcp_daq, ts_ns, [{signal, raw}]}` an
  `daq_to` (Standard: der startende Prozess).

  Befehle laufen streng nacheinander. Zusammengesetzte Abläufe wie `write/3` (SET_MTA +
  DOWNLOAD) werden komplett im Master ausgeführt und können sich daher nicht mit
  Befehlen anderer Aufrufer vermischen.

  Optionen:
    * `transport: {Maby.Xcp.Transport.SocketCan, interface: "can6", fd: true}` oder
      `{Maby.Xcp.Transport.Socketcand, host: "…", port: 29536}` (nur klassisches CAN)
    * `tx_id: 0x7E0`, `rx_id: 0x7E1` (TI-Slave; der Python-Simulator nutzt 0x7F0/0x7F1,
      `Maby.Device` übernimmt die IDs aus der A2L)
    * `timeout: 200` – ms pro Befehl (über das LAN großzügiger als die 50 ms aus der Spezifikation)
  """

  use GenServer

  alias Maby.Xcp.{Daq, Protocol}

  # ---------------------------------------------------------------- API

  def start_link(opts),
    do: GenServer.start_link(__MODULE__, Keyword.put_new(opts, :daq_to, self()))

  @doc "CONNECT; liefert die Eigenschaften des Slaves."
  def connect(m), do: call(m, :connect)

  def disconnect(m), do: call(m, :disconnect)

  @doc "GET_STATUS (Lebenszeichen)."
  def get_status(m), do: call(m, {:command, Protocol.get_status()})

  @doc "Speicher lesen (beliebige Länge, in Stücken zu max. MAX_CTO-1 Byte)."
  def read(m, address, length), do: call(m, {:read, address, length})

  @doc "Speicher schreiben (SET_MTA + DOWNLOAD in Stücken zu max. MAX_CTO-2 Byte)."
  def write(m, address, data), do: call(m, {:write, address, data})

  @doc "COPY_CAL_PAGE: Arbeitsseite (RAM, Seite 0) in den Flash (Seite 1) übernehmen."
  def save_calibration(m), do: call(m, {:command, Protocol.copy_cal_page(0, 0, 0, 1)}, 5_000)

  @doc "DAQ-Liste konfigurieren und starten. `signals` braucht :name, :address, :size."
  def start_daq(m, signals, event, opts \\ []),
    do: call(m, {:start_daq, signals, event, opts}, 5_000)

  def stop_daq(m), do: call(m, :stop_daq)

  @doc """
  Event-Kanäle des Slaves (GET_DAQ_PROCESSOR_INFO + GET_DAQ_EVENT_INFO + UPLOAD des Namens):
  `{:ok, %{prescaler: bool, events: [%{num: 0, name: "model_step", cycle_ns: nil | ns}]}}`.
  """
  def events(m), do: call(m, :events, 5_000)

  def info(m), do: GenServer.call(m, :info)

  defp call(m, req, timeout \\ 2_000) do
    GenServer.call(m, req, timeout)
  catch
    :exit, {:timeout, _} -> {:error, :timeout}
    :exit, {:noproc, _} -> {:error, :not_running}
    :exit, reason -> {:error, {:exit, reason}}
  end

  # ---------------------------------------------------------------- Prozess

  @impl true
  def init(opts) do
    {mod, topts} = Keyword.fetch!(opts, :transport)
    rx_id = Keyword.get(opts, :rx_id, 0x7E1)

    case mod.start_link(self(), Keyword.put(topts, :rx_id, rx_id)) do
      {:ok, tpid} ->
        {:ok,
         %{
           tmod: mod,
           tpid: tpid,
           tx_id: Keyword.get(opts, :tx_id, 0x7E0),
           timeout: Keyword.get(opts, :timeout, 200),
           daq_to: Keyword.fetch!(opts, :daq_to),
           props: nil,
           order: :little,
           waiting: nil,
           decoder: nil
         }}

      {:error, reason} ->
        {:stop, {:transport, reason}}
    end
  end

  @impl true
  def handle_call(:info, _from, s),
    do: {:reply, %{props: s.props, daq_running: s.decoder != nil}, s}

  def handle_call(req, _from, s) do
    {reply, s} = run(req, s)
    {:reply, reply, s}
  end

  # Frames, die während eines Befehls nicht abgeholt wurden (DAQ, verspätete Antworten)
  @impl true
  def handle_info({:can_rx, _id, data}, s), do: {:noreply, handle_frame(data, s)}

  def handle_info({:EXIT, tpid, reason}, %{tpid: tpid} = s),
    do: {:stop, {:transport_down, reason}, s}

  def handle_info(_msg, s), do: {:noreply, s}

  # ---------------------------------------------------------------- Abläufe

  defp run(:connect, s) do
    with {:ok, payload, s} <- command(Protocol.connect(), s),
         {:ok, props} <- Protocol.parse_connect(payload) do
      {{:ok, props}, %{s | props: props, order: props.byte_order}}
    else
      {:error, reason, s} -> {{:error, reason}, s}
      {:error, reason} -> {{:error, reason}, s}
    end
  end

  defp run(:disconnect, s) do
    case command(Protocol.disconnect(), s) do
      {:ok, _, s} -> {:ok, %{s | props: nil, decoder: nil}}
      {:error, r, s} -> {{:error, r}, %{s | props: nil, decoder: nil}}
    end
  end

  defp run({:command, cmd}, s) do
    case command(cmd, s) do
      {:ok, payload, s} -> {{:ok, payload}, s}
      {:error, r, s} -> {{:error, r}, s}
    end
  end

  defp run({:read, address, length}, s) do
    chunk = max_cto(s) - 1

    result =
      Enum.reduce_while(
        Stream.iterate(0, &(&1 + chunk)) |> Enum.take_while(&(&1 < length)),
        {<<>>, s},
        fn off, {acc, s} ->
          n = min(chunk, length - off)

          case command(Protocol.short_upload(n, address + off), s) do
            {:ok, data, s} -> {:cont, {acc <> binary_part(data, 0, n), s}}
            {:error, r, s} -> {:halt, {:error, r, s}}
          end
        end
      )

    case result do
      {:error, r, s} -> {{:error, r}, s}
      {data, s} -> {{:ok, data}, s}
    end
  end

  defp run({:write, address, data}, s) do
    chunk = max_cto(s) - 2

    with {:ok, _, s} <- command(Protocol.set_mta(address), s),
         {:ok, s} <- download_chunks(data, chunk, s) do
      {:ok, s}
    else
      {:error, r, s} -> {{:error, r}, s}
    end
  end

  defp run({:start_daq, signals, event, opts}, s) do
    with {:ok, _, s} <- stop_if_running(s),
         {:ok, info, s} <- command(Protocol.get_daq_processor_info(), s),
         {:ok, info} <- Protocol.parse_daq_processor_info(info, s.order),
         {:ok, res, s} <- command(Protocol.get_daq_resolution_info(), s),
         {:ok, res} <- Protocol.parse_resolution_info(res, s.order),
         {:ok, plan} <-
           Daq.plan(signals,
             max_dto: max_dto(s),
             header_size: info.header_size,
             timestamp_size: res.timestamp_size
           ),
         {:ok, s} <- configure(plan, event, opts, s),
         {:ok, <<first_pid, _::binary>>, s} <- command(Protocol.start_stop_daq_list(2, 0), s),
         {:ok, _, s} <- command(Protocol.start_stop_synch(1), s) do
      dec = Daq.decoder(plan, first_pid, s.order, res.timestamp_ns_per_tick, info.id_field)

      {{:ok, %{odts: length(plan.odts), first_pid: first_pid, id_field: info.id_field}},
       %{s | decoder: dec}}
    else
      {:error, r, s} -> {{:error, r}, s}
      {:error, r} -> {{:error, r}, s}
    end
  end

  defp run(:events, s) do
    with {:ok, info, s} <- command(Protocol.get_daq_processor_info(), s),
         {:ok, info} <- Protocol.parse_daq_processor_info(info, s.order),
         {:ok, events, s} <- event_infos(info.max_event, s) do
      {{:ok, %{prescaler: info.prescaler, header_size: info.header_size, events: events}}, s}
    else
      {:error, r, s} -> {{:error, r}, s}
      {:error, r} -> {{:error, r}, s}
    end
  end

  defp run(:stop_daq, s) do
    case stop_if_running(s) do
      {:ok, _, s} -> {:ok, s}
      {:error, r, s} -> {{:error, r}, s}
    end
  end

  defp event_infos(count, s) do
    Enum.reduce_while(0..(count - 1)//1, {:ok, [], s}, fn n, {:ok, acc, s} ->
      with {:ok, raw, s} <- command(Protocol.get_daq_event_info(n), s),
           {:ok, ev} <- Protocol.parse_event_info(raw),
           {:ok, name, s} <- upload(ev.name_length, s) do
        {:cont, {:ok, acc ++ [%{num: n, name: name, cycle_ns: ev.cycle_ns}], s}}
      else
        {:error, r, s} -> {:halt, {:error, r, s}}
        {:error, r} -> {:halt, {:error, r, s}}
      end
    end)
  end

  # UPLOAD ab der MTA, die der Slave gesetzt hat (z. B. Eventname), in Stücken zu MAX_CTO-1
  defp upload(0, s), do: {:ok, "", s}

  defp upload(n, s), do: upload(n, <<>>, s)

  defp upload(0, acc, s), do: {:ok, acc, s}

  defp upload(n, acc, s) do
    k = min(n, max_cto(s) - 1)

    case command(Protocol.upload(k), s) do
      {:ok, data, s} -> upload(n - k, acc <> binary_part(data, 0, k), s)
      err -> err
    end
  end

  defp stop_if_running(%{decoder: nil} = s), do: {:ok, nil, s}

  defp stop_if_running(s) do
    case command(Protocol.start_stop_synch(0), s) do
      {:ok, p, s} -> {:ok, p, %{s | decoder: nil}}
      {:error, r, s} -> {:error, r, %{s | decoder: nil}}
    end
  end

  defp configure(plan, event, opts, s) do
    odts = plan.odts

    cmds =
      [Protocol.free_daq(), Protocol.alloc_daq(1), Protocol.alloc_odt(0, length(odts))] ++
        (odts
         |> Enum.with_index()
         |> Enum.map(fn {entries, i} -> Protocol.alloc_odt_entry(0, i, length(entries)) end)) ++
        (odts
         |> Enum.with_index()
         |> Enum.flat_map(fn
           {[], _i} ->
             []

           {entries, i} ->
             [
               Protocol.set_daq_ptr(0, i, 0)
               | Enum.map(entries, &Protocol.write_daq(&1.size, &1.address))
             ]
         end)) ++
        [
          Protocol.set_daq_list_mode(
            0,
            event,
            Keyword.put_new(opts, :timestamp, plan.timestamp_size > 0)
          )
        ]

    Enum.reduce_while(cmds, {:ok, s}, fn cmd, {:ok, s} ->
      case command(cmd, s) do
        {:ok, _, s} -> {:cont, {:ok, s}}
        {:error, r, s} -> {:halt, {:error, {r, cmd}, s}}
      end
    end)
  end

  defp download_chunks(<<>>, _chunk, s), do: {:ok, s}

  defp download_chunks(data, chunk, s) do
    n = min(chunk, byte_size(data))
    part = binary_part(data, 0, n)
    rest = binary_part(data, n, byte_size(data) - n)

    case command(Protocol.download(part), s) do
      {:ok, _, s} -> download_chunks(rest, chunk, s)
      err -> err
    end
  end

  # ---------------------------------------------------------------- ein Befehl, eine Antwort

  # Sendet einen Befehl und wartet synchron auf RES (0xFF) oder ERR (0xFE).
  # DAQ-Frames, die in der Zwischenzeit ankommen, werden normal verarbeitet.
  defp command(cmd, s) do
    bin = Protocol.to_slave_order(cmd, s.order)

    case s.tmod.send_frame(s.tpid, s.tx_id, bin) do
      :ok -> await(s, System.monotonic_time(:millisecond) + s.timeout)
      {:error, reason} -> {:error, {:send, reason}, s}
    end
  end

  defp await(s, deadline) do
    remaining = max(deadline - System.monotonic_time(:millisecond), 0)

    receive do
      {:can_rx, _id, <<0xFF, payload::binary>>} -> {:ok, payload, s}
      {:can_rx, _id, <<0xFE, code, _::binary>>} -> {:error, {:xcp, Protocol.error_name(code)}, s}
      {:can_rx, _id, data} -> await(handle_frame(data, s), deadline)
      {:EXIT, tpid, reason} when tpid == s.tpid -> exit({:transport_down, reason})
    after
      remaining -> {:error, :timeout, s}
    end
  end

  defp handle_frame(<<pid, _::binary>> = data, %{decoder: dec} = s)
       when dec != nil and pid < 0xFC do
    before = s.decoder.dropped

    s =
      case Daq.feed(dec, data) do
        {:sample, ts, values, dec} ->
          send(s.daq_to, {:xcp_daq, ts, values})
          %{s | decoder: dec}

        {:more, dec} ->
          %{s | decoder: dec}
      end

    # Abtastung unvollständig (ein ODT-Frame fehlte): Frames sind unterwegs verloren gegangen
    if s.decoder.dropped > before, do: send(s.daq_to, {:xcp_daq_incomplete, s.decoder.dropped - before})
    s
  end

  defp handle_frame(_data, s), do: s

  defp max_cto(%{props: %{max_cto: n}}), do: n
  defp max_cto(_), do: 8
  defp max_dto(%{props: %{max_dto: n}}), do: n
  defp max_dto(_), do: 8
end
