// Dashboard: polls /api/state (meters, pitch, spectrum) and sends changes on input, debounced per control.
const $ = (id) => document.getElementById(id);
const FS = 48000;
const BANDS = [["low", 80, "80"], ["peak", 250, "250"], ["peak", 800, "800"], ["peak", 2500, "2.5k"], ["peak", 6000, "6k"], ["high", 12000, "12k"]];
const NOTES = ["C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"];
const NOTE_NAMES = NOTES.map((n) => n.replace("♯", "#"));

const stripsEl = $("strips");
const statusEl = $("status");
const masterGain = $("master-gain");
const masterDb = $("master-db");
const masterLevel = $("master-level");
const monitorBtn = $("monitor");
const boardGain = $("board-gain");
const padsEl = $("pads");
const emptyEl = $("empty");

const pending = {};
const fmt = (v) => (Number(v) > 0 ? "+" : "") + Number(v).toFixed(1);
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));
const pct = (v) => Math.round(v * 100) + " %";

async function call(path, body, method = "POST") {
  const opts = { method, headers: { "Content-Type": "application/json" } };
  if (body !== undefined) opts.body = JSON.stringify(body);
  const r = await fetch(path, opts);
  if (!r.ok) throw new Error(await r.text());
  return r.json();
}

// Latest value wins: 30 ms debounce per key, so a drag does not flood the engine.
function send(key, path, body) {
  clearTimeout(pending[key]);
  pending[key] = setTimeout(() => call(path, body).then(render).catch(showError), 30);
}
function now(path, body) { return call(path, body).then(render).catch(showError); }

function showError(e) { setStatus(String(e.message || e).slice(0, 90), true); }
function setStatus(text, err = false) {
  statusEl.textContent = text;
  statusEl.className = "status " + (err ? "err" : "ok");
}

// Peak (linear) to bar height: -60 dB to 0 dB across the meter.
function levelPct(peak) {
  const db = peak > 0 ? 20 * Math.log10(peak) : -90;
  return clamp(((db + 60) / 60) * 100, 0, 100);
}

// ---- Tabs: gradient lens slides under the active tab
const tabs = [...document.querySelectorAll('[role="tab"]')];
const lens = document.querySelector(".lens");
function selectTab(tab) {
  const idx = tabs.indexOf(tab);
  tabs.forEach((t) => {
    const on = t === tab;
    t.setAttribute("aria-selected", String(on));
    t.tabIndex = on ? 0 : -1;
    $(t.getAttribute("aria-controls")).hidden = !on;
  });
  lens.className = "lens s" + idx;
}
function activeTabIndex() { return tabs.findIndex((t) => t.getAttribute("aria-selected") === "true"); }
tabs.forEach((t, i) => {
  t.addEventListener("click", () => selectTab(t));
  t.addEventListener("keydown", (e) => {
    if (e.key !== "ArrowRight" && e.key !== "ArrowLeft") return;
    const next = tabs[(i + (e.key === "ArrowRight" ? 1 : tabs.length - 1)) % tabs.length];
    next.focus();
    selectTab(next);
  });
});

// ---- Knob: vertical drag, arrows, double-click resets
let knobUid = 0;
function makeKnob(parent, o) {
  const id = "kg" + ++knobUid;
  const el = document.createElement("div");
  el.className = "knob";
  el.tabIndex = 0;
  el.setAttribute("role", "slider");
  el.setAttribute("aria-label", o.label);
  el.setAttribute("aria-valuemin", o.min);
  el.setAttribute("aria-valuemax", o.max);
  el.innerHTML = `
    <svg viewBox="0 0 66 66" aria-hidden="true">
      <defs><linearGradient id="${id}" x1="0" y1="1" x2="1" y2="0">
        <stop offset="0" stop-color="#4fd8ff"/><stop offset="1" stop-color="#ff4fd8"/></linearGradient></defs>
      <circle class="track" cx="33" cy="33" r="26"/>
      <path class="arc" d=""/>
      <circle class="cap" cx="33" cy="33" r="18"/>
      <line class="pointer" x1="33" y1="33" x2="33" y2="20"/>
    </svg>
    <span class="kname"></span><span class="kval"></span>`;
  el.querySelector(".arc").style.stroke = `url(#${id})`;
  el.querySelector(".kname").textContent = o.label;
  parent.appendChild(el);

  let value = o.value, dragging = null;
  const frac = (v) => (v - o.min) / (o.max - o.min);
  const snap = (v) => Math.round(clamp(v, o.min, o.max) / o.step) * o.step;
  const pt = (d) => [33 + 26 * Math.sin((d * Math.PI) / 180), 33 - 26 * Math.cos((d * Math.PI) / 180)];
  function draw() {
    const f = frac(value), deg = -135 + 270 * f;
    const [x0, y0] = pt(-135), [x1, y1] = pt(deg);
    el.querySelector(".arc").setAttribute("d", f < 0.005 ? "" : `M${x0},${y0} A26,26 0 ${270 * f > 180 ? 1 : 0} 1 ${x1},${y1}`);
    const [px, py] = pt(deg);
    const ptr = el.querySelector(".pointer");
    ptr.setAttribute("x2", 33 + (px - 33) * 0.6);
    ptr.setAttribute("y2", 33 + (py - 33) * 0.6);
    el.querySelector(".kval").textContent = o.fmt(value);
    el.setAttribute("aria-valuenow", value);
  }
  function commit(v) {
    value = snap(v);
    draw();
    o.onChange(value);
  }
  el.addEventListener("pointerdown", (e) => {
    dragging = { y: e.clientY, v: value };
    el.setPointerCapture(e.pointerId);
  });
  el.addEventListener("pointermove", (e) => {
    if (dragging) commit(dragging.v + ((dragging.y - e.clientY) / 160) * (o.max - o.min));
  });
  el.addEventListener("pointerup", () => (dragging = null));
  el.addEventListener("pointercancel", () => (dragging = null));
  el.addEventListener("dblclick", () => commit(o.def));
  el.addEventListener("keydown", (e) => {
    const k = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key];
    if (k) { e.preventDefault(); commit(value + k * o.step); }
    if (e.key === "Home") commit(o.min);
    if (e.key === "End") commit(o.max);
  });
  draw();
  return { set(v) { if (!dragging && v !== undefined) { value = v; draw(); } } };
}

// ---- Analyser: 48 bars from the server's log-spaced spectrum
const bars = [];
for (let i = 0; i < 48; i++) {
  const b = document.createElement("i");
  $("bars").appendChild(b);
  bars.push(b);
}
function drawSpectrum(spec) {
  spec.forEach((v, i) => { bars[i].style.height = Math.round(v * 100) + "%"; });
}

// ---- Mixeur
function stripEl(i, s, buses) {
  const el = document.createElement("section");
  el.className = "strip card";
  el.innerHTML = `
    <div class="strip-name"></div>
    <div class="fader">
      <div class="meter" aria-hidden="true"><div class="level"></div></div>
      <input class="gain" type="range" min="-60" max="12" step="0.5" aria-label="Volume ${i + 1}">
    </div>
    <output class="db"></output>
    <input class="pan" type="range" min="-1" max="1" step="0.05" aria-label="Panoramique ${i + 1}">
    <div class="row">
      <button class="mute" type="button" aria-pressed="false">Muet</button>
      <button class="nr" type="button" aria-pressed="false" aria-label="Anti-bruit ${i + 1}">Bruit</button>
    </div>
    <div class="sends" role="group" aria-label="Envois vers les bus"></div>`;
  el.querySelector(".strip-name").textContent = s.name;
  el.querySelector(".sends").replaceChildren(...buses.map((b, k) => {
    const btn = document.createElement("button");
    btn.type = "button"; btn.className = "pill send"; btn.setAttribute("aria-pressed", "false");
    btn.textContent = b.name;
    btn.addEventListener("click", () => {
      const next = lastState.strips[i].sends.map((v, j) => (j === k ? !v : v));
      now(`/api/strip/${i}`, { sends: next });
    });
    return btn;
  }));
  const gain = el.querySelector(".gain");
  gain.addEventListener("input", () => {
    el.querySelector(".db").textContent = fmt(gain.value) + " dB";
    send(`gain${i}`, `/api/strip/${i}`, { gain_db: Number(gain.value) });
  });
  gain.addEventListener("dblclick", () => { gain.value = 0; gain.dispatchEvent(new Event("input")); });
  el.querySelector(".pan").addEventListener("input", (e) => send(`pan${i}`, `/api/strip/${i}`, { pan: Number(e.target.value) }));
  const mute = el.querySelector(".mute");
  mute.addEventListener("click", () => now(`/api/strip/${i}`, { mute: mute.getAttribute("aria-pressed") !== "true" }));
  const nr = el.querySelector(".nr");
  nr.addEventListener("click", () => now(`/api/strip/${i}`, { nr: nr.getAttribute("aria-pressed") !== "true" }));
  return el;
}

function updateStrip(el, s) {
  const active = document.activeElement;
  el.querySelector(".level").style.height = levelPct(s.peak) + "%";
  el.querySelector(".meter").classList.toggle("clip", s.peak >= 0.98);
  const gain = el.querySelector(".gain");
  if (gain !== active) gain.value = s.gain_db;
  el.querySelector(".db").textContent = fmt(s.gain_db) + " dB";
  const pan = el.querySelector(".pan");
  if (pan !== active) pan.value = s.pan;
  const mute = el.querySelector(".mute");
  mute.setAttribute("aria-pressed", String(s.mute));
  el.querySelector(".nr").setAttribute("aria-pressed", String(s.nr));
  el.querySelectorAll(".send").forEach((btn, k) => btn.setAttribute("aria-pressed", String(s.sends[k])));
}

// ---- Buses: one card per extra stereo output
let builtBuses = -1;
function buildBuses(buses) {
  $("buses").replaceChildren(...buses.map((b, k) => {
    const el = document.createElement("section");
    el.className = "strip card";
    el.innerHTML = `
      <div class="strip-name"></div>
      <div class="fader">
        <div class="meter" aria-hidden="true"><div class="level"></div></div>
        <input class="gain" type="range" min="-60" max="6" step="0.5" aria-label="Volume ${b.name}">
      </div>
      <output class="db"></output>
      <div class="row"><button class="mute" type="button" aria-pressed="false">Muet</button></div>`;
    el.querySelector(".strip-name").textContent = b.name;
    const gain = el.querySelector(".gain");
    gain.addEventListener("input", () => {
      el.querySelector(".db").textContent = fmt(gain.value) + " dB";
      send(`busgain${k}`, `/api/bus/${k}`, { gain_db: Number(gain.value) });
    });
    const mute = el.querySelector(".mute");
    mute.addEventListener("click", () => now(`/api/bus/${k}`, { mute: mute.getAttribute("aria-pressed") !== "true" }));
    return el;
  }));
}
function updateBuses(buses) {
  $("buses").hidden = buses.length === 0;
  if (buses.length !== builtBuses) { builtBuses = buses.length; buildBuses(buses); }
  buses.forEach((b, k) => {
    const el = $("buses").children[k];
    const gain = el.querySelector(".gain");
    if (gain !== document.activeElement) gain.value = b.gain_db;
    el.querySelector(".db").textContent = fmt(b.gain_db) + " dB";
    el.querySelector(".level").style.height = "0%";
    const mute = el.querySelector(".mute");
    mute.setAttribute("aria-pressed", String(b.mute));
  });
}

masterGain.addEventListener("input", () => {
  masterDb.textContent = fmt(masterGain.value) + " dB";
  send("master", "/api/master", { master_db: Number(masterGain.value) });
});

// Master limiter
$("limiter").addEventListener("click", () => now("/api/master/fx", { name: "limiter", on: $("limiter").getAttribute("aria-pressed") !== "true" }));
$("ceil").addEventListener("input", () => {
  $("ceil-db").textContent = fmt($("ceil").value) + " dB";
  send("ceil", "/api/master/fx", { name: "limiter", ceiling: Number($("ceil").value) });
});

let clipTimer = null;
function flashClip(peak) {
  if (peak >= 0.98) {
    $("led-clip").classList.add("on");
    clearTimeout(clipTimer);
    clipTimer = setTimeout(() => $("led-clip").classList.remove("on"), 1500);
  }
}

// Presets: download the JSON, or load one from a file
$("preset-save").addEventListener("click", async () => {
  const r = await fetch("/api/preset", { cache: "no-store" });
  const blob = new Blob([await r.text()], { type: "application/json" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "visxeur-preset.json";
  a.click();
  URL.revokeObjectURL(a.href);
  $("preset-msg").textContent = "Preset sauvé";
});
$("preset-load").addEventListener("click", () => $("preset-file").click());
$("preset-file").addEventListener("change", async (e) => {
  const f = e.target.files[0];
  if (!f) return;
  try {
    const data = JSON.parse(await f.text());
    await call("/api/preset", data);
    $("preset-msg").textContent = `Preset « ${f.name} » chargé`;
  } catch (err) {
    $("preset-msg").textContent = "Preset refusé : " + String(err.message || err).slice(0, 80);
  }
  e.target.value = "";
});

// ---- Effets
let fxChan = 0;
let builtChans = -1;
let builtSends = -1;
let bandEls = [];
let eqCurve = null;
let knobs = {};
let lastEqKey = "";

function buildFx(n) {
  $("chan-pick").replaceChildren(...Array.from({ length: n }, (_, i) => {
    const b = document.createElement("button");
    b.type = "button";
    b.setAttribute("role", "radio");
    b.dataset.chan = i;
    b.textContent = `Ch ${i + 1}`;
    b.addEventListener("click", () => { fxChan = i; if (lastState) render(lastState); });
    return b;
  }));

  const svg = $("eq-curve");
  svg.innerHTML = `
    <defs>
      <linearGradient id="eqgrad" x1="0" x2="1"><stop offset="0" stop-color="#4fd8ff"/><stop offset="1" stop-color="#ff4fd8"/></linearGradient>
      <linearGradient id="eqfill" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff4fd8" stop-opacity=".30"/><stop offset="1" stop-color="#4fd8ff" stop-opacity="0"/></linearGradient>
    </defs>
    ${[-12, -6, 0, 6, 12].map((d) => `<line class="${d === 0 ? "zero" : "grid"}" x1="0" x2="600" y1="${dbY(d)}" y2="${dbY(d)}"/>`).join("")}
    ${[100, 1000, 10000].map((f) => `<line class="grid" x1="${fx2px(f)}" x2="${fx2px(f)}" y1="0" y2="180"/>`).join("")}
    <path class="area" d=""/><path class="line" d=""/>`;
  eqCurve = svg;

  $("bands").replaceChildren(...BANDS.map(([kind, f, label]) => {
    const d = document.createElement("div");
    d.className = "band";
    d.innerHTML = `
      <span class="dbv">0.0</span>
      <input class="gain" type="range" min="-15" max="15" step="0.5" value="0" aria-label="Bande ${label} Hz">
      <span class="hz">${label}</span>`;
    const inp = d.querySelector("input");
    inp.addEventListener("input", () => {
      d.querySelector(".dbv").textContent = fmt(inp.value);
      drawCurve(readBands());
      sendFx("eq", null, { eq: readBands() }, `eq${fxChan}`);
    });
    return d;
  }));
  bandEls = [...$("bands").querySelectorAll("input")];

  $("keys").replaceChildren(...NOTES.map((n, k) => {
    const b = document.createElement("button");
    b.type = "button"; b.setAttribute("role", "radio"); b.dataset.key = k; b.textContent = n;
    b.addEventListener("click", () => sendFx("autotune", { key: k }));
    return b;
  }));
  document.querySelectorAll("#scale [data-scale]").forEach((b) => {
    b.addEventListener("click", () => sendFx("autotune", { scale: b.dataset.scale }));
  });

  ["knobs-autotune", "knobs-echo", "knobs-delay", "knobs-gate", "knobs-comp"].forEach((id) => $(id).replaceChildren());
  const K = (parent, label, min, max, step, value, fmtFn, onChange) =>
    makeKnob($(parent), { label, min, max, step, value, def: value, fmt: fmtFn, onChange });
  const ms = (v) => Math.round(v) + " ms";
  const db = (v) => fmt(v) + " dB";
  knobs = {
    autotune: { strength: K("knobs-autotune", "Force", 0, 1, 0.01, 1, pct, (v) => sendFx("autotune", { strength: v })) },
    echo: {
      ms: K("knobs-echo", "Temps", 20, 1000, 1, 320, ms, (v) => sendFx("echo", { ms: v })),
      feedback: K("knobs-echo", "Répét.", 0, 0.9, 0.01, 0.4, pct, (v) => sendFx("echo", { feedback: v })),
      damp: K("knobs-echo", "Amorti", 0, 0.9, 0.01, 0.4, pct, (v) => sendFx("echo", { damp: v })),
      mix: K("knobs-echo", "Mix", 0, 1, 0.01, 0.35, pct, (v) => sendFx("echo", { mix: v })),
    },
    delay: {
      ms: K("knobs-delay", "Temps", 5, 2000, 1, 500, ms, (v) => sendFx("delay", { ms: v })),
      feedback: K("knobs-delay", "Répét.", 0, 0.9, 0.01, 0.3, pct, (v) => sendFx("delay", { feedback: v })),
      mix: K("knobs-delay", "Mix", 0, 1, 0.01, 0.25, pct, (v) => sendFx("delay", { mix: v })),
    },
    gate: {
      threshold: K("knobs-gate", "Seuil", -80, 0, 0.5, -45, db, (v) => sendFx("gate", { threshold: v })),
      release: K("knobs-gate", "Relâche", 10, 1000, 1, 120, ms, (v) => sendFx("gate", { release: v })),
    },
    comp: {
      threshold: K("knobs-comp", "Seuil", -60, 0, 0.5, -20, db, (v) => sendFx("comp", { threshold: v })),
      ratio: K("knobs-comp", "Ratio", 1, 20, 0.5, 3, (v) => "1:" + Number(v).toFixed(1), (v) => sendFx("comp", { ratio: v })),
      makeup: K("knobs-comp", "Gain", 0, 24, 0.5, 0, db, (v) => sendFx("comp", { makeup: v })),
    },
  };
  document.querySelectorAll("[data-fx]").forEach((b) => {
    b.addEventListener("click", () => sendFx(b.dataset.fx, { on: b.getAttribute("aria-pressed") !== "true" }));
  });
}

// Every effect change goes to /api/strip/<chan>/fx (or /eq) with the changed fields
function sendFx(name, fields, body, key) {
  if (name === "eq") return send(key, `/api/strip/${fxChan}`, body);
  send(`fx${fxChan}${name}${Object.keys(fields).join("")}`, `/api/strip/${fxChan}/fx`, { name, ...fields });
}
function readBands() { return bandEls.map((i) => Number(i.value)); }

// ---- EQ response, same RBJ biquads as the DSP (mixer/dsp.py)
function biquad(kind, f0, gainDb, fs, q = 1.0) {
  const A = Math.pow(10, gainDb / 40), w0 = (2 * Math.PI * f0) / fs;
  const cw = Math.cos(w0), sw = Math.sin(w0);
  let b, a;
  if (kind === "peak") {
    const al = sw / (2 * q);
    b = [1 + al * A, -2 * cw, 1 - al * A]; a = [1 + al / A, -2 * cw, 1 - al / A];
  } else {
    const al = (sw / 2) * Math.SQRT2, sa = 2 * Math.sqrt(A) * al;
    if (kind === "low") {
      b = [A * ((A + 1) - (A - 1) * cw + sa), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sa)];
      a = [(A + 1) + (A - 1) * cw + sa, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sa];
    } else {
      b = [A * ((A + 1) + (A - 1) * cw + sa), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sa)];
      a = [(A + 1) - (A - 1) * cw + sa, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sa];
    }
  }
  return { b: b.map((v) => v / a[0]), a: a.map((v) => v / a[0]) };
}
function magDb(c, w) {
  const re = (k) => Math.cos(k * w), im = (k) => -Math.sin(k * w);
  const nr = c.b[0] + c.b[1] * re(1) + c.b[2] * re(2), ni = c.b[1] * im(1) + c.b[2] * im(2);
  const dr = c.a[0] + c.a[1] * re(1) + c.a[2] * re(2), di = c.a[1] * im(1) + c.a[2] * im(2);
  return 10 * Math.log10((nr * nr + ni * ni) / (dr * dr + di * di));
}
function fx2px(f) { return ((Math.log10(f) - Math.log10(20)) / (Math.log10(20000) - Math.log10(20))) * 600; }
function dbY(d) { return 90 - (d / 18) * 80; }

function drawCurve(gains) {
  if (!eqCurve) return;
  const coefs = BANDS.map(([kind, f], k) => biquad(kind, f, gains[k], FS));
  const pts = [];
  for (let x = 0; x <= 600; x += 6) {
    const f = Math.pow(10, Math.log10(20) + (x / 600) * (Math.log10(20000) - Math.log10(20)));
    const w = (2 * Math.PI * f) / FS;
    pts.push([x, clamp(dbY(coefs.reduce((s, c) => s + magDb(c, w), 0)), 0, 180)]);
  }
  const line = pts.map((p, i) => (i ? "L" : "M") + p[0] + "," + p[1].toFixed(1)).join(" ");
  eqCurve.querySelector(".line").setAttribute("d", line);
  eqCurve.querySelector(".area").setAttribute("d", line + ` L600,${dbY(0)} L0,${dbY(0)} Z`);
}

function pitchLabel(hz) {
  if (!hz || hz <= 0) return { note: "—", hz: "" };
  const midi = 69 + 12 * Math.log2(hz / 440);
  const n = Math.round(midi), cents = Math.round((midi - n) * 100);
  return {
    note: NOTE_NAMES[((n % 12) + 12) % 12] + (Math.floor(n / 12) - 1),
    hz: `${hz.toFixed(1)} Hz · ${cents >= 0 ? "+" : ""}${cents} ¢`,
  };
}

function renderFx(s) {
  const st = s.strips[fxChan];
  if (!st) return;
  const fx = st.fx;
  document.querySelectorAll("#chan-pick [data-chan]").forEach((b) => b.setAttribute("aria-checked", String(Number(b.dataset.chan) === fxChan)));

  $("nr").setAttribute("aria-pressed", String(st.nr));
  $("nr").onclick = () => now(`/api/strip/${fxChan}`, { nr: !st.nr });

  bandEls.forEach((inp, k) => {
    if (inp !== document.activeElement) inp.value = st.eq[k];
    inp.parentElement.querySelector(".dbv").textContent = fmt(st.eq[k]);
  });
  const eqKey = st.eq.join(",");
  if (eqKey !== lastEqKey) { lastEqKey = eqKey; drawCurve(st.eq); }  // redraw the curve only when the EQ changes

  document.querySelectorAll("#keys [data-key]").forEach((b) => b.setAttribute("aria-checked", String(Number(b.dataset.key) === fx.autotune.key)));
  document.querySelectorAll("#scale [data-scale]").forEach((b) => b.setAttribute("aria-checked", String(b.dataset.scale === fx.autotune.scale)));
  const lbl = pitchLabel(s.pitch[fxChan]);
  $("pitch-note").textContent = lbl.note;
  $("pitch-hz").textContent = lbl.hz;

  for (const name of ["autotune", "echo", "delay", "gate", "comp"]) {
    const btn = document.querySelector(`[data-fx="${name}"]`);
    btn.setAttribute("aria-pressed", String(fx[name].on));
    btn.textContent = fx[name].on ? "Actif" : "Off";
  }
  const k = knobs;
  if (k.autotune) k.autotune.strength.set(fx.autotune.strength);
  if (k.echo) { k.echo.ms.set(fx.echo.ms); k.echo.feedback.set(fx.echo.feedback); k.echo.damp.set(fx.echo.damp); k.echo.mix.set(fx.echo.mix); }
  if (k.delay) { k.delay.ms.set(fx.delay.ms); k.delay.feedback.set(fx.delay.feedback); k.delay.mix.set(fx.delay.mix); }
  if (k.gate) { k.gate.threshold.set(fx.gate.threshold); k.gate.release.set(fx.gate.release); }
  if (k.comp) { k.comp.threshold.set(fx.comp.threshold); k.comp.ratio.set(fx.comp.ratio); k.comp.makeup.set(fx.comp.makeup); }
  renderVst(st.vst);
}

// ---- Voix: the autotune's manual shift, for the selected channel
const VOICE_PRESETS = [["Normal", 0], ["Grave", -5], ["Monstre", -9], ["Aigu", 5], ["Chipmunk", 9]];
$("voice-presets").replaceChildren(...VOICE_PRESETS.map(([label, st]) => {
  const b = document.createElement("button");
  b.type = "button"; b.className = "pill"; b.setAttribute("role", "radio"); b.dataset.shift = st; b.textContent = label;
  b.addEventListener("click", () => sendVoice({ on: true, shift: st }));
  return b;
}));
const voiceKnob = makeKnob($("voice-knob"), {
  label: "Décalage", min: -12, max: 12, step: 0.5, value: 0, def: 0,
  fmt: (v) => (Number(v) > 0 ? "+" : "") + Number(v).toFixed(1) + " st",
  onChange: (v) => sendVoice({ shift: v }),
});
function sendVoice(fields) {
  send(`voice${fxChan}${Object.keys(fields).join("")}`, `/api/strip/${fxChan}/fx`, { name: "autotune", ...fields });
}
$("voice-on").addEventListener("click", () => now(`/api/strip/${fxChan}/fx`, { name: "autotune", on: !lastState.strips[fxChan].fx.autotune.on }));
function renderVoice(st) {
  const a = st.fx.autotune;
  $("voice-chan").textContent = `Canal : ${st.name}`;
  $("voice-on").setAttribute("aria-pressed", String(a.on));
  $("voice-on").textContent = a.on ? "Actif" : "Off";
  voiceKnob.set(a.shift);
  document.querySelectorAll("#voice-presets [data-shift]").forEach((b) =>
    b.setAttribute("aria-pressed", String(a.on && Number(b.dataset.shift) === a.shift)));
}

// ---- VST3 slots of the selected channel
let vstKey = "";
function renderVst(slots) {
  const key = JSON.stringify(slots.map((s) => [s.name, s.on, s.error, s.params.map((p) => p.name)]));
  if (key !== vstKey) { vstKey = key; buildVst(slots); return; }
  // same plugins: refresh the knobs the user is not dragging, without rebuilding them under the pointer
  slots.forEach((s, k) => s.params.forEach((p) => {
    const inp = $("vst-slots").querySelector(`input[data-slot="${k}"][data-name="${CSS.escape(p.name)}"]`);
    if (inp && inp !== document.activeElement) inp.value = p.value;
  }));
}
function buildVst(slots) {
  $("vst-slots").replaceChildren(...slots.map((s, k) => {
    const d = document.createElement("div");
    d.className = "vst-slot";
    d.innerHTML = `<div class="vst-head"><span class="vst-name"></span>
      <button class="pill power" type="button" aria-pressed="${s.on}">${s.on ? "Actif" : "Off"}</button>
      <button class="pill" type="button" aria-label="Retirer">✕</button></div>`;
    d.querySelector(".vst-name").textContent = s.name;
    const [onBtn, rm] = d.querySelectorAll("button");
    onBtn.addEventListener("click", () => now(`/api/strip/${fxChan}/vst`, { action: "toggle", slot: k, on: !s.on }));
    rm.addEventListener("click", () => now(`/api/strip/${fxChan}/vst`, { action: "remove", slot: k }));
    if (s.error) {
      const e = document.createElement("p");
      e.className = "vst-err";
      e.textContent = "Désactivé : " + s.error;
      d.appendChild(e);
    }
    for (const p of s.params) {
      const row = document.createElement("label");
      row.className = "vst-param";
      row.innerHTML = `<span></span><input type="range" step="any" min="${p.min}" max="${p.max}" value="${p.value}">`;
      row.querySelector("span").textContent = p.name;
      const inp = row.querySelector("input");
      inp.dataset.slot = k;
      inp.dataset.name = p.name;
      inp.addEventListener("input", () => send(`vst${fxChan}${k}${p.name}`, `/api/strip/${fxChan}/vst`,
        { action: "param", slot: k, name: p.name, value: Number(inp.value) }));
      d.appendChild(row);
    }
    return d;
  }));
}
$("autostart").addEventListener("click", () => now("/api/autostart", { on: !lastState.autostart }));
$("vst-scan").addEventListener("click", () => call("/api/vst/scan", undefined, "GET").then((list) => {
  $("vst-opts").replaceChildren(...list.map((p) => Object.assign(document.createElement("option"), { value: p })));
  setStatus(list.length ? `${list.length} plugin(s) trouvé(s)` : "Aucun plugin VST3 dans le dossier système");
}).catch(showError));
$("vst-add").addEventListener("click", () => {
  const path = $("vst-path").value.trim();
  if (!path) return;
  $("vst-msg").textContent = "";
  call(`/api/strip/${fxChan}/vst`, { action: "add", path }).then(render)
    .catch((e) => { $("vst-msg").textContent = String(e.message || e).slice(0, 160); });
});

// ---- Soundboard
let padIds = "";
function renderBoard(b) {
  const ids = b.clips.map((c) => c.id).join(",");
  if (ids !== padIds) {
    padIds = ids;
    padsEl.replaceChildren(...b.clips.map((c, i) => {
      const pad = document.createElement("div");
      pad.className = "pad card" + (c.temp ? " temp" : "");
      pad.dataset.id = c.id;
      pad.innerHTML = `
        <span class="pad-key">${i < 9 ? i + 1 : ""}</span>
        <button class="pad-del" type="button" aria-label="Supprimer">×</button>
        <button class="pad-play" type="button" aria-label="Jouer"></button>
        <span class="pad-name"></span>
        <span class="pad-meta"></span>`;
      pad.querySelector(".pad-name").textContent = c.name;
      pad.querySelector(".pad-meta").textContent = `${c.seconds.toFixed(1)} s${c.temp ? " · temporaire" : ""}`;
      pad.querySelector(".pad-play").addEventListener("click", () => now(`/api/clips/${c.id}/play`));
      pad.querySelector(".pad-del").addEventListener("click", () => now(`/api/clips/${c.id}/delete`));
      return pad;
    }));
  }
  emptyEl.hidden = b.clips.length > 0;
  const playing = new Set(b.playing);
  padsEl.querySelectorAll(".pad").forEach((p) => p.classList.toggle("playing", playing.has(p.dataset.id)));
  if (boardGain !== document.activeElement) boardGain.value = b.gain_db;
  $("board-gain-db").textContent = fmt(b.gain_db) + " dB";
}

boardGain.addEventListener("input", () => {
  $("board-gain-db").textContent = fmt(boardGain.value) + " dB";
  send("boardgain", "/api/soundboard", { gain_db: Number(boardGain.value) });
});
$("stop-all").addEventListener("click", () => now("/api/stop"));
$("test-mic").addEventListener("click", () => now("/api/record", { seconds: 5, strip: fxChan }));

async function importFiles(files) {
  for (const f of [...files]) {
    setStatus(`Import de ${f.name}…`);
    try {
      const r = await fetch("/api/clips", { method: "POST", headers: { "X-Filename": encodeURIComponent(f.name) }, body: f });
      if (!r.ok) throw new Error(await r.text());
      render(await r.json());
    } catch (e) {
      setStatus(`${f.name} : ${String(e.message).slice(0, 70)}`, true);
      return;
    }
  }
  setStatus("En marche");
}
const drop = $("drop");
$("file").addEventListener("change", (e) => importFiles(e.target.files));
["dragenter", "dragover"].forEach((ev) => drop.addEventListener(ev, (e) => { e.preventDefault(); drop.classList.add("over"); }));
["dragleave", "drop"].forEach((ev) => drop.addEventListener(ev, (e) => { e.preventDefault(); drop.classList.remove("over"); }));
drop.addEventListener("drop", (e) => importFiles(e.dataTransfer.files));

monitorBtn.addEventListener("click", () => now("/api/monitor", { on: monitorBtn.getAttribute("aria-pressed") !== "true" }));

// ---- Keyboard: Alt+1..3 tabs, Space stops, F listens, 1..9 plays pads on the Soundboard tab
document.addEventListener("keydown", (e) => {
  if (e.target.closest && e.target.closest("input, textarea, select")) return;
  if (e.altKey && /^[1-4]$/.test(e.key)) { e.preventDefault(); selectTab(tabs[Number(e.key) - 1]); tabs[Number(e.key) - 1].focus(); return; }
  if (e.ctrlKey || e.metaKey || e.altKey) return;
  if (e.key === " ") { e.preventDefault(); now("/api/stop"); return; }
  if (e.key.toLowerCase() === "f") { now("/api/monitor", { on: monitorBtn.getAttribute("aria-pressed") !== "true" }); return; }
  if (e.key.toLowerCase() === "m" && lastState?.strips[fxChan]) { now(`/api/strip/${fxChan}`, { mute: !lastState.strips[fxChan].mute }); return; }
  if (activeTabIndex() === 2 && /^[1-9]$/.test(e.key)) {
    const pad = padsEl.children[Number(e.key) - 1];
    if (pad) now(`/api/clips/${pad.dataset.id}/play`);
  }
});

// ---- Shared render
let lastState = null;
function render(s) {
  lastState = s;
  if (s.strips.length !== builtChans || s.buses.length !== builtSends) {
    stripsEl.replaceChildren(...s.strips.map((st, i) => stripEl(i, st, s.buses)));
    if (s.strips.length !== builtChans) buildFx(s.strips.length);
    builtChans = s.strips.length;
    builtSends = s.buses.length;
  }
  s.strips.forEach((st, i) => updateStrip(stripsEl.children[i], st));
  updateBuses(s.buses);
  if (s.strips[fxChan]) renderVoice(s.strips[fxChan]);
  renderFx(s);

  masterLevel.style.height = levelPct(s.master_peak) + "%";
  flashClip(s.master_peak);
  if (masterGain !== document.activeElement) masterGain.value = s.master_db;
  masterDb.textContent = fmt(s.master_db) + " dB";
  $("autostart").setAttribute("aria-pressed", String(s.autostart));
  $("limiter").setAttribute("aria-pressed", String(s.limiter.on));
  $("limiter").textContent = s.limiter.on ? "Limiteur on" : "Limiteur";
  if ($("ceil") !== document.activeElement) $("ceil").value = s.limiter.ceiling;
  $("ceil-db").textContent = fmt(s.limiter.ceiling) + " dB";

  drawSpectrum(s.spectrum);

  $("chip-latency").textContent = s.info.latency_ms ? `${s.info.latency_ms} ms` : "— ms";
  $("chip-xruns").textContent = `${s.info.xruns} coupure${s.info.xruns > 1 ? "s" : ""}`;
  $("chip-xruns").classList.toggle("warn", s.info.xruns > 0);

  renderBoard(s.soundboard);
  $("test-mic").disabled = s.recording;
  $("test-mic").textContent = s.recording ? "Enregistrement…" : "Test micro 5 s";
  monitorBtn.setAttribute("aria-pressed", String(s.monitor_on));
  monitorBtn.textContent = s.monitor_on ? "Écoute" : "Écouter";
  setStatus("En marche");
}

async function poll() {
  try {
    render(await (await fetch("/api/state", { cache: "no-store" })).json());
  } catch {
    setStatus("Connexion perdue", true);
  }
}

selectTab(tabs[0]);
poll();
setInterval(poll, 80);
