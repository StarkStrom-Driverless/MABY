import sys
from pathlib import Path

HERE = Path(__file__).resolve()
sys.path.insert(0, str(HERE.parents[1]))

from maby_sfunc import MabySFuncBoxBuilder, MabySFuncBuilder, MabySFuncCFuncBuilder

builder = MabySFuncBuilder("maby_input")
builder.root(HERE.parents[4])
builder.include("BSP/_build/include",
                "PLAT/_build/include",
                "COMMON/maby_common/_build/include",
                "COMMON/maby_print/_build/include",
                "COMMON/maby_assert/_build/include")
builder.src_path("COMMON/simulink/input",
                 "BSP/linux/input",
                 "PLAT/linux/mem",
                 "BSP/linux/common",
                 "COMMON/maby_print",
                 "BSP/linux/uart")

box = MabySFuncBoxBuilder("maby_input")
box.header("sl_maby_input.h")
box.sources("sl_maby_input.c", "maby_input.c", "maby_mem.c", "maby_common_io.c", "maby_print.c", "maby_uart.c")
box.pin_dropdown(name="Inputs", json="BSP/am263p4/lp/simulink/inputs.json")

box.start(MabySFuncCFuncBuilder("sl_maby_input_create")
          .param.uint8("bank")
          .param.uint8("pin_num"))

box.output(MabySFuncCFuncBuilder("sl_maby_input_read")
           .param.uint8("bank")
           .param.uint8("pin_num")
           .output.bool("state"))

box.terminate(MabySFuncCFuncBuilder("sl_maby_input_destroy")
              .param.uint8("bank")
              .param.uint8("pin_num"))

box.color("green")
builder.add(box)

for path in builder.build("TOOLS/TMP/input/"):
    print(path)
