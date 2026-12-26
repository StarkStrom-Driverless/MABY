defmodule MabyUiWeb.SignalsLive do
  @moduledoc """
  Die A2L-Datei (Stand, EPK, Hochladen einer neuen) und alle Messgrößen und Parameter daraus,
  mit Suche (Nachschlagen von Namen, Einheiten, Grenzen).
  """
  use Phoenix.LiveView
  import MabyUiWeb.Icons, only: [icon: 1]

  alias MabyUi.A2lUpload
  alias MabyUiWeb.{Layouts, LiveStatus, WriteAccess}

  @impl true
  def mount(_params, _session, socket) do
    {:ok,
     socket
     |> assign(query: "", kind: "all", upload_error: nil)
     |> load_a2l()
     |> allow_upload(:a2l, accept: :any, max_entries: 1, max_file_size: A2lUpload.max_bytes())}
  end

  defp load_a2l(socket) do
    assign(socket,
      all: LiveStatus.safe(fn -> Maby.Device.signals() end) || [],
      a2l: LiveStatus.safe(fn -> Maby.Device.a2l_info() end),
      upload_target: A2lUpload.target()
    )
  end

  @impl true
  def render(assigns) do
    q = String.downcase(assigns.query)

    shown =
      Enum.filter(assigns.all, fn s ->
        (assigns.kind == "all" or to_string(s.kind) == assigns.kind) and
          (q == "" or String.contains?(String.downcase(s.name), q) or
             String.contains?(String.downcase(s.description || ""), q))
      end)

    assigns = assign(assigns, shown: shown, writer: WriteAccess.allowed?(assigns.writer_until))

    ~H"""
    <Layouts.app flash={@flash} status={@status} measurement={@measurement} version={@version} page={:signals} writer_until={@writer_until}>
      <section :if={@a2l} class="panel a2l-panel">
        <h2>A2L-Datei</h2>
        <dl class="facts">
          <dt>Quelle</dt>
          <dd>
            {if @a2l.override, do: "hochgeladen", else: "mitgeliefert"}
            <span class="mono muted">{@a2l.path}</span>
          </dd>
          <dt>Modul</dt>
          <dd class="mono">{@a2l.module}</dd>
          <dt>EPK</dt>
          <dd>
            <span class="mono">{@a2l.epk || "–"}</span>
            <span :if={@status.connected} class={["tag-state", if(@status.epk_ok, do: "ok", else: "bad")]}>
              {if @status.epk_ok, do: "passt zum Steuergerät", else: "Steuergerät hat #{@status.epk_ecu || "–"}"}
            </span>
          </dd>
          <dt>Inhalt</dt>
          <dd>{@a2l.signals} Signale · {size(@a2l.size)} · Stand {time(@a2l.mtime)}</dd>
        </dl>
        <div class="row">
          <a class="button" href="/a2l/download" download="maby.a2l"><.icon name="arrow-down" /> Herunterladen</a>
          <button
            :if={@a2l.override and @writer}
            type="button"
            phx-click="reset_a2l"
            data-confirm="Hochgeladene A2L entfernen und wieder die mitgelieferte verwenden?"
          >
            Mitgelieferte verwenden
          </button>
        </div>

        <form :if={@upload_target} id="a2l-upload" phx-change="validate_a2l" phx-submit="upload_a2l" class="upload">
          <p class="muted">
            Neue A2L zum geflashten Software-Stand hochladen (z. B. aus <span class="mono">model_build</span> mit der AM263P4-ELF).
            Sie wird geprüft und sofort geladen, alle Browser lesen ihre Signale neu.
          </p>
          <div class="row">
            <.live_file_input upload={@uploads.a2l} disabled={not @writer} />
            <button class="primary" disabled={not @writer or @uploads.a2l.entries == []}>
              <.icon name="arrow-up" /> Hochladen und laden
            </button>
          </div>
          <p :if={not @writer} class="muted"><.icon name="lock" /> Hochladen nur mit Schreibrecht (oben rechts freischalten).</p>
          <p :for={e <- @uploads.a2l.entries} class="muted">
            {e.client_name} · {size(e.client_size)} {if e.progress > 0, do: "· #{e.progress} %"}
          </p>
          <p :for={err <- upload_errors(@uploads.a2l)} class="form-error">{upload_error_text(err)}</p>
          <p :if={@upload_error} class="form-error">{@upload_error}</p>
        </form>
      </section>

      <div class="panel">
        <form id="signals-filter" phx-change="filter" class="row">
          <input name="query" value={@query} placeholder="Name oder Beschreibung suchen …" autocomplete="off" phx-debounce="150" class="grow" />
          <select name="kind">
            <option value="all" selected={@kind == "all"}>alle</option>
            <option value="measurement" selected={@kind == "measurement"}>Messgrößen</option>
            <option value="characteristic" selected={@kind == "characteristic"}>Parameter</option>
          </select>
        </form>
        <p class="muted">{length(@shown)} von {length(@all)} Signalen</p>
        <div class="table-wrap">
          <table class="table">
            <thead>
              <tr><th>Name</th><th>Art</th><th>Einheit</th><th>Typ</th><th>Bereich</th><th>Adresse</th><th>Beschreibung</th></tr>
            </thead>
            <tbody>
              <tr :for={s <- @shown} id={"sig-" <> s.name}>
                <td class="mono">{s.name}</td>
                <td>{if s.kind == :characteristic, do: "Parameter", else: "Messgröße"}</td>
                <td>{s.unit}</td>
                <td class="mono">{s.datatype}</td>
                <td class="mono">{MabyUiWeb.Format.range(s.lower, s.upper)}</td>
                <td class="mono">{"0x" <> String.pad_leading(Integer.to_string(s.address, 16), 8, "0")}</td>
                <td class="muted">{s.description}</td>
              </tr>
            </tbody>
          </table>
        </div>
      </div>
    </Layouts.app>
    """
  end

  @impl true
  def handle_event("validate_a2l", _params, socket), do: {:noreply, assign(socket, upload_error: nil)}

  def handle_event("upload_a2l", _params, socket) do
    if WriteAccess.allowed?(socket.assigns.writer_until) do
      results =
        consume_uploaded_entries(socket, :a2l, fn %{path: tmp}, entry ->
          {:ok, A2lUpload.install(File.read!(tmp), entry.client_name, socket.assigns.user)}
        end)

      case results do
        [{:ok, _info}] -> {:noreply, socket |> assign(upload_error: nil) |> load_a2l() |> put_flash(:info, "Neue A2L geladen.")}
        [{:error, msg}] -> {:noreply, assign(socket, upload_error: msg)}
        [] -> {:noreply, assign(socket, upload_error: "Keine Datei gewählt")}
      end
    else
      {:noreply, assign(socket, upload_error: "Schreiben gesperrt: oben rechts mit Passwort freischalten")}
    end
  end

  def handle_event("reset_a2l", _, socket) do
    with true <- WriteAccess.allowed?(socket.assigns.writer_until) || {:error, "Schreiben gesperrt"},
         {:ok, _} <- A2lUpload.reset(socket.assigns.user) do
      {:noreply, socket |> load_a2l() |> put_flash(:info, "Wieder die mitgelieferte A2L.")}
    else
      {:error, msg} -> {:noreply, put_flash(socket, :error, msg)}
    end
  end

  def handle_event("filter", p, socket),
    do: {:noreply, assign(socket, query: p["query"] || "", kind: p["kind"] || "all")}

  @impl true
  def handle_info({:maby_push, %{type: "a2l"}}, socket), do: {:noreply, load_a2l(socket)}
  def handle_info(_msg, socket), do: {:noreply, socket}

  defp size(nil), do: "–"
  defp size(b) when b >= 1_000_000, do: "#{Float.round(b / 1_000_000, 1)} MB"
  defp size(b), do: "#{max(1, div(b, 1000))} kB"

  defp time(nil), do: "–"
  defp time(unix), do: unix |> DateTime.from_unix!() |> Calendar.strftime("%d.%m.%Y %H:%M UTC")

  defp upload_error_text(:too_large), do: "Datei zu groß (höchstens 50 MB)"
  defp upload_error_text(:too_many_files), do: "Nur eine Datei"
  defp upload_error_text(e), do: "Hochladen fehlgeschlagen: #{inspect(e)}"
end
