defmodule MabyUiWeb.Router do
  use Phoenix.Router
  import Phoenix.LiveView.Router

  pipeline :auth do
    plug :basic_auth
  end

  pipeline :browser do
    plug :accepts, ["html"]
    plug :fetch_session
    plug :remember_user
    plug :fetch_live_flash
    plug :put_root_layout, html: {MabyUiWeb.Layouts, :root}
    plug :protect_from_forgery
    plug :put_secure_browser_headers
  end

  # Oberfläche (LiveView). Der LiveView-WebSocket prüft den Benutzer aus der Sitzung
  # (MabyUiWeb.LiveAuth), die nur nach erfolgreicher Basic Auth gesetzt wird.
  scope "/", MabyUiWeb do
    pipe_through [:auth, :browser]

    live_session :default, on_mount: [MabyUiWeb.LiveAuth, MabyUiWeb.LiveStatus] do
      live "/", DashboardLive, :index
      live "/d/:id", DashboardLive, :show
      live "/signals", SignalsLive, :index
      live "/params", ParamsLive, :index
    end

    post "/write/unlock", WriteAccessController, :unlock
    post "/write/lock", WriteAccessController, :lock
  end

  pipeline :api_session do
    plug :fetch_session
  end

  # Bisherige Oberfläche (HTML/JS), bis die neue alles kann
  scope "/", MabyUiWeb do
    pipe_through [:auth, :api_session]

    get "/classic", PageController, :index
    get "/a2l/download", A2lController, :download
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

  # WebSocket der bisherigen Oberfläche: Browser senden Basic Auth dort nicht zuverlässig mit → kurzlebiges Token
  scope "/", MabyUiWeb do
    get "/ws", SocketController, :connect
  end

  defp basic_auth(conn, _opts) do
    auth = Application.get_env(:maby_ui, :auth, [])
    conn = Plug.BasicAuth.basic_auth(conn, username: auth[:user], password: auth[:password], realm: "MABY")
    if conn.halted, do: conn, else: Plug.Conn.assign(conn, :user, auth[:user])
  end

  defp remember_user(conn, _opts), do: Plug.Conn.put_session(conn, "user", conn.assigns.user)
end
