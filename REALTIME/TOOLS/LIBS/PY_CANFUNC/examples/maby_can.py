import sys
from pathlib import Path

HERE = Path(__file__).resolve()
sys.path.insert(0, str(HERE.parents[1]))

from maby_canfunc import MabyCanFuncBuilder

builder = MabyCanFuncBuilder("can_codec")
builder.root(HERE.parents[4])
builder.json("BSP/am263p4/lp/simulink/can.json")

for path in builder.build("TOOLS/TMP/can/"):
    print(path)
