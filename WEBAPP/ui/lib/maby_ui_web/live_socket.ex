defmodule MabyUiWeb.LiveSocket do
  @moduledoc "WebSocket zum Browser: schickt Status, Messwerte und Parameteränderungen als JSON."
  @behaviour WebSock

  @impl true
  def init(state) do
    Phoenix.PubSub.subscribe(MabyUi.PubSub, MabyUi.Bridge.topic())

    hello = %{
      type: "status",
      status: Maby.Device.status(),
      server_time: System.system_time(:millisecond) / 1000
    }

    # Verlauf der laufenden Messung gleich mitschicken (füllt Lücken nach einer Wiederverbindung)
    history = if h = MabyUi.Bridge.history(), do: [{:text, Jason.encode!(h)}], else: []
    {:push, [{:text, Jason.encode!(hello)} | history], state}
  catch
    :exit, _ -> {:ok, state}
  end

  @impl true
  def handle_in(_message, state), do: {:ok, state}

  @impl true
  def handle_info({:maby_push, msg}, state), do: {:push, {:text, Jason.encode!(msg)}, state}
  def handle_info(_msg, state), do: {:ok, state}

  @impl true
  def terminate(_reason, _state), do: :ok
end
