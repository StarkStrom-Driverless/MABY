defmodule Maby.Device do
  @moduledoc """
  Das Steuergerät aus Sicht der Anwendung: A2L + XCP-Master + Prüfungen.

    * hält die Verbindung (Lebenszeichen jede Sekunde, automatische Wiederverbindung,
      laufende Messung wird danach fortgesetzt)
    * prüft die EPK: passt die A2L nicht zur Firmware, ist Schreiben gesperrt (F-FW-04)
    * liest/schreibt Größen per Name mit Bereichs- und Schreibschutzprüfung und
      Rücklesen (F-PAR-02/04/11)
    * startet Messungen mit Buslast-Abschätzung (NF-02)
    * verteilt Ereignisse an Abonnenten (`subscribe/1`):
      `{:maby, :daq, %{t: s, values: %{name => wert}}}`, `{:maby, :status, status}`,
      `{:maby, :param, name, wert}`

  Optionen:
    * `a2l: pfad`, `transport: {modul, opts}`, `timeout: 200`, `name: __MODULE__`
    * `a2l_override: "/data/maby.a2l"` – wird statt `a2l` genommen, sobald die Datei existiert.
      Neue oder geänderte A2L-Dateien lädt das Gerät vor jedem Verbindungsversuch nach
      (z. B. per `scp` auf den Pi kopiert, ohne Neustart).
    * `bitrate: 1_000_000`, `data_bitrate: 2_000_000`, `fd: false` – nur für die Buslast-Abschätzung
    * `tx_id`/`rx_id` – CAN-IDs, falls nicht in der A2L (`XCP_ON_CAN`); Standard 0x7E0/0x7E1
    * `event_cycles_ms: %{"model_step" => 2}` – Raster für Events, deren Zykluszeit der Slave
      nicht meldet (XCPlite meldet 0)

  Die Raster (Event-Kanäle) fragt das Gerät nach jedem Verbindungsaufbau beim Slave ab
  (GET_DAQ_EVENT_INFO). Kann der Slave Prescaler, kommen abgeleitete Raster (10/100 ms) dazu.
  """

  use GenServer
  require Logger

  alias Maby.A2L
  alias Maby.A2L.Signal
  alias Maby.Xcp.{Daq, Master}

  # Ersatz, falls der Slave GET_DAQ_EVENT_INFO nicht kann (Schnittstellenbeschreibung, E-4)
  @fallback_events [
    %{label: "2ms", num: 0, rate: 500.0, prescaler: 1},
    %{label: "10ms", num: 1, rate: 100.0, prescaler: 1},
    %{label: "100ms", num: 2, rate: 10.0, prescaler: 1}
  ]
  @bus_load_limit 0.70
  @max_signals 40
  # Rate für Events ohne bekannte Zykluszeit (nur für die Buslast-Abschätzung, vorsichtig)
  @unknown_rate 1000.0
  # Nach dem (Neu-)Start einer Messung zählen Lücken erst ab dann als Verlust: Die Umkonfiguration
  # selbst ist eine gewollte Pause (z. B. wenn ein weiterer Browser Signale dazunimmt).
  @settle_ms 300

  # ---------------------------------------------------------------- API
  def start_link(opts),
    do: GenServer.start_link(__MODULE__, opts, name: Keyword.get(opts, :name, __MODULE__))

  def subscribe(dev \\ __MODULE__), do: GenServer.call(dev, {:subscribe, self()})
  def status(dev \\ __MODULE__), do: GenServer.call(dev, :status)
  def signals(dev \\ __MODULE__), do: GenServer.call(dev, :signals)

  @doc """
  Angaben zur geladenen A2L: `path`, `override` (Ersatzdatei aktiv?), `override_path`,
  `module`, `epk`, `signals` (Anzahl), `size`, `mtime` (Unix-Sekunden).
  """
  def a2l_info(dev \\ __MODULE__), do: GenServer.call(dev, :a2l_info)

  @doc """
  A2L sofort neu laden (z. B. nach dem Hochladen einer Ersatzdatei), statt erst beim nächsten
  Verbindungsaufbau. Ist das Steuergerät verbunden, wird mit der neuen A2L neu verbunden
  (EPK prüfen, Raster abfragen); eine laufende Messung läuft weiter, wenn es ihre Signale noch
  gibt. `{:ok, a2l_info}` oder `{:error, meldung}` (dann bleibt die bisherige A2L aktiv).
  """
  def reload_a2l(dev \\ __MODULE__), do: GenServer.call(dev, :reload_a2l, 15_000)
  def read(dev \\ __MODULE__, name), do: GenServer.call(dev, {:read, name}, 5_000)
  def read_all_parameters(dev \\ __MODULE__), do: GenServer.call(dev, :read_params, 10_000)
  def write(dev \\ __MODULE__, name, value), do: GenServer.call(dev, {:write, name, value}, 5_000)
  def save_to_flash(dev \\ __MODULE__), do: GenServer.call(dev, :save_flash, 10_000)
  @doc "Verfügbare Raster (Labels wie \"10ms\" oder Eventname) und das Standardraster."
  def events(dev \\ __MODULE__), do: GenServer.call(dev, :events)

  @doc """
  Messung starten: `start_daq(names)`, `start_daq(names, "10ms")` oder `start_daq(dev, names, event)`.
  Ohne Raster (oder `nil`) gilt das Standardraster (10 ms, sonst das erste).
  """
  def start_daq(names) when is_list(names), do: start_daq(__MODULE__, names, nil)
  def start_daq(names, event) when is_list(names), do: start_daq(__MODULE__, names, event)
  def start_daq(dev, names) when is_list(names), do: start_daq(dev, names, nil)
  def start_daq(dev, names, event), do: GenServer.call(dev, {:start_daq, names, event}, 10_000)
  def stop_daq(dev \\ __MODULE__), do: GenServer.call(dev, :stop_daq, 5_000)

  @doc """
  Schnellstes Raster, mit dem diese Signale unter die Buslast-Grenze passen:
  `{:ok, %{event: "2ms", load: 0.31}}` oder `{:error, meldung}`. Startet nichts.
  """
  def daq_fit(names) when is_list(names), do: daq_fit(__MODULE__, names)
  def daq_fit(dev, names), do: GenServer.call(dev, {:daq_fit, names})

  @doc """
  Grobe Buslast einer Messung. `opts`: `bitrate`, `fd`, `data_bitrate`, `max_dto`,
  `header_size` (oder nur die Bitrate als Zahl: klassisches CAN, 1-Byte-Kopf).
  Frame-Längen mit Bitstuffing geschätzt, siehe `Notizen/Schnittstellen.md` Abschnitt 10.
  """
  def bus_load(signals, rate_hz, bitrate) when is_integer(bitrate),
    do: bus_load(signals, rate_hz, bitrate: bitrate)

  def bus_load(signals, rate_hz, opts) do
    fd = Keyword.get(opts, :fd, false)
    header = Keyword.get(opts, :header_size, 1)

    {:ok, plan} =
      Daq.plan(signals,
        max_dto: Keyword.get(opts, :max_dto, if(fd, do: 64, else: 8)),
        header_size: header
      )

    seconds =
      plan.odts
      |> Enum.with_index()
      |> Enum.map(fn {entries, i} ->
        bytes =
          header + Enum.sum(Enum.map(entries, & &1.size)) +
            if(i == 0, do: plan.timestamp_size, else: 0)

        frame_seconds(
          bytes,
          fd,
          Keyword.get(opts, :bitrate, 1_000_000),
          Keyword.get(opts, :data_bitrate, 2_000_000)
        )
      end)
      |> Enum.sum()

    seconds * rate_hz
  end

  # Klassisch: 44 Bit Rahmen + Daten, ca. 15 % Stuffing, 3 Bit Pause
  defp frame_seconds(n, false, bitrate, _), do: ((44 + 8 * n) * 1.15 + 3) / bitrate

  # CAN FD: Arbitrierung und Ende mit Nominalrate, DLC/Daten/CRC mit Datenrate
  defp frame_seconds(n, true, bitrate, data_bitrate) do
    len = Maby.Can.Frame.fd_length(n)
    crc = if len > 16, do: 21, else: 17
    33 / bitrate + ((5 + 8 * len) * 1.1 + crc + 4 + 6) / data_bitrate
  end

  # ---------------------------------------------------------------- Prozess
  @impl true
  def init(opts) do
    Process.flag(:trap_exit, true)
    {db, a2l_src} = load_a2l(opts)

    s = %{
      db: db,
      a2l_src: a2l_src,
      opts: opts,
      bitrate: Keyword.get(opts, :bitrate, 1_000_000),
      master: nil,
      events: @fallback_events,
      xcp: %{max_dto: 8, header_size: 1},
      subs: MapSet.new(),
      connected: false,
      epk_ecu: nil,
      last_error: nil,
      daq: nil,
      restore: nil,
      samples: 0,
      timeline: Maby.Timeline.new(),
      q: new_quality(),
      rate: 0.0,
      rate_t0: now_ms(),
      last_gap_ms: 0,
      missed: 0,
      missed_total: 0,
      reconnects: 0
    }

    send(self(), :tick)
    {:ok, s}
  end

  @impl true
  def handle_call({:subscribe, pid}, _from, s) do
    Process.monitor(pid)
    {:reply, :ok, %{s | subs: MapSet.put(s.subs, pid)}}
  end

  def handle_call(:status, _from, s), do: {:reply, status_map(s), s}

  def handle_call(:events, _from, s),
    do: {:reply, %{events: Enum.map(s.events, & &1.label), default: default_event(s)}, s}

  def handle_call(:signals, _from, s),
    do: {:reply, s.db.signals |> Map.values() |> Enum.sort_by(& &1.name), s}

  def handle_call(:a2l_info, _from, s), do: {:reply, a2l_info_map(s), s}

  def handle_call(:reload_a2l, _from, s) do
    path = a2l_path(s.opts)

    try do
      db = A2L.load(path)
      if db.module in [nil, "unknown"], do: raise("kein MODULE gefunden")
      if map_size(db.signals) == 0, do: raise("keine Messgrößen oder Parameter gefunden")
      Logger.info("[Device] A2L neu geladen: #{path} (#{map_size(db.signals)} Signale)")
      s = %{s | db: db, a2l_src: a2l_source(path)}

      # verbunden: mit der neuen A2L neu verbinden (EPK, Raster); Messung über restore fortsetzen
      s =
        if s.connected do
          stop_master(s.master)
          restore = if s.daq, do: {s.daq.names, s.daq.event}, else: s.restore
          s = %{s | master: nil, connected: false, daq: nil, rate: 0.0, missed: 0}
          try_connect(%{s | restore: keep_restore(restore, db)})
        else
          %{s | restore: keep_restore(s.restore, db)}
        end

      {:reply, {:ok, a2l_info_map(s)}, broadcast_status(s)}
    rescue
      e -> {:reply, {:error, "A2L nicht lesbar: " <> Exception.message(e)}, s}
    end
  end

  def handle_call({:read, name}, _from, s), do: reply(do_read(name, s), s)

  def handle_call(:read_params, _from, s) do
    result =
      s.db.signals
      |> Map.values()
      |> Enum.filter(&(&1.kind == :characteristic and &1.supported))
      |> Enum.reduce_while({:ok, %{}}, fn sig, {:ok, acc} ->
        case do_read(sig.name, s) do
          {:ok, v} -> {:cont, {:ok, Map.put(acc, sig.name, v)}}
          err -> {:halt, err}
        end
      end)

    reply(result, s)
  end

  def handle_call({:write, name, value}, _from, s) do
    with {:ok, sig} <- signal(name, s),
         :ok <- check_writable(sig, value, s),
         raw = Daq.encode_value(value_to_raw(sig, value), sig.type, s.db.byte_order),
         :ok <- master_ok(Master.write(s.master, sig.address, raw)),
         {:ok, back} <- do_read(name, s),
         :ok <- check_readback(sig, value, back) do
      broadcast(s, {:maby, :param, name, back})
      {:reply, {:ok, back}, s}
    else
      err -> {:reply, err, s}
    end
  end

  def handle_call(:save_flash, _from, s) do
    cond do
      not s.connected ->
        {:reply, {:error, "Keine Verbindung zum Steuergerät"}, s}

      not epk_ok?(s) ->
        {:reply, {:error, "A2L passt nicht zur Firmware (EPK) – Speichern gesperrt"}, s}

      true ->
        case Master.save_calibration(s.master) do
          {:error, {:xcp, :cmd_unknown}} ->
            {:reply,
             {:error, "Das Steuergerät kann noch nicht im Flash speichern (COPY_CAL_PAGE fehlt)"},
             s}

          other ->
            reply(master_ok(other), s)
        end
    end
  end

  def handle_call({:start_daq, names, event}, _from, s) do
    case do_start_daq(names, event, s) do
      {:ok, s} -> {:reply, {:ok, status_map(s)}, broadcast_status(s)}
      {:error, msg} -> {:reply, {:error, msg}, s}
    end
  end

  def handle_call({:daq_fit, names}, _from, s), do: {:reply, do_daq_fit(names, s), s}

  def handle_call(:stop_daq, _from, s) do
    if s.master, do: Master.stop_daq(s.master)
    s = %{s | daq: nil, restore: nil, rate: 0.0}
    {:reply, :ok, broadcast_status(s)}
  end

  @impl true
  def handle_info(:tick, s) do
    Process.send_after(self(), :tick, 1_000)
    s = if s.connected, do: s |> heartbeat() |> retry_restore(), else: try_connect(s)
    {:noreply, s |> update_rate() |> broadcast_status()}
  end

  def handle_info({:xcp_daq, ts_ns, raw_values}, s) do
    values =
      Map.new(raw_values, fn {sig, raw} ->
        {sig.name, raw_to_value(sig, Daq.decode_value(raw, sig.type, s.db.byte_order))}
      end)

    {t, tl} = Maby.Timeline.advance(s.timeline, ts_ns / 1.0e9, System.monotonic_time(:microsecond) / 1.0e6)
    broadcast(s, {:maby, :daq, %{t: t, values: values}})
    {:noreply, %{s | samples: s.samples + 1, timeline: tl, q: track_quality(s.q, t, s.daq)}}
  end

  # Master meldet unvollständige Abtastungen (CAN-Frames unterwegs verloren). Im Unterschied zu
  # lost_samples (Lücken in der Zeit des Slaves) liegt die Ursache dann sicher beim Transport.
  def handle_info({:xcp_daq_incomplete, n}, s), do: {:noreply, %{s | q: %{s.q | incomplete: s.q.incomplete + n}}}

  def handle_info({:EXIT, pid, reason}, %{master: pid} = s) do
    {:noreply, lost(s, "Verbindung verloren: #{short(reason)}") |> broadcast_status()}
  end

  def handle_info({:DOWN, _ref, :process, pid, _}, s),
    do: {:noreply, %{s | subs: MapSet.delete(s.subs, pid)}}

  def handle_info(_msg, s), do: {:noreply, s}

  # ---------------------------------------------------------------- Verbindung
  # A2L: Ersatzdatei (z. B. /data/maby.a2l) hat Vorrang; geladen wird nur, wenn sie sich geändert hat
  defp load_a2l(opts) do
    path =
      case Keyword.get(opts, :a2l_override) do
        nil -> Keyword.fetch!(opts, :a2l)
        o -> if File.regular?(o), do: o, else: Keyword.fetch!(opts, :a2l)
      end

    {A2L.load(path), a2l_source(path)}
  end

  defp a2l_source(path) do
    case File.stat(path, time: :posix) do
      {:ok, st} -> {path, st.mtime, st.size}
      _ -> {path, nil, nil}
    end
  end

  defp a2l_path(opts) do
    case Keyword.get(opts, :a2l_override) do
      nil -> Keyword.fetch!(opts, :a2l)
      o -> if File.regular?(o), do: o, else: Keyword.fetch!(opts, :a2l)
    end
  end

  defp a2l_info_map(s) do
    {path, mtime, size} = s.a2l_src
    override = Keyword.get(s.opts, :a2l_override)

    %{
      path: path,
      override: override != nil and path == override,
      override_path: override,
      module: s.db.module,
      epk: s.db.epk,
      signals: map_size(s.db.signals),
      size: size,
      mtime: mtime
    }
  end

  defp maybe_reload_a2l(s) do
    path = a2l_path(s.opts)

    if a2l_source(path) == s.a2l_src do
      s
    else
      try do
        {db, src} = {A2L.load(path), a2l_source(path)}
        if db.module in [nil, "unknown"], do: raise("kein MODULE gefunden")
        Logger.info("[Device] A2L geladen: #{path} (#{map_size(db.signals)} Signale)")
        %{s | db: db, a2l_src: src, restore: keep_restore(s.restore, db)}
      rescue
        e ->
          Logger.warning("[Device] A2L #{path} nicht lesbar: #{Exception.message(e)}")
          %{s | a2l_src: a2l_source(path)}
      end
    end
  end

  defp try_connect(s) do
    s = maybe_reload_a2l(s)

    opts = [
      transport: Keyword.fetch!(s.opts, :transport),
      timeout: Keyword.get(s.opts, :timeout, 200),
      tx_id: s.db.can_id_master || Keyword.get(s.opts, :tx_id, 0x7E0),
      rx_id: s.db.can_id_slave || Keyword.get(s.opts, :rx_id, 0x7E1)
    ]

    with {:ok, m} <- Master.start_link(opts),
         {:ok, props} <- Master.connect(m),
         {:ok, epk} <- read_epk(m, s.db) do
      {events, header} = discover_events(m, s)
      xcp = %{max_dto: props.max_dto, header_size: header}

      s = %{
        s
        | master: m,
          connected: true,
          epk_ecu: epk,
          last_error: nil,
          events: events,
          xcp: xcp
      }

      if epk != s.db.epk and s.db.epk != nil,
        do:
          Logger.warning(
            "[Device] EPK passt nicht: Steuergerät #{inspect(epk)}, A2L #{inspect(s.db.epk)}"
          )

      restore_daq(s)
    else
      {:error, reason} ->
        stop_master(s.master)

        %{
          s
          | master: nil,
            connected: false,
            last_error: "Verbindung fehlgeschlagen: #{short(reason)}"
        }
    end
  catch
    :exit, reason ->
      %{
        s
        | master: nil,
          connected: false,
          last_error: "Verbindung fehlgeschlagen: #{short(reason)}"
      }
  end

  # Raster beim Slave abfragen; ohne GET_DAQ_EVENT_INFO die festen Raster aus der Spezifikation
  defp discover_events(m, s) do
    case Master.events(m) do
      {:ok, %{events: [_ | _]} = info} ->
        {build_events(info, Keyword.get(s.opts, :event_cycles_ms, %{})), info.header_size}

      other ->
        Logger.info("[Device] Event-Kanäle nicht abfragbar (#{inspect(other)}), feste Raster")
        {@fallback_events, header_size(other)}
    end
  end

  defp header_size({:ok, %{header_size: h}}), do: h
  defp header_size(_), do: 1

  @doc false
  def build_events(%{prescaler: prescaler, events: evs}, cycles_ms) do
    base =
      Enum.map(evs, fn e ->
        ms = if e.cycle_ns, do: e.cycle_ns / 1.0e6, else: cycles_ms[e.name]

        %{
          label: if(ms, do: fmt(ms * 1.0) <> "ms", else: e.name),
          num: e.num,
          rate: ms && 1000 / ms,
          prescaler: 1,
          base_ms: ms
        }
      end)

    derived =
      for b <- base,
          prescaler,
          b.base_ms,
          target <- [10, 100],
          target > b.base_ms,
          p = target / b.base_ms,
          p == trunc(p),
          p <= 255 do
        %{
          label: "#{target}ms",
          num: b.num,
          rate: 1000 / target,
          prescaler: trunc(p),
          base_ms: b.base_ms
        }
      end

    (base ++ derived)
    |> Enum.uniq_by(& &1.label)
    |> Enum.sort_by(&{&1.rate == nil, -(&1.rate || 0)})
    |> Enum.map(&Map.delete(&1, :base_ms))
  end

  defp default_event(s) do
    labels = Enum.map(s.events, & &1.label)
    if "10ms" in labels, do: "10ms", else: List.first(labels)
  end

  # Ein verspätetes Lebenszeichen ist noch kein Verbindungsverlust: Erst nach drei
  # Fehlversuchen in Folge wird neu verbunden (das kostet eine Messpause von 1–2 s).
  @max_missed 3

  defp heartbeat(s) do
    case Master.get_status(s.master) do
      {:ok, _} ->
        %{s | missed: 0}

      {:error, reason} ->
        missed = s.missed + 1

        Logger.warning(
          "[Device] Lebenszeichen fehlt (#{missed}/#{@max_missed}): #{short(reason)}"
        )

        s = %{s | missed: missed, missed_total: s.missed_total + 1}

        if missed >= @max_missed,
          do: lost(s, "Steuergerät antwortet nicht: #{short(reason)}"),
          else: s
    end
  end

  defp lost(s, msg) do
    stop_master(s.master)
    restore = if s.daq, do: {s.daq.names, s.daq.event}, else: s.restore
    Logger.warning("[Device] Verbindung verloren: #{msg}")

    %{
      s
      | master: nil,
        connected: false,
        last_error: msg,
        daq: nil,
        restore: restore,
        rate: 0.0,
        missed: 0,
        reconnects: s.reconnects + 1
    }
  end

  # Messung nach Wiederverbindung fortsetzen. Schlägt das fehl (Slave noch nicht bereit),
  # bleibt `restore` stehen und der nächste Takt versucht es erneut (retry_restore/1).
  defp restore_daq(%{restore: {names, event}} = s) do
    case do_start_daq(names, event, %{s | restore: nil}) do
      {:ok, s} ->
        s

      {:error, msg} ->
        Logger.warning("[Device] Messung nach Wiederverbindung nicht gestartet: #{msg}")
        s
    end
  end

  defp restore_daq(s), do: s

  # Nach neuer A2L die Messung nur fortsetzen, wenn es alle Signale noch gibt
  defp keep_restore({names, _} = r, db),
    do: if(Enum.all?(names, &Map.has_key?(db.signals, &1)), do: r, else: nil)

  defp keep_restore(nil, _db), do: nil

  defp retry_restore(%{connected: true, daq: nil, restore: {_, _}} = s), do: restore_daq(s)
  defp retry_restore(s), do: s

  defp stop_master(nil), do: :ok

  defp stop_master(m) do
    Process.unlink(m)
    Process.exit(m, :shutdown)
    :ok
  end

  defp read_epk(_m, %{epk: nil}), do: {:ok, nil}

  defp read_epk(m, db) do
    with {:ok, raw} <- Master.read(m, db.epk_address, byte_size(db.epk)) do
      {:ok, epk_text(raw)}
    end
  end

  @doc false
  def epk_text(raw) do
    text = raw |> :binary.split(<<0>>) |> hd()
    if String.printable?(text), do: text, else: "0x" <> Base.encode16(raw)
  end

  # ---------------------------------------------------------------- Lesen/Schreiben/Messen
  defp do_read(name, s) do
    with {:ok, sig} <- signal(name, s),
         :ok <- connected(s),
         {:ok, raw} <- master_value(Master.read(s.master, sig.address, sig.size)) do
      {:ok, raw_to_value(sig, Daq.decode_value(raw, sig.type, s.db.byte_order))}
    end
  end

  defp do_start_daq(names, event, s) do
    event = event || default_event(s)

    with :ok <- connected(s),
         {:ok, ev} <- fetch_event(event, s),
         {:ok, sigs} <- signals_for(names, s),
         rate = ev.rate || @unknown_rate,
         :ok <- check_load(sigs, rate, s),
         {:ok, _} <-
           master_value(Master.start_daq(s.master, sigs, ev.num, prescaler: ev.prescaler)) do
      load = bus_load(sigs, rate, load_opts(s))

      {:ok,
       %{
         s
         | daq: %{
             names: names,
             event: event,
             load: load,
             period_s: 1 / rate,
             settle_until: now_ms() + @settle_ms
           },
           samples: 0,
           q: new_quality(),
           rate_t0: now_ms(),
           rate: 0.0
       }}
    end
  end

  # Raster nach Rate absteigend (unbekannte Rate zuletzt); das erste, das passt, gewinnt
  defp do_daq_fit(names, s) do
    with {:ok, sigs} <- signals_for(names, s) do
      {known, unknown} = Enum.split_with(s.events, & &1.rate)
      candidates = Enum.sort_by(known, &(-&1.rate)) ++ unknown
      loads = Enum.map(candidates, &{&1, bus_load(sigs, &1.rate || @unknown_rate, load_opts(s))})

      case Enum.find(loads, fn {_ev, load} -> load <= @bus_load_limit end) do
        {ev, load} ->
          {:ok, %{event: ev.label, load: load}}

        nil ->
          {ev, load} = List.last(loads)

          {:error,
           "Geschätzte Buslast #{round(load * 100)} % > #{round(@bus_load_limit * 100)} % " <>
             "selbst im Raster #{ev.label}: weniger Signale wählen"}
      end
    end
  end

  defp signals_for(names, s) do
    cond do
      names == [] ->
        {:error, "Keine Signale ausgewählt"}

      length(names) > @max_signals ->
        {:error, "Höchstens #{@max_signals} Signale gleichzeitig"}

      true ->
        Enum.reduce_while(names, {:ok, []}, fn n, {:ok, acc} ->
          case signal(n, s) do
            {:ok, sig} -> {:cont, {:ok, acc ++ [sig]}}
            err -> {:halt, err}
          end
        end)
    end
  end

  defp load_opts(s) do
    [
      bitrate: s.bitrate,
      fd: Keyword.get(s.opts, :fd, false),
      data_bitrate: Keyword.get(s.opts, :data_bitrate, 2_000_000),
      max_dto: s.xcp.max_dto,
      header_size: s.xcp.header_size
    ]
  end

  defp check_load(sigs, rate, s) do
    load = bus_load(sigs, rate, load_opts(s))

    if load > @bus_load_limit,
      do:
        {:error,
         "Geschätzte Buslast #{round(load * 100)} % > #{round(@bus_load_limit * 100)} %: weniger Signale oder langsameres Raster wählen"},
      else: :ok
  end

  defp fetch_event(event, s) do
    case Enum.find(s.events, &(&1.label == event)) do
      nil ->
        {:error,
         "Unbekanntes Raster: #{event} (verfügbar: #{Enum.map_join(s.events, ", ", & &1.label)})"}

      ev ->
        {:ok, ev}
    end
  end

  defp signal(name, s) do
    case Map.fetch(s.db.signals, name) do
      {:ok, sig} -> {:ok, sig}
      :error -> {:error, "Unbekanntes Signal: #{name}"}
    end
  end

  defp check_writable(sig, value, s) do
    cond do
      not Signal.writable?(sig) ->
        {:error, "#{sig.name} ist nicht kalibrierbar (nur lesbar)"}

      not is_number(value) or value < sig.lower or value > sig.upper ->
        {:error,
         "#{sig.name}: #{value} liegt außerhalb von [#{fmt(sig.lower)}, #{fmt(sig.upper)}] #{sig.unit}"}

      not s.connected ->
        {:error, "Keine Verbindung zum Steuergerät"}

      not epk_ok?(s) ->
        {:error, "A2L passt nicht zur Firmware (EPK) – Schreiben gesperrt"}

      true ->
        :ok
    end
  end

  defp check_readback(sig, wanted, got) do
    tol = abs(sig.factor) / 2 + 1.0e-6 + abs(wanted) * 1.0e-6

    if abs(got - wanted) <= tol or
         (sig.type not in [:f32, :f64] and abs(got - wanted) <= 0.5 * abs(sig.factor)),
       do: :ok,
       else: {:error, "#{sig.name}: Rücklesewert #{got} weicht vom Sollwert #{wanted} ab"}
  end

  defp value_to_raw(sig, v), do: (v - sig.offset) / sig.factor
  defp raw_to_value(_sig, nil), do: nil
  # Ganzzahlen bleiben Ganzzahlen, solange keine Umrechnung nötig ist (IDENTICAL)
  defp raw_to_value(%{factor: f, offset: o}, raw) when is_integer(raw) and f == 1.0 and o == 0.0,
    do: raw

  defp raw_to_value(sig, raw), do: raw * sig.factor + sig.offset

  defp connected(%{connected: true}), do: :ok
  defp connected(_), do: {:error, "Keine Verbindung zum Steuergerät"}

  defp master_ok(:ok), do: :ok
  defp master_ok({:ok, _}), do: :ok
  defp master_ok({:error, r}), do: {:error, "XCP-Fehler: #{short(r)}"}

  defp master_value({:ok, v}), do: {:ok, v}
  defp master_value({:error, r}), do: {:error, "XCP-Fehler: #{short(r)}"}

  defp epk_ok?(%{db: %{epk: nil}}), do: true
  defp epk_ok?(s), do: s.epk_ecu == s.db.epk

  # ---------------------------------------------------------------- Status
  defp status_map(s) do
    %{
      connected: s.connected,
      epk_ecu: s.epk_ecu,
      epk_a2l: s.db.epk,
      epk_ok: s.connected and epk_ok?(s),
      write_allowed: s.connected and epk_ok?(s),
      daq_running: s.daq != nil,
      daq_signals: if(s.daq, do: s.daq.names, else: []),
      daq_event: if(s.daq, do: s.daq.event, else: default_event(s)),
      sample_rate_hz: Float.round(s.rate * 1.0, 1),
      # seit Messstart verlorene Abtastungen (Steuergerät) / längste Empfangspause der letzten Sekunde
      lost_samples: s.q.lost,
      incomplete_samples: s.q.incomplete,
      max_gap_ms: round(s.last_gap_ms),
      gaps_over_100ms: s.q.gaps,
      heartbeat_misses: s.missed_total,
      reconnects: s.reconnects,
      bus_load_pct: if(s.daq, do: Float.round(s.daq.load * 100.0, 1), else: 0.0),
      last_error: s.last_error
    }
  end

  # Messqualität: verlorene Abtastungen (Lücken in der Zeit des Steuergeräts) und Pausen beim
  # Empfang (Zeit des Pi). So lässt sich unterscheiden, ob der Slave Daten verliert oder die
  # Übertragung stockt.
  defp new_quality, do: %{last_t: nil, last_rx: nil, lost: 0, incomplete: 0, max_gap_ms: 0, gaps: 0}

  defp track_quality(q, _t, nil), do: q

  defp track_quality(q, t, daq) do
    rx = System.monotonic_time(:microsecond)
    if now_ms() < daq.settle_until, do: %{q | last_t: t, last_rx: rx}, else: count_quality(q, t, daq, rx)
  end

  defp count_quality(q, t, daq, rx) do
    # Nur echte Ausfälle zählen (Lücke > 5 Raster): einzelne verspätete Modellschritte, die
    # der Slave gleich nachholt, und eine leicht abweichende Taktrate sind kein Verlust.
    lost =
      if q.last_t && t - q.last_t > 5 * daq.period_s,
        do: q.lost + round((t - q.last_t) / daq.period_s) - 1,
        else: q.lost

    gap_ms = if q.last_rx, do: (rx - q.last_rx) / 1000, else: 0

    %{
      q
      | last_t: t,
        last_rx: rx,
        lost: lost,
        max_gap_ms: max(q.max_gap_ms, gap_ms),
        gaps: q.gaps + if(gap_ms > 100, do: 1, else: 0)
    }
  end

  defp update_rate(s) do
    dt = (now_ms() - s.rate_t0) / 1000

    if dt >= 1.0,
      do: %{
        s
        | rate: s.samples / dt,
          samples: 0,
          rate_t0: now_ms(),
          last_gap_ms: s.q.max_gap_ms,
          q: %{s.q | max_gap_ms: 0}
      },
      else: s
  end

  defp broadcast_status(s) do
    broadcast(s, {:maby, :status, status_map(s)})
    s
  end

  defp broadcast(s, msg), do: Enum.each(s.subs, &send(&1, msg))

  defp reply(result, s), do: {:reply, result, s}
  defp now_ms, do: System.monotonic_time(:millisecond)
  defp short(r) when is_binary(r), do: r
  defp short({:xcp, name}), do: to_string(name)
  defp short(r), do: inspect(r)
  defp fmt(n) when is_float(n) and n == trunc(n), do: Integer.to_string(trunc(n))
  defp fmt(n), do: to_string(n)
end
