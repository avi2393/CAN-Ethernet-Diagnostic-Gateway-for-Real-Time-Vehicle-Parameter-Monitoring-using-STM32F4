from flask import Flask, request, jsonify
from datetime import datetime
import time, math

app = Flask(__name__)
START = time.time()
real = {}            # key -> (value, timestamp) sent by the STM32
hist = []            # last 60 samples for the chart
trip = {"dist": 0.0, "ssum": 0.0, "n": 0, "last": time.time()}
last_post = 0.0
ALIAS = {"temp": "intake"}   # BMP280 "temp" is shown as Intake Temp
KEYS = ["engine", "speed", "rpm", "fuel", "battery", "oil", "intake", "press"]


@app.route("/data", methods=["POST"])
def data():
    global last_post
    d = request.get_json(force=True, silent=True) or {}
    for k, v in d.items():
        try:
            real[ALIAS.get(k, k)] = (float(v), time.time())
        except (TypeError, ValueError):
            pass
    last_post = time.time()
    print(datetime.now().strftime("[%H:%M:%S]"), d)
    return "OK"


def demo(t):
    return {"engine": 90 + 4 * math.sin(t / 9),
            "speed": max(0, 60 + 35 * math.sin(t / 7) + 10 * math.sin(t / 2.3)),
            "rpm": 3200 + 1200 * math.sin(t / 7), "fuel": 68.0,
            "battery": 13.8 + 0.2 * math.sin(t / 5), "oil": 3.2 + 0.3 * math.sin(t / 4),
            "intake": 38 + 2 * math.sin(t / 6)}


@app.route("/api/latest")
def api():
    now = time.time()
    d = demo(now - START)
    vals, live = {}, []
    for k in KEYS:
        if k in real and now - real[k][1] < 10:
            vals[k] = real[k][0]; live.append(k)
        else:
            vals[k] = d.get(k)
    dt = now - trip["last"]
    if dt >= 1:
        trip["dist"] += vals["speed"] * dt / 3600
        trip["ssum"] += vals["speed"]; trip["n"] += 1; trip["last"] = now
        hist.append({k: vals[k] for k in ("speed", "engine", "rpm")})
        del hist[:-60]
    return jsonify({"v": vals, "live": live, "hist": hist, "uptime": int(now - START),
                    "dist": trip["dist"], "avg": trip["ssum"] / trip["n"] if trip["n"] else 0,
                    "age": now - last_post if last_post else None})


PAGE = r"""<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>STM32 Vehicle Dashboard</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:18px;font-family:Segoe UI,Arial,sans-serif;color:#e6f0ff;min-height:100vh;
 background:radial-gradient(ellipse at top,#10223d 0%,#050a14 75%) fixed}
.wrap{max-width:1200px;margin:auto}
.panel{background:linear-gradient(180deg,#0f1b2d,#0a1220);border:1px solid #1e3050;border-radius:16px;padding:14px;
 box-shadow:inset 0 0 30px rgba(31,162,255,.05)}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px;padding:12px 18px}
.top h1{margin:0;font-size:20px}.badge{display:flex;gap:20px;font-size:13px;color:#9fb4d3}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:#ef4444;margin-right:6px}
.dot.ok{background:#22c55e;box-shadow:0 0 8px #22c55e}
.gauges{display:grid;grid-template-columns:1fr 1.5fr 1fr;gap:14px;align-items:center;margin-bottom:14px}
.gt{text-align:center;color:#cfe0f7;letter-spacing:2px;font-size:13px}
svg.g{width:100%;display:block}
.v{font-size:30px;font-weight:700;fill:#fff;text-anchor:middle}.u{font-size:10px;fill:#9fb4d3;text-anchor:middle}
.tk{fill:#cfe6ff;font-size:9px;text-anchor:middle;dominant-baseline:middle}
.nd{transition:transform .8s ease-out}.pr{transition:stroke-dasharray .8s ease-out}
.cards{display:grid;grid-template-columns:repeat(4,1fr);gap:14px;margin-bottom:14px}
.cl{font-size:12px;color:#9fb4d3;letter-spacing:1px}.cv{font-size:22px;font-weight:600;margin:6px 0}
.bar{height:9px;background:#17283f;border-radius:5px;overflow:hidden}
.bar i{display:block;height:100%;width:0;border-radius:5px;transition:width .8s}
.bottom{display:grid;grid-template-columns:1fr 1.5fr 1fr;gap:14px}
h3{margin:0 0 10px;font-size:13px;letter-spacing:1px;color:#cfe0f7}
.trip{display:flex;justify-content:space-between;text-align:center}.trip small{display:block;color:#9fb4d3;font-size:12px}
.trip b{font-size:18px}
.row{display:flex;justify-content:space-between;padding:5px 0;font-size:14px}.row span:first-child{color:#9fb4d3}
.lg{font-size:12px;margin-top:6px}.lg b{display:inline-block;width:10px;height:10px;border-radius:2px;margin:0 4px 0 10px}
@media(max-width:900px){.gauges,.bottom{grid-template-columns:1fr}.cards{grid-template-columns:1fr 1fr}}
</style></head><body><div class="wrap">
<div class="panel top"><h1>STM32 Vehicle Dashboard</h1>
 <div class="badge"><span><i class="dot" id="dot"></i><span id="conn">Waiting</span></span><span>STM32 Web Server</span></div></div>

<div class="gauges">
 <div class="panel"><div class="gt">ENGINE TEMP</div><svg class="g" id="g1" viewBox="0 0 200 175"></svg></div>
 <div class="panel"><svg class="g" id="g2" viewBox="0 0 200 175"></svg></div>
 <div class="panel"><div class="gt">ENGINE RPM</div><svg class="g" id="g3" viewBox="0 0 200 175"></svg></div>
</div>

<div class="cards">
 <div class="panel"><div class="cl">FUEL LEVEL</div><div class="cv"><span id="c1">--</span> %</div><div class="bar"><i id="b1" style="background:linear-gradient(90deg,#f59e0b,#fb923c)"></i></div></div>
 <div class="panel"><div class="cl">BATTERY VOLTAGE</div><div class="cv"><span id="c2">--</span> V</div><div class="bar"><i id="b2" style="background:linear-gradient(90deg,#16a34a,#4ade80)"></i></div></div>
 <div class="panel"><div class="cl">OIL PRESSURE</div><div class="cv"><span id="c3">--</span> bar</div><div class="bar"><i id="b3" style="background:linear-gradient(90deg,#2563eb,#38bdf8)"></i></div></div>
 <div class="panel"><div class="cl">INTAKE TEMP</div><div class="cv"><span id="c4">--</span> &deg;C</div><div class="bar"><i id="b4" style="background:linear-gradient(90deg,#7c3aed,#c084fc)"></i></div></div>
</div>

<div class="bottom">
 <div class="panel"><h3>TRIP INFORMATION</h3><div class="trip">
  <div><small>Distance</small><b id="t1">--</b></div><div><small>Avg. Speed</small><b id="t2">--</b></div>
  <div><small>Driving Time</small><b id="t3">--</b></div></div></div>
 <div class="panel"><h3>REAL-TIME DATA</h3>
  <svg viewBox="0 0 300 100" preserveAspectRatio="none" style="width:100%;height:90px">
   <polyline id="l1" fill="none" stroke="#3b9eff" stroke-width="2" vector-effect="non-scaling-stroke"/>
   <polyline id="l2" fill="none" stroke="#ff4d3b" stroke-width="2" vector-effect="non-scaling-stroke"/>
   <polyline id="l3" fill="none" stroke="#f59e0b" stroke-width="2" vector-effect="non-scaling-stroke"/></svg>
  <div class="lg"><b style="background:#3b9eff"></b>Speed<b style="background:#ff4d3b"></b>Engine Temp<b style="background:#f59e0b"></b>RPM</div></div>
 <div class="panel"><h3>SYSTEM INFO</h3>
  <div class="row"><span>IP Address</span><span>192.168.50.2</span></div>
  <div class="row"><span>Uptime</span><span id="y1">--</span></div>
  <div class="row"><span>Update Rate</span><span>1 sec</span></div>
  <div class="row"><span>Ambient</span><span id="y2">--</span></div></div>
</div></div>

<script>
const L=80*Math.PI*1.5,$=i=>document.getElementById(i);
const P=(a,r)=>{const t=a*Math.PI/180;return[100+r*Math.cos(t),100+r*Math.sin(t)]};
const G={g1:{min:50,max:130,step:20,unit:'\u00b0C',dec:0,y:140},
 g2:{min:0,max:240,step:20,unit:'km/h',dec:0,y:128,gear:1},
 g3:{min:0,max:8,step:1,unit:'RPM x1000',dec:1,y:140}};
function build(id,c){
 const [x0,y0]=P(135,80),[x1,y1]=P(405,80),d=`M${x0} ${y0}A80 80 0 1 1 ${x1} ${y1}`,n=(c.max-c.min)/c.step;
 let h=`<defs><linearGradient id="gr${id}" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#1fa2ff"/><stop offset=".6" stop-color="#7ad7ff"/><stop offset="1" stop-color="#ff3b30"/></linearGradient></defs>
 <path d="${d}" fill="none" stroke="#17283f" stroke-width="8" stroke-linecap="round"/>
 <path class="pr" id="${id}p" d="${d}" fill="none" stroke="url(#gr${id})" stroke-width="8" stroke-linecap="round" stroke-dasharray="0 ${L}"/>`;
 for(let i=0;i<=n;i++){
  const a=135+270*i/n,[ax,ay]=P(a,63),[bx,by]=P(a,71),[lx,ly]=P(a,52);
  h+=`<line x1="${ax}" y1="${ay}" x2="${bx}" y2="${by}" stroke="#cfe6ff" stroke-width="1.6"/><text class="tk" x="${lx}" y="${ly}">${c.min+i*c.step}</text>`;
  if(i<n)for(let j=1;j<5;j++){const b=135+270*(i+j/5)/n,[mx,my]=P(b,67),[nx,ny]=P(b,71);
   h+=`<line x1="${mx}" y1="${my}" x2="${nx}" y2="${ny}" stroke="#5d7799" stroke-width="1"/>`}}
 const [tx,ty]=P(135,64);
 h+=`<g class="nd" id="${id}n" style="transform-origin:100px 100px"><line x1="100" y1="100" x2="${tx}" y2="${ty}" stroke="#ff3b30" stroke-width="3" stroke-linecap="round"/></g>
 <circle cx="100" cy="100" r="6" fill="#0a1220" stroke="#ff3b30" stroke-width="2"/>
 <text class="v" x="100" y="${c.y}" id="${id}v">--</text><text class="u" x="100" y="${c.y+13}">${c.unit}</text>`
 +(c.gear?`<text class="v" x="100" y="168" style="font-size:16px">D</text>`:'');
 $(id).innerHTML=h;
}
function setG(id,val){
 const c=G[id],f=Math.max(0,Math.min(1,(val-c.min)/(c.max-c.min)));
 $(id+'n').style.transform=`rotate(${f*270}deg)`;
 $(id+'p').setAttribute('stroke-dasharray',`${f*L} ${L}`);
 $(id+'v').textContent=val.toFixed(c.dec);
}
const hms=s=>[s/3600|0,(s%3600)/60|0,s%60].map(x=>String(x).padStart(2,'0')).join(':');
function line(a,k,id){
 if(a.length<2)return;const v=a.map(x=>x[k]),lo=Math.min(...v),hi=Math.max(...v),r=(hi-lo)||1;
 $(id).setAttribute('points',v.map((y,i)=>`${i/(v.length-1)*300},${95-(y-lo)/r*90}`).join(' '));
}
async function tick(){
 try{
  const r=await(await fetch('/api/latest')).json(),v=r.v,ok=r.age!==null&&r.age<8;
  $('dot').className='dot'+(ok?' ok':'');$('conn').textContent=ok?'Connected':'Waiting for STM32';
  setG('g1',v.engine);setG('g2',v.speed);setG('g3',v.rpm/1000);
  const cs=[[v.fuel,0,100,0],[v.battery,10,16,1],[v.oil,0,6,1],[v.intake,0,60,0]];
  cs.forEach((c,i)=>{$('c'+(i+1)).textContent=c[0].toFixed(c[3]);$('b'+(i+1)).style.width=Math.max(0,Math.min(100,(c[0]-c[1])/(c[2]-c[1])*100))+'%'});
  $('t1').textContent=r.dist.toFixed(1)+' km';$('t2').textContent=r.avg.toFixed(0)+' km/h';$('t3').textContent=hms(r.uptime);
  $('y1').textContent=hms(r.uptime);$('y2').textContent=v.press!=null?v.press.toFixed(1)+' hPa':'--';
  line(r.hist,'speed','l1');line(r.hist,'engine','l2');line(r.hist,'rpm','l3');
 }catch(e){$('dot').className='dot';$('conn').textContent='Server offline'}
}
for(const k in G)build(k,G[k]);
setInterval(tick,1000);tick();
</script></body></html>"""


@app.route("/")
def index():
    return PAGE


@app.route("/m5")
def m5():
    import os
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "m5.html")
    with open(p, encoding="utf-8") as f:
        return f.read()


@app.route("/ev")
def ev():
    import os
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ev.html")
    with open(p, encoding="utf-8") as f:
        return f.read()


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)