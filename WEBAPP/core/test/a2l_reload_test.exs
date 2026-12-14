defmodule Maby.A2lReloadTest do
  @moduledoc "A2L-Ersatzdatei (z. B. /data/maby.a2l auf dem Pi) wird ohne Neustart übernommen."
  use ExUnit.Case, async: true

  setup do
    dir = Path.join(System.tmp_dir!(), "maby_a2l_#{System.unique_integer([:positive])}")
    File.mkdir_p!(dir)
    on_exit(fn -> File.rm_rf(dir) end)
    base = Path.join(dir, "base.a2l")
    File.write!(base, a2l("BASE-EPK"))
    %{dir: dir, base: base}
  end

  test "Ersatzdatei taucht auf und ändert sich – Gerät lädt sie vor dem nächsten Verbindungsversuch",
       %{dir: dir, base: base} do
    override = Path.join(dir, "maby.a2l")
    # Transport ohne Gegenstelle: das Gerät versucht sekündlich zu verbinden
    dev =
      start_supervised!(
        {Maby.Device,
         a2l: base,
         a2l_override: override,
         name: :reload,
         timeout: 50,
         transport: {Maby.Xcp.Transport.Socketcand, host: "127.0.0.1", port: 1, channel: "vcan0"}}
      )

    assert Maby.Device.status(dev).epk_a2l == "BASE-EPK"

    File.write!(override, a2l("TI-EPK-1"))
    assert eventually(fn -> Maby.Device.status(dev).epk_a2l == "TI-EPK-1" end)

    File.write!(override, a2l("TI-EPK-2-laenger"))
    assert eventually(fn -> Maby.Device.status(dev).epk_a2l == "TI-EPK-2-laenger" end)

    # kaputte Datei: alte Beschreibung bleibt aktiv
    File.write!(override, "/begin PROJECT kaputt")
    Process.sleep(1500)
    assert Maby.Device.status(dev).epk_a2l == "TI-EPK-2-laenger"
  end

  defp a2l(epk) do
    """
    ASAP2_VERSION 1 71
    /begin PROJECT P ""
      /begin MODULE M ""
        /begin MOD_PAR ""
          EPK "#{epk}"
          ADDR_EPK 0x1000
        /end MOD_PAR
      /end MODULE
    /end PROJECT
    """
  end

  defp eventually(fun, tries \\ 40) do
    cond do
      fun.() -> true
      tries == 0 -> false
      true -> Process.sleep(100) && eventually(fun, tries - 1)
    end
  end
end
