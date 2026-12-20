defmodule Maby.Xcp.Daq do
  @moduledoc """
  Eine DAQ-Liste planen (Signale auf ODTs verteilen) und empfangene DTO-Frames zu
  vollständigen Messwerten zusammensetzen.

  Anders als pyXCP behält die Planung die **Reihenfolge der Signale** bei und merkt sich die
  Zuordnung explizit – die Werte landen dadurch immer beim richtigen Signal.
  """

  @type signal :: %{
          required(:name) => String.t(),
          required(:address) => non_neg_integer(),
          required(:size) => pos_integer(),
          optional(any) => any
        }
  @type plan :: %{
          odts: [[signal()]],
          timestamp_size: non_neg_integer(),
          max_dto: pos_integer(),
          header_size: pos_integer()
        }

  @doc """
  Verteilt Signale der Reihe nach auf ODTs (je `max_dto - header_size` Nutzbytes, im ersten
  ODT zusätzlich `timestamp_size` Byte für den Zeitstempel). Ein Signal wird nie geteilt.

  Optionen: `max_dto` (8 klassisch, 64 bei CAN FD), `header_size` (1–4 Byte, siehe
  `Maby.Xcp.Protocol.parse_daq_processor_info/2`), `timestamp_size`.
  """
  @spec plan([signal()], keyword()) :: {:ok, plan()} | {:error, term()}
  def plan(signals, opts \\ []) do
    max_dto = Keyword.get(opts, :max_dto, 8)
    ts = Keyword.get(opts, :timestamp_size, 4)
    header = Keyword.get(opts, :header_size, 1)
    cap = max_dto - header

    cond do
      signals == [] ->
        {:error, :no_signals}

      too_big = Enum.find(signals, &(&1.size > cap)) ->
        {:error, {:signal_too_large, too_big.name}}

      true ->
        {odts, current, _free} =
          Enum.reduce(signals, {[], [], cap - ts}, fn s, {done, cur, free} ->
            if s.size <= free,
              do: {done, [s | cur], free - s.size},
              else: {[Enum.reverse(cur) | done], [s], cap - s.size}
          end)

        {:ok,
         %{
           odts: Enum.reverse([Enum.reverse(current) | odts]),
           timestamp_size: ts,
           max_dto: max_dto,
           header_size: header
         }}
    end
  end

  @doc "Anzahl CAN-Frames pro Abtastung (für die Buslast-Abschätzung)."
  def frames_per_sample(%{odts: odts}), do: length(odts)

  @doc """
  Decoder-Zustand für eine laufende Liste (DAQ-Liste 0). `first_pid` kommt von
  START_STOP_DAQ_LIST (nur bei absoluter ODT-Nummer nötig), `order` (:little/:big) und
  `ts_ns` (ns pro Zeitstempel-Tick) vom Slave, `id_field` aus GET_DAQ_PROCESSOR_INFO.

  Der Zeitstempel des Slaves ist 1–4 Byte breit und läuft über (bei 4 Byte und 1 ns nach
  4,3 s). Der Decoder rechnet ihn in eine fortlaufende Zeit um.
  """
  def decoder(plan, first_pid, order, ts_ns, id_field \\ :absolute) do
    %{
      plan: plan,
      first_pid: first_pid,
      last: length(plan.odts) - 1,
      order: order,
      ts_ns: ts_ns,
      id_field: id_field,
      pending: nil,
      dropped: 0,
      ts_last: nil,
      ts_wraps: 0
    }
  end

  @doc """
  Verarbeitet einen DTO-Frame (Kopf + Nutzdaten). Liefert `{:sample, ts_ns, values, dec}`
  sobald alle ODTs einer Abtastung da sind, sonst `{:more, dec}`. `values` ist eine Liste
  `[{signal, raw_binary}]` in Plan-Reihenfolge. Füllbytes am Ende werden ignoriert.
  """
  def feed(dec, frame) do
    case odt_index(dec, frame) do
      {:ok, idx, payload} -> feed_odt(dec, idx, payload)
      :ignore -> {:more, dec}
    end
  end

  defp odt_index(%{id_field: :absolute} = dec, <<pid, payload::binary>>),
    do: {:ok, pid - dec.first_pid, payload}

  defp odt_index(%{id_field: :relative_byte}, <<odt, 0, payload::binary>>),
    do: {:ok, odt, payload}

  defp odt_index(%{id_field: :relative_word, order: o}, <<odt, daq::binary-2, payload::binary>>),
    do: rel(odt, daq, o, payload)

  defp odt_index(
         %{id_field: :relative_word_aligned, order: o},
         <<odt, _fill, daq::binary-2, payload::binary>>
       ),
       do: rel(odt, daq, o, payload)

  defp odt_index(_, _), do: :ignore

  defp rel(odt, daq, order, payload) do
    if :binary.decode_unsigned(daq, order) == 0, do: {:ok, odt, payload}, else: :ignore
  end

  defp feed_odt(dec, idx, payload) do
    cond do
      idx < 0 or idx > dec.last ->
        {:more, dec}

      idx == 0 ->
        tsz = dec.plan.timestamp_size

        case take(payload, tsz) do
          {ts_raw, rest} ->
            {ts, dec} = unwrap(dec, ts_raw)
            dec = if dec.pending, do: %{dec | dropped: dec.dropped + 1}, else: dec
            collect(%{dec | pending: {ts * dec.ts_ns, 0, []}}, 0, rest)

          _ ->
            {:more, %{dec | pending: nil, dropped: dec.dropped + 1}}
        end

      match?({_, prev, _} when prev == idx - 1, dec.pending) ->
        collect(dec, idx, payload)

      true ->
        # Lücke (verlorener Frame) – Abtastung verwerfen
        {:more, %{dec | pending: nil, dropped: dec.dropped + 1}}
    end
  end

  defp unwrap(dec, <<>>), do: {0, dec}

  # Überlauf nur zählen, wenn der Zähler wirklich von „fast voll“ auf „fast leer“ springt
  # (Rücksprung über mehr als den halben Bereich). Ein leicht kleinerer Wert ist eine Abtastung,
  # die verspätet ankommt – würde man dort einen Überlauf zählen, spränge die Zeit um den ganzen
  # Bereich vor (bei 32 Bit und 1 ns um 4,3 s) und die Verlustanzeige um Tausende.
  defp unwrap(dec, ts_raw) do
    raw = :binary.decode_unsigned(ts_raw, dec.order)
    range = Bitwise.bsl(1, 8 * byte_size(ts_raw))

    wraps =
      if dec.ts_last != nil and dec.ts_last - raw > div(range, 2),
        do: dec.ts_wraps + 1,
        else: dec.ts_wraps

    {raw + wraps * range, %{dec | ts_last: raw, ts_wraps: wraps}}
  end

  defp collect(dec, idx, payload) do
    {ts, _, acc} = dec.pending
    {values, _rest} = split(Enum.at(dec.plan.odts, idx), payload, [])
    acc = acc ++ values

    if idx == dec.last,
      do: {:sample, ts, acc, %{dec | pending: nil}},
      else: {:more, %{dec | pending: {ts, idx, acc}}}
  end

  defp split([], rest, acc), do: {Enum.reverse(acc), rest}

  defp split([s | more], payload, acc) do
    case take(payload, s.size) do
      {raw, rest} -> split(more, rest, [{s, raw} | acc])
      :error -> {Enum.reverse(acc), <<>>}
    end
  end

  # Die ersten n Byte abtrennen (statt <<x::binary-size(n), …>>: dort verlangen neuere
  # Elixir-Versionen ^n, ältere kennen das nicht).
  defp take(bin, n) when byte_size(bin) >= n,
    do: {binary_part(bin, 0, n), binary_part(bin, n, byte_size(bin) - n)}

  defp take(_bin, _n), do: :error

  @doc "Rohwert in Zahl umwandeln (Datentyp aus der A2L, Byte-Reihenfolge des Slaves)."
  def decode_value(raw, type, :little), do: dec_le(type, raw)
  def decode_value(raw, type, :big), do: dec_be(type, raw)

  defp dec_le(:u8, <<v>>), do: v
  defp dec_le(:i8, <<v::signed>>), do: v
  defp dec_le(:u16, <<v::little-16>>), do: v
  defp dec_le(:i16, <<v::little-signed-16>>), do: v
  defp dec_le(:u32, <<v::little-32>>), do: v
  defp dec_le(:i32, <<v::little-signed-32>>), do: v
  defp dec_le(:u64, <<v::little-64>>), do: v
  defp dec_le(:i64, <<v::little-signed-64>>), do: v
  defp dec_le(:f32, <<v::little-float-32>>), do: v
  defp dec_le(:f64, <<v::little-float-64>>), do: v
  defp dec_le(_, _), do: nil

  defp dec_be(:u8, <<v>>), do: v
  defp dec_be(:i8, <<v::signed>>), do: v
  defp dec_be(:u16, <<v::16>>), do: v
  defp dec_be(:i16, <<v::signed-16>>), do: v
  defp dec_be(:u32, <<v::32>>), do: v
  defp dec_be(:i32, <<v::signed-32>>), do: v
  defp dec_be(:u64, <<v::64>>), do: v
  defp dec_be(:i64, <<v::signed-64>>), do: v
  defp dec_be(:f32, <<v::float-32>>), do: v
  defp dec_be(:f64, <<v::float-64>>), do: v
  defp dec_be(_, _), do: nil

  @doc "Zahl in Rohwert umwandeln (für das Schreiben von Parametern)."
  def encode_value(v, type, order) do
    e = if order == :little, do: :little, else: :big

    case type do
      :u8 -> <<round(v)>>
      :i8 -> <<round(v)::signed>>
      :u16 -> enc(round(v), 16, e, :unsigned)
      :i16 -> enc(round(v), 16, e, :signed)
      :u32 -> enc(round(v), 32, e, :unsigned)
      :i32 -> enc(round(v), 32, e, :signed)
      :u64 -> enc(round(v), 64, e, :unsigned)
      :i64 -> enc(round(v), 64, e, :signed)
      :f32 -> if e == :little, do: <<v * 1.0::little-float-32>>, else: <<v * 1.0::float-32>>
      :f64 -> if e == :little, do: <<v * 1.0::little-float-64>>, else: <<v * 1.0::float-64>>
    end
  end

  defp enc(v, bits, :little, _), do: <<v::little-size(bits)>>
  defp enc(v, bits, :big, _), do: <<v::size(bits)>>
end
