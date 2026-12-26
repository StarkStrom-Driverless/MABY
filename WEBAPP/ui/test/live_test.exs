defmodule MabyUiWeb.LiveTest do
  @moduledoc "LiveView-Oberfläche gegen den Simulator: Dashboards, Widgets, gemeinsame Messung, Parameter."
  use ExUnit.Case, async: false
  import Plug.Conn
  import Phoenix.ConnTest
  import Phoenix.LiveViewTest

  alias MabyUi.Dashboards

  @endpoint MabyUiWeb.Endpoint

  setup do
    File.rm_rf!(Dashboards.dir())
    sim = MabyUi.TestSim.start()
    start_supervised!({Maby.Device, a2l: sim.a2l, transport: MabyUi.TestSim.transport(sim)})
    start_supervised!({Maby.Subscriptions, debounce_ms: 30})
    wait_connected()
    on_exit(fn -> MabyUi.TestSim.stop(sim) end)
    %{conn: auth(build_conn())}
  end

  defp auth(conn), do: put_req_header(conn, "authorization", Plug.BasicAuth.encode_basic_auth("maby", "maby"))

  # Schreibrechte wie im Browser freischalten (Passwort aus config/test.exs); Sitzung bleibt im conn
  defp unlock(conn) do
    conn = post(conn, "/write/unlock", %{"password" => "geheim"})
    assert get_session(conn, "writer_until")
    conn |> recycle() |> auth()
  end

  test "ohne Zugangsdaten kein Zugriff auf die Oberfläche" do
    assert build_conn() |> get("/d/start") |> response(401)
  end

  test "erster Aufruf legt das Start-Dashboard an und misst dessen Signale", %{conn: conn} do
    {:ok, view, html} = conn |> live("/") |> follow_redirect(conn)
    assert html =~ "MABY" and html =~ "Übersicht"
    assert [%{id: "start", name: "Start"}] = Dashboards.list()

    # Zahlen und Verlauf des Start-Dashboards abonniert -> Messwerte kommen im Browser an
    assert_push_event(view, "samples", %{t: [_ | _], values: values}, 3000)
    assert map_size(values) > 0
    assert %{running: true, subscribers: 1} = Maby.Subscriptions.status()
  end

  test "Widget hinzufügen: Dialog, Speichern auf dem Pi, neue Signale werden gemessen", %{conn: conn} do
    {:ok, _} = Dashboards.create("Test")
    {:ok, view, html} = live(conn, "/d/test")
    assert html =~ "Dieser Reiter ist leer"

    view |> element("button", "Bearbeiten") |> render_click()
    view |> element("button.add-widget") |> render_click()
    view |> form("#widget-form", %{type: "plot"}) |> render_change()
    view |> form("#widget-form", %{type: "plot", query: "inverter"}) |> render_change()

    html =
      view
      |> form("#widget-form", %{type: "plot", signals: ["inverter_temp_c"], opts: %{window_s: "5"}})
      |> render_submit()

    assert html =~ "inverter_temp_c"
    {:ok, d} = Dashboards.get("test")
    assert [%{"type" => "plot", "signals" => ["inverter_temp_c"], "opts" => %{"window_s" => 5}}] = hd(d["tabs"])["widgets"]

    assert_push_event(view, "samples", %{values: %{"inverter_temp_c" => [_ | _]}}, 3000)
    assert Maby.Subscriptions.status().signals == ["inverter_temp_c"]
  end

  test "zwei Browser: Änderungen erscheinen beim anderen, gemessen wird die Vereinigung", %{conn: conn} do
    {:ok, _} = Dashboards.create("A", [Dashboards.widget("value", ["apps_pct"])])
    {:ok, _} = Dashboards.create("B", [Dashboards.widget("value", ["test_sine"])])
    {:ok, a, _} = live(conn, "/d/a")
    {:ok, b, _} = live(conn, "/d/b")

    assert_eventually(fn -> Maby.Subscriptions.status().signals == ["apps_pct", "test_sine"] end)

    # ein dritter Browser auf Dashboard A benennt es um – Browser A sieht es sofort
    {:ok, c, _} = live(conn, "/d/a")
    c |> element("button", "Bearbeiten") |> render_click()
    c |> form("form[phx-submit=rename_dashboard]", %{name: "Antrieb"}) |> render_submit()
    assert_eventually(fn -> render(a) =~ "Antrieb" end)

    # Browser B schließt -> test_sine wird nicht mehr gemessen
    GenServer.stop(b.pid)
    assert_eventually(fn -> Maby.Subscriptions.status().signals == ["apps_pct"] end)
  end

  test "Formular-Wiederherstellung nach Neuverbindung wechselt nicht auf den ersten Reiter", %{conn: conn} do
    {:ok, _} = Dashboards.create("Zwei")
    {:ok, view, _} = live(conn, "/d/zwei")
    view |> element("button", "Bearbeiten") |> render_click()
    view |> element("button.tab.add") |> render_click()
    {:ok, d} = Dashboards.get("zwei")
    second = List.last(d["tabs"])["id"]
    assert_patch(view, "/d/zwei?tab=#{second}")

    # LiveView schickt nach dem Neuverbinden das Auswahlformular erneut ab
    render_change(view, "open_dashboard", %{"id" => "zwei"})
    assert has_element?(view, ~s(a.tab.active[href="/d/zwei?tab=#{second}"]))
  end

  test "Reiter anlegen, umbenennen, wechseln und löschen", %{conn: conn} do
    {:ok, _} = Dashboards.create("Reiter")
    {:ok, view, _} = live(conn, "/d/reiter")
    view |> element("button", "Bearbeiten") |> render_click()
    view |> element("button.tab.add") |> render_click()
    view |> form("form[phx-submit=rename_tab]", %{name: "Akku"}) |> render_submit()

    {:ok, d} = Dashboards.get("reiter")
    assert Enum.map(d["tabs"], & &1["name"]) == ["Übersicht", "Akku"]

    view |> element("button", "Reiter löschen") |> render_click()
    {:ok, d} = Dashboards.get("reiter")
    assert Enum.map(d["tabs"], & &1["name"]) == ["Übersicht"]
  end

  test "Widgets verschieben, Größe per Ziehen ändern, löschen", %{conn: conn} do
    w1 = Dashboards.widget("value", ["apps_pct"])
    w2 = Dashboards.widget("value", ["test_sine"])
    {:ok, _} = Dashboards.create("Layout", [w1, w2])
    {:ok, view, _} = live(conn, "/d/layout")
    view |> element("button", "Bearbeiten") |> render_click()
    assert has_element?(view, ~s(.resize-handle[data-resize="#{w2["id"]}"]))

    render_hook(view, "reorder", %{"ids" => [w2["id"], w1["id"]]})
    render_hook(view, "resize_to", %{"id" => w2["id"], "w" => 7, "h" => 5})
    render_hook(view, "resize_to", %{"id" => w1["id"], "w" => 99, "h" => 0})
    {:ok, d} = Dashboards.get("layout")
    assert [%{"w" => 7, "h" => 5}, %{"w" => 24, "h" => 1}] = hd(d["tabs"])["widgets"]

    view |> element(~s(button[phx-value-id="#{w1["id"]}"][title="Löschen"])) |> render_click()
    {:ok, d} = Dashboards.get("layout")
    assert [%{"id" => id}] = hd(d["tabs"])["widgets"]
    assert id == w2["id"]
  end

  test "Zeitverlauf mit zwei y-Achsen (nach Einheit) und festem Bereich", %{conn: conn} do
    {:ok, _} = Dashboards.create("Achsen")
    {:ok, view, _} = live(conn, "/d/achsen")
    view |> element("button", "Bearbeiten") |> render_click()
    view |> element("button.add-widget") |> render_click()
    view |> form("#widget-form", %{type: "plot"}) |> render_change()

    html =
      view
      |> form("#widget-form", %{type: "plot", signals: ["apps_pct", "hv_voltage_v", "test_sine"]})
      |> render_change()

    # unterschiedliche Einheiten -> eigene Achsen, Eingabe für Min/Max je Achse
    assert html =~ "axes[0][min]" and html =~ "axes[1][max]"

    view
    |> form("#widget-form", %{
      type: "plot",
      signals: ["apps_pct", "hv_voltage_v", "test_sine"],
      axis: %{"apps_pct" => "0", "hv_voltage_v" => "1", "test_sine" => "0"},
      axes: %{"0" => %{min: "0", max: "100"}, "1" => %{min: "", max: ""}}
    })
    |> render_submit()

    {:ok, d} = Dashboards.get("achsen")
    [w] = hd(d["tabs"])["widgets"]
    assert w["opts"]["series_axis"] == %{"apps_pct" => 0, "hv_voltage_v" => 1, "test_sine" => 0}
    assert [%{"min" => 0, "max" => 100}, %{"min" => nil, "max" => nil} | _] = w["opts"]["axes"]
    assert render(view) =~ "data-axes="
  end

  test "Tabellen-Widget: viele Signale, alle Treffer auswählen, Parameter-Zeile öffnet das Popup", %{conn: conn} do
    {:ok, _} = Dashboards.create("Tabelle")
    {:ok, view, _} = live(conn, "/d/tabelle")
    view |> element("button", "Bearbeiten") |> render_click()
    view |> element("button.add-widget") |> render_click()
    view |> form("#widget-form", %{type: "table"}) |> render_change()
    view |> form("#widget-form", %{type: "table", query: "_"}) |> render_change()
    html = view |> element("button", "Alle Treffer auswählen") |> render_click()
    assert html =~ ~r/Signale \(\d+ von höchstens 40\)/

    view |> form("#widget-form", %{type: "table", query: "_", opts: %{short_names: "true"}}) |> render_submit()
    {:ok, d} = Dashboards.get("tabelle")
    [w] = hd(d["tabs"])["widgets"]
    assert w["type"] == "table" and length(w["signals"]) > 10
    assert "torque_limit_nm" in w["signals"]

    # gemessen werden alle Signale der Tabelle
    assert_push_event(view, "samples", %{values: values}, 3000)
    assert map_size(values) > 10

    view |> element("button", "Fertig") |> render_click()
    assert has_element?(view, ~s(.sigtable tr.param-row[data-signal="torque_limit_nm"]))
    refute has_element?(view, ~s(.sigtable tr.param-row[data-signal="apps_pct"]))
    html = view |> element(~s(.sigtable tr[data-signal="torque_limit_nm"])) |> render_click()
    assert html =~ "param-modal"
  end

  test "Dashboards aus dem ersten Raster (12 Spalten) werden umgerechnet" do
    File.mkdir_p!(Dashboards.dir())
    old = Map.merge(Dashboards.widget("value", ["x"]), %{"w" => 3, "h" => 2})

    File.write!(
      Path.join(Dashboards.dir(), "alt.json"),
      Jason.encode!(%{"id" => "alt", "name" => "Alt", "tabs" => [%{"id" => "t1", "name" => "A", "widgets" => [old]}]})
    )

    {:ok, d} = Dashboards.get("alt")
    assert [%{"w" => 6, "h" => 4}] = hd(d["tabs"])["widgets"]
    assert d["grid"] == 2
  end

  test "Parameter-Popup im Ansichtsmodus: Wert sichtbar, Schreiben gesperrt, Freischalten angeboten", %{conn: conn} do
    {:ok, _} = Dashboards.create("Param", [Dashboards.widget("param", ["torque_limit_nm"])])
    {:ok, view, html} = live(conn, "/d/param")
    assert html =~ "Nur ansehen"
    # Layout ohne Eingabefeld – gleich wie freigeschaltet
    refute has_element?(view, ".widget input")

    html = view |> element(~s(section[phx-value-name="torque_limit_nm"])) |> render_click()
    assert html =~ "Bereich 0.0 … 250.0"
    assert has_element?(view, ".param-modal form[action='/write/unlock']")
    refute has_element?(view, "#param-dialog-form")

    # auch ein manipuliertes Ereignis schreibt nicht
    html = render_submit(view, "write_param", %{"name" => "torque_limit_nm", "value" => "77"})
    assert html =~ "Schreiben gesperrt"
    assert {:ok, 120.0} = Maby.Device.read("torque_limit_nm")

    # falsches Passwort
    conn2 = post(conn, "/write/unlock", %{"password" => "falsch"})
    assert redirected_to(conn2) == "/"
    refute get_session(conn2, "writer_until")
  end

  test "Parameter im Popup schreiben (auch aus einem Zahl-Widget), andere Browser sehen den Wert", %{conn: conn} do
    {:ok, _} =
      Dashboards.create("Param", [Dashboards.widget("param", ["torque_limit_nm"]), Dashboards.widget("value", ["throttle_gain"])])

    conn = unlock(conn)
    {:ok, a, html} = live(conn, "/d/param")
    assert html =~ "Schreiben aktiv"
    {:ok, params_page, _} = live(conn, "/params")

    a |> element(~s(section[phx-value-name="torque_limit_nm"])) |> render_click()
    a |> form("#param-dialog-form", %{value: "77"}) |> render_submit()
    assert {:ok, 77.0} = Maby.Device.read("torque_limit_nm")
    refute has_element?(a, ".param-modal")
    assert_eventually(fn -> render(params_page) =~ "77" end)

    # Fehler bleibt im Popup stehen
    a |> element(~s(section[phx-value-name="torque_limit_nm"])) |> render_click()
    html = a |> form("#param-dialog-form", %{value: "999"}) |> render_submit()
    assert html =~ "außerhalb"
    assert has_element?(a, ".param-modal .form-error")
    render_click(a, "close_param", %{})

    # Zahl-Widget, das einen Parameter zeigt, öffnet ebenfalls das Popup
    a |> element(~s(section[phx-value-name="throttle_gain"])) |> render_click()
    a |> form("#param-dialog-form", %{value: "1.5"}) |> render_submit()
    assert {:ok, 1.5} = Maby.Device.read("throttle_gain")

    # im Bearbeitungsmodus öffnet ein Klick nichts (dort wird verschoben)
    a |> element("button", "Bearbeiten") |> render_click()
    refute has_element?(a, ~s(section[phx-click="open_param"]))

    # wieder sperren
    conn = conn |> recycle() |> auth() |> post("/write/lock")
    refute get_session(conn, "writer_until")
  end

  describe "A2L hochladen" do
    setup %{conn: conn} do
      # eigenes Gerät mit Ersatzdatei-Pfad (wie /data/maby.a2l auf dem Pi)
      stop_supervised!(Maby.Device)
      sim = MabyUi.TestSim.start()
      override = Path.join(sim.dir, "upload/maby.a2l")
      Application.put_env(:maby_ui, :device, Keyword.put(Application.get_env(:maby_ui, :device), :a2l_override, override))
      on_exit(fn -> Application.put_env(:maby_ui, :device, Keyword.delete(Application.get_env(:maby_ui, :device), :a2l_override)) end)
      start_supervised!({Maby.Device, a2l: sim.a2l, a2l_override: override, transport: MabyUi.TestSim.transport(sim)})
      wait_connected()
      on_exit(fn -> MabyUi.TestSim.stop(sim) end)
      %{conn: conn, override: override, a2l: File.read!(sim.a2l)}
    end

    test "gesperrt: Anzeige ja, Hochladen nein", %{conn: conn} do
      {:ok, view, html} = live(conn, "/signals")
      assert html =~ "A2L-Datei" and html =~ "mitgeliefert"
      assert html =~ "Hochladen nur mit Schreibrecht"
      assert has_element?(view, "#a2l-upload input[type=file][disabled]")
    end

    test "freigeschaltet: gültige Datei wird geladen, alle Browser erfahren es", %{conn: conn, override: override, a2l: a2l} do
      conn = unlock(conn)
      {:ok, _} = Dashboards.create("A", [Dashboards.widget("value", ["apps_pct"])])
      {:ok, dash, _} = live(conn, "/d/a")
      {:ok, view, _} = live(conn, "/signals")

      upload = file_input(view, "#a2l-upload", :a2l, [%{name: "neu.A2L", content: a2l, type: "text/plain"}])
      assert render_upload(upload, "neu.A2L") =~ "neu.A2L"
      html = view |> form("#a2l-upload") |> render_submit()
      assert html =~ "Neue A2L geladen" and html =~ "hochgeladen"
      assert File.read!(override) == a2l
      assert %{override: true} = Maby.Device.a2l_info()
      assert Maby.Device.status().connected
      assert_push_event(dash, "toast", %{message: "A2L „neu.A2L“ geladen" <> _}, 2000)

      # zurück zur mitgelieferten
      html = view |> element("button", "Mitgelieferte verwenden") |> render_click()
      assert html =~ "mitgeliefert"
      refute File.exists?(override)
    end

    test "ungültige Datei oder falsche Endung: Fehler, nichts geändert", %{conn: conn, override: override} do
      conn = unlock(conn)
      {:ok, view, _} = live(conn, "/signals")

      upload = file_input(view, "#a2l-upload", :a2l, [%{name: "kaputt.a2l", content: "/begin PROJECT x", type: "text/plain"}])
      render_upload(upload, "kaputt.a2l")
      html = view |> form("#a2l-upload") |> render_submit()
      assert html =~ "MODULE fehlt" or html =~ "nicht lesbar"
      refute File.exists?(override)

      upload = file_input(view, "#a2l-upload", :a2l, [%{name: "bild.png", content: "x", type: "image/png"}])
      render_upload(upload, "bild.png")
      html = view |> form("#a2l-upload") |> render_submit()
      assert html =~ "Bitte eine .a2l-Datei wählen"
    end

    test "aktuelle A2L herunterladen", %{conn: conn, a2l: a2l} do
      assert conn |> get("/a2l/download") |> response(200) == a2l
    end
  end

  test "Signalliste mit Suche", %{conn: conn} do
    {:ok, view, html} = live(conn, "/signals")
    assert html =~ "torque_limit_nm" and html =~ "apps_pct"
    html = view |> form("#signals-filter", %{query: "torque", kind: "all"}) |> render_change()
    assert html =~ "torque_limit_nm"
    refute html =~ "apps_pct"
  end

  test "klassische Oberfläche bleibt erreichbar", %{conn: conn} do
    assert conn |> get("/classic") |> response(200) =~ "MABY"
  end

  defp wait_connected(tries \\ 50) do
    cond do
      Maby.Device.status().connected -> :ok
      tries == 0 -> flunk("keine Verbindung")
      true -> Process.sleep(100) && wait_connected(tries - 1)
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
