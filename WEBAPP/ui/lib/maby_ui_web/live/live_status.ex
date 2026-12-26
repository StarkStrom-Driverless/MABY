defmodule MabyUiWeb.LiveStatus do
  @moduledoc """
  Statusleiste für alle LiveViews (F-UI-03): Zustand des Steuergeräts (über `MabyUi.Bridge`),
  der gemeinsamen Messung (`Maby.Subscriptions`) und die Version der WebApp.

  Hängt sich mit `attach_hook/4` vor `handle_info/2` der jeweiligen LiveView und verarbeitet
  Status- und Infomeldungen selbst. Parameteränderungen zeigt es als Hinweis an und reicht sie
  weiter (`{:cont, …}`), damit Seiten mit Parametern ihre Werte nachziehen können.
  """
  import Phoenix.Component, only: [assign: 3]
  import Phoenix.LiveView

  @offline %{
    connected: false,
    epk_ok: false,
    epk_ecu: nil,
    epk_a2l: nil,
    write_allowed: false,
    daq_running: false,
    sample_rate_hz: 0.0,
    bus_load_pct: 0.0,
    lost_samples: 0,
    incomplete_samples: 0,
    max_gap_ms: 0,
    reconnects: 0,
    last_error: "Kein Steuergerät"
  }
  @no_measurement %{signals: [], event: nil, load: 0.0, subscribers: 0, running: false, error: nil}

  def offline_status, do: @offline

  def on_mount(:default, _params, _session, socket) do
    if connected?(socket) do
      Phoenix.PubSub.subscribe(MabyUi.PubSub, MabyUi.Bridge.topic())
      safe(fn -> Maby.Subscriptions.watch() end)
    end

    socket =
      socket
      |> assign(:status, safe(fn -> Maby.Device.status() end) || @offline)
      |> assign(:measurement, safe(fn -> Maby.Subscriptions.status() end) || @no_measurement)
      |> assign(:version, MabyUi.BuildInfo.version())
      |> attach_hook(:status, :handle_info, &handle_info/2)

    {:cont, socket}
  end

  defp handle_info({:maby_push, %{type: "status", status: st}}, socket),
    do: {:halt, assign(socket, :status, st)}

  defp handle_info({:maby, :measurement, st}, socket), do: {:halt, assign(socket, :measurement, st)}

  defp handle_info({:maby_push, %{type: "info", message: msg}}, socket),
    do: {:halt, push_event(socket, "toast", %{message: msg})}

  # neue A2L: Hinweis zeigen, die Seite liest ihre Signale selbst neu (handle_info der LiveView)
  defp handle_info({:maby_push, %{type: "a2l", message: msg}}, socket),
    do: {:cont, push_event(socket, "toast", %{message: msg})}

  defp handle_info({:maby_push, %{type: "param", name: n, value: v} = m}, socket) do
    by = if m[:by], do: " (#{m.by})", else: ""
    {:cont, push_event(socket, "toast", %{message: "#{n} = #{v}#{by}"})}
  end

  defp handle_info(_msg, socket), do: {:cont, socket}

  @doc false
  def safe(fun) do
    fun.()
  catch
    :exit, _ -> nil
  end
end
