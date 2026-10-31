#!/usr/bin/env python3
"""Convert-Tool: TUI zum Erzeugen des CAN-Codes und der MATLAB-Bloecke aus DBCs.

Aufruf: maby_convert.py [--config convert.toml]
        maby_convert.py --generate [--all]     (ohne TUI: erzeugen und beenden)

Die Konfiguration liegt standardmaessig neben diesem Skript (convert.toml), siehe convert_core.py.
Bedienung: Hilfezeile am unteren Rand; ? zeigt alle Tasten.
"""
import argparse
import curses
import glob
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from convert_highlight import highlight  # noqa: E402
from convert_core import DEFAULT_CONFIG, Channel, generate, load_config  # noqa: E402

HELP = """\
Hauptansicht (CAN-Liste)
  Hoch/Runter   CAN waehlen              Enter / Rechts   CAN oeffnen
  n             Knotennamen aendern (TX = Sender, RX = Empfaenger laut SG_)
  e             DBC-Pfad eingeben        s                DBC im Ordnerbaum suchen
  x             Zuordnung loeschen
  G             erzeugen (C-Code + MATLAB der angehakten Nachrichten)
  A / N         alle Nachrichten aller CANs anhaken / alle Haken entfernen
  q             beenden

CAN-Ansicht (links Nachrichten, rechts Erzeugtes)
  Hoch/Runter   Nachricht waehlen / rechts: scrollen
  Rechts        in die rechte Spalte, dort naechster Reiter
  Links         rechts: voriger Reiter, vom ersten Reiter zurueck nach links;
                links: zurueck zur CAN-Liste (auch Esc)
  PgUp/PgDn, Home/End   blaettern
  Leertaste     Nachricht an-/abhaken (wird in der Config gespeichert)
  a / n         alle sichtbaren Nachrichten anhaken / Haken entfernen
  g             erzeugen: Ausgabeordner enthaelt genau die angehakten Nachrichten
  t             Anzeige: alle / nur TX / nur RX / TX+RX des Knotens
  /             Filter (Teil des Namens, leer = aus)
  q             beenden

Ordneransicht (s)
  Hoch/Runter   Eintrag waehlen          Enter / Rechts   Ordner betreten bzw. DBC uebernehmen
  Links / Backsp.  ein Ordner hoch       /                Filter (Teil des Namens)
  Esc           abbrechen

Taste druecken zum Schliessen."""


class App:
    def __init__(self, scr, cfg):
        self.scr, self.cfg = scr, cfg
        self.channels = {}   # Cache der geladenen Channel-Objekte
        self.status = ("", 0)
        self.dirty = False   # Haken geaendert, aber noch nicht erzeugt
        curses.curs_set(0)
        curses.use_default_colors()
        for i, (fg, bg) in enumerate([(curses.COLOR_BLACK, curses.COLOR_CYAN), (curses.COLOR_CYAN, -1),
                                      (curses.COLOR_GREEN, -1), (curses.COLOR_RED, -1),
                                      (curses.COLOR_BLACK, curses.COLOR_WHITE),
                                      (curses.COLOR_MAGENTA, -1), (curses.COLOR_CYAN, -1),
                                      (curses.COLOR_YELLOW, -1), (curses.COLOR_BLUE, -1),
                                      (curses.COLOR_GREEN, -1)], 1):
            curses.init_pair(i, fg, bg)
        self.SEL, self.HEAD, self.OK, self.ERR, self.SELDIM = (curses.color_pair(i) for i in range(1, 6))
        self.SYN = {"": 0, "kw": curses.color_pair(6) | curses.A_BOLD, "type": curses.color_pair(7),
                    "str": curses.color_pair(8), "num": curses.color_pair(9) | curses.A_BOLD,
                    "com": curses.color_pair(10) | curses.A_DIM, "pre": curses.color_pair(6)}

    # -- Hilfen ----------------------------------------------------------------------------------
    def say(self, text, err=False):
        self.status = (text, self.ERR if err else self.OK)

    def channel(self, n):
        if n not in self.channels:
            self.channels[n] = Channel(self.cfg, n)
        return self.channels[n]

    def put(self, y, x, text, attr=0, width=None):
        h, w = self.scr.getmaxyx()
        if y < 0 or y >= h or x >= w:
            return
        width = min(width if width is not None else w - x, w - x)
        if width <= 0:
            return
        text = "".join(c if " " <= c < "\x7f" else "?" for c in text)  # DBCs enthalten oft kaputte Umlaute/Tabs
        try:
            self.scr.addstr(y, x, text[:width].ljust(width), attr)
        except curses.error:
            pass  # unterste rechte Zelle

    def put_syntax(self, y, x, text, cls, width):
        """Zeile mit Syntax-Klassen je Zeichen; gleiche Klassen werden zusammen geschrieben."""
        i = 0
        while i < len(text):
            j = i
            while j < len(text) and cls[j] == cls[i]:
                j += 1
            self.put(y, x + i, text[i:j], self.SYN[cls[i]], j - i)
            i = j

    def footer(self, keys):
        h, w = self.scr.getmaxyx()
        self.put(h - 2, 0, self.status[0], self.status[1], w)
        self.put(h - 1, 0, keys, curses.A_DIM, w)

    def prompt(self, label, initial=""):
        """Einzeilige Eingabe in der Statuszeile. Tab vervollstaendigt Pfade. Esc bricht ab (None)."""
        buf = initial
        curses.curs_set(1)
        try:
            while True:
                h, w = self.scr.getmaxyx()
                self.put(h - 2, 0, (label + buf)[-(w - 1):], curses.A_BOLD, w)
                self.scr.move(h - 2, min(len(label + buf), w - 1))
                k = self.scr.getch()
                if k in (10, 13, curses.KEY_ENTER):
                    return buf
                if k == 27:
                    return None
                if k in (curses.KEY_BACKSPACE, 127, 8):
                    buf = buf[:-1]
                elif k == 21:  # Ctrl+U
                    buf = ""
                elif k == 9:
                    cands = glob.glob(os.path.expanduser(buf) + "*")
                    if cands:
                        buf = os.path.commonprefix(cands) + ("/" if len(cands) == 1 and os.path.isdir(cands[0]) else "")
                elif 32 <= k < 127:
                    buf += chr(k)
        finally:
            curses.curs_set(0)

    def confirm(self, text):
        h, w = self.scr.getmaxyx()
        self.put(h - 2, 0, text + " (y/n)", curses.A_BOLD, w)
        return self.scr.getch() in (ord("y"), ord("Y"))

    def show_help(self):
        self.scr.erase()
        for i, line in enumerate(HELP.split("\n")):
            self.put(i, 1, line)
        self.scr.getch()

    def select(self, n, names, on):
        """Haken fuer die Nachrichten `names` von CAN<n> setzen/entfernen und speichern (kein Erzeugen)."""
        cur = list(self.cfg.matlab.get(n, []))
        cur = [x for x in cur if x not in names]
        if on:
            cur += [x for x in names]
        self.cfg.matlab[n] = cur
        self.cfg.save()
        self.dirty = True
        total = sum(len(v) for k, v in self.cfg.matlab.items() if k in self.cfg.dbc)
        self.say(f"{total} Nachricht(en) angehakt - mit g erzeugen")

    def run_generate(self):
        """Erzeugt C-Code und MATLAB-Bloecke fuer alle angehakten Nachrichten."""
        self.cfg.save()
        self.say("Generiere ...")
        self.draw()
        self.scr.refresh()
        try:
            logs = []
            n = generate(self.cfg, logs.append)
            self.dirty = False
            self.say(f"Fertig: {n} Nachricht(en) -> {self.cfg.output_dir}", False)
        except Exception as e:  # Anzeige im Status, TUI soll nicht abstuerzen
            self.say(f"Fehler: {e}", True)

    def draw(self):  # von Unterklassen/Ansichten ueberschrieben
        pass

    # -- Hauptansicht -------------------------------------------------------------------------------
    def main_view(self):
        idx = 0
        while True:
            self.draw = lambda: self.draw_main(idx)
            self.scr.erase()
            self.draw()
            k = self.scr.getch()
            if k in (ord("q"), ord("Q")):
                return
            if k in (curses.KEY_DOWN, ord("j")):
                idx = min(idx + 1, self.cfg.channels - 1)
            elif k in (curses.KEY_UP, ord("k")):
                idx = max(idx - 1, 0)
            elif k in (10, 13, curses.KEY_ENTER, curses.KEY_RIGHT):
                if idx not in self.cfg.dbc:
                    self.assign(idx)
                if idx in self.cfg.dbc:
                    self.channel_view(idx)
            elif k == ord("n"):
                self.set_node()
            elif k == ord("e"):
                self.assign(idx)
            elif k == ord("s"):
                path = self.browse(idx)
                if path is not None:
                    self.assign(idx, str(path))
            elif k == ord("x") and idx in self.cfg.dbc:
                if self.confirm(f"Zuordnung von CAN{idx} loeschen?"):
                    self.cfg.assign(idx, "")
                    self.channels.pop(idx, None)
                    self.cfg.save()
                    self.say(f"CAN{idx}: Zuordnung geloescht")
            elif k == ord("G"):
                self.run_generate()
            elif k in (ord("A"), ord("N")):
                for n in self.cfg.dbc:
                    try:
                        self.select(n, [m.name for m in self.channel(n).messages], k == ord("A"))
                    except Exception as e:
                        self.say(f"CAN{n}: {e}", True)
            elif k == ord("?"):
                self.show_help()
            elif k == curses.KEY_RESIZE:
                pass

    def browse(self, n):
        """Ordneransicht zum Suchen einer DBC. Gibt den gewaehlten Pfad zurueck (None: abgebrochen)."""
        cur = self.cfg.dbc_path(n)
        pre = cur.name if cur else None
        cur = cur.parent if cur else self.cfg.base
        flt, idx, top = "", 0, 0
        while True:
            try:
                entries = sorted((e for e in cur.iterdir()
                                  if not e.name.startswith(".") and (e.is_dir() or e.suffix.lower() == ".dbc")),
                                 key=lambda e: (not e.is_dir(), e.name.lower()))
            except OSError as e:
                self.say(str(e), True)
                cur, flt = cur.parent, ""
                continue
            items = [cur.parent] + [e for e in entries if flt.lower() in e.name.lower()]
            if pre:  # gerade zugeordnete Datei vorauswaehlen
                idx = next((i for i, e in enumerate(items) if e.name == pre), 0)
                pre = None
            idx = max(0, min(idx, len(items) - 1))

            h, w = self.scr.getmaxyx()
            rows = max(1, h - 5)
            top = min(max(top, idx - rows + 1), idx)
            self.scr.erase()
            self.put(0, 0, f" DBC fuer CAN{n} suchen", self.HEAD | curses.A_BOLD, w)
            self.put(1, 0, f" {cur}{'/' if cur != cur.parent else ''}{'   Filter: ' + flt if flt else ''}",
                     curses.A_BOLD, w)
            for i in range(rows):
                j = top + i
                if j >= len(items):
                    break
                e = items[j]
                label = ".." if j == 0 else e.name + ("/" if e.is_dir() else "")
                self.put(2 + i, 0, f" {label}", self.SEL if j == idx else (self.HEAD if e.is_dir() else 0), w)
            self.footer(" Enter: oeffnen/waehlen  Links: hoch  /: Filter  Esc: abbrechen")
            k = self.scr.getch()

            if k in (27, ord("q")):
                return None
            if k in (curses.KEY_DOWN, ord("j")):
                idx += 1
            elif k in (curses.KEY_UP, ord("k")):
                idx -= 1
            elif k == curses.KEY_NPAGE:
                idx += rows
            elif k == curses.KEY_PPAGE:
                idx -= rows
            elif k == curses.KEY_HOME:
                idx = 0
            elif k == curses.KEY_END:
                idx = len(items) - 1
            elif k in (curses.KEY_LEFT, curses.KEY_BACKSPACE, 127, 8):
                pre, cur, flt, idx = cur.name, cur.parent, "", 0
            elif k in (10, 13, curses.KEY_ENTER, curses.KEY_RIGHT):
                e = items[idx]
                if idx == 0:
                    pre, cur, flt, idx = cur.name, cur.parent, "", 0
                elif e.is_dir():
                    cur, flt, idx, top = e, "", 0, 0
                else:
                    return e
            elif k == ord("/"):
                text = self.prompt("Filter: ", flt)
                if text is not None:
                    flt, idx, top = text, 0, 0

    def assign(self, n, text=None):
        if text is None:
            cur = self.cfg.dbc.get(n, "")
            text = self.prompt(f"DBC fuer CAN{n} (Tab: vervollstaendigen, leer: loeschen): ", cur)
        if text is None:
            return
        try:
            self.cfg.assign(n, text)
        except ValueError as e:
            self.say(str(e), True)
            return
        self.channels.pop(n, None)
        self.cfg.save()
        self.say(f"CAN{n}: {self.cfg.dbc[n]}" if n in self.cfg.dbc else f"CAN{n}: Zuordnung geloescht")

    def set_node(self):
        known = sorted({nm for n in self.cfg.dbc for nm in self.channel(n).nodes()})
        text = self.prompt(f"Knoten ({', '.join(known) or 'keine DBC'}): ", self.cfg.node)
        if text is None or not text.strip() or text.strip() == self.cfg.node:
            return
        self.cfg.node = text.strip()
        self.channels.clear()  # TX/RX haengt vom Knoten ab
        self.cfg.save()
        self.dirty = True
        self.say(f"Knoten: {self.cfg.node}")

    def draw_main(self, idx):
        h, w = self.scr.getmaxyx()
        self.put(0, 0, f" MABY convert   {self.cfg.path}   Knoten: {self.cfg.node}{'   * nicht erzeugt' if self.dirty else ''}", self.HEAD | curses.A_BOLD, w)
        self.put(1, 0, f" Ausgabe: {self.cfg.output_dir}", curses.A_DIM, w)
        for n in range(self.cfg.channels):
            y = 3 + n
            if n in self.cfg.dbc:
                try:
                    ch = self.channel(n)
                    tx = sum(ch.is_tx(m) for m in ch.messages)
                    rx = sum(ch.is_rx(m) for m in ch.messages)
                    sel = len(self.cfg.matlab.get(n, ()))
                    info = f"{len(ch.messages)} Nachrichten, {tx} TX, {rx} RX, {sel} angehakt"
                except Exception as e:  # kaputte DBC soll die Liste nicht blockieren
                    info = f"Fehler: {e}"
                line = f" CAN{n}   {self.cfg.dbc[n]}   ({info})"
            else:
                line = f" CAN{n}   - nicht zugeordnet -"
            self.put(y, 0, line, self.SEL if n == idx else 0, w)
        self.footer(" Enter: oeffnen  n: Knoten  e: Pfad  s: suchen  x: loeschen  G: erzeugen  A/N: alle an/ab  ?: Hilfe  q: Ende")

    # -- CAN-Ansicht --------------------------------------------------------------------------------
    def channel_view(self, n):
        try:
            ch = self.channel(n)
        except Exception as e:
            self.say(f"CAN{n}: {e}", True)
            return
        st = {"idx": 0, "top": 0, "focus": 0, "tab": 0, "scroll": 0, "filter": "", "role": 0, "cache": {}}

        def visible():
            f = st["filter"].lower()
            roles = (None, ("TX",), ("RX",), ("TX", "RX"))[st["role"]]
            return [m for m in ch.messages if f in m.name.lower() and (roles is None or ch.role(m) in roles)]

        def previews(m):
            if m.name not in st["cache"]:
                st["cache"][m.name] = ch.previews(m)
            return st["cache"][m.name]

        while True:
            msgs = visible()
            st["idx"] = max(0, min(st["idx"], len(msgs) - 1))
            cur = msgs[st["idx"]] if msgs else None
            self.draw = lambda: self.draw_channel(ch, msgs, st, previews)
            self.scr.erase()
            self.draw()
            k = self.scr.getch()
            h, w = self.scr.getmaxyx()
            page = max(1, h - 6)
            tabs = len(previews(cur)) if cur else 0

            if k in (ord("q"), ord("Q")):
                raise SystemExit(0)
            if k == 27 or (k in (curses.KEY_LEFT, ord("h")) and st["focus"] == 0):
                return
            if k == curses.KEY_RESIZE:
                continue

            if k in (curses.KEY_DOWN, ord("j")):
                if st["focus"] == 0:
                    st["idx"] += 1
                    st["scroll"] = 0
                else:
                    st["scroll"] += 1
            elif k in (curses.KEY_UP, ord("k")):
                if st["focus"] == 0:
                    st["idx"] -= 1
                    st["scroll"] = 0
                else:
                    st["scroll"] = max(0, st["scroll"] - 1)
            elif k == curses.KEY_NPAGE:
                if st["focus"] == 0:
                    st["idx"] += page
                    st["scroll"] = 0
                else:
                    st["scroll"] += page
            elif k == curses.KEY_PPAGE:
                if st["focus"] == 0:
                    st["idx"] -= page
                    st["scroll"] = 0
                else:
                    st["scroll"] = max(0, st["scroll"] - page)
            elif k == curses.KEY_HOME:
                st["idx" if st["focus"] == 0 else "scroll"] = 0
            elif k == curses.KEY_END:
                if st["focus"] == 0:
                    st["idx"] = len(msgs) - 1
                else:
                    st["scroll"] = 10 ** 6
            elif k in (curses.KEY_RIGHT, ord("l")) and cur:
                if st["focus"] == 0:
                    st["focus"] = 1
                elif st["tab"] < tabs - 1:
                    st["tab"] += 1
                    st["scroll"] = 0
            elif k in (curses.KEY_LEFT, ord("h")):  # focus == 1
                if st["tab"] > 0:
                    st["tab"] -= 1
                    st["scroll"] = 0
                else:
                    st["focus"] = 0
            elif k == ord(" ") and cur:
                self.select(n, [cur.name], not ch.selected(cur))
                st["cache"].clear()
            elif k in (ord("a"), ord("n")):
                self.select(n, [m.name for m in msgs], k == ord("a"))
                st["cache"].clear()
            elif k == ord("g"):
                self.run_generate()
            elif k == ord("t"):
                st["role"], st["idx"], st["top"], st["scroll"] = (st["role"] + 1) % 4, 0, 0, 0
            elif k == ord("/"):
                text = self.prompt("Filter: ", st["filter"])
                if text is not None:
                    st["filter"], st["idx"], st["top"], st["scroll"] = text, 0, 0, 0
            elif k == ord("?"):
                self.show_help()

    def draw_channel(self, ch, msgs, st, previews):
        h, w = self.scr.getmaxyx()
        lw = min(max(34, w // 3), 50)
        rows = max(1, h - 5)
        self.put(0, 0, f" CAN{ch.n}  {self.cfg.dbc[ch.n]}  - {len(msgs)}/{len(ch.messages)} Nachrichten"
                       f"  Knoten {self.cfg.node}: {('alle', 'nur TX', 'nur RX', 'TX+RX')[st['role']]}{'  Filter: ' + st['filter'] if st['filter'] else ''}{'   * nicht erzeugt' if self.dirty else ''}", self.HEAD | curses.A_BOLD, w)

        if st["idx"] < st["top"]:
            st["top"] = st["idx"]
        if st["idx"] >= st["top"] + rows:
            st["top"] = st["idx"] - rows + 1
        focus_left = st["focus"] == 0
        self.put(1, 0, " Nachrichten", curses.A_BOLD | (self.HEAD if focus_left else 0), lw)
        for i in range(rows):
            j = st["top"] + i
            if j >= len(msgs):
                break
            m = msgs[j]
            mark = "[x]" if ch.selected(m) else "[ ]"
            line = f" {mark} {ch.role(m)} {m.name}"
            attr = (self.SEL if focus_left else self.SELDIM) if j == st["idx"] else (self.OK if ch.selected(m) else 0)
            self.put(2 + i, 0, line, attr, lw)
        for y in range(1, h - 2):
            self.put(y, lw, "|", curses.A_DIM, 1)

        if not msgs:
            self.footer(" /: Filter  Esc: zurueck  q: Ende")
            return
        cur = msgs[st["idx"]]
        pv = previews(cur)
        st["tab"] = min(st["tab"], len(pv) - 1)
        x = lw + 2
        rw = w - x
        # Reiter
        tabline = ""
        for i, (title, _) in enumerate(pv):
            tabline += (f"[{title}]" if i == st["tab"] else f" {title} ") + " "
        self.put(1, x, tabline[-rw:] if len(tabline) > rw else tabline, curses.A_BOLD | (0 if focus_left else self.HEAD), rw)

        title, body = pv[st["tab"]]
        lang = "matlab" if title == "MATLAB" else ("c" if title.startswith("C:") or title.endswith((".c", ".h")) else None)
        width = max(rw - 1, 10)
        lines = []  # (Text, Klassen je Zeichen)
        for raw, cls in zip(body.split("\n"), highlight(body, lang)):
            first = True
            while first or raw:
                n = width if first else width - 4
                lines.append((raw[:n] if first else "    " + raw[:n], cls[:n] if first else [""] * 4 + cls[:n]))
                raw, cls, first = raw[n:], cls[n:], False
        st["scroll"] = max(0, min(st["scroll"], max(0, len(lines) - rows)))
        for i in range(rows):
            j = st["scroll"] + i
            if j >= len(lines):
                break
            self.put_syntax(2 + i, x, lines[j][0], lines[j][1], rw)
        if len(lines) > rows:
            self.put(h - 3, w - 12, f" {st['scroll'] + 1}-{min(len(lines), st['scroll'] + rows)}/{len(lines)} ", curses.A_DIM)
        self.footer(" Pfeile: navigieren  Leertaste: anhaken  a/n: alle an/ab  g: ERZEUGEN  t: TX/RX  /: Filter  Esc: zurueck  ?: Hilfe  q: Ende")


def main():
    ap = argparse.ArgumentParser(description="TUI zum Erzeugen des CAN-Codes und der MATLAB-Bloecke aus DBCs.")
    ap.add_argument("--config", type=Path, default=DEFAULT_CONFIG,
                    help=f"Konfigurationsdatei (Standard: {DEFAULT_CONFIG})")
    ap.add_argument("--generate", action="store_true", help="ohne TUI erzeugen (C-Code + MATLAB der gespeicherten Auswahl)")
    ap.add_argument("--all", action="store_true", help="mit --generate: alle Nachrichten waehlen")
    args = ap.parse_args()

    if args.config != DEFAULT_CONFIG and not args.config.exists():
        ap.error(f"Konfigurationsdatei nicht gefunden: {args.config}")
    try:
        cfg = load_config(args.config)
    except (ValueError, OSError) as e:
        ap.error(str(e))

    if args.generate:
        if args.all:
            for n in cfg.dbc:
                cfg.matlab[n] = [m.name for m in Channel(cfg, n).messages]
            cfg.save()
        generate(cfg)
        return

    if not sys.stdout.isatty():
        ap.error("TUI braucht ein Terminal (sonst --generate benutzen)")
    os.environ.setdefault("ESCDELAY", "25")
    try:
        curses.wrapper(lambda scr: App(scr, cfg).main_view())
    except SystemExit:
        pass


if __name__ == "__main__":
    main()
