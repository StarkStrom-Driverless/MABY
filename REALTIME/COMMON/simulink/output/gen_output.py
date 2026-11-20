from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder


def generate(ctx):
    builder = ctx.builder("maby_output")
    builder.src_path("BSP/linux/output")

    box = MabySFuncBoxBuilder("maby_output")
    box.header("sl_maby_output.h")
    box.c_include("maby_output.h")
    box.sources("maby_output.c")
    box.pin_dropdown(name="Pin", json=ctx.json("outputs.json"))
    box.color("orange")

    box.start(MabySFuncCFuncBuilder("sl_maby_output_create")
              .param.uint8("bank")
              .param.uint8("pin_num")
              .call("maby_output_create(GPIO(bank, pin_num))"))

    box.output(MabySFuncCFuncBuilder("sl_maby_output_write")
               .param.uint8("bank")
               .param.uint8("pin_num")
               .input.bool("state")
               .call("maby_output_write(GPIO(bank, pin_num), state)"))

    box.terminate(MabySFuncCFuncBuilder("sl_maby_output_destroy")
                  .param.uint8("bank")
                  .param.uint8("pin_num")
                  .call("maby_output_destroy(GPIO(bank, pin_num))"))

    builder.add(box)
    return builder.build(ctx.simulink_out("output"))
