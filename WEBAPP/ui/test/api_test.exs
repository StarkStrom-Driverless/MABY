defmodule MabyUiWeb.ApiTest do
  @moduledoc "Phoenix-Schicht gegen den Simulator: Zugangsschutz, REST und WebSocket-Token."
  use ExUnit.Case, async: false
  import Plug.Conn
  import Phoenix.ConnTest

  @endpoint MabyUiWeb.Endpoint

  setup do
    sim = MabyUi.TestSim.start()
    start_supervised!({Maby.Device, a2l: sim.a2l, transport: MabyUi.TestSim.transport(sim)})
    wait_connected()
    on_exit(fn -> MabyUi.TestSim.stop(sim) end)
    :ok
  end

  defp auth(conn), do: put_req_header(conn, "authorization", Plug.BasicAuth.encode_basic_auth("maby", "maby"))

  # Schreiben ist nur nach Freischalten erlaubt (gleiche Sitzung wie die Oberfläche)
  defp writer(conn), do: init_test_session(conn, %{"writer_until" => System.os_time(:second) + 600})

  test "ohne Zugangsdaten kein Zugriff" do
    assert build_conn() |> get("/") |> response(401)
    assert build_conn() |> put_req_header("authorization", Plug.BasicAuth.encode_basic_auth("maby", "falsch")) |> get("/api/status") |> response(401)
  end

  test "Startseite und Status" do
    assert build_conn() |> auth() |> get("/classic") |> response(200) =~ "MABY"
    st = build_conn() |> auth() |> get("/api/status") |> json_response(200)
    assert st["connected"] and st["epk_ok"]
  end

  test "Signale im Format der Oberfläche" do
    body = build_conn() |> auth() |> get("/api/signals") |> json_response(200)
    assert body["events"] == ["2ms", "10ms", "100ms"]
    sig = Enum.find(body["signals"], &(&1["name"] == "torque_limit_nm"))
    assert sig["kind"] == "CHARACTERISTIC" and sig["writable"] and sig["unit"] == "Nm"
  end

  test "Parameter schreiben: gültig, außerhalb des Bereichs, nicht kalibrierbar" do
    assert %{"detail" => locked} = build_conn() |> auth() |> post("/api/param", %{name: "torque_limit_nm", value: 66}) |> json_response(403)
    assert locked =~ "gesperrt"
    assert %{"value" => 66.0} = build_conn() |> auth() |> writer() |> post("/api/param", %{name: "torque_limit_nm", value: 66}) |> json_response(200)
    assert %{"torque_limit_nm" => 66.0} = build_conn() |> auth() |> get("/api/params") |> json_response(200)
    assert %{"detail" => d} = build_conn() |> auth() |> writer() |> post("/api/param", %{name: "torque_limit_nm", value: 900}) |> json_response(409)
    assert d =~ "außerhalb"
    assert build_conn() |> auth() |> writer() |> post("/api/param", %{name: "apps_pct", value: 1}) |> json_response(409)
  end

  test "Messung starten und stoppen" do
    st = build_conn() |> auth() |> post("/api/daq", %{signals: ["apps_pct", "test_sine"], event: "10ms"}) |> json_response(200)
    assert st["daq_running"] and st["daq_signals"] == ["apps_pct", "test_sine"]
    assert %{"daq_running" => false} = build_conn() |> auth() |> delete("/api/daq") |> json_response(200)
  end

  test "WebSocket-Token ist signiert und kurzlebig" do
    %{"token" => t} = build_conn() |> auth() |> get("/api/token") |> json_response(200)
    assert {:ok, "maby"} = Phoenix.Token.verify(@endpoint, "ws", t, max_age: 60)
    assert build_conn() |> get("/ws", %{token: "falsch"}) |> json_response(401)
  end

  defp wait_connected(tries \\ 50) do
    cond do
      Maby.Device.status().connected -> :ok
      tries == 0 -> flunk("keine Verbindung")
      true -> Process.sleep(100) && wait_connected(tries - 1)
    end
  end
end
