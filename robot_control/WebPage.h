#pragma once
// Interface web do Tico: uma página só, sem nenhum recurso externo
// (a rede do robô não tem internet). Servida em "/" pelo WebUi.cpp.

static const char INDEX_HTML[] PROGMEM = R"TICO_HTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<meta name="theme-color" content="#0085ff">
<title>Tico</title>
<style>
  :root {
    --bg: #eef6ff; --card: #ffffff; --ink: #14284b; --muted: #5b6f8c; --line: #dbe9f7;
    --brand: #0085ff; --sun: #ffc93c; --blue: #2d6ee0; --purple: #9b5de5; --orange: #ff8c42;
    --green: #2ec4a0; --red: #ef476f; --gray: #93a3ba; --radius: 22px;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  html, body { margin: 0; background: var(--bg); color: var(--ink);
    font: 17px/1.4 "Trebuchet MS", "Nunito", system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
  button, input, select { font: inherit; }
  header { background: var(--brand); color: #fff; padding: 14px 16px; display: flex; align-items: center; gap: 10px;
    position: sticky; top: 0; z-index: 5; border-radius: 0 0 22px 22px; }
  header .logo { height: 34px; width: auto; max-width: calc(100% - 80px); color: #fff; display: block; margin-right: auto; }
  #conn { display: flex; align-items: center; gap: 6px; font-size: 14px; font-weight: 800; background: rgba(255,255,255,.18);
    padding: 4px 10px; border-radius: 999px; flex: 0 0 auto; }
  #conn i { width: 10px; height: 10px; border-radius: 50%; background: #bbb; display: inline-block; }
  #conn.on i { background: #6ee7a8; }
  nav { display: flex; gap: 10px; padding: 14px 16px 0; max-width: 760px; margin: 0 auto; }
  nav button { flex: 1; padding: 14px; border: 0; border-radius: 18px; background: #dcecff; color: var(--brand);
    font-size: 18px; font-weight: 800; cursor: pointer; }
  nav button.active { background: var(--brand); color: #fff; box-shadow: 0 4px 0 #0066c4; }
  main { max-width: 760px; margin: 0 auto; padding: 14px 16px 40px; }
  .view { display: none; } .view.active { display: block; }
  .card { background: var(--card); border-radius: var(--radius); padding: 18px; margin-bottom: 16px;
    box-shadow: 0 3px 0 var(--line); }
  .card h2 { font-size: 20px; margin: 0 0 12px; color: var(--brand); }
  .muted { color: var(--muted); font-size: 15px; }
  .grow { flex: 1; }
  button.big { border: 0; border-radius: 18px; padding: 16px 18px; font-size: 19px; font-weight: 800; cursor: pointer;
    color: #fff; background: var(--brand); box-shadow: 0 4px 0 rgba(0,0,0,.18); }
  button.big:active { transform: translateY(3px); box-shadow: 0 1px 0 rgba(0,0,0,.18); }
  button.big:disabled { opacity: .45; cursor: default; }
  button.go { background: var(--green); } button.stop { background: var(--red); }
  button.soft { background: #dcecff; color: var(--brand); }

  /* Mascote */
  .bot { display: flex; gap: 12px; align-items: center; margin-bottom: 16px; }
  .bot svg { flex: 0 0 auto; }
  .bubble { position: relative; background: #fff; border-radius: 20px; padding: 12px 16px; font-weight: 700;
    box-shadow: 0 3px 0 var(--line); flex: 1; }
  .bubble::before { content: ""; position: absolute; left: -10px; top: 50%; margin-top: -10px; border: 10px solid transparent;
    border-right-color: #fff; border-left: 0; }
  .bubble.bad { background: #ffe3ea; } .bubble.bad::before { border-right-color: #ffe3ea; }
  .bubble.good { background: #dff7ef; } .bubble.good::before { border-right-color: #dff7ef; }

  /* Joystick */
  #pad { width: min(78vw, 300px); aspect-ratio: 1; margin: 6px auto 16px; border-radius: 50%; position: relative;
    background: radial-gradient(circle, #eef6ff 0 55%, #d8eaff 56% 100%); border: 4px solid #c6e0fc; touch-action: none;
    user-select: none; }
  #pad .arrow { position: absolute; font-size: 22px; color: #9cc8f5; font-weight: 900; }
  #knob { position: absolute; left: 50%; top: 50%; width: 36%; aspect-ratio: 1; margin: -18% 0 0 -18%; border-radius: 50%;
    background: radial-gradient(circle at 35% 30%, #ffe08a, var(--sun) 55%, #f0a500); box-shadow: 0 8px 16px rgba(120, 90, 0, .35);
    z-index: 1; pointer-events: none; display: grid; place-items: center; font-size: 34px; }
  .gauges { display: flex; gap: 10px; }
  .gauge { flex: 1; background: #f2f8ff; border-radius: 16px; padding: 10px; text-align: center; font-weight: 700; }
  .gauge b { display: block; font-size: 26px; color: var(--brand); }
  .speed { display: flex; align-items: center; gap: 10px; font-size: 26px; }
  input[type=range] { flex: 1; accent-color: var(--brand); height: 30px; }

  /* Programação: blocos encaixados */
  .prog { list-style: none; margin: 0; padding: 0; }
  .blk { --c: var(--gray); position: relative; background: var(--c); color: #fff; border-radius: 16px; padding: 12px;
    margin-bottom: 12px; box-shadow: 0 4px 0 rgba(0,0,0,.15); }
  .blk::after { content: ""; position: absolute; left: 26px; bottom: -14px; width: 40px; height: 16px; background: var(--c);
    border-radius: 0 0 12px 12px; z-index: 1; }
  .blk.end::after { display: none; }
  .blk.hat { --c: #0058b0; border-radius: 26px 26px 16px 16px; font-weight: 800; font-size: 18px; }
  .blk.end { --c: #0058b0; font-weight: 800; font-size: 18px; }
  .blk.t-f { --c: var(--blue); } .blk.t-b { --c: var(--purple); }
  .blk.t-l { --c: var(--orange); } .blk.t-r { --c: var(--green); }
  .blk .grid { display: grid; grid-template-columns: auto 1fr auto; gap: 8px 8px; align-items: center; }
  .blk .num { width: 30px; height: 30px; border-radius: 50%; background: rgba(255,255,255,.3); font-weight: 900;
    display: grid; place-items: center; flex: 0 0 auto; }
  .blk select, .blk input { border: 0; border-radius: 12px; padding: 10px; background: #fff; color: var(--ink); font-weight: 700;
    min-width: 0; }
  .blk select:disabled, .blk input:disabled { opacity: .7; }
  .blk .type { flex: 1; font-size: 17px; }
  .blk .body { display: flex; gap: 8px; grid-column: 1 / 3; }
  .blk .qty { flex: 0 0 34%; font-size: 20px; text-align: center; }
  .blk .qty::placeholder { font-size: 13px; }
  .blk .unit { flex: 1; }
  .blk .tools { display: flex; flex-direction: column; gap: 4px; grid-column: 3; grid-row: 1 / 3; }
  .blk .tools button { border: 0; border-radius: 10px; width: 34px; height: 30px; background: rgba(255,255,255,.3);
    color: #fff; font-weight: 900; cursor: pointer; padding: 0; }
  .blk .msg { margin-top: 8px; font-weight: 700; font-size: 15px; }
  .blk .msg:empty { display: none; }
  .blk.err { outline: 4px solid var(--red); outline-offset: 2px; }
  .blk.err .msg { background: #fff; color: var(--red); border-radius: 10px; padding: 6px 10px; }
  .blk.current { outline: 4px solid var(--sun); outline-offset: 2px; }
  .blk.done .msg { background: rgba(255,255,255,.25); border-radius: 10px; padding: 6px 10px; }
  .addblk { --c: transparent; width: 100%; border: 3px dashed #b9d3ee; background: #fff; color: var(--brand); border-radius: 16px;
    padding: 12px; font-size: 18px; font-weight: 800; cursor: pointer; margin-bottom: 12px; }
  .ideas { display: flex; flex-wrap: wrap; gap: 8px; justify-content: center; margin: 4px 0 14px; }
  .ideas button { border: 3px solid var(--line); background: #fff; border-radius: 999px; padding: 8px 14px; font-weight: 800;
    cursor: pointer; color: var(--ink); }

  /* Estatísticas (escondidas) */
  details.reveal { border-radius: 18px; background: #fff7de; }
  details.reveal summary { list-style: none; cursor: pointer; padding: 14px 16px; font-weight: 800; color: #8a5a00;
    display: flex; align-items: center; gap: 10px; font-size: 18px; }
  details.reveal summary::-webkit-details-marker { display: none; }
  details.reveal summary::after { content: "👀 Ver"; margin-left: auto; background: var(--sun); color: #5c3c00;
    padding: 6px 12px; border-radius: 999px; font-size: 15px; white-space: nowrap; }
  details.reveal[open] summary::after { content: "🙈 Esconder"; }
  details.reveal .body { padding: 0 16px 16px; }
  .stats h3 { font-size: 17px; margin: 16px 0 8px; color: #8a5a00; }
  #map { width: 100%; height: 300px; display: block; border-radius: 16px; background: #fafcff; }
  .summary { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .summary div { background: #fff; border-radius: 14px; padding: 10px; font-weight: 700; font-size: 15px; }
  .summary div b { display: block; font-size: 19px; color: var(--brand); }
  .summary div span { font-weight: 600; color: var(--muted); font-size: 13px; }
  .summary div.full { grid-column: 1 / -1; }
  .conv { background: #fff; border-radius: 14px; padding: 10px; margin-bottom: 8px; font-size: 14px; }
  .conv b { display: block; margin-bottom: 4px; font-size: 15px; }
  .conv .eq { font-family: ui-monospace, Menlo, Consolas, monospace; color: #6b4b00; line-height: 1.6; font-size: 13px; }
  .actions { position: sticky; bottom: 0; background: var(--bg); padding: 10px 0; display: flex; gap: 8px; z-index: 3; }
  #toast { position: fixed; left: 50%; bottom: 96px; transform: translateX(-50%) scale(.8); opacity: 0; background: var(--ink);
    color: #fff; padding: 12px 18px; border-radius: 18px; transition: .2s; z-index: 10; max-width: 90vw; font-weight: 700;
    pointer-events: none; text-align: center; }
  #toast.show { transform: translateX(-50%) scale(1); opacity: 1; }
  .confetti { position: fixed; top: -20px; font-size: 26px; z-index: 20; pointer-events: none; animation: fall 2.2s linear forwards; }
  @keyframes fall { to { transform: translateY(110vh) rotate(540deg); } }
</style>
</head>
<body>
<header>
  <svg class="logo" viewBox="0 0 226 83" fill="currentColor" role="img" aria-label="Tico"><path d="M23 82L23 13.0001L0 13V0L60 6.64436e-05V13H36L36 82H23Z" /> <path d="M47 82V23H60.0625V82H47Z" /> <path d="M82.5846 82.16C80.0006 82.16 77.6546 81.514 75.5466 80.222C73.4386 78.93 71.7386 77.23 70.4466 75.122C69.1546 73.014 68.5087 70.668 68.5087 68.084V37.076C68.5087 34.492 69.1546 32.146 70.4466 30.038C71.7386 27.93 73.4386 26.23 75.5466 24.938C77.6546 23.646 80.0006 23 82.5846 23H128.485V36.362H83.0947C82.7547 36.362 82.4487 36.498 82.1767 36.77C81.9726 36.974 81.8707 37.246 81.8707 37.586V67.574C81.8707 67.914 81.9726 68.22 82.1767 68.492C82.4487 68.696 82.7547 68.798 83.0947 68.798H128.587V82.16H82.5846Z" /> <path d="M181 0C184.59 0 187.5 2.91015 187.5 6.5C187.5 9.74975 185.115 12.4418 182 12.9229V22.8398H211.735C214.319 22.8399 216.665 23.4863 218.773 24.7783C220.949 26.0703 222.649 27.7701 223.873 29.8779C225.165 31.9859 225.812 34.332 225.812 36.916V67.9238C225.812 70.5078 225.165 72.8539 223.873 74.9619C222.649 77.0699 220.983 78.7695 218.875 80.0615C216.767 81.3535 214.387 82 211.735 82H149.81C147.226 82 144.879 81.3535 142.771 80.0615C140.663 78.7695 138.963 77.0699 137.671 74.9619C136.379 72.854 135.733 70.5078 135.733 67.9238V36.916C135.733 34.3321 136.379 31.9859 137.671 29.8779C138.963 27.7699 140.663 26.0703 142.771 24.7783C144.879 23.4863 147.226 22.8398 149.81 22.8398H180V12.9229C176.885 12.4418 174.5 9.74975 174.5 6.5C174.5 2.91015 177.41 0 181 0ZM163 38C155.268 38 149 44.268 149 52C149 59.732 155.268 66 163 66C170.732 66 177 59.732 177 52C177 44.268 170.732 38 163 38ZM199 38C191.268 38 185 44.268 185 52C185 59.732 191.268 66 199 66C206.732 66 213 59.732 213 52C213 44.268 206.732 38 199 38Z" /></svg>
  <div id="conn"><i></i><span>OFF</span></div>
</header>

<nav>
  <button data-view="joy" class="active">🕹️ Dirigir</button>
  <button data-view="prog">🧩 Programar</button>
</nav>

<main>
  <!-- ===================== DIRIGIR ===================== -->
  <section id="view-joy" class="view active">
    <div class="card">
      <h2>Arraste a bolinha para dirigir!</h2>
      <div id="pad">
        <span class="arrow" style="left:50%;top:6%;transform:translateX(-50%)">▲</span>
        <span class="arrow" style="left:50%;bottom:6%;transform:translateX(-50%)">▼</span>
        <span class="arrow" style="left:6%;top:50%;transform:translateY(-50%)">◀</span>
        <span class="arrow" style="right:6%;top:50%;transform:translateY(-50%)">▶</span>
        <div id="knob"></div>
      </div>
      <div class="gauges">
        <div class="gauge">Roda esquerda<b id="vl">0</b><span class="muted">cm por segundo</span></div>
        <div class="gauge">Roda direita<b id="vr">0</b><span class="muted">cm por segundo</span></div>
      </div>
    </div>
    <div class="card">
      <h2>Velocidade máxima: <span id="spdTxt">20</span> cm/s</h2>
      <div class="speed">🐢<input id="spd" type="range" min="5" max="40" step="1" value="20">🐇</div>
      <p class="muted">O Tico acelera e freia devagarinho, mesmo se você mexer a bolinha de uma vez.</p>
    </div>
    <button class="big stop" style="width:100%" onclick="stopRobot()">✋ PARAR</button>
  </section>

  <!-- ===================== PROGRAMAR ===================== -->
  <section id="view-prog" class="view">
    <div class="bot">
      <svg width="64" height="64" viewBox="0 0 64 64" aria-hidden="true">
        <rect x="10" y="16" width="44" height="34" rx="10" fill="#0085ff"/>
        <circle cx="24" cy="33" r="7" fill="#fff"/><circle cx="40" cy="33" r="7" fill="#fff"/>
        <circle cx="25.5" cy="33" r="3.5" fill="#14284b"/><circle cx="41.5" cy="33" r="3.5" fill="#14284b"/>
        <rect x="30" y="5" width="4" height="11" fill="#0085ff"/><circle cx="32" cy="5" r="4" fill="#ffc93c"/>
      </svg>
      <div class="bubble" id="say">Oi! Eu sou o Tico. Monte a minha programação com os blocos!</div>
    </div>

    <div class="card">
      <h2>🧩 Programação</h2>
      <div class="blk hat">🚩 Quando apertar "Vai, Tico!"</div>
      <ul class="prog" id="prog"></ul>
      <button class="addblk" onclick="addBlock()">➕ Adicionar bloco</button>
      <div class="blk end">🏁 Fim</div>
      <div id="ideasBox">
        <p class="muted" style="text-align:center">Sem ideias? Experimente uma destas programações:</p>
        <div class="ideas" id="ideas"></div>
      </div>
    </div>

    <div class="card stats">
      <details class="reveal" id="stats">
        <summary>📊 Estatísticas</summary>
        <div class="body">
          <p class="muted">Tente responder antes de olhar: quanto o Tico anda? Onde ele para? Desenhe num papel quadriculado!</p>
          <h3>🗺️ Mapa do caminho</h3>
          <canvas id="map"></canvas>
          <p class="muted" id="mapNote">Cada quadradinho tem 10 cm × 10 cm.</p>
          <h3>🔢 Resumo</h3>
          <div class="summary">
            <div>Distância andada<b id="sumDist">0</b><span id="sumDistAlt"></span></div>
            <div>Giro total<b id="sumAng">0°</b><span id="sumAngAlt"></span></div>
            <div class="full">Do começo ao fim, em linha reta<b id="sumLine">0 cm</b><span id="sumLineEq"></span></div>
          </div>
          <h3>📏 Cada bloco em outras unidades</h3>
          <div id="convList"></div>
        </div>
      </details>
    </div>

    <div class="actions">
      <button id="runBtn" class="big go grow" onclick="runProgram()">▶ Vai, Tico!</button>
      <button class="big stop" onclick="stopRobot()" aria-label="parar">✋</button>
      <button class="big soft" onclick="clearProgram()" aria-label="apagar programação">🗑️</button>
    </div>
  </section>
</main>
<div id="toast"></div>

<script>
// ------------------------------------------------------------------ util
const $ = s => document.querySelector(s);
const $$ = s => document.querySelectorAll(s);
const fmt = (n, d = 2) => Number(n).toLocaleString('pt-BR', { maximumFractionDigits: d });
let toastTimer;
function toast(msg) {
  const t = $('#toast'); t.textContent = msg; t.classList.add('show');
  clearTimeout(toastTimer); toastTimer = setTimeout(() => t.classList.remove('show'), 2600);
}
function say(msg, mood) {
  const b = $('#say'); b.textContent = msg;
  b.classList.toggle('bad', mood === 'bad'); b.classList.toggle('good', mood === 'good');
}
async function api(path, opts = {}) {
  const ctrl = new AbortController();
  const timer = setTimeout(() => ctrl.abort(), opts.timeout || 1500);
  try { return await fetch(path, { ...opts, signal: ctrl.signal }); }
  finally { clearTimeout(timer); }
}
function confetti() {
  const icons = ['🎉', '⭐', '🎊', '✨', '🤖'];
  for (let i = 0; i < 24; i++) {
    const c = document.createElement('div');
    c.className = 'confetti'; c.textContent = icons[i % icons.length];
    c.style.left = Math.random() * 100 + 'vw'; c.style.animationDelay = Math.random() * .6 + 's';
    document.body.appendChild(c); setTimeout(() => c.remove(), 3000);
  }
}

// ------------------------------------------------------------------ abas
let view = 'joy';
$$('nav button').forEach(b => b.onclick = () => {
  view = b.dataset.view;
  $$('nav button').forEach(x => x.classList.toggle('active', x === b));
  $$('.view').forEach(v => v.classList.toggle('active', v.id === 'view-' + view));
  if (view !== 'joy') releaseJoy();
  drawStats();
});

// ------------------------------------------------------------------ estado do robô
let status = null, lastOk = 0, wasRunning = false;
const track = () => (status && status.track) || 115;   // distância entre as rodas (mm)
const wheel = () => (status && status.wheel) || 65;    // diâmetro da roda (mm)
async function poll() {
  try {
    const r = await api('/api/status');
    status = await r.json(); lastOk = Date.now();
    onStatus();
  } catch (e) { /* sem conexão */ }
  const on = Date.now() - lastOk < 2500;
  $('#conn').classList.toggle('on', on);
  $('#conn span').textContent = on ? 'ON' : 'OFF';
  setTimeout(poll, status && status.itin.running ? 300 : 500);
}
let speedSynced = false;
function onStatus() {
  if (!speedSynced) {   // o controle de velocidade começa na velocidade máxima do robô
    speedSynced = true;
    spd.value = Math.min(40, Math.max(5, Math.round(status.vmax / 10)));
    $('#spdTxt').textContent = spd.value;
  }
  $('#vl').textContent = fmt(Math.abs(status.left.vel) / 10, 1);
  $('#vr').textContent = fmt(Math.abs(status.right.vel) / 10, 1);
  const rs = runState();
  if (rs && rs.running) {
    const i = rs.current >= 0 ? rs.current : rs.done;
    if (i < blocks.length) say(`Bloco ${i + 1}: ${blockText(blocks[i])}...`);
  }
  if (wasRunning && !status.itin.running && runInfo && runInfo.sig === sigOf()) {
    if (status.itin.done >= blocks.length) { say('Cheguei! 🎉 Seu desenho ficou igual ao mapa das estatísticas?', 'good'); confetti(); }
    else say('Parei. Quer tentar de novo?');
  }
  wasRunning = status.itin.running;
  markRun();
  drawStats();
  $('#runBtn').disabled = status.itin.running;
  $$('#prog select, #prog input, #prog .tools button').forEach(el => el.disabled = status.itin.running);
}
async function stopRobot() {
  releaseJoy();
  try { await api('/api/stop', { method: 'POST' }); toast('✋ Parei!'); } catch (e) { toast('Não consegui falar com o Tico 😕'); }
}

// ------------------------------------------------------------------ joystick
const pad = $('#pad'), knob = $('#knob');
const joy = { x: 0, y: 0, active: false, zeros: 0, busy: false };
function moveKnob(e) {
  const r = pad.getBoundingClientRect();
  let dx = e.clientX - (r.left + r.width / 2), dy = e.clientY - (r.top + r.height / 2);
  const max = r.width / 2 - knob.offsetWidth / 2;
  const d = Math.hypot(dx, dy);
  if (d > max) { dx *= max / d; dy *= max / d; }
  knob.style.transform = `translate(${dx}px, ${dy}px)`;
  joy.x = dx / max; joy.y = -dy / max;
}
function releaseJoy() {
  if (!joy.active && joy.x === 0 && joy.y === 0) return;
  joy.active = false; joy.x = 0; joy.y = 0; joy.zeros = 3;
  knob.style.transition = 'transform .15s'; knob.style.transform = 'translate(0,0)';
  setTimeout(() => knob.style.transition = '', 160);
}
pad.addEventListener('pointerdown', e => { pad.setPointerCapture(e.pointerId); joy.active = true; moveKnob(e); });
pad.addEventListener('pointermove', e => { if (joy.active) moveKnob(e); });
['pointerup', 'pointercancel', 'lostpointercapture'].forEach(ev => pad.addEventListener(ev, releaseJoy));
const spd = $('#spd');
spd.oninput = () => $('#spdTxt').textContent = spd.value;
setInterval(async () => {
  if (joy.busy || !(joy.active || joy.zeros > 0)) return;
  if (!joy.active) joy.zeros--;
  joy.busy = true;
  try {
    const r = await api(`/api/joy?x=${joy.x.toFixed(2)}&y=${joy.y.toFixed(2)}&v=${spd.value * 10}`, { timeout: 800 });
    if (r.status === 409) toast('O Tico está ocupado rodando uma programação.');
  } catch (e) { /* tenta de novo no próximo ciclo */ }
  joy.busy = false;
}, 100);

// ------------------------------------------------------------------ unidades
// Distâncias (em mm). "rot" = rotações da roda: uma rotação anda π × diâmetro.
const DIST = {
  mm: { name: 'mm', long: 'milímetros', mm: () => 1 },
  cm: { name: 'cm', long: 'centímetros', mm: () => 10 },
  m: { name: 'm', long: 'metros', mm: () => 1000 },
  in: { name: 'pol', long: 'polegadas', mm: () => 25.4 },
  yd: { name: 'jd', long: 'jardas', mm: () => 914.4 },
  rot: { name: 'rot.', long: 'rotações da roda', mm: () => Math.PI * wheel() },
};
// No giro: graus, voltas do robô, ou a distância que cada roda anda.
const TURN = {
  deg: { name: '°', long: 'graus' },
  rev: { name: 'voltas', long: 'voltas do robô' },
};
const TYPES = {
  f: { label: '⬆️ Andar pra frente' }, b: { label: '⬇️ Andar pra trás' },
  l: { label: '↩️ Virar à esquerda' }, r: { label: '↪️ Virar à direita' },
};
const MIN_MM = 5, MAX_MM = 5000, MIN_DEG = 5, MAX_DEG = 3600, MAX_BLOCKS = 40;
const isTurn = b => b.type === 'l' || b.type === 'r';
const blockMm = b => b.value * DIST[b.unit].mm();                 // blocos de andar
function blockDeg(b) {                                            // blocos de virar
  if (b.unit === 'deg') return b.value;
  if (b.unit === 'rev') return b.value * 360;
  return b.value * DIST[b.unit].mm() / (Math.PI * track()) * 360; // arco de cada roda
}
function unitOk(type, unit) {
  if (!type || !unit) return false;
  return !!DIST[unit] || ((type === 'l' || type === 'r') && !!TURN[unit]);
}
function unitLabel(u, v) {
  if (u === 'deg') return '°';
  if (u === 'rev') return Math.abs(v) === 1 ? 'volta' : 'voltas';
  if (u === 'rot') return Math.abs(v) === 1 ? 'rotação da roda' : 'rotações da roda';
  return DIST[u].name;
}
function blockText(b) {
  const q = b.unit === 'deg' ? `${fmt(b.value)}°` : `${fmt(b.value)} ${unitLabel(b.unit, b.value)}`;
  if (isTurn(b)) {
    const side = b.type === 'r' ? 'à direita' : 'à esquerda';
    return DIST[b.unit] ? `virar ${side} (cada roda anda ${q})` : `virar ${q} ${side}`;
  }
  return `andar ${q} pra ${b.type === 'f' ? 'frente' : 'trás'}`;
}

// ------------------------------------------------------------------ programação
let blocks = [];
try { blocks = JSON.parse(localStorage.mbSteps || '[]'); } catch (e) { blocks = []; }
blocks = blocks.map(b => ({ type: b.type || '', value: b.value === undefined ? '' : b.value, unit: b.unit || '' }));
// Mudou a programação: guarda e esconde as estatísticas (a criança calcula de novo).
function changed() {
  localStorage.mbSteps = JSON.stringify(blocks);
  $('#stats').open = false;
  $('#ideasBox').style.display = blocks.length ? 'none' : '';
}

function unitOptions(type, unit) {
  const opt = (k, label) => `<option value="${k}" ${k === unit ? 'selected' : ''}>${label}</option>`;
  let html = `<option value="" ${unit ? '' : 'selected'}>unidade...</option>`;
  if (!type) return html;
  const dist = Object.entries(DIST).map(([k, x]) => opt(k, x.long)).join('');
  if (isTurn({ type })) {
    html += Object.entries(TURN).map(([k, x]) => opt(k, x.long)).join('');
    html += `<optgroup label="quanto cada roda anda">${dist}</optgroup>`;
  } else html += dist;
  return html;
}
function renderProgram() {
  $('#prog').innerHTML = blocks.map((b, i) => `
    <li class="blk ${b.type ? 't-' + b.type : ''}" data-i="${i}">
      <div class="grid">
        <span class="num">${i + 1}</span>
        <select class="type" aria-label="o que fazer">
          <option value="" ${b.type ? '' : 'selected'}>o que eu faço?</option>
          ${Object.entries(TYPES).map(([k, t]) => `<option value="${k}" ${k === b.type ? 'selected' : ''}>${t.label}</option>`).join('')}
        </select>
        <div class="tools">
          <button data-act="up" aria-label="subir">↑</button><button data-act="down" aria-label="descer">↓</button><button
            data-act="del" aria-label="remover">✕</button>
        </div>
        <div class="body">
          <input class="qty" type="number" inputmode="decimal" min="0" step="any" placeholder="quanto?" value="${b.value}">
          <select class="unit" aria-label="unidade" ${b.type ? '' : 'disabled'}>${unitOptions(b.type, b.unit)}</select>
        </div>
      </div>
      <div class="msg"></div>
    </li>`).join('');
  changed();
  markRun(true);
}
// Edição direto nos blocos
$('#prog').addEventListener('change', e => {
  const li = e.target.closest('.blk'); if (!li) return;
  const b = blocks[+li.dataset.i];
  if (e.target.classList.contains('type')) {
    b.type = e.target.value;
    if (!unitOk(b.type, b.unit)) b.unit = '';
    li.className = 'blk ' + (b.type ? 't-' + b.type : '');
    const us = li.querySelector('.unit');
    us.innerHTML = unitOptions(b.type, b.unit); us.disabled = !b.type;
  } else if (e.target.classList.contains('unit')) b.unit = e.target.value;
  clearError(li); changed();
});
$('#prog').addEventListener('input', e => {
  if (!e.target.classList.contains('qty')) return;
  const li = e.target.closest('.blk');
  blocks[+li.dataset.i].value = e.target.value === '' ? '' : parseFloat(e.target.value);
  clearError(li); changed();
});
$('#prog').addEventListener('click', e => {
  const act = e.target.dataset && e.target.dataset.act; if (!act) return;
  const i = +e.target.closest('.blk').dataset.i;
  if (act === 'del') blocks.splice(i, 1);
  else {
    const j = act === 'up' ? i - 1 : i + 1;
    if (j < 0 || j >= blocks.length) return;
    [blocks[i], blocks[j]] = [blocks[j], blocks[i]];
  }
  renderProgram();
});
function clearError(li) { li.classList.remove('err'); if (!li.classList.contains('done')) li.querySelector('.msg').textContent = ''; }
function addBlock() {
  if (status && status.itin.running) return toast('Espere eu terminar ou me pare ✋');
  if (blocks.length >= MAX_BLOCKS) return toast(`A programação já tem ${MAX_BLOCKS} blocos, é o máximo!`);
  blocks.push({ type: '', value: '', unit: '' });
  renderProgram();
  const last = $('#prog').lastElementChild; last.scrollIntoView({ behavior: 'smooth', block: 'center' });
  say('Bloco novo! Escolha o que eu faço, quanto e a unidade.');
}
function clearProgram() {
  if (status && status.itin.running) return toast('Me pare antes de apagar ✋');
  if (blocks.length && !confirm('Apagar toda a programação?')) return;
  blocks = []; runInfo = null; renderProgram(); say('Programação apagada. Vamos montar outra?');
}

// ------------------------------------------------------------------ compilação
// Confere cada bloco. Se algum tiver problema, a compilação falha.
function blockError(b) {
  if (!b.type) return 'Escolha o que eu faço.';
  if (b.value === '' || isNaN(b.value)) return 'Escreva quanto.';
  if (!(b.value > 0)) return 'A quantidade precisa ser maior que zero.';
  if (!unitOk(b.type, b.unit)) return 'Escolha a unidade.';
  if (isTurn(b)) {
    const d = blockDeg(b);
    if (d < MIN_DEG) return 'Esse giro é pequenininho demais!';
    if (d > MAX_DEG) return 'Esse giro é grande demais (máximo 10 voltas).';
  } else {
    const mm = blockMm(b);
    if (mm < MIN_MM) return 'Essa distância é pequenininha demais!';
    if (mm > MAX_MM) return 'Essa distância é grande demais (máximo 5 metros).';
  }
  return '';
}
function compile() {
  const errors = blocks.map(blockError);
  $$('#prog .blk').forEach((li, i) => {
    li.classList.toggle('err', !!errors[i]);
    li.classList.remove('done', 'current');
    li.querySelector('.msg').textContent = errors[i] ? '⚠️ ' + errors[i] : '';
  });
  const bad = errors.filter(e => e).length;
  return { ok: blocks.length > 0 && bad === 0, bad };
}
async function runProgram() {
  if (!blocks.length) { say('A programação está vazia. Adicione um bloco!', 'bad'); return; }
  const c = compile();
  if (!c.ok) {
    say(`❌ A compilação falhou! ${c.bad === 1 ? '1 bloco tem' : c.bad + ' blocos têm'} problema. Confira os blocos marcados.`, 'bad');
    toast('❌ A compilação falhou');
    const first = $('#prog .blk.err'); if (first) first.scrollIntoView({ behavior: 'smooth', block: 'center' });
    return;
  }
  const body = blocks.map(b => isTurn(b)
    ? `g ${((b.type === 'r' ? 1 : -1) * blockDeg(b)).toFixed(1)}`
    : `f ${((b.type === 'f' ? 1 : -1) * blockMm(b)).toFixed(1)}`).join('\n');
  try {
    const r = await api('/api/itinerary', { method: 'POST', body, headers: { 'Content-Type': 'text/plain' } });
    if (!r.ok) return say('O Tico não entendeu essa programação 😕', 'bad');
    runInfo = { sig: sigOf() }; wasRunning = true;
    say('✅ Compilação OK! Lá vou eu! 🚀', 'good');
  } catch (e) { toast('Não consegui falar com o Tico 😕'); }
}

// Progresso da execução (vem do robô): só vale se a programação não mudou.
let runInfo = null;
const sigOf = () => JSON.stringify(blocks);
function runState() {
  if (!runInfo || runInfo.sig !== sigOf() || !status) return null;
  const it = status.itin;
  return { results: it.results, current: it.current, done: it.done, running: it.running };
}
let lastMarks = '';
function markRun(force) {
  const rs = runState();
  const key = JSON.stringify(rs);
  if (!force && key === lastMarks) return;
  lastMarks = key;
  if (!rs) return;
  $$('#prog .blk').forEach((li, i) => {
    const b = blocks[i];
    li.classList.toggle('current', i === rs.current);
    const done = i < rs.done && i !== rs.current;
    li.classList.toggle('done', done);
    const m = rs.results[i];
    if (done && m !== undefined) {
      li.querySelector('.msg').textContent = isTurn(b)
        ? `✔ O Tico mediu ${fmt(Math.abs(m), 0)}°`
        : `✔ O Tico mediu ${fmt(Math.abs(m) / DIST[b.unit].mm(), 2)} ${unitLabel(b.unit, 2)}`;
    }
  });
}

const IDEAS = {
  '🟦 Quadrado': () => Array(4).fill(0).flatMap(() => [{ type: 'f', value: 30, unit: 'cm' }, { type: 'r', value: 90, unit: 'deg' }]),
  '🔺 Triângulo': () => Array(3).fill(0).flatMap(() => [{ type: 'f', value: 30, unit: 'cm' }, { type: 'r', value: 120, unit: 'deg' }]),
  '⭐ Estrela': () => Array(5).fill(0).flatMap(() => [{ type: 'f', value: 0.3, unit: 'm' }, { type: 'r', value: 144, unit: 'deg' }]),
  '↔️ Vai e volta': () => [{ type: 'f', value: 1, unit: 'yd' }, { type: 'r', value: 0.5, unit: 'rev' }, { type: 'f', value: 36, unit: 'in' }, { type: 'r', value: 0.5, unit: 'rev' }],
  '🛞 Rodas': () => [{ type: 'f', value: 2, unit: 'rot' }, { type: 'l', value: 9, unit: 'cm' }, { type: 'f', value: 2, unit: 'rot' }],
};
$('#ideas').innerHTML = Object.keys(IDEAS).map(k => `<button>${k}</button>`).join('');
$$('#ideas button').forEach(b => b.onclick = () => {
  blocks = IDEAS[b.textContent](); renderProgram();
  say('Que forma essa programação desenha? Tente adivinhar antes de abrir as estatísticas!');
});

// ------------------------------------------------------------------ estatísticas (escondidas)
const gcd = (a, b) => b ? gcd(b, a % b) : a;
function turnFraction(deg) {
  if (!Number.isInteger(deg)) return fmt(deg / 360, 3) + ' de volta';
  const g = gcd(deg, 360), n = deg / g, d = 360 / g;
  if (d === 1) return n === 1 ? '1 volta inteira' : `${n} voltas inteiras`;
  return `${n}/${d} de volta`;
}
const validBlocks = () => blocks.filter(b => !blockError(b));
// Direção 0 = para cima; virar à direita = sentido horário.
function pathPoints() {
  let x = 0, y = 0, h = 0;
  const pts = [{ x, y, h, idx: -1 }];
  blocks.forEach((b, i) => {
    if (blockError(b)) return;
    if (isTurn(b)) h += (b.type === 'r' ? 1 : -1) * blockDeg(b);
    else {
      const d = (b.type === 'f' ? 1 : -1) * blockMm(b) / 10;   // cm
      x += d * Math.sin(h * Math.PI / 180); y += d * Math.cos(h * Math.PI / 180);
    }
    pts.push({ x, y, h, idx: i });
  });
  return pts;
}
$('#stats').addEventListener('toggle', () => { if ($('#stats').open) drawStats(); });
function drawStats() {
  if (view !== 'prog' || !$('#stats').open) return;
  drawMap();
  const vb = validBlocks();
  const total = vb.filter(b => !isTurn(b)).reduce((a, b) => a + blockMm(b), 0);
  $('#sumDist').textContent = `${fmt(total / 10)} cm`;
  $('#sumDistAlt').textContent = ['mm', 'm', 'in', 'yd', 'rot'].map(k => `${fmt(total / DIST[k].mm(), k === 'mm' ? 0 : 2)} ${DIST[k].name}`).join(' · ');
  const net = vb.filter(isTurn).reduce((a, b) => a + (b.type === 'r' ? 1 : -1) * blockDeg(b), 0);
  const netR = Math.round(net * 10) / 10;
  $('#sumAng').textContent = netR === 0 ? '0°' : `${fmt(Math.abs(netR), 1)}° ${netR > 0 ? 'à direita' : 'à esquerda'}`;
  $('#sumAngAlt').textContent = netR === 0 ? 'termina olhando para o mesmo lado' : turnFraction(Math.abs(netR));
  const pts = pathPoints(), end = pts[pts.length - 1], line = Math.hypot(end.x, end.y);
  $('#sumLine').textContent = line < 0.5 ? '0 cm: voltou para o começo! 🎯' : `${fmt(line, 1)} cm`;
  $('#sumLineEq').textContent = line < 0.5 ? '' :
    `√(${fmt(Math.abs(end.x), 1)}² + ${fmt(Math.abs(end.y), 1)}²) = ${fmt(line, 1)} cm (teorema de Pitágoras)`;

  // Cada bloco em outras unidades
  const rows = blocks.map((b, i) => {
    if (blockError(b)) return `<div class="conv"><b>Bloco ${i + 1}</b><span class="muted">Complete este bloco para ver as contas.</span></div>`;
    let eq;
    if (!isTurn(b)) {
      const mm = blockMm(b);
      const lines = Object.entries(DIST).filter(([k]) => k !== b.unit)
        .map(([k, x]) => `${fmt(mm / x.mm(), 3)} ${x.name}`);
      eq = `${fmt(b.value)} ${DIST[b.unit].name} = ${lines.join(' = ')}`;
      if (b.unit === 'rot') eq += `<br>1 rotação = π × ${fmt(wheel(), 1)} mm ≈ ${fmt(Math.PI * wheel(), 1)} mm`;
    } else {
      const deg = blockDeg(b), circ = Math.PI * track();   // mm
      eq = `${fmt(deg, 1)}° = ${turnFraction(Math.round(deg * 10) / 10)}<br>` +
           `cada roda anda ${fmt(deg / 360 * circ / 10, 1)} cm<br>` +
           `(uma volta do robô = π × ${fmt(track() / 10, 1)} cm ≈ ${fmt(circ / 10, 1)} cm de cada roda)`;
    }
    return `<div class="conv"><b>Bloco ${i + 1}: ${blockText(b)}</b><div class="eq">${eq}</div></div>`;
  });
  $('#convList').innerHTML = rows.join('') || '<p class="muted">A programação está vazia.</p>';
}
function drawMap() {
  const cv = $('#map'), dpr = window.devicePixelRatio || 1;
  const W = cv.clientWidth, H = cv.clientHeight;
  cv.width = W * dpr; cv.height = H * dpr;
  const g = cv.getContext('2d'); g.scale(dpr, dpr); g.clearRect(0, 0, W, H);
  const pts = pathPoints();
  let minX = 0, maxX = 0, minY = 0, maxY = 0;
  pts.forEach(p => { minX = Math.min(minX, p.x); maxX = Math.max(maxX, p.x); minY = Math.min(minY, p.y); maxY = Math.max(maxY, p.y); });
  // Escala para o caminho caber no quadro (no mínimo 40 cm de cada lado).
  const pad = 30;
  const sc = Math.min((W - 2 * pad) / Math.max(maxX - minX, 40), (H - 2 * pad) / Math.max(maxY - minY, 40));
  const cx = (minX + maxX) / 2, cy = (minY + maxY) / 2;
  const X = x => W / 2 + (x - cx) * sc, Y = y => H / 2 - (y - cy) * sc;

  const cell = sc * 10 < 8 ? 50 : 10;
  $('#mapNote').textContent = `Cada quadradinho tem ${cell} cm × ${cell} cm.`;
  g.strokeStyle = '#e3eefa'; g.lineWidth = 1;
  for (let gx = Math.floor((cx - W / 2 / sc) / cell) * cell; X(gx) < W; gx += cell) { g.beginPath(); g.moveTo(X(gx), 0); g.lineTo(X(gx), H); g.stroke(); }
  for (let gy = Math.floor((cy - H / 2 / sc) / cell) * cell; Y(gy) > 0; gy += cell) { g.beginPath(); g.moveTo(0, Y(gy)); g.lineTo(W, Y(gy)); g.stroke(); }

  const rs = runState();
  for (let i = 1; i < pts.length; i++) {
    const a = pts[i - 1], b = pts[i];
    if (a.x === b.x && a.y === b.y) continue;
    let color = '#0085ff', dash = [];
    if (rs) {
      if (b.idx === rs.current) color = '#ffc93c';
      else if (b.idx < rs.done) color = '#2ec4a0';
      else { color = '#b9d3ee'; dash = [6, 6]; }
    }
    g.strokeStyle = color; g.lineWidth = 5; g.lineCap = 'round'; g.setLineDash(dash);
    g.beginPath(); g.moveTo(X(a.x), Y(a.y)); g.lineTo(X(b.x), Y(b.y)); g.stroke();
  }
  g.setLineDash([]);
  g.fillStyle = '#2ec4a0'; g.beginPath(); g.arc(X(0), Y(0), 8, 0, 2 * Math.PI); g.fill();
  g.fillStyle = '#14284b'; g.font = 'bold 13px system-ui';
  const lw = g.measureText('começo').width;
  g.fillText('começo', X(0) + 11 + lw > W ? X(0) - 11 - lw : X(0) + 11, Y(0) + 4);
  let rp = pts[pts.length - 1];
  if (rs && rs.running) rp = pts.filter(p => p.idx < rs.done).pop() || pts[0];
  g.save(); g.translate(X(rp.x), Y(rp.y)); g.rotate(rp.h * Math.PI / 180);
  g.fillStyle = '#0085ff'; g.beginPath(); g.moveTo(0, -14); g.lineTo(10, 10); g.lineTo(0, 4); g.lineTo(-10, 10); g.closePath(); g.fill();
  g.restore();
}
window.addEventListener('resize', drawStats);

// ------------------------------------------------------------------ início
renderProgram();
poll();
</script>
</body>
</html>
)TICO_HTML";
