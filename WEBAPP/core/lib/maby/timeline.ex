defmodule Maby.Timeline do
  @moduledoc """
  Fortlaufende Zeitachse für Messwerte, auch über Neustarts der Messung hinweg.

  Der Zeitstempel des Slaves ist kurz (XCPlite unter Linux: 32 Bit in ns, läuft alle 4,3 s
  über). `Maby.Xcp.Daq` rechnet Überläufe nur innerhalb einer Messung heraus; jeder Neustart
  (z. B. ein weiterer Browser nimmt Signale dazu) beginnt wieder bei einem Wert zwischen 0 und
  4,3 s, ebenso ein Neustart des Slaves. Die Browser verwerfen Zeiten, die rückwärts laufen –
  ohne diese Korrektur blieben die Widgets nach einer Umkonfiguration stehen.

  Springt die Zeit um mehr als 0,5 s zurück, wird ab da ein Versatz addiert, sodass sie dort weitergeht, wo sie
  aufgehört hat – plus die tatsächlich vergangene Zeit (Pausen bleiben im Plot sichtbar).
  """

  defstruct offset: 0.0, last: nil, last_wall: nil

  def new, do: %__MODULE__{}

  @doc "Slave-Zeit (s) → fortlaufende Zeit (s). `wall_s`: monotone Uhr des Pi in s."
  def advance(%__MODULE__{} = tl, t_raw, wall_s) do
    t = t_raw + tl.offset

    # kleine Rücksprünge (verspätete Abtastung) unverändert lassen, erst ab 0,5 s neu ansetzen
    if tl.last != nil and t < tl.last - 0.5 do
      elapsed = max(wall_s - tl.last_wall, 1.0e-6)
      offset = tl.last + elapsed - t_raw
      {t_raw + offset, %{tl | offset: offset, last: t_raw + offset, last_wall: wall_s}}
    else
      {t, %{tl | last: max(t, tl.last || t), last_wall: wall_s}}
    end
  end
end
