#pragma once
#include <pgmspace.h>

// The whole dashboard lives here. No internet or CDN needed.
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>EMC SmartScale</title>
<style>
:root{--a:#22d3ee;--b:#a78bfa;--c:#f472b6;--ok:#34d399;--bad:#fb7185;--txt:#eef2ff;--mut:#94a3b8;--card:rgba(255,255,255,.055);--line:rgba(255,255,255,.1)}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:#070a17;color:var(--txt);min-height:100vh;overflow-x:hidden;padding:18px}
.blob{position:fixed;width:55vmax;height:55vmax;border-radius:50%;filter:blur(90px);opacity:.28;z-index:-1;animation:float 18s ease-in-out infinite alternate}
.blob.one{background:var(--a);top:-25vmax;left:-20vmax}
.blob.two{background:var(--b);bottom:-28vmax;right:-18vmax;animation-delay:-6s}
.blob.three{background:var(--c);top:35%;left:55%;width:30vmax;height:30vmax;opacity:.16;animation-delay:-11s}
@keyframes float{to{transform:translate(8vmax,6vmax) scale(1.18)}}
main{max-width:460px;margin:auto}
header{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px}
h1{font-size:1.35rem;background:linear-gradient(90deg,var(--a),var(--b),var(--c),var(--a));background-size:300% 100%;-webkit-background-clip:text;background-clip:text;color:transparent;animation:shine 7s linear infinite}
@keyframes shine{to{background-position:300% 0}}
.pill{display:flex;align-items:center;gap:7px;font-size:.78rem;color:var(--mut);border:1px solid var(--line);border-radius:99px;padding:5px 11px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--bad)}
.live .dot{background:var(--ok);animation:ping 1.6s infinite}
@keyframes ping{0%{box-shadow:0 0 0 0 rgba(52,211,153,.7)}100%{box-shadow:0 0 0 10px rgba(52,211,153,0)}}
.card{background:var(--card);border:1px solid var(--line);border-radius:22px;padding:18px;margin-bottom:12px;backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px);animation:rise .7s cubic-bezier(.2,.9,.3,1.3) backwards}
.card:nth-of-type(2){animation-delay:.1s}.card:nth-of-type(3){animation-delay:.2s}
@keyframes rise{from{opacity:0;transform:translateY(26px) scale(.96)}}
/* EMC logo watermark: vector mask, coloured by a slowly moving sheen */
.mark{--logo:url(/assets/logo.svg);width:96px;aspect-ratio:404/234;margin:18px auto 4px;opacity:.45;pointer-events:none;background:linear-gradient(110deg,#5b9bd5 40%,#e0f2fe 50%,#5b9bd5 60%);background-size:300% 100%;-webkit-mask:var(--logo) center/contain no-repeat;mask:var(--logo) center/contain no-repeat;animation:sheen 9s linear infinite}
@keyframes sheen{from{background-position:150% 0}to{background-position:0 0}}
.gauge{position:relative;max-width:310px;margin:auto}
.gauge svg{width:100%;display:block;overflow:visible}
.arc{fill:none;stroke-width:14;stroke-linecap:round}
.ticks{fill:none;stroke:rgba(255,255,255,.16);stroke-width:5;stroke-dasharray:1 9}
#fill{stroke:url(#grad);filter:drop-shadow(0 0 7px rgba(34,211,238,.7));stroke-dasharray:100 100;stroke-dashoffset:100}
.read{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center}
#num{font-size:3.3rem;font-weight:700;font-variant-numeric:tabular-nums;line-height:1.1}
#unit{color:var(--mut);letter-spacing:.2em;text-transform:uppercase;font-size:.8rem}
#badge{margin-top:8px;font-size:.75rem;padding:4px 12px;border-radius:99px;border:1px solid var(--line);color:var(--mut);transition:.3s}
.is-stable #badge{color:var(--ok);border-color:var(--ok);animation:pop .4s}
@keyframes pop{50%{transform:scale(1.15)}}
.over #num,.over #badge{color:var(--bad)}
.over .gauge{animation:shake .35s infinite}
@keyframes shake{25%{transform:translateX(-4px)}75%{transform:translateX(4px)}}
.pan{height:78px;position:relative;margin-top:-18px}
.plate{position:absolute;left:50%;bottom:16px;width:170px;transform:translateX(-50%);transition:transform .5s cubic-bezier(.3,1.8,.5,1)}
.plate i{display:block;height:9px;border-radius:9px;background:linear-gradient(90deg,#64748b,#e2e8f0,#64748b)}
.box{position:absolute;left:50%;bottom:9px;width:46px;height:40px;border-radius:9px;background:linear-gradient(135deg,var(--b),var(--c));transform:translateX(-50%) scale(0);transform-origin:bottom center;transition:transform .5s cubic-bezier(.3,1.7,.5,1)}
.base{position:absolute;bottom:0;left:50%;width:90px;height:14px;margin-left:-45px;border-radius:6px 6px 12px 12px;background:#334155}
.ripple{position:absolute;left:50%;bottom:18px;width:40px;height:40px;margin:0 0 -20px -20px;border:2px solid var(--ok);border-radius:50%;opacity:0;pointer-events:none}
.ripple.go{animation:ripple .9s ease-out}
@keyframes ripple{from{opacity:.9;transform:scale(.4)}to{opacity:0;transform:scale(5,2)}}
.row{display:flex;gap:10px}
.seg{display:flex;justify-content:center;gap:4px;margin-top:6px}
.seg button{flex:0 0 58px;padding:6px;font-size:.8rem;background:none}
.seg button.on{background:rgba(167,139,250,.28);border-color:var(--b)}
button{flex:1;font:inherit;font-weight:600;color:var(--txt);background:rgba(255,255,255,.07);border:1px solid var(--line);border-radius:14px;padding:13px;cursor:pointer;transition:transform .15s,box-shadow .25s,background .25s}
button:hover{box-shadow:0 6px 22px rgba(34,211,238,.25);transform:translateY(-2px)}
button:active{transform:scale(.95)}
button:disabled{opacity:.45;cursor:wait}
button.main{background:linear-gradient(100deg,#0891b2,#7c3aed);border:0}
.stats{display:grid;grid-template-columns:repeat(3,1fr);text-align:center;gap:8px;margin-bottom:12px}
.stats small{display:block;color:var(--mut);font-size:.7rem}
.stats b{font-variant-numeric:tabular-nums}
canvas{width:100%;height:90px;display:block}
.warn{display:none;border-color:#fbbf24;color:#fde68a;font-size:.86rem}
.link{display:block;text-align:center;margin:4px auto 0;background:none;border:0;color:var(--mut);font-size:.78rem;text-decoration:underline;padding:8px}
.modal{position:fixed;inset:0;background:rgba(3,6,18,.75);display:flex;align-items:center;justify-content:center;padding:18px;opacity:0;visibility:hidden;transition:.3s;z-index:5}
.modal.open{opacity:1;visibility:visible}
.sheet{width:100%;max-width:380px;background:#111731;border:1px solid var(--line);border-radius:22px;padding:22px;transform:translateY(40px) scale(.9);transition:.4s cubic-bezier(.2,.9,.3,1.4)}
.open .sheet{transform:none}
.sheet h2{font-size:1.15rem;margin-bottom:8px}
.sheet p{color:var(--mut);font-size:.9rem;line-height:1.5;margin-bottom:14px}
.steps{display:flex;gap:6px;margin-bottom:16px}
.steps span{flex:1;height:5px;border-radius:5px;background:var(--line);transition:.4s}
.steps span.on{background:linear-gradient(90deg,var(--a),var(--b))}
input{width:100%;font:inherit;font-size:1.3rem;text-align:center;color:var(--txt);background:#0b1024;border:1px solid var(--line);border-radius:12px;padding:11px;margin-bottom:14px}
#toast{position:fixed;left:50%;bottom:24px;transform:translate(-50%,120px);background:#111731;border:1px solid var(--ok);border-radius:99px;padding:11px 20px;font-size:.9rem;opacity:0;transition:.45s cubic-bezier(.2,.9,.3,1.4);z-index:9;white-space:nowrap}
#toast.show{transform:translate(-50%,0);opacity:1}
#toast.bad{border-color:var(--bad)}
.confetti{position:fixed;top:-12px;width:8px;height:14px;z-index:8;animation:fall 2.2s ease-in forwards;pointer-events:none}
@keyframes fall{to{transform:translateY(105vh) rotate(720deg);opacity:.2}}
@media (prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style>
</head>
<body>
<div class="blob one"></div><div class="blob two"></div><div class="blob three"></div>
<main>
  <header>
    <h1>EMC SmartScale</h1>
    <div class="pill" id="conn"><span class="dot"></span><span id="connTxt">Connecting</span></div>
  </header>

  <div class="card warn" id="warn">Not calibrated yet. Readings are only rough. Tap <b>Calibrate</b>.</div>

  <section class="card" id="hero">
    <div class="gauge">
      <svg viewBox="0 0 200 180" aria-hidden="true">
        <defs><linearGradient id="grad" x1="0" x2="1">
          <stop offset="0" stop-color="#22d3ee"/><stop offset=".55" stop-color="#a78bfa"/><stop offset="1" stop-color="#f472b6"/>
        </linearGradient></defs>
        <path class="ticks" d="M41 159A84 84 0 1 1 159 159" transform="translate(0,0)"/>
        <path class="arc" stroke="rgba(255,255,255,.08)" d="M33 167A95 95 0 1 1 167 167"/>
        <path class="arc" id="fill" pathLength="100" d="M33 167A95 95 0 1 1 167 167"/>
      </svg>
      <div class="read">
        <div id="num">0</div>
        <div id="unit">grams</div>
        <div id="badge">Waiting</div>
      </div>
    </div>
    <div class="pan">
      <div class="ripple" id="ripple"></div>
      <div class="plate" id="plate"><div class="box" id="box"></div><i></i></div>
      <div class="base"></div>
    </div>
    <div class="seg" id="seg">
      <button class="on" data-u="g">g</button><button data-u="kg">kg</button><button data-u="lb">lb</button>
    </div>
  </section>

  <div class="row card">
    <button class="main" id="tare">Tare (zero)</button>
    <button id="openCal">Calibrate</button>
  </div>

  <section class="card">
    <div class="stats">
      <div><small>PEAK</small><b id="peak">0 g</b></div>
      <div><small>CAPACITY USED</small><b id="pct">0%</b></div>
      <div><small>CAL FACTOR</small><b id="factor">-</b></div>
    </div>
    <canvas id="chart"></canvas>
    <button class="link" id="resetPeak">Reset peak</button>
    <button class="link" id="erase">Erase saved calibration</button>
    <a class="link" href="/network">Network settings</a>
  </section>
  <div class="mark" aria-hidden="true"></div>
</main>

<div class="modal" id="modal" role="dialog" aria-modal="true">
  <div class="sheet">
    <div class="steps"><span id="s1"></span><span id="s2"></span></div>
    <h2 id="mTitle"></h2>
    <p id="mText"></p>
    <input id="weight" type="number" inputmode="decimal" min="50" max="20000" placeholder="Known weight in grams">
    <div class="row"><button id="cancel">Cancel</button><button class="main" id="next">Next</button></div>
  </div>
</div>
<div id="toast" role="status"></div>

<script>
const $ = id => document.getElementById(id);
let unit = 'g', target = 0, shown = 0, peak = 0, max = 20000;
let data = null, wasStable = false, pending = null, step = 1;
const history = [];

function fmt(g) {
  if (unit === 'kg') return (g / 1000).toFixed(3);
  if (unit === 'lb') return (g / 453.59237).toFixed(3);
  return String(Math.round(g) || 0);
}

function animate() {
  shown += (target - shown) * 0.18;
  if (Math.abs(target - shown) < 0.3) shown = target;
  const frac = Math.min(Math.max(shown / max, 0), 1);
  $('num').textContent = fmt(shown);
  $('fill').style.strokeDashoffset = 100 - frac * 100;
  $('fill').style.opacity = frac > 0.002 ? 1 : 0;
  requestAnimationFrame(animate);
}

function toast(msg, ok = true) {
  const t = $('toast');
  t.textContent = msg;
  t.className = 'show' + (ok ? '' : ' bad');
  clearTimeout(t.timer);
  t.timer = setTimeout(() => t.className = '', 2600);
}

function confetti() {
  for (let i = 0; i < 70; i++) {
    const c = document.createElement('div');
    c.className = 'confetti';
    c.style.left = Math.random() * 100 + 'vw';
    c.style.background = `hsl(${Math.random() * 360},85%,65%)`;
    c.style.animationDelay = Math.random() * 0.7 + 's';
    document.body.appendChild(c);
    setTimeout(() => c.remove(), 3200);
  }
}

function draw() {
  const cv = $('chart'), r = window.devicePixelRatio || 1;
  const w = cv.clientWidth, h = cv.clientHeight;
  cv.width = w * r; cv.height = h * r;
  const x = cv.getContext('2d');
  x.scale(r, r);
  if (history.length < 2) return;
  const lo = Math.min(...history), span = Math.max(Math.max(...history) - lo, 20);
  const pts = history.map((v, i) => [i / 79 * w, h - 6 - (v - lo) / span * (h - 12)]);
  x.beginPath();
  pts.forEach((p, i) => i ? x.lineTo(...p) : x.moveTo(...p));
  x.strokeStyle = '#22d3ee'; x.lineWidth = 2; x.stroke();
  x.lineTo(pts[pts.length - 1][0], h); x.lineTo(0, h); x.closePath();
  const g = x.createLinearGradient(0, 0, 0, h);
  g.addColorStop(0, 'rgba(34,211,238,.35)'); g.addColorStop(1, 'rgba(34,211,238,0)');
  x.fillStyle = g; x.fill();
}

function update(d) {
  data = d; max = d.max;
  target = d.sensor ? d.g : 0;
  const over = d.g > d.max;
  const frac = Math.min(Math.max(target / max, 0), 1);
  document.body.classList.toggle('is-stable', d.sensor && d.stable && !over);
  document.body.classList.toggle('over', over);
  $('badge').textContent = !d.sensor ? 'Sensor error' : d.job === 1 ? 'Taring...' :
    d.job === 2 ? 'Calibrating...' : over ? 'OVERLOAD' : d.stable ? 'Stable' : 'Measuring';
  if (d.stable && !wasStable && d.g > 5) {
    const r = $('ripple');
    r.classList.remove('go'); void r.offsetWidth; r.classList.add('go');
  }
  wasStable = d.stable;
  // cube root so small items are still visible
  $('box').style.transform = `translateX(-50%) scale(${target > 3 ? 0.35 + Math.cbrt(frac) * 0.9 : 0})`;
  $('plate').style.transform = `translateX(-50%) translateY(${frac * 10}px)`;
  peak = Math.max(peak, target);
  $('peak').textContent = fmt(peak) + ' ' + unit;
  $('pct').textContent = (frac * 100).toFixed(1) + '%';
  $('factor').textContent = d.cal ? d.factor.toFixed(2) : 'not set';
  $('warn').style.display = d.cal ? 'none' : 'block';
  history.push(target);
  if (history.length > 80) history.shift();
  draw();

  // The scale rebooted while we were waiting
  if (pending && d.seq < pending.id - 1) { pending = null; busy(false); toast('Scale restarted, try again', false); }

  // Has the tare / calibration we asked for finished?
  if (pending && d.seq >= pending.id) {
    const kind = pending.kind;
    pending = null;
    busy(false);
    toast(d.msg, d.ok);
    if (d.ok && kind === 'tare') peak = 0;
    if (d.ok && kind === 'zero') showStep(2);
    if (d.ok && kind === 'cal') { closeModal(); confetti(); peak = 0; }
  }
}

async function poll() {
  try {
    const r = await fetch('/api/data', { signal: AbortSignal.timeout ? AbortSignal.timeout(3000) : undefined });
    update(await r.json());
    $('conn').classList.add('live');
    $('connTxt').textContent = 'Live';
  } catch (e) {
    $('conn').classList.remove('live');
    $('connTxt').textContent = 'Offline';
  }
  setTimeout(poll, 250);
}

function busy(on) {
  ['tare', 'openCal', 'next', 'erase'].forEach(i => $(i).disabled = on);
}

async function send(url, kind) {
  busy(true);
  try {
    const j = await (await fetch(url, { method: 'POST' })).json();
    if (!j.ok) { busy(false); toast(j.msg, false); return; }
    if (kind) pending = { id: j.id, kind };
    else { busy(false); toast(j.msg); }
  } catch (e) {
    busy(false);
    toast('Could not reach the scale', false);
  }
}

function showStep(n) {
  step = n;
  $('s1').classList.add('on');
  $('s2').classList.toggle('on', n === 2);
  $('mTitle').textContent = n === 1 ? '1. Empty the platform' : '2. Add a known weight';
  $('mText').textContent = n === 1
    ? 'Remove everything, then tap Next to set the zero point.'
    : 'Place the weight in the centre, type its exact value in grams, wait a moment and tap Save.';
  $('weight').style.display = n === 2 ? 'block' : 'none';
  $('next').textContent = n === 1 ? 'Next' : 'Save';
}

function closeModal() { $('modal').classList.remove('open'); }

$('tare').onclick = () => send('/api/tare', 'tare');
$('openCal').onclick = () => { showStep(1); $('modal').classList.add('open'); };
$('cancel').onclick = closeModal;
$('next').onclick = () => {
  if (step === 1) return send('/api/tare', 'zero');
  const w = parseFloat($('weight').value);
  if (!(w >= 50 && w <= max)) return toast('Enter 50 to ' + max + ' g', false);
  send('/api/calibrate?weight=' + w, 'cal');
};
$('erase').onclick = () => { if (confirm('Erase the saved calibration?')) send('/api/reset'); };
$('resetPeak').onclick = () => peak = 0;
$('seg').onclick = e => {
  if (!e.target.dataset.u) return;
  unit = e.target.dataset.u;
  [...$('seg').children].forEach(b => b.classList.toggle('on', b === e.target));
  $('unit').textContent = { g: 'grams', kg: 'kilograms', lb: 'pounds' }[unit];
};

animate();
poll();
</script>
</body>
</html>
)rawliteral";
