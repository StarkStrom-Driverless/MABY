defmodule MabyUi.MixProject do
  use Mix.Project

  # Version aus VERSION im Wurzelverzeichnis des Monorepos (Schema <Saison><Fahrzeug>.<minor>.<patch>)
  @version (case File.read(Path.expand("../../VERSION", __DIR__)) do
              {:ok, v} -> String.trim(v)
              _ -> "0.0.0"
            end)

  def project do
    [
      app: :maby_ui,
      version: @version,
      elixir: "~> 1.15",
      elixirc_paths: elixirc_paths(Mix.env()),
      start_permanent: Mix.env() == :prod,
      deps: deps()
    ]
  end

  def application do
    [
      mod: {MabyUi.Application, []},
      extra_applications: [:logger]
    ]
  end

  defp elixirc_paths(:test), do: ["lib", "test/support"]
  defp elixirc_paths(_), do: ["lib"]

  defp deps do
    [
      {:maby_core, path: "../core"},
      {:phoenix, "~> 1.8"},
      {:phoenix_live_view, "~> 1.1"},
      {:phoenix_html, "~> 4.2"},
      # nur für Phoenix.LiveViewTest
      {:lazy_html, ">= 0.1.0", only: :test},
      {:bandit, "~> 1.5"},
      {:jason, "~> 1.4"}
    ]
  end
end
