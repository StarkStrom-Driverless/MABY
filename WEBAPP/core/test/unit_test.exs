defmodule Maby.UnitTest do
  use ExUnit.Case, async: true

  alias Maby.Can.Frame
  alias Maby.Xcp.{Daq, Protocol}

  describe "CAN-Frame" do
    test "Layout von struct can_frame" do
      assert Frame.encode(0x7F0, <<0xFF, 0>>) ==
               <<0xF0, 0x07, 0, 0, 2, 0, 0, 0, 0xFF, 0, 0, 0, 0, 0, 0, 0>>

      assert {:ok, %{id: 0x7F0, data: <<0xFF, 0>>, extended: false}} =
               Frame.decode(Frame.encode(0x7F0, <<0xFF, 0>>))
    end

    test "native Adresse ohne Familienfeld (Spike S1)" do
      assert %{family: 29, addr: <<0, 0, 3, 0, 0, 0, _::binary-16>>} = Frame.sockaddr(3)
    end
  end

  describe "Protokoll" do
    test "Intel-Slaves bekommen Adressen in Little Endian" do
      assert Protocol.to_slave_order(Protocol.set_mta(0x7000_1000), :little) ==
               <<0xF6, 0, 0, 0, 0x00, 0x10, 0x00, 0x70>>

      assert Protocol.to_slave_order(Protocol.set_mta(0x7000_1000), :big) ==
               <<0xF6, 0, 0, 0, 0x70, 0x00, 0x10, 0x00>>
    end

    test "CONNECT-Antwort wie vom Slave im Spike" do
      assert {:ok, p} = Protocol.parse_connect(<<5, 0x80, 8, 8, 0, 1, 1>>)
      assert p.byte_order == :little and p.max_cto == 8 and p.max_dto == 8
      assert p.resources.daq and p.resources.cal_pag
    end

    test "DOWNLOAD: Länge kommt aus den Daten, Grenze ist MAX_CTO (Master zerlegt)" do
      assert <<0xF0, 7, 1, 2, 3, 4, 5, 6, 7>> = Protocol.download(<<1, 2, 3, 4, 5, 6, 7>>)
      assert_raise FunctionClauseError, fn -> Protocol.download(<<>>) end
    end
  end

  describe "DAQ-Planung" do
    defp sig(name, size), do: %{name: name, address: 0, size: size}

    test "Reihenfolge bleibt erhalten, Zeitstempel im ersten ODT" do
      sigs = [sig("a", 4), sig("b", 4), sig("c", 1), sig("d", 2), sig("e", 4)]
      assert {:ok, plan} = Daq.plan(sigs, timestamp_size: 4)
      # ODT0: 7 - 4 (Zeitstempel) = 3 Byte frei → a passt nicht
      assert Enum.map(plan.odts, fn odt -> Enum.map(odt, & &1.name) end) == [
               [],
               ["a"],
               ["b", "c", "d"],
               ["e"]
             ]

      assert plan.odts |> List.flatten() |> Enum.map(& &1.name) == ~w(a b c d e)
    end

    test "Zusammensetzen einer Abtastung aus mehreren Frames" do
      sigs = [
        %{name: "x", address: 0, size: 2},
        %{name: "y", address: 0, size: 4},
        %{name: "z", address: 0, size: 4}
      ]

      {:ok, plan} = Daq.plan(sigs, timestamp_size: 4)
      dec = Daq.decoder(plan, 10, :little, 1000)
      assert {:more, dec} = Daq.feed(dec, <<10, 1000::little-32, 7::little-16>>)
      assert {:more, dec} = Daq.feed(dec, <<11, 1.5::little-float-32>>)
      assert {:sample, 1_000_000, values, _} = Daq.feed(dec, <<12, 42::little-32>>)

      assert Enum.map(values, fn {s, raw} -> {s.name, raw} end) == [
               {"x", <<7, 0>>},
               {"y", <<1.5::little-float-32>>},
               {"z", <<42::little-32>>}
             ]
    end

    test "verlorener Frame verwirft die Abtastung" do
      {:ok, plan} = Daq.plan([sig("a", 4), sig("b", 4)], timestamp_size: 4)
      dec = Daq.decoder(plan, 0, :little, 1000)
      {:more, dec} = Daq.feed(dec, <<0, 1::little-32>>)
      # ODT 1 fehlt
      assert {:more, %{dropped: 1, pending: nil}} = Daq.feed(dec, <<2, 0::32>>)
    end

    test "Werte kodieren und dekodieren" do
      for {v, t} <- [{1.25, :f32}, {-3, :i16}, {200, :u8}, {123_456, :u32}] do
        assert Daq.decode_value(Daq.encode_value(v, t, :little), t, :little) == v
      end
    end
  end

  describe "CAN FD" do
    alias Maby.Can.Frame

    test "Frame wird auf gültige FD-Länge mit Füllbyte aufgefüllt" do
      bin = Frame.encode_fd(0x7E0, <<1, 2, 3, 4, 5, 6, 7, 8, 9>>, pad: 0x55)
      assert byte_size(bin) == 72

      assert <<0x7E0::little-32, 12, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x55, 0x55, 0x55,
               rest::binary>> = bin

      assert rest == <<0::size(52 * 8)>>

      assert {:ok, %{id: 0x7E0, fd: true, data: <<1, 2, 3, 4, 5, 6, 7, 8, 9, 0x55, 0x55, 0x55>>}} =
               Frame.decode(bin)
    end

    test "gültige Längen" do
      assert Enum.map([0, 8, 9, 13, 21, 33, 49, 64], &Frame.fd_length/1) == [
               0,
               8,
               12,
               16,
               24,
               48,
               64,
               64
             ]
    end

    test "Antworten mit Füllbytes werden verstanden (TI-Slave, CONNECT)" do
      assert {:ok, %{max_cto: 64, max_dto: 64, byte_order: :little}} =
               Protocol.parse_connect(<<0x05, 0x80, 0x40, 0x40, 0x00, 0x01, 0x01>>)

      assert {:ok, %{max_cto: 8}} = Protocol.parse_connect(<<0, 0, 8, 8, 0, 1, 1, 0x55, 0x55>>)
    end

    test "DAQ-Kopf von XCPlite: 4 Byte (ODT, Füllbyte, DAQ-Wort)" do
      # echte Antwort des TI-Slaves auf GET_DAQ_PROCESSOR_INFO (ohne 0xFF)
      {:ok, info} = Protocol.parse_daq_processor_info(<<0x11, 0, 0, 1, 0, 0, 0xC0>>, :little)

      assert %{id_field: :relative_word_aligned, header_size: 4, max_event: 1, prescaler: false} =
               info
    end

    test "Event ohne Zykluszeit (XCPlite model_step)" do
      assert {:ok, %{name_length: 10, cycle_ns: nil}} =
               Protocol.parse_event_info(<<0x84, 0xFF, 10, 0, 0, 0>>)

      assert {:ok, %{cycle_ns: 2_000_000}} = Protocol.parse_event_info(<<0x04, 0xFF, 9, 2, 6, 0>>)
    end

    test "Planung mit 64 Byte und 4-Byte-Kopf: 14 Signale im ersten, 15 in jedem weiteren ODT" do
      sigs = for i <- 1..30, do: %{name: "s#{i}", address: i * 4, size: 4}
      {:ok, plan} = Daq.plan(sigs, max_dto: 64, header_size: 4, timestamp_size: 4)
      assert Enum.map(plan.odts, &length/1) == [14, 15, 1]
    end

    test "Decoder: relativer Kopf, Füllbytes, Zeitstempel-Überlauf" do
      sigs = [%{name: "a", address: 0, size: 4}, %{name: "b", address: 4, size: 2}]
      {:ok, plan} = Daq.plan(sigs, max_dto: 64, header_size: 4, timestamp_size: 4)
      dec = Daq.decoder(plan, 0, :little, 1, :relative_word_aligned)

      frame = fn ts ->
        <<0, 0, 0::little-16, ts::little-32, 42::little-32, 7::little-16, 0x55, 0x55>>
      end

      assert {:sample, 4_294_967_000,
              [{%{name: "a"}, <<42::little-32>>}, {%{name: "b"}, <<7::little-16>>}],
              dec} =
               Daq.feed(dec, frame.(4_294_967_000))

      # Zähler läuft über: Zeit muss weiter steigen
      assert {:sample, t2, _, dec} = Daq.feed(dec, frame.(704))
      assert t2 == 4_294_967_296 + 704
      # Frames anderer DAQ-Listen werden ignoriert
      assert {:more, _} = Daq.feed(dec, <<0, 0, 1::little-16, 0::32, 0::32, 0::16>>)
    end

    test "Raster aus den Events des Slaves" do
      # XCPlite: ein Event ohne Zykluszeit, Raster aus der Konfiguration, kein Prescaler
      evs =
        Maby.Device.build_events(
          %{prescaler: false, events: [%{num: 0, name: "model_step", cycle_ns: nil}]},
          %{"model_step" => 2}
        )

      assert [%{label: "2ms", num: 0, rate: 500.0, prescaler: 1}] = evs

      # mit Prescaler kommen 10/100 ms dazu
      evs =
        Maby.Device.build_events(
          %{prescaler: true, events: [%{num: 0, name: "model_step", cycle_ns: 2_000_000}]},
          %{}
        )

      assert Enum.map(evs, &{&1.label, &1.prescaler}) == [{"2ms", 1}, {"10ms", 5}, {"100ms", 50}]

      # unbekannte Zykluszeit: Eventname als Label
      assert [%{label: "model_step", rate: nil}] =
               Maby.Device.build_events(
                 %{prescaler: false, events: [%{num: 0, name: "model_step", cycle_ns: nil}]},
                 %{}
               )
    end

    test "Buslast: CAN FD deutlich geringer als klassisch" do
      sigs = for i <- 1..100, do: %{name: "s#{i}", address: i * 4, size: 4}
      classic = Maby.Device.bus_load(sigs, 100, bitrate: 1_000_000)

      fd =
        Maby.Device.bus_load(sigs, 100,
          bitrate: 1_000_000,
          fd: true,
          data_bitrate: 2_000_000,
          header_size: 4
        )

      assert classic > 0.7
      assert fd > 0.15 and fd < 0.30
    end
  end

  describe "EPK" do
    test "lesbarer Text endet am Nullbyte" do
      assert Maby.Device.epk_text("V1.0" <> <<0, 0xFF>>) == "V1.0"
    end

    test "Speicherinhalt ohne Text wird als Hex angezeigt" do
      text = Maby.Device.epk_text(<<0x30, 0xF0, 0xFF, 0x4D>>)
      assert text == "0x30F0FF4D"
      assert String.valid?(text)
    end
  end
end
