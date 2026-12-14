defmodule Maby.Xcp.Transport do
  @moduledoc """
  Schnittstelle zum CAN-Bus. Ein Transport ist ein Prozess, der

    * mit `start_link(owner, opts)` gestartet wird und an `owner` empfangene Frames als
      `{:can_rx, id, data}` schickt (nur die konfigurierte Empfangs-ID, `opts[:rx_id]`),
    * mit `send_frame(pid, id, data)` Frames sendet.

  Implementierungen:
    * `Maby.Xcp.Transport.SocketCan` – SocketCAN über `:socket` (auf dem Pi, `vcan0`/`can0`)
    * `Maby.Xcp.Transport.Socketcand` – über TCP zu socketcand (Entwicklung auf dem Mac, Tests)
  """

  @callback start_link(owner :: pid(), opts :: keyword()) :: GenServer.on_start()
  @callback send_frame(pid(), non_neg_integer(), binary()) :: :ok | {:error, term()}
end
