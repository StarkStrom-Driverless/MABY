import copy
import re
from dataclasses import dataclass
from pathlib import Path

import cantools
from cantools.subparsers.generate_c_source import camel_to_snake_case


class MabyCanFuncError(Exception):
    pass


RESERVED = {"auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum",
            "extern", "float", "for", "goto", "if", "inline", "int", "long", "register", "restrict", "return",
            "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void",
            "volatile", "while", "bool", "true", "false", "NULL",
            "timestamp", "seq", "ack", "overrun"}

_IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def check_ident(name, what):
    if not isinstance(name, str) or not _IDENT.match(name):
        raise MabyCanFuncError(f"{what} '{name}' ist kein gültiger C-Bezeichner")
    return name


def snake(name):
    return camel_to_snake_case(name)


@dataclass(frozen=True)
class MabyCanSignal:
    name: str
    c_name: str
    c_type: str
    phys: bool
    unit: str


@dataclass(frozen=True)
class MabyCanMessage:
    name: str
    c_name: str
    frame_id: int
    length: int
    tx: bool
    signals: tuple


@dataclass(frozen=True)
class MabyCanChannel:
    name: str
    dbc: Path
    rx: tuple
    tx: tuple


def _c_type(ch, sig):
    if sig.is_float or sig.scale != 1 or sig.offset != 0:
        return f"{ch}_phys_t", True
    if sig.length == 1 and not sig.is_signed:
        return "bool", False
    bits = next(b for b in (8, 16, 32, 64) if sig.length <= b)
    return f"{'int' if sig.is_signed else 'uint'}{bits}_t", False


def load_dbc(path):
    try:
        db = cantools.database.load_file(str(path))
    except FileNotFoundError:
        raise MabyCanFuncError(f"DBC {path} nicht gefunden") from None
    except Exception as e:
        raise MabyCanFuncError(f"DBC {path} nicht lesbar: {e}") from None
    for m in db.messages:
        renamed = False
        for sg in m.signals:
            if sg.name.lower() in RESERVED or sg.name in RESERVED:
                sg.name += "_"
                renamed = True
        if renamed:
            m.refresh()
    return db


def _keep_rx_signals(m, node):
    keep = [s for s in m.signals if node in s.receivers]
    names = {s.name for s in keep}
    for s in list(keep):
        mux = s.multiplexer_signal
        if mux and mux not in names:
            keep.append(m.get_signal_by_name(mux))
            names.add(mux)
    return [s for s in m.signals if s.name in names]


def filter_db(db, node):
    tx, rx = [], []
    for m in db.messages:
        if m.length <= 0:
            continue
        if node in m.senders:
            tx.append(copy.deepcopy(m))
        elif any(node in s.receivers for s in m.signals):
            c = copy.deepcopy(m)
            keep = {s.name for s in _keep_rx_signals(c, node)}
            c.signals[:] = [s for s in c.signals if s.name in keep]
            c.refresh()
            rx.append(c)
    filtered = cantools.database.can.Database(messages=tx + rx, nodes=db.nodes, strict=False)
    return filtered, tx, rx


def describe(ch, dbc, tx, rx):
    def msg(m, is_tx):
        sigs = []
        for s in m.signals:
            t, phys = _c_type(ch, s)
            sigs.append(MabyCanSignal(s.name, snake(s.name), t, phys, s.unit or ""))
        return MabyCanMessage(m.name, snake(m.name), m.frame_id, m.length, is_tx, tuple(sigs))

    return MabyCanChannel(ch, Path(dbc), tuple(msg(m, False) for m in rx), tuple(msg(m, True) for m in tx))
