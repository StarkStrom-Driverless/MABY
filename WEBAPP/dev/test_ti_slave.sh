#!/bin/sh
# Integrationstest von core gegen den echten XCP-Slave mit Simulink-Modell (UDP statt vcan).
#   ./test_ti_slave.sh   (Linux mit gcc, cmake, python3, gdb, Elixir)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
export WORK=${WORK:-/tmp/maby_sil_udp}
"$HERE/../../REALTIME/TOOLS/SIL/build_udp.sh"
cd "$HERE/../core" && MABY_TI_SLAVE="$WORK/REALTIME" mix test test/ti_slave_test.exs
