defmodule Maby.A2L do
  @moduledoc """
  Schlanker A2L-Leser (ASAM MCD-2 MC) für das, was der ControlDesk-Ersatz braucht:
  `MOD_PAR` (EPK, ADDR_EPK), `MOD_COMMON` (BYTE_ORDER), `MEASUREMENT`, `CHARACTERISTIC` vom Typ
  `VALUE`, `COMPU_METHOD` (IDENTICAL, LINEAR), `RECORD_LAYOUT` (FNC_VALUES) und aus
  `IF_DATA XCP` die CAN-IDs (`XCP_ON_CAN`: CAN_ID_MASTER, CAN_ID_SLAVE).

  Kennlinien/Kennfelder (CURVE/MAP) werden erkannt, aber als nicht unterstützt markiert.
  Für A2L-Dateien aus Embedded Coder später gegen echte Dateien prüfen und ggf. erweitern.
  """

  defmodule Signal do
    @moduledoc "Eine Mess- oder Kalibriergröße aus der A2L."
    defstruct [
      :name,
      :description,
      :kind,
      :address,
      :datatype,
      :type,
      :size,
      :unit,
      :lower,
      :upper,
      factor: 1.0,
      offset: 0.0,
      supported: true
    ]

    def writable?(%__MODULE__{kind: :characteristic, supported: true}), do: true
    def writable?(_), do: false

    def to_map(s) do
      %{
        name: s.name,
        description: s.description,
        kind: s.kind |> to_string() |> String.upcase(),
        address: "0x" <> String.pad_leading(Integer.to_string(s.address, 16), 8, "0"),
        datatype: s.datatype,
        unit: s.unit,
        lower: s.lower,
        upper: s.upper,
        writable: writable?(s),
        supported: s.supported
      }
    end
  end

  defstruct module: nil,
            epk: nil,
            epk_address: nil,
            byte_order: :little,
            can_id_master: nil,
            can_id_slave: nil,
            signals: %{}

  @types %{
    "UBYTE" => {:u8, 1},
    "SBYTE" => {:i8, 1},
    "UWORD" => {:u16, 2},
    "SWORD" => {:i16, 2},
    "ULONG" => {:u32, 4},
    "SLONG" => {:i32, 4},
    "A_UINT64" => {:u64, 8},
    "A_INT64" => {:i64, 8},
    "FLOAT32_IEEE" => {:f32, 4},
    "FLOAT64_IEEE" => {:f64, 8}
  }

  @token ~r/"(?:[^"\\]|\\.)*"|\/\*.*?\*\/|\/\/[^\n]*|\S+/s

  @doc "Liest eine A2L-Datei."
  def load(path), do: path |> File.read!() |> parse()

  @doc "Zerlegt den Inhalt einer A2L-Datei."
  def parse(text) do
    tree =
      @token
      |> Regex.scan(text)
      |> List.flatten()
      |> Enum.reject(&(String.starts_with?(&1, "/*") or String.starts_with?(&1, "//")))
      |> build_tree()

    module = tree |> find("MODULE") |> List.first([]) |> List.first("unknown")
    mod_par = tree |> find("MOD_PAR") |> List.first([])
    mod_common = tree |> find("MOD_COMMON") |> List.first([])
    xcp_on_can = tree |> find("XCP_ON_CAN") |> List.first([])

    compu =
      for cm <- find(tree, "COMPU_METHOD"), into: %{} do
        [name, _desc, ctype, _fmt, unit | rest] = cm
        {f, o} = if ctype == "LINEAR", do: linear(rest), else: {1.0, 0.0}
        {name, {unquote_str(unit), f, o}}
      end

    layouts =
      for rl <- find(tree, "RECORD_LAYOUT"),
          idx = Enum.find_index(rl, &(&1 == "FNC_VALUES")),
          into: %{} do
        {hd(rl), Enum.at(rl, idx + 2)}
      end

    measurements =
      for [name, desc, dtype, cm, _res, _acc, lo, hi | rest] <- find(tree, "MEASUREMENT"),
          Map.has_key?(@types, dtype),
          addr = keyword(rest, "ECU_ADDRESS"),
          addr != nil do
        signal(name, desc, :measurement, addr, dtype, cm, lo, hi, compu, true)
      end

    characteristics =
      for [name, desc, ctype, addr, layout, _maxdiff, cm, lo, hi | _] <-
            find(tree, "CHARACTERISTIC") do
        dtype = Map.get(layouts, layout, "FLOAT32_IEEE")
        supported = ctype == "VALUE" and Map.has_key?(@types, dtype)

        signal(
          name,
          desc,
          :characteristic,
          addr,
          if(supported, do: dtype, else: "FLOAT32_IEEE"),
          cm,
          lo,
          hi,
          compu,
          supported
        )
      end

    %__MODULE__{
      module: module,
      epk: mod_par |> keyword("EPK") |> then(&(&1 && unquote_str(&1))),
      epk_address: mod_par |> keyword("ADDR_EPK") |> then(&(&1 && trunc(num(&1)))),
      byte_order: if(keyword(mod_common, "BYTE_ORDER") == "MSB_FIRST", do: :big, else: :little),
      can_id_master: xcp_on_can |> keyword("CAN_ID_MASTER") |> then(&(&1 && trunc(num(&1)))),
      can_id_slave: xcp_on_can |> keyword("CAN_ID_SLAVE") |> then(&(&1 && trunc(num(&1)))),
      signals: Map.new(measurements ++ characteristics, &{&1.name, &1})
    }
  end

  defp signal(name, desc, kind, addr, dtype, cm, lo, hi, compu, supported) do
    {type, size} = Map.fetch!(@types, dtype)
    {unit, f, o} = Map.get(compu, cm, {"", 1.0, 0.0})

    %Signal{
      name: name,
      description: unquote_str(desc),
      kind: kind,
      address: trunc(num(addr)),
      datatype: dtype,
      type: type,
      size: size,
      unit: unit,
      lower: num(lo),
      upper: num(hi),
      factor: f,
      offset: o,
      supported: supported
    }
  end

  # ---------------------------------------------------------------- Baum aus /begin … /end
  # Ein Block wird zu {:block, NAME, Inhalt}; Inhalt sind Tokens und Unterblöcke.
  defp build_tree(tokens) do
    {items, _rest} = collect(tokens, [])
    items
  end

  defp collect([], acc), do: {Enum.reverse(acc), []}
  defp collect(["/end", _name | rest], acc), do: {Enum.reverse(acc), rest}

  defp collect(["/begin", name | rest], acc) do
    {content, rest} = collect(rest, [])
    collect(rest, [{:block, name, content} | acc])
  end

  defp collect([tok | rest], acc), do: collect(rest, [tok | acc])

  @doc false
  # Alle Blöcke eines Typs (beliebig tief); Inhalt ohne Unterblöcke als Token-Liste
  def find(items, name) do
    Enum.flat_map(items, fn
      {:block, ^name, content} -> [Enum.reject(content, &is_tuple/1) | find(content, name)]
      {:block, _other, content} -> find(content, name)
      _ -> []
    end)
  end

  defp keyword(tokens, key) do
    case Enum.drop_while(tokens, &(&1 != key)) do
      [_, value | _] -> value
      _ -> nil
    end
  end

  defp linear(rest) do
    case Enum.drop_while(rest, &(&1 != "COEFFS_LINEAR")) do
      [_, a, b | _] -> {num(a), num(b)}
      _ -> {1.0, 0.0}
    end
  end

  defp unquote_str("\"" <> rest), do: String.trim_trailing(rest, "\"")
  defp unquote_str(s), do: s

  defp num("0x" <> hex), do: String.to_integer(hex, 16) * 1.0
  defp num("0X" <> hex), do: String.to_integer(hex, 16) * 1.0

  defp num(s) do
    case Float.parse(s) do
      {f, _} -> f
      :error -> 0.0
    end
  end
end
