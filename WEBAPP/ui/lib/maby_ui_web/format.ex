defmodule MabyUiWeb.Format do
  @moduledoc """
  Zahlen für die Anzeige. Simulink trägt für Parameter ohne Grenzen den ganzen Wertebereich
  des Datentyps in die A2L ein (double: ±1.7e308); `:erlang.float_to_binary/2` mit `decimals`
  kann so große Zahlen nicht darstellen und bricht ab – das hat die LiveView beendet.
  """

  # ab hier gilt eine Grenze als „keine Grenze“ (Wertebereich von double/float)
  @unbounded 1.0e37

  @doc "Messwert oder Parameterwert: höchstens 4 Nachkommastellen, sehr große/kleine Zahlen wissenschaftlich."
  def number(nil), do: "–"
  def number(v) when is_integer(v), do: Integer.to_string(v)

  def number(v) when is_float(v) do
    a = abs(v)

    cond do
      a == 0.0 -> "0.0"
      a >= 1.0e9 or a < 1.0e-4 -> :erlang.float_to_binary(v, [{:scientific, 3}])
      true -> :erlang.float_to_binary(v, [:compact, decimals: 4])
    end
  end

  def number(v), do: to_string(v)

  @doc "Grenze eines Bereichs; ±Wertebereich des Datentyps als ±∞."
  def bound(v) when is_number(v) and v <= -@unbounded, do: "−∞"
  def bound(v) when is_number(v) and v >= @unbounded, do: "∞"
  def bound(v), do: number(v)

  @doc "Bereich als Text, z. B. \"0.0 … 250.0\" oder \"−∞ … ∞\"."
  def range(lower, upper), do: "#{bound(lower)} … #{bound(upper)}"
end
