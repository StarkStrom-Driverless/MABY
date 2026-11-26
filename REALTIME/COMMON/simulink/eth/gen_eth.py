import re

from maby_ethfunc import MabyEthFuncBuilder
from maby_sfunc import MabySFuncBoxBuilder, MabySFuncCFuncBuilder

HEADER = "sl_maby_eth.h"

ETH_INCLUDE = (
    "COMMON/shm_orga/_build/include",
    "COMMON/maby_perf_mon/_build/include",
    "COMMON/maby_ring/_build/include",
    "APP/_build/include",
)

_IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def _sl_type(f):
    if f.c_type in ("int64_t", "uint64_t"):
        return "double"
    return f.c_type


def _arg(f):
    return f.name if _IDENT.match(f.name) else f.c_name


def _rx_box(ifc, m):
    IFC = ifc.upper()
    func = MabySFuncCFuncBuilder(f"sl_{ifc}_{m.c_name}_read").output.uint32("timestamp")
    for f in m.fields:
        func.output(_arg(f), _sl_type(f))

    lines = [
        f"#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_{IFC})",
        "const MABY_SHM_ORGA* maby_shm = shm_orga_get();",
        "",
        "if (maby_shm != NULL) {",
        f"    const struct {ifc}_{m.c_name}_decoded_t* maby_msg = &maby_shm->simulink_eth_rx.{ifc}.{m.c_name};",
        "",
        "    *timestamp = maby_msg->timestamp;",
    ]
    lines += [f"    *{_arg(f)} = ({_sl_type(f)})maby_msg->{f.c_name};" for f in m.fields]
    lines += ["    return;", "}", "#endif", "*timestamp = 0;"]
    lines += [f"*{_arg(f)} = 0;" for f in m.fields]
    func.body("\n".join(lines))

    box = MabySFuncBoxBuilder(f"{IFC}_{m.name}")
    box.location(f"{ifc}/rx/")
    box.header(HEADER)
    box.c_include("shm_orga.h")
    box.sample_time(-1)
    box.color("cyan")
    box.output(func)
    return box


def _tx_box(ifc, m):
    IFC = ifc.upper()
    func = MabySFuncCFuncBuilder(f"sl_{ifc}_{m.c_name}_write")
    for f in m.fields:
        func.input(_arg(f), _sl_type(f))

    lines = [
        f"#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_{IFC})",
        "MABY_SHM_ORGA* maby_shm = shm_orga_get();",
        "",
        "if (maby_shm == NULL) {",
        "    return;",
        "}",
        "",
        f"struct {ifc}_{m.c_name}_encoded_t* maby_msg = &maby_shm->simulink_eth_tx.{ifc}.{m.c_name};",
        "uint32_t maby_seq = maby_msg->seq;",
        "",
        "__atomic_store_n(&maby_msg->seq, maby_seq + 1u, __ATOMIC_RELAXED);",
        "__atomic_thread_fence(__ATOMIC_RELEASE);",
        "",
    ]
    lines += [f"maby_msg->{f.c_name} = ({f.c_type}){_arg(f)};" for f in m.fields]
    lines += ["", "__atomic_store_n(&maby_msg->seq, maby_seq + 2u, __ATOMIC_RELEASE);", "#else"]
    lines += [f"(void){_arg(f)};" for f in m.fields]
    lines += ["#endif"]
    func.body("\n".join(lines))

    box = MabySFuncBoxBuilder(f"{IFC}_{m.name}_TX")
    box.location(f"{ifc}/tx/")
    box.header(HEADER)
    box.c_include("shm_orga.h")
    box.sample_time(-1)
    box.color("cyan")
    box.output(func)
    return box


def generate(ctx):
    codec = MabyEthFuncBuilder("eth_codec")
    codec.root(ctx.root)
    codec.json(ctx.json("eth.json"))
    written = codec.build(ctx.eth_dir)

    builder = ctx.builder("maby_eth", bsp=False)
    builder.include(*ETH_INCLUDE, ctx.can_dir, ctx.eth_dir)
    builder.src_path("COMMON/shm_orga")
    builder.sources("shm_orga.c")

    for ifc in codec.resolve():
        for m in ifc.rx:
            builder.add(_rx_box(ifc.name, m))
        for m in ifc.tx:
            builder.add(_tx_box(ifc.name, m))

    return written + builder.build(ctx.simulink_out("eth"))
