from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder

DEFAULT_FREQUENCY = 1000
DEFAULT_MAX_COUNTER = 1000


def generate(ctx):
    builder = ctx.builder("maby_pwm")
    builder.src_path("BSP/linux/pwm")
    builder.sources("maby_pwm.c")

    box = MabySFuncBoxBuilder("maby_pwm")
    box.header("sl_maby_pwm.h")
    box.c_include("maby_pwm.h")
    box.pin_dropdown(name="Channel", json=ctx.json("pwm.json"))
    box.color("orange")
    box.edit("frequency", DEFAULT_FREQUENCY, prompt="Frequency [Hz]", min=1)

    box.start(MabySFuncCFuncBuilder("sl_maby_pwm_init")
              .param.uint8("core")
              .param.uint8("channel")
              .param.uint16("frequency")
              .body(f"""
                  maby_pwm_core_init(core, frequency, {DEFAULT_MAX_COUNTER});
                  maby_pwm_channel_init(core, channel);
              """))

    box.output(MabySFuncCFuncBuilder("sl_maby_pwm_write")
               .param.uint8("core")
               .param.uint8("channel")
               .input.double("value")
               .body("""
                   maby_pwm_core_update(core);
                   maby_pwm_channel_update(core, channel, value);
               """))

    box.terminate(MabySFuncCFuncBuilder("sl_maby_pwm_destroy")
                  .param.uint8("core")
                  .param.uint8("channel")
                  .body("""
                      maby_pwm_channel_destroy(core, channel);
                      maby_pwm_core_destroy(core);
                  """))

    builder.add(box)
    return builder.build(ctx.simulink_out("pwm"))
