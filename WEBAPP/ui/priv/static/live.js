// MABY – Browserseite der Mess- und Kalibrieroberfläche (LiveView).
//
// Aufbau und Bedienung rendert der Server (LiveView). Hier passiert nur, was im Browser
// schneller ist: Messwerte sammeln und zeichnen. Der Server schickt pro Browser-Tab alle 50 ms
// ein Paket ("samples": {t: [s], values: {name: [wert]}}) mit den Signalen des sichtbaren
// Reiters. Alle Pakete landen in einem gemeinsamen Speicher (`Store`); die Widgets lesen
// daraus. Ein neues Widget sieht so sofort den Verlauf der letzten Sekunden.
(() => {
  "use strict";

  const KEEP_S = 60; // so viele Sekunden behält der Speicher
  const GAP_S = 0.1; // größere Lücken werden im Plot als Unterbrechung gezeichnet

  // ---------------------------------------------------------------- Speicher
  const Store = {
    batches: [], // [{t: [...], values: {name: [...]}}], zeitlich sortiert
    listeners: new Set(),
    resetListeners: new Set(),
    lastT() {
      const b = this.batches[this.batches.length - 1];
      return b ? b.t[b.t.length - 1] : null;
    },
    // live = Paket der laufenden Messung; sonst Verlauf (darf älter sein als der Speicher)
    add(batch, live = true) {
      if (!batch.t || batch.t.length === 0) return;
      const lastT = this.lastT();
      // Zeit springt deutlich zurück (Pi-Anwendung neu gestartet, die Seite blieb offen):
      // alter Verlauf passt nicht mehr dazu -> verwerfen und neu beginnen, statt stehenzubleiben
      if (live && lastT != null && batch.t[0] < lastT - 1.0) this.reset();
      // Wiederholte Pakete (Verlauf nach Wiederverbindung) überspringen
      else if (lastT != null && batch.t[batch.t.length - 1] <= lastT) return;
      this.batches.push(batch);
      const tMin = batch.t[batch.t.length - 1] - KEEP_S;
      while (this.batches.length && this.batches[0].t[this.batches[0].t.length - 1] < tMin) this.batches.shift();
      this.listeners.forEach((fn) => fn(batch));
    },
    reset() {
      this.batches = [];
      this.resetListeners.forEach((fn) => fn());
    },
    // letzter Wert eines Signals (oder undefined)
    last(name) {
      for (let i = this.batches.length - 1; i >= 0; i--) {
        const col = this.batches[i].values[name];
        if (col) for (let j = col.length - 1; j >= 0; j--) if (col[j] != null) return col[j];
      }
      return undefined;
    },
  };

  window.addEventListener("phx:samples", (e) => Store.add(e.detail));
  window.addEventListener("phx:history", (e) => e.detail.batches.forEach((b) => Store.add(b, false)));

  // ---------------------------------------------------------------- Darstellung hell/dunkel
  // "auto" folgt dem Betriebssystem; hell ist für Sonne an der Rennstrecke gedacht.
  const THEMES = ["auto", "light", "dark"];
  const THEME_NAMES = { auto: "automatisch", light: "hell", dark: "dunkel" };
  // Symbol und Text im Knopf wählt CSS nach data-theme; hier nur der Hinweistext
  function labelTheme() {
    const b = document.getElementById("theme-toggle");
    const t = document.documentElement.dataset.theme || "auto";
    if (b) b.title = `Darstellung: ${THEME_NAMES[t]} (klicken zum Wechseln)`;
  }
  window.addEventListener("phx:page-loading-stop", labelTheme);
  document.addEventListener("DOMContentLoaded", labelTheme);
  const css = (v) => getComputedStyle(document.documentElement).getPropertyValue(v).trim();

  function applyTheme(t) {
    document.documentElement.dataset.theme = t;
    try {
      localStorage.setItem("maby-theme", t);
    } catch (_) {}
    labelTheme();
    window.dispatchEvent(new Event("maby:theme"));
  }
  document.addEventListener("click", (e) => {
    if (!e.target.closest("#theme-toggle")) return;
    const cur = document.documentElement.dataset.theme || "auto";
    applyTheme(THEMES[(THEMES.indexOf(cur) + 1) % THEMES.length]);
  });
  window.matchMedia("(prefers-color-scheme: light)").addEventListener("change", () =>
    window.dispatchEvent(new Event("maby:theme")),
  );

  // ---------------------------------------------------------------- Zahlen
  function fmt(v, decimals, isFloat) {
    if (v == null || Number.isNaN(v)) return "–";
    if (decimals !== "" && decimals != null) return Number(v).toFixed(Number(decimals));
    if (!isFloat && Number.isInteger(v)) return String(v);
    const a = Math.abs(v);
    return v.toFixed(a >= 1000 ? 0 : a >= 100 ? 1 : a >= 1 ? 2 : 3);
  }

  // Zeichnen höchstens einmal pro Bildschirmbild
  function throttled(fn) {
    let pending = false;
    return () => {
      if (pending) return;
      pending = true;
      requestAnimationFrame(() => {
        pending = false;
        fn();
      });
    };
  }

  // Schriftgröße so wählen, dass Zahl + Einheit den Platz füllen (hohe Informationsdichte:
  // kleine Widgets bleiben lesbar, große zeigen die Zahl groß). Zeichenzahl genügt als Maß.
  function fitText(box, valueEl, ratio = 0.62) {
    const unit = box.querySelector(".unit");
    const chars = valueEl.textContent.length + (unit ? unit.textContent.length * 0.55 + 0.5 : 0);
    const w = box.clientWidth - 8;
    const h = box.clientHeight;
    const size = Math.max(10, Math.min(h * ratio, w / (Math.max(chars, 2) * 0.62)));
    valueEl.style.fontSize = size + "px";
    if (unit) unit.style.fontSize = Math.max(10, size * 0.45) + "px";
  }

  // Größe beobachten und bei Änderung neu einpassen
  function watchSize(hook, fn) {
    hook.resizer = new ResizeObserver(() => fn());
    hook.resizer.observe(hook.el);
  }

  const Hooks = {};

  // ---------------------------------------------------------------- Zahl
  Hooks.Value = {
    mounted() {
      this.name = this.el.dataset.signal;
      this.out = this.el.querySelector("[data-role=value]");
      this.len = 0;
      this.render = throttled(() => {
        const text = fmt(Store.last(this.name), this.el.dataset.decimals, this.el.dataset.float === "true");
        this.out.textContent = text;
        if (text.length !== this.len) {
          this.len = text.length;
          fitText(this.el, this.out);
        }
      });
      this.listener = (b) => b.values[this.name] && this.render();
      Store.listeners.add(this.listener);
      watchSize(this, () => fitText(this.el, this.out));
      this.render();
    },
    destroyed() {
      Store.listeners.delete(this.listener);
      this.resizer && this.resizer.disconnect();
    },
  };

  // Vom Server gerenderte Zahl (Parameter) einpassen
  Hooks.Fit = {
    mounted() {
      this.fit = () => fitText(this.el, this.el.querySelector("[data-role=value]"), 0.55);
      watchSize(this, this.fit);
      this.fit();
    },
    updated() {
      this.fit();
    },
    destroyed() {
      this.resizer && this.resizer.disconnect();
    },
  };

  // ---------------------------------------------------------------- Tabelle
  // Eine Zeile je Signal; nur Zellen, deren Text sich ändert, werden angefasst
  Hooks.Table = {
    mounted() {
      const decimals = this.el.dataset.decimals;
      this.rows = new Map();
      this.el.querySelectorAll("tr[data-signal]").forEach((tr) => {
        this.rows.set(tr.dataset.signal, { cell: tr.querySelector("[data-role=v]"), float: tr.dataset.float === "true", text: null });
      });
      this.dirty = new Set();
      this.render = throttled(() => {
        this.dirty.forEach((name) => {
          const r = this.rows.get(name);
          const text = fmt(Store.last(name), decimals, r.float);
          if (text !== r.text) {
            r.cell.textContent = text;
            r.text = text;
          }
        });
        this.dirty.clear();
      });
      this.listener = (b) => {
        for (const name of this.rows.keys()) if (b.values[name]) this.dirty.add(name);
        if (this.dirty.size) this.render();
      };
      Store.listeners.add(this.listener);
      this.rows.forEach((_, name) => this.dirty.add(name));
      this.render();
    },
    destroyed() {
      Store.listeners.delete(this.listener);
    },
  };

  // ---------------------------------------------------------------- Balken mit Grenzen
  Hooks.Bar = {
    mounted() {
      const d = this.el.dataset;
      this.name = d.signal;
      const num = (x) => (x === "" || x == null ? null : Number(x));
      this.min = num(d.min) ?? 0;
      this.max = num(d.max) ?? 100;
      this.warn = num(d.warn);
      this.crit = num(d.crit);
      this.out = this.el.querySelector("[data-role=value]");
      this.fill = this.el.querySelector("[data-role=fill]");
      this.valueBox = this.el.querySelector(".bar-value");
      this.render = throttled(() => {
        const v = Store.last(this.name);
        this.out.textContent = fmt(v, null, d.float === "true");
        if (v == null) return;
        const pct = Math.max(0, Math.min(100, ((v - this.min) / (this.max - this.min || 1)) * 100));
        this.fill.style.width = pct + "%";
        const state = this.crit != null && v >= this.crit ? "crit" : this.warn != null && v >= this.warn ? "warn" : "ok";
        this.el.dataset.state = state;
      });
      this.listener = (b) => b.values[this.name] && this.render();
      Store.listeners.add(this.listener);
      watchSize(this, () => fitText(this.valueBox, this.out, 0.8));
      this.render();
    },
    destroyed() {
      Store.listeners.delete(this.listener);
      this.resizer && this.resizer.disconnect();
    },
  };

  // ---------------------------------------------------------------- Zeitverlauf (uPlot)
  // Farben je Darstellung (auf Weiß braucht es dunklere Töne als auf Schwarz)
  const COLORS = {
    dark: ["#f2a900", "#58a6ff", "#3fb950", "#f85149", "#bc8cff", "#39c5cf", "#ff7b72", "#d2a8ff"],
    light: ["#b35c00", "#0550ae", "#116329", "#cf222e", "#6639ba", "#0a7c86", "#953800", "#8250df"],
  };
  const currentTheme = () => (css("--scheme") === "light" ? "light" : "dark");

  // Achsenseiten: 1. links, 2. rechts, 3. links außen, 4. rechts außen
  const SIDES = [3, 1, 3, 1];

  Hooks.Plot = {
    mounted() {
      this.series = JSON.parse(this.el.dataset.series || "[]");
      this.axes = JSON.parse(this.el.dataset.axes || "[]");
      this.names = this.series.map((s) => s.name);
      this.window = Number(this.el.dataset.window || 10);
      this.data = [[], ...this.names.map(() => [])];
      this.lastT = null;
      // Verlauf aus dem Speicher übernehmen
      Store.batches.forEach((b) => this.append(b));
      this.redraw = throttled(() => this.plot && this.plot.setData(this.data));
      this.build();
      this.listener = (b) => {
        if (this.names.some((n) => b.values[n])) {
          this.append(b);
          this.redraw();
        }
      };
      Store.listeners.add(this.listener);
      this.onReset = () => {
        this.data = [[], ...this.names.map(() => [])];
        this.lastT = null;
        this.redraw();
      };
      Store.resetListeners.add(this.onReset);
      watchSize(this, () => this.resize());
      this.onTheme = () => this.rebuild();
      window.addEventListener("maby:theme", this.onTheme);
    },
    destroyed() {
      Store.listeners.delete(this.listener);
      Store.resetListeners.delete(this.onReset);
      window.removeEventListener("maby:theme", this.onTheme);
      this.resizer && this.resizer.disconnect();
      this.plot && this.plot.destroy();
    },
    append(b) {
      if (!this.names.some((n) => b.values[n])) return;
      const [x, ...ys] = this.data;
      // Lücke (Wiederverbindung, Umkonfiguration): Unterbrechung statt Verbindungslinie
      if (this.lastT != null && b.t[0] - this.lastT > GAP_S) {
        x.push(this.lastT + GAP_S / 2);
        ys.forEach((y) => y.push(null));
      }
      for (let i = 0; i < b.t.length; i++) {
        if (this.lastT != null && b.t[i] <= this.lastT) continue;
        x.push(b.t[i]);
        this.names.forEach((n, k) => {
          const col = b.values[n];
          ys[k].push(col ? col[i] : null);
        });
        this.lastT = b.t[i];
      }
      // älter als das Zeitfenster: vorne abschneiden (in Blöcken, das ist billiger)
      const tMin = this.lastT - this.window;
      let cut = 0;
      while (cut < x.length && x[cut] < tMin) cut++;
      if (cut > 200 || (cut > 0 && cut === x.length)) this.data = this.data.map((a) => a.slice(cut));
    },
    size() {
      const r = this.el.getBoundingClientRect();
      const legend = this.el.querySelector(".u-legend");
      const h = r.height - (legend ? legend.offsetHeight : 0) - 4;
      return { width: Math.max(150, Math.floor(r.width)), height: Math.max(60, Math.floor(h)) };
    },
    // y-Bereich einer Achse: feste Grenzen aus den Einstellungen, sonst aus den Daten
    range(i) {
      const a = this.axes[i] || {};
      const fix = (v) => (v === null || v === undefined || v === "" ? null : Number(v));
      const lo = fix(a.min);
      const hi = fix(a.max);
      return (u, dmin, dmax) => {
        if (lo != null && hi != null) return [lo, hi];
        let [amin, amax] = uPlot.rangeNum(dmin ?? 0, dmax ?? 1, 0.1, true);
        return [lo ?? amin, hi ?? amax];
      };
    },
    build() {
      if (!window.uPlot) return;
      const theme = currentTheme();
      const colors = COLORS[theme];
      const muted = css("--muted");
      const line = css("--line");
      const used = [...new Set(this.series.map((s) => s.axis || 0))].sort();

      const scales = { x: { time: false, range: (u, lo, hi) => [hi - this.window, hi] } };
      used.forEach((i) => (scales["y" + i] = { range: this.range(i) }));

      const yAxes = used.map((i, k) => {
        const first = this.series.findIndex((s) => (s.axis || 0) === i);
        const label = (this.axes[i] && this.axes[i].label) || "";
        return {
          scale: "y" + i,
          side: SIDES[k],
          // bei mehreren Achsen in der Farbe ihres ersten Signals, damit die Zuordnung klar ist
          stroke: used.length > 1 ? colors[first % colors.length] : muted,
          grid: { show: k === 0, stroke: line },
          ticks: { stroke: line },
          label: used.length > 1 || label ? label : undefined,
          labelSize: label ? 16 : 0,
          size: 48,
        };
      });

      this.plot = new uPlot(
        {
          ...this.size(),
          legend: { show: this.names.length > 1 },
          cursor: { drag: { x: false, y: false } },
          scales,
          axes: [
            {
              stroke: muted,
              grid: { stroke: line },
              ticks: { stroke: line },
              values: (u, ticks) => ticks.map((t) => (t - (this.lastT || 0)).toFixed(1) + " s"),
            },
            ...yAxes,
          ],
          series: [
            {},
            ...this.series.map((s, i) => ({
              label: s.unit ? `${s.name} [${s.unit}]` : s.name,
              scale: "y" + (s.axis || 0),
              stroke: colors[i % colors.length],
              width: 1.5,
              spanGaps: false,
              points: { show: false },
            })),
          ],
        },
        this.data,
        this.el,
      );
      // Höhe der Legende ist erst nach dem ersten Zeichnen bekannt
      requestAnimationFrame(() => this.resize());
    },
    rebuild() {
      this.plot && this.plot.destroy();
      this.plot = null;
      this.build();
    },
    resize() {
      if (!this.plot) return;
      this.plot.setSize(this.size());
      // die Legende kann bei neuer Breite umbrechen: dann Höhe noch einmal anpassen
      requestAnimationFrame(() => {
        const s = this.size();
        if (this.plot && s.height !== this.plot.height) this.plot.setSize(s);
      });
    },
  };

  // ---------------------------------------------------------------- Raster im Bearbeitungsmodus
  // Verschieben: Widget ziehen und ablegen. Größe: Ecke unten rechts ziehen, wie bei Fenstern;
  // die Größe rastet in Rasterzellen ein und wird beim Loslassen gespeichert.
  Hooks.Grid = {
    mounted() {
      const grid = this.el;
      const editing = () => grid.dataset.edit === "true";

      // --- Größe ändern (Zeigerereignisse: Maus, Stift, Finger)
      grid.addEventListener("pointerdown", (e) => {
        const handle = e.target.closest(".resize-handle");
        if (!handle || !editing()) return;
        e.preventDefault();
        const w = handle.closest(".widget");
        const cs = getComputedStyle(grid);
        const cols = cs.gridTemplateColumns.split(" ").length;
        const gap = parseFloat(cs.columnGap) || 0;
        const colW = (grid.clientWidth - gap * (cols - 1)) / cols;
        const rowH = parseFloat(cs.gridAutoRows) || 28;
        const rect = w.getBoundingClientRect();
        this.resizing = { w, cols, gap, colW, rowH, left: rect.left, top: rect.top, cw: 0, ch: 0 };
        handle.setPointerCapture(e.pointerId);
        w.classList.add("resizing");
      });
      grid.addEventListener("pointermove", (e) => {
        const r = this.resizing;
        if (!r) return;
        r.cw = Math.max(1, Math.min(r.cols, Math.round((e.clientX - r.left + r.gap) / (r.colW + r.gap))));
        r.ch = Math.max(1, Math.min(40, Math.round((e.clientY - r.top + r.gap) / (r.rowH + r.gap))));
        r.w.style.gridColumn = `span ${r.cw}`;
        r.w.style.gridRow = `span ${r.ch}`;
      });
      const stop = () => {
        const r = this.resizing;
        if (!r) return;
        this.resizing = null;
        r.w.classList.remove("resizing");
        if (r.cw && r.ch) this.pushEvent("resize_to", { id: r.w.dataset.id, w: r.cw, h: r.ch });
      };
      grid.addEventListener("pointerup", stop);
      grid.addEventListener("pointercancel", stop);

      // --- Verschieben (Ziehen und Ablegen)
      grid.addEventListener("dragstart", (e) => {
        const w = e.target.closest(".widget");
        if (!w || !editing() || this.resizing || e.target.closest(".resize-handle")) return e.preventDefault();
        this.dragged = w;
        w.classList.add("dragging");
        e.dataTransfer.effectAllowed = "move";
      });
      grid.addEventListener("dragover", (e) => {
        if (!this.dragged) return;
        e.preventDefault();
        const over = e.target.closest(".widget");
        if (!over || over === this.dragged) return;
        const r = over.getBoundingClientRect();
        const after = e.clientX > r.left + r.width / 2;
        over.parentNode.insertBefore(this.dragged, after ? over.nextSibling : over);
      });
      grid.addEventListener("dragend", () => {
        if (!this.dragged) return;
        this.dragged.classList.remove("dragging");
        this.dragged = null;
        const ids = [...grid.querySelectorAll(".widget")].map((w) => w.dataset.id);
        this.pushEvent("reorder", { ids });
      });
    },
  };

  // ---------------------------------------------------------------- Formulare an Controller
  // (Schreiben freischalten/sperren): CSRF-Token aus dem Meta-Tag der Seite einsetzen
  document.addEventListener("submit", (e) => {
    const f = e.target.closest("form.csrf-form");
    if (!f) return;
    f.querySelector("input[name=_csrf_token]").value = document
      .querySelector("meta[name='csrf-token']")
      .getAttribute("content");
  });

  // ---------------------------------------------------------------- Hinweise
  window.addEventListener("phx:toast", (e) => {
    const box = document.getElementById("toasts");
    if (!box) return;
    const el = document.createElement("div");
    el.className = "toast";
    el.textContent = e.detail.message;
    box.append(el);
    setTimeout(() => el.remove(), 4000);
  });

  // ---------------------------------------------------------------- Verbindung
  const csrf = document.querySelector("meta[name='csrf-token']").getAttribute("content");
  const liveSocket = new LiveView.LiveSocket("/live", Phoenix.Socket, {
    hooks: Hooks,
    params: { _csrf_token: csrf },
  });
  // Protokoll jedes Diffs in der Konsole kostet bei 20 Messpaketen/s spürbar Zeit im Browser;
  // nur mit ?debug in der Adresse einschalten
  if (new URLSearchParams(location.search).has("debug")) liveSocket.enableDebug();
  else liveSocket.disableDebug();
  liveSocket.connect();
  window.liveSocket = liveSocket;
  window.MabyStore = Store;
})();
