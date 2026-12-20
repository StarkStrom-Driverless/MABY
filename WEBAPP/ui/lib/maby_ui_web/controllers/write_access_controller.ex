defmodule MabyUiWeb.WriteAccessController do
  @moduledoc "Schreibrechte freischalten und wieder sperren (Formulare in der Kopfzeile)."
  use Phoenix.Controller, formats: [:html]

  alias MabyUiWeb.WriteAccess

  def unlock(conn, params) do
    case WriteAccess.unlock(conn, params["password"]) do
      {:ok, conn} ->
        conn |> put_flash(:info, "Schreiben freigeschaltet.") |> redirect(to: back(conn))

      :error ->
        conn |> put_flash(:error, "Falsches Passwort – Schreiben bleibt gesperrt.") |> redirect(to: back(conn))
    end
  end

  def lock(conn, _params) do
    conn |> WriteAccess.lock() |> put_flash(:info, "Schreiben wieder gesperrt.") |> redirect(to: back(conn))
  end

  # zurück zur aufrufenden Seite (nur eigene Pfade, kein offener Umleiter)
  defp back(conn) do
    with [ref | _] <- Plug.Conn.get_req_header(conn, "referer"),
         %URI{path: "/" <> _ = path, query: q} <- URI.parse(ref),
         false <- String.starts_with?(path, "//") do
      if q, do: path <> "?" <> q, else: path
    else
      _ -> "/"
    end
  end
end
