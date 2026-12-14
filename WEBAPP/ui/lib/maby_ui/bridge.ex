defmodule MabyUi.Bridge do
  @moduledoc """
  Verbindet `Maby.Device` mit den Browsern: abonniert das Gerät und verteilt über
  Phoenix.PubSub (Thema `"maby"`). Messwerte werden gesammelt und 20-mal pro Sekunde
  als Paket verschickt, Statusänderungen sofort.

  Die letzten `@history_s` Sekunden Messwerte hält die Brücke vor: Ein Browser, der sich
  (neu) verbindet, bekommt sie sofort und kann so auch eine kurze Unterbrechung lückenlos
  nachzeichnen.

  Startet das Gerät später neu (z. B. in Tests), meldet sich die Brücke selbst wieder an.
  """
  use GenServer

  @topic "maby"
  @push_ms 50
  @history_s 10

  def topic, do: @topic
  def start_link(_), do: GenServer.start_link(__MODULE__, nil, name: __MODULE__)

  @doc "Nachricht an alle Browser (z. B. Parameteränderung mit Benutzername)."
  def push(msg), do: Phoenix.PubSub.broadcast(MabyUi.PubSub, @topic, {:maby_push, msg})

  @doc "Messwerte der letzten Sekunden als eine `daq`-Nachricht (oder `nil`)."
  def history do
    GenServer.call(__MODULE__, :history)
  catch
    :exit, _ -> nil
  end

  @impl true
  def init(_) do
    send(self(), :subscribe)
    :timer.send_interval(@push_ms, :flush)
    {:ok, %{buf: [], dev: nil, hist: :queue.new(), names: nil}}
  end

  @impl true
  def handle_call(:history, _from, %{names: nil} = s), do: {:reply, nil, s}

  def handle_call(:history, _from, s) do
    batches = :queue.to_list(s.hist)

    msg =
      if batches == [],
        do: nil,
        else: %{
          type: "daq",
          history: true,
          t: Enum.flat_map(batches, & &1.t),
          values:
            Map.new(s.names, fn n -> {n, Enum.flat_map(batches, &Map.fetch!(&1.values, n))} end)
        }

    {:reply, msg, s}
  end

  @impl true
  def handle_info(:subscribe, s) do
    case Process.whereis(Maby.Device) do
      nil ->
        Process.send_after(self(), :subscribe, 500)
        {:noreply, s}

      pid ->
        Process.monitor(pid)
        Maby.Device.subscribe(pid)
        {:noreply, %{s | dev: pid}}
    end
  end

  def handle_info({:DOWN, _, :process, pid, _}, %{dev: pid} = s) do
    send(self(), :subscribe)
    {:noreply, %{s | dev: nil}}
  end

  def handle_info({:maby, :daq, sample}, s), do: {:noreply, %{s | buf: [sample | s.buf]}}

  def handle_info({:maby, :status, status}, s) do
    push(%{type: "status", status: status, server_time: System.system_time(:millisecond) / 1000})
    {:noreply, s}
  end

  # Parameteränderungen verschickt der API-Controller selbst (mit Benutzername)
  def handle_info({:maby, :param, _name, _value}, s), do: {:noreply, s}

  def handle_info(:flush, %{buf: []} = s), do: {:noreply, s}

  def handle_info(:flush, s) do
    samples = Enum.reverse(s.buf)
    names = samples |> List.last() |> Map.fetch!(:values) |> Map.keys()

    batch = %{
      type: "daq",
      t: Enum.map(samples, & &1.t),
      values: Map.new(names, fn n -> {n, Enum.map(samples, &Map.get(&1.values, n))} end)
    }

    push(batch)
    {:noreply, %{s | buf: [], hist: remember(s, names, batch), names: Enum.sort(names)}}
  end

  def handle_info(_msg, s), do: {:noreply, s}

  # Verlauf: neue Messung (andere Signale) -> von vorn; sonst ältere Pakete als @history_s verwerfen
  defp remember(s, names, batch) do
    hist = if Enum.sort(names) == s.names, do: s.hist, else: :queue.new()
    hist = :queue.in(batch, hist)
    t_min = List.last(batch.t) - @history_s
    drop_old(hist, t_min)
  end

  defp drop_old(hist, t_min) do
    case :queue.peek(hist) do
      {:value, b} -> if List.last(b.t) < t_min, do: drop_old(:queue.drop(hist), t_min), else: hist
      :empty -> hist
    end
  end
end
