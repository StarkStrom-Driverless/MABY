defmodule MabyUiWeb.Router do
  use Phoenix.Router

  pipeline :auth do
    plug :basic_auth
  end

  scope "/", MabyUiWeb do
    pipe_through :auth

    get "/", PageController, :index
    get "/api/token", ApiController, :token
    get "/api/status", ApiController, :status
    get "/api/version", ApiController, :version
    get "/api/signals", ApiController, :signals
    get "/api/params", ApiController, :params
    post "/api/param", ApiController, :set_param
    post "/api/flash", ApiController, :flash
    post "/api/daq", ApiController, :start_daq
    delete "/api/daq", ApiController, :stop_daq
  end

  # WebSocket: Browser senden Basic Auth dort nicht zuverlässig mit → kurzlebiges Token
  scope "/", MabyUiWeb do
    get "/ws", SocketController, :connect
  end

  defp basic_auth(conn, _opts) do
    auth = Application.get_env(:maby_ui, :auth, [])
    conn = Plug.BasicAuth.basic_auth(conn, username: auth[:user], password: auth[:password], realm: "MABY ControlDesk")
    if conn.halted, do: conn, else: Plug.Conn.assign(conn, :user, auth[:user])
  end
end
