defmodule Firmware do
  @moduledoc """
  Nerves-Firmware für den Pi (CM4): dünne Hülle um `maby_ui`.

  Enthält nur Gerätespezifisches: den echten CAN-FD-Bus der MABY-Platine
  (`Firmware.CanLink`, can0), für den Entwicklungsaufbau vcan0 und socketcand
  (`Firmware.CanDev`) samt CAN-UDP-Brücke zum Slave im Container (`Firmware.CanUdpBridge`),
  und die Konfiguration in `config/target.exs` (Platine über `MABY_BOARD`).
  """
end
