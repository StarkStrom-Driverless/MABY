defmodule MabyUiWeb.FormatTest do
  use ExUnit.Case, async: true
  alias MabyUiWeb.Format

  test "Zahlen jeder Größe, auch ±1.7e308 (Grenzen von double aus Simulink)" do
    assert Format.number(nil) == "–"
    assert Format.number(42) == "42"
    assert Format.number(0.5) == "0.5"
    assert Format.number(-1.7e308) == "-1.700e+308"
    assert Format.number(3.4e38) == "3.400e+38"
    assert Format.number(1.0e-7) == "1.000e-07"
    assert Format.number(0.0) == "0.0"
  end

  test "Bereich: Wertebereich des Datentyps heißt unbegrenzt" do
    assert Format.range(-1.7e308, 1.7e308) == "−∞ … ∞"
    assert Format.range(-3.4e38, 3.4e38) == "−∞ … ∞"
    assert Format.range(0.0, 250.0) == "0.0 … 250.0"
    assert Format.range(0.0, 4_294_967_295.0) == "0.0 … 4.295e+09"
  end
end
