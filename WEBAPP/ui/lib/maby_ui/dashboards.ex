defmodule MabyUi.Dashboards do
  @moduledoc """
  Benannte Dashboards als JSON-Dateien (F-UI-04/05), gemeinsam für alle Nutzer.

  Ablage: `config :maby_ui, :dashboards_dir` – auf dem Pi `/data/dashboards`, eine Datei pro
  Dashboard (`<id>.json`). Gespeichert wird atomar (temporäre Datei + Umbenennen), damit ein
  Stromausfall keine halbe Datei hinterlässt. Wer zuletzt speichert, gewinnt; alle offenen
  Browser bekommen die Änderung über PubSub (`{:dashboard_changed, id, absender_pid}` auf dem
  Thema `"dashboards"`) und laden neu.

  Aufbau (Schlüssel als Strings, wie in der Datei):

      %{"id" => "akku", "name" => "Akku", "tabs" => [
        %{"id" => "t1a2b", "name" => "Übersicht", "widgets" => [
          %{"id" => "w3c4d", "type" => "plot", "title" => "", "signals" => ["apps_pct"],
            "w" => 6, "h" => 3, "opts" => %{"window_s" => 10}}]}]}

  Widget-Typen: `value` (Zahl, F-WID-01), `param` (Parameter-Eingabe, F-WID-02),
  `plot` (Zeitverlauf, F-WID-03), `bar` (Balken mit Warn-/Kritisch-Grenze, F-WID-04).
  Breite `w` in Spalten (1–12), Höhe `h` in Zeilen (1–8).
  """

  @topic "dashboards"
  @types ~w(value param plot bar)

  def topic, do: @topic
  def types, do: @types

  def dir, do: Application.fetch_env!(:maby_ui, :dashboards_dir)

  @doc "Alle Dashboards als `[%{id, name}]`, nach Name sortiert."
  def list do
    case File.ls(dir()) do
      {:ok, files} ->
        files
        |> Enum.filter(&String.ends_with?(&1, ".json"))
        |> Enum.flat_map(fn f ->
          case get(Path.rootname(f)) do
            {:ok, d} -> [%{id: d["id"], name: d["name"]}]
            :error -> []
          end
        end)
        |> Enum.sort_by(&String.downcase(&1.name))

      {:error, _} ->
        []
    end
  end

  def get(id) do
    with true <- valid_id?(id),
         {:ok, json} <- File.read(path(id)),
         {:ok, %{"id" => ^id} = d} <- Jason.decode(json) do
      {:ok, normalize(d)}
    else
      _ -> :error
    end
  end

  @doc "Speichert und meldet die Änderung an alle Browser."
  def save(%{"id" => id} = d) do
    true = valid_id?(id)
    File.mkdir_p!(dir())
    tmp = path(id) <> ".tmp"
    File.write!(tmp, Jason.encode_to_iodata!(normalize(d), pretty: true))
    File.rename!(tmp, path(id))
    broadcast(id)
    {:ok, d}
  end

  def delete(id) do
    if valid_id?(id), do: File.rm(path(id))
    broadcast(id)
    :ok
  end

  @doc "Neues Dashboard mit einem leeren Reiter; die ID wird aus dem Namen gebildet."
  def create(name, widgets \\ []) do
    name = clean_name(name, "Dashboard")
    tab = %{"id" => new_id("t"), "name" => "Übersicht", "widgets" => widgets}
    save(%{"id" => unique_id(slug(name)), "name" => name, "tabs" => [tab]})
  end

  @doc """
  Erstes Dashboard, falls noch keines existiert: einige Messgrößen als Zahlen und Verlauf,
  dazu der erste Parameter. `signals` wie aus `Maby.Device.signals/0`.
  """
  def ensure_default(signals) do
    case list() do
      [first | _] ->
        {:ok, first.id}

      [] ->
        meas = for s <- signals, s.kind == :measurement, s.supported, do: s.name
        param = Enum.find(signals, &Maby.A2L.Signal.writable?/1)

        widgets =
          Enum.map(Enum.take(meas, 4), &widget("value", [&1], w: 3, h: 2)) ++
            if(meas != [], do: [widget("plot", Enum.take(meas, 3), w: 8, h: 4)], else: []) ++
            if(param, do: [widget("param", [param.name], w: 4, h: 2)], else: [])

        {:ok, d} = create("Start", widgets)
        {:ok, d["id"]}
    end
  end

  @doc "Neues Widget mit Standardgröße und -optionen des Typs."
  def widget(type, signals, opts \\ []) when type in @types do
    {w, h} = default_size(type)

    %{
      "id" => new_id("w"),
      "type" => type,
      "title" => Keyword.get(opts, :title, ""),
      "signals" => signals,
      "w" => Keyword.get(opts, :w, w),
      "h" => Keyword.get(opts, :h, h),
      "opts" => Map.merge(default_opts(type), Keyword.get(opts, :opts, %{}))
    }
  end

  def default_size("plot"), do: {6, 4}
  def default_size("bar"), do: {3, 2}
  def default_size(_), do: {3, 2}

  def default_opts("plot"), do: %{"window_s" => 10}
  def default_opts("bar"), do: %{"min" => 0, "max" => 100, "warn" => nil, "crit" => nil}
  def default_opts("value"), do: %{"decimals" => nil}
  def default_opts(_), do: %{}

  def new_id(prefix),
    do: prefix <> (:crypto.strong_rand_bytes(4) |> Base.encode16(case: :lower))

  # ---------------------------------------------------------------- intern
  defp normalize(d) do
    tabs =
      for t <- List.wrap(d["tabs"]) do
        widgets =
          for w <- List.wrap(t["widgets"]), w["type"] in @types do
            %{
              w
              | "w" => clamp(w["w"], 1, 12),
                "h" => clamp(w["h"], 1, 8)
            }
            |> Map.put_new("title", "")
            |> Map.put_new("signals", [])
            |> Map.update("opts", default_opts(w["type"]), &Map.merge(default_opts(w["type"]), &1 || %{}))
          end

        %{"id" => t["id"] || new_id("t"), "name" => t["name"] || "Reiter", "widgets" => widgets}
      end

    tabs = if tabs == [], do: [%{"id" => new_id("t"), "name" => "Übersicht", "widgets" => []}], else: tabs
    %{"id" => d["id"], "name" => d["name"] || d["id"], "tabs" => tabs}
  end

  defp clamp(v, lo, hi) when is_integer(v), do: v |> max(lo) |> min(hi)
  defp clamp(_, lo, _hi), do: lo

  defp broadcast(id),
    do: Phoenix.PubSub.broadcast(MabyUi.PubSub, @topic, {:dashboard_changed, id, self()})

  defp path(id), do: Path.join(dir(), id <> ".json")
  defp valid_id?(id), do: is_binary(id) and id =~ ~r/\A[a-z0-9][a-z0-9_-]{0,47}\z/

  def clean_name(name, fallback) do
    case name |> to_string() |> String.trim() |> String.slice(0, 40) do
      "" -> fallback
      n -> n
    end
  end

  defp slug(name) do
    s =
      name
      |> String.downcase()
      |> String.replace(["ä", "ö", "ü", "ß"], fn
        "ä" -> "ae"
        "ö" -> "oe"
        "ü" -> "ue"
        "ß" -> "ss"
      end)
      |> String.replace(~r/[^a-z0-9]+/, "-")
      |> String.trim("-")
      |> String.slice(0, 40)

    if s == "", do: "dashboard", else: s
  end

  defp unique_id(base) do
    Stream.iterate(1, &(&1 + 1))
    |> Stream.map(fn
      1 -> base
      n -> "#{base}-#{n}"
    end)
    |> Enum.find(&(not File.exists?(path(&1))))
  end
end
