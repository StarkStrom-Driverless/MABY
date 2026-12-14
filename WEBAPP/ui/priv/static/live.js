// MABY ControlDesk – Browserseite der LiveView-Oberfläche.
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
    add(batch) {
      if (!batch.t || batch.t.length === 0) return;
      const last = this.batches[this.batches.length - 1];
      // Wiederholte Pakete (Verlauf nach Wiederverbindung) überspringen
      if (last && batch.t[batch.t.length - 1] <= last.t[last.t.length - 1]) return;
      this.batches.push(batch);
      const tMin = batch.t[batch.t.length - 1] - KEEP_S;
      while (this.batches.length && this.batches[0].t[this.batches[0].t.length - 1] < tMin) this.batches.shift();
      this.listeners.forEach((fn) => fn(batch));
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
  window.addEventListener("phx:history", (e) => e.detail.batches.forEach((b) => Store.add(b)));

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

  const Hooks = {};

  // ---------------------------------------------------------------- Zahl
  Hooks.Value = {
    mounted() {
      this.name = this.el.dataset.signal;
      this.out = this.el.querySelector("[data-role=value]");
      this.render = throttled(() => {
        this.out.textContent = fmt(Store.last(this.name), this.el.dataset.decimals, this.el.dataset.float === "true");
      });
      this.listener = (b) => b.values[this.name] && this.render();
      Store.listeners.add(this.listener);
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
      this.render();
    },
    destroyed() {
      Store.listeners.delete(this.listener);
    },
  };

  // ---------------------------------------------------------------- Zeitverlauf (uPlot)
  const COLORS = ["#f2a900", "#58a6ff", "#3fb950", "#f85149", "#bc8cff", "#39c5cf", "#ff7b72", "#d2a8ff"];

  Hooks.Plot = {
    mounted() {
      this.series = JSON.parse(this.el.dataset.series || "[]");
      this.names = this.series.map((s) => s.name);
      this.window = Number(this.el.dataset.window || 10);
      this.data = [[], ...this.names.map(() => [])];
      this.lastT = null;
      // Verlauf aus dem Speicher übernehmen
      Store.batches.forEach((b) => this.append(b));
      this.build();
      this.listener = (b) => {
        if (this.names.some((n) => b.values[n])) {
          this.append(b);
          this.redraw();
        }
      };
      Store.listeners.add(this.listener);
      this.redraw = throttled(() => this.plot && this.plot.setData(this.data));
      this.resizer = new ResizeObserver(() => this.resize());
      this.resizer.observe(this.el);
    },
    destroyed() {
      Store.listeners.delete(this.listener);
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
    build() {
      if (!window.uPlot) return;
      const axis = { stroke: "#8b95a3", grid: { stroke: "#262c35" }, ticks: { stroke: "#262c35" } };
      this.plot = new uPlot(
        {
          ...this.size(),
          legend: { show: this.names.length > 1 },
          cursor: { drag: { x: false, y: false } },
          scales: {
            x: {
              time: false,
              range: (u, lo, hi) => [hi - this.window, hi],
            },
          },
          axes: [{ ...axis, values: (u, ticks) => ticks.map((t) => (t - (this.lastT || 0)).toFixed(1) + " s") }, axis],
          series: [
            {},
            ...this.series.map((s, i) => ({
              label: s.unit ? `${s.name} [${s.unit}]` : s.name,
              stroke: COLORS[i % COLORS.length],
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

  // ---------------------------------------------------------------- Widgets ziehen (Bearbeitungsmodus)
  Hooks.Reorder = {
    mounted() {
      this.el.addEventListener("dragstart", (e) => {
        const w = e.target.closest(".widget");
        if (!w || this.el.dataset.edit !== "true") return e.preventDefault();
        this.dragged = w;
        w.classList.add("dragging");
        e.dataTransfer.effectAllowed = "move";
      });
      this.el.addEventListener("dragover", (e) => {
        if (!this.dragged) return;
        e.preventDefault();
        const over = e.target.closest(".widget");
        if (!over || over === this.dragged) return;
        const r = over.getBoundingClientRect();
        const after = e.clientX > r.left + r.width / 2;
        over.parentNode.insertBefore(this.dragged, after ? over.nextSibling : over);
      });
      this.el.addEventListener("dragend", () => {
        if (!this.dragged) return;
        this.dragged.classList.remove("dragging");
        this.dragged = null;
        const ids = [...this.el.querySelectorAll(".widget")].map((w) => w.dataset.id);
        this.pushEvent("reorder", { ids });
      });
    },
  };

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
  liveSocket.connect();
  window.liveSocket = liveSocket;
  window.MabyStore = Store;
})();
