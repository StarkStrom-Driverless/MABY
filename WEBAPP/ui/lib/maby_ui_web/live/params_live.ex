defmodule MabyUiWeb.ParamsLive do
  @moduledoc """
  Alle Parameter mit aktuellem Wert und Eingabe (F-PAR). Änderungen anderer Browser erscheinen
  sofort (F-UI-02); „Im Flash speichern“ übernimmt die Werte dauerhaft, sobald das Steuergerät das kann.
  """
  use Phoenix.LiveView

  alias MabyUiWeb.{Layouts, LiveStatus}

  @impl true
  def mount(_params, _session, socket) do
    params =
      (LiveStatus.safe(fn -> Maby.Device.signals() end) || [])
      |> Enum.filter(&(&1.kind == :characteristic))

    socket = assign(socket, params: params, values: %{}, query: "", error: nil)
    {:ok, if(connected?(socket), do: load(socket), else: socket)}
  end

  defp load(socket) do
    case LiveStatus.safe(fn -> Maby.Device.read_all_parameters() end) do
      {:ok, values} -> assign(socket, values: values, error: nil)
      {:error, msg} -> assign(socket, error: msg)
      nil -> assign(socket, error: "Steuergerät antwortet nicht")
    end
  end

  @impl true
  def render(assigns) do
    q = String.downcase(assigns.query)
    assigns = assign(assigns, can_write: assigns.status.write_allowed and MabyUiWeb.WriteAccess.allowed?(assigns.writer_until))
    assigns = assign(assigns, shown: Enum.filter(assigns.params, &(q == "" or String.contains?(String.downcase(&1.name), q))))

    ~H"""
    <Layouts.app flash={@flash} status={@status} measurement={@measurement} version={@version} page={:params} writer_until={@writer_until}>
      <div class="panel">
        <div class="row">
          <form id="params-filter" phx-change="filter" class="grow">
            <input name="query" value={@query} placeholder="Parameter suchen …" autocomplete="off" phx-debounce="150" class="grow" />
          </form>
          <button phx-click="reload">Neu lesen</button>
          <button phx-click="flash" disabled={not @can_write} data-confirm="Alle Parameter dauerhaft im Flash speichern?">
            Im Flash speichern
          </button>
        </div>
        <p :if={@error} class="form-error">{@error}</p>
        <div class="table-wrap">
          <table class="table">
            <thead><tr><th>Name</th><th>Wert</th><th>Einheit</th><th>Bereich</th><th>Neuer Wert</th></tr></thead>
            <tbody>
              <tr :for={p <- @shown} id={"par-" <> p.name}>
                <td class="mono" title={p.description}>{p.name}</td>
                <td class="num">{format(@values[p.name])}</td>
                <td>{p.unit}</td>
                <td class="mono">{MabyUiWeb.Format.range(p.lower, p.upper)}</td>
                <td>
                  <form phx-submit="write" class="inline">
                    <input type="hidden" name="name" value={p.name} />
                    <input name="value" type="number" step="any" min={p.lower} max={p.upper} disabled={not @can_write or not Maby.A2L.Signal.writable?(p)} aria-label={"Neuer Wert für #{p.name}"} />
                    <button disabled={not @can_write or not Maby.A2L.Signal.writable?(p)}>Schreiben</button>
                  </form>
                </td>
              </tr>
            </tbody>
          </table>
        </div>
      </div>
    </Layouts.app>
    """
  end

  @impl true
  def handle_event("filter", %{"query" => q}, socket), do: {:noreply, assign(socket, query: q)}
  def handle_event("reload", _, socket), do: {:noreply, load(socket)}

  def handle_event("write", %{"name" => name, "value" => value}, socket) do
    with :ok <- check_writer(socket),
         {v, ""} <- Float.parse(String.trim(value)),
         {:ok, back} <- Maby.Device.write(name, v) do
      MabyUi.Bridge.push(%{type: "param", name: name, value: back, by: socket.assigns.user})
      {:noreply, assign(socket, values: Map.put(socket.assigns.values, name, back))}
    else
      {:error, msg} -> {:noreply, put_flash(socket, :error, msg)}
      _ -> {:noreply, put_flash(socket, :error, "#{name}: „#{value}“ ist keine Zahl")}
    end
  catch
    :exit, _ -> {:noreply, put_flash(socket, :error, "Steuergerät antwortet nicht")}
  end

  def handle_event("flash", _, socket) do
    case check_writer(socket) == :ok && LiveStatus.safe(fn -> Maby.Device.save_to_flash() end) do
      false ->
        {:noreply, put_flash(socket, :error, "Schreiben gesperrt: oben rechts mit Passwort freischalten")}

      :ok ->
        MabyUi.Bridge.push(%{type: "info", message: "Parameter im Flash gespeichert (#{socket.assigns.user})"})
        {:noreply, socket}

      {:error, msg} ->
        {:noreply, put_flash(socket, :error, msg)}

      _ ->
        {:noreply, put_flash(socket, :error, "Steuergerät antwortet nicht")}
    end
  end

  @impl true
  def handle_info({:maby_push, %{type: "param", name: n, value: v}}, socket),
    do: {:noreply, assign(socket, values: Map.put(socket.assigns.values, n, v))}

  def handle_info({:maby_push, %{type: "a2l"}}, socket) do
    params = (LiveStatus.safe(fn -> Maby.Device.signals() end) || []) |> Enum.filter(&(&1.kind == :characteristic))
    {:noreply, socket |> assign(params: params) |> load()}
  end

  def handle_info(_msg, socket), do: {:noreply, socket}

  defp check_writer(socket) do
    if MabyUiWeb.WriteAccess.allowed?(socket.assigns.writer_until),
      do: :ok,
      else: {:error, "Schreiben gesperrt: oben rechts mit Passwort freischalten"}
  end

  defp format(v), do: MabyUiWeb.Format.number(v)
end
