defmodule Maby.SubscriptionsTest do
  @moduledoc "Mehrere Abonnenten gegen das simulierte Steuergerät (Vereinigung, Verteilung, Grenzen)."
  use ExUnit.Case, async: false

  alias Maby.{Device, Subscriptions, TestSim}

  setup do
    sim = TestSim.start()
    name = :"dev_#{System.unique_integer([:positive])}"
    {:ok, dev} = Device.start_link(name: name, a2l: sim.a2l, transport: TestSim.transport(sim))
    wait_connected(dev)
    {:ok, srv} = Subscriptions.start_link(name: nil, device: dev, debounce_ms: 50)
    on_exit(fn -> TestSim.stop(sim) end)
    %{dev: dev, srv: srv}
  end

  test "zwei Abonnenten: gemessen wird die Vereinigung, jeder bekommt nur seine Signale", %{
    dev: dev,
    srv: srv
  } do
    a = subscriber(srv, ["apps_pct", "model_counter"])
    b = subscriber(srv, ["model_counter", "inverter_temp_c"])

    assert_eventually(fn ->
      st = Device.status(dev)

      st.daq_running and
        Enum.sort(st.daq_signals) == ["apps_pct", "inverter_temp_c", "model_counter"]
    end)

    assert Map.keys(samples_of(a).values) |> Enum.sort() == ["apps_pct", "model_counter"]
    assert Map.keys(samples_of(b).values) |> Enum.sort() == ["inverter_temp_c", "model_counter"]

    st = Subscriptions.status(srv)
    assert st.running and st.subscribers == 2 and st.event == "2ms"
  end

  test "Abonnent endet: Messung schrumpft, ohne Abonnenten stoppt sie", %{dev: dev, srv: srv} do
    a = subscriber(srv, ["apps_pct"])
    b = subscriber(srv, ["test_sine"])
    assert_eventually(fn -> length(Device.status(dev).daq_signals) == 2 end)

    stop(a)
    assert_eventually(fn -> Device.status(dev).daq_signals == ["test_sine"] end)

    stop(b)
    assert_eventually(fn -> not Device.status(dev).daq_running end)
    assert %{running: false, signals: [], subscribers: 0} = Subscriptions.status(srv)
  end

  test "Änderungen innerhalb der Sammelzeit führen zu einer einzigen Umkonfiguration", %{srv: srv} do
    :ok = Subscriptions.watch(srv)

    for names <- [["apps_pct"], ["apps_pct", "test_sine"], ["test_sine"]],
        do: {:ok, _} = Subscriptions.set(srv, names)

    assert_receive {:maby, :measurement, %{running: true, signals: ["test_sine"]}}, 2000
    refute_receive {:maby, :measurement, %{running: true, signals: ["apps_pct" | _]}}, 300
  end

  test "unpassendes Abonnement wird abgelehnt, das alte bleibt", %{dev: dev, srv: srv} do
    a = subscriber(srv, ["apps_pct"])
    assert_eventually(fn -> Device.status(dev).daq_running end)

    assert {:error, msg} = Subscriptions.set(srv, ["apps_pct", "gibt_es_nicht"])
    assert msg =~ "Unbekanntes Signal"
    assert Device.status(dev).daq_signals == ["apps_pct"]
    assert Map.has_key?(samples_of(a).values, "apps_pct")
  end

  test "neues Abonnement auf ein schon gemessenes Signal bekommt den Verlauf", %{srv: srv} do
    _a = subscriber(srv, ["model_counter"])
    Process.sleep(600)
    b = subscriber(srv, ["model_counter"])
    assert_receive {:sub, ^b, {:maby, :history, [first | _]}}, 1000
    assert Map.has_key?(first.values, "model_counter")
    assert length(first.t) > 0
  end

  test "Raster wird automatisch langsamer, wenn das schnellste nicht auf den Bus passt", %{
    dev: dev
  } do
    all =
      dev |> Device.signals() |> Enum.filter(&(&1.kind == :measurement)) |> Enum.map(& &1.name)

    assert {:ok, %{event: "2ms"}} = Device.daq_fit(dev, all)

    # gleiches Gerät mit 125 kbit/s (ohne Verbindung, nur Abschätzung): 2 ms passt nicht mehr
    {:ok, slow} =
      Device.start_link(
        name: :"slow_#{System.unique_integer([:positive])}",
        a2l: :sys.get_state(dev).opts[:a2l],
        bitrate: 125_000,
        transport: {Maby.Xcp.Transport.Socketcand, host: "127.0.0.1", port: 1, channel: "vcan0"}
      )

    assert {:ok, %{event: ev, load: load}} = Device.daq_fit(slow, all)
    assert ev in ["10ms", "100ms"] and load <= 0.7
    GenServer.stop(slow)
  end

  # ---------------------------------------------------------------- Hilfen
  defp subscriber(srv, names) do
    test = self()

    pid =
      spawn(fn ->
        {:ok, _} = Subscriptions.set(srv, names)
        send(test, {:ready, self()})
        loop(test)
      end)

    assert_receive {:ready, ^pid}, 5000
    pid
  end

  defp loop(test) do
    receive do
      :stop -> :ok
      msg -> send(test, {:sub, self(), msg}) && loop(test)
    end
  end

  defp stop(pid) do
    ref = Process.monitor(pid)
    send(pid, :stop)
    assert_receive {:DOWN, ^ref, _, _, _}
  end

  defp samples_of(pid) do
    assert_receive {:sub, ^pid, {:maby, :samples, batch}}, 3000
    batch
  end

  defp wait_connected(dev, tries \\ 50) do
    cond do
      Device.status(dev).connected -> :ok
      tries == 0 -> flunk("keine Verbindung")
      true -> Process.sleep(100) && wait_connected(dev, tries - 1)
    end
  end

  defp assert_eventually(fun, tries \\ 40) do
    cond do
      fun.() -> :ok
      tries == 0 -> flunk("Bedingung nicht erreicht")
      true -> Process.sleep(100) && assert_eventually(fun, tries - 1)
    end
  end
end
