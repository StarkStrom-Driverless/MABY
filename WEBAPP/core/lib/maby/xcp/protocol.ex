defmodule Maby.Xcp.Protocol do
  @moduledoc """
  XCP-Befehle (ASAM MCD-1 XCP V1.x) als Binärdaten und das Zerlegen der Antworten.
  Reine Funktionen ohne Seiteneffekte – siehe `Notizen/Schnittstellen.md`, Abschnitt 3.

  Längen richten sich nach MAX_CTO aus der CONNECT-Antwort (klassisches CAN 8, CAN FD bis 64);
  das Zerlegen in passende Stücke übernimmt `Maby.Xcp.Master`. Geschrieben wird mit
  `SET_MTA` + `DOWNLOAD`, das funktioniert bei klassischem CAN und CAN FD.

  Antworten dürfen länger sein als nötig: Bei CAN FD füllt der Slave auf die nächste gültige
  Frame-Länge auf (TI-Slave mit 0x55). Die Parser ignorieren überzählige Bytes.
  """

  @errors %{
    0x00 => :cmd_synch,
    0x10 => :cmd_busy,
    0x11 => :daq_active,
    0x12 => :pgm_active,
    0x20 => :cmd_unknown,
    0x21 => :cmd_syntax,
    0x22 => :out_of_range,
    0x23 => :write_protected,
    0x24 => :access_denied,
    0x25 => :access_locked,
    0x26 => :page_not_valid,
    0x27 => :mode_not_valid,
    0x28 => :segment_not_valid,
    0x29 => :sequence,
    0x2A => :daq_config,
    0x30 => :memory_overflow,
    0x31 => :generic,
    0x32 => :verify
  }

  @doc "Name eines XCP-Fehlercodes."
  def error_name(code), do: Map.get(@errors, code, {:unknown, code})

  # ---------------------------------------------------------------- Standardbefehle
  def connect(mode \\ 0), do: <<0xFF, mode>>
  def disconnect, do: <<0xFE>>
  def get_status, do: <<0xFD>>
  def synch, do: <<0xFC>>

  def set_mta(address, ext \\ 0), do: <<0xF6, 0, 0, ext, address::32>>
  def upload(n) when n in 1..255, do: <<0xF5, n>>
  def short_upload(n, address, ext \\ 0) when n in 1..255, do: <<0xF4, n, 0, ext, address::32>>
  def download(data) when byte_size(data) in 1..254, do: <<0xF0, byte_size(data), data::binary>>

  # ---------------------------------------------------------------- Kalibrierseiten
  def copy_cal_page(src_seg, src_page, dst_seg, dst_page),
    do: <<0xE4, src_seg, src_page, dst_seg, dst_page>>

  # ---------------------------------------------------------------- DAQ
  def get_daq_processor_info, do: <<0xDA>>
  def get_daq_resolution_info, do: <<0xD9>>
  def get_daq_event_info(event), do: <<0xD7, 0, event::16>>
  def free_daq, do: <<0xD6>>
  def alloc_daq(count), do: <<0xD5, 0, count::16>>
  def alloc_odt(daq, count), do: <<0xD4, 0, daq::16, count>>
  def alloc_odt_entry(daq, odt, count), do: <<0xD3, 0, daq::16, odt, count>>
  def set_daq_ptr(daq, odt, entry), do: <<0xE2, 0, daq::16, odt, entry>>
  def write_daq(size, address, ext \\ 0), do: <<0xE1, 0xFF, size, ext, address::32>>

  def set_daq_list_mode(daq, event, opts \\ []) do
    mode = if Keyword.get(opts, :timestamp, true), do: 0x10, else: 0x00

    <<0xE0, mode, daq::16, event::16, Keyword.get(opts, :prescaler, 1),
      Keyword.get(opts, :priority, 0)>>
  end

  def start_stop_daq_list(mode, daq), do: <<0xDE, mode, daq::16>>
  def start_stop_synch(mode), do: <<0xDD, mode>>

  # ---------------------------------------------------------------- Byte-Reihenfolge
  @doc """
  Mehrbyte-Felder in Befehlen werden in der Byte-Reihenfolge des Slaves gesendet.
  Die Builder oben erzeugen Big Endian; `to_slave_order/2` dreht die Felder bei Intel-Slaves.
  """
  def to_slave_order(cmd, :big), do: cmd

  def to_slave_order(<<0xF6, a, b, ext, addr::32>>, :little),
    do: <<0xF6, a, b, ext, addr::little-32>>

  def to_slave_order(<<0xF4, n, r, ext, addr::32>>, :little),
    do: <<0xF4, n, r, ext, addr::little-32>>

  def to_slave_order(<<0xD5, r, c::16>>, :little), do: <<0xD5, r, c::little-16>>
  def to_slave_order(<<0xD4, r, d::16, c>>, :little), do: <<0xD4, r, d::little-16, c>>
  def to_slave_order(<<0xD3, r, d::16, o, c>>, :little), do: <<0xD3, r, d::little-16, o, c>>
  def to_slave_order(<<0xE2, r, d::16, o, e>>, :little), do: <<0xE2, r, d::little-16, o, e>>

  def to_slave_order(<<0xE1, b, s, ext, addr::32>>, :little),
    do: <<0xE1, b, s, ext, addr::little-32>>

  def to_slave_order(<<0xE0, m, d::16, ev::16, p, pr>>, :little),
    do: <<0xE0, m, d::little-16, ev::little-16, p, pr>>

  def to_slave_order(<<0xDE, m, d::16>>, :little), do: <<0xDE, m, d::little-16>>
  def to_slave_order(<<0xD7, r, ev::16>>, :little), do: <<0xD7, r, ev::little-16>>
  def to_slave_order(cmd, :little), do: cmd

  # ---------------------------------------------------------------- Antworten
  @doc "CONNECT-Antwort (ohne 0xFF) zerlegen."
  def parse_connect(<<resource, comm_mode, max_cto, dto_a, dto_b, proto, transport, _::binary>>) do
    order = if Bitwise.band(comm_mode, 1) == 0, do: :little, else: :big
    max_dto = if order == :little, do: dto_a + dto_b * 256, else: dto_a * 256 + dto_b

    {:ok,
     %{
       resources: %{
         cal_pag: Bitwise.band(resource, 0x01) != 0,
         daq: Bitwise.band(resource, 0x04) != 0,
         stim: Bitwise.band(resource, 0x08) != 0,
         pgm: Bitwise.band(resource, 0x10) != 0
       },
       byte_order: order,
       max_cto: max_cto,
       max_dto: max_dto,
       protocol_version: proto,
       transport_version: transport
     }}
  end

  def parse_connect(other), do: {:error, {:bad_connect_response, other}}

  @doc "GET_DAQ_RESOLUTION_INFO-Antwort (ohne 0xFF): Zeitstempelgröße und -einheit."
  def parse_resolution_info(
        <<_gran_daq, max_entry_daq, _gran_stim, _max_entry_stim, ts_mode, ticks_a, ticks_b,
          _::binary>>,
        order
      ) do
    size = Bitwise.band(ts_mode, 0x07)
    unit_ns = 10 |> :math.pow(Bitwise.bsr(ts_mode, 4)) |> round()
    ticks = if order == :little, do: ticks_a + ticks_b * 256, else: ticks_a * 256 + ticks_b

    {:ok,
     %{
       max_odt_entry_size: max_entry_daq,
       timestamp_size: size,
       timestamp_ns_per_tick: unit_ns * max(ticks, 1)
     }}
  end

  def parse_resolution_info(other, _), do: {:error, {:bad_resolution_info, other}}

  @doc """
  GET_DAQ_PROCESSOR_INFO-Antwort (ohne 0xFF): Eigenschaften und Aufbau des DTO-Kopfs.

  `id_field` (DAQ_KEY_BYTE, Bits 6–7) bestimmt den Kopf jedes DAQ-Frames:
    * `:absolute` – 1 Byte absolute ODT-Nummer (z. B. Python-Simulator)
    * `:relative_byte` – ODT-Nummer + DAQ-Liste (Byte), 2 Byte
    * `:relative_word` – ODT-Nummer + DAQ-Liste (Wort), 3 Byte
    * `:relative_word_aligned` – ODT-Nummer, Füllbyte, DAQ-Liste (Wort), 4 Byte (XCPlite/TI-Slave)
  """
  def parse_daq_processor_info(
        <<props, max_daq_a, max_daq_b, max_ev_a, max_ev_b, _min_daq, key, _::binary>>,
        order
      ) do
    word = fn a, b -> if order == :little, do: a + b * 256, else: a * 256 + b end

    id_field =
      Enum.at(
        [:absolute, :relative_byte, :relative_word, :relative_word_aligned],
        Bitwise.bsr(key, 6)
      )

    {:ok,
     %{
       dynamic: Bitwise.band(props, 0x01) != 0,
       prescaler: Bitwise.band(props, 0x02) != 0,
       timestamp: Bitwise.band(props, 0x10) != 0,
       max_daq: word.(max_daq_a, max_daq_b),
       max_event: word.(max_ev_a, max_ev_b),
       id_field: id_field,
       header_size: header_size(id_field)
     }}
  end

  def parse_daq_processor_info(other, _), do: {:error, {:bad_daq_processor_info, other}}

  @doc "Größe des DTO-Kopfs in Byte."
  def header_size(:absolute), do: 1
  def header_size(:relative_byte), do: 2
  def header_size(:relative_word), do: 3
  def header_size(:relative_word_aligned), do: 4

  @doc """
  GET_DAQ_EVENT_INFO-Antwort (ohne 0xFF). `cycle_ns` ist `nil` bei Events ohne festes Raster
  (XCPlite meldet z. B. „model_step“ mit Zykluszeit 0). Den Namen liefert danach UPLOAD.
  """
  def parse_event_info(<<_props, _max_list, name_len, cycle, unit, _prio, _::binary>>) do
    cycle_ns = if cycle == 0, do: nil, else: cycle * round(:math.pow(10, unit))
    {:ok, %{name_length: name_len, cycle_ns: cycle_ns}}
  end

  def parse_event_info(other), do: {:error, {:bad_event_info, other}}
end
