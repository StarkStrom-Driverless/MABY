defmodule Maby.Can.Frame do
  @moduledoc """
  CAN-Frames im Format von Linux SocketCAN (Little Endian) und die native Socket-Adresse
  `struct sockaddr_can` für `:socket`.

    * klassisch: `struct can_frame`, 16 Byte, max. 8 Datenbytes
    * CAN FD: `struct canfd_frame`, 72 Byte, max. 64 Datenbytes; nur die Längen
      0–8, 12, 16, 20, 24, 32, 48, 64 sind erlaubt – kürzere Nutzdaten werden mit einem
      Füllbyte aufgefüllt (XCP on CAN FD, TI-Slave: 0x55)
  """

  import Bitwise

  @pf_can 29
  @can_eff_flag 0x8000_0000
  @fd_lengths [12, 16, 20, 24, 32, 48, 64]

  @doc "CANFD_BRS: Datenphase mit höherer Bitrate (nur echtes CAN FD, bei vcan ohne Wirkung)."
  def brs_flag, do: 0x01

  @type t :: %{id: non_neg_integer(), extended: boolean(), data: binary(), fd: boolean()}

  @doc "Kodiert ID und Daten (max. 8 Byte) als 16-Byte-`can_frame`."
  @spec encode(non_neg_integer(), binary()) :: binary()
  def encode(id, data) when is_integer(id) and is_binary(data) and byte_size(data) <= 8 do
    len = byte_size(data)
    <<raw_id(id)::little-32, len, 0, 0, 0, data::binary, 0::size((8 - len) * 8)>>
  end

  @doc """
  Kodiert ID und Daten (max. 64 Byte) als 72-Byte-`canfd_frame`. Die Daten werden mit
  `pad` auf die nächste gültige CAN-FD-Länge aufgefüllt.
  """
  @spec encode_fd(non_neg_integer(), binary(), keyword()) :: binary()
  def encode_fd(id, data, opts \\ [])
      when is_integer(id) and is_binary(data) and byte_size(data) <= 64 do
    pad = Keyword.get(opts, :pad, 0x00)
    flags = Keyword.get(opts, :flags, 0)
    len = fd_length(byte_size(data))
    padded = data <> :binary.copy(<<pad>>, len - byte_size(data))
    <<raw_id(id)::little-32, len, flags, 0, 0, padded::binary, 0::size((64 - len) * 8)>>
  end

  @doc "Kleinste gültige CAN-FD-Länge ≥ n."
  def fd_length(n) when n <= 8, do: n
  def fd_length(n) when n <= 64, do: Enum.find(@fd_lengths, &(&1 >= n))

  @doc "Dekodiert einen `can_frame` (16 Byte) oder `canfd_frame` (72 Byte)."
  @spec decode(binary()) :: {:ok, t()} | {:error, term()}
  def decode(<<raw_id::little-32, len, _pad, _res0, _len8, data::binary-8>>) when len <= 8 do
    {:ok,
     %{
       id: raw_id &&& 0x1FFF_FFFF,
       extended: (raw_id &&& @can_eff_flag) != 0,
       data: binary_part(data, 0, len),
       fd: false
     }}
  end

  def decode(<<raw_id::little-32, len, _flags, _res0, _res1, data::binary-64>>) when len <= 64 do
    {:ok,
     %{
       id: raw_id &&& 0x1FFF_FFFF,
       extended: (raw_id &&& @can_eff_flag) != 0,
       data: binary_part(data, 0, len),
       fd: true
     }}
  end

  def decode(other), do: {:error, {:bad_frame, other}}

  @doc """
  Native Adresse für `:socket.bind/2`.

  `:socket` setzt `can_family` selbst; `addr` ist der Rest von `struct sockaddr_can`
  (2 Füllbytes, `can_ifindex`, 16 Byte Union) – siehe Spike S1.
  """
  def sockaddr(ifindex), do: %{family: @pf_can, addr: <<0::16, ifindex::little-32, 0::64, 0::64>>}

  defp raw_id(id) when id > 0x7FF, do: id ||| @can_eff_flag
  defp raw_id(id), do: id
end
