defmodule Maby.Subscriptions do
  @moduledoc """
  Mehrere Nutzer messen gleichzeitig, obwohl das Steuergerät nur **eine** DAQ-Konfiguration kennt.

  Jeder Abonnent (z. B. ein Browser-Tab) meldet mit `set/2` die Signale an, die er gerade
  anzeigt. Gemessen wird die **Vereinigung** aller Abonnements im schnellsten Raster, das noch
  unter die Buslast-Grenze passt (`Maby.Device.daq_fit/2`). Jeder Abonnent bekommt nur seine
  Signale. Endet ein Abonnent (Prozess beendet), fallen seine Signale weg; ist die Vereinigung
  leer, wird die Messung gestoppt.

  Änderungen werden kurz gesammelt (`debounce_ms`), damit z. B. ein Dashboard mit zehn Widgets
  nicht zehnmal umkonfiguriert. Jede Umkonfiguration kostet eine kurze Pause in den Messwerten.
  Passt ein neues Abonnement nicht mehr auf den Bus, lehnt `set/2` es ab; alle anderen messen
  ungestört weiter.

  Nachrichten an Abonnenten:
    * `{:maby, :samples, %{t: [s], values: %{name => [wert]}}}` – gesammelt alle `batch_ms`,
      spaltenweise (passt direkt zu uPlot); Signale, die in einem Paket fehlen, sind nicht enthalten
    * `{:maby, :history, [batch]}` – nach `set/2` der Verlauf der letzten `history_s` Sekunden
      für neu hinzugekommene Signale, die schon gemessen wurden
    * `{:maby, :measurement, status}` – geänderter Zustand (siehe `status/1`)

  Wer nur den Zustand sehen will (ohne Signale), ruft `watch/1` auf.

  Optionen: `name` (`#{inspect(__MODULE__)}`), `device` (`Maby.Device`), `debounce_ms` (150),
  `batch_ms` (50), `history_s` (10).
  """

  use GenServer
  require Logger

  alias Maby.Device

  # ---------------------------------------------------------------- API
  def start_link(opts \\ []),
    do: GenServer.start_link(__MODULE__, opts, name: Keyword.get(opts, :name, __MODULE__))

  @doc """
  Signale des aufrufenden Prozesses festlegen (ersetzt die bisherigen; `[]` = keine).
  `{:ok, status}` oder `{:error, meldung}` – dann bleibt das bisherige Abonnement bestehen.
  """
  def set(srv \\ __MODULE__, names),
    do: GenServer.call(srv, {:set, self(), Enum.uniq(names)}, 10_000)

  @doc "Alle Signale des aufrufenden Prozesses abbestellen."
  def clear(srv \\ __MODULE__), do: GenServer.call(srv, {:set, self(), []}, 10_000)

  @doc "Zustandsmeldungen erhalten, ohne Signale zu abonnieren."
  def watch(srv \\ __MODULE__), do: GenServer.call(srv, {:watch, self()})

  @doc """
  Zustand: `signals` (gemessene Vereinigung), `event` (Raster), `load` (geschätzte Buslast 0..1),
  `subscribers` (Anzahl Abonnenten mit Signalen), `running`, `error` (letzter Fehler oder `nil`).
  """
  def status(srv \\ __MODULE__), do: GenServer.call(srv, :status)

  # ---------------------------------------------------------------- Prozess
  @impl true
  def init(opts) do
    s = %{
      device: Keyword.get(opts, :device, Device),
      debounce_ms: Keyword.get(opts, :debounce_ms, 150),
      batch_ms: Keyword.get(opts, :batch_ms, 50),
      history_s: Keyword.get(opts, :history_s, 10),
      # pid => MapSet der Signale
      subs: %{},
      watchers: MapSet.new(),
      monitors: %{},
      dev_ref: nil,
      # zuletzt beim Gerät gestartete Messung: %{signals: [..], event: "2ms", load: x} oder nil
      applied: nil,
      # gewünschte Messung (Vereinigung + Raster), wird nach debounce_ms angewendet
      wanted: nil,
      timer: nil,
      error: nil,
      buf: [],
      hist: :queue.new()
    }

    send(self(), :attach)
    :timer.send_interval(s.batch_ms, :flush)
    {:ok, s}
  end

  @impl true
  def handle_call({:set, pid, names}, _from, s) do
    old = Map.get(s.subs, pid, MapSet.new())
    new = MapSet.new(names)
    subs = if names == [], do: Map.delete(s.subs, pid), else: Map.put(s.subs, pid, new)
    union = union(subs)

    case fit(union, s) do
      {:ok, wanted} ->
        s = s |> monitor(pid) |> Map.merge(%{subs: subs, error: nil})
        send_history(pid, MapSet.difference(new, old), s)
        s = want(s, wanted)
        {:reply, {:ok, status_map(s)}, s}

      {:error, msg} ->
        {:reply, {:error, msg}, s}
    end
  end

  def handle_call({:watch, pid}, _from, s) do
    s = monitor(s, pid)
    {:reply, :ok, %{s | watchers: MapSet.put(s.watchers, pid)}}
  end

  def handle_call(:status, _from, s), do: {:reply, status_map(s), s}

  @impl true
  def handle_info(:attach, s) do
    case resolve(s.device) do
      nil ->
        Process.send_after(self(), :attach, 500)
        {:noreply, s}

      pid ->
        :ok = Device.subscribe(pid)
        {:noreply, %{s | dev_ref: Process.monitor(pid)}}
    end
  end

  def handle_info(:apply, s), do: {:noreply, apply_wanted(%{s | timer: nil})}

  def handle_info({:maby, :daq, sample}, s), do: {:noreply, %{s | buf: [sample | s.buf]}}

  # Gerät verbunden, misst aber nicht (Neustart, Wiederverbindung mit neuer A2L …) -> neu anwenden
  def handle_info({:maby, :status, %{connected: true} = st}, s) do
    if s.wanted && s.timer == nil && not matches?(st, s.wanted),
      do: {:noreply, schedule(s, 0)},
      else: {:noreply, s}
  end

  def handle_info({:maby, _, _}, s), do: {:noreply, s}
  def handle_info({:maby, _, _, _}, s), do: {:noreply, s}

  def handle_info(:flush, %{buf: []} = s), do: {:noreply, s}

  def handle_info(:flush, s) do
    batch = columns(Enum.reverse(s.buf))

    Enum.each(s.subs, fn {pid, names} ->
      values = Map.take(batch.values, MapSet.to_list(names))
      if values != %{}, do: send(pid, {:maby, :samples, %{t: batch.t, values: values}})
    end)

    {:noreply, %{s | buf: [], hist: remember(s.hist, batch, s.history_s)}}
  end

  def handle_info({:DOWN, ref, :process, _pid, _}, %{dev_ref: ref} = s) do
    send(self(), :attach)
    {:noreply, %{s | dev_ref: nil, applied: nil}}
  end

  def handle_info({:DOWN, _ref, :process, pid, _}, s) do
    s = %{
      s
      | subs: Map.delete(s.subs, pid),
        watchers: MapSet.delete(s.watchers, pid),
        monitors: Map.delete(s.monitors, pid)
    }

    # Ein Abonnent weniger kann die Messung nur verkleinern – das passt immer
    case fit(union(s.subs), s) do
      {:ok, wanted} -> {:noreply, want(s, wanted)}
      {:error, _} -> {:noreply, want(s, s.wanted)}
    end
  end

  def handle_info(_msg, s), do: {:noreply, s}

  # ---------------------------------------------------------------- Messung
  defp union(subs),
    do: subs |> Map.values() |> Enum.reduce(MapSet.new(), &MapSet.union/2) |> Enum.sort()

  defp fit([], _s), do: {:ok, nil}

  defp fit(names, s) do
    case resolve(s.device) do
      nil -> {:error, "Kein Steuergerät"}
      dev -> with {:ok, f} <- Device.daq_fit(dev, names), do: {:ok, Map.put(f, :signals, names)}
    end
  catch
    :exit, _ -> {:error, "Steuergerät antwortet nicht"}
  end

  defp want(s, wanted) do
    s = %{s | wanted: wanted}
    if same?(wanted, s.applied), do: broadcast_status(s), else: schedule(s, s.debounce_ms)
  end

  defp schedule(%{timer: nil} = s, ms), do: %{s | timer: Process.send_after(self(), :apply, ms)}
  defp schedule(s, _ms), do: s

  defp apply_wanted(%{wanted: nil, applied: nil} = s), do: broadcast_status(s)

  defp apply_wanted(%{wanted: nil} = s) do
    with dev when dev != nil <- resolve(s.device), do: Device.stop_daq(dev)
    broadcast_status(%{s | applied: nil, error: nil, hist: :queue.new()})
  catch
    :exit, _ -> broadcast_status(%{s | applied: nil})
  end

  defp apply_wanted(%{wanted: w} = s) do
    case resolve(s.device) && Device.start_daq(resolve(s.device), w.signals, w.event) do
      {:ok, _} ->
        broadcast_status(%{s | applied: w, error: nil})

      {:error, msg} ->
        # z. B. keine Verbindung: bleibt gewünscht und wird beim nächsten Status erneut versucht
        if msg != s.error, do: Logger.warning("[Subscriptions] Messung nicht gestartet: #{msg}")
        broadcast_status(%{s | applied: nil, error: msg})

      nil ->
        broadcast_status(%{s | applied: nil, error: "Kein Steuergerät"})
    end
  catch
    :exit, _ -> broadcast_status(%{s | applied: nil, error: "Steuergerät antwortet nicht"})
  end

  defp same?(nil, nil), do: true
  defp same?(%{signals: a, event: e}, %{signals: a, event: e}), do: true
  defp same?(_, _), do: false

  defp matches?(st, w),
    do: st.daq_running and Enum.sort(st.daq_signals) == w.signals and st.daq_event == w.event

  # ---------------------------------------------------------------- Daten
  defp columns(samples) do
    names = samples |> Enum.flat_map(&Map.keys(&1.values)) |> Enum.uniq()

    %{
      t: Enum.map(samples, & &1.t),
      values: Map.new(names, fn n -> {n, Enum.map(samples, &Map.get(&1.values, n))} end)
    }
  end

  defp remember(hist, batch, history_s) do
    hist = :queue.in(batch, hist)
    drop_old(hist, List.last(batch.t) - history_s)
  end

  defp drop_old(hist, t_min) do
    case :queue.peek(hist) do
      {:value, b} -> if List.last(b.t) < t_min, do: drop_old(:queue.drop(hist), t_min), else: hist
      :empty -> hist
    end
  end

  defp send_history(pid, added, s) do
    names = MapSet.to_list(added)

    batches =
      for b <- :queue.to_list(s.hist),
          values = Map.take(b.values, names),
          values != %{},
          do: %{t: b.t, values: values}

    if batches != [], do: send(pid, {:maby, :history, batches})
  end

  # ---------------------------------------------------------------- Hilfen
  defp monitor(s, pid) do
    if Map.has_key?(s.monitors, pid),
      do: s,
      else: %{s | monitors: Map.put(s.monitors, pid, Process.monitor(pid))}
  end

  defp resolve(pid) when is_pid(pid), do: if(Process.alive?(pid), do: pid)
  defp resolve(name), do: Process.whereis(name)

  defp status_map(s) do
    m = s.applied || s.wanted

    %{
      signals: if(m, do: m.signals, else: []),
      event: m && m.event,
      load: if(m, do: Float.round(m.load, 3), else: 0.0),
      subscribers: map_size(s.subs),
      running: s.applied != nil,
      error: s.error
    }
  end

  defp broadcast_status(s) do
    st = status_map(s)

    s.subs
    |> Map.keys()
    |> Enum.concat(MapSet.to_list(s.watchers))
    |> Enum.uniq()
    |> Enum.each(&send(&1, {:maby, :measurement, st}))

    s
  end
end
