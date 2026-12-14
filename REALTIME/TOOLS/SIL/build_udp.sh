#!/bin/sh
# Baut den XCP-Slave mit UDP-Testtreiber statt SocketCAN – für Linux ohne vcan (z. B. CI).
# Ergebnis: $WORK/REALTIME/_BUILD/linux/{model,can,eth} und maby.a2l (Adressen aus der ELF).
#   ./build_udp.sh   (Linux mit gcc, cmake, python3, gdb; vorher copy_matlab_headers.sh auf dem Mac)
# Kanal n: Slave lauscht auf UDP BASE+n, sendet an BASE+100+n (BASE = MABY_UDP_CAN_BASE, 29700).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
RT=$(cd "$HERE/../.." && pwd)
WORK=${WORK:-/tmp/maby_sil_udp}
rm -rf "$WORK" && mkdir -p "$WORK/REALTIME"
tar -C "$RT" --exclude=./_BUILD/linux --exclude=./_BUILD/am263p4 --exclude='*/.venv' --exclude=./TOOLS/SIL/matlab_include -cf - . | tar -C "$WORK/REALTIME" -xf -
cd "$WORK/REALTIME"
test -f _BUILD/model_ert_rtw/model.c || { echo "Kein Modellcode (MATLAB: build_libs, model_build)"; exit 1; }
for k in can_ll canfd_ll; do
  python3 "$HERE/test_udp/make_udp_ll.py" BSP/linux/$k/maby_$k.c
  cp "$HERE/test_udp/udp_ll.inc" BSP/linux/$k/
done
python3 "$HERE/patches/fix_axsdd_daq_base.py" COMMON/maby_xcp/xcplite/xcplite.c
mkdir -p "$WORK/matlab/simulink" && cp -r "$HERE/matlab_include" "$WORK/matlab/simulink/include"
cmake -S . -B _BUILD/linux -DTGTSYS=linux -DMATLAB_ROOT="$WORK/matlab" >/dev/null && cmake --build _BUILD/linux -j
python3 "$HERE/fill_a2l.py" _BUILD/linux/model _BUILD/model_ert_rtw/model.a2l _BUILD/linux/maby.a2l
echo "Fertig: $WORK/REALTIME"
