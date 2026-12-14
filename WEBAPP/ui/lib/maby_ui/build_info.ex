defmodule MabyUi.BuildInfo.Git do
  @moduledoc false
  # Ermittelt die Angaben für MabyUi.BuildInfo. Eigenes Modul, weil MabyUi.BuildInfo sie
  # schon beim Kompilieren braucht (dort sind die eigenen Funktionen noch nicht aufrufbar).

  @version_file (
                  Path.expand("..", __DIR__)
                  |> Stream.iterate(&Path.dirname/1)
                  |> Enum.take(6)
                  |> Enum.map(&Path.join(&1, "VERSION"))
                  |> Enum.find(&File.regular?/1)
                )

  def version_file, do: @version_file

  def collect do
    base = if @version_file, do: @version_file |> File.read!() |> String.trim(), else: "0.0.0"
    root = if @version_file, do: Path.dirname(@version_file), else: Path.expand("../../..", __DIR__)

    case git(root, ["rev-parse", "--short=7", "HEAD"]) do
      {sha, 0} -> %{base: base, git: String.trim(sha)}
      _ -> %{base: base, git: nil}
    end
  end

  defp git(dir, args) do
    System.cmd("git", ["-C", dir | args], stderr_to_stdout: true)
  rescue
    _ -> :error
  end

  def format(%{base: base, git: nil}), do: base <> "+nogit"
  def format(%{base: base, git: git}), do: "#{base}+#{git}"
end

defmodule MabyUi.BuildInfo do
  @moduledoc """
  Version der WebApp, beim Kompilieren festgelegt.

  Schema `<Saison><Fahrzeug>.<minor>.<patch>` aus der Datei `VERSION` im Wurzelverzeichnis
  des Monorepos (z. B. `2612.3.1` = Saison 2026, 12. Fahrzeug), ergänzt um den Commit:

      2612.3.1+1a2b3c4   gebaut aus Commit 1a2b3c4
      2612.3.1+nogit     ohne Git (z. B. im Docker-Build)

  Nicht committete Änderungen gehen nicht ein: Ein frisch geclonter Commit ergibt immer
  dieselbe Version. Dasselbe Schema dient als EPK im XCP-Slave (höchstens 31 Zeichen).
  """

  if file = MabyUi.BuildInfo.Git.version_file(), do: @external_resource(file)

  @info MabyUi.BuildInfo.Git.collect()
  @version MabyUi.BuildInfo.Git.format(@info)

  # Neu kompilieren, sobald sich Commit oder VERSION geändert haben
  def __mix_recompile__?, do: MabyUi.BuildInfo.Git.collect() != @info

  @doc "Versionstext aus Version und Commit (siehe Moduldoku)."
  defdelegate format(info), to: MabyUi.BuildInfo.Git

  @doc "Vollständige Version, z. B. \"2612.3.1+1a2b3c4\"."
  def version, do: @version

  @doc "Alle Angaben für die Oberfläche."
  def info, do: Map.put(@info, :version, @version)
end
