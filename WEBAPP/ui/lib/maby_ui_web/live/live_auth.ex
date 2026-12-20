defmodule MabyUiWeb.LiveAuth do
  @moduledoc """
  Zugang für LiveViews: Die Seite selbst ist per Basic Auth geschützt (Router); dabei legt der
  Router den Benutzer in der Sitzung ab. Der LiveView-WebSocket (ohne Basic Auth) übernimmt ihn
  von dort – ohne gültige Sitzung kein Zugriff.
  """
  import Phoenix.Component, only: [assign: 3]

  def on_mount(:default, _params, %{"user" => user} = session, socket) when is_binary(user) do
    until = session[MabyUiWeb.WriteAccess.session_key()]
    {:cont, socket |> assign(:user, user) |> assign(:writer_until, until)}
  end

  def on_mount(:default, _params, _session, socket),
    do: {:halt, Phoenix.LiveView.redirect(socket, to: "/")}
end
