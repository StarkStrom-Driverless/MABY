defmodule MabyUiWeb.PageController do
  use Phoenix.Controller, formats: [:html]

  def index(conn, _params) do
    conn
    |> Plug.Conn.put_resp_content_type("text/html")
    |> Plug.Conn.send_file(200, Application.app_dir(:maby_ui, "priv/static/index.html"))
  end
end
