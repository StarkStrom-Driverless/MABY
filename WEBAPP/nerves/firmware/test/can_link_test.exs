defmodule Firmware.CanLinkTest do
  use ExUnit.Case, async: true

  test "ip-Argumente für CAN FD mit 1/2 Mbit/s" do
    cfg = Firmware.CanLink.config(bus: "can0", bitrate: 1_000_000, dbitrate: 2_000_000, fd: true, restart_ms: 100)

    assert Firmware.CanLink.type_args(cfg) ==
             ~w(link set can0 type can bitrate 1000000 dbitrate 2000000 fd on restart-ms 100)
  end

  test "klassisches CAN ohne Datenphase" do
    cfg = Firmware.CanLink.config(fd: false, bitrate: 500_000)
    assert Firmware.CanLink.type_args(cfg) == ~w(link set can0 type can bitrate 500000 fd off restart-ms 100)
  end
end
