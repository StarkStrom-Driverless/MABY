defmodule MabyUiWeb.Layouts do
  @moduledoc "Seitengerüst: HTML-Kopf (root) und Kopfzeile mit Navigation und Statusleiste (app)."
  use Phoenix.Component
  alias Phoenix.LiveView.JS
  alias MabyUiWeb.WriteAccess
  import MabyUiWeb.Icons, only: [icon: 1]

  attr :inner_content, :any, required: true

  def root(assigns) do
    ~H"""
    <!DOCTYPE html>
    <html lang="de">
      <head>
        <meta charset="utf-8" />
        <meta name="viewport" content="width=device-width, initial-scale=1" />
        <meta name="csrf-token" content={Phoenix.Controller.get_csrf_token()} />
        <title>MABY · Messen &amp; Kalibrieren</title>
        <script>
          // Hell/Dunkel vor dem ersten Zeichnen setzen (gespeichert pro Browser, siehe live.js)
          document.documentElement.dataset.theme = localStorage.getItem("maby-theme") || "auto";
        </script>
        <link rel="icon" href="data:," />
        <link rel="stylesheet" href="/static/uPlot.min.css" />
        <link rel="stylesheet" href="/static/live.css" />
        <script defer src="/assets/phoenix/phoenix.min.js">
        </script>
        <script defer src="/assets/live_view/phoenix_live_view.min.js">
        </script>
        <script defer src="/static/uPlot.iife.min.js">
        </script>
        <script defer src="/static/live.js">
        </script>
      </head>
      <body>
        {@inner_content}
        <div id="toasts"></div>
      </body>
    </html>
    """
  end

  attr :flash, :map, default: %{}
  attr :status, :map, required: true
  attr :measurement, :map, required: true
  attr :version, :string, required: true
  attr :page, :atom, default: nil
  attr :writer_until, :integer, default: nil
  slot :inner_block, required: true

  def app(assigns) do
    ~H"""
    <header class="top">
      <div class="brand">
        <span class="logo">MABY</span>
        <span class="title">Messen &amp; Kalibrieren</span>
        <span class="version" title="Version der WebApp">{@version}</span>
      </div>
      <nav class="nav">
        <.link navigate="/" class={@page == :dashboard && "active"}>Dashboards</.link>
        <.link navigate="/signals" class={@page == :signals && "active"}>Signale &amp; A2L</.link>
        <.link navigate="/params" class={@page == :params && "active"}>Parameter</.link>
        <a href="/classic" title="Bisherige Oberfläche">Klassisch</a>
      </nav>
      <.status_bar status={@status} measurement={@measurement} />
      <div class="header-tools">
        <.write_access writer_until={@writer_until} />
        <button
          type="button"
          id="theme-toggle"
          class="pill"
          title="Darstellung: automatisch / hell / dunkel (klicken zum Wechseln)"
        >
          <span data-t="auto"><.icon name="circle-half-stroke" /> Auto</span>
          <span data-t="light"><.icon name="sun" /> Hell</span>
          <span data-t="dark"><.icon name="moon" /> Dunkel</span>
        </button>
      </div>
    </header>
    <.flash_messages flash={@flash} />
    <main class="page">
      {render_slot(@inner_block)}
    </main>
    """
  end

  attr :writer_until, :integer, default: nil

  # Schreibschutz: gesperrt = nur ansehen; Freischalten per Passwort (Formular an den Controller).
  # Das CSRF-Token setzt live.js beim Absenden aus dem Meta-Tag der Seite: Das Token aus dem
  # LiveView-Prozess passt nicht zur Sitzung des Browsers.
  def write_access(assigns) do
    assigns = assign(assigns, :allowed, WriteAccess.allowed?(assigns.writer_until))

    ~H"""
    <form :if={@allowed} action="/write/lock" method="post" class="inline csrf-form">
      <input type="hidden" name="_csrf_token" value="" />
      <button class="pill write-on" title="Parameter schreiben ist freigeschaltet – klicken zum Sperren">
        <.icon name="lock-open" /> Schreiben aktiv
        <span class="pill-note">{WriteAccess.minutes_left(@writer_until)} min</span>
      </button>
    </form>
    <button
      :if={not @allowed}
      type="button"
      class="pill write-off"
      title="Nur ansehen – zum Schreiben von Parametern freischalten"
      phx-click={JS.toggle(to: "#unlock-dialog") |> JS.focus(to: "#unlock-password")}
    >
      <.icon name="lock" /> Nur ansehen
    </button>
    <div id="unlock-dialog" class="unlock" style="display: none" phx-click-away={JS.hide(to: "#unlock-dialog")}>
      <p class="unlock-title"><.icon name="key" /> Schreiben freischalten</p>
      <p class="muted">Parameter live ändern – nur für eingewiesene Personen.</p>
      <form action="/write/unlock" method="post" class="csrf-form">
        <input type="hidden" name="_csrf_token" value="" />
        <input
          id="unlock-password"
          type="password"
          name="password"
          placeholder="Passwort"
          autocomplete="current-password"
          aria-label="Passwort zum Schreiben"
        />
        <div class="row end">
          <button type="button" phx-click={JS.hide(to: "#unlock-dialog")}>Abbrechen</button>
          <button class="primary"><.icon name="lock-open" /> Freischalten</button>
        </div>
      </form>
    </div>
    """
  end

  attr :status, :map, required: true
  attr :measurement, :map, required: true

  def status_bar(assigns) do
    ~H"""
    <div class="chips">
      <span class="chip chip-ws" title="Verbindung Browser ↔ Pi">Browser</span>
      <span
        class={["chip", if(@status.connected, do: "ok", else: "bad")]}
        title={@status.last_error || "Verbindung Pi ↔ Steuergerät (XCP)"}
      >
        {if @status.connected, do: "Steuergerät verbunden", else: "Steuergerät getrennt"}
      </span>
      <span
        :if={@status.connected}
        class={["chip", if(@status.epk_ok, do: "ok", else: "bad")]}
        title={"A2L passt zur Firmware?\nSteuergerät: #{@status.epk_ecu || "–"}\nA2L: #{@status.epk_a2l || "–"}"}
      >
        {if @status.epk_ok, do: "EPK ok", else: "EPK passt nicht"}
      </span>
      <span class={["chip", measurement_class(@measurement)]} title={measurement_title(@measurement)}>
        {measurement_text(@measurement)}
      </span>
      <span
        :if={@status.daq_running}
        class={["chip", quality_class(@status)]}
        title={"Abtastrate · längste Empfangspause der letzten Sekunde. Seit Messstart:\n" <>
          "Lücken: #{@status.lost_samples} Abtastungen fehlen in der Zeit des Slaves (Slave hat nicht gesendet, z. B. Emulation ohne Echtzeit)\n" <>
          "Unvollständig: #{Map.get(@status, :incomplete_samples, 0)} Abtastungen mit unterwegs verlorenen CAN-Frames (Transport)"}
      >
        {@status.sample_rate_hz} Hz · Pause {@status.max_gap_ms} ms
      </span>
    </div>
    """
  end

  defp measurement_class(%{error: e}) when is_binary(e), do: "warn"
  defp measurement_class(%{running: true}), do: "ok"
  defp measurement_class(_), do: "info"

  defp measurement_text(%{running: true} = m),
    do: "Messung: #{length(m.signals)} Signale · #{m.event} · Bus #{round(m.load * 100)} %"

  defp measurement_text(%{error: e}) when is_binary(e), do: "Messung gestört"
  defp measurement_text(_), do: "Keine Messung"

  defp measurement_title(m) do
    base =
      "Gemeinsame Messung aller Browser (#{m.subscribers} mit Signalen)" <>
        if(m.signals != [], do: "\n" <> Enum.join(m.signals, ", "), else: "")

    if m.error, do: base <> "\nFehler: " <> m.error, else: base
  end

  # Gelb nur bei Störungen der Übertragung zum Pi. Lücken in der Zeit des Slaves (z. B. die
  # Linux-Emulation in Docker ohne Echtzeit) stehen nur im Tooltip.
  defp quality_class(st) do
    if Map.get(st, :incomplete_samples, 0) > 0 or st.max_gap_ms > 100 or st.reconnects > 0,
      do: "warn",
      else: "ok"
  end

  attr :flash, :map, required: true

  def flash_messages(assigns) do
    ~H"""
    <div class="flashes">
      <p
        :for={{kind, msg} <- @flash}
        class={["flash", kind]}
        phx-click="lv:clear-flash"
        phx-value-key={kind}
        title="Klicken zum Schließen"
      >
        {msg}
      </p>
    </div>
    """
  end
end
