#!/bin/bash
# Kopiert die MATLAB-Header, die der von Simulink erzeugte Code braucht (rtw_continuous.h,
# rtw_solver.h und was diese einbinden), nach TOOLS/SIL/matlab_include/ – für den Linux-Build im
# Container. Auf dem Mac ausführen, nach jedem MATLAB-Update. Nicht ins Git (Lizenz MathWorks).
#   ./copy_matlab_headers.sh [/Applications/MATLAB_R2026a.app]
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
MK="$HERE/../../_BUILD/gen/linux/model_ert_rtw/model.mk"
ROOT=${1:-$(sed -n 's/^MATLAB_ROOT *= *//p' "$MK" 2>/dev/null)}
[ -d "$ROOT/simulink/include" ] || { echo "MATLAB nicht gefunden: '$ROOT' (Pfad als Argument angeben)"; exit 1; }
python3 - "$ROOT" "$HERE/matlab_include" "$HERE/../../_BUILD/gen/linux/model_ert_rtw" <<'PY'
import os, re, shutil, sys
root, out, rtw = sys.argv[1:]
dirs = [os.path.join(root, "simulink", "include"), os.path.join(root, "extern", "include")]
inc = re.compile(r'#\s*include\s*[<"]([^">]+)[">]')
# Start: alle Header, die der generierte Code einbindet und die nicht selbst erzeugt sind
todo = set()
for f in os.listdir(rtw):
    if f.endswith((".c", ".h")):
        todo |= set(inc.findall(open(os.path.join(rtw, f), errors="ignore").read()))
todo -= set(os.listdir(rtw))
os.makedirs(out, exist_ok=True)
done, copied = set(), []
while todo:
    h = todo.pop()
    if h in done:
        continue
    done.add(h)
    src = next((os.path.join(d, h) for d in dirs if os.path.isfile(os.path.join(d, h))), None)
    if src:
        shutil.copy(src, os.path.join(out, h)); copied.append(h)
        todo |= set(inc.findall(open(src, errors="ignore").read()))
print("Kopiert nach", out + ":", ", ".join(sorted(copied)))
PY
