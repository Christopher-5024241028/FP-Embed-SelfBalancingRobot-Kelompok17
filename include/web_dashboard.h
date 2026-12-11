#pragma once
#include <Arduino.h>

// ============================================================================
// DASHBOARD WIFI CHROME — 100% OFFLINE (PROGMEM, TANPA INTERNET / CDN!)
// Akses: Hubungkan WiFi Laptop ke "BalanceBot-B401" -> http://192.168.4.1
// ============================================================================

const char WEB_DASHBOARD_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>BalanceBot Kelompok 17 — Dashboard WiFi &amp; Joystick</title>
  <style>
    :root {
      --bg:#0b1120; --card:#131c31; --sub:#0f172a; --bd:#26344f;
      --fg:#f1f5f9; --mut:#94a3b8; --pri:#38bdf8; --ok:#34d399;
      --warn:#fbbf24; --err:#f87171; --pur:#c084fc;
    }
    *{box-sizing:border-box}
    body{margin:0;background:var(--bg);color:var(--fg);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;font-size:14px}
    .wrap{max-width:1280px;margin:0 auto;padding:14px;display:flex;flex-direction:column;gap:12px}
    .hdr{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px;padding-bottom:10px;border-bottom:1px solid var(--bd)}
    .title{margin:0;font-size:18px;font-weight:800;display:flex;align-items:center;gap:8px;flex-wrap:wrap}
    .pill{font-size:11.5px;font-weight:700;padding:3px 10px;border-radius:999px;border:1px solid var(--bd);background:var(--card)}
    .mono{font-family:ui-monospace,Consolas,monospace;font-variant-numeric:tabular-nums}
    .row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
    .g4{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
    @media(min-width:760px){.g4{grid-template-columns:repeat(4,1fr)}}
    .g2{display:grid;grid-template-columns:1fr;gap:12px}
    @media(min-width:920px){.g2{grid-template-columns:7fr 5fr}}
    .g2eq{display:grid;grid-template-columns:1fr;gap:12px}
    @media(min-width:860px){.g2eq{grid-template-columns:1fr 1fr}}
    .card{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:12px 14px}
    .ctitle{font-size:13px;font-weight:700;color:var(--pri);margin:0 0 10px;display:flex;justify-content:space-between;align-items:center;gap:8px;border-bottom:1px solid var(--bd);padding-bottom:7px}
    .tlbl{font-size:11.5px;color:var(--mut)}
    .tval{font-size:21px;font-weight:800;margin:2px 0}
    .tsub{font-size:11px;color:var(--mut)}
    .btn{font-family:inherit;font-size:12.5px;font-weight:700;padding:8px 13px;border-radius:8px;border:1px solid var(--bd);background:var(--sub);color:var(--fg);cursor:pointer;transition:.12s}
    .btn:hover{border-color:var(--pri)}
    .btn-ok{background:#059669;border-color:#10b981;color:#fff}
    .btn-pri{background:#0284c7;border-color:#38bdf8;color:#fff}
    .btn-warn{background:#b45309;border-color:#fbbf24;color:#fff}
    .btn-err{background:#dc2626;border-color:#f87171;color:#fff}
    .btn-big{padding:10px 18px;font-size:13.5px}
    .alert{display:none;padding:10px 14px;border-radius:10px;background:rgba(248,113,113,.16);border:1px solid var(--err);color:#fecaca;font-weight:700}
    .alert.show{display:block}
    canvas{display:block;width:100%;background:var(--sub);border:1px solid var(--bd);border-radius:9px}
    .joy-wrap{display:flex;flex-direction:column;align-items:center;gap:8px;margin:4px 0}
    .joy-base{position:relative;width:190px;height:190px;border-radius:50%;background:radial-gradient(circle at center,#1e293b 0%,#0f172a 72%);border:2px solid var(--pri);box-shadow:inset 0 0 24px rgba(56,189,248,.16);touch-action:none;user-select:none;cursor:grab}
    .joy-base:active{cursor:grabbing}
    .joy-cross-h,.joy-cross-v{position:absolute;background:rgba(148,163,184,.25);pointer-events:none}
    .joy-cross-h{left:14px;right:14px;top:50%;height:1px}
    .joy-cross-v{top:14px;bottom:14px;left:50%;width:1px}
    .joy-lbl{position:absolute;font-size:10px;font-weight:800;color:var(--mut);pointer-events:none}
    .joy-knob{position:absolute;left:50%;top:50%;width:64px;height:64px;margin:-32px 0 0 -32px;border-radius:50%;background:radial-gradient(circle at 35% 35%,#7dd3fc,#0284c7);border:2px solid #e0f2fe;box-shadow:0 4px 16px rgba(56,189,248,.55);pointer-events:none;transition:transform .04s linear}
    .srow{display:grid;grid-template-columns:138px 1fr 72px;gap:8px;align-items:center;margin-bottom:8px;font-size:12.5px}
    .srow label{color:var(--mut);font-weight:600}
    .srow input[type=range]{width:100%;accent-color:var(--pri)}
    .srow input[type=number]{width:100%;padding:4px 6px;border-radius:6px;border:1px solid var(--bd);background:var(--sub);color:var(--fg);font-family:ui-monospace,monospace;font-size:12px;text-align:right}
    .chk{display:inline-flex;align-items:center;gap:6px;font-size:12.5px;color:var(--fg);cursor:pointer;padding:5px 9px;border:1px solid var(--bd);border-radius:8px;background:var(--sub)}
    .chk input{accent-color:var(--pri);width:15px;height:15px}
    .toast{position:fixed;right:16px;bottom:16px;padding:9px 14px;border-radius:9px;background:#0f172a;border:1px solid var(--ok);color:var(--ok);font-weight:700;font-size:12.5px;opacity:0;transition:.2s;pointer-events:none;z-index:99}
    .toast.show{opacity:1}
    .ok{color:var(--ok)} .warn{color:var(--warn)} .err{color:var(--err)} .pri{color:var(--pri)} .pur{color:var(--pur)}
  </style>
</head>
<body>
<div class="wrap">
  <!-- HEADER & MAIN SAFETY CONTROLS -->
  <div class="hdr">
    <div>
      <h1 class="title">
        🤖 BalanceBot — Kelompok 17
        <span id="badge-conn" class="pill mono warn">● Menghubungkan...</span>
        <span id="badge-mode" class="pill mono pri">STANDBY</span>
      </h1>
      <div class="tsub">Lab B401 ITS · WiFi: <b>BalanceBot-Kelompok17</b> · Dual-Core FreeRTOS (250 Hz PID + Hold-Position) · Joystick &amp; WASD</div>
    </div>
    <div class="row">
      <button id="btn-arm" class="btn btn-ok btn-big">▶ AKTIFKAN BALANCING (ARM)</button>
      <button id="btn-standby" class="btn btn-warn btn-big">⏸ STANDBY</button>
      <button id="btn-estop" class="btn btn-err btn-big">🛑 STOP DARURAT (SPASI)</button>
    </div>
  </div>

  <!-- LOW BATTERY / IMU WARNING BANNER -->
  <div id="banner-alert" class="alert"></div>

  <!-- 4 REAL-TIME TELEMETRY CARDS -->
  <div class="g4">
    <div class="card">
      <div class="tlbl">Sudut Kemiringan (Pitch)</div>
      <div id="v-pitch" class="tval mono ok">0.00°</div>
      <div id="v-pitch-sub" class="tsub mono">Target: 0.00° · Gyro: 0.0°/s</div>
    </div>
    <div class="card">
      <div class="tlbl">Baterai 2S 18650 (GPIO 35)</div>
      <div id="v-bat" class="tval mono pri">0.00 V</div>
      <div id="v-bat-sub" class="tsub">Cas di luar jika ≤ 6.60 V</div>
    </div>
    <div class="card">
      <div class="tlbl">Output PWM (Kiri / Kanan)</div>
      <div id="v-pwm" class="tval mono warn">0 / 0</div>
      <div id="v-pid-sub" class="tsub mono">P:0 I:0 D:0</div>
    </div>
    <div class="card">
      <div class="tlbl">Performa Real-Time &amp; Sensor</div>
      <div id="v-hz" class="tval mono pur">0 Hz</div>
      <div id="v-imu" class="tsub mono">MPU6500: Checking...</div>
    </div>
  </div>

  <!-- GRAPH + VISUAL TILT + WASD REMOTE -->
  <div class="g2">
    <div class="card">
      <div class="ctitle">
        <span>📈 Grafik Live Sudut Pitch (°) &amp; Output PID</span>
        <span class="tsub mono" style="font-weight:600">
          <span class="ok">■ Pitch</span> &nbsp; <span class="warn">■ Target</span> &nbsp; <span class="pri">■ PID/5</span>
        </span>
      </div>
      <div style="display:grid;grid-template-columns:1fr 125px;gap:10px;align-items:center">
        <canvas id="cv-graph" height="210"></canvas>
        <canvas id="cv-tilt" width="125" height="210" style="height:210px"></canvas>
      </div>
    </div>

    <div class="card">
      <div class="ctitle">
        <span>🕹️ Joystick Analog &amp; WASD (Kelompok 17)</span>
        <span id="v-cmd" class="tsub mono pri">DIAM (0%, 0%)</span>
      </div>
      <div class="joy-wrap">
        <div id="joy-base" class="joy-base">
          <div class="joy-cross-h"></div>
          <div class="joy-cross-v"></div>
          <span class="joy-lbl" style="top:6px;left:50%;transform:translateX(-50%)">MAJU (W)</span>
          <span class="joy-lbl" style="bottom:6px;left:50%;transform:translateX(-50%)">MUNDUR (S)</span>
          <span class="joy-lbl" style="left:7px;top:50%;transform:translateY(-50%)">A</span>
          <span class="joy-lbl" style="right:7px;top:50%;transform:translateY(-50%)">D</span>
          <div id="joy-knob" class="joy-knob"></div>
        </div>
      </div>
      <div class="row" style="justify-content:center;margin-top:8px">
        <button id="btn-zero" class="btn btn-pri">🎯 Set Titik Nol</button>
        <button id="btn-cal" class="btn">🧭 Kalibrasi Gyro</button>
      </div>
      <p class="tsub" style="margin:8px 0 0;text-align:center">
        Geser <b>Joystick</b> (HP/Mouse) atau tahan <b>W / A / S / D</b> di keyboard.<br/>
        Lepas = otomatis diam di tempat! Tekan <b>SPASI</b> = Stop Darurat!
      </p>
    </div>
  </div>

  <!-- LIVE PID TUNING + BENCH DIAGNOSTICS -->
  <div class="g2eq">
    <div class="card">
      <div class="ctitle">
        <span>🎛️ Live Tuning PID &amp; Filter (Tanpa Upload Ulang!)</span>
        <div class="row">
          <button id="btn-save" class="btn btn-ok">💾 Simpan Permanen</button>
          <button id="btn-reset" class="btn">↺ Reset</button>
        </div>
      </div>

      <div class="srow"><label>Kp (Kekuatan Tegak)</label><input id="r-kp" type="range" min="0" max="80" step="0.5"><input id="n-kp" type="number" step="0.5"></div>
      <div class="srow"><label>Ki (Koreksi Miring)</label><input id="r-ki" type="range" min="0" max="250" step="1"><input id="n-ki" type="number" step="1"></div>
      <div class="srow"><label>Kd (Peredam Goyang)</label><input id="r-kd" type="range" min="0" max="5" step="0.05"><input id="n-kd" type="number" step="0.05"></div>
      <div class="srow"><label>Setpoint Nol (°)</label><input id="r-sp" type="range" min="-15" max="15" step="0.1"><input id="n-sp" type="number" step="0.1"></div>
      <div class="srow"><label>Deadzone Motor TT</label><input id="r-min" type="range" min="0" max="150" step="1"><input id="n-min" type="number" step="1"></div>
      <div class="srow"><label>Trim Kanan/Kiri</label><input id="r-trim" type="range" min="0.70" max="1.30" step="0.01"><input id="n-trim" type="number" step="0.01"></div>
      <div class="srow"><label>Sudut Jalan W/S (°)</label><input id="r-dt" type="range" min="0.5" max="8" step="0.1"><input id="n-dt" type="number" step="0.1"></div>
      <div class="srow"><label>Kecepatan Belok A/D</label><input id="r-ts" type="range" min="15" max="120" step="1"><input id="n-ts" type="number" step="1"></div>

      <div class="row" style="margin-top:8px">
        <label class="chk"><input type="radio" name="fmode" value="0" id="fm-0"> Kalman Filter 1D (Halus)</label>
        <label class="chk"><input type="radio" name="fmode" value="1" id="fm-1"> Complementary Filter</label>
      </div>
    </div>

    <div class="card">
      <div class="ctitle">
        <span>🔧 Tes Motor &amp; Arah Sensor (Tanpa Bongkar Kabel!)</span>
        <span class="tsub">Aktif saat STANDBY</span>
      </div>
      <p class="tsub" style="margin:0 0 10px">
        1) Klik tes roda di bawah (berputar pelan 0,5 dtk). Jika roda mundur saat diklik <b>Maju</b>, cukup centang <b>Balik Arah</b>.<br/>
        2) Miringkan robot ke <b>DEPAN</b>: angka <b>Pitch</b> harus <b>POSITIF (+)</b>. Jika tidak bergerak → ganti <b>Sumbu IMU</b>; jika negatif (−) → centang <b>Balik Arah Pitch</b>!
      </p>
      <div class="row" style="margin-bottom:10px">
        <button class="btn btn-pri" onclick="testMot(140,0)">⬅ Kiri Maju</button>
        <button class="btn" onclick="testMot(-140,0)">⬅ Kiri Mundur</button>
        <button class="btn btn-pri" onclick="testMot(0,140)">Kanan Maju ➡</button>
        <button class="btn" onclick="testMot(0,-140)">Kanan Mundur ➡</button>
      </div>
      <div class="row" style="margin-bottom:10px">
        <label class="chk"><input id="c-invL" type="checkbox"> Balik Motor Kiri</label>
        <label class="chk"><input id="c-invR" type="checkbox"> Balik Motor Kanan</label>
        <label class="chk"><input id="c-invP" type="checkbox"> Balik Arah Pitch (±)</label>
      </div>
      <div class="row" style="margin-bottom:10px">
        <label class="chk"><input type="radio" name="paxis" value="0" id="ax-0"> Sumbu IMU: X (Default)</label>
        <label class="chk"><input type="radio" name="paxis" value="1" id="ax-1"> Sumbu IMU: Y (Diputar 90°)</label>
      </div>
      <div id="v-raw-imu" class="tsub mono pri" style="margin-bottom:8px;padding:6px 9px;background:var(--sub);border:1px solid var(--bd);border-radius:7px">
        Raw Accel: Ax=0.00g · Ay=0.00g · Az=0.00g
      </div>
      <div class="srow" style="margin-top:6px">
        <label>Kalibrasi Voltase 2S</label>
        <input id="r-bcal" type="range" min="0.85" max="1.15" step="0.005">
        <input id="n-bcal" type="number" step="0.005">
      </div>
      <p class="tsub" style="margin:4px 0 0">Cocokkan pembacaan voltase di atas dengan multimeter agar alarm <b>6,60 V</b> 100% akurat.</p>
    </div>
  </div>
</div>

<div id="toast" class="toast">Tersimpan!</div>

<script>
const $ = (id) => document.getElementById(id);
const toast = (msg) => {
  const el = $('toast'); el.textContent = msg; el.classList.add('show');
  clearTimeout(window._tt); window._tt = setTimeout(() => el.classList.remove('show'), 2000);
};

// Parameter bindings
const paramDefs = [
  ['kp', 'r-kp', 'n-kp'], ['ki', 'r-ki', 'n-ki'], ['kd', 'r-kd', 'n-kd'],
  ['sp', 'r-sp', 'n-sp'], ['min', 'r-min', 'n-min'],
  ['trim', 'r-trim', 'n-trim'], ['dt', 'r-dt', 'n-dt'], ['ts', 'r-ts', 'n-ts'],
  ['bcal', 'r-bcal', 'n-bcal']
];
let sendTimer = null;
function pushParams() {
  clearTimeout(sendTimer);
  sendTimer = setTimeout(() => {
    const q = new URLSearchParams({
      kp: $('n-kp').value, ki: $('n-ki').value, kd: $('n-kd').value,
      sp: $('n-sp').value, min: $('n-min').value,
      trim: $('n-trim').value, dt: $('n-dt').value, ts: $('n-ts').value,
      bcal: $('n-bcal').value,
      fm: $('fm-1').checked ? 1 : 0,
      ax: $('ax-1').checked ? 1 : 0,
      invP: $('c-invP').checked ? 1 : 0,
      invL: $('c-invL').checked ? 1 : 0,
      invR: $('c-invR').checked ? 1 : 0
    });
    fetch('/api/params?' + q.toString()).catch(() => {});
  }, 60);
}
paramDefs.forEach(([k, rid, nid]) => {
  $(rid).addEventListener('input', () => { $(nid).value = $(rid).value; pushParams(); });
  $(nid).addEventListener('change', () => { $(rid).value = $(nid).value; pushParams(); });
});
['fm-0','fm-1','ax-0','ax-1','c-invP','c-invL','c-invR'].forEach(id => $(id).addEventListener('change', pushParams));

async function loadParams() {
  try {
    const r = await fetch('/api/params');
    const p = await r.json();
    const setV = (rid, nid, v) => { $(rid).value = v; $(nid).value = v; };
    setV('r-kp','n-kp', p.kp); setV('r-ki','n-ki', p.ki); setV('r-kd','n-kd', p.kd);
    setV('r-sp','n-sp', p.sp); setV('r-min','n-min', p.min);
    setV('r-trim','n-trim', p.trim); setV('r-dt','n-dt', p.dt); setV('r-ts','n-ts', p.ts);
    setV('r-bcal','n-bcal', p.bcal);
    $(p.fm == 1 ? 'fm-1' : 'fm-0').checked = true;
    $(p.ax == 1 ? 'ax-1' : 'ax-0').checked = true;
    $('c-invP').checked = !!p.invP;
    $('c-invL').checked = !!p.invL;
    $('c-invR').checked = !!p.invR;
  } catch (e) {}
}

// Mode & Action buttons
$('btn-arm').onclick     = () => fetch('/api/mode?m=1').then(() => toast('BALANCING AKTIF (ARMED)!'));
$('btn-standby').onclick = () => fetch('/api/mode?m=0').then(() => toast('Mode STANDBY (Motor Mati)'));
$('btn-estop').onclick   = () => fetch('/api/mode?m=3').then(() => toast('🛑 STOP DARURAT AKTIF!'));
$('btn-zero').onclick    = () => fetch('/api/zero').then(() => { loadParams(); toast('🎯 Titik Nol (Setpoint) Diperbarui!'); });
$('btn-cal').onclick     = () => { toast('🧭 Kalibrasi Gyro (Tahan robot diam 1,5 dtk)...'); fetch('/api/calibrate').then(() => toast('✅ Kalibrasi Gyro Selesai!')); };
$('btn-save').onclick    = () => fetch('/api/save').then(() => toast('💾 Semua Setting Tersimpan Permanen di Flash!'));
$('btn-reset').onclick   = () => { if (confirm('Reset semua PID ke default?')) fetch('/api/reset').then(() => { loadParams(); toast('↺ Di-reset ke Default'); }); };
function testMot(l, r) { fetch('/api/testmotor?l=' + l + '&r=' + r).then(() => toast('Tes Motor: L=' + l + ' R=' + r)); }

// Virtual Analog Joystick (Touch + Mouse) + WASD Keyboard Sync!
const keys = { w: false, s: false, a: false, d: false };
let joyActive = false, joyTh = 0, joySt = 0;
const joyBase = $('joy-base'), joyKnob = $('joy-knob');
const MAX_R = 62;

function getCombinedCmd() {
  if (joyActive) return { th: joyTh, st: joySt };
  const th = (keys.w ? 1 : 0) - (keys.s ? 1 : 0);
  const st = (keys.d ? 1 : 0) - (keys.a ? 1 : 0);
  return { th, st };
}
function syncJoyUI() {
  const { th, st } = getCombinedCmd();
  const mag = Math.hypot(st, th);
  const sx = mag > 1 ? st / mag : st;
  const sy = mag > 1 ? th / mag : th;
  joyKnob.style.transform = `translate(${(sx * MAX_R).toFixed(1)}px, ${(-sy * MAX_R).toFixed(1)}px)`;
  if (Math.abs(th) < 0.04 && Math.abs(st) < 0.04) {
    $('v-cmd').textContent = 'DIAM (Hold Position)';
  } else {
    $('v-cmd').textContent = `Gas ${(th*100).toFixed(0)}% · Belok ${(st*100).toFixed(0)}%`;
  }
  return { th, st };
}

function updateJoyFromPointer(e) {
  const rect = joyBase.getBoundingClientRect();
  const cx = rect.left + rect.width * 0.5;
  const cy = rect.top + rect.height * 0.5;
  let dx = e.clientX - cx, dy = e.clientY - cy;
  const dist = Math.hypot(dx, dy);
  if (dist > MAX_R) { dx = dx * MAX_R / dist; dy = dy * MAX_R / dist; }
  // Deadzone kecil 8% di tengah agar tidak geser tak sengaja
  joySt = Math.abs(dx / MAX_R) < 0.08 ? 0 : +(dx / MAX_R).toFixed(2);
  joyTh = Math.abs(-dy / MAX_R) < 0.08 ? 0 : +(-dy / MAX_R).toFixed(2);
  syncJoyUI();
}
joyBase.addEventListener('pointerdown', (e) => {
  e.preventDefault(); joyActive = true;
  joyBase.setPointerCapture(e.pointerId);
  updateJoyFromPointer(e);
});
joyBase.addEventListener('pointermove', (e) => { if (joyActive) updateJoyFromPointer(e); });
const endJoy = () => { if (!joyActive) return; joyActive = false; joyTh = 0; joySt = 0; syncJoyUI(); };
joyBase.addEventListener('pointerup', endJoy);
joyBase.addEventListener('pointercancel', endJoy);

let wasMoving = false;
setInterval(() => {
  const { th, st } = syncJoyUI();
  const moving = (Math.abs(th) > 0.03 || Math.abs(st) > 0.03);
  if (moving || wasMoving) {
    fetch('/api/cmd?t=' + th.toFixed(2) + '&s=' + st.toFixed(2)).catch(() => {});
    wasMoving = moving;
  }
}, 100);

window.addEventListener('keydown', (e) => {
  if (e.target.tagName === 'INPUT') return;
  const k = e.key.toLowerCase();
  if (k === ' ') { e.preventDefault(); $('btn-estop').click(); return; }
  if (k in keys) { e.preventDefault(); keys[k] = true; syncJoyUI(); }
});
window.addEventListener('keyup', (e) => {
  const k = e.key.toLowerCase();
  if (k in keys) { keys[k] = false; syncJoyUI(); }
});

// Live Oscilloscope & Tilt Canvas
const hist = [];
const MAX_H = 140;
function drawCharts(pitch, target, pidOut) {
  hist.push({ p: pitch, t: target, o: pidOut / 5.0 });
  if (hist.length > MAX_H) hist.shift();

  // 1) Oscilloscope
  const c = $('cv-graph');
  const w = c.clientWidth || 420, h = 210;
  if (c.width !== w) c.width = w;
  const ctx = c.getContext('2d');
  ctx.fillStyle = '#0f172a'; ctx.fillRect(0, 0, w, h);

  // Grid (-45 .. +45 deg)
  ctx.strokeStyle = '#1e293b'; ctx.lineWidth = 1;
  [-30, -15, 0, 15, 30].forEach(deg => {
    const y = h * 0.5 - (deg / 45) * (h * 0.45);
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
    ctx.fillStyle = '#64748b'; ctx.font = '10px monospace';
    ctx.fillText(deg + '°', 4, y - 3);
  });
  ctx.strokeStyle = '#334155';
  ctx.beginPath(); ctx.moveTo(0, h * 0.5); ctx.lineTo(w, h * 0.5); ctx.stroke();

  const plot = (key, col, lw) => {
    ctx.strokeStyle = col; ctx.lineWidth = lw; ctx.beginPath();
    hist.forEach((pt, i) => {
      const x = (i / (MAX_H - 1)) * w;
      const v = Math.max(-45, Math.min(45, pt[key]));
      const y = h * 0.5 - (v / 45) * (h * 0.45);
      if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    });
    ctx.stroke();
  };
  plot('o', '#38bdf8', 1.5);
  plot('t', '#fbbf24', 1.6);
  plot('p', '#34d399', 2.4);

  // 2) Robot Tilt Gauge
  const ct = $('cv-tilt'), g = ct.getContext('2d');
  g.fillStyle = '#0f172a'; g.fillRect(0, 0, 125, 210);
  g.strokeStyle = '#334155'; g.beginPath(); g.moveTo(10, 175); g.lineTo(115, 175); g.stroke();
  g.save();
  g.translate(62.5, 154);
  g.rotate((Math.max(-60, Math.min(60, pitch))) * Math.PI / 180);
  // 3-Level Robot Silhouette
  g.fillStyle = '#14dca8'; g.fillRect(-16, -98, 32, 82);
  g.fillStyle = '#1e293b'; g.fillRect(-13, -92, 26, 16);
  g.fillStyle = '#dc2626'; g.fillRect(-13, -64, 26, 20);
  g.fillStyle = '#facc15'; g.fillRect(-11, -36, 22, 26);
  g.restore();
  // Wheel
  g.beginPath(); g.arc(62.5, 154, 20, 0, Math.PI * 2); g.fillStyle = '#334155'; g.fill();
  g.beginPath(); g.arc(62.5, 154, 12, 0, Math.PI * 2); g.fillStyle = '#facc15'; g.fill();
  g.fillStyle = Math.abs(pitch) > 35 ? '#f87171' : '#34d399';
  g.font = 'bold 13px monospace'; g.textAlign = 'center';
  g.fillText(pitch.toFixed(1) + '°', 62.5, 22);
}

// Live Telemetry Polling (12 Hz -> smooth & super light on ESP32!)
const modeNames = ['STANDBY', 'ARMED (BALANCING)', 'JATUH (>42°)', 'E-STOP', 'TES MOTOR', 'LOW BATTERY!'];
const modeCols  = ['pri', 'ok', 'warn', 'err', 'pur', 'err'];
async function poll() {
  try {
    const r = await fetch('/api/telemetry');
    const d = await r.json();
    $('badge-conn').textContent = '● WiFi Aktif';
    $('badge-conn').className = 'pill mono ok';

    const m = d.mode || 0;
    $('badge-mode').textContent = modeNames[m] || 'STANDBY';
    $('badge-mode').className = 'pill mono ' + (modeCols[m] || 'pri');

    $('v-pitch').textContent = d.pitch.toFixed(2) + '°';
    $('v-pitch').className = 'tval mono ' + (Math.abs(d.pitch) > 35 ? 'err' : (Math.abs(d.pitch) > 15 ? 'warn' : 'ok'));
    $('v-pitch-sub').textContent = 'Target: ' + d.tgt.toFixed(2) + '° · Gyro: ' + d.gyro.toFixed(1) + '°/s';

    $('v-bat').textContent = d.bat.toFixed(2) + ' V';
    $('v-bat').className = 'tval mono ' + (d.bat <= 6.60 ? 'err' : (d.bat <= 7.0 ? 'warn' : 'ok'));
    const pct = Math.max(0, Math.min(100, Math.round((d.bat - 6.4) / (8.4 - 6.4) * 100)));
    $('v-bat-sub').textContent = d.bat <= 6.60 ? '⚠️ SEGERA MATIKAN & CAS DI LUAR!' : ('Sisa ~' + pct + '% · Batas cas 6.60 V');

    $('v-pwm').textContent = d.pwmL + ' / ' + d.pwmR;
    $('v-pid-sub').textContent = 'P:' + d.p.toFixed(0) + '  I:' + d.i.toFixed(0) + '  D:' + d.d.toFixed(0);

    $('v-hz').textContent = d.hz.toFixed(0) + ' Hz';
    $('v-imu').textContent = d.imuOk
      ? ('MPU6500 OK (ID 0x' + d.who.toString(16).toUpperCase() + ')')
      : ('❌ IMU GAGAL (Scan: 0x' + d.who.toString(16).toUpperCase() + ')');
    if (typeof d.ax === 'number') {
      $('v-raw-imu').textContent = 'Raw Accel: Ax=' + d.ax.toFixed(2) + 'g · Ay=' + d.ay.toFixed(2) + 'g · Az=' + d.az.toFixed(2) + 'g';
    }

    const alerts = [];
    if (!d.imuOk) alerts.push('❌ MPU6500 tidak merespons (Scan: 0x' + d.who.toString(16).toUpperCase() + ')! Cek 3V3/GND/SDA(21)/SCL(22), pastikan SDA & SCL tidak tertukar, dan cek pin NCS (jika ada).');
    if (d.bat > 1.0 && d.bat <= 6.60) alerts.push('⚠️ BATERAI 2S RENDAH (' + d.bat.toFixed(2) + ' V)! Matikan SW1 & cas di charger eksternal agar sel 18650 awet!');
    const ab = $('banner-alert');
    ab.textContent = alerts.join('  |  ');
    ab.classList.toggle('show', alerts.length > 0);

    drawCharts(d.pitch, d.tgt, d.out);
  } catch (e) {
    $('badge-conn').textContent = '● Terputus';
    $('badge-conn').className = 'pill mono err';
  }
}

loadParams();
setInterval(poll, 85);
</script>
</body>
</html>
)rawliteral";
