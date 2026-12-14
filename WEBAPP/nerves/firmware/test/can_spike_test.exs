defmodule Firmware.CanSpikeTest do
  use ExUnit.Case, async: true
  alias Firmware.CanSpike

  test "Frame hat 16 Byte und das Layout von struct can_frame" do
    frame = CanSpike.encode_frame(0x7F0, <<0xFF, 0x00>>)
    assert byte_size(frame) == 16
    assert <<0xF0, 0x07, 0, 0, 2, 0, 0, 0, 0xFF, 0x00, 0, 0, 0, 0, 0, 0>> == frame
  end

  test "encode/decode ist umkehrbar" do
    for len <- 0..8 do
      data = :binary.copy(<<0xAB>>, len)
      assert {:ok, %{id: 0x7F1, extended: false, data: ^data}} =
               0x7F1 |> CanSpike.encode_frame(data) |> CanSpike.decode_frame()
    end
  end

  test "Extended-ID wird erkannt" do
    frame = CanSpike.encode_frame(0x8000_0000 + 0x18FF_1234, <<1>>)
    assert {:ok, %{id: 0x18FF_1234, extended: true}} = CanSpike.decode_frame(frame)
  end

  test "native Adresse: Familie separat, addr = Füllbytes + ifindex + Union (22 Byte)" do
    # struct sockaddr_can: can_family(2) | Füllung(2) | can_ifindex(4) | can_addr(16) = 24 Byte
    # :socket setzt can_family selbst, addr ist alles danach (Regression aus Spike S1: :enodev/:enxio)
    assert %{family: 29, addr: <<0, 0, 3, 0, 0, 0, _::binary-16>> = addr} = CanSpike.sockaddr(3)
    assert byte_size(addr) == 22
  end

  test "zu lange Daten werden abgelehnt" do
    assert_raise FunctionClauseError, fn -> CanSpike.encode_frame(1, :binary.copy(<<0>>, 9)) end
  end
end
