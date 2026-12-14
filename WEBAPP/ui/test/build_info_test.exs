defmodule MabyUi.BuildInfoTest do
  use ExUnit.Case, async: true
  alias MabyUi.BuildInfo

  test "Format der Version" do
    assert BuildInfo.format(%{base: "2612.3.1", git: "1a2b3c4"}) == "2612.3.1+1a2b3c4"
    assert BuildInfo.format(%{base: "2612.3.1", git: nil}) == "2612.3.1+nogit"
  end

  test "passt als EPK in XCPlite (31 Zeichen)" do
    assert String.length(BuildInfo.format(%{base: "2699.99.99", git: "1a2b3c4"})) <= 31
  end

  test "Version dieses Builds ist gültiges SemVer" do
    assert {:ok, _} = Version.parse(BuildInfo.version())
  end
end
