#!/usr/bin/env python3
"""Korrektur für XCPlite im Adressmodus XCPLITE__AXSDD (Maximilians Konfiguration ohne Kalibriersegmente).

Fehler: XcpEvent()/XcpEventAt()/XcpEventExt*() legen die Basisadresse für absolute Adressen
nur im Modus ACSDD auf Adresserweiterung 0. In AXSDD ist Erweiterung 0 aber ebenfalls
„absolut“ – die DAQ-Abtastung liest dann ab NULL + Adresse.
  * AM263P4: Basis ist ohnehin 0 -> keine Auswirkung.
  * Linux-Emulation (64 Bit, Adressen relativ zum Programm): Absturz (SIGSEGV) beim ersten Event
    nach dem Start einer Messung.

Aufruf: fix_axsdd_daq_base.py <pfad>/xcplite.c   (ändert die Datei, nur in der Kopie fürs Bauen)
"""
import re
import sys

path = sys.argv[1]
src = open(path, encoding="utf-8").read()
pattern = re.compile(r"#if defined\(XCP_ADDRESS_MODE_XCPLITE__ACSDD\)(\n\s+const uint8_t \*bases\[)")
new, n = pattern.subn(r"#if defined(XCP_ADDRESS_MODE_XCPLITE__ACSDD) || defined(XCP_ADDRESS_MODE_XCPLITE__AXSDD)\1", src)
if n == 0 and "XCP_ADDRESS_MODE_XCPLITE__AXSDD)\n    const uint8_t *bases" not in src:
    sys.exit("Stelle nicht gefunden – XCPlite geändert? Patch prüfen.")
open(path, "w", encoding="utf-8").write(new)
print(f"{path}: {n} Stellen angepasst")
