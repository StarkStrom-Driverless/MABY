"""Kern des Convert-Tools: Konfiguration, DBC-Zuordnung, Vorschau und Generierung (ohne UI).

Konfiguration (TOML, Pfade relativ zur Konfigurationsdatei):
    node     = "MABY"            # eigener Knoten: dessen Nachrichten sind TX, alle anderen RX
    output   = "../_BUILD/gen"   # Ausgabeordner (can_decode/ und simulink/)
    channels = 6                 # Anzahl CAN-Kanaele (can0..can5)

    [dbc]                        # Zuordnung CANx -> DBC
    can3 = "../APP/dbc/can3.dbc"

    [matlab]                     # Nachrichten, fuer die MATLAB-Bloecke erzeugt werden
    can3 = ["CAN_IF_SPEED_X"]
"""
import json
import os
import re
import tempfile
import tomllib
from dataclasses import dataclass, field
from pathlib import Path

import cantools
from cantools.subparsers.generate_c_source import camel_to_snake_case as snake

from gen_decoder import generate_c, generate_channel, load_db
from gen_simulink import generate_simulink, message_artifacts

DEFAULT_CONFIG = Path(__file__).resolve().parent / "convert.toml"
ROOT = Path(__file__).resolve().parent.parent  # REALTIME/


@dataclass
class Config:
    path: Path
    node: str = "MABY"
    output: str = "../_BUILD/gen"
    channels: int = 6
    dbc: dict = field(default_factory=dict)     # {kanal: pfad wie in der Datei}
    matlab: dict = field(default_factory=dict)  # {kanal: [nachrichtenname, ...]}

    @property
    def base(self):
        return self.path.resolve().parent

    @property
    def output_dir(self):
        return (self.base / self.output).resolve()

    def dbc_path(self, n):
        return (self.base / self.dbc[n]).resolve() if n in self.dbc else None

    def assign(self, n, text):
        """Ordnet CAN<n> eine DBC zu (leer: Zuordnung loeschen). Wirft ValueError bei ungueltiger Datei."""
        text = text.strip()
        if not text:
            self.dbc.pop(n, None)
            self.matlab.pop(n, None)
            return
        p = Path(text).expanduser()
        p = p if p.is_absolute() else (self.base / p)
        if not p.is_file():
            raise ValueError(f"Datei nicht gefunden: {p}")
        try:
            cantools.database.load_file(p)
        except Exception as e:  # cantools wirft je nach Fehler verschiedene Typen
            raise ValueError(f"DBC nicht lesbar: {e}") from e
        self.dbc[n] = os.path.relpath(p.resolve(), self.base)
        self.matlab.pop(n, None)  # andere DBC -> alte Auswahl ungueltig

    def save(self):
        q = json.dumps  # JSON-Strings sind gueltige TOML-Strings
        out = [f"node     = {q(self.node)}", f"output   = {q(self.output)}", f"channels = {self.channels}", "",
               "[dbc]"]
        out += [f"can{n} = {q(p)}" for n, p in sorted(self.dbc.items())]
        out += ["", "[matlab]"]
        out += [f"can{n} = {q(sorted(v))}" for n, v in sorted(self.matlab.items()) if v]
        self.path.write_text("\n".join(out) + "\n")


def load_config(path):
    path = Path(path)
    cfg = Config(path)
    if not path.exists():
        cfg.save()  # Standardkonfiguration anlegen
        return cfg
    data = tomllib.loads(path.read_text())
    cfg.node = data.get("node", cfg.node)
    cfg.output = data.get("output", cfg.output)
    cfg.channels = int(data.get("channels", cfg.channels))
    for key, target in (("dbc", cfg.dbc), ("matlab", cfg.matlab)):
        for k, v in data.get(key, {}).items():
            if not re.fullmatch(r"can\d+", k):
                raise ValueError(f"{path}: [{key}] unbekannter Schluessel '{k}' (erwartet can<N>)")
            target[int(k[3:])] = v
    cfg.channels = max([cfg.channels] + [n + 1 for n in cfg.dbc])
    return cfg


class Channel:
    """Eine zugeordnete DBC mit ihren Nachrichten und den Vorschauen der erzeugten Dateien."""

    def __init__(self, cfg, n):
        self.cfg, self.n, self.name = cfg, n, f"can{n}"
        self.db = load_db(cfg.dbc_path(n))
        self.messages = [m for m in self.db.messages if m.length > 0]
        self._c = None  # Cache der C-Schicht: {Dateiname: Text}

    def is_tx(self, m):
        return self.cfg.node in m.senders

    def is_rx(self, m):
        """Der Knoten steht bei mindestens einem Signal als Empfaenger (SG_) und sendet die Nachricht nicht selbst."""
        return not self.is_tx(m) and any(self.cfg.node in sg.receivers for sg in m.signals)

    def role(self, m):
        return "TX" if self.is_tx(m) else ("RX" if self.is_rx(m) else "--")

    def nodes(self):
        return [nd.name for nd in self.db.nodes]

    def selected(self, m):
        return m.name in self.cfg.matlab.get(self.n, ())

    def _c_files(self):
        if self._c is None:
            with tempfile.TemporaryDirectory() as tmp:
                generate_channel(self.cfg.dbc_path(self.n), tmp, self.name, self.cfg.node)
                self._c = {f.name: f.read_text() for f in Path(tmp).iterdir()}
        return self._c

    def previews(self, m):
        """[(Titel, Text)] aller Dateien, die fuer die Nachricht erzeugt werden."""
        tx, mn, ch = self.is_tx(m), snake(m.name), self.name
        art = message_artifacts(ch, m, self.cfg.node)
        out = [("Signale", self._signals(m, tx))]

        kind = "encoded" if tx else "decoded"
        verb = "encode" if tx else "decode"
        files = self._c_files()
        struct = _slice(files[f"{ch}_{kind}.h"], rf"/\* {re.escape(m.name)} \(0x", r"^\};\n")
        func = _slice(files[f"{ch}_{kind}.c"], rf"^int {ch}_{verb}_{re.escape(mn)}\(", r"^\}\n")
        out.append((f"C: {ch}_{kind}", f"/* {ch}_{kind}.h */\n{struct}\n/* {ch}_{kind}.c */\n{func}"))

        out.append((art["h_name"], art["h"]))
        out.append((art["c_name"], art["c"]))
        out.append(("MATLAB", self._matlab(art, self.selected(m))))
        return out

    def _signals(self, m, tx):
        head = [f"{m.name}", f"ID 0x{m.frame_id:X}{' (ext)' if m.is_extended_frame else ''}, {m.length} Byte, "
                f"{self.role(m)}, Sender: {', '.join(m.senders) or '-'}", "",
                f"{'Signal':32} {'Start|Len':>9} {'Faktor':>9} {'Offset':>8}  Einheit  Typ"]
        for s in m.signals:
            typ = "float" if s.is_float else ("signed" if s.is_signed else "unsigned")
            head.append(f"{s.name:32} {f'{s.start}|{s.length}':>9} {s.scale:>9g} {s.offset:>8g}  "
                        f"{s.unit or '-':7}  {typ}")
        if not m.signals:
            head.append("(keine Signale)")
        rec = sorted({r for sg in m.signals for r in sg.receivers})
        head += ["", f"Empfaenger: {', '.join(rec) or '-'}"]
        return "\n".join(head)

    def _matlab(self, art, selected):
        gen = "ja" if selected else "nein"
        return "\n".join([
            f"% Block   : {art['name']}  ({'TX: Signale -> Shared Memory' if art['tx'] else 'RX: Shared Memory -> Signale'})",
            f"% angehakt : {gen}",
            "",
            f"sfcn   = '{art['sfcn']}';",
            f"header = '{art['h_name']}';",
            f"source = '{art['c_name']}';",
            f"spec   = '{art['spec']}';",
            "ports  = {" + ", ".join(f"'{x}'" for x in art["labels"]) + "};",
            "",
            "% Zeile in build_maby_can_lib.m:",
            art["row"].strip(),
        ])


def _slice(text, start, end):
    """Ausschnitt von der ersten Zeile, auf die `start` passt, bis einschliesslich `end`."""
    m = re.search(start, text, re.M)
    if not m:
        return "(nicht gefunden)\n"
    e = re.compile(end, re.M).search(text, m.end())
    return text[m.start(): e.end() if e else len(text)]


def generate(cfg, log=print):
    """Erzeugt C-Schicht und MATLAB-Bloecke fuer die gewaehlten Nachrichten (cfg.matlab)."""
    if not cfg.dbc:
        raise ValueError("Keine DBC zugeordnet")
    out = cfg.output_dir
    dbcs = {n: cfg.dbc_path(n) for n in cfg.dbc}
    sel = {n: set(v) for n, v in cfg.matlab.items() if n in cfg.dbc and v}  # nur die Auswahl wird erzeugt
    dec = generate_c(dbcs, out, cfg.node, cfg.channels, only=sel)
    log(f"C-Code + can_config.h -> {dec}")

    only = {f"can{n}": v for n, v in sel.items()}
    dbs = {f"can{n}": load_db(dbcs[n]) for n in sel}
    count = generate_simulink(dbs, out / "simulink", ROOT, num_channels=cfg.channels, node=cfg.node, only=only)
    log(f"{count} Simulink-Bloecke -> {out / 'simulink'}")
    return count
