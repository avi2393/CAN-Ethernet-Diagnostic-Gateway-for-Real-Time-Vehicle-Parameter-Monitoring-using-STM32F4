"""
STM32 Vehicle Dashboard  (CAN -> W5500 -> Flask)

B2 (STM32) sends every 2 s:
    POST http://192.168.50.1:5000/data
    {"temp": 27.43, "press": 1013.25, "ds": 26.81, "speed": 60.0, "rpm": 448}
    ("ds", "speed" and "rpm" can be null)

Sensor mapping on the dashboard
    BMP280 temperature  -> INTAKE TEMP
    BMP280 pressure     -> OIL PRESSURE (hPa)
    DS18B20 temperature -> ENGINE TEMP
    Trimpot (CAN 0x102) -> SPEED (km/h) and WHEEL RPM
    Trip distance / avg speed / driving time are calculated from the speed
    fuel, battery -> 0 until a sensor is connected

Run:   pip install flask
       python app.py
Open:  http://localhost:5000
The PC's Ethernet adapter must be 192.168.50.1 / 255.255.255.0.
"""
import os
import threading
import time
from collections import deque

from flask import Flask, jsonify, request, send_from_directory

app = Flask(__name__)
BASE_DIR = os.path.dirname(os.path.abspath(__file__))

STALE_AFTER_S = 6          # no data for this long -> "Disconnected"
HISTORY_LEN = 150          # about 5 minutes at one sample per 2 s
MAX_TRIP_DT_S = 5          # ignore gaps longer than this when integrating the trip

lock = threading.Lock()
latest = {"temp": None, "press": None, "ds": None, "speed": None, "rpm": None,
          "ts": 0.0, "count": 0, "ip": None, "first_ts": 0.0, "interval": None,
          "trip_km": 0.0, "drive_s": 0.0}
history = deque(maxlen=HISTORY_LEN)


def to_float(v):
    """Accept numbers or numeric strings, return None for null/invalid."""
    if v is None:
        return None
    try:
        return float(v)
    except (TypeError, ValueError):
        return None


@app.route("/data", methods=["POST"])
def receive():
    d = request.get_json(force=True, silent=True)
    if not isinstance(d, dict):
        return jsonify(error="invalid JSON"), 400

    temp = to_float(d.get("temp"))
    press = to_float(d.get("press"))
    ds = to_float(d.get("ds"))
    speed = to_float(d.get("speed"))
    rpm = to_float(d.get("rpm"))
    if all(v is None for v in (temp, press, ds, speed, rpm)):
        return jsonify(error="no valid values"), 400

    now = time.time()
    with lock:
        prev = latest["ts"]
        dt = (now - prev) if prev else 0.0

        # trip: distance = speed * time, driving time = time while speed > 0
        if speed is not None and 0 < dt <= MAX_TRIP_DT_S:
            latest["trip_km"] += speed * dt / 3600.0
            if speed > 0.5:
                latest["drive_s"] += dt

        latest.update(temp=temp, press=press, ds=ds, speed=speed, rpm=rpm,
                      ts=now, count=latest["count"] + 1, ip=request.remote_addr,
                      interval=(now - prev) if prev else None)
        if not latest["first_ts"]:
            latest["first_ts"] = now
        history.append({"t": now, "temp": temp, "press": press, "ds": ds,
                        "speed": speed, "rpm": rpm})
    print(f"[{time.strftime('%H:%M:%S')}] temp={temp} press={press} ds={ds} "
          f"speed={speed} rpm={rpm}")
    return jsonify(ok=True)


@app.route("/api/latest")
def api_latest():
    with lock:
        snap = dict(latest)
    now = time.time()
    age = (now - snap["ts"]) if snap["ts"] else None
    snap["age"] = age
    snap["online"] = age is not None and age <= STALE_AFTER_S
    snap["uptime"] = (now - snap["first_ts"]) if snap["first_ts"] else 0
    snap["avg_kmh"] = (snap["trip_km"] / (snap["drive_s"] / 3600.0)) if snap["drive_s"] > 1 else 0.0
    return jsonify(snap)


@app.route("/api/history")
def api_history():
    with lock:
        return jsonify(list(history))


@app.route("/api/reset_trip", methods=["POST"])
def reset_trip():
    with lock:
        latest["trip_km"] = 0.0
        latest["drive_s"] = 0.0
    return jsonify(ok=True)


# Optional: serve your other pages if the files are next to app.py
@app.route("/ev")
def ev_page():
    return send_from_directory(BASE_DIR, "ev.html")


@app.route("/m5")
def m5_page():
    return send_from_directory(BASE_DIR, "m5.html")


PAGE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>STM32 Vehicle Dashboard</title>
<style>
  :root { --bg:#070b10; --panel:#0d131b; --edge:#1c2733; --text:#eef3f8; --muted:#7f8c9b;
          --blue:#2f9bff; --red:#ff4a3a; --orange:#ffa31a; --green:#2ed573; --purple:#a066ff; }
  * { box-sizing:border-box; }
  body { margin:0; background:#04070b; color:var(--text);
         font-family:system-ui,"Segoe UI",Roboto,Helvetica,Arial,sans-serif; }
  .wrap { max-width:1100px; margin:0 auto; padding:14px; }
  .frame { background:radial-gradient(ellipse at 50% 0%, #0f1a27 0%, var(--bg) 70%);
           border:1px solid var(--edge); border-radius:16px; padding:16px; }

  header { display:flex; align-items:center; justify-content:space-between; gap:10px;
           padding:2px 6px 14px; flex-wrap:wrap; }
  header h1 { margin:0; font-size:1.1rem; font-weight:600; display:flex; align-items:center; gap:10px; }
  header svg { width:34px; height:34px; }
  .right { display:flex; align-items:center; gap:16px; font-size:.82rem; color:var(--muted); }
  .conn { display:flex; align-items:center; gap:6px; }
  .dot { width:9px; height:9px; border-radius:50%; background:var(--red); }
  .dot.on { background:var(--green); box-shadow:0 0 8px var(--green); }
  .conn.on { color:var(--green); }
  .tag { border:1px solid var(--edge); border-radius:6px; padding:3px 8px; }

  .top { display:grid; grid-template-columns:1fr 1.45fr 1fr; gap:8px; align-items:center; }
  .gbox { position:relative; }
  .gbox svg { width:100%; height:auto; display:block; }
  .gtitle { position:absolute; top:4px; left:0; right:0; text-align:center; font-size:.78rem;
            letter-spacing:.08em; text-transform:uppercase; color:var(--text); z-index:2; }
  .gtitle.sub { color:var(--muted); }

  .minis { display:grid; grid-template-columns:repeat(4,1fr); gap:10px; margin-top:6px; }
  .mini { background:var(--panel); border:1px solid var(--edge); border-radius:12px; padding:12px 14px; }
  .mhead { font-size:.7rem; letter-spacing:.08em; color:var(--muted); text-transform:uppercase;
           display:flex; align-items:center; gap:7px; }
  .mhead i { width:8px; height:8px; border-radius:2px; background:var(--c); display:inline-block; }
  .bar { height:8px; border-radius:5px; background:#17202b; margin:10px 0 8px; overflow:hidden; }
  .bar b { display:block; height:100%; width:0%; background:var(--c); border-radius:5px;
           transition:width .6s ease; }
  .mval { font-size:1.15rem; font-weight:600; font-variant-numeric:tabular-nums; }
  .mval small { font-size:.75rem; color:var(--muted); font-weight:400; margin-left:3px; }

  .bottom { display:grid; grid-template-columns:1fr 1.25fr 1fr; gap:10px; margin-top:10px; }
  .panel { background:var(--panel); border:1px solid var(--edge); border-radius:12px; padding:12px 16px; }
  .ptitle { font-size:.72rem; letter-spacing:.08em; color:var(--muted); text-transform:uppercase; margin-bottom:10px; }
  .trip { display:grid; grid-template-columns:repeat(3,1fr); gap:6px; }
  .trip div span { display:block; font-size:.7rem; color:var(--muted); }
  .trip div b { font-size:.95rem; font-variant-numeric:tabular-nums; }
  .rt { display:flex; gap:10px; align-items:center; }
  .rt canvas { flex:1; min-width:0; height:80px; }
  .leg { font-size:.7rem; color:var(--muted); display:grid; gap:5px; white-space:nowrap; }
  .leg span::before { content:""; display:inline-block; width:8px; height:8px; border-radius:2px;
                      margin-right:6px; background:var(--c); }
  .sys div { display:flex; justify-content:space-between; font-size:.82rem; padding:3px 0; }
  .sys div span { color:var(--muted); }
  .sys div b { font-variant-numeric:tabular-nums; font-weight:500; }

  svg text { font-family:inherit; }
  .num { fill:#fff; font-weight:600; text-anchor:middle; }
  .unit { fill:var(--muted); text-anchor:middle; }
  .lab { fill:#cfd8e3; text-anchor:middle; dominant-baseline:central; }

  @media (max-width:820px) {
    .top { grid-template-columns:1fr; }
    .minis { grid-template-columns:repeat(2,1fr); }
    .bottom { grid-template-columns:1fr; }
  }
</style>
</head>
<body>
<div class="wrap"><div class="frame">

<header>
  <h1>
    <svg viewBox="0 0 48 48" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
      <path d="M8 28l3-9a4 4 0 0 1 3.8-2.7h18.4A4 4 0 0 1 37 19l3 9"/><rect x="5" y="28" width="38" height="9" rx="3"/>
      <circle cx="13" cy="33" r="1.3" fill="currentColor"/><circle cx="35" cy="33" r="1.3" fill="currentColor"/>
      <path d="M10 37v3M38 37v3"/></svg>
    STM32 Vehicle Dashboard
  </h1>
  <div class="right">
    <div class="conn" id="conn"><div class="dot" id="dot"></div><span id="connText">Waiting for data</span></div>
    <div class="tag">CAN &rarr; W5500 &rarr; Flask</div>
  </div>
</header>

<section class="top">
  <div class="gbox"><div class="gtitle">Engine Temp</div><svg id="gEng"></svg></div>
  <div class="gbox"><svg id="gSpd"></svg></div>
  <div class="gbox"><div class="gtitle">Wheel RPM</div><svg id="gRpm"></svg></div>
</section>

<section class="minis">
  <div class="mini" style="--c:var(--orange)"><div class="mhead"><i></i>Fuel level</div>
    <div class="bar"><b id="bFuel"></b></div><div class="mval"><span id="vFuel">0</span><small>%</small></div></div>
  <div class="mini" style="--c:var(--green)"><div class="mhead"><i></i>Battery voltage</div>
    <div class="bar"><b id="bBat"></b></div><div class="mval"><span id="vBat">0.0</span><small>V</small></div></div>
  <div class="mini" style="--c:var(--blue)"><div class="mhead"><i></i>Oil pressure</div>
    <div class="bar"><b id="bOilP"></b></div><div class="mval"><span id="vOilP">--</span><small>hPa</small></div></div>
  <div class="mini" style="--c:var(--purple)"><div class="mhead"><i></i>Intake temp</div>
    <div class="bar"><b id="bInt"></b></div><div class="mval"><span id="vInt">--</span><small>&deg;C</small></div></div>
</section>

<section class="bottom">
  <div class="panel">
    <div class="ptitle">Trip information</div>
    <div class="trip">
      <div><span>Distance</span><b id="tDist">0.00 km</b></div>
      <div><span>Avg. speed</span><b id="tAvg">0 km/h</b></div>
      <div><span>Driving time</span><b id="tTime">00:00:00</b></div>
    </div>
  </div>
  <div class="panel">
    <div class="ptitle">Real-time data</div>
    <div class="rt">
      <canvas id="cRt"></canvas>
      <div class="leg">
        <span style="--c:var(--red)">Engine temp (&deg;C)</span>
        <span style="--c:var(--orange)">Intake temp (&deg;C)</span>
        <span style="--c:var(--blue)">Oil pressure (hPa)</span>
      </div>
    </div>
  </div>
  <div class="panel sys">
    <div class="ptitle">System info</div>
    <div><span>STM32 IP address</span><b id="sIp">--</b></div>
    <div><span>Link uptime</span><b id="sUp">00:00:00</b></div>
    <div><span>Update rate</span><b id="sRate">--</b></div>
    <div><span>Packets</span><b id="sCnt">0</b></div>
  </div>
</section>

</div></div>

<script>
/* ---- gauge scales: change here if you change the limits in speed.h ---- */
const SPEED_MAX_KMH = 120;      /* = SPEED_MAX_KMH in speed.h  (pot fully up) */
const RPM_MAX       = 1000;     /* wheel rpm at 120 km/h and 28 in wheel is about 895 */

const $ = id => document.getElementById(id);
const NS = "http://www.w3.org/2000/svg";
function el(parent, tag, attrs, text) {
  const e = document.createElementNS(NS, tag);
  for (const k in attrs) e.setAttribute(k, attrs[k]);
  if (text !== undefined) e.textContent = text;
  parent.appendChild(e);
  return e;
}
function polar(cx, cy, r, deg) { const a = deg * Math.PI / 180; return [cx + r * Math.sin(a), cy - r * Math.cos(a)]; }
function arcPath(cx, cy, r, a0, a1) {
  const p0 = polar(cx, cy, r, a0), p1 = polar(cx, cy, r, a1);
  return `M${p0[0]} ${p0[1]} A${r} ${r} 0 ${(a1 - a0) > 180 ? 1 : 0} 1 ${p1[0]} ${p1[1]}`;
}

/* Round gauge: 270 degree sweep, value arc + ticks + labels + animated needle */
function buildGauge(svg, o) {
  const S = o.size, c = S / 2, r = o.r, sw = o.sw;
  svg.setAttribute("viewBox", `0 0 ${S} ${S}`);
  const defs = el(svg, "defs", {});
  const gid = "grad" + o.id;
  const g = el(defs, "linearGradient", { id: gid, gradientUnits: "userSpaceOnUse", x1: c - r, y1: 0, x2: c + r, y2: 0 });
  el(g, "stop", { offset: "0", "stop-color": "#2f9bff" });
  el(g, "stop", { offset: "0.5", "stop-color": "#9fd6ff" });
  el(g, "stop", { offset: "0.8", "stop-color": "#ff6a4c" });
  el(g, "stop", { offset: "1", "stop-color": "#ff3322" });

  el(svg, "circle", { cx: c, cy: c, r: r + sw, fill: "#0a1017", stroke: "#18222e", "stroke-width": 2 });
  const d = arcPath(c, c, r, -135, 135);
  el(svg, "path", { d, fill: "none", stroke: "#18222e", "stroke-width": sw });
  const val = el(svg, "path", { d, fill: "none", stroke: `url(#${gid})`, "stroke-width": sw, pathLength: 100, "stroke-dasharray": "0 100" });

  const span = o.max - o.min;
  for (let v = o.min; v <= o.max + 1e-9; v += o.minor) {
    const a = -135 + 270 * (v - o.min) / span;
    const major = Math.abs(((v - o.min) / o.major) - Math.round((v - o.min) / o.major)) < 1e-6;
    const p0 = polar(c, c, r - sw / 2 - 3, a), p1 = polar(c, c, r - sw / 2 - (major ? 12 : 7), a);
    el(svg, "line", { x1: p0[0], y1: p0[1], x2: p1[0], y2: p1[1], stroke: major ? "#dfe8f2" : "#52606f", "stroke-width": major ? 2 : 1 });
    if (major) {
      const pl = polar(c, c, r - sw / 2 - 25, a);
      el(svg, "text", { x: pl[0], y: pl[1], class: "lab", "font-size": o.font }, o.fmt ? o.fmt(v) : v);
    }
  }
  const needle = el(svg, "g", {});
  el(needle, "line", { x1: c, y1: c + 10, x2: c, y2: c - (r - sw / 2 - 14), stroke: "#ff4a3a", "stroke-width": 3.2, "stroke-linecap": "round" });
  el(svg, "circle", { cx: c, cy: c, r: o.hub, fill: "#0b1118", stroke: "#ff4a3a", "stroke-width": 2 });

  const api = { c, cur: o.min, tgt: o.min, svg };
  api.set = v => { api.tgt = Math.max(o.min, Math.min(o.max, v)); };
  api.step = () => {
    api.cur += (api.tgt - api.cur) * 0.12;
    if (Math.abs(api.tgt - api.cur) < span * 0.0005) api.cur = api.tgt;
    const pct = 100 * (api.cur - o.min) / span;
    val.setAttribute("stroke-dasharray", `${pct} 100`);
    needle.setAttribute("transform", `rotate(${-135 + 2.7 * pct} ${c} ${c})`);
  };
  return api;
}

const eng = buildGauge($("gEng"), { id: "E", size: 260, r: 100, sw: 9, min: 0, max: 140, major: 20, minor: 10, font: 12, hub: 7 });
const spd = buildGauge($("gSpd"), { id: "S", size: 380, r: 155, sw: 11, min: 0, max: SPEED_MAX_KMH, major: 20, minor: 10, font: 14, hub: 9 });
const rpm = buildGauge($("gRpm"), { id: "R", size: 260, r: 100, sw: 9, min: 0, max: RPM_MAX, major: 200, minor: 100, font: 12, hub: 7 });
const gauges = [eng, spd, rpm];

/* texts inside the gauges */
const engVal = el(eng.svg, "text", { x: 130, y: 200, class: "num", "font-size": 30 }, "--");
el(eng.svg, "text", { x: 130, y: 220, class: "unit", "font-size": 12 }, "\u00b0C");
const spdVal = el(spd.svg, "text", { x: 190, y: 268, class: "num", "font-size": 60 }, "0");
el(spd.svg, "text", { x: 190, y: 292, class: "unit", "font-size": 15 }, "km/h");
const gearVal = el(spd.svg, "text", { x: 190, y: 326, class: "num", "font-size": 26 }, "P");
const rpmVal = el(rpm.svg, "text", { x: 130, y: 200, class: "num", "font-size": 30 }, "0");
el(rpm.svg, "text", { x: 130, y: 220, class: "unit", "font-size": 12 }, "RPM");

(function loop() { gauges.forEach(g => g.step()); requestAnimationFrame(loop); })();

/* ---------- mini bars ---------- */
function bar(id, v, min, max) { $(id).style.width = Math.max(0, Math.min(100, 100 * (v - min) / (max - min))) + "%"; }
bar("bFuel", 0, 0, 100); bar("bBat", 0, 0, 16); bar("bInt", 0, 0, 80);

/* ---------- real-time chart (each line scaled to its own range) ---------- */
const css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
let hist = [];
function drawRt() {
  const cv = $("cRt"), dpr = window.devicePixelRatio || 1;
  const w = cv.clientWidth, h = cv.clientHeight;
  cv.width = w * dpr; cv.height = h * dpr;
  const g = cv.getContext("2d"); g.scale(dpr, dpr); g.clearRect(0, 0, w, h);
  if (hist.length < 2) { g.fillStyle = css("--muted"); g.font = "12px system-ui"; g.fillText("collecting data...", 8, h / 2); return; }
  const t0 = hist[0].t, t1 = hist[hist.length - 1].t;
  const series = [["ds", "--red"], ["temp", "--orange"], ["press", "--blue"]];
  g.strokeStyle = "#1c2733"; g.lineWidth = 1;
  for (let i = 0; i <= 3; i++) { const y = 4 + i * (h - 8) / 3; g.beginPath(); g.moveTo(0, y); g.lineTo(w, y); g.stroke(); }
  series.forEach(([k, col]) => {
    const vs = hist.map(p => p[k]).filter(v => v !== null);
    if (!vs.length) return;
    let lo = Math.min(...vs), hi = Math.max(...vs);
    if (hi - lo < 0.5) { const m = (hi + lo) / 2; lo = m - 0.25; hi = m + 0.25; }
    g.strokeStyle = css(col); g.lineWidth = 1.8; g.beginPath(); let on = false;
    hist.forEach(p => {
      if (p[k] === null) { on = false; return; }
      const x = (p.t - t0) / Math.max(t1 - t0, 1) * (w - 4) + 2;
      const y = 4 + (1 - (p[k] - lo) / (hi - lo)) * (h - 8);
      if (!on) { g.moveTo(x, y); on = true; } else g.lineTo(x, y);
    });
    g.stroke();
  });
}
async function loadHistory() { try { hist = await (await fetch("/api/history")).json(); } catch (e) {} drawRt(); }
window.addEventListener("resize", drawRt);

/* ---------- live data ---------- */
function hms(s) { s = Math.max(0, Math.round(s)); const p = n => String(n).padStart(2, "0");
  return p(Math.floor(s / 3600)) + ":" + p(Math.floor(s % 3600 / 60)) + ":" + p(s % 60); }
const fx = (v, n) => (v === null || v === undefined) ? "--" : v.toFixed(n);

let lastCount = -1;
async function tick() {
  try {
    const d = await (await fetch("/api/latest")).json();

    eng.set(d.ds === null ? 0 : d.ds);
    engVal.textContent = fx(d.ds, 1);

    /* speed + wheel rpm from the trimpot; show 0 if the link is down or no value */
    const spdNow = (d.online && d.speed !== null && d.speed !== undefined) ? d.speed : 0;
    const rpmNow = (d.online && d.rpm   !== null && d.rpm   !== undefined) ? d.rpm   : 0;
    spd.set(spdNow);  spdVal.textContent = Math.round(spdNow);
    rpm.set(rpmNow);  rpmVal.textContent = Math.round(rpmNow);
    gearVal.textContent = spdNow > 0.5 ? "D" : "P";

    $("vOilP").textContent = fx(d.press, 1);
    $("vInt").textContent  = fx(d.temp, 1);       /* BMP280 temperature -> Intake temp */
    if (d.press !== null) bar("bOilP", d.press, 300, 1100);
    if (d.temp !== null)  bar("bInt", d.temp, 0, 80);

    $("tDist").textContent = d.trip_km.toFixed(2) + " km";
    $("tAvg").textContent  = Math.round(d.avg_kmh) + " km/h";
    $("tTime").textContent = hms(d.drive_s);

    $("dot").className = "dot" + (d.online ? " on" : "");
    $("conn").className = "conn" + (d.online ? " on" : "");
    $("connText").textContent = d.online ? "Connected" : (d.count ? "Disconnected" : "Waiting for data");

    $("sIp").textContent = d.ip || "--";
    $("sUp").textContent = hms(d.uptime);
    $("sRate").textContent = d.interval ? Math.round(d.interval) + " sec" : "--";
    $("sCnt").textContent = d.count;
    if (d.count !== lastCount) { lastCount = d.count; loadHistory(); }
  } catch (e) {
    $("dot").className = "dot"; $("conn").className = "conn";
    $("connText").textContent = "Server not reachable";
  }
}
tick(); setInterval(tick, 1000);
</script>
</body>
</html>
"""


@app.route("/")
def index():
    return PAGE


if __name__ == "__main__":
    # 0.0.0.0 so the STM32 on 192.168.50.x can reach the server
    app.run(host="0.0.0.0", port=5000, debug=False, threaded=True)