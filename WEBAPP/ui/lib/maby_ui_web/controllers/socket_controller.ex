defmodule MabyUiWeb.SocketController do
  use Phoenix.Controller, formats: [:json]

  def connect(conn, %{"token" => token}) do
    case Phoenix.Token.verify(MabyUiWeb.Endpoint, "ws", token, max_age: 60) do
      {:ok, user} ->
        conn
        |> WebSockAdapter.upgrade(MabyUiWeb.LiveSocket, %{user: user}, timeout: 60_000)
        |> halt()

      {:error, _} ->
        conn |> put_status(401) |> json(%{detail: "ungültiges Token"})
    end
  end

  def connect(conn, _), do: conn |> put_status(401) |> json(%{detail: "Token fehlt"})
end
