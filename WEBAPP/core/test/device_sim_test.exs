defmodule Maby.DeviceSimTest do
  @moduledoc """
  Ende-zu-Ende: Elixir-Master (Maby.Device) ⇄ socketcand-Protokoll ⇄ simuliertes Steuergerät.
  Entspricht den Tests des Python-Prototyps (gleiche Anforderungen).
  """
  use ExUnit.Case, async: false

  alias Maby.{A2L, Device, TestSim}

  setup do
    sim = TestSim.start()
    name = :"dev_#{System.unique_integer([:positive])}"
    {:ok, dev} = Device.start_link(name: name, a2l: sim.a2l, transport: TestSim.transport(sim))
    :ok = Device.subscribe(dev)
    wait_connected(dev)

    on_exit(fn -> TestSim.stop(sim) end)
    %{dev: dev, sim: sim}
  end

  test "A2L des Simulators wird gelesen", %{sim: sim} do
    db = A2L.load(sim.a2l)
    assert db.module == "maby_sim"
    assert db.epk =~ "MABY-SIM"
    assert map_size(db.signals) == 19
    sig = db.signals["torque_limit_nm"]

    assert sig.kind == :characteristic and sig.unit == "Nm" and sig.lower == 0.0 and
             sig.upper == 250.0

    assert db.signals["apps_pct"].kind == :measurement
  end

  test "Verbindung und EPK", %{dev: dev} do
    st = Device.status(dev)
    assert st.connected and st.epk_ok and st.write_allowed
  end

  test "Messgröße lesen – der Modellzähler läuft", %{dev: dev} do
    {:ok, a} = Device.read(dev, "model_counter")
    Process.sleep(50)
    {:ok, b} = Device.read(dev, "model_counter")
    assert b > a
  end

  test "Parameter schreiben, zurücklesen und Wirkung im Modell", %{dev: dev} do
    assert {:ok, 42.0} = Device.write(dev, "torque_limit_nm", 42)
    assert_receive {:maby, :param, "torque_limit_nm", 42.0}
    Process.sleep(1300)
    {:ok, torque} = Device.read(dev, "torque_request_nm")
    assert torque <= 42.0 + 1.0e-3
    assert {:ok, 30} = Device.write(dev, "fan_threshold_c", 30)
  end

  test "Bereichs- und Schreibschutzprüfung", %{dev: dev} do
    assert {:error, msg} = Device.write(dev, "torque_limit_nm", 999)
    assert msg =~ "außerhalb"
    assert {:error, msg} = Device.write(dev, "apps_pct", 1)
    assert msg =~ "nicht kalibrierbar"
  end

  test "Slave lehnt Schreiben auf Messgrößen auch direkt ab", %{sim: sim} do
    db = A2L.load(sim.a2l)

    {:ok, m} =
      Maby.Xcp.Master.start_link(
        transport: TestSim.transport(sim),
        tx_id: db.can_id_master,
        rx_id: db.can_id_slave
      )

    {:ok, _} = Maby.Xcp.Master.connect(m)

    assert {:error, {:xcp, :write_protected}} =
             Maby.Xcp.Master.write(m, db.signals["apps_pct"].address, <<0, 0, 0, 0>>)
  end

  test "DAQ: ca. 100 Hz, lückenlos, jeder Wert beim richtigen Signal", %{dev: dev} do
    # absichtlich nicht in Adressreihenfolge, Wertebereiche klar unterscheidbar
    names = ~w(fan_active hv_voltage_v model_counter inverter_temp_c model_step_us)
    {:ok, st} = Device.start_daq(dev, names, "10ms")
    assert st.daq_running
    samples = collect_samples(1000)
    :ok = Device.stop_daq(dev)

    assert length(samples) in 85..110, "#{length(samples)} Abtastungen"
    v = List.last(samples).values
    assert v["hv_voltage_v"] > 500 and v["hv_voltage_v"] < 600
    assert v["inverter_temp_c"] > -20 and v["inverter_temp_c"] < 120
    assert v["fan_active"] in [0, 1]
    assert v["model_step_us"] > 1000 and v["model_step_us"] < 10_000
    counters = Enum.map(samples, & &1.values["model_counter"])
    assert counters |> Enum.chunk_every(2, 1, :discard) |> Enum.all?(fn [a, b] -> b - a == 5 end)
    stamps = Enum.map(samples, & &1.t)

    assert stamps
           |> Enum.chunk_every(2, 1, :discard)
           |> Enum.all?(fn [a, b] -> b - a > 0.005 and b - a < 0.02 end)
  end

  test "API ohne Gerätenamen (registrierter Prozess Maby.Device)", %{sim: sim} do
    {:ok, _} = Device.start_link(a2l: sim.a2l, transport: TestSim.transport(sim))
    :ok = Device.subscribe()
    wait_connected(Maby.Device)
    assert {:ok, %{daq_running: true}} = Device.start_daq(["model_counter"], "10ms")
    assert {:ok, %{daq_signals: ["test_sine"]}} = Device.start_daq(["test_sine"])
    assert {:ok, 55.0} = Device.write("torque_limit_nm", 55)
    assert {:ok, 55.0} = Device.read("torque_limit_nm")
    assert :ok = Device.stop_daq()
    GenServer.stop(Maby.Device)
  end

  test "Messung umkonfigurieren", %{dev: dev} do
    {:ok, _} = Device.start_daq(dev, ["test_sine"], "100ms")
    Process.sleep(300)
    {:ok, _} = Device.start_daq(dev, ["apps_pct", "inverter_temp_c"], "10ms")
    flush_daq()
    [s | _] = collect_samples(300)
    assert Map.keys(s.values) |> Enum.sort() == ["apps_pct", "inverter_temp_c"]
  end

  test "Buslast-Grenze", %{dev: dev} do
    all =
      dev |> Device.signals() |> Enum.filter(&(&1.kind == :measurement)) |> Enum.map(& &1.name)

    # alle Messgrößen im 2-ms-Raster: bei 1 Mbit/s noch ok (vgl. Python-Prototyp), bei 500 kbit/s nicht
    assert Device.bus_load(Enum.map(all, &%{name: &1, address: 0, size: 4}), 500, 500_000) > 0.7
    assert {:error, msg} = Device.start_daq(dev, all ++ all ++ all, "2ms")
    assert msg =~ "Signale" or msg =~ "Buslast"
  end

  test "Parameter im Flash speichern und nach Neustart des Steuergeräts wiederfinden", %{
    dev: dev,
    sim: sim
  } do
    {:ok, _} = Device.write(dev, "torque_limit_nm", 77)
    :ok = Device.save_to_flash(dev)
    TestSim.stop(sim)
    sim2 = TestSim.start(port: sim.port, dir: sim.dir)
    wait_disconnected_then_connected(dev)
    assert {:ok, 77.0} = Device.read(dev, "torque_limit_nm")
    TestSim.stop(sim2)
  end

  test "Wiederverbindung setzt die Messung fort", %{dev: dev, sim: sim} do
    {:ok, _} = Device.start_daq(dev, ["model_counter"], "10ms")
    assert_receive {:maby, :daq, _}, 1000
    TestSim.stop(sim)
    sim2 = TestSim.start(port: sim.port, dir: sim.dir)
    wait_disconnected_then_connected(dev)
    flush_daq()
    assert_receive {:maby, :daq, %{values: %{"model_counter" => _}}}, 3000
    assert Device.status(dev).daq_running
    TestSim.stop(sim2)
  end

  test "A2L sofort neu laden, während verbunden und gemessen wird", %{dev: dev, sim: sim} do
    {:ok, _} = Device.start_daq(dev, ["model_counter"], "10ms")
    assert_receive {:maby, :daq, _}, 1000
    assert %{override: false, signals: n} = Device.a2l_info(dev)
    assert n > 10

    # kaputte Datei als Ersatz: Fehler, bisherige A2L bleibt
    override = Path.join(sim.dir, "upload.a2l")
    :sys.replace_state(dev, fn st -> %{st | opts: Keyword.put(st.opts, :a2l_override, override)} end)
    File.write!(override, "/begin PROJECT kaputt")
    assert {:error, msg} = Device.reload_a2l(dev)
    assert msg =~ "A2L nicht lesbar"
    assert Device.status(dev).daq_running

    # gültige Datei: neu verbunden, Messung läuft mit derselben Signalliste weiter
    File.cp!(sim.a2l, override)
    assert {:ok, %{override: true, path: ^override}} = Device.reload_a2l(dev)
    assert Device.status(dev).connected
    flush_daq()
    assert_receive {:maby, :daq, %{values: %{"model_counter" => _}}}, 3000
  end

  # ---------------------------------------------------------------- Hilfen
  defp wait_connected(dev, tries \\ 50) do
    cond do
      Device.status(dev).connected -> :ok
      tries == 0 -> flunk("keine Verbindung: #{inspect(Device.status(dev))}")
      true -> Process.sleep(100) && wait_connected(dev, tries - 1)
    end
  end

  defp wait_disconnected_then_connected(_dev) do
    assert_receive {:maby, :status, %{connected: false}}, 5000
    assert_receive {:maby, :status, %{connected: true}}, 8000
  end

  defp collect_samples(ms) do
    deadline = System.monotonic_time(:millisecond) + ms
    do_collect(deadline, [])
  end

  defp do_collect(deadline, acc) do
    left = deadline - System.monotonic_time(:millisecond)

    if left <= 0 do
      Enum.reverse(acc)
    else
      receive do
        {:maby, :daq, s} -> do_collect(deadline, [s | acc])
      after
        left -> Enum.reverse(acc)
      end
    end
  end

  defp flush_daq do
    receive do
      {:maby, :daq, _} -> flush_daq()
    after
      0 -> :ok
    end
  end
end
