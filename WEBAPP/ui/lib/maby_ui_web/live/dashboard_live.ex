defmodule MabyUiWeb.DashboardLive do
  @moduledoc """
  Dashboards mit Reitern und Widgets (F-UI-04, F-WID-01..04).

  Aufbau und Bearbeitung laufen hier in Elixir; die Messwerte selbst zeichnet der Browser
  (`priv/static/live.js`, Hooks `Plot`, `Value`, `Bar`). Die LiveView abonniert bei
  `Maby.Subscriptions` genau die Signale der Widgets im **sichtbaren Reiter** und reicht die
  Pakete als `samples`-Ereignis an den Browser weiter. Andere Browser messen unabhängig davon
  ihre eigenen Signale mit (gemeinsame Messung = Vereinigung).

  Dashboards liegen auf dem Pi (`MabyUi.Dashboards`); Änderungen anderer Browser werden
  sofort übernommen.
  """
  use Phoenix.LiveView
  import MabyUiWeb.Icons, only: [icon: 1]

  alias MabyUi.Dashboards
  alias MabyUiWeb.Layouts
  alias MabyUiWeb.LiveStatus

  @data_types ~w(value plot bar table)
  # Signale je Widget: Zeitverlauf bleibt lesbar, Tabelle passt noch auf den Bus (Vereinigung!)
  @max_signals %{"plot" => 8, "table" => 40}

  # ---------------------------------------------------------------- Lebenszyklus
  @impl true
  def mount(_params, _session, socket) do
    if connected?(socket), do: Phoenix.PubSub.subscribe(MabyUi.PubSub, Dashboards.topic())

    signals = LiveStatus.safe(fn -> Maby.Device.signals() end) || []

    {:ok,
     assign(socket,
       signals: Map.new(signals, &{&1.name, meta(&1)}),
       signal_names: Enum.map(signals, & &1.name),
       dashboards: Dashboards.list(),
       dash: nil,
       tab: nil,
       edit: false,
       dialog: nil,
       params: %{},
       param_dialog: nil,
       subscribed: nil,
       default_signals: signals
     )}
  end

  @impl true
  def handle_params(params, _uri, %{assigns: %{live_action: :index}} = socket) do
    # Start-Dashboard nur aus einer A2L füllen, die zum Steuergerät passt (frischer Pi mit der
    # mitgelieferten Simulator-A2L: leerer Reiter statt Widgets mit fehlenden Signalen)
    signals = if socket.assigns.status.epk_ok, do: socket.assigns.default_signals, else: []
    {:ok, id} = Dashboards.ensure_default(signals)
    {:noreply, push_patch(socket, to: path(id, params["tab"]), replace: true)}
  end

  def handle_params(%{"id" => id} = params, _uri, socket) do
    case Dashboards.get(id) do
      {:ok, dash} ->
        tab = find_tab(dash, params["tab"]) || hd(dash["tabs"])

        {:noreply,
         socket
         |> assign(dash: dash, tab: tab["id"], dashboards: Dashboards.list())
         |> refresh_tab()}

      :error ->
        {:noreply,
         socket
         |> put_flash(:error, "Dashboard „#{id}“ gibt es nicht (mehr).")
         |> push_patch(to: "/")}
    end
  end

  # ---------------------------------------------------------------- Ansicht
  @impl true
  def render(assigns) do
    ~H"""
    <Layouts.app
      flash={@flash}
      status={@status}
      measurement={@measurement}
      version={@version}
      page={:dashboard}
      writer_until={@writer_until}
    >
      <div :if={@dash} class="dash">
        <div class="dash-bar">
          <form id="dashboard-select" phx-change="open_dashboard" phx-auto-recover="ignore" class="inline">
            <select name="id" aria-label="Dashboard">
              <option :for={d <- @dashboards} value={d.id} selected={d.id == @dash["id"]}>
                {d.name}
              </option>
            </select>
          </form>
          <form :if={@edit} phx-submit="rename_dashboard" class="inline">
            <input name="name" value={@dash["name"]} aria-label="Name des Dashboards" />
            <button>Umbenennen</button>
          </form>
          <button :if={@edit} phx-click="new_dashboard"><.icon name="plus" /> Dashboard</button>
          <button
            :if={@edit and length(@dashboards) > 1}
            phx-click="delete_dashboard"
            data-confirm={"Dashboard „#{@dash["name"]}“ für alle löschen?"}
            class="danger"
          >
            Löschen
          </button>
          <span class="spacer"></span>
          <button phx-click="toggle_edit" class={@edit && "primary"}>
            {if @edit, do: "Fertig", else: "Bearbeiten"}
          </button>
        </div>

        <div class="tabs" role="tablist">
          <.link
            :for={t <- @dash["tabs"]}
            patch={path(@dash["id"], t["id"])}
            class={["tab", t["id"] == @tab && "active"]}
            role="tab"
          >
            {t["name"]}
          </.link>
          <button :if={@edit} phx-click="add_tab" class="tab add"><.icon name="plus" /> Reiter</button>
          <form :if={@edit} phx-submit="rename_tab" class="inline tab-edit">
            <input name="name" value={current_tab(assigns)["name"]} aria-label="Name des Reiters" />
            <button>Umbenennen</button>
            <button
              :if={length(@dash["tabs"]) > 1}
              type="button"
              phx-click="delete_tab"
              data-confirm={"Reiter „#{current_tab(assigns)["name"]}“ mit allen Widgets löschen?"}
              class="danger"
            >
              Reiter löschen
            </button>
          </form>
        </div>

        <div id="grid" class={["grid", @edit && "editing"]} phx-hook="Grid" data-edit={to_string(@edit)}>
          <section
            :for={w <- current_tab(assigns)["widgets"]}
            id={"w-" <> w["id"]}
            class={["widget", "widget-" <> w["type"]]}
            data-id={w["id"]}
            draggable={to_string(@edit)}
            style={"grid-column: span #{w["w"]}; grid-row: span #{w["h"]}"}
            phx-click={param_target(w, @signals, @edit) && "open_param"}
            phx-value-name={param_target(w, @signals, @edit)}
            title={param_target(w, @signals, @edit) && "Klicken: Parameter ansehen und schreiben"}
            data-clickable={to_string(param_target(w, @signals, @edit) != nil)}
          >
            <header class="widget-head">
              <span class="widget-title" title={Enum.join(w["signals"], ", ")}>{title(w)}</span>
              <span :if={param_target(w, @signals, @edit)} class="edit-hint"><.icon name="pen" /></span>
              <span :if={@edit} class="tools">
                <button phx-click="edit_widget" phx-value-id={w["id"]} title="Einstellungen"><.icon name="gear" /></button>
                <button
                  phx-click="delete_widget"
                  phx-value-id={w["id"]}
                  data-confirm="Widget löschen?"
                  title="Löschen"
                  class="danger"
                >
                  <.icon name="xmark" />
                </button>
              </span>
            </header>
            <div
              :if={@edit}
              class="resize-handle"
              data-resize={w["id"]}
              draggable="false"
              title="Ziehen ändert die Größe"
            >
            </div>
            <.widget_body w={w} signals={@signals} params={@params} />
          </section>
          <button :if={@edit} class="add-widget" phx-click="open_add"><.icon name="plus" /> Widget</button>
          <p :if={not @edit and current_tab(assigns)["widgets"] == []} class="empty">
            Dieser Reiter ist leer. Über „Bearbeiten“ Widgets hinzufügen.
          </p>
        </div>
      </div>

      <.widget_dialog
        :if={@dialog}
        dialog={@dialog}
        signals={@signals}
        signal_names={@signal_names}
      />

      <.param_dialog
        :if={@param_dialog}
        dialog={@param_dialog}
        sig={@signals[@param_dialog.name]}
        value={@params[@param_dialog.name]}
        device_ok={@status.write_allowed}
        unlocked={MabyUiWeb.WriteAccess.allowed?(@writer_until)}
      />
    </Layouts.app>
    """
  end

  # Widget-Inhalt. Live-Werte schreibt der Browser (Hooks), der Server liefert nur das Gerüst.
  attr :w, :map, required: true
  attr :signals, :map, required: true
  attr :params, :map, required: true

  # Parameter: nur der Wert (sieht im Ansichtsmodus genauso aus); Schreiben im Popup
  defp widget_body(%{w: %{"type" => "param"}} = assigns) do
    assigns = assign(assigns, name: List.first(assigns.w["signals"]))
    assigns = assign(assigns, sig: assigns.signals[assigns.name])

    ~H"""
    <div :if={@sig == nil} class="missing">Parameter fehlt in der A2L</div>
    <div :if={@sig} class="param-current" id={"fit-" <> @w["id"]} phx-hook="Fit">
      <span class="big" data-role="value">{format(@params[@name])}</span> <span class="unit">{@sig.unit}</span>
    </div>
    """
  end

  # Tabelle: Zeilen rendert der Server, die Werte schreibt der Hook "Table". Parameter-Zeilen
  # öffnen per Klick das Popup zum Schreiben.
  defp widget_body(%{w: %{"type" => "table"}} = assigns) do
    short = assigns.w["opts"]["short_names"] != false

    rows =
      for n <- assigns.w["signals"] do
        m = assigns.signals[n]
        %{name: n, label: if(short, do: n |> String.split(".") |> List.last(), else: n), meta: m}
      end

    assigns = assign(assigns, rows: rows)

    ~H"""
    <div
      id={hook_id("table", @w)}
      class="sigtable"
      phx-hook="Table"
      phx-update="ignore"
      data-decimals={@w["opts"]["decimals"]}
    >
      <table>
        <tbody>
          <tr
            :for={r <- @rows}
            data-signal={r.name}
            data-float={to_string(r.meta != nil and r.meta.float)}
            class={r.meta && r.meta.kind == :characteristic && r.meta.writable && "param-row"}
            phx-click={r.meta && r.meta.kind == :characteristic && r.meta.writable && "open_param"}
            phx-value-name={r.name}
            title={if r.meta, do: "#{r.name}\n#{r.meta.description}", else: "#{r.name}: fehlt in der A2L"}
          >
            <td class="n">
              {r.label}
              <.icon :if={r.meta && r.meta.kind == :characteristic && r.meta.writable} name="pen" class="row-pen" />
            </td>
            <td class="v" data-role="v">{if r.meta, do: "–", else: "fehlt"}</td>
            <td class="u">{r.meta && r.meta.unit}</td>
          </tr>
        </tbody>
      </table>
    </div>
    """
  end

  defp widget_body(%{w: %{"type" => "plot"}} = assigns) do
    o = assigns.w["opts"]
    sa = o["series_axis"] || %{}
    series = for n <- assigns.w["signals"], m = assigns.signals[n], do: %{name: n, unit: m.unit, axis: sa[n] || 0}

    axes =
      for {a, i} <- Enum.with_index(o["axes"] || []),
          do: %{min: a["min"], max: a["max"], label: series |> Enum.filter(&(&1.axis == i)) |> Enum.map(& &1.unit) |> Enum.uniq() |> Enum.join(", ")}

    assigns = assign(assigns, series: series, axes: axes)

    ~H"""
    <div
      id={hook_id("plot", @w)}
      class="plot"
      phx-hook="Plot"
      phx-update="ignore"
      data-series={Jason.encode!(@series)}
      data-axes={Jason.encode!(@axes)}
      data-window={@w["opts"]["window_s"] || 10}
    >
    </div>
    """
  end

  defp widget_body(assigns) do
    assigns = assign(assigns, name: List.first(assigns.w["signals"]))
    assigns = assign(assigns, sig: assigns.signals[assigns.name], o: assigns.w["opts"])

    ~H"""
    <div :if={@sig == nil} class="missing">Signal fehlt in der A2L</div>
    <div
      :if={@sig && @w["type"] == "value"}
      id={hook_id("value", @w)}
      class="value"
      phx-hook="Value"
      phx-update="ignore"
      data-signal={@name}
      data-decimals={@o["decimals"]}
      data-float={to_string(@sig.float)}
    >
      <span class="big" data-role="value">–</span> <span class="unit">{@sig.unit}</span>
    </div>
    <div
      :if={@sig && @w["type"] == "bar"}
      id={hook_id("bar", @w)}
      class="bar"
      phx-hook="Bar"
      phx-update="ignore"
      data-signal={@name}
      data-min={@o["min"]}
      data-max={@o["max"]}
      data-warn={@o["warn"]}
      data-crit={@o["crit"]}
      data-float={to_string(@sig.float)}
    >
      <div class="bar-value"><span class="big" data-role="value">–</span> <span class="unit">{@sig.unit}</span></div>
      <div class="bar-track"><div class="bar-fill" data-role="fill"></div></div>
      <div class="bar-scale"><span>{@o["min"]}</span><span>{@o["max"]}</span></div>
    </div>
    """
  end

  # Popup zum Ansehen und Schreiben eines Parameters. Gesperrt: Freischalten direkt hier.
  attr :dialog, :map, required: true
  attr :sig, :map, required: true
  attr :value, :any, required: true
  attr :device_ok, :boolean, required: true
  attr :unlocked, :boolean, required: true

  defp param_dialog(assigns) do
    ~H"""
    <div class="modal-backdrop" phx-click="close_param"></div>
    <div
      class="modal param-modal"
      role="dialog"
      aria-label={"Parameter #{@dialog.name}"}
      phx-window-keydown="close_param"
      phx-key="Escape"
    >
      <h2 class="mono">{@dialog.name}</h2>
      <p :if={@sig && @sig.description not in [nil, ""]} class="muted">{@sig.description}</p>
      <div class="param-now">
        <span class="big">{format(@value)}</span> <span class="unit">{@sig && @sig.unit}</span>
      </div>
      <p :if={@sig} class="muted range">
        Bereich {MabyUiWeb.Format.range(@sig.lower, @sig.upper)} {@sig.unit}
      </p>

      <p :if={@sig && not @sig.writable} class="muted">Dieser Parameter ist schreibgeschützt.</p>
      <p :if={@dialog.error} class="form-error">{@dialog.error}</p>

      <form :if={@unlocked and @device_ok and @sig && @sig.writable} id="param-dialog-form" phx-submit="write_param">
        <input type="hidden" name="name" value={@dialog.name} />
        <input
          id="param-dialog-value"
          name="value"
          type="number"
          inputmode="decimal"
          step="any"
          min={@sig && @sig.lower}
          max={@sig && @sig.upper}
          value={@value}
          aria-label={"Neuer Wert für #{@dialog.name}"}
          phx-mounted={Phoenix.LiveView.JS.focus()}
          autocomplete="off"
        />
        <div class="row end">
          <button type="button" phx-click="close_param">Abbrechen</button>
          <button class="primary">Schreiben</button>
        </div>
      </form>

      <div :if={not @device_ok and @sig && @sig.writable} class="locked">
        <p>Schreiben ist gerade nicht möglich (Steuergerät getrennt oder A2L passt nicht zur Firmware).</p>
        <div class="row end"><button type="button" phx-click="close_param">Schließen</button></div>
      </div>

      <div :if={@device_ok and not @unlocked and @sig && @sig.writable} class="locked">
        <p><.icon name="lock" /> Nur ansehen. Zum Schreiben mit dem Passwort freischalten:</p>
        <form action="/write/unlock" method="post" class="row csrf-form">
          <input type="hidden" name="_csrf_token" value="" />
          <input
            type="password"
            name="password"
            placeholder="Passwort"
            autocomplete="current-password"
            aria-label="Passwort zum Schreiben"
            class="grow"
          />
          <button type="button" phx-click="close_param">Abbrechen</button>
          <button class="primary"><.icon name="lock-open" /> Freischalten</button>
        </form>
      </div>
    </div>
    """
  end

  attr :dialog, :map, required: true
  attr :signals, :map, required: true
  attr :signal_names, :list, required: true

  defp widget_dialog(assigns) do
    d = assigns.dialog
    single = max_signals(d.type) == 1

    pool =
      case d.type do
        "param" -> Enum.filter(assigns.signal_names, &assigns.signals[&1].writable)
        _ -> assigns.signal_names
      end

    q = String.downcase(d.query)
    matches = Enum.filter(pool, &(q == "" or String.contains?(String.downcase(&1), q)))
    shown = d.signals ++ Enum.take(matches -- d.signals, 100)

    assigns =
      assign(assigns,
        d: d,
        single: single,
        shown: shown,
        more: max(length(matches -- d.signals) - 100, 0)
      )

    ~H"""
    <div class="modal-backdrop" phx-click="close_dialog"></div>
    <div class="modal" role="dialog" aria-label="Widget">
      <form id="widget-form" phx-change="dialog_change" phx-submit="dialog_save">
        <h2>{if @d.mode == :new, do: "Widget hinzufügen", else: "Widget bearbeiten"}</h2>
        <div class="row">
          <label>
            Art
            <select name="type">
              <option :for={{v, l} <- type_labels()} value={v} selected={v == @d.type}>{l}</option>
            </select>
          </label>
          <label class="grow">
            Titel <input name="title" value={@d.title} placeholder="automatisch aus dem Signal" />
          </label>
        </div>

        <fieldset class="signal-pick">
          <legend>
            {if @single, do: "Signal", else: "Signale (#{length(@d.signals)} von höchstens #{max_signals(@d.type)})"}
          </legend>
          <input
            name="query"
            value={@d.query}
            placeholder="Signal suchen …"
            autocomplete="off"
            phx-debounce="150"
          />
          <input type="hidden" name="signals[]" value="" />
          <ul class="pick-list">
            <li :for={n <- @shown}>
              <label>
                <input
                  type={if @single, do: "radio", else: "checkbox"}
                  name="signals[]"
                  value={n}
                  checked={n in @d.signals}
                />
                <span class="mono">{n}</span>
                <span class="unit">{@signals[n] && @signals[n].unit}</span>
                <span :if={@signals[n] && @signals[n].kind == :characteristic} class="tag">Parameter</span>
              </label>
            </li>
            <li :if={@more > 0} class="muted">… {@more} weitere, Suche verfeinern</li>
          </ul>
          <div :if={@d.type == "table"} class="row pick-actions">
            <button type="button" phx-click="dialog_pick_all">
              <.icon name="plus" /> Alle Treffer auswählen
            </button>
            <button type="button" phx-click="dialog_pick_none">Auswahl leeren</button>
          </div>
        </fieldset>

        <div :if={@d.type == "plot"} class="row">
          <label>
            Zeitfenster (s) <input name="opts[window_s]" type="number" min="1" max="60" value={@d.opts["window_s"]} />
          </label>
        </div>
        <fieldset :if={@d.type == "plot" and @d.signals != []} class="axes-pick">
          <legend>y-Achsen (leer = automatisch)</legend>
          <table>
            <tr :for={n <- @d.signals}>
              <td class="mono">{n}</td>
              <td class="unit">{@signals[n] && @signals[n].unit}</td>
              <td>
                <select name={"axis[#{n}]"} aria-label={"Achse für #{n}"}>
                  <option :for={i <- 0..3} value={i} selected={@d.opts["series_axis"][n] == i}>
                    Achse {i + 1}
                  </option>
                </select>
              </td>
            </tr>
          </table>
          <div :for={i <- used_axes(@d)} class="row">
            <span class="axis-name">Achse {i + 1}</span>
            <label>
              Min
              <input name={"axes[#{i}][min]"} type="number" step="any" value={axis_val(@d, i, "min")} placeholder="auto" />
            </label>
            <label>
              Max
              <input name={"axes[#{i}][max]"} type="number" step="any" value={axis_val(@d, i, "max")} placeholder="auto" />
            </label>
          </div>
        </fieldset>
        <div :if={@d.type == "table"} class="row">
          <label>
            Nachkommastellen
            <input name="opts[decimals]" type="number" min="0" max="6" value={@d.opts["decimals"]} placeholder="auto" />
          </label>
          <label class="check">
            <input type="hidden" name="opts[short_names]" value="false" />
            <input type="checkbox" name="opts[short_names]" value="true" checked={@d.opts["short_names"] in [true, "true"]} />
            Namen kürzen (nur Teil nach dem letzten Punkt, z. B. model_B.Gain → Gain)
          </label>
        </div>
        <div :if={@d.type == "value"} class="row">
          <label>
            Nachkommastellen
            <input name="opts[decimals]" type="number" min="0" max="6" value={@d.opts["decimals"]} placeholder="auto" />
          </label>
        </div>
        <div :if={@d.type == "bar"} class="row">
          <label>Minimum <input name="opts[min]" type="number" step="any" value={@d.opts["min"]} /></label>
          <label>Maximum <input name="opts[max]" type="number" step="any" value={@d.opts["max"]} /></label>
          <label>Warnung ab <input name="opts[warn]" type="number" step="any" value={@d.opts["warn"]} placeholder="–" /></label>
          <label>Kritisch ab <input name="opts[crit]" type="number" step="any" value={@d.opts["crit"]} placeholder="–" /></label>
        </div>

        <p :if={@d.error} class="form-error">{@d.error}</p>
        <div class="row end">
          <button type="button" phx-click="close_dialog">Abbrechen</button>
          <button class="primary" disabled={@d.signals == []}>
            {if @d.mode == :new, do: "Hinzufügen", else: "Übernehmen"}
          </button>
        </div>
      </form>
    </div>
    """
  end

  # ---------------------------------------------------------------- Ereignisse: Dashboard/Reiter
  @impl true
  # gleiches Dashboard (z. B. Formular-Wiederherstellung nach Neuverbindung): Reiter behalten
  def handle_event("open_dashboard", %{"id" => id}, %{assigns: %{dash: %{"id" => id}}} = socket),
    do: {:noreply, socket}

  def handle_event("open_dashboard", %{"id" => id}, socket),
    do: {:noreply, push_patch(socket, to: path(id, nil))}

  def handle_event("toggle_edit", _, socket),
    do: {:noreply, assign(socket, edit: not socket.assigns.edit, dialog: nil)}

  def handle_event("new_dashboard", _, socket) do
    {:ok, d} = Dashboards.create("Neues Dashboard")
    {:noreply, socket |> assign(edit: true) |> push_patch(to: path(d["id"], nil))}
  end

  def handle_event("rename_dashboard", %{"name" => name}, socket),
    do: {:noreply, update_dash(socket, &Map.put(&1, "name", Dashboards.clean_name(name, &1["name"])))}

  def handle_event("delete_dashboard", _, socket) do
    Dashboards.delete(socket.assigns.dash["id"])
    {:noreply, socket |> assign(edit: false) |> push_patch(to: "/")}
  end

  def handle_event("add_tab", _, socket) do
    tab = %{"id" => Dashboards.new_id("t"), "name" => "Reiter #{length(socket.assigns.dash["tabs"]) + 1}", "widgets" => []}
    socket = update_dash(socket, &Map.update!(&1, "tabs", fn ts -> ts ++ [tab] end))
    {:noreply, push_patch(socket, to: path(socket.assigns.dash["id"], tab["id"]))}
  end

  def handle_event("rename_tab", %{"name" => name}, socket),
    do: {:noreply, update_tab(socket, &Map.put(&1, "name", Dashboards.clean_name(name, &1["name"])))}

  def handle_event("delete_tab", _, socket) do
    tab = socket.assigns.tab
    socket = update_dash(socket, &Map.update!(&1, "tabs", fn ts -> Enum.reject(ts, fn t -> t["id"] == tab end) end))
    {:noreply, push_patch(socket, to: path(socket.assigns.dash["id"], nil))}
  end

  # ---------------------------------------------------------------- Ereignisse: Widgets
  def handle_event("open_add", _, socket),
    do: {:noreply, assign(socket, dialog: new_dialog(:new, Dashboards.widget("value", [])))}

  def handle_event("edit_widget", %{"id" => id}, socket) do
    case Enum.find(current_tab(socket.assigns)["widgets"], &(&1["id"] == id)) do
      nil -> {:noreply, socket}
      w -> {:noreply, assign(socket, dialog: new_dialog({:edit, id}, w))}
    end
  end

  def handle_event("close_dialog", _, socket), do: {:noreply, assign(socket, dialog: nil)}

  # Tabelle: alle Treffer der Suche übernehmen (bis zur Höchstzahl)
  def handle_event("dialog_pick_all", _, socket) do
    d = socket.assigns.dialog
    q = String.downcase(d.query)
    hits = Enum.filter(socket.assigns.signal_names, &(q == "" or String.contains?(String.downcase(&1), q)))
    signals = Enum.take(Enum.uniq(d.signals ++ hits), max_signals(d.type))
    {:noreply, assign(socket, dialog: %{d | signals: signals})}
  end

  def handle_event("dialog_pick_none", _, socket),
    do: {:noreply, assign(socket, dialog: %{socket.assigns.dialog | signals: []})}

  def handle_event("dialog_change", params, socket),
    do: {:noreply, assign(socket, dialog: dialog_from_params(socket.assigns.dialog, params, socket.assigns.signals))}

  def handle_event("dialog_save", params, socket) do
    d = dialog_from_params(socket.assigns.dialog, params, socket.assigns.signals)
    opts = clean_opts(d.type, d.opts)

    case d.mode do
      :new ->
        w = Dashboards.widget(d.type, d.signals, title: d.title, opts: opts)
        save_widgets(socket, d, fn ws -> ws ++ [w] end)

      {:edit, id} ->
        save_widgets(socket, d, fn ws ->
          Enum.map(ws, fn
            %{"id" => ^id} = w ->
              size = if w["type"] == d.type, do: %{}, else: Map.new(Enum.zip(~w(w h), Tuple.to_list(Dashboards.default_size(d.type))))
              w |> Map.merge(%{"type" => d.type, "title" => d.title, "signals" => d.signals, "opts" => opts}) |> Map.merge(size)

            w ->
              w
          end)
        end)
    end
  end

  def handle_event("delete_widget", %{"id" => id}, socket),
    do: {:noreply, socket |> update_widgets(&Enum.reject(&1, fn w -> w["id"] == id end)) |> refresh_tab()}

  # Größe per Ziehen an der Ecke unten rechts (Hook "Grid"), in Rasterzellen
  def handle_event("resize_to", %{"id" => id, "w" => w, "h" => h}, socket)
      when is_integer(w) and is_integer(h) do
    {:noreply,
     update_widgets(socket, fn ws ->
       Enum.map(ws, fn
         %{"id" => ^id} = x -> %{x | "w" => clamp(w, 1, Dashboards.cols()), "h" => clamp(h, 1, 40)}
         x -> x
       end)
     end)}
  end

  # Neue Reihenfolge per Ziehen und Ablegen (Hook "Grid")
  def handle_event("reorder", %{"ids" => ids}, socket) when is_list(ids) do
    {:noreply,
     update_widgets(socket, fn ws ->
       by_id = Map.new(ws, &{&1["id"], &1})
       ordered = for id <- ids, w = by_id[id], do: w
       ordered ++ Enum.reject(ws, &(&1["id"] in ids))
     end)}
  end

  # ---------------------------------------------------------------- Ereignisse: Parameter
  # Popup öffnen: aktuellen Wert frisch lesen (auch für Parameter in Zahl-/Balken-Widgets)
  def handle_event("open_param", %{"name" => name}, socket) do
    if socket.assigns.edit or not Map.has_key?(socket.assigns.signals, name) do
      {:noreply, socket}
    else
      {:noreply, socket |> read_params([name]) |> assign(param_dialog: %{name: name, error: nil})}
    end
  end

  def handle_event("close_param", _, socket), do: {:noreply, assign(socket, param_dialog: nil)}

  def handle_event("write_param", %{"name" => name, "value" => value}, socket) do
    with :ok <- check_writer(socket),
         {v, ""} <- Float.parse(String.trim(value)),
         {:ok, back} <- Maby.Device.write(name, v) do
      MabyUi.Bridge.push(%{type: "param", name: name, value: back, by: socket.assigns.user})
      {:noreply, assign(socket, params: Map.put(socket.assigns.params, name, back), param_dialog: nil)}
    else
      {:error, msg} -> {:noreply, write_error(socket, msg)}
      _ -> {:noreply, write_error(socket, "„#{value}“ ist keine Zahl")}
    end
  catch
    :exit, _ -> {:noreply, write_error(socket, "Steuergerät antwortet nicht")}
  end

  # ---------------------------------------------------------------- Nachrichten
  @impl true
  def handle_info({:maby, :samples, batch}, socket), do: {:noreply, push_event(socket, "samples", batch)}

  def handle_info({:maby, :history, batches}, socket),
    do: {:noreply, push_event(socket, "history", %{batches: batches})}

  # neue A2L: Signalbeschreibungen neu lesen und neu abonnieren (Adressen können sich geändert haben)
  def handle_info({:maby_push, %{type: "a2l"}}, socket) do
    signals = LiveStatus.safe(fn -> Maby.Device.signals() end) || []

    {:noreply,
     socket
     |> assign(signals: Map.new(signals, &{&1.name, meta(&1)}), signal_names: Enum.map(signals, & &1.name), subscribed: nil)
     |> refresh_tab()}
  end

  def handle_info({:maby_push, %{type: "param", name: n, value: v}}, socket),
    do: {:noreply, assign(socket, params: Map.put(socket.assigns.params, n, v))}

  # Änderung eines anderen Browsers: neu laden (eigene Änderungen sind schon übernommen)
  def handle_info({:dashboard_changed, _id, from}, socket) when from == self(), do: {:noreply, socket}

  def handle_info({:dashboard_changed, id, _from}, socket) do
    socket = assign(socket, dashboards: Dashboards.list())

    if socket.assigns.dash && socket.assigns.dash["id"] == id do
      case Dashboards.get(id) do
        {:ok, dash} ->
          tab = find_tab(dash, socket.assigns.tab) || hd(dash["tabs"])
          {:noreply, socket |> assign(dash: dash, tab: tab["id"]) |> refresh_tab()}

        :error ->
          {:noreply, socket |> put_flash(:info, "Das Dashboard wurde gelöscht.") |> push_patch(to: "/")}
      end
    else
      {:noreply, socket}
    end
  end

  def handle_info(_msg, socket), do: {:noreply, socket}

  # Fehler im offenen Popup anzeigen, sonst als Hinweis oben
  defp write_error(%{assigns: %{param_dialog: %{} = d}} = socket, msg),
    do: assign(socket, param_dialog: %{d | error: msg})

  defp write_error(socket, msg), do: put_flash(socket, :error, msg)

  # Parameter, den ein Klick auf das Widget öffnet: Parameter-Widget oder Zahl/Balken, die einen
  # schreibbaren Parameter anzeigen; nicht im Bearbeitungsmodus (dort wird verschoben)
  defp param_target(_w, _signals, true), do: nil

  defp param_target(%{"type" => t, "signals" => [n | _]}, signals, false) when t in ~w(param value bar) do
    if signals[n] && signals[n].kind == :characteristic, do: n
  end

  defp param_target(_w, _signals, _edit), do: nil

  # Schreibschutz (MabyUiWeb.WriteAccess): Freischaltung kann inzwischen abgelaufen sein
  defp check_writer(socket) do
    if MabyUiWeb.WriteAccess.allowed?(socket.assigns.writer_until),
      do: :ok,
      else: {:error, "Schreiben gesperrt: oben rechts mit Passwort freischalten"}
  end

  # ---------------------------------------------------------------- Hilfen: Zustand
  defp current_tab(%{dash: dash, tab: tab}), do: find_tab(dash, tab) || hd(dash["tabs"])

  defp find_tab(_dash, nil), do: nil
  defp find_tab(dash, id), do: Enum.find(dash["tabs"], &(&1["id"] == id))

  defp update_dash(socket, fun) do
    {:ok, dash} = Dashboards.save(fun.(socket.assigns.dash))
    {:ok, dash} = Dashboards.get(dash["id"])
    assign(socket, dash: dash, dashboards: Dashboards.list())
  end

  defp update_tab(socket, fun) do
    tab = socket.assigns.tab

    update_dash(socket, fn d ->
      Map.update!(d, "tabs", fn ts -> Enum.map(ts, &if(&1["id"] == tab, do: fun.(&1), else: &1)) end)
    end)
  end

  defp update_widgets(socket, fun), do: update_tab(socket, &Map.update!(&1, "widgets", fun))

  defp save_widgets(socket, d, fun) do
    cond do
      d.signals == [] ->
        {:noreply, assign(socket, dialog: %{d | error: "Bitte ein Signal auswählen"})}

      true ->
        # passt die Messung nicht mehr (Buslast), meldet refresh_tab/1 das als Hinweis
        {:noreply, socket |> update_widgets(fun) |> refresh_tab() |> assign(dialog: nil)}
    end
  end

  # Abonnement und Parameterwerte an den sichtbaren Reiter anpassen
  defp refresh_tab(socket) do
    widgets = current_tab(socket.assigns)["widgets"]

    names =
      for w <- widgets, w["type"] in @data_types, n <- w["signals"], Map.has_key?(socket.assigns.signals, n),
          uniq: true,
          do: n

    socket
    |> subscribe(Enum.sort(names))
    |> read_params(for w <- widgets, w["type"] == "param", n <- w["signals"], uniq: true, do: n)
  end

  defp subscribe(%{assigns: %{subscribed: names}} = socket, names), do: socket

  defp subscribe(socket, names) do
    if connected?(socket) do
      case LiveStatus.safe(fn -> Maby.Subscriptions.set(names) end) do
        {:ok, _} -> assign(socket, subscribed: names)
        {:error, msg} -> put_flash(socket, :error, "Messung: " <> msg)
        nil -> socket
      end
    else
      socket
    end
  end

  defp read_params(socket, []), do: socket

  defp read_params(socket, names) do
    if connected?(socket) do
      values =
        for n <- names, {:ok, v} <- [LiveStatus.safe(fn -> Maby.Device.read(n) end)], into: %{}, do: {n, v}

      assign(socket, params: Map.merge(socket.assigns.params, values))
    else
      socket
    end
  end

  # ---------------------------------------------------------------- Hilfen: Dialog
  defp new_dialog(mode, w) do
    %{mode: mode, type: w["type"], title: w["title"], signals: w["signals"], opts: w["opts"], query: "", error: nil}
  end

  defp dialog_from_params(d, params, meta) do
    type = if params["type"] in Dashboards.types(), do: params["type"], else: d.type
    picked = Enum.reject(List.wrap(params["signals"]), &(&1 == ""))
    picked = if params["_target"] == ["type"] and type != d.type, do: d.signals, else: picked

    max = max_signals(type)
    signals = if max == 1, do: Enum.take(picked, -1), else: Enum.take(picked, max)

    opts =
      if type != d.type,
        do: Dashboards.default_opts(type),
        else: Map.merge(d.opts, params["opts"] || %{})

    opts = if type == "plot", do: plot_axes(opts, params, signals, meta), else: opts

    %{d | type: type, title: params["title"] || d.title, signals: signals, opts: opts, query: params["query"] || "", error: nil}
  end

  # Achse je Signal: Auswahl aus dem Formular, sonst gleiche Einheit = gleiche Achse,
  # sonst die nächste freie (höchstens 4 Achsen); Min/Max je Achse als eingegebener Text
  defp plot_axes(opts, params, signals, meta) do
    chosen =
      for {n, v} <- params["axis"] || %{}, {i, ""} <- [Integer.parse(to_string(v))], i in 0..3, into: %{}, do: {n, i}

    known = opts |> Map.get("series_axis", %{}) |> Map.merge(chosen) |> Map.take(signals)

    series_axis =
      Enum.reduce(signals, known, fn n, acc ->
        if Map.has_key?(acc, n) do
          acc
        else
          unit = meta[n] && meta[n].unit
          same = Enum.find_value(acc, fn {m, i} -> if meta[m] && meta[m].unit == unit, do: i end)
          free = Enum.find(0..3, 3, &(&1 not in Map.values(acc)))
          Map.put(acc, n, same || free)
        end
      end)

    axes =
      for i <- 0..3 do
        old = Enum.at(opts["axes"] || [], i) || %{"min" => nil, "max" => nil}
        Map.merge(old, get_in(params, ["axes", "#{i}"]) || %{})
      end

    Map.merge(opts, %{"series_axis" => series_axis, "axes" => axes})
  end

  defp used_axes(d), do: d.opts["series_axis"] |> Map.take(d.signals) |> Map.values() |> Enum.uniq() |> Enum.sort()
  defp axis_val(d, i, k), do: (Enum.at(d.opts["axes"], i) || %{})[k]

  defp clean_opts("table", opts) do
    %{"decimals" => number(opts["decimals"], nil), "short_names" => opts["short_names"] in [true, "true"]}
  end

  defp clean_opts("plot", opts) do
    %{
      "window_s" => number(opts["window_s"], 10),
      "series_axis" => opts["series_axis"] || %{},
      "axes" => for(a <- opts["axes"] || [], do: %{"min" => number(a["min"], nil), "max" => number(a["max"], nil)})
    }
  end

  defp clean_opts(type, opts) do
    Map.new(Dashboards.default_opts(type), fn {k, default} ->
      {k, number(opts[k], default)}
    end)
  end

  defp number(v, default) when is_binary(v) do
    case Float.parse(String.trim(v)) do
      {f, ""} -> if f == trunc(f), do: trunc(f), else: f
      _ -> default
    end
  end

  defp number(v, _default) when is_number(v), do: v
  defp number(_, default), do: default

  # ---------------------------------------------------------------- Hilfen: Darstellung
  defp meta(s) do
    %{
      unit: s.unit || "",
      kind: s.kind,
      lower: s.lower,
      upper: s.upper,
      writable: Maby.A2L.Signal.writable?(s),
      description: s.description,
      float: s.type in [:f32, :f64] or s.factor != 1.0 or s.offset != 0.0
    }
  end

  defp title(%{"title" => t}) when is_binary(t) and t != "", do: t
  defp title(%{"type" => "plot", "signals" => s}), do: Enum.join(s, ", ")
  defp title(%{"type" => "table", "signals" => s}), do: "Tabelle · #{length(s)} Signale"
  defp title(%{"signals" => [n | _]}), do: n
  defp title(_), do: "–"

  defp hook_id(kind, w), do: "#{kind}-#{w["id"]}-#{:erlang.phash2({w["signals"], w["opts"]})}"

  defp path(id, nil), do: "/d/#{id}"
  defp path(id, tab), do: "/d/#{id}?tab=#{tab}"

  defp clamp(v, lo, hi), do: v |> max(lo) |> min(hi)

  defp type_labels,
    do: [
      {"value", "Zahl"},
      {"plot", "Zeitverlauf"},
      {"table", "Tabelle"},
      {"bar", "Balken"},
      {"param", "Parameter-Eingabe"}
    ]

  defp max_signals(type), do: Map.get(@max_signals, type, 1)

  defp format(v), do: MabyUiWeb.Format.number(v)
end
