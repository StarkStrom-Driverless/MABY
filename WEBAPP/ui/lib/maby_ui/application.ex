defmodule MabyUi.Application do
  @moduledoc false
  use Application

  @impl true
  def start(_type, _args) do
    children =
      [{Phoenix.PubSub, name: MabyUi.PubSub}] ++
        device_children() ++
        [MabyUi.Bridge, MabyUiWeb.Endpoint]

    Supervisor.start_link(children, strategy: :one_for_one, name: MabyUi.Supervisor)
  end

  @impl true
  def config_change(changed, _new, removed) do
    MabyUiWeb.Endpoint.config_change(changed, removed)
    :ok
  end

  @doc "Startoptionen für Maby.Device aus der Konfiguration (A2L-Pfad relativ zu priv/)."
  def device_opts do
    cfg = Application.get_env(:maby_ui, :device, [])
    a2l = Keyword.fetch!(cfg, :a2l)
    a2l = if Path.type(a2l) == :absolute, do: a2l, else: Application.app_dir(:maby_ui, Path.join("priv", a2l))
    cfg |> Keyword.drop([:start]) |> Keyword.put(:a2l, a2l)
  end

  defp device_children do
    # Maby.Subscriptions: mehrere Browser messen gleichzeitig (Vereinigung der Signale)
    if Application.get_env(:maby_ui, :device, [])[:start] != false,
      do: [{Maby.Device, device_opts()}, Maby.Subscriptions],
      else: []
  end
end
