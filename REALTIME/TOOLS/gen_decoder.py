#!/usr/bin/env python3
"""Erzeugt aus einer DBC den kompletten C-Code in einem Schritt.

Stufe 1: cantools-C-Code (<name>.h/.c mit Roh-Structs und *_unpack/*_decode),
         entspricht `cantools generate_c_source`.
Stufe 2: Decoder-Schicht darueber (<name>_decoded.h/.c).

Aufruf: gen_decoder.py vcan0.dbc [-o gen] [-n vcan0]
Ausgabe: <out>/<name>.[ch] und <out>/<name>_decoded.[ch]

Ordner-Modus: gen_decoder.py <ordner> [-o gen] [-c 6]
  Ausgabe: <out>/can_decode/ (C-Code, can_config.h) und <out>/simulink/ (S-Function-Bloecke, siehe gen_simulink.py)
  Der Ordner enthaelt die DBCs can0.dbc, can1.dbc, ... (Name zwingend can<N>.dbc).
  Je DBC entstehen can<N>.[ch] und can<N>_decoded.[ch], zusaetzlich can_config.h mit
  `#define MABY_CAN<N>_ENABLED 1` fuer vorhandene und `#undef` fuer fehlende Kanaele;
  die Header can<N>.h und can<N>_decoded.h werden dort fuer aktive Kanaele eingebunden,
  dazu `struct maby_can_msgs_t` mit einem Member can<N> (struct can<N>_msgs_t) je aktivem Kanal.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

import cantools
from cantools.database.can.c_source import generate as generate_c_source
from cantools.subparsers.generate_c_source import camel_to_snake_case

parser = argparse.ArgumentParser(description="Erzeugt aus einer DBC cantools-C-Code und eine Decoder-Schicht.")
parser.add_argument("dbc", help="Pfad zur DBC-Datei oder Ordner mit can0.dbc, can1.dbc, ...")
parser.add_argument("-o", "--output-directory", type=Path, default=Path("gen"),
                    help="Ausgabeverzeichnis (Standard: gen)")
parser.add_argument("-n", "--name",
                    help="Praefix fuer Dateien und C-Namen (Standard: snake_case des DBC-Dateinamens)")
parser.add_argument("-c", "--channels", type=int, default=6,
                    help="Ordner-Modus: Anzahl CAN-Kanaele in can_config.h (Standard: 6 -> can0..can5)")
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
    enabled = {int(f.stem[3:]) for f in dbc_files}
    channels = max(args.channels, max(enabled) + 1)
    dec_dir = args.output_directory / "can_decode"
    dec_dir.mkdir(parents=True, exist_ok=True)
    for f in dbc_files:
        subprocess.run([sys.executable, __file__, str(f), "-o", str(dec_dir), "-n", f.stem],
                       check=True)
    cfg = ["/* AUTOMATISCH ERZEUGT von gen_decoder.py - nicht von Hand aendern. */",
           "#ifndef CAN_CONFIG_H", "#define CAN_CONFIG_H", ""]
    for n in range(channels):
        cfg.append(f"#define MABY_CAN{n}_ENABLED 1" if n in enabled else f"#undef MABY_CAN{n}_ENABLED")
    cfg.append("")
    for n in sorted(enabled):
        cfg += [f"#ifdef MABY_CAN{n}_ENABLED", f'#include "can{n}.h"', f'#include "can{n}_decoded.h"', "#endif", ""]
    cfg += ["/* Alle Nachrichten aller aktiven Kanaele. */", "struct maby_can_msgs_t {"]
    for n in sorted(enabled):
        cfg += [f"#ifdef MABY_CAN{n}_ENABLED", f"    struct can{n}_msgs_t can{n};", "#endif"]
    cfg += ["};", "", "#endif /* CAN_CONFIG_H */", ""]
    (dec_dir / "can_config.h").write_text("\n".join(cfg))
    print(f"can_config.h -> {dec_dir}/ (aktiv: {', '.join(f'can{n}' for n in sorted(enabled))})")

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from gen_simulink import generate_simulink
    dbs = {f.stem: cantools.database.load_file(f) for f in dbc_files}
    n_blocks = generate_simulink(dbs, args.output_directory / "simulink", Path(__file__).resolve().parent.parent)
    print(f"{n_blocks} Simulink-Bloecke -> {args.output_directory}/simulink/")
    sys.exit(0)

dbc, out_dir = args.dbc, args.output_directory
name = args.name or camel_to_snake_case(Path(dbc).stem)
db = cantools.database.load_file(dbc)
msgs = [m for m in db.messages if m.length > 0]  # Vector__INDEPENDENT_SIG_MSG hat Laenge 0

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

/* Rohframe, so wie er vom CAN-Treiber kommt. */
struct {name}_raw_frame_t {{
    uint32_t id;        /* CAN-ID (ohne Extended-Flag) */
    uint8_t len;        /* DLC in Bytes */
    uint8_t data[8];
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

out_dir.mkdir(parents=True, exist_ok=True)

# Stufe 1: cantools-Code (wie `cantools generate_c_source -o <out> <dbc>`)
raw_h, raw_c, _, _ = generate_c_source(db, name, f"{name}.h", f"{name}.c", f"{name}_fuzzer.c")
(out_dir / f"{name}.h").write_text(raw_h)
(out_dir / f"{name}.c").write_text(raw_c)

(out_dir / f"{name}_decoded.h").write_text("\n".join(h) + "\n")
(out_dir / f"{name}_decoded.c").write_text("\n".join(c) + "\n")
print(f"{len(msgs)} Nachrichten -> {out_dir}/{name}.[ch] und {out_dir}/{name}_decoded.[ch]")
