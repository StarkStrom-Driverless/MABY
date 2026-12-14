defmodule Maby.TiSlaveTest do
  @moduledoc """
  Elixir-Master gegen **Maximilians echten XCP-Slave** (XCPlite mit CAN FD) in der
  Linux-Emulation von `git/maby_system_ti`, mit dem von Simulink erzeugten Modell.

  Läuft nur, wenn `MABY_TI_SLAVE` auf ein `REALTIME`-Verzeichnis zeigt, das mit dem
  UDP-Testtreiber gebaut wurde (`dev/test_ti_slave.sh` bzw. `REALTIME/TOOLS/SIL/build_udp.sh`: `_BUILD/linux/{model,can,eth}` und
  `_BUILD/linux/maby.a2l`). Sonst wird der Test übersprungen. Die Prüfungen sind allgemein
  gehalten, damit sie für jedes Modell gelten.
  """
  use ExUnit.Case, async: false

  alias Maby.Device

  @dir System.get_env("MABY_TI_SLAVE")
  @moduletag skip: if(@dir, do: false, else: "MABY_TI_SLAVE nicht gesetzt (siehe WEBAPP/dev/test_ti_slave.sh)")
  @moduletag timeout: 60_000

  @programs [
    {"model", "--xcp 6"},
    {"can", "--can-channel 0:1000000:DE --can-channel 1:1000000:DE --can-channel 2:1000000:DE " <>
              "--can-channel 3:1000000:DE --can-channel 4:1000000:DE --canfd-channel 6:1000000:P"},
    {"eth", "--dest-ip 127.0.0.1 --dest-port 6969 --host-port 6767"}
  ]

  setup_all do
    base = 30_000 + :rand.uniform(2000) * 10
    # Reste eines abgebrochenen Laufs (Shared Memory, Semaphoren der Linux-Emulation)
    for f <- File.ls!("/dev/shm"), String.starts_with?(f, ["maby", "sem.ipc_sync"]), do: File.rm(Path.join("/dev/shm", f))

    # Reihenfolge wie in tmux_realtime: erst model (legt die Message-Queues neu an), dann can, eth
    ports =
      for {name, args} <- @programs do
        port = start_program(name, args, base)
        Process.sleep(300)
        port
      end

    Process.sleep(1500)
    pids = for port <- ports, {:os_pid, pid} <- [Port.info(port, :os_pid)], do: to_string(pid)

    on_exit(fn ->
      System.cmd("kill", ["-INT" | pids], stderr_to_stdout: true)
      Process.sleep(1000)
      System.cmd("kill", ["-KILL" | pids], stderr_to_stdout: true)
    end)

    %{transport: {Maby.Xcp.Transport.UdpCan, base: base, channel: 6}, a2l: Path.join(dir(), "_BUILD/linux/maby.a2l")}
  end

  setup %{transport: t, a2l: a2l} do
    dev = start_supervised!({Device, a2l: a2l, transport: t, name: :ti, fd: true, event_cycles_ms: %{"model_step" => 2}})
    :ok = Device.subscribe(dev)
    wait_connected(dev)
    %{dev: dev}
  end

  test "Verbindung, EPK und Raster vom Slave", %{dev: dev} do
    st = Device.status(dev)
    assert st.epk_ecu == "V1.0" and st.epk_ok
    assert %{events: ["2ms"], default: "2ms"} = Device.events(dev)
  end

  test "alle Parameter lesbar, ein Gleitkomma-Parameter schreib- und rücklesbar", %{dev: dev} do
    params = Device.signals(dev) |> Enum.filter(&(&1.kind == :characteristic))
    assert params != []
    assert {:ok, values} = Device.read_all_parameters(dev)
    assert map_size(values) == length(params)

    p = Enum.find(params, &(&1.datatype in ["FLOAT64_IEEE", "FLOAT32_IEEE"])) || flunk("kein Gleitkomma-Parameter")
    {:ok, old} = Device.read(dev, p.name)
    assert {:ok, 1.25} = Device.write(dev, p.name, 1.25)
    assert {:ok, 1.25} = Device.read(dev, p.name)
    assert {:ok, _} = Device.write(dev, p.name, old)

    m = Device.signals(dev) |> Enum.find(&(&1.kind == :measurement))
    assert {:error, _} = Device.write(dev, m.name, 1)
  end

  test "Messung aller Messgrößen mit 500 Hz", %{dev: dev} do
    names = Device.signals(dev) |> Enum.filter(&(&1.kind == :measurement)) |> Enum.map(& &1.name)
    {:ok, st} = Device.start_daq(dev, names, "2ms")
    assert st.daq_running

    samples = collect(1000)
    :ok = Device.stop_daq(dev)

    assert length(samples) in 400..520, "#{length(samples)} Abtastungen in 1 s"
    assert Enum.all?(samples, &(map_size(&1.values) == length(names)))

    times = Enum.map(samples, & &1.t)
    assert times == Enum.sort(times), "Zeit muss steigen"
    gaps = times |> Enum.chunk_every(2, 1, :discard) |> Enum.count(fn [a, b] -> b - a > 0.003 end)
    assert gaps <= 2, "#{gaps} Lücken"
  end

  # Ausgabe in eine Logdatei (die Programme schreiben laufend)
  defp start_program(name, args, base) do
    log = Path.join(System.tmp_dir!(), "maby_ti_#{name}.log")
    cmd = "cd #{dir()} && MABY_UDP_CAN_BASE=#{base} exec ./_BUILD/linux/#{name} #{args} > #{log} 2>&1"
    Port.open({:spawn_executable, "/bin/sh"}, [:binary, :exit_status, args: ["-c", cmd]])
  end

  defp collect(ms), do: collect(System.monotonic_time(:millisecond) + ms, [])

  defp collect(deadline, acc) do
    remaining = deadline - System.monotonic_time(:millisecond)

    receive do
      {:maby, :daq, sample} -> collect(deadline, [sample | acc])
      _ -> collect(deadline, acc)
    after
      max(remaining, 0) -> Enum.reverse(acc)
    end
  end

  defp wait_connected(dev, tries \\ 100) do
    cond do
      Device.status(dev).connected -> :ok
      tries == 0 -> flunk("keine Verbindung zum TI-Slave: #{inspect(Device.status(dev).last_error)}")
      true -> Process.sleep(100) && wait_connected(dev, tries - 1)
    end
  end

  defp dir, do: System.fetch_env!("MABY_TI_SLAVE")
end
