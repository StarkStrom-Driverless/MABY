defmodule Firmware do
  @moduledoc """
  Nerves-Firmware für den Pi (CM4): dünne Hülle um `maby_ui`.

  Enthält nur Gerätespezifisches: vcan0 und socketcand (`Firmware.CanDev`),
  die CAN-UDP-Brücke zum Slave im Container (`Firmware.CanUdpBridge`) und die
  Konfiguration in `config/target.exs`.
  """
end
