#!/usr/bin/env python3
"""Grafischer Editor fuer zeitplan.yaml.

Balken mit der Maus verschieben (Startzeit) oder am rechten/linken Rand ziehen (Dauer).
Beim Speichern werden nur die Felder `start` und `dauer` in zeitplan.yaml ueberschrieben,
Kommentare und Formatierung bleiben erhalten.

Start-Regeln (wie in expose.typ):
  start < 0 : direkt nach dem Ende des n-ten AP davor (-1 = Vorgaenger)
  start > 0 : feste Kalenderwoche
Beim Loslassen rastet ein Balken, der genau am Ende eines der 3 Vorgaenger-APs beginnt,
als -1/-2/-3 ein, sonst wird die Kalenderwoche gespeichert.
"""
import re
import subprocess
import sys
import tkinter as tk
import tkinter.font as tkfont
from datetime import date, timedelta
from pathlib import Path
from tkinter import messagebox

import yaml

HERE = Path(__file__).resolve().parent
YAML = HERE / "zeitplan.yaml"

WK_W = 26
EDGE = 6  # Pixel am Balkenrand, die als Resize-Griff zaehlen
GROUP_COLORS = {"Grundlagen": "#8e8e93", "Linux": "#2f7dd1", "AM263P4": "#e0663a", "Querschnitt": "#3a9d6a"}
MONTH_COLORS = ["#dbe8f7", "#fbe3d3", "#dcefe3"]
MONTHS = ["Jan", "Feb", "Mrz", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"]


class Editor:
    def __init__(self, root):
        self.root = root
        root.title("Gantt-Editor – zeitplan.yaml")
        bar = tk.Frame(root)
        bar.pack(fill="x", padx=6, pady=4)
        tk.Button(bar, text="Speichern (Ctrl+S)", command=self.save).pack(side="left")
        tk.Button(bar, text="Speichern + PDF", command=lambda: self.save(build=True)).pack(side="left", padx=4)
        tk.Button(bar, text="Neu laden", command=self.load).pack(side="left")
        tk.Button(bar, text="Fenster füllen", command=self.zoom_fit).pack(side="left", padx=(16, 0))
        tk.Button(bar, text="Wochentage", command=self.zoom_days).pack(side="left", padx=4)
        tk.Button(bar, text="+", command=lambda: self.zoom(+8)).pack(side="left")
        tk.Button(bar, text="–", command=lambda: self.zoom(-8)).pack(side="left")
        self.status = tk.Label(bar, anchor="w")
        self.status.pack(side="left", padx=12)
        self.canvas = tk.Canvas(root, bg="white", highlightthickness=0)
        hbar = tk.Scrollbar(root, orient="horizontal", command=self.canvas.xview)
        self.canvas.config(xscrollcommand=hbar.set)
        hbar.pack(side="bottom", fill="x")
        self.canvas.pack(fill="both", expand=True)
        self.wk_w = WK_W
        self.row_h = 26
        self.head_h = 22
        self.fs = 11
        self.fit = True
        self.label_w = 300
        self.drag = None
        self.dirty = False
        self.canvas.bind("<ButtonPress-1>", self.on_press)
        self.canvas.bind("<B1-Motion>", self.on_move)
        self.canvas.bind("<ButtonRelease-1>", self.on_release)
        self.canvas.bind("<Motion>", self.on_hover)
        self.canvas.bind("<Configure>", lambda e: self.fit and self.redraw())
        self.canvas.bind("<Control-MouseWheel>", self.on_wheel)
        self.canvas.bind("<Control-Button-4>", self.on_wheel)
        self.canvas.bind("<Control-Button-5>", self.on_wheel)
        root.bind("<Control-s>", lambda e: self.save())
        root.protocol("WM_DELETE_WINDOW", self.on_close)
        self.load()

    # ------------------------------------------------------------ Daten
    def load(self):
        self.text = YAML.read_text(encoding="utf-8")
        data = yaml.safe_load(self.text)
        ps = data["projektstart"]
        self.startdate = ps if isinstance(ps, date) else date.fromisoformat(str(ps))
        self.aps = data["arbeitspakete"]
        for ap in self.aps:
            ap["spec"] = int(ap["start"])
            ap["dauer"] = int(ap["dauer"])
        self.resolve()
        font = tkfont.Font(family="TkDefaultFont", size=13)
        title_w = max(font.measure(f"{ap['nr']} {ap['titel']}") for ap in self.aps)
        self.label_w = title_w + 110  # Platz fuer Start-Angabe (-1 / KW45) rechts
        self.dirty = False
        self.redraw()

    def wdate(self, w):
        return self.startdate + timedelta(weeks=w - 1)

    def kw(self, w):
        return self.wdate(w).isocalendar()[1]

    def resolve(self):
        """spec (relativ/KW) -> absolute Projektwoche, gleiche Logik wie expose.typ."""
        for i, ap in enumerate(self.aps):
            s = ap["spec"]
            if s < 0:
                j = i + s
                ap["start"] = 1 if j < 0 else self.aps[j]["start"] + self.aps[j]["dauer"]
            else:
                ap["start"] = next((w for w in range(1, 105) if self.kw(w) == s), 1)

    def encode(self, i):
        """Absolute Startwoche von AP i -> spec (-1..-3 oder KW)."""
        ap = self.aps[i]
        if i == 0 and ap["start"] == 1:
            return -1
        for n in (1, 2, 3):
            j = i - n
            if j >= 0 and self.aps[j]["start"] + self.aps[j]["dauer"] == ap["start"]:
                return -n
        return self.kw(ap["start"])

    # ------------------------------------------------------------ Zeichnen
    def total_weeks(self):
        return max(ap["start"] + ap["dauer"] - 1 for ap in self.aps) + 2

    def x(self, week):  # linke Kante der Projektwoche
        return self.label_w + (week - 1) * self.wk_w

    def zoom(self, d):
        self.fit = False
        self.wk_w = max(10, min(140, self.wk_w + d))
        self.redraw()

    def zoom_days(self):
        """Wochentage lesbar: Tagesspalte >= 12 px."""
        self.fit = False
        self.wk_w = 12 * 7
        self.redraw()

    def zoom_fit(self):
        self.fit = True
        self.redraw()

    def on_wheel(self, ev):
        up = ev.num == 4 or getattr(ev, "delta", 0) > 0
        self.zoom(+6 if up else -6)

    def layout(self):
        """Fit-Modus: Chart fuellt das Fenster (Breite und Hoehe)."""
        cw, ch = self.canvas.winfo_width(), self.canvas.winfo_height()
        n, weeks = len(self.aps), self.total_weeks()
        if self.fit and cw > 50 and ch > 50:
            self.row_h = max(20, min(70, (ch - 4 * 28 - 20) / (n + 0.5)))
        self.head_h = max(18, min(40, self.row_h * 0.8))
        self.fs = max(8, int(self.row_h * 0.36))  # Schriftgroesse in px
        f = tkfont.Font(family="TkDefaultFont", size=-self.fs)
        self.label_w = max(f.measure(f"{ap['nr']} {ap['titel']}") for ap in self.aps) + 8 * self.fs
        if self.fit and cw > 50:
            self.wk_w = max(8, (cw - self.label_w - 20) / weeks)

    def font(self, k=1.0, bold=False):
        return ("", -max(7, int(self.fs * k)), "bold" if bold else "normal")

    def redraw(self):
        c = self.canvas
        c.delete("all")
        self.layout()
        H, R = self.head_h, self.row_h
        weeks = self.total_weeks()
        width = self.label_w + weeks * self.wk_w + 20
        height = H * 3 + len(self.aps) * R + 2.2 * H
        c.config(scrollregion=(0, 0, max(width, c.winfo_width()), max(height, c.winfo_height())))
        mkey = lambda w: self.wdate(w).year * 12 + self.wdate(w).month
        m0 = mkey(1)
        # Kopf: Monate, KW, Wochentage
        w = 1
        while w <= weeks:
            n = 1
            while w + n <= weeks and mkey(w + n) == mkey(w):
                n += 1
            d = self.wdate(w)
            col = MONTH_COLORS[(mkey(w) - m0) % 3]
            c.create_rectangle(self.x(w), 0, self.x(w + n), H, fill=col, outline="#c8c8c8")
            if n * self.wk_w > self.fs * 5:
                c.create_text(self.x(w) + n * self.wk_w / 2, H / 2, text=f"{MONTHS[d.month - 1]} {d.year}", font=self.font(1, True))
            w += n
        day_w = self.wk_w / 7
        wd_names = ["Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"]
        for w in range(1, weeks + 1):
            col = MONTH_COLORS[(mkey(w) - m0) % 3]
            c.create_rectangle(self.x(w), H, self.x(w + 1), H * 2, fill=col, outline="#c8c8c8")
            c.create_text(self.x(w) + self.wk_w / 2, H * 1.5, text=str(self.kw(w)), font=self.font(0.9))
            for k in range(7):
                dd = self.wdate(w) + timedelta(days=k)
                x0 = self.x(w) + k * day_w
                wk_end = dd.weekday() >= 5
                c.create_rectangle(x0, H * 2, x0 + day_w, H * 3, fill="#e4e4e4" if wk_end else "#ffffff", outline="#d0d0d0")
                if wk_end:  # Wochenende hinterlegen
                    c.create_rectangle(x0, H * 3, x0 + day_w, H * 3 + len(self.aps) * R, fill="#f4f4f4", outline="")
                if day_w >= 16:
                    c.create_text(x0 + day_w / 2, H * 2.5, text=wd_names[dd.weekday()], font=self.font(0.7))
                elif day_w >= 9:
                    c.create_text(x0 + day_w / 2, H * 2.5, text=wd_names[dd.weekday()][0], font=self.font(0.7))
            c.create_line(self.x(w), H * 3, self.x(w), H * 3 + len(self.aps) * R, fill="#d8d8d8")
        c.create_text(self.label_w - 6, H * 1.5, text="KW", anchor="e", fill="gray", font=self.font(0.8))
        c.create_text(self.label_w - 6, H * 2.5, text="Tag", anchor="e", fill="gray", font=self.font(0.8))
        # Zeilen
        for i, ap in enumerate(self.aps):
            y = H * 3 + i * R
            rel = str(ap["spec"]) if ap["spec"] < 0 else f"KW{ap['spec']}"
            c.create_text(6, y + R / 2, anchor="w", text=f"{ap['nr']} {ap['titel']}", font=self.font())
            c.create_text(self.label_w - 6, y + R / 2, anchor="e", text=f"({rel})", fill="gray", font=self.font(0.8))
            x0, x1 = self.x(ap["start"]), self.x(ap["start"] + ap["dauer"])
            c.create_rectangle(x0, y + R * 0.15, x1, y + R * 0.85, fill=GROUP_COLORS.get(ap["gruppe"], "#555"),
                               outline="", tags=("bar", f"ap{i}"))
            c.create_text((x0 + x1) / 2, y + R / 2, text=f"{ap['dauer']} W", fill="white", font=self.font(0.9, True),
                          tags=("bar", f"ap{i}"))
        # Start/Ende
        end = max(ap["start"] + ap["dauer"] - 1 for ap in self.aps)
        yb = H * 3 + len(self.aps) * R + H * 0.4
        c.create_text(self.x(1), yb, anchor="nw", text=f"Start {self.wdate(1):%a %d.%m.%Y} (KW {self.kw(1)})", font=self.font(1, True))
        e = self.wdate(end) + timedelta(days=6)
        c.create_text(self.x(end + 1), yb, anchor="ne",
                      text=f"Ende {e:%d.%m.%Y} (KW {self.kw(end)}) – {end} Wochen", font=self.font(1, True))
        self.update_status()

    def update_status(self):
        self.status.config(text="● ungespeicherte Änderungen" if self.dirty else "gespeichert", fg="#c01c28" if self.dirty else "gray")

    # ------------------------------------------------------------ Maus
    def hit(self, ev):
        cx, cy = self.canvas.canvasx(ev.x), self.canvas.canvasy(ev.y)
        i = int((cy - self.head_h * 3) // self.row_h)
        if not 0 <= i < len(self.aps) or cy < self.head_h * 3:
            return None
        ap = self.aps[i]
        x0, x1 = self.x(ap["start"]), self.x(ap["start"] + ap["dauer"])
        if not x0 <= cx <= x1:
            return None
        mode = "left" if cx - x0 < EDGE else "right" if x1 - cx < EDGE else "move"
        return i, mode, cx

    def on_hover(self, ev):
        h = self.hit(ev)
        self.canvas.config(cursor="" if not h else "sb_h_double_arrow" if h[1] != "move" else "fleur")

    def on_press(self, ev):
        h = self.hit(ev)
        if h:
            i, mode, cx = h
            ap = self.aps[i]
            self.drag = dict(i=i, mode=mode, cx=cx, start=ap["start"], dauer=ap["dauer"], spec=ap["spec"])

    def on_move(self, ev):
        d = self.drag
        if not d:
            return
        dw = round((self.canvas.canvasx(ev.x) - d["cx"]) / self.wk_w)
        ap = self.aps[d["i"]]
        s, n = d["start"], d["dauer"]
        if d["mode"] == "move":
            ap["start"] = max(1, s + dw)
        elif d["mode"] == "right":
            ap["dauer"] = max(1, n + dw)
        else:  # left: Ende bleibt
            ns = min(max(1, s + dw), s + n - 1)
            ap["start"], ap["dauer"] = ns, n - (ns - s)
        # Spaetere relative APs folgen live
        ap["spec"] = self.kw(ap["start"]) if d["mode"] != "right" else d["spec"]
        self.resolve()
        self.redraw()

    def on_release(self, ev):
        d, self.drag = self.drag, None
        if not d:
            return
        i = d["i"]
        ap = self.aps[i]
        if (ap["start"], ap["dauer"]) != (d["start"], d["dauer"]):
            ap["spec"] = self.encode(i) if d["mode"] != "right" else d["spec"]
            self.dirty = True
        self.resolve()
        self.redraw()

    # ------------------------------------------------------------ Speichern
    def save(self, build=False):
        text = self.text
        for i, ap in enumerate(self.aps):
            pat = re.compile(r"^(.*\bid:\s*" + re.escape(ap["id"]) + r"\s*,.*?)start:\s*-?\d+(.*?)dauer:\s*\d+", re.M)
            text, n = pat.subn(lambda m: f"{m.group(1)}start: {ap['spec']}{m.group(2)}dauer: {ap['dauer']}", text, count=1)
            if n != 1:
                messagebox.showerror("Fehler", f"Zeile für AP '{ap['id']}' in zeitplan.yaml nicht gefunden.")
                return
        YAML.write_text(text, encoding="utf-8")
        self.text = text
        self.dirty = False
        self.update_status()
        if build:
            r = subprocess.run(["typst", "compile", "expose.typ"], cwd=HERE, capture_output=True, text=True)
            if r.returncode:
                messagebox.showerror("typst-Fehler", r.stderr[-1500:])
            else:
                self.status.config(text="gespeichert + expose.pdf gebaut", fg="#26a269")

    def on_close(self):
        if self.dirty and not messagebox.askyesno("Beenden", "Ungespeicherte Änderungen verwerfen?"):
            return
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    root.geometry("1500x800")
    Editor(root)
    root.mainloop()
