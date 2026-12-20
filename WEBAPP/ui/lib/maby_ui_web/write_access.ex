defmodule MabyUiWeb.WriteAccess do
  @moduledoc """
  Schreibschutz (F-UI-08): Ansehen darf jeder mit Zugang (Basic Auth), Parameter schreiben
  und im Flash speichern erst nach Freischalten mit einem eigenen Passwort
  (`config :maby_ui, :write_access, password: …, minutes: …`). So ändert niemand
  versehentlich LIVE einen Wert.

  Die Freischaltung gilt pro Browser und liegt als Ablaufzeit (Unix-Sekunden) in der signierten
  Sitzung (`"writer_until"`); sie lässt sich also nicht fälschen und endet von selbst.
  """
  import Plug.Conn

  @key "writer_until"

  def session_key, do: @key

  @doc "Ist die Freischaltung (Ablaufzeit aus der Sitzung) noch gültig?"
  def allowed?(until) when is_integer(until), do: System.os_time(:second) < until
  def allowed?(_), do: false

  @doc "Restzeit in Minuten (aufgerundet) oder 0."
  def minutes_left(until) when is_integer(until),
    do: max(0, div(until - System.os_time(:second) + 59, 60))

  def minutes_left(_), do: 0

  @doc "Passwort prüfen; bei Erfolg die Sitzung freischalten."
  def unlock(conn, password) do
    cfg = Application.get_env(:maby_ui, :write_access, [])
    expected = cfg[:password] || ""

    if expected != "" and is_binary(password) and Plug.Crypto.secure_compare(password, expected) do
      {:ok, put_session(conn, @key, System.os_time(:second) + 60 * (cfg[:minutes] || 480))}
    else
      :error
    end
  end

  def lock(conn), do: delete_session(conn, @key)

  @doc "Für REST: freigeschaltet? (Sitzung muss geladen sein)"
  def conn_allowed?(conn), do: allowed?(get_session(conn, @key))
end
