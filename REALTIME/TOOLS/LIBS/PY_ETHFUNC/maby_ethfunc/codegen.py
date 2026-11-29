import subprocess
import sys
from pathlib import Path

from .model import MabyEthFuncError, camel


def frame_type(iface, direction):
    return f"Maby{camel(iface)}{camel(direction)}Frame"


def frame_proto(iface, direction):
    return f"{iface}_{direction}_frame.proto"


def wrapper_proto(iface, direction, proto, package, msgs):
    T = frame_type(iface, direction)
    prefix = f".{package}" if package else ""
    out = [
        'syntax = "proto3";',
        "",
        f'import "{proto.name}";',
        "",
        f"message {T} {{",
        "    oneof msg {",
    ]
    out += [f"        {prefix}.{m.name} {m.c_name} = {m.tag};" for m in msgs]
    out += ["    }", "}", ""]
    return "\n".join(out)


def nanopb_generator():
    try:
        import nanopb
    except ImportError:
        raise MabyEthFuncError("nanopb nicht installiert (pip install --user nanopb)") from None
    gen = Path(nanopb.__file__).parent / "generator" / "nanopb_generator.py"
    if not gen.is_file():
        raise MabyEthFuncError(f"{gen} nicht gefunden")
    return gen


def run_nanopb(out, includes, protos):
    cmd = [sys.executable, str(nanopb_generator()), "-q", "-D", str(out)]
    for inc in includes:
        cmd += ["-I", str(inc)]
    cmd += [str(p) for p in protos]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise MabyEthFuncError(f"nanopb fehlgeschlagen:\n{(res.stderr or res.stdout).strip()}")


def _field_decl(f):
    return f"    {f.c_type} {f.c_name};"


def iface_defs(lib, iface, rx, tx):
    I = iface.upper()
    L = lib.upper()
    out = [
        f"#define {L}_{I}_AVAILABLE (1)",
        f"#define {I}_RX_COUNT ({len(rx)}u)",
        f"#define {I}_TX_COUNT ({len(tx)}u)",
        f"#define {I}_DECODE_OK (0)",
        f"#define {I}_DECODE_UNKNOWN_ID (-1)",
        f"#define {I}_DECODE_BAD_DATA (-2)",
        f"#define {I}_ENCODE_OK (0)",
        f"#define {I}_ENCODE_BAD_LENGTH (-1)",
    ]
    out += [f'#define {I}_{m.c_name.upper()}_NAME "{m.name}"' for m in rx + tx]
    return "\n".join(out)


def iface_decls(iface, rx, tx):
    out = []
    for m in rx:
        out.append(f"struct {iface}_{m.c_name}_decoded_t {{")
        out.append("    uint32_t timestamp;")
        out += [_field_decl(f) for f in m.fields]
        out.append("};")
        out.append("")
    out.append(f"struct {iface}_msgs_t {{")
    out += [f"    struct {iface}_{m.c_name}_decoded_t {m.c_name};" for m in rx] or ["    uint8_t reserved;"]
    out.append("};")
    out.append("")
    for m in tx:
        out.append(f"struct {iface}_{m.c_name}_encoded_t {{")
        out += ["    uint32_t seq;", "    uint32_t ack;", "    uint32_t overrun;"]
        out += [_field_decl(f) for f in m.fields]
        out.append("};")
        out.append("")
    out.append(f"struct {iface}_tx_msgs_t {{")
    out += [f"    struct {iface}_{m.c_name}_encoded_t {m.c_name};" for m in tx] or ["    uint8_t reserved;"]
    out.append("};")
    out.append("")
    out.append(f"int {iface}_decode(const uint8_t *data, uint32_t len, uint32_t timestamp, "
               f"struct {iface}_msgs_t *msgs);")
    for m in tx:
        out.append(f"int {iface}_encode_{m.c_name}(const struct {iface}_{m.c_name}_encoded_t *in, "
                   f"uint8_t *data, uint32_t max_len, uint32_t *len);")
    out.append(f"int {iface}_encode_pending(struct {iface}_tx_msgs_t *tx, void *ctx, uint32_t *lost);")
    return "\n".join(out)


def common_decls(ifaces):
    out = ["struct eth_rx_msgs_t {"]
    out += [f"    struct {i}_msgs_t {i};" for i in ifaces]
    out += ["};", "", "struct eth_tx_msgs_t {"]
    out += [f"    struct {i}_tx_msgs_t {i};" for i in ifaces]
    out += ["};"]
    return "\n".join(out)


def iface_includes(iface, rx, tx):
    out = []
    if rx:
        out.append(f'#include "{iface}_rx_frame.pb.h"')
    if tx:
        out.append(f'#include "{iface}_tx_frame.pb.h"')
    return out


def iface_source(iface, rx, tx):
    I = iface.upper()
    RT = frame_type(iface, "rx")
    TT = frame_type(iface, "tx")
    out = []

    out.append(f"int {iface}_decode(const uint8_t *data, uint32_t len, uint32_t timestamp, "
               f"struct {iface}_msgs_t *msgs)")
    out.append("{")
    if not rx:
        out += ["    (void)data;", "    (void)len;", "    (void)timestamp;", "    (void)msgs;",
                f"    return {I}_DECODE_UNKNOWN_ID;"]
    else:
        out += [
            f"    {RT} frame = {RT}_init_zero;",
            "    pb_istream_t stream = pb_istream_from_buffer(data, len);",
            "",
            f"    if (!pb_decode(&stream, {RT}_fields, &frame)) {{",
            f"        return {I}_DECODE_BAD_DATA;",
            "    }",
            "",
            "    switch (frame.which_msg) {",
        ]
        for m in rx:
            out.append(f"    case {RT}_{m.c_name}_tag:")
            out.append(f"        msgs->{m.c_name}.timestamp = timestamp;")
            for f in m.fields:
                out.append(f"        msgs->{m.c_name}.{f.c_name} = frame.msg.{m.c_name}.{f.path};")
            out.append(f"        return {I}_DECODE_OK;")
        out += ["    default:", f"        return {I}_DECODE_UNKNOWN_ID;", "    }"]
    out.append("}")
    out.append("")

    for m in tx:
        out.append(f"int {iface}_encode_{m.c_name}(const struct {iface}_{m.c_name}_encoded_t *in, "
                   f"uint8_t *data, uint32_t max_len, uint32_t *len)")
        out.append("{")
        out.append(f"    {TT} frame = {TT}_init_zero;")
        out.append("    pb_ostream_t stream = pb_ostream_from_buffer(data, max_len);")
        out.append("")
        out.append(f"    frame.which_msg = {TT}_{m.c_name}_tag;")
        has = []
        for f in m.fields:
            has += [h for h in f.has if h not in has]
        out += [f"    frame.msg.{m.c_name}.{h} = true;" for h in has]
        out += [f"    frame.msg.{m.c_name}.{f.path} = in->{f.c_name};" for f in m.fields]
        out += [
            "",
            f"    if (!pb_encode(&stream, {TT}_fields, &frame)) {{",
            f"        return {I}_ENCODE_BAD_LENGTH;",
            "    }",
            "",
            "    *len = (uint32_t)stream.bytes_written;",
            f"    return {I}_ENCODE_OK;",
            "}",
            "",
        ]

    out.append(f"int {iface}_encode_pending(struct {iface}_tx_msgs_t *tx, void *ctx, uint32_t *lost)")
    out.append("{")
    out.append("    int sent = 0;")
    if not tx:
        out += ["    (void)tx;", "    (void)ctx;", "    (void)lost;"]
    else:
        out += [
            "    uint32_t seq;",
            "    MABY_UDP_BUFFER *buffer = maby_udp_tx_buffer(ctx);",
            "",
            "    if (buffer == NULL) {",
            "        return -1;",
            "    }",
        ]
    for m in tx:
        mn = m.c_name
        out += [
            "",
            f"    seq = __atomic_load_n(&tx->{mn}.seq, __ATOMIC_ACQUIRE);",
            f"    if (seq != tx->{mn}.ack && (seq & 1u) == 0) {{",
            f"        struct {iface}_{mn}_encoded_t snap;",
            "",
            "        memcpy(&snap, &tx->" + mn + ", sizeof(snap));",
            "        __atomic_thread_fence(__ATOMIC_ACQUIRE);",
            f"        if (__atomic_load_n(&tx->{mn}.seq, __ATOMIC_RELAXED) == seq &&",
            f"            {iface}_encode_{mn}(&snap, buffer->data, buffer->max_len, &buffer->len) == {I}_ENCODE_OK &&",
            "            maby_udp_sendto(ctx) == MABY_OK) {",
            f"            uint32_t missed = (seq - tx->{mn}.ack) / 2u - 1u;",
            "",
            "            if (missed != 0) {",
            f"                tx->{mn}.overrun += missed;",
            "                if (lost != NULL) {",
            "                    *lost += missed;",
            "                }",
            "            }",
            f"            __atomic_store_n(&tx->{mn}.ack, seq, __ATOMIC_RELEASE);",
            "            sent++;",
            "        }",
            "    }",
        ]
    out.append("")
    out.append("    return sent;")
    out.append("}")
    return "\n".join(out)
