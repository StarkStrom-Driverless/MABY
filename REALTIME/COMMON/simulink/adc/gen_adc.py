from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder

DEFAULT_PRESCALER = 1


def generate(ctx):
    builder = ctx.builder("maby_adc")
    builder.src_path("BSP/linux/adc")
    builder.sources("maby_adc.c")

    box = MabySFuncBoxBuilder("maby_adc")
    box.header("sl_maby_adc.h")
    box.c_include("maby_adc.h")
    box.pin_dropdown(name="Channel", json=ctx.json("adc.json"))
    box.color("orange")

    box.start(MabySFuncCFuncBuilder("sl_maby_adc_init")
              .param.uint8("core")
              .param.uint8("channel")
              .body(f"""
                  maby_adc_core_init(core, {DEFAULT_PRESCALER});
                  maby_adc_channel_init(core, channel);
              """))

    box.output(MabySFuncCFuncBuilder("sl_maby_adc_read")
               .param.uint8("core")
               .param.uint8("channel")
               .output.uint16("value")
               .body("""
                   maby_adc_core_update(core);
                   maby_adc_channel_update(core, channel, value);
               """))

    box.terminate(MabySFuncCFuncBuilder("sl_maby_adc_destroy")
                  .param.uint8("core")
                  .param.uint8("channel")
                  .body("""
                      maby_adc_channel_destroy(core, channel);
                      maby_adc_core_destroy(core);
                  """))

    builder.add(box)
    return builder.build(ctx.simulink_out("adc"))
