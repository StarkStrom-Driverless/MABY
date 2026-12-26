defmodule MabyUi.A2lUpload do
  @moduledoc """
  A2L-Datei über die Oberfläche austauschen (statt `scp` auf den Pi).

  Die hochgeladene Datei wird erst geprüft (lesbar, MODULE, mindestens ein Signal), dann
  atomar als Ersatzdatei abgelegt (`a2l_override` des Geräts, auf dem Pi `/data/maby.a2l`)
  und sofort geladen (`Maby.Device.reload_a2l/1`). Lädt das Gerät sie trotzdem nicht, kommt
  die vorherige Ersatzdatei zurück. Alle Browser erfahren davon über `MabyUi.Bridge`
  (`%{type: "a2l"}`) und lesen ihre Signallisten neu.
  """

  alias Maby.{A2L, Device}

  @max_bytes 50_000_000

  def max_bytes, do: @max_bytes

  @doc "Ziel für hochgeladene Dateien oder `nil` (Upload in dieser Umgebung nicht vorgesehen)."
  def target, do: Application.get_env(:maby_ui, :device, [])[:a2l_override]

  @doc "Inhalt prüfen, ablegen, laden. `{:ok, info}` oder `{:error, meldung}`."
  def install(content, client_name, user) do
    with path when is_binary(path) <- target() || {:error, "Hochladen ist hier nicht eingerichtet (kein a2l_override)"},
         :ok <- check_name(client_name),
         {:ok, db} <- check(content) do
      File.mkdir_p!(Path.dirname(path))
      backup = path <> ".bak"
      had_old = File.regular?(path)
      if had_old, do: File.cp!(path, backup)
      tmp = path <> ".tmp"
      File.write!(tmp, content)
      File.rename!(tmp, path)

      case Device.reload_a2l() do
        {:ok, info} ->
          announce("A2L „#{client_name}“ geladen: #{db.module}, #{map_size(db.signals)} Signale, EPK #{db.epk || "–"} (#{user})")
          {:ok, info}

        {:error, msg} ->
          if had_old, do: File.rename!(backup, path), else: File.rm(path)
          Device.reload_a2l()
          {:error, msg}
      end
    end
  catch
    :exit, _ -> {:error, "Steuergerät-Prozess antwortet nicht"}
  end

  @doc "Ersatzdatei entfernen: wieder die mitgelieferte A2L verwenden."
  def reset(user) do
    with path when is_binary(path) <- target() || {:error, "Hochladen ist hier nicht eingerichtet"} do
      File.rm(path)

      case Device.reload_a2l() do
        {:ok, info} ->
          announce("Hochgeladene A2L entfernt, wieder die mitgelieferte (#{user})")
          {:ok, info}

        err ->
          err
      end
    end
  catch
    :exit, _ -> {:error, "Steuergerät-Prozess antwortet nicht"}
  end

  @doc "Ist das eine brauchbare A2L? `{:ok, db}` oder `{:error, meldung}`."
  def check(content) when is_binary(content) do
    db = A2L.parse(content)

    cond do
      db.module in [nil, "unknown"] -> {:error, "Keine A2L: MODULE fehlt"}
      map_size(db.signals) == 0 -> {:error, "Die A2L enthält keine Messgrößen oder Parameter"}
      true -> {:ok, db}
    end
  rescue
    e -> {:error, "A2L nicht lesbar: " <> Exception.message(e)}
  end

  defp check_name(name) do
    if String.downcase(Path.extname(name || "")) == ".a2l",
      do: :ok,
      else: {:error, "Bitte eine .a2l-Datei wählen"}
  end

  defp announce(message), do: MabyUi.Bridge.push(%{type: "a2l", message: message})
end
