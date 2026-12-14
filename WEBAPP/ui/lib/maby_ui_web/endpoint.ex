defmodule MabyUiWeb.Endpoint do
  use Phoenix.Endpoint, otp_app: :maby_ui

  # Oberfläche ohne Build-Schritt und ohne Internet (Bibliotheken liegen in priv/static)
  plug Plug.Static, at: "/static", from: {:maby_ui, "priv/static"}, gzip: false

  plug Plug.RequestId
  plug Plug.Parsers, parsers: [:json], pass: ["*/*"], json_decoder: Phoenix.json_library()
  plug Plug.MethodOverride
  plug Plug.Head
  plug MabyUiWeb.Router
end
