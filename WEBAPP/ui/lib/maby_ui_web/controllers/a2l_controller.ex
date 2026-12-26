defmodule MabyUiWeb.A2lController do
  @moduledoc "Die gerade geladene A2L herunterladen (z. B. um zu prüfen, welche Datei der Pi benutzt)."
  use Phoenix.Controller, formats: [:html]

  def download(conn, _params) do
    case MabyUiWeb.LiveStatus.safe(fn -> Maby.Device.a2l_info() end) do
      %{path: path} when is_binary(path) ->
        if File.regular?(path),
          do: send_download(conn, {:file, path}, filename: "maby.a2l", content_type: "text/plain"),
          else: send_resp(conn, 404, "A2L-Datei fehlt")

      _ ->
        send_resp(conn, 503, "Kein Steuergerät-Prozess")
    end
  end
end
