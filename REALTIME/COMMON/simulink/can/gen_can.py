import re

from maby_canfunc import MabyCanFuncBuilder
from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder

HEADER = "sl_maby_can.h"

CAN_INCLUDE = (
    "COMMON/shm_orga/_build/include",
    "COMMON/maby_perf_mon/_build/include",
    "COMMON/maby_ring/_build/include",
    "APP/_build/include",
)

_IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def _sl_type(sig):
    if sig.phys or sig.c_type in ("int64_t", "uint64_t"):
        return "double"
    return sig.c_type


def _arg(sig):
    return sig.name if _IDENT.match(sig.name) else sig.c_name


def _rx_box(ch, m):
    CH = ch.upper()
    func = MabySFuncCFuncBuilder(f"sl_{ch}_{m.c_name}_read").output.uint32("timestamp")
    for s in m.signals:
        func.output(_arg(s), _sl_type(s))

    lines = [
        f"#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_{CH})",
        "const MABY_SHM_ORGA* maby_shm = shm_orga_get();",
        "",
        "if (maby_shm != NULL) {",
        f"    const struct {ch}_{m.c_name}_decoded_t* maby_msg = &maby_shm->simulink_can_rx.{ch}.{m.c_name};",
        "",
        "    *timestamp = maby_msg->timestamp;",
    ]
    lines += [f"    *{_arg(s)} = ({_sl_type(s)})maby_msg->{s.c_name};" for s in m.signals]
    lines += ["    return;", "}", "#endif", "*timestamp = 0;"]
    lines += [f"*{_arg(s)} = 0;" for s in m.signals]
    func.body("\n".join(lines))

    box = MabySFuncBoxBuilder(f"{CH}_{m.name}")
    box.location(f"{ch}/rx/")
    box.header(HEADER)
    box.c_include("shm_orga.h")
    box.sample_time(-1)
    box.color("orange")
    box.output(func)
    return box


def _tx_box(ch, m):
    CH = ch.upper()
    func = MabySFuncCFuncBuilder(f"sl_{ch}_{m.c_name}_write")
    for s in m.signals:
        func.input(_arg(s), _sl_type(s))

    lines = [
        f"#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_{CH})",
        "MABY_SHM_ORGA* maby_shm = shm_orga_get();",
        "",
        "if (maby_shm == NULL) {",
        "    return;",
        "}",
        "",
        f"struct {ch}_{m.c_name}_encoded_t* maby_msg = &maby_shm->simulink_can_tx.{ch}.{m.c_name};",
        "uint32_t maby_seq = maby_msg->seq;",
        "",
        "__atomic_store_n(&maby_msg->seq, maby_seq + 1u, __ATOMIC_RELAXED);",
        "__atomic_thread_fence(__ATOMIC_RELEASE);",
        "",
    ]
    lines += [f"maby_msg->{s.c_name} = ({s.c_type}){_arg(s)};" for s in m.signals]
    lines += ["", "__atomic_store_n(&maby_msg->seq, maby_seq + 2u, __ATOMIC_RELEASE);", "#else"]
    lines += [f"(void){_arg(s)};" for s in m.signals]
    lines += ["#endif"]
    func.body("\n".join(lines))

    box = MabySFuncBoxBuilder(f"{CH}_{m.name}_TX")
    box.location(f"{ch}/tx/")
    box.header(HEADER)
    box.c_include("shm_orga.h")
    box.sample_time(-1)
    box.color("orange")
    box.output(func)
    return box


def generate(ctx):
    codec = MabyCanFuncBuilder("can_codec")
    codec.root(ctx.root)
    codec.json(ctx.json("can.json"))
    written = codec.build(ctx.can_dir)

    builder = ctx.builder("maby_can", bsp=False)
    builder.include(*CAN_INCLUDE, ctx.can_dir, ctx.eth_dir)
    builder.src_path("COMMON/shm_orga")
    builder.sources("shm_orga.c")

    for channel in codec.resolve():
        for m in channel.rx:
            builder.add(_rx_box(channel.name, m))
        for m in channel.tx:
            builder.add(_tx_box(channel.name, m))

    return written + builder.build(ctx.simulink_out("can"))
