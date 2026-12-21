// MABY – bisherige Oberfläche, Browser-Seite (ohne Build-Schritt, ohne Internet lauffähig)
"use strict";

const COLORS = ["#f2a900", "#58a6ff", "#3fb950", "#f85149", "#bc8cff", "#39c5cf", "#ff7b72", "#d2a8ff", "#7ee787", "#ffa657"];
const WINDOW_S = 10; // sichtbares Zeitfenster im Plot

const state = {
  signals: {},        // name -> Signal aus der A2L
  selected: new Set(),
  live: [],           // aktuell gemessene Signale (Reihenfolge = Plot-Reihenfolge)
  data: null,         // [t[], s1[], s2[], ...]
  t0: null,
  plot: null,
  status: {},
  rightAxis: new Set(), // Signale auf der rechten y-Achse (Klick auf die Kachel)
};

const $ = (sel) => document.querySelector(sel);
const api = async (method, url, body) => {
  const res = await fetch(url, {
    method,
    headers: body ? { "Content-Type": "application/json" } : {},
    body: body ? JSON.stringify(body) : undefined,
  });
  const json = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(json.detail || res.statusText);
  return json;
};

function toast(msg, kind = "") {
  const el = document.createElement("div");
  el.className = `toast ${kind}`;
  el.textContent = msg;
  $("#toasts").append(el);
  setTimeout(() => el.remove(), 4000);
}

const fmt = (v, s) => {
  if (v == null || Number.isNaN(v)) return "–";
  // Ganzzahlige Datentypen ohne Nachkommastellen; FLOAT32/FLOAT64 (Simulink: meist double) mit
  if (s && !String(s.datatype).startsWith("FLOAT")) return String(Math.round(v));
  const a = Math.abs(v);
  return v.toFixed(a >= 1000 ? 0 : a >= 100 ? 1 : 2);
};

// ---------------------------------------------------------------- Signale
async function loadSignals() {
  const res = await api("GET", "/api/signals");
  state.signals = {}; // A2L kann sich geändert haben (z. B. neue Datei auf dem Pi)
  res.signals.forEach((s) => (state.signals[s.name] = s));
  renderEvents(res.events, res.default_event);
  renderSignalList();
}

// Raster kommen vom Steuergerät (nach jedem Verbindungsaufbau neu abfragen)
function renderEvents(events, def) {
  const current = $("#event").value;
  const pick = events.includes(current) ? current : def;
  $("#event").innerHTML = events.map((e) => `<option ${e === pick ? "selected" : ""}>${e}</option>`).join("");
}

function renderSignalList() {
  const q = $("#search").value.trim().toLowerCase();
  const items = Object.values(state.signals)
    .filter((s) => s.kind === "MEASUREMENT")
    .filter((s) => !q || s.name.toLowerCase().includes(q) || s.description.toLowerCase().includes(q));
  $("#signal-list").innerHTML = items
    .map(
      (s) => `<li title="${s.description} · ${s.address} · ${s.datatype}">
        <input type="checkbox" id="cb-${s.name}" data-name="${s.name}" ${state.selected.has(s.name) ? "checked" : ""}>
        <label for="cb-${s.name}"><span>${s.name}</span><span class="unit">${s.unit}</span></label></li>`
    )
    .join("");
}

$("#search").addEventListener("input", renderSignalList);
$("#signal-list").addEventListener("change", (e) => {
  const n = e.target.dataset.name;
  if (!n) return;
  e.target.checked ? state.selected.add(n) : state.selected.delete(n);
});

$("#btn-start").addEventListener("click", async () => {
  try {
    await api("POST", "/api/daq", { signals: [...state.selected], event: $("#event").value });
    toast("Messung gestartet", "ok");
  } catch (err) {
    toast(err.message, "err");
  }
});
$("#btn-stop").addEventListener("click", () => api("DELETE", "/api/daq").catch((e) => toast(e.message, "err")));

// ---------------------------------------------------------------- Live-Anzeige
function setupLive(names) {
  state.live = names;
  state.data = [[], ...names.map(() => [])];
  state.t0 = null;
  $("#tiles").innerHTML = names
    .map((n, i) => {
      const s = state.signals[n];
      const side = state.rightAxis.has(n) ? "rechts" : "links";
      return `<div class="tile" data-name="${n}" title="Klick: Achse wechseln (${side})" style="--c:${COLORS[i % COLORS.length]}">
        <div class="name">${n}<span class="axis">${state.rightAxis.has(n) ? "▸ rechts" : ""}</span></div>
        <div class="value" id="v-${n}">–<small>${s.unit}</small></div></div>`;
    })
    .join("");

  buildPlot();
}

function buildPlot() {
  const names = state.live;
  if (state.plot) state.plot.destroy();
  const el = $("#plot");
  const useRight = names.some((n) => state.rightAxis.has(n));
  state.plot = new uPlot(
    {
      width: el.clientWidth,
      height: plotHeight(),
      scales: { x: { time: false } },
      axes: [
        { stroke: "#8b95a3", grid: { stroke: "#262c35" }, label: "Zeit [s]" },
        { stroke: "#8b95a3", grid: { stroke: "#262c35" }, scale: "y" },
        ...(useRight ? [{ stroke: "#8b95a3", grid: { show: false }, scale: "y2", side: 1 }] : []),
      ],
      series: [
        { label: "t [s]", value: (u, v) => (v == null ? "–" : v.toFixed(3)) },
        ...names.map((n, i) => ({
          label: `${n} [${state.signals[n].unit}]`,
          stroke: COLORS[i % COLORS.length],
          width: 1.5,
          scale: state.rightAxis.has(n) ? "y2" : "y",
          value: (u, v) => fmt(v, state.signals[n]),
        })),
      ],
    },
    state.data,
    el
  );
}

function onDaq(msg) {
  const names = Object.keys(msg.values);
  if (names.join() !== state.live.join()) setupLive(names);
  if (state.t0 === null) state.t0 = msg.t[0];
  const d = state.data;
  // Verlauf nach (Wieder-)Verbindung: schon vorhandene Werte überspringen
  const last = d[0].length ? d[0][d[0].length - 1] + state.t0 : -Infinity;
  msg.t.forEach((t, k) => {
    if (t <= last) return;
    const x = t - state.t0;
    const prev = d[0].length ? d[0][d[0].length - 1] : null;
    // Lücke im Datenstrom (> 50 ms ohne Abtastung): Linie unterbrechen statt quer durchzuziehen
    if (prev !== null && x - prev > 0.05) {
      d[0].push(prev + 0.001);
      names.forEach((n, i) => d[i + 1].push(null));
    }
    d[0].push(x);
    names.forEach((n, i) => d[i + 1].push(msg.values[n][k]));
  });
  const tMax = d[0][d[0].length - 1];
  let cut = 0;
  while (cut < d[0].length && d[0][cut] < tMax - WINDOW_S) cut++;
  if (cut) d.forEach((arr) => arr.splice(0, cut));
  state.dirty = true;
  names.forEach((n) => {
    const v = msg.values[n][msg.values[n].length - 1];
    const el = document.getElementById(`v-${n}`);
    if (el) el.firstChild.nodeValue = fmt(v, state.signals[n]);
  });
}

// Nur neu zeichnen, wenn neue Daten da sind (sonst zeichnet uPlot 60×/s alle Punkte neu)
function redraw() {
  if (state.dirty && state.plot && state.data && state.data[0].length) {
    state.plot.setData(state.data);
    state.dirty = false;
  }
  requestAnimationFrame(redraw);
}
requestAnimationFrame(redraw);
const plotHeight = () => Math.max($("#plot").clientHeight - 70, 240); // Platz für die Legende
window.addEventListener("resize", () => {
  if (state.plot) state.plot.setSize({ width: $("#plot").clientWidth, height: plotHeight() });
});
$("#tiles").addEventListener("click", (e) => {
  const tile = e.target.closest(".tile");
  if (!tile) return;
  const n = tile.dataset.name;
  state.rightAxis.has(n) ? state.rightAxis.delete(n) : state.rightAxis.add(n);
  tile.querySelector(".axis").textContent = state.rightAxis.has(n) ? "▸ rechts" : "";
  buildPlot();
});

// ---------------------------------------------------------------- Parameter
async function loadParams() {
  const values = await api("GET", "/api/params");
  const rows = Object.values(state.signals).filter((s) => s.kind === "CHARACTERISTIC");
  $("#param-table tbody").innerHTML = rows
    .map(
      (s) => `<tr id="row-${s.name}">
        <td class="name">${s.name}<small>${s.description}</small></td>
        <td class="val"><input type="number" step="any" id="p-${s.name}" value="${fmt(values[s.name], s)}"> ${s.unit === "-" ? "" : s.unit}</td>
        <td class="range">${s.lower} … ${s.upper}</td>
        <td><button data-write="${s.name}" class="write">Schreiben</button></td></tr>`
    )
    .join("");
  document.querySelectorAll("button.write").forEach((b) => (b.disabled = !state.status.write_allowed));
}

async function writeParam(name) {
  const input = document.getElementById(`p-${name}`);
  const value = Number(input.value);
  const s = state.signals[name];
  if (!Number.isFinite(value) || value < s.lower || value > s.upper) {
    toast(`${name}: Wert muss zwischen ${s.lower} und ${s.upper} liegen`, "err");
    return;
  }
  try {
    const res = await api("POST", "/api/param", { name, value });
    input.value = fmt(res.value, s);
  } catch (err) {
    toast(err.message, "err");
  }
}

$("#param-table").addEventListener("click", (e) => {
  if (e.target.dataset.write) writeParam(e.target.dataset.write);
});
$("#param-table").addEventListener("keydown", (e) => {
  if (e.key === "Enter" && e.target.id.startsWith("p-")) writeParam(e.target.id.slice(2));
});
$("#btn-flash").addEventListener("click", () =>
  api("POST", "/api/flash").then(() => toast("Im Flash gespeichert", "ok")).catch((e) => toast(e.message, "err"))
);

function onParam(msg) {
  const input = document.getElementById(`p-${msg.name}`);
  if (input && document.activeElement !== input) input.value = fmt(msg.value, state.signals[msg.name]);
  const row = document.getElementById(`row-${msg.name}`);
  if (row) {
    row.classList.remove("flash");
    void row.offsetWidth;
    row.classList.add("flash");
  }
  toast(`${msg.name} = ${fmt(msg.value, state.signals[msg.name])} (${msg.by})`);
}

// ---------------------------------------------------------------- Status
function chip(id, cls, text) {
  const el = $(id);
  el.className = `chip ${cls}`;
  el.textContent = text;
}

function onStatus(st) {
  const wasConnected = state.status.connected;
  state.status = st;
  chip("#chip-ecu", st.connected ? "ok" : "bad", st.connected ? "Steuergerät verbunden" : "Steuergerät getrennt");
  chip("#chip-epk", !st.connected ? "" : st.epk_ok ? "ok" : "bad", st.epk_ok ? "EPK ok" : "EPK passt nicht");
  $("#chip-epk").title = st.connected
    ? `A2L passt zur Firmware?\nSteuergerät: ${st.epk_ecu ?? "–"}\nA2L: ${st.epk_a2l ?? "–"}`
    : "A2L passt zur Firmware?";
  chip("#chip-rate", "info", st.daq_running ? `${st.sample_rate_hz} Hz` : "– Hz");
  chip("#chip-load", "info", st.daq_running ? `Bus ${st.bus_load_pct} %` : "Bus –");
  // Messqualität: Verluste beim Steuergerät, Empfangspausen, Wiederverbindungen
  const bad = st.lost_samples > 0 || st.max_gap_ms > 100 || st.reconnects > 0;
  chip("#chip-quality", st.daq_running ? (bad ? "warn" : "ok") : "info",
    st.daq_running ? `Verlust ${st.lost_samples} · Pause ${st.max_gap_ms} ms` + (st.reconnects ? ` · ${st.reconnects}× neu verbunden` : "") : "Verlust –");
  $("#live-info").textContent = st.daq_running ? `${st.daq_signals.length} Signale · Raster ${st.daq_event}` : "";
  document.querySelectorAll("button.write, #btn-flash").forEach((b) => (b.disabled = !st.write_allowed));
  $("#btn-start").disabled = !st.connected;
  $("#daq-hint").textContent = st.last_error && !st.connected ? st.last_error : "Signale auswählen und Messung starten.";
  if (st.connected && !wasConnected) {
    loadSignals().then(loadParams).catch(() => {});
  }
  if (st.daq_running && state.selected.size === 0) {
    st.daq_signals.forEach((n) => state.selected.add(n));
    renderSignalList();
  }
}

// ---------------------------------------------------------------- WebSocket mit automatischer Wiederverbindung (NF-04)
// Statistik im Browser (Konsole: mabyStats): Wiederverbindungen, Lücken im empfangenen Datenstrom
// (Zeit des Steuergeräts) und längste Pause zwischen zwei Nachrichten. So lässt sich
// unterscheiden, ob Daten beim Browser fehlen oder er sie nur verspätet zeichnet.
const wsStats = (window.mabyStats = { opens: 0, gaps: 0, lastT: null, lastMsg: null, maxPauseMs: 0 });

function wsChip() {
  const neu = wsStats.opens > 1 ? ` · ${wsStats.opens - 1}× neu` : "";
  const lk = wsStats.gaps ? ` · ${wsStats.gaps} Lücken` : "";
  chip("#chip-ws", wsStats.gaps || wsStats.opens > 1 ? "warn" : "ok", `Browser verbunden${neu}${lk}`);
  $("#chip-ws").title = `Verbindung Browser ↔ Pi · längste Pause zwischen Nachrichten: ${Math.round(wsStats.maxPauseMs)} ms`;
}

function trackDaq(msg) {
  const now = performance.now();
  if (wsStats.lastMsg !== null) wsStats.maxPauseMs = Math.max(wsStats.maxPauseMs, now - wsStats.lastMsg);
  wsStats.lastMsg = now;
  // Messung neu gestartet (anderes Signal-Set oder Zeit springt zurück): keine Lücke
  const key = Object.keys(msg.values).join();
  if (key !== wsStats.key || (wsStats.lastT !== null && msg.t[0] < wsStats.lastT)) wsStats.lastT = null;
  wsStats.key = key;
  if (!state.status.daq_running) wsStats.lastT = null;
  if (msg.history) {
    // Verlauf nach Wiederverbindung: Lücke ist damit gefüllt, wenn er sie überdeckt
    if (wsStats.lastT !== null && msg.t[0] <= wsStats.lastT + 0.05) wsStats.lastT = Math.max(wsStats.lastT, msg.t[msg.t.length - 1]);
    return;
  }
  if (wsStats.lastT !== null && msg.t[0] - wsStats.lastT > 0.05) {
    wsStats.gaps++;
    console.warn(`[MABY] Lücke im Datenstrom: ${((msg.t[0] - wsStats.lastT) * 1000).toFixed(0)} ms bei t=${msg.t[0].toFixed(2)}`);
    wsChip();
  }
  wsStats.lastT = msg.t[msg.t.length - 1];
}

async function connectWs() {
  try {
    const { token } = await api("GET", "/api/token");
    const ws = new WebSocket(`${location.protocol === "https:" ? "wss" : "ws"}://${location.host}/ws?token=${token}`);
    // Lebenszeichen an den Server: Bandit schließt WebSockets, über die 60 s lang nichts
    // hereinkommt – ohne das hat sich der Browser jede Minute neu verbunden (mit Lücke)
    const ping = setInterval(() => ws.readyState === WebSocket.OPEN && ws.send("ping"), 15000);
    ws.addEventListener("close", () => clearInterval(ping));
    ws.onopen = () => {
      wsStats.retry = false;
      wsStats.opens++;
      if (wsStats.opens > 1) console.warn("[MABY] WebSocket neu verbunden");
      wsChip();
    };
    ws.onmessage = (ev) => {
      const msg = JSON.parse(ev.data);
      if (msg.type === "daq") {
        trackDaq(msg);
        onDaq(msg);
      }
      else if (msg.type === "status") onStatus(msg.status);
      else if (msg.type === "param") onParam(msg);
      else if (msg.type === "info") toast(msg.message, "ok");
    };
    ws.onclose = () => {
      chip("#chip-ws", "bad", "Browser getrennt – verbinde neu …");
      // erster Versuch sofort, danach alle 1,5 s
      setTimeout(connectWs, wsStats.retry ? 1500 : 200);
      wsStats.retry = true;
    };
  } catch {
    chip("#chip-ws", "bad", "Browser getrennt – verbinde neu …");
    setTimeout(connectWs, 1500);
  }
}

api("GET", "/api/version")
  .then((v) => ($("#app-version").textContent = v.version))
  .catch(() => {});
loadSignals().then(connectWs);
