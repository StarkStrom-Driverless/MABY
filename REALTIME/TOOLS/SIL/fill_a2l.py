#!/usr/bin/env python3
"""Trägt die Adressen in die A2L von Simulink (coder.asap2.export ohne ELF) ein.

Aufruf: fill_a2l.py <elf> <model.a2l> <ausgabe.a2l>

`model_build.m` erzeugt die A2L auf dem Mac ohne Linux-ELF – dann steht überall
`0x0000 /* @ECU_Address@model_B.Signal@ */`. Dieses Skript fragt gdb nach der Adresse jedes
Ausdrucks (auch Strukturfelder und Feldelemente) in der gebauten Linux-ELF und setzt sie ein.
Unter Linux (64 Bit, PIE) rechnet XCPlite Adressen relativ zum Programmanfang – genau das sind
die Werte in der ELF-Datei.

Außerdem ergänzt es, was der Master braucht und Simulink nicht schreibt:
  * MOD_PAR: EPK "V1.0" an 0xFFFFFF00 (wie XcpInit("maby", "V1.0", …) in maby_xcp.c)
  * IF_DATA XCP / XCP_ON_CAN: CAN-IDs 0x7F0/0x7F1, CAN FD
"""
import re
import subprocess
import sys

PLACEHOLDER = re.compile(r"0x[0-9A-Fa-f]+(\s*/\*\s*@ECU_Address@(.+?)@\s*\*/)")
EPK, ADDR_EPK = "V1.0", 0xFFFFFF00
EM_ARM = 40


def gdb(elf):
    with open(elf, "rb") as f:
        machine = int.from_bytes(f.read(20)[18:20], "little")
    return "arm-none-eabi-gdb" if machine == EM_ARM else "gdb"


def addresses(elf, exprs):
    cmds = []
    for e in exprs:
        cmds += ["-ex", f'printf "ADDR %lx\\n", &({e})']
    out = subprocess.run([gdb(elf), "-batch", "-nx", *cmds, elf], capture_output=True, text=True).stdout
    found = [int(line.split()[1], 16) for line in out.splitlines() if line.startswith("ADDR ")]
    if len(found) != len(exprs):
        sys.exit(f"gdb lieferte {len(found)} von {len(exprs)} Adressen:\n{out[-2000:]}")
    return dict(zip(exprs, found))


def main(elf, src, dst):
    text = open(src, encoding="latin-1").read()
    exprs = sorted({m.group(2).strip() for m in PLACEHOLDER.finditer(text)})
    if not exprs:
        sys.exit("keine Platzhalter @ECU_Address@ gefunden – A2L hat schon Adressen?")
    addr = addresses(elf, exprs)
    too_big = [e for e, a in addr.items() if a > 0xFFFFFFFF]
    if too_big:
        sys.exit(f"Adressen passen nicht in 32 Bit: {too_big[:5]}")

    text = PLACEHOLDER.sub(lambda m: f"0x{addr[m.group(2).strip()]:08X}{m.group(1)}", text)

    if "EPK" not in text:
        text = re.sub(r'(/begin MOD_PAR[^\n]*\n)', rf'\1      EPK "{EPK}"\n      ADDR_EPK 0x{ADDR_EPK:08X}\n', text, count=1)
    if "XCP_ON_CAN" not in text:
        if_data = (
            "    /begin IF_DATA XCP\n"
            "      /begin XCP_ON_CAN 0x0104\n"
            "        CAN_ID_MASTER 0x7F0\n"
            "        CAN_ID_SLAVE 0x7F1\n"
            "        BAUDRATE 1000000\n"
            "        /begin CAN_FD MAX_DLC 64 /end CAN_FD\n"
            "      /end XCP_ON_CAN\n"
            "    /end IF_DATA\n"
        )
        text = re.sub(r"(\n\s*/end MOD_COMMON[^\n]*\n)", r"\1" + if_data, text, count=1)

    open(dst, "w", encoding="latin-1").write(text)
    print(f"A2L mit {len(addr)} Adressen geschrieben: {dst}")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
