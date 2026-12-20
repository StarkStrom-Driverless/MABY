defmodule Maby.TimelineTest do
  use ExUnit.Case, async: true
  alias Maby.{Timeline, Xcp.Daq}

  test "Zeit läuft über einen Neustart der Messung weiter (Slave-Zeit springt zurück)" do
    tl = Timeline.new()
    {t1, tl} = Timeline.advance(tl, 3.9, 100.0)
    {t2, tl} = Timeline.advance(tl, 3.95, 100.05)
    # Neustart: Slave-Zeit wieder bei 0,2 s, auf dem Pi sind 0,3 s vergangen
    {t3, tl} = Timeline.advance(tl, 0.2, 100.35)
    {t4, _} = Timeline.advance(tl, 0.25, 100.40)

    assert t1 == 3.9 and t2 == 3.95
    assert_in_delta t3, 4.25, 1.0e-9
    assert_in_delta t4, 4.30, 1.0e-9
  end

  test "kleiner Rücksprung (verspätete Abtastung) verschiebt die Zeitachse nicht" do
    tl = Timeline.new()
    {_, tl} = Timeline.advance(tl, 10.0, 1.0)
    {t, tl} = Timeline.advance(tl, 9.998, 1.001)
    {t2, _} = Timeline.advance(tl, 10.002, 1.002)
    assert t == 9.998 and t2 == 10.002
  end

  test "Zeitstempel-Überlauf nur bei echtem Umlauf, nicht bei verspäteter Abtastung" do
    sig = %Maby.A2L.Signal{name: "a", address: 0, type: :u8, size: 1, datatype: "UBYTE"}
    {:ok, plan} = Daq.plan([sig], timestamp_size: 4)
    dec = Daq.decoder(plan, 0, :little, 1)
    frame = fn ts -> <<0, ts::little-32, 7>> end

    {:sample, t1, _, dec} = Daq.feed(dec, frame.(4_000_000_000))
    {:sample, t2, _, dec} = Daq.feed(dec, frame.(3_999_000_000))
    {:sample, t3, _, _} = Daq.feed(dec, frame.(5))

    assert t1 == 4_000_000_000
    assert t2 == 3_999_000_000
    assert t3 == 4_294_967_296 + 5
  end
end
