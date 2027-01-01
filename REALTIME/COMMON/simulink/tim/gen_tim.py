from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder


def generate(ctx):
    builder = ctx.builder("maby_tim")
    builder.src_path("BSP/linux/tim")
    builder.sources("maby_tim.c")

    box = MabySFuncBoxBuilder("maby_tim")
    box.header("sl_maby_tim.h")
    box.c_include("maby_tim.h")
    box.sample_time(-1)
    box.color("orange")

    box.output(MabySFuncCFuncBuilder("sl_maby_tim_get")
               .output.uint32("timestamp")
               .body("*timestamp = (uint32_t)maby_tim_get();"))

    builder.add(box)
    return builder.build(ctx.simulink_out("tim"))
