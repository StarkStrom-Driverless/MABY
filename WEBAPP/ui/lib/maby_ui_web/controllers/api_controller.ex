defmodule MabyUiWeb.ApiController do
  @moduledoc "REST-Schnittstelle der Oberfläche (dieselbe wie im Python-Prototyp)."
  use Phoenix.Controller, formats: [:json]

  alias Maby.Device

  # Schreiben nur nach Freischalten in der Oberfläche (gleiche Sitzung, siehe MabyUiWeb.WriteAccess)
  plug :require_write when action in [:set_param, :flash]

  defp require_write(conn, _) do
    if MabyUiWeb.WriteAccess.conn_allowed?(conn),
      do: conn,
      else: conn |> put_status(403) |> json(%{detail: "Schreiben gesperrt: in der Oberfläche freischalten"}) |> halt()
  end

  def token(conn, _), do: json(conn, %{token: Phoenix.Token.sign(MabyUiWeb.Endpoint, "ws", conn.assigns.user)})

  def status(conn, _), do: json(conn, Device.status())

  def version(conn, _), do: json(conn, MabyUi.BuildInfo.info())

  def signals(conn, _) do
    %{events: events, default: default} = Device.events()

    json(conn, %{
      module: "maby",
      events: events,
      default_event: default,
      signals: Enum.map(Device.signals(), &Maby.A2L.Signal.to_map/1)
    })
  end

  def params(conn, _), do: respond(conn, Device.read_all_parameters())

  def set_param(conn, %{"name" => name, "value" => value}) do
    case Device.write(name, value) do
      {:ok, v} ->
        MabyUi.Bridge.push(%{type: "param", name: name, value: v, by: conn.assigns.user})
        json(conn, %{name: name, value: v})

      err ->
        respond(conn, err)
    end
  end

  def flash(conn, _) do
    case Device.save_to_flash() do
      :ok ->
        MabyUi.Bridge.push(%{type: "info", message: "Parameter im Flash gespeichert (#{conn.assigns.user})"})
        json(conn, %{ok: true})

      err ->
        respond(conn, err)
    end
  end

  def start_daq(conn, params), do: respond(conn, Device.start_daq(params["signals"] || [], params["event"]))

  def stop_daq(conn, _) do
    :ok = Device.stop_daq()
    json(conn, Device.status())
  end

  defp respond(conn, {:ok, value}), do: json(conn, value)
  defp respond(conn, :ok), do: json(conn, %{ok: true})
  defp respond(conn, {:error, msg}), do: conn |> put_status(409) |> json(%{detail: to_string(msg)})
end
