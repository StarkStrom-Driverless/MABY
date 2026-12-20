defmodule MabyUiWeb.SignalsLive do
  @moduledoc "Alle Messgrößen und Parameter aus der A2L, mit Suche (Nachschlagen von Namen, Einheiten, Grenzen)."
  use Phoenix.LiveView

  alias MabyUiWeb.{Layouts, LiveStatus}

  @impl true
  def mount(_params, _session, socket) do
    signals = LiveStatus.safe(fn -> Maby.Device.signals() end) || []
    {:ok, assign(socket, all: signals, query: "", kind: "all")}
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

    assigns = assign(assigns, shown: shown)

    ~H"""
    <Layouts.app flash={@flash} status={@status} measurement={@measurement} version={@version} page={:signals} writer_until={@writer_until}>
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
  def handle_event("filter", p, socket),
    do: {:noreply, assign(socket, query: p["query"] || "", kind: p["kind"] || "all")}

  @impl true
  def handle_info(_msg, socket), do: {:noreply, socket}
end
