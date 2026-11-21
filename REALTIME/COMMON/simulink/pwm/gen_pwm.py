from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder

DEFAULT_FREQUENCY = 1000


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

    box.start(MabySFuncCFuncBuilder("sl_maby_pwm_create")
              .param.uint32("base")
              .param.uint8("channel")
              .param.uint32("frequency")
              .call("maby_pwm_create(base, channel, frequency)"))

    box.output(MabySFuncCFuncBuilder("sl_maby_pwm_write")
               .param.uint32("base")
               .param.uint8("channel")
               .input.double("value")
               .body("""
                   maby_pwm_update(base, channel, value);
               """))

    box.terminate(MabySFuncCFuncBuilder("sl_maby_pwm_destroy")
                  .param.uint32("base")
                  .param.uint8("channel")
                  .body("""
                      maby_pwm_free(base, channel);
                  """))

    builder.add(box)
    return builder.build(ctx.simulink_out("pwm"))
