defmodule MabyUi.TestSim do
  @moduledoc """
  Startet den Simulator aus `git/xcp-prototype` (neben dem Monorepo, oder `MABY_XCP_PROTOTYPE`) (simuliertes Steuergerät hinter socketcand)
  als eigenen Betriebssystem-Prozess. Python: `MABY_PYTHON` oder `xcp-prototype/.venv` oder `python3`.
  """

  @proto System.get_env("MABY_XCP_PROTOTYPE") || Path.expand("../../../../../xcp-prototype", __DIR__)

  def start(opts \\ []) do
    port = Keyword.get_lazy(opts, :port, &free_port/0)
    dir = Keyword.get_lazy(opts, :dir, fn -> Path.join(System.tmp_dir!(), "maby_sim_#{System.unique_integer([:positive])}") end)
    File.mkdir_p!(dir)
    a2l = Path.join(dir, "maby_sim.a2l")

    args = ["-m", "maby_xcp.simserver", "--port", "#{port}", "--a2l", a2l, "--flash-file", Path.join(dir, "flash.json")]

    os_port =
      Port.open({:spawn_executable, python()}, [
        :binary,
        :exit_status,
        :stderr_to_stdout,
        {:line, 4096},
        {:args, ["-u" | args]},
        {:cd, @proto},
        {:env, [{~c"PYTHONPATH", String.to_charlist(@proto)}]}
      ])

    wait_ready(os_port)
    %{port: port, os_port: os_port, a2l: a2l, dir: dir, os_pid: Port.info(os_port)[:os_pid]}
  end

  def stop(%{os_pid: pid, os_port: p}) do
    System.cmd("kill", ["#{pid}"], stderr_to_stdout: true)
    Port.close(p)
  catch
    _, _ -> :ok
  end

  def transport(sim), do: {Maby.Xcp.Transport.Socketcand, host: "127.0.0.1", port: sim.port, channel: "vcan0"}

  defp wait_ready(p) do
    receive do
      {^p, {:data, {:eol, "READY" <> _}}} -> :ok
      {^p, {:data, _}} -> wait_ready(p)
      {^p, {:exit_status, s}} -> raise "Simulator beendet (Status #{s}) – python-can installiert? #{python()}"
    after
      15_000 -> raise "Simulator startet nicht"
    end
  end

  defp python do
    venv = Path.join(@proto, ".venv/bin/python")

    System.get_env("MABY_PYTHON") ||
      if(File.exists?(venv), do: venv, else: System.find_executable("python3"))
  end

  defp free_port do
    {:ok, s} = :gen_tcp.listen(0, [])
    {:ok, port} = :inet.port(s)
    :gen_tcp.close(s)
    port
  end
end
