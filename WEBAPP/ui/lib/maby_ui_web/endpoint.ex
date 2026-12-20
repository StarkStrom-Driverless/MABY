defmodule MabyUiWeb.Endpoint do
  use Phoenix.Endpoint, otp_app: :maby_ui

  @session_options [store: :cookie, key: "_maby_key", signing_salt: "maby-session", same_site: "Lax"]

  socket "/live", Phoenix.LiveView.Socket, websocket: [connect_info: [session: @session_options]]

  # Oberfläche ohne Build-Schritt und ohne Internet: eigene Dateien in priv/static,
  # die Browser-Bibliotheken von Phoenix und LiveView direkt aus den Paketen
  plug Plug.Static, at: "/static", from: {:maby_ui, "priv/static"}, gzip: false
  plug Plug.Static, at: "/assets/phoenix", from: {:phoenix, "priv/static"}, gzip: false, only: ~w(phoenix.min.js)
  plug Plug.Static, at: "/assets/live_view", from: {:phoenix_live_view, "priv/static"}, gzip: false, only: ~w(phoenix_live_view.min.js)

  plug Plug.RequestId
  plug Plug.Parsers, parsers: [:urlencoded, :json], pass: ["*/*"], json_decoder: Phoenix.json_library()
  plug Plug.MethodOverride
  plug Plug.Head
  plug Plug.Session, @session_options
  plug MabyUiWeb.Router
end
