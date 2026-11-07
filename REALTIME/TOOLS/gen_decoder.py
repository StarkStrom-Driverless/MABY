#!/usr/bin/env python3
"""Erzeugt aus einer DBC den kompletten C-Code in einem Schritt.

Stufe 1: cantools-C-Code (<name>.h/.c mit Roh-Structs und *_unpack/*_decode),
         entspricht `cantools generate_c_source`.
Stufe 2: Decoder-Schicht darueber (<name>_decoded.h/.c).

Aufruf: gen_decoder.py vcan0.dbc [-o gen] [-n vcan0]
Ausgabe: <out>/<name>.[ch] und <out>/<name>_decoded.[ch]

Sender-Zuordnung (--node, Standard MABY): Nachrichten, deren Sender (BO_-Zeile bzw. BO_TX_BU_) den
Knoten enthaelt, werden als TX erzeugt (<name>_encoded.[ch], Schreiben ueber Shared Memory + encode),
alle anderen als RX (<name>_decoded.[ch]).

Ordner-Modus: gen_decoder.py <ordner> [-o gen] [-c 6]
  Ausgabe: <out>/can_decode/ (C-Code, can_config.h) und <out>/simulink/ (S-Function-Bloecke, siehe gen_simulink.py)
  Der Ordner enthaelt die DBCs can0.dbc, can1.dbc, ... (Name zwingend can<N>.dbc).
  Je DBC entstehen can<N>.[ch] und can<N>_decoded.[ch], zusaetzlich can_config.h mit
  den Headern aller Kanaele can0..can<channels-1>. Kanaele ohne DBC bekommen can<N>_decoded.h /
  can<N>_encoded.h mit leeren Structs (struct can<N>_msgs_t / can<N>_tx_msgs_t), damit es die Typen
  immer gibt. Welche davon im Shared Memory liegen, entscheidet COMMON/shm_orga/shm_orga.h ueber
  TGTSYS_CONFIG_CAN<N> (APP/_build/include/tgtsys_<system>.h). Kanaele ohne DBC mit DECODE/ENCODE
  erzeugen einen #error.
"""
import argparse
import re
import sys
from pathlib import Path

import cantools
from cantools.database.can.c_source import generate as generate_c_source
from cantools.subparsers.generate_c_source import camel_to_snake_case


# Signalnamen, die als C-Member nicht gehen (Schluesselwoerter) oder mit eigenen Membern kollidieren.
RESERVED = {"auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum",
            "extern", "float", "for", "goto", "if", "inline", "int", "long", "register", "restrict", "return",
            "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void",
            "volatile", "while", "bool", "true", "false", "NULL",
            "timestamp", "seq", "ack", "overrun"}  # timestamp: RX-Struct; seq/ack/overrun: TX-Struct


def load_db(path):
    """DBC laden; Signalnamen aus RESERVED bekommen ein '_' angehaengt (z.B. switch -> switch_)."""
    db = cantools.database.load_file(path)
    for m in db.messages:
        renamed = False
        for sg in m.signals:
            if sg.name.lower() in RESERVED or sg.name in RESERVED:
                sg.name += "_"
                renamed = True
        if renamed:
            m.refresh()
    return db


def generate_channel(dbc, out_dir, name, node, only=None):
    """Erzeugt <name>.[ch], <name>_decoded.[ch] und <name>_encoded.[ch] aus einer DBC.
    only: Menge von Nachrichtennamen, fuer die erzeugt wird (None: alle).
    Gibt (Anzahl RX, Anzahl TX) zurueck."""
    dbc, out_dir = str(dbc), Path(out_dir)
    db = load_db(dbc)
    if only is not None:
        db = cantools.database.can.Database(messages=[m for m in db.messages if m.name in only],
                                            nodes=db.nodes, strict=False)
    all_msgs = [m for m in db.messages if m.length > 0]  # Vector__INDEPENDENT_SIG_MSG hat Laenge 0
    tx_msgs = [m for m in all_msgs if node in m.senders]
    msgs = [m for m in all_msgs if node not in m.senders]  # RX: alles, was nicht von uns kommt
    
    NAME = name.upper()


    def snake(s):
        return camel_to_snake_case(s)


    def c_type(sig):
        """Typ des dekodierten Signals: Integer bleibt Integer, skalierte/Float-Signale -> phys_t."""
        if sig.is_float or sig.scale != 1 or sig.offset != 0:
            return f"{name}_phys_t"
        if sig.length == 1 and not sig.is_signed:
            return "bool"
        bits = next(b for b in (8, 16, 32, 64) if sig.length <= b)
        return f"{'int' if sig.is_signed else 'uint'}{bits}_t"


    def is_direct(sig):
        return not (sig.scale != 1 or sig.offset != 0)


    h = [f"""/* AUTOMATISCH ERZEUGT von gen_decoder.py aus {Path(dbc).name} - nicht von Hand aendern. */
    #ifndef {NAME}_DECODED_H
    #define {NAME}_DECODED_H

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

    #ifdef __cplusplus
    extern "C" {{
    #endif

    /* Datentyp fuer skalierte (physikalische) Signale. Mit -D{NAME}_PHYS_FLOAT -> float. */
    #ifdef {NAME}_PHYS_FLOAT
    typedef float {name}_phys_t;
    #else
    typedef double {name}_phys_t;
    #endif

    /* Rohframe fuer CAN und CAN FD: klassische Frames haben len <= 8 und flags = 0.
     * Layout identisch zu MABY_CANFD_FRAME (maby_common_can.h). */
    #define {NAME}_RAW_MAX_LEN  (64u)
    struct {name}_raw_frame_t {{
        uint32_t id;        /* CAN-ID (ohne Extended-Flag) */
        uint8_t len;        /* Laenge der Nutzdaten in Bytes */
        uint8_t flags;      /* CAN FD: BRS (0x01), ESI (0x02) */
        uint8_t data[{NAME}_RAW_MAX_LEN];
        uint32_t timestamp; /* Empfangszeitpunkt, Einheit bestimmt der Aufrufer (z.B. ms) */
    }};

    /* Rueckgabewerte von decode */
    #define {NAME}_DECODE_OK          (0)
    #define {NAME}_DECODE_UNKNOWN_ID  (-1)  /* ID nicht in der DBC */
    #define {NAME}_DECODE_BAD_LENGTH  (-2)  /* Frame zu kurz fuer diese Nachricht */
    """]

    for m in msgs:
        mn = snake(m.name)
        h.append(f"/* {m.name} (0x{m.frame_id:X}, {m.length} Byte) */")
        h.append(f"struct {name}_{mn}_decoded_t {{")
        h.append("    uint32_t timestamp; /* 0 = noch nie empfangen */")
        for s in m.signals:
            unit = f" [{s.unit}]" if s.unit else ""
            h.append(f"    {c_type(s)} {snake(s.name)};{'  /*' + unit + ' */' if unit else ''}")
        h.append("};\n")

    h.append("/* Container fuer alle Nachrichten - einmal anlegen (z.B. static), decode schreibt hinein. */")
    h.append(f"struct {name}_msgs_t {{")
    for m in msgs:
        mn = snake(m.name)
        h.append(f"    struct {name}_{mn}_decoded_t {mn};")
    if not msgs:
        h.append("    uint8_t reserved;  /* keine RX-Nachrichten */")
    h.append("};\n")

    h.append("/* Je Nachricht: dekodiert den Frame in *out. */")
    for m in msgs:
        mn = snake(m.name)
        h.append(f"int {name}_decode_{mn}(const struct {name}_raw_frame_t *frame,\n"
                 f"{' ' * (len(name) + len(mn) + 12)}struct {name}_{mn}_decoded_t *out);")

    h.append(f"""
    /* Dekodiert einen beliebigen Frame: waehlt per ID die passende Funktion und schreibt in das
     * passende Member von *msgs. Gibt {NAME}_DECODE_* zurueck. */
    int {name}_decode(const struct {name}_raw_frame_t *frame, struct {name}_msgs_t *msgs);

    #ifdef __cplusplus
    }}
    #endif

    #endif /* {NAME}_DECODED_H */""")

    c = [f"""/* AUTOMATISCH ERZEUGT von gen_decoder.py aus {Path(dbc).name} - nicht von Hand aendern. */
    #include "{name}_decoded.h"
    #include "{name}.h"
    """]

    for m in msgs:
        mn = snake(m.name)
        c.append(f"int {name}_decode_{mn}(const struct {name}_raw_frame_t *frame,\n"
                 f"{' ' * (len(name) + len(mn) + 12)}struct {name}_{mn}_decoded_t *out)\n{{")
        c.append(f"    struct {name}_{mn}_t raw;\n")
        c.append(f"    if ({name}_{mn}_unpack(&raw, frame->data, frame->len) != 0) {{")
        c.append(f"        return {NAME}_DECODE_BAD_LENGTH;\n    }}\n")
        c.append("    out->timestamp = frame->timestamp;")
        for s in m.signals:
            sn = snake(s.name)
            if is_direct(s):
                c.append(f"    out->{sn} = raw.{sn};")
            else:
                c.append(f"    out->{sn} = {name}_{mn}_{sn}_decode(raw.{sn});")
        c.append(f"    return {NAME}_DECODE_OK;\n}}\n")

    c.append(f"int {name}_decode(const struct {name}_raw_frame_t *frame, struct {name}_msgs_t *msgs)\n{{")
    c.append("    switch (frame->id) {")
    for m in msgs:
        mn = snake(m.name)
        c.append(f"    case {NAME}_{mn.upper()}_FRAME_ID:\n"
                 f"        return {name}_decode_{mn}(frame, &msgs->{mn});")
    c.append(f"    default:\n        return {NAME}_DECODE_UNKNOWN_ID;\n    }}\n}}")

    # Stufe 3: Encoder-Schicht fuer die eigenen (TX-)Nachrichten
    n_tx = max(len(tx_msgs), 1)
    eh = [f"""/* AUTOMATISCH ERZEUGT von gen_decoder.py aus {Path(dbc).name} (Sender: {node}) - nicht von Hand aendern. */
    #ifndef {NAME}_ENCODED_H
    #define {NAME}_ENCODED_H

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

    #include "{name}_decoded.h"

    #ifdef __cplusplus
    extern "C" {{
    #endif

    /* Rueckgabewerte von encode */
    #define {NAME}_ENCODE_OK          (0)
    #define {NAME}_ENCODE_BAD_LENGTH  (-1)  /* pack fehlgeschlagen */

    /* Anzahl der TX-Nachrichten dieses Kanals */
    #define {NAME}_TX_COUNT {len(tx_msgs)}

    /* Bei frame->id steht Bit 31 fuer Extended (SocketCAN-Konvention). */
    """]
    for m in tx_msgs:
        mn = snake(m.name)
        eh.append(f"/* {m.name} (0x{m.frame_id:X}, {m.length} Byte) - Sender {', '.join(m.senders)} */")
        eh.append(f"struct {name}_{mn}_encoded_t {{")
        eh.append("    uint32_t seq;       /* Seqlock-Zaehler (nur Modell schreibt): ungerade = Schreiber aktiv, +2 je Schritt */")
        eh.append("    uint32_t ack;       /* zuletzt gesendeter seq (nur can-Prozess schreibt): seq != ack = neu zu senden */")
        eh.append("    uint32_t overrun;   /* Modellschritte, die der can-Prozess verpasst hat (nur can-Prozess schreibt) */")
        for s in m.signals:
            unit = f" [{s.unit}]" if s.unit else ""
            eh.append(f"    {c_type(s)} {snake(s.name)};{'  /*' + unit + ' */' if unit else ''}")
        eh.append("};\n")

    eh.append("/* Container fuer alle TX-Nachrichten - liegt im Shared Memory, das Modell schreibt hinein. */")
    eh.append(f"struct {name}_tx_msgs_t {{")
    for m in tx_msgs:
        eh.append(f"    struct {name}_{snake(m.name)}_encoded_t {snake(m.name)};")
    if not tx_msgs:
        eh.append("    uint8_t reserved;  /* keine TX-Nachrichten */")
    eh.append("};\n")
    eh.append("/* Je Nachricht: kodiert *in in einen Rohframe. */")
    for m in tx_msgs:
        mn = snake(m.name)
        eh.append(f"int {name}_encode_{mn}(const struct {name}_{mn}_encoded_t *in,\n"
                  f"{' ' * (len(name) + len(mn) + 12)}struct {name}_raw_frame_t *frame);")
    eh.append(f"""
    /* Sendet jede TX-Nachricht, deren seq != ack ist (ueber maby_can_ll_write_frame auf ctx = CAN-Handle
     * des Treibers) und setzt danach ack = seq.
     * Gibt die Anzahl gesendeter Frames zurueck. Nachrichten, die gerade geschrieben werden oder deren
     * Senden fehlschlaegt, bleiben pending und kommen beim naechsten Aufruf dran.
     * Hat das Modell zwischen zwei Aufrufen mehrfach geschrieben, gehen die Zwischenstaende verloren:
     * je Nachricht wird overrun erhoeht, *lost (falls != NULL) um die Summe dieses Aufrufs. */
    int {name}_encode_pending(struct {name}_tx_msgs_t *tx, void *ctx, uint32_t *lost);

    #ifdef __cplusplus
    }}
    #endif

    #endif /* {NAME}_ENCODED_H */""")

    ec = [f"""/* AUTOMATISCH ERZEUGT von gen_decoder.py aus {Path(dbc).name} (Sender: {node}) - nicht von Hand aendern. */
    #include "{name}_encoded.h"
    #include "{name}.h"
    #include "maby_can_ll.h"

    #include <string.h>

    /* Sendet einen Frame ueber den CAN-Treiber (ctx = Treiber-Handle). Rueckgabe 0 = gesendet. */
    static int {name}_send(const struct {name}_raw_frame_t *frame, void *ctx)
    {{
        MABY_CAN_FRAME out;

        if (frame->len > sizeof(out.data)) {{
            return -1;
        }}

        out.id = frame->id;
        out.len = frame->len;
        memcpy(out.data, frame->data, frame->len);
        out.timestamp = frame->timestamp;

        return maby_can_ll_write_frame(ctx, &out) == MABY_OK ? 0 : -1;
    }}
    """]
    for m in tx_msgs:
        mn = snake(m.name)
        MN = f"{NAME}_{mn.upper()}"
        ec.append(f"int {name}_encode_{mn}(const struct {name}_{mn}_encoded_t *in,\n"
                  f"{' ' * (len(name) + len(mn) + 12)}struct {name}_raw_frame_t *frame)\n{{")
        ec.append(f"    struct {name}_{mn}_t raw;\n")
        ec.append("    memset(&raw, 0, sizeof(raw));")
        for s in m.signals:
            sn = snake(s.name)
            if is_direct(s):
                ec.append(f"    raw.{sn} = in->{sn};")
            else:
                ec.append(f"    raw.{sn} = {name}_{mn}_{sn}_encode(in->{sn});")
        ec.append("")
        ec.append("    memset(frame, 0, sizeof(*frame));")
        ec.append(f"    if ({name}_{mn}_pack(frame->data, &raw, sizeof(frame->data)) < 0) {{")
        ec.append(f"        return {NAME}_ENCODE_BAD_LENGTH;\n    }}\n")
        ec.append(f"    frame->id = {MN}_FRAME_ID | ({MN}_IS_EXTENDED ? 0x80000000u : 0u);")
        ec.append(f"    frame->len = {MN}_LENGTH;")
        ec.append(f"    return {NAME}_ENCODE_OK;\n}}\n")

    ec.append(f"int {name}_encode_pending(struct {name}_tx_msgs_t *tx, void *ctx,\n"
              f"                          uint32_t *lost)\n{{")
    ec.append("    int sent = 0;")
    ec.append("    uint32_t seq;")
    ec.append("    struct {name}_raw_frame_t frame;".replace("{name}", name))
    if not tx_msgs:
        ec.append(f"    (void)tx; (void)ctx; (void)lost; (void)seq; (void)frame; (void){name}_send;")
    for i, m in enumerate(tx_msgs):
        mn = snake(m.name)
        ec.append(f"""
        seq = __atomic_load_n(&tx->{mn}.seq, __ATOMIC_ACQUIRE);
        if (seq != tx->{mn}.ack && (seq & 1u) == 0) {{
            struct {name}_{mn}_encoded_t snap;

            memcpy(&snap, &tx->{mn}, sizeof(snap));
            __atomic_thread_fence(__ATOMIC_ACQUIRE);
            if (__atomic_load_n(&tx->{mn}.seq, __ATOMIC_RELAXED) == seq &&
                {name}_encode_{mn}(&snap, &frame) == {NAME}_ENCODE_OK &&
                {name}_send(&frame, ctx) == 0) {{
                uint32_t missed = (seq - tx->{mn}.ack) / 2u - 1u;  /* Schritte ohne eigenen Frame */

                if (missed != 0) {{
                    tx->{mn}.overrun += missed;
                    if (lost != NULL) *lost += missed;
                }}
                __atomic_store_n(&tx->{mn}.ack, seq, __ATOMIC_RELEASE);
                sent++;
            }}
        }}""")
    ec.append("\n    return sent;\n}")

    out_dir.mkdir(parents=True, exist_ok=True)

    # Stufe 1: cantools-Code (wie `cantools generate_c_source -o <out> <dbc>`)
    raw_h, raw_c, _, _ = generate_c_source(db, name, f"{name}.h", f"{name}.c", f"{name}_fuzzer.c")
    (out_dir / f"{name}.h").write_text(raw_h)
    (out_dir / f"{name}.c").write_text(raw_c)

    (out_dir / f"{name}_decoded.h").write_text("\n".join(h) + "\n")
    (out_dir / f"{name}_decoded.c").write_text("\n".join(c) + "\n")
    (out_dir / f"{name}_encoded.h").write_text("\n".join(eh) + "\n")
    (out_dir / f"{name}_encoded.c").write_text("\n".join(ec) + "\n")
    return len(msgs), len(tx_msgs)


def write_empty_channel(dec_dir, name):
    """<name>_decoded.h / <name>_encoded.h fuer einen Kanal ohne DBC: nur die (leeren) Container-Structs."""
    dec_dir, NAME = Path(dec_dir), name.upper()
    for suffix, struct in (("decoded", "msgs_t"), ("encoded", "tx_msgs_t")):
        guard = f"{NAME}_{suffix.upper()}_H"
        (dec_dir / f"{name}_{suffix}.h").write_text("\n".join([
            "/* AUTOMATISCH ERZEUGT von gen_decoder.py - nicht von Hand aendern. */",
            f"/* {name}: keine DBC zugeordnet -> leerer Container. */",
            f"#ifndef {guard}", f"#define {guard}", "", "#include <stdint.h>", "",
            f"struct {name}_{struct} {{", "    uint8_t reserved;  /* keine Nachrichten */", "};", "",
            f"#endif /* {guard} */", ""]))


def write_can_config(dec_dir, enabled, channels):
    """can_config.h: Header aller Kanaele 0..channels-1 (Kanaele ohne DBC mit leeren Structs).

    Welcher Kanal verwendet wird, steht nicht hier, sondern in APP/_build/include/tgtsys_<system>.h
    (TGTSYS_CONFIG_CAN<N> CONFIG(ENABLE | DECODE | ENCODE | PASS)); die Shared-Memory-Structs dazu
    stehen in COMMON/shm_orga/_build/include/shm_orga.h. Fuer Kanaele ohne DBC (nicht in `enabled`)
    bricht der Compiler mit #error ab, falls dort DECODE oder ENCODE gesetzt ist."""
    dec_dir = Path(dec_dir)
    dec_dir.mkdir(parents=True, exist_ok=True)

    def used(n):
        return f"MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN{n}) || MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN{n})"

    cfg = ["/* AUTOMATISCH ERZEUGT von gen_decoder.py - nicht von Hand aendern. */",
           "#ifndef CAN_CONFIG_H", "#define CAN_CONFIG_H", "", '#include "tgtsys_config.h"', ""]
    for n in range(channels):
        if n in enabled:
            cfg += [f'#include "can{n}.h"', f'#include "can{n}_decoded.h"', f'#include "can{n}_encoded.h"', ""]
        else:
            write_empty_channel(dec_dir, f"can{n}")
            cfg += [f'#include "can{n}_decoded.h"', f'#include "can{n}_encoded.h"',
                    f"#if {used(n)}",
                    f'#error "can{n}: keine DBC vorhanden, in tgtsys_<system>.h darf nur ENABLE/PASS gesetzt sein"',
                    "#endif", ""]
    cfg += ["#endif /* CAN_CONFIG_H */", ""]
    (dec_dir / "can_config.h").write_text("\n".join(cfg))


def generate_c(channel_dbcs, out_dir, node, channels=8, only=None):
    """C-Schicht fuer {kanalnummer: dbc-pfad} nach <out_dir>/can_decode/ inkl. can_config.h.
    only: {kanalnummer: Nachrichtennamen} - nur diese Nachrichten (None: alle). Kanaele ohne
    Nachricht werden nicht erzeugt (in can_config.h dann #error bei DECODE/ENCODE)."""
    dec_dir = Path(out_dir) / "can_decode"
    dec_dir.mkdir(parents=True, exist_ok=True)
    for old in dec_dir.glob("can*"):  # Reste frueherer Laeufe (z.B. nicht mehr zugeordnete Kanaele)
        old.unlink()
    if only is not None:
        channel_dbcs = {n: d for n, d in channel_dbcs.items() if only.get(n)}
    for n, dbc in sorted(channel_dbcs.items()):
        generate_channel(dbc, dec_dir, f"can{n}", node, None if only is None else set(only[n]))
    write_can_config(dec_dir, set(channel_dbcs), max([channels] + [n + 1 for n in channel_dbcs]))
    return dec_dir


def main():
    parser = argparse.ArgumentParser(description="Erzeugt aus einer DBC cantools-C-Code und eine Decoder-Schicht.")
    parser.add_argument("dbc", help="Pfad zur DBC-Datei oder Ordner mit can0.dbc, can1.dbc, ...")
    parser.add_argument("-o", "--output-directory", type=Path, default=Path("gen"),
                        help="Ausgabeverzeichnis (Standard: gen)")
    parser.add_argument("-n", "--name",
                        help="Praefix fuer Dateien und C-Namen (Standard: snake_case des DBC-Dateinamens)")
    parser.add_argument("--node", default="MABY",
                        help="Name des eigenen Knotens in der DBC: dessen Nachrichten werden TX, alle anderen RX (Standard: MABY)")
    parser.add_argument("-c", "--channels", type=int, default=8,
                        help="Ordner-Modus: Anzahl CAN-Kanaele in can_config.h (Standard: 8 -> can0..can7)")
    args = parser.parse_args()

    if Path(args.dbc).is_dir():
        if args.name:
            parser.error("-n/--name gilt nur fuer eine einzelne DBC-Datei")
        dbc_files = sorted(Path(args.dbc).glob("*.dbc"))
        bad = [f.name for f in dbc_files if not re.fullmatch(r"can\d+\.dbc", f.name)]
        if bad:
            parser.error(f"DBC-Dateien muessen can<N>.dbc heissen (can0.dbc, can1.dbc, ...): {', '.join(bad)}")
        if not dbc_files:
            parser.error(f"Keine can<N>.dbc in {args.dbc}")
        channel_dbcs = {int(f.stem[3:]): f for f in dbc_files}
        dec_dir = generate_c(channel_dbcs, args.output_directory, args.node, args.channels)
        print(f"C-Code + can_config.h -> {dec_dir}/ (aktiv: {', '.join(f'can{n}' for n in sorted(channel_dbcs))})")

        sys.path.insert(0, str(Path(__file__).resolve().parent))
        from gen_simulink import generate_simulink
        dbs = {f.stem: load_db(f) for f in dbc_files}
        n_blocks = generate_simulink(dbs, args.output_directory / "simulink", Path(__file__).resolve().parent.parent,
                                     node=args.node)
        print(f"{n_blocks} Simulink-Bloecke -> {args.output_directory}/simulink/")
        return

    out_dir = args.output_directory
    name = args.name or camel_to_snake_case(Path(args.dbc).stem)
    n_rx, n_tx = generate_channel(args.dbc, out_dir, name, args.node)
    print(f"{n_rx} RX + {n_tx} TX Nachrichten -> {out_dir}/{name}.[ch], {name}_decoded.[ch], {name}_encoded.[ch]")


if __name__ == "__main__":
    main()
