from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder


def generate(ctx):
    builder = ctx.builder("maby_input")
    builder.src_path("BSP/linux/input")

    box = MabySFuncBoxBuilder("maby_input")
    box.header("sl_maby_input.h")
    box.c_include("maby_input.h")
    box.sources("maby_input.c")
    box.pin_dropdown(name="Pin", json=ctx.json("inputs.json"))
    box.color("orange")

    box.start(MabySFuncCFuncBuilder("sl_maby_input_create")
              .param.uint8("bank")
              .param.uint8("pin_num")
              .param.uint8("pull")
              .call("maby_input_create(GPIO(bank, pin_num), (MABY_INPUT_PULL)pull)"))

    box.output(MabySFuncCFuncBuilder("sl_maby_input_read")
               .param.uint8("bank")
               .param.uint8("pin_num")
               .output.bool("state")
               .call("maby_input_read(GPIO(bank, pin_num), state)"))

    box.terminate(MabySFuncCFuncBuilder("sl_maby_input_destroy")
                  .param.uint8("bank")
                  .param.uint8("pin_num")
                  .call("maby_input_destroy(GPIO(bank, pin_num))"))

    builder.add(box)
    return builder.build(ctx.simulink_out("input"))
