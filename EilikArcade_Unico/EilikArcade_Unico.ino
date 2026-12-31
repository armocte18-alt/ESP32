/*
  EILIK ARCADE RGB  -  ESP32 clásico (NodeMCU-32S / DevKit V1)
  Versión en un solo archivo: la página web va incluida aquí mismo.
  Núcleo "esp32 by Espressif" 2.x o 3.x. No hay que instalar librerías.

  iPad: conéctate al Wi-Fi de abajo y abre  http://192.168.4.1

  Tareas: el servidor web corre en su propia tarea y sólo deja órdenes en una cola.
  loop() es el único que toca LED, buzzer y botón, y nunca se bloquea.
*/
#include <WiFi.h>
#include <DNSServer.h>
#include <esp_http_server.h>

// ================= PÁGINA WEB =================
const char PAGINA_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Eilik Arcade RGB</title>
<meta name="claude:search" content="Consola arcade táctil con un asistente robot animado que habla con voz de mayordomo, tiene casi cincuenta expresiones, pregunta a qué quieres jugar y entiende órdenes escritas. Cuatro minijuegos con tres dificultades: seguir una pista con el dedo, repetir secuencias de colores (Simón dice), reflejos contra reloj y ping-pong contra el robot. Funciona conectada a un ESP32 con LED RGB, zumbador y botón, o sola en modo demo con LED y botón simulados.">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black">
<link rel="icon" href="data:,">
<style>
:root{color-scheme:dark;--cian:#38e8ff;--panel:#0b1120;--linea:#26364f;--tinta:#f1f5f9;--suave:#a3b3c9;--visor:#02040a}
*{box-sizing:border-box;min-width:0;-webkit-tap-highlight-color:transparent}
body{margin:0;min-height:100vh;min-height:100dvh;padding:12px;display:grid;place-items:center;background:#03060d;color:var(--tinta);
  font:16px/1.45 system-ui,-apple-system,'Segoe UI',sans-serif;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;overscroll-behavior:none}
button{font:inherit;color:inherit;cursor:pointer;touch-action:manipulation}
button:focus-visible{outline:3px solid #fff;outline-offset:3px}
.consola{width:100%;max-width:800px;padding:16px;background:var(--panel);border:3px solid var(--linea);border-radius:32px;text-align:center}
.visor{display:grid;grid-template-columns:1fr minmax(0,330px) 1fr;align-items:center;gap:8px;padding:8px 18px;background:var(--visor);border-radius:22px}
.visor>:first-child{justify-self:start}
.lado{justify-self:end;display:grid;gap:10px;justify-items:end}
#cara{width:100%;display:block;touch-action:manipulation;cursor:pointer}
.vidas{display:flex;gap:9px}
.vidas i{width:24px;height:24px;border-radius:50%;background:#22c55e;box-shadow:0 0 12px #22c55e;transition:.2s}
.vidas i.perdida{background:#3b1219;box-shadow:inset 0 0 0 2px #ef4444}
#estado{font-size:13px;color:var(--suave);white-space:nowrap}
#estado::before{content:'';display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;background:var(--punto,#f59e0b)}
.btn{min-height:44px;padding:9px 18px;border-radius:12px;border:1px solid #3a4d6b;background:#1a2740;font-weight:700}
.btn.fuerte{background:var(--cian);border-color:var(--cian);color:#02131a}
.vista{display:none;padding-top:14px}.vista.activa{display:block}
h1{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
.mandos{display:grid;gap:8px}
#jarvis{padding-top:14px}#jarvis[hidden]{display:none}
#jarvis:not([hidden])~main [data-reiniciar]{display:none}
#dice{margin:0 auto 12px;max-width:34em;min-height:1.3em;font-size:22px;line-height:1.3;font-weight:700;text-wrap:balance}
#opciones{display:flex;flex-wrap:wrap;justify-content:center;gap:10px}
#opciones .btn:first-child{background:var(--cian);border-color:var(--cian);color:#02131a}
#opciones .btn:first-child::before{content:'';display:inline-block;width:11px;height:11px;margin-right:8px;border-radius:50%;background:#dc2626;box-shadow:0 0 0 2px #7f1d1d}
#hablar{display:flex;gap:10px;max-width:560px;margin:0 auto 14px}
#orden{flex:1;min-height:44px;padding:9px 14px;font:inherit;color:inherit;background:var(--visor);border:2px solid var(--linea);border-radius:12px;-webkit-user-select:text;user-select:text}
#orden:focus{outline:0;border-color:var(--cian)}
.barra{height:8px;max-width:600px;margin:0 auto 12px;border-radius:4px;background:#17233a;overflow:hidden}
.barra i{display:block;height:100%;background:var(--cian);transform-origin:left;transform:scaleX(0)}
.barra.poco i{background:#ef4444}
.menu{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px}
.menu button{display:grid;align-content:start;justify-items:center;padding:20px 12px;background:#0f1a2e;border:2px solid var(--linea);border-radius:20px;transition:transform .1s}
.menu button:active{transform:scale(.96);border-color:var(--cian)}
.menu svg{width:52px;height:52px;fill:none;stroke:var(--cian);stroke-width:4;stroke-linecap:round;stroke-linejoin:round}
.menu b{display:block;margin:8px 0 4px;font-size:19px}
.menu span{font-size:15px;color:var(--suave)}
.menu em{display:block;margin-top:6px;font-style:normal;font-size:14px;color:#fbbf24}
.menu button.elegido{border-color:var(--cian)}
.titulo{display:flex;flex-wrap:wrap;align-items:center;justify-content:center;gap:10px;margin:14px 0 10px}h2{margin:0;font-size:18px}
.emociones{display:grid;grid-template-columns:repeat(8,minmax(0,1fr));gap:8px}
.emociones button{padding:0 0 7px;background:#0f1a2e;border:2px solid var(--linea);border-radius:14px;overflow:hidden;font-size:13px;font-weight:600}
.emociones button[aria-pressed=true]{border-color:var(--cian)}
.emociones svg{display:block;width:100%;margin-bottom:6px;padding:6px 3px;background:var(--visor)}
canvas{display:block;width:100%;max-width:min(680px,calc((100dvh - 350px)*2.133));min-width:260px;aspect-ratio:640/300;margin:0 auto;background:var(--visor);border-radius:18px;touch-action:none}
.msg{margin:12px 0 10px;min-height:1.5em;font-size:18px;font-weight:700}
.simon{display:grid;grid-template-columns:1fr 1fr;gap:14px;max-width:520px;margin:0 auto}
.pad{height:clamp(84px,16dvh,130px);border:0;border-radius:20px;background:var(--c);opacity:.42;font-size:30px;color:#02040a;touch-action:none}
.pad.activo{opacity:1;box-shadow:0 0 34px var(--c);transform:scale(1.03)}
.reflejos{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;max-width:600px;margin:0 auto}
.celda{height:clamp(62px,11.5dvh,100px);background:#0f1a2e;border:2px solid var(--linea);border-radius:16px;font-size:36px;line-height:1;touch-action:none}
.celda.objetivo{background:#0369a1;border-color:#7dd3fc;box-shadow:0 0 20px #38bdf8}
.celda.estrella{background:#a16207;border-color:#fde047;box-shadow:0 0 20px #facc15}
.celda.reloj{background:#166534;border-color:#86efac;box-shadow:0 0 20px #4ade80}
.celda.bomba{background:#991b1b;border-color:#fca5a5;box-shadow:0 0 20px #ef4444}
.demo{display:none;align-items:center;justify-content:center;flex-wrap:wrap;gap:16px;margin-top:14px;padding-top:14px;border-top:1px solid var(--linea);font-size:14px;color:var(--suave)}
.es-demo .demo{display:flex}
#led{width:34px;height:34px;border-radius:50% 50% 8px 8px;border:1px solid #ffffff55}
#boton{width:62px;height:62px;border-radius:50%;border:5px solid #7f1d1d;background:#ef4444}
#boton:active{transform:translateY(3px);background:#b91c1c}
@media(max-width:620px){
  .consola{padding:12px;border-radius:24px}
  .visor{grid-template-columns:1fr auto;padding:10px 12px}
  #cara{grid-column:1/-1;grid-row:1;max-width:250px;margin:auto}
  .menu{grid-template-columns:1fr;gap:10px}
  .menu button{padding:12px 14px;display:grid;grid-template-columns:52px 1fr;column-gap:14px;justify-items:start;text-align:left}
  .emociones{grid-template-columns:repeat(4,minmax(0,1fr));gap:6px}
  .emociones button{font-size:min(13px,3.1vw);letter-spacing:-.02em}
  .menu svg{grid-row:span 3}.menu b{margin:0}.menu em{grid-column:2}.mandos{grid-auto-flow:column}#dice{font-size:19px}
  canvas{max-width:none}
}
</style>
</head>
<body>
<div class="consola">
  <div class="visor">
    <div class="mandos"><button class="btn" id="btnMenu">Menú</button><button class="btn" id="btnVoz" aria-pressed="true">Voz: sí</button></div>
    <svg id="cara" viewBox="-20 -8 360 160" role="img" aria-label="Carita del robot"></svg>
    <div class="lado"><div class="vidas" id="vidas" role="img"><i></i><i></i><i></i></div><div id="estado">Conectando…</div></div>
  </div>

  <section id="jarvis" aria-label="Asistente"><p id="dice" aria-live="polite"></p><div id="opciones"></div></section>

  <main>
  <section id="vMENU" class="vista activa">
    <h1>Eilik Arcade RGB</h1>
    <form id="hablar"><input id="orden" autocomplete="off" autocapitalize="off" enterkeyhint="send" maxlength="80" aria-label="Háblale al robot" placeholder="Escribe o dicta: «Simón difícil»"><button class="btn">Enviar</button></form>
    <div class="menu">
      <button data-juego="LABERINTO"><svg viewBox="0 0 48 48"><path d="M5 30C14 4 24 46 32 24S42 18 43 18"/><circle cx="5" cy="30" r="2"/></svg><b>Pulso táctil</b><span>Sigue la pista, junta estrellas y esquiva.</span><em></em></button>
      <button data-juego="SIMON"><svg viewBox="0 0 48 48"><rect x="5" y="5" width="16" height="16" rx="4"/><rect x="27" y="5" width="16" height="16" rx="4"/><rect x="5" y="27" width="16" height="16" rx="4"/><rect x="27" y="27" width="16" height="16" rx="4"/></svg><b>Simón dice</b><span>Memoriza los colores. El LED te ayuda.</span><em></em></button>
      <button data-juego="REFLEJOS"><svg viewBox="0 0 48 48"><path d="M27 4 10 27h13l-3 17 18-24H25z"/></svg><b>Reflejos 30 s</b><span>Caza rayos, haz combos y evita bombas.</span><em></em></button>
      <button data-juego="PONG"><svg viewBox="0 0 48 48"><path d="M7 12v16M41 20v16"/><circle cx="25" cy="22" r="4"/><path d="M12 33l6-5" stroke-dasharray="1 7"/></svg><b>Ping-pong</b><span>Gáname un partido. El botón da un golpe turbo.</span><em></em></button>
    </div>
    <div class="titulo"><h2>Mis emociones</h2><button class="btn" id="btnTodas"></button><button class="btn" id="btnOtraVoz">Cambiar voz</button></div>
    <div class="emociones" id="emociones"></div>
  </section>
  <section id="vLABERINTO" class="vista"><div class="barra"><i></i></div><canvas id="pista"></canvas><div class="msg" aria-live="polite"></div><button class="btn fuerte" data-reiniciar>Reiniciar</button></section>
  <section id="vSIMON" class="vista"><div class="barra"><i></i></div><div class="simon" id="pads"></div><div class="msg" aria-live="polite"></div><button class="btn fuerte" data-reiniciar>Reiniciar</button></section>
  <section id="vREFLEJOS" class="vista"><div class="barra"><i></i></div><div class="reflejos" id="celdas"></div><div class="msg"></div><button class="btn fuerte" data-reiniciar>Reiniciar</button></section>
  <section id="vPONG" class="vista"><canvas id="mesa"></canvas><div class="msg"></div><button class="btn fuerte" data-reiniciar>Reiniciar</button></section>
  </main>

  <div class="demo"><span>Modo demo, sin ESP32</span><span id="led" role="img" aria-label="LED RGB simulado"></span><button id="boton" aria-label="Botón arcade simulado"></button><span>Botón físico (o barra espaciadora)</span></div>
</div>

<script>
{
'use strict';
const $ = id => document.getElementById(id);
const calmado = matchMedia('(prefers-reduced-motion: reduce)').matches;

// ============ TEMPORIZADORES: todos se cancelan al cambiar de juego ============
let timers = [];
const luego = (fn, ms) => { timers.push(setTimeout(fn, ms)); };
const cancelarTimers = () => { timers.forEach(clearTimeout); timers = []; };

// ============ ENLACE CON EL ESP32 (WebSocket) O SIMULADOR ============
// Página -> ESP32: menu | inicio | vidas n | error n | perder | ganar | nota f ms | simon c f ms | emo n | hablar ms | ping
// ESP32 -> página: boton | pong
const demo = location.protocol !== 'http:';
let ws = null, ultimoRx = 0;

function enviar(msg) {
  if (demo) simular(msg);
  else if (ws && ws.readyState === 1) ws.send(msg);
}
function estado(txt, color) { $('estado').textContent = txt; $('estado').style.setProperty('--punto', color); }
function conectar() {
  const s = ws = new WebSocket('ws://' + location.host + '/ws');
  ultimoRx = Date.now();
  s.onopen = () => {
    ultimoRx = Date.now(); estado('Conectado', '#22c55e');
    enviar(juego === 'MENU' ? 'menu' : vidas ? 'vidas ' + vidas : 'perder');
  };
  s.onmessage = e => { ultimoRx = Date.now(); if (e.data === 'boton') botonFisico(); };
}
if (demo) { document.body.classList.add('es-demo'); estado('Demo', '#38bdf8'); }
else setInterval(() => {
  if (ws.readyState === 1 && Date.now() - ultimoRx < 5000) return enviar('ping');
  if (ws.readyState === 0 && Date.now() - ultimoRx < 5000) return;
  estado('Reconectando…', '#f59e0b');
  ws.onopen = ws.onmessage = null; ws.close(); conectar();
}, 1500);

// --- Simulador (sólo demo): mismo protocolo, con WebAudio y un LED en pantalla ---
let audio = null, ledBase = '#00dcff', ledTimer = 0, arcoiris = 0;
const COLOR_VIDAS = ['#f00', '#ff2d00', '#ffa000', '#0f0'], COLOR_SIMON = ['#0f0', '#f00', '#0050ff', '#ffb400'];
function led(c) { $('led').style.background = c; $('led').style.boxShadow = '0 0 22px ' + c; }
function destello(c, ms) { clearTimeout(ledTimer); led(c); ledTimer = setTimeout(() => led(ledBase), ms); }
function pitido(f, ms, retardo = 0) {
  if (!audio) return;
  const o = audio.createOscillator(), g = audio.createGain(), t = audio.currentTime + retardo / 1000;
  o.type = 'square'; o.frequency.value = f; g.gain.value = .05;
  o.connect(g).connect(audio.destination); o.start(t); o.stop(t + ms / 1000);
}
function simular(msg) {
  const [cmd, ...r] = msg.split(' '), [a, b, c] = r.map(Number);
  const base = x => { clearInterval(arcoiris); clearTimeout(ledTimer); ledBase = x; led(x); };
  const girar = () => { base('#0078ff'); let h = 200; arcoiris = setInterval(() => led(`hsl(${h = (h + 6) % 360} 100% 55%)`), 40); };
  if (cmd === 'menu') base('#00dcff');
  else if (cmd === 'inicio') { base(COLOR_VIDAS[3]); pitido(880, 120); }
  else if (cmd === 'vidas') base(COLOR_VIDAS[a]);
  else if (cmd === 'error') { base(COLOR_VIDAS[a]); destello('#f00', 350); pitido(220, 350); }
  else if (cmd === 'perder') { base('#f00'); pitido(350, 250); pitido(200, 500, 270); }
  else if (cmd === 'nota') pitido(a, b);
  else if (cmd === 'simon') { ledBase = '#111'; destello(COLOR_SIMON[a], c); pitido(b, c); }
  else if (cmd === 'emo') {
    if (a === 7) girar(); else base(EMOCIONES[a][2]);
    let t = 0; EMOCIONES[a][3].forEach(([f, ms]) => { if (f) pitido(f, ms - 15, t); t += ms; });
  }
  else if (cmd === 'ganar') {
    girar();
    [523, 659, 784, 1047].forEach((f, i) => pitido(f, 140, i * 160));
  }
}
if (demo) addEventListener('pointerdown', () => {
  try { audio = audio || new (window.AudioContext || window.webkitAudioContext)(); audio.resume(); } catch (_) {}
}, true);

// ============ CARITA: cada expresión es un objetivo y los rasgos viajan hacia él ============
// ojos: forma de cada ojo | rx, ry, cy: tamaño del ojo redondo | lid: párpado | ang: + enfado, - tristeza
// linea: boca de 5 puntos | boca: 'linea' o una de BOCAS | extra: adorno que flota junto a la cara
const GATO = [142,98, 151,110, 160,98, 169,110, 178,98], RECTA = [146,104, 153,104, 160,104, 167,104, 174,104];
const RISA = [142,98, 150,110, 160,110, 170,110, 178,98], PENA = [142,114, 150,101, 160,101, 170,101, 178,114];
const ONDA = [140,106, 150,94, 160,106, 170,118, 180,106], LADO = [146,108, 156,111, 162,108, 170,104, 176,97], PICO = [150,110, 155,104, 160,98, 165,104, 170,110];
const BASE = { ojos:['redondo','redondo'], rx:36, ry:46, cy:56, lid:0, ang:0, pupila:0, brillo:0, color:[94,234,226], boca:'linea', linea:GATO, extra:'' };
const dos = f => ({ ojos:[f, f] }), LACIO = { ry:40, lid:42 }, FURIA = { ry:42, lid:28, ang:20 }, PICARO = { ry:40, lid:34, ang:10 }, APENADO = { ry:42, lid:26, ang:-18 };
// [nombre, grupo, rasgos]. El primero de cada grupo es su cara principal; en los juegos sale una al azar del grupo.
const CATALOGO = [
  ['Tranquilo', 'NEUTRAL', {}],
  ['Concentrado', 'CONCENTRADO', { ry:40, lid:14, ang:12, linea:RECTA }],
  ['Decidido', 'CONCENTRADO', { ry:38, lid:22, ang:9, linea:LADO }],
  ['Feliz', 'FELIZ', dos('arco')], ['Risueño', 'FELIZ', { ...dos('arco'), boca:'sonrisa' }], ['Satisfecho', 'FELIZ', { ...dos('arco'), linea:RISA }],
  ['Sonriente', 'FELIZ', { boca:'sonrisa' }], ['Guiño', 'FELIZ', { ojos:['arco','redondo'], linea:RISA }], ['Dientes', 'FELIZ', { ...dos('arco'), boca:'dientes' }],
  ['Travieso', 'FELIZ', { ojos:['redondo','arco'], boca:'lengua' }], ['Coqueto', 'FELIZ', { ...dos('arco'), boca:'uve' }],
  ['Emocionado', 'EMOCIONADO', { ...dos('apretado'), boca:'sonrisa' }], ['Carcajada', 'EMOCIONADO', { ...dos('apretado'), boca:'grande' }], ['Eufórico', 'EMOCIONADO', { ...dos('arco'), boca:'grande' }],
  ['Orgulloso', 'EMOCIONADO', { ...dos('apretado'), boca:'dientes' }], ['Victoria', 'EMOCIONADO', { ...dos('apretado'), linea:GATO }],
  ['Cariñoso', 'CARINOSO', { ...dos('corazon'), extra:'corazones' }], ['Beso', 'CARINOSO', { ojos:['arco','redondo'], boca:'beso', extra:'corazones' }],
  ['Enamorado', 'CARINOSO', { ...dos('corazon'), boca:'sonrisa', extra:'corazones' }], ['Tierno', 'CARINOSO', { ry:50, pupila:1.1, brillo:.9, linea:GATO }],
  ['Curioso', 'CURIOSO', { rx:42, pupila:1, brillo:.85, linea:RISA }], ['Pensativo', 'CURIOSO', { ...LACIO, linea:LADO }], ['Dudoso', 'CURIOSO', { ojos:['redondo','raya'], linea:ONDA }],
  ['Atento', 'CURIOSO', { rx:40, pupila:1.35, linea:RECTA }], ['Silbando', 'CURIOSO', { ...LACIO, boca:'beso', extra:'notas' }],
  ['Dormilón', 'DORMIDO', { ...dos('cerrado'), linea:LADO, extra:'zeta' }], ['Roncando', 'DORMIDO', { ...dos('raya'), boca:'o', extra:'zeta' }], ['Relajado', 'DORMIDO', { ...dos('cerrado'), linea:RISA }],
  ['Enojado', 'ENOJADO', { ...FURIA, linea:PICO, extra:'vena' }], ['Furioso', 'ENOJADO', { ...FURIA, boca:'dientes', extra:'vena' }], ['Gritando', 'ENOJADO', { ...FURIA, boca:'grito', extra:'vena' }],
  ['Malvado', 'ENOJADO', { ...PICARO, boca:'dientes' }], ['Pícaro', 'ENOJADO', { ...PICARO, linea:GATO }], ['Gruñón', 'ENOJADO', { ...dos('ceno'), linea:PENA }], ['Desconfiado', 'ENOJADO', { ...LACIO, ang:6, linea:RECTA }],
  ['Sorprendido', 'SORPRENDIDO', { rx:33, ry:52, boca:'o' }], ['Asustado', 'SORPRENDIDO', { rx:40, pupila:1.35, boca:'grito' }], ['Mareado', 'SORPRENDIDO', { ...dos('mareo'), linea:ONDA }],
  ['Noqueado', 'SORPRENDIDO', { ...dos('equis'), boca:'lengua' }], ['Boquiabierto', 'SORPRENDIDO', { rx:33, ry:50, boca:'grande' }], ['Nervioso', 'SORPRENDIDO', { boca:'dientes' }],
  ['A bailar', 'BAILA', { ojos:['arco','redondo'], boca:'sonrisa', extra:'notas' }], ['Cantando', 'BAILA', { ...dos('arco'), boca:'o', extra:'notas' }],
  ['Triste', 'TRISTE', { ...APENADO, linea:PENA }], ['Llorando', 'TRISTE', { ...dos('llanto'), boca:'grito', extra:'lagrimas' }], ['Sollozo', 'TRISTE', { ...APENADO, linea:ONDA, extra:'lagrimas' }],
  ['Frustrado', 'TRISTE', { ...LACIO, linea:PENA }], ['Aburrido', 'TRISTE', { ...LACIO, boca:'barra' }], ['Resignado', 'TRISTE', { ...dos('raya'), linea:RECTA }]
];
const CARAS = {}, GRUPOS = {};
for (const [n, g, r] of CATALOGO) { CARAS[n] = { ...BASE, ...r }; (GRUPOS[g] = GRUPOS[g] || []).push(n); }
const TRAZOS = { arco:'M-33 14Q0 -40 33 14', cerrado:'M-33 -4Q0 30 33 -4', apretado:'M-24 -24L24 0L-24 24', raya:'M-32 0H32', ceno:'M-30 -14L28 10',
  equis:'M-22 -22L22 22M22 -22L-22 22', llanto:'M-32 -20H32M0 -18V28', mareo:'M2 0C2 -7 -10 -7 -10 2C-10 15 12 15 14 0C15 -20 -18 -24 -24 -2C-28 24 4 34 20 24' };
const CORAZON = 'M0 38C-66 -6 -42 -46 -16 -40Q-4 -37 0 -24Q4 -37 16 -40C42 -46 66 -6 0 38Z';
const lleno = d => `<path d="${d}" fill="currentColor"/>`, hueco = d => `<path d="${d}" fill="none" stroke="currentColor" stroke-width="5.5" stroke-linecap="round" stroke-linejoin="round"/>`;
const BOCAS = {
  sonrisa: lleno('M134 99Q160 95 186 99Q186 134 160 134Q134 134 134 99Z'),
  grande: lleno('M122 97Q160 90 198 97Q196 144 160 144Q124 144 122 97Z'),
  grito: lleno('M130 134Q128 102 160 102Q192 102 190 134Q160 124 130 134Z'),
  barra: lleno('M138 102H182Q192 102 192 113T182 124H138Q128 124 128 113T138 102Z'),
  uve: lleno('M146 100Q160 97 174 100L163 120Q160 124 157 120Z'),
  lengua: hueco('M138 102H182') + lleno('M154 104H174V118Q174 128 164 128T154 118Z'),
  dientes: lleno('M136 98H184Q194 98 193 110Q191 130 176 130H144Q129 130 127 110Q126 98 136 98Z') + '<path d="M128 114H192M144 98V130M160 98V130M176 98V130" stroke="#02040a" stroke-width="3.5"/>',
  beso: hueco('M154 96Q170 96 166 104Q164 108 157 108Q168 108 168 115Q167 122 154 121')
};
const FORMAS = ['redondo', 'corazon', ...Object.keys(TRAZOS)], OJOS = [85, 235], NEGRO = '#02040a';
const put = (el, o) => { for (const k in o) el.setAttribute(k, o[k]); };

function crearCara(svg) {
  const nota = '<ellipse cx="-4" cy="9" rx="6" ry="4.5" fill="currentColor"/><path d="M1 8V-11Q3 -4 9 -3" fill="none" stroke="currentColor" stroke-width="3"/>';
  const tres = (cls, pos, dentro) => `<g data-n="${cls}">` + pos.map(([x, y]) => `<g data-x="${x}" data-y="${y}">${dentro}</g>`).join('') + '</g>';
  svg.innerHTML = '<g data-n="todo"><g data-n="ojos">' + OJOS.map((x, i) => `<g data-n="redondo${i}">
      <ellipse data-n="h${i}" fill="currentColor" stroke="currentColor" stroke-width="16" stroke-opacity=".13"/>
      <ellipse data-n="o${i}" fill="currentColor" stroke="currentColor" stroke-width="7" stroke-opacity=".25"/>
      <ellipse data-n="n${i}" fill="${NEGRO}"/><ellipse data-n="b${i}" fill="#fff"/><polygon data-n="p${i}" fill="${NEGRO}"/></g>` +
      Object.entries(TRAZOS).map(([k, d]) => `<g data-n="${k}${i}" fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round"><path d="${d}" stroke-width="24" stroke-opacity=".17"/><path d="${d}" stroke-width="12"/></g>`).join('') +
      `<g data-n="corazon${i}" fill="currentColor"><path d="${CORAZON}" stroke="currentColor" stroke-width="12" stroke-opacity=".2"/></g>`).join('') + `</g>
    <path data-n="linea" fill="none" stroke="currentColor" stroke-width="5.5" stroke-linecap="round" stroke-linejoin="round"/>
` + Object.entries(BOCAS).map(([k, d]) => `<g data-n="${k}">${d}</g>`).join('') + `
    <ellipse data-n="o" cx="160" cy="114" rx="14" ry="15" fill="currentColor"/></g>` +
    tres('corazones', [[-4, 26], [324, 40], [160, 20]], `<path d="${CORAZON}" fill="currentColor" transform="scale(.24)"/>`) +
    tres('zeta', [[292, 44], [308, 24], [324, 4]], '<path d="M-6 -7H6L-6 7H6" fill="none" stroke="currentColor" stroke-width="3.5" stroke-linejoin="round" stroke-linecap="round"/>') +
    tres('notas', [[2, 34], [318, 26], [312, 96]], nota) +
    tres('lagrimas', [[62, 104], [258, 104]], '<path d="M0 -11Q9 2 0 9Q-9 2 0 -11Z" fill="currentColor"/>') +
    tres('vena', [[308, 18]], '<path d="M-14 -5Q-5 -5 -5 -14M5 -14Q5 -5 14 -5M14 5Q5 5 5 14M-5 14Q-5 5 -14 5" fill="none" stroke="currentColor" stroke-width="4.5" stroke-linecap="round"/>');
  const F = {}; svg.querySelectorAll('[data-n]').forEach(e => F[e.dataset.n] = e);
  const v = JSON.parse(JSON.stringify(BASE)), peso = {};
  // k: cuánto se acerca al objetivo (1 = de golpe, para las miniaturas)
  return function pintar(nombre, t, k, abierto, mx, my, cuerpo, habla) {
    const o = CARAS[nombre];
    for (const p of ['rx','ry','cy','lid','ang','pupila','brillo']) v[p] += (o[p] - v[p]) * k;
    o.color.forEach((c, i) => v.color[i] += (c - v.color[i]) * k);
    o.linea.forEach((c, i) => v.linea[i] += (c - v.linea[i]) * k);
    // cada pieza entra o sale con su propio peso 0..1
    const pieza = (id, activa, x, y, extra = '') => {
      const w = peso[id] = (peso[id] || 0) + ((activa ? 1 : 0) - (peso[id] || 0)) * k;
      put(F[id], { opacity: w < .02 ? 0 : w.toFixed(3), transform: `translate(${x} ${y}) scale(${(.5 + .5 * w).toFixed(3)}) ${extra}` });
    };
    svg.style.color = `rgb(${v.color.map(Math.round)})`;
    put(F.todo, { transform: cuerpo });
    put(F.ojos, { transform: `translate(${mx.toFixed(2)} ${my.toFixed(2)})` });
    OJOS.forEach((cx, i) => {
      const s = i ? -1 : 1, ry = v.ry * abierto, alto = -v.ry, dy = v.cy.toFixed(1);
      for (const f of FORMAS) {
        const late = f === 'corazon' && !calmado ? `scale(${(1 + .07 * Math.sin(t / 150)).toFixed(3)})` : '';
        pieza(f + i, o.ojos[i] === f, cx, dy, (f === 'apretado' || f === 'ceno') && i ? 'scale(-1 1)' : late);
      }
      put(F['h' + i], { rx: v.rx, ry }); put(F['o' + i], { rx: v.rx, ry });
      put(F['n' + i], { cx: mx * 1.1, cy: my * 1.1, rx: 21 * v.pupila, ry: 25 * v.pupila * abierto });
      put(F['b' + i], { cx: -17 + v.pupila * (9 + mx * 1.1), cy: -ry * (.46 - .2 * v.pupila) + my * v.pupila, rx: 11 - 3 * v.pupila, ry: 8 * abierto, opacity: v.brillo.toFixed(2) });
      const borde = alto + v.lid - 14 * Math.max(0, 1 - v.lid / 8), ext = borde - s * v.ang, int = borde + s * v.ang;
      put(F['p' + i], { points: `-60,${alto - 22} 60,${alto - 22} 60,${int} -60,${ext}`, opacity: v.lid > .5 ? 1 : 0 });
    });
    const b = v.linea.map(n => n.toFixed(1));
    put(F.linea, { d: `M${b[0]} ${b[1]}Q${b[2]} ${b[3]} ${b[4]} ${b[5]}Q${b[6]} ${b[7]} ${b[8]} ${b[9]}` });
    const boca = habla && o.boca === 'linea' ? 'o' : o.boca;
    put(F.o, { ry: habla ? (3 + 12 * Math.abs(Math.sin(t / 95) * Math.sin(t / 230 + 1))).toFixed(1) : 15 });
    for (const m of ['linea', 'o', ...Object.keys(BOCAS)]) {
      const w = peso[m] = (peso[m] || 0) + ((boca === m ? 1 : 0) - (peso[m] || 0)) * k;
      put(F[m], { opacity: w < .02 ? 0 : w.toFixed(3) });
    }
    for (const e of ['corazones', 'zeta', 'notas', 'lagrimas', 'vena']) {
      pieza(e, o.extra === e, 0, 0);
      if (peso[e] > .02) [...F[e].children].forEach((g, i) => {
        const f = calmado ? 0 : Math.sin(t / 260 + i * 2), n = e === 'vena' ? 1 + f * .12 : 1;
        g.setAttribute('transform', `translate(${g.dataset.x} ${(+g.dataset.y + (e === 'vena' ? 0 : f * 5)).toFixed(1)}) rotate(${e === 'notas' ? (f * 14).toFixed(1) : 0}) scale(${n.toFixed(3)})`);
      });
    }
  };
}

const azar = a => a[Math.floor(Math.random() * a.length)];
const pintarCara = crearCara($('cara'));
let exp = 'NEUTRAL', rostro = 'Tranquilo', expDesde = 0, ultimoToque = performance.now(), parpadeo = 2500, mirarHasta = 0, saccada = 1500;
const mirada = { x: 0, y: 0, tx: 0, ty: 0 };
// grupo de emoción; sin cara concreta se elige una al azar, para que no se repita siempre
function expresion(e, cara) { exp = e; rostro = cara || azar(GRUPOS[e]); expDesde = performance.now(); }
function mirarA(px, py) {
  const r = $('cara').getBoundingClientRect(), dx = px - r.left - r.width / 2, dy = py - r.top - r.height / 2, d = Math.hypot(dx, dy) || 1;
  const k = Math.min(1, d / 200);
  mirada.tx = dx / d * 13 * k; mirada.ty = dy / d * 9 * k; mirarHasta = performance.now() + 900;
}
let tPrev = 0;
function cuadro(t) {
  const dtReal = Math.max(0, t - tPrev) / 1000, dt = Math.min(.05, dtReal), k = 1 - Math.exp(-dt * 15), e = t - expDesde; tPrev = t;
  if (juego === 'MENU' && exp === 'NEUTRAL' && t - ultimoToque > 25000 && t > hablaHasta) expresion('DORMIDO');
  if (t > mirarHasta && t > saccada) {
    const libre = !calmado && (exp === 'CURIOSO' || exp === 'NEUTRAL' && Math.random() < .6);
    mirada.tx = libre ? Math.random() * 24 - 12 : 0; mirada.ty = libre ? Math.random() * 8 - 4 : 0;
    saccada = t + (exp === 'CURIOSO' ? 500 : 900) + Math.random() * 1500;
  }
  mirada.x += (mirada.tx - mirada.x) * k; mirada.y += (mirada.ty - mirada.y) * k;
  let abierto = 1;                              // parpadean sólo los ojos, no la boca
  if (t > parpadeo + 170) parpadeo = t + 2000 + Math.random() * 3500;
  else if (t > parpadeo) abierto = Math.max(.07, Math.abs(1 - (t - parpadeo) / 85));
  let x = 0, y = 0, giro = 0;
  if (!calmado) {
    if (exp === 'FELIZ') y = -Math.abs(Math.sin(e / 190)) * 5;
    else if (exp === 'EMOCIONADO') { y = -Math.abs(Math.sin(e / 110)) * 9; x = Math.sin(e / 55) * 2; }
    else if (exp === 'CARINOSO') giro = Math.sin(e / 420) * 4;
    else if (exp === 'CURIOSO') giro = Math.sin(e / 700) * 6;
    else if (exp === 'DORMIDO') y = Math.sin(e / 900) * 3;
    else if (exp === 'ENOJADO') x = Math.sin(e / 22) * 2;
    else if (exp === 'SORPRENDIDO' && e < 500) y = -Math.sin(e / 500 * Math.PI) * 10;
    else if (exp === 'BAILA') { x = Math.sin(e / 190) * 11; giro = Math.sin(e / 190) * 7; y = -Math.abs(Math.cos(e / 190)) * 6; }
  }
  pintarCara(rostro, t, k, abierto, mirada.x, mirada.y, `translate(${x.toFixed(2)} ${y.toFixed(2)}) rotate(${giro.toFixed(2)} 160 80)`, t < hablaHasta);
  if (bucle && !terminado) bucle(Math.min(.25, dtReal));
  requestAnimationFrame(cuadro);
}

// ============ LAS 8 EMOCIONES (mismo orden que EMOCIONES[] en el ESP32) ============
const EMOCIONES = [
  ['FELIZ', 'Feliz', '#00ff78', [[784,90],[988,90],[1175,160]]],
  ['EMOCIONADO', 'Emocionado', '#ffb400', [[784,70],[988,70],[1175,70],[1568,70],[1175,70],[1568,180]]],
  ['CARINOSO', 'Cariñoso', '#ff143c', [[659,180],[784,180],[1047,320]]],
  ['CURIOSO', 'Curioso', '#00dcff', [[587,120],[0,60],[880,200]]],
  ['DORMIDO', 'Dormilón', '#1e28a0', [[392,300],[330,300],[262,500]]],
  ['ENOJADO', 'Enojado', '#ff0000', [[185,140],[0,40],[185,140],[0,40],[147,350]]],
  ['SORPRENDIDO', 'Sorprendido', '#ff6e00', [[523,60],[1047,60],[1760,220]]],
  ['BAILA', 'A bailar', '', [[523,180],[659,180],[784,180],[659,180],[880,180],[784,360],[587,180],[698,180],[880,180],[698,180],[1047,180],[1047,360]]]
];
let volver = 0, todas = false;
const EMO_DE = { NEUTRAL: 3, CONCENTRADO: 3, TRISTE: 4 };          // grupos que comparten luz y sonido con otro
const emoDe = g => EMO_DE[g] ?? EMOCIONES.findIndex(e => e[0] === g);
function pintarEmociones() {                                       // se dibujan quietas y sólo con las piezas que usan
  const lista = todas ? CATALOGO : EMOCIONES.map(e => CATALOGO.find(c => c[1] === e[0]));
  $('emociones').innerHTML = lista.map(c => `<button aria-pressed="false"><svg viewBox="-20 -8 360 160" aria-hidden="true"></svg>${c[0]}</button>`).join('');
  [...$('emociones').children].forEach((b, i) => {
    const [nombre, grupo] = lista[i], svg = b.firstChild;
    crearCara(svg)(nombre, 0, 1, 1, CARAS[nombre].pupila === 1 ? 9 : 0, 0, ''); svg.querySelectorAll('[opacity="0"]').forEach(e => e.remove());
    b.dataset.cara = nombre; b.onclick = () => emocion(emoDe(grupo), nombre);
  });
  $('btnTodas').textContent = todas ? 'Ver menos' : `Ver las ${CATALOGO.length}`; $('btnTodas').setAttribute('aria-expanded', todas);
}
const marcar = n => [...$('emociones').children].forEach(b => b.setAttribute('aria-pressed', b.dataset.cara === n));
function pararEmocion() { clearTimeout(volver); marcar(''); }
function emocion(i, cara) {                                        // i: luz y sonido en el ESP32
  const c = cara || GRUPOS[EMOCIONES[i][0]][0];
  pararEmocion(); marcar(c);
  expresion(CATALOGO.find(x => x[0] === c)[1], c); enviar('emo ' + i);
  volver = setTimeout(() => { pararEmocion(); expresion('NEUTRAL'); enviar('menu'); ultimoToque = performance.now(); }, i === 7 ? 5000 : 3000);
}
$('cara').addEventListener('pointerdown', () => { if (juego === 'MENU' && despierto) emocion(2); });   // una caricia
addEventListener('pointerdown', e => { ultimoToque = performance.now(); if (exp === 'DORMIDO' && despierto) { pararEmocion(); expresion('NEUTRAL'); if (juego === 'MENU') enviar('menu'); } mirarA(e.clientX, e.clientY); }, true);

// ============ MEMORIA (récords, nombre y voz; sólo en este dispositivo) ============
const DIF = ['Fácil', 'Normal', 'Difícil'];
const INFO = {
  LABERINTO: { nombre: 'Pulso táctil', guia: 'Lleve el dedo del círculo verde a la meta. Recoja estrellas y evite los bordes y las bolas rojas.' },
  SIMON:     { nombre: 'Simón dice',   guia: 'Observe la secuencia de colores y repítala. Si la barra se agota, perderá una vida.' },
  REFLEJOS:  { nombre: 'Reflejos',     guia: 'Toque los rayos, evite las bombas y encadene aciertos para multiplicar puntos.' },
  PONG:      { nombre: 'Ping-pong',    guia: 'Deslice el dedo arriba y abajo para mover la paleta azul. Supere la mía. El botón físico carga un golpe turbo.' }
};
const memoria = { nombre: '', voz: true, vozId: '', juegos: {} };
try { Object.assign(memoria, JSON.parse(localStorage.getItem('eilik') || '{}')); } catch (_) {}
for (const j in INFO) memoria.juegos[j] = Object.assign({ jugadas: 0, record: [0, 0, 0], nivel: 0, derrotas: 0 }, memoria.juegos[j]);
const guardar = () => { try { localStorage.setItem('eilik', JSON.stringify(memoria)); } catch (_) {} };
function pintarRecords() {
  document.querySelectorAll('[data-juego]').forEach(b => {
    const r = memoria.juegos[b.dataset.juego].record;
    b.querySelector('em').textContent = r.some(Boolean) ? 'Récord ' + r.map((n, i) => n ? DIF[i].toLowerCase() + ' ' + n : '').filter(Boolean).join(' · ') : 'Sin récord todavía';
  });
}

// ============ ASISTENTE: habla, pregunta y entiende órdenes escritas o dictadas ============
let despierto = false, hablaHasta = 0, opciones = [], pendiente = null, ultimo = null, difElegida = null;

// Voz de mayordomo: masculina, grave y pausada, elegida entre las que tenga instaladas el aparato.
const VARONIL = /jorge|juan|diego|carlos|pablo|ra[uú]l|enrique|andr[eé]s|[aá]lvaro|gonzalo|eddy|reed|rocko|grandpa|abuelo|\bmale|hombre/i;
function vocesES() {
  let v = []; try { v = speechSynthesis.getVoices().filter(x => /^es/i.test(x.lang)); } catch (_) {}
  const nota = x => (VARONIL.test(x.name) ? 4 : 0) + (/premium|enhanced|mejorada|natural/i.test(x.name) ? 2 : 0) + (/^es[-_](MX|US|419)/i.test(x.lang) ? 1 : 0);
  return v.sort((a, b) => nota(b) - nota(a));
}
const vozElegida = () => { const v = vocesES(); return v.find(x => x.voiceURI === memoria.vozId) || v[0]; };
function otraVoz() {
  const v = vocesES();
  if (v.length < 2) return decir('Este aparato no tiene más voces en español. Puede descargar otras en los ajustes de accesibilidad.');
  const n = v[(v.indexOf(vozElegida()) + 1) % v.length]; memoria.vozId = n.voiceURI; memoria.voz = true; guardar(); pintarVoz();
  decir(`Ahora uso la voz ${n.name.replace(/\s*\(.*|Microsoft |Google /g, '')}. ¿Le parece bien?`);
}

function hablar(texto) {
  if (!memoria.voz || !despierto) return;
  const ms = 500 + texto.length * 68;
  hablaHasta = performance.now() + ms; enviar('hablar ' + Math.min(15000, ms));
  try {
    const sint = window.speechSynthesis, f = new SpeechSynthesisUtterance(texto), v = vozElegida();
    f.lang = v ? v.lang : 'es-MX'; f.voice = v || null; f.rate = .97;
    f.pitch = v && VARONIL.test(v.name) ? .85 : .6;               // si sólo hay voz aguda, se baja más
    f.onend = () => { hablaHasta = 0; enviar('hablar 0'); };
    sint.cancel(); sint.speak(f);
  } catch (_) {}
}
function callar() { hablaHasta = 0; try { speechSynthesis.cancel(); } catch (_) {} }

// ops: [[texto, acción]…]. La primera es la recomendada: también la elige el botón físico.
function decir(texto, ops, cara, conVoz = true) {
  $('dice').textContent = texto;
  if (ops) {
    opciones = ops;
    $('opciones').replaceChildren(...ops.map(([t, f]) => { const b = document.createElement('button'); b.className = 'btn'; b.textContent = t; b.onclick = f; return b; }));
  }
  if (cara) { pararEmocion(); expresion(cara); volver = setTimeout(() => { if (exp === cara) expresion('NEUTRAL'); }, 2600); }
  if (conVoz) hablar(texto);
}
const marcarJuego = j => document.querySelectorAll('[data-juego]').forEach(b => b.classList.toggle('elegido', b.dataset.juego === j));

function recomendado() {                         // el menos jugado, para que pruebes todos
  return Object.keys(INFO).sort((a, b) => memoria.juegos[a].jugadas - memoria.juegos[b].jugadas)[0];
}
function saludar() {
  const h = new Date().getHours(), hola = h < 5 ? 'Buenas noches' : h < 12 ? 'Buenos días' : h < 20 ? 'Buenas tardes' : 'Buenas noches';
  preguntarJuego(hola + (memoria.nombre ? ', ' + memoria.nombre : '') + '. Jarvis, a su servicio. ¿Qué desea jugar?', 'FELIZ');
}
function preguntarJuego(texto = '¿Qué desea jugar?', cara = 'CURIOSO') {
  pendiente = null; difElegida = null; marcarJuego(null);
  const r = recomendado(), resto = Object.keys(INFO).filter(j => j !== r);
  decir(texto, [r, ...resto].map(j => [INFO[j].nombre, () => elegir(j)]).concat([['Sorpréndeme', sorpresa]]), cara);
}
function elegir(j, d) {
  d = d ?? difElegida;
  if (d !== null) return abrir(j, d);
  if (juego !== 'MENU') abrir('MENU', 0, true);
  pendiente = j; marcarJuego(j);
  const n = memoria.juegos[j].nivel, orden = [n, ...[0, 1, 2].filter(i => i !== n)];
  decir(`${INFO[j].nombre}, excelente elección. ¿Qué dificultad? Le sugiero ${DIF[n].toLowerCase()}.`,
    orden.map(i => [DIF[i], () => abrir(j, i)]).concat([['¿Cómo se juega?', () => { decir(INFO[j].guia); }]]), 'CURIOSO');
  $('jarvis').scrollIntoView({ block: 'nearest' });
}
function sorpresa() { const j = azar(Object.keys(INFO)); abrir(j, memoria.juegos[j].nivel); }

const CHISTES = ['¿Qué le dice un bit al otro? Nos vemos en el bus.', '¿Por qué el robot fue al médico? Porque tenía un virus.',
  '¿Qué hace un LED en la playa? Se pone resistencia solar.', '¿Cuál es el colmo de un electricista? Que su hijo no le siga la corriente.', '¿Por qué el ESP32 nunca se pierde? Porque siempre tiene su propia red.'];
const EMO_CLAVES = [/feliz|content[oa]|sonrie/, /emocionad/, /carino|abrazo|te quiero|amor/, /curios/, /duerme|dormi|sueno/, /enoj|enfad/, /sorprendid/, /baila|bailar|baile|cancion/];

function entender(texto) {
  const t = texto.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^a-z0-9 ]/g, ' ').replace(/\s+/g, ' ').trim();
  if (!t) return;
  const di = (x, cara) => decir(x, null, cara), hay = r => r.test(t);
  const j = hay(/simon|memoria|color|secuencia/) ? 'SIMON' : hay(/reflejo|rapid|rayo|bomba|velocidad/) ? 'REFLEJOS' : hay(/pulso|laberinto|pista|camino|precision/) ? 'LABERINTO' : hay(/ping|pong|tenis|paleta|pelota|contra ti/) ? 'PONG' : null;
  const d = hay(/dificil|expert|imposible|\bdur[oa]\b/) ? 2 : hay(/normal|medi[oa]\b|intermedi/) ? 1 : hay(/facil|sencill|tranquil/) ? 0 : null;
  const nombre = texto.match(/(?:me llamo|mi nombre es|ll[aá]mame)\s+([\p{L}]{1,20})/iu);
  if (nombre) { memoria.nombre = nombre[1][0].toUpperCase() + nombre[1].slice(1); guardar(); return preguntarJuego(`Un placer, ${memoria.nombre}. ¿Qué desea jugar?`, 'FELIZ'); }
  if (hay(/(cambia|otra|distinta).*voz/)) return otraVoz();
  if (hay(/silencio|callate|sin voz|no hables/)) return cambiarVoz(false);
  if (hay(/con voz|activa la voz|habla\b/)) return cambiarVoz(true);
  if (hay(/como se juega|reglas|instrucciones|como funciona/)) return j || pendiente ? di(INFO[j || pendiente].guia) : di('Dígame de qué juego: Pulso táctil, Simón dice, Reflejos o Ping-pong.');
  if (hay(/record|marca|puntuacion/)) {
    const l = Object.keys(INFO).filter(k => !j || k === j).map(k => INFO[k].nombre + ': ' + (Math.max(...memoria.juegos[k].record) || 'sin récord'));
    return di('Sus récords. ' + l.join('. ') + '.');
  }
  if (hay(/^no\b/)) return preguntarJuego('Como guste. ¿Qué prefiere jugar?');
  if (j) return elegir(j, d);
  if (d !== null) { if (pendiente) return abrir(pendiente, d); preguntarJuego(`Entendido, en ${DIF[d].toLowerCase()}. ¿Qué juego?`); difElegida = d; return; }
  if (hay(/otra vez|de nuevo|repit|repet|revancha/)) return ultimo ? abrir(...ultimo) : preguntarJuego();
  const c = CATALOGO.find(x => t.includes(x[0].toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '')));
  if (c && (c[1] === 'TRISTE' || hay(/cara|expresion|ponte/) || !EMO_CLAVES.some(r => r.test(t)))) { emocion(emoDe(c[1]), c[0]); return decir(`Expresión: ${c[0].toLowerCase()}.`); }
  const e = EMO_CLAVES.findIndex(r => r.test(t));
  if (e >= 0) { emocion(e); return decir(['Todos mis sistemas están de excelente humor.', '¡Esto es extraordinario!', 'El aprecio es mutuo.', 'Interesante. Estoy analizándolo.', 'Entrando en modo reposo.', 'Permítame expresar mi desacuerdo.', 'Eso no estaba en mis cálculos.', 'Activando el protocolo de baile.'][e]); }
  if (hay(/sorprende|cualquier|elige tu|da igual|recomiend/)) return sorpresa();
  if (hay(/chiste|gracios|reir/)) return di(azar(CHISTES), 'EMOCIONADO');
  if (hay(/hora/)) return di('Son las ' + new Date().toLocaleTimeString('es', { hour: 'numeric', minute: '2-digit' }) + '.');
  if (hay(/gracias/)) return di('Siempre es un placer. ¿Jugamos?', 'CARINOSO');
  if (hay(/ayuda|que puedes|que sabes/)) return di('Dígame un juego y una dificultad, como «Simón difícil». También: «sorpréndeme», «mis récords», «un chiste», «cara de mareado», «cambia de voz» o «me llamo Ana».');
  if (hay(/hola|buenas|buenos|hey|jarvis/)) return saludar();
  if (hay(/^(si|dale|va|ok|vale|claro|jugar|juguemos|empieza)\b|quiero jugar/) && opciones.length) return pendiente || !hay(/jugar|juguemos/) ? opciones[0][1]() : preguntarJuego();
  di('Me temo que no le he entendido. Pruebe con «Reflejos fácil», «sorpréndeme» o «ayuda».', 'SORPRENDIDO');
}
function pintarVoz() { $('btnVoz').textContent = 'Voz: ' + (memoria.voz ? 'sí' : 'no'); $('btnVoz').setAttribute('aria-pressed', memoria.voz); }
function cambiarVoz(v) {
  if (!v) { callar(); enviar('hablar 0'); }
  memoria.voz = v; guardar(); pintarVoz();
  if (juego === 'MENU') decir(v ? 'De nuevo en línea.' : 'Guardaré silencio.');
}
// El navegador sólo deja hablar tras un toque: el primero despierta al robot.
function despertar() { despierto = true; pararEmocion(); expresion('NEUTRAL'); }
addEventListener('click', e => { if (despierto) return; despertar(); if (!e.target.closest('button,input')) saludar(); }, true);

// ============ PARTIDA ============
let juego = 'MENU', vidas = 3, terminado = false, dif = 0, puntos = 0, bucle = null;
const JUEGOS = {};
const mensaje = t => { const m = document.querySelector('#v' + juego + ' .msg'); if (m) m.textContent = t; };
function barra(f) {                              // 0..1
  const b = document.querySelector('#v' + juego + ' .barra'); if (!b) return;
  b.firstChild.style.transform = `scaleX(${Math.max(0, Math.min(1, f))})`; b.classList.toggle('poco', f < .25);
}
function pintarVidas() {
  [...$('vidas').children].forEach((e, i) => e.classList.toggle('perdida', i >= vidas));
  $('vidas').setAttribute('aria-label', vidas + ' vidas');
}
function abrir(nombre, d = 0, callado = false) {
  cancelarTimers(); pararEmocion(); callar();
  juego = nombre; dif = d; vidas = 3; puntos = 0; terminado = false; bucle = null; pintarVidas(); expresion('NEUTRAL');
  document.querySelectorAll('.vista').forEach(e => e.classList.toggle('activa', e.id === 'v' + nombre));
  $('jarvis').hidden = nombre !== 'MENU';
  if (nombre === 'MENU') { enviar('menu'); if (!callado) preguntarJuego(); return; }
  ultimo = [nombre, d]; difElegida = null;
  const m = memoria.juegos[nombre]; m.jugadas++; guardar();
  enviar('inicio'); barra(0);
  hablar(m.jugadas === 1 ? INFO[nombre].guia : azar(['Iniciando.', 'Todo listo.', 'Sistemas preparados.']) + ' Nivel ' + DIF[d].toLowerCase() + '.');
  JUEGOS[nombre]();
}
function terminar(gana, texto) {
  cancelarTimers(); terminado = true; bucle = null;
  if (gana && juego !== 'REFLEJOS') puntos += vidas * 100;      // premio por vidas intactas
  const m = memoria.juegos[juego], j = juego, d = dif, nuevo = puntos > m.record[d];
  if (nuevo) m.record[d] = puntos;
  m.derrotas = gana ? 0 : m.derrotas + 1;
  m.nivel = gana ? Math.min(2, d + 1) : m.derrotas > 1 ? Math.max(0, d - 1) : d;
  guardar(); pintarRecords();
  expresion(gana ? 'EMOCIONADO' : 'TRISTE'); enviar(gana ? 'ganar' : 'perder'); if (gana) luego(() => expresion('BAILA'), 1600);
  mensaje(texto);
  const otra = ['Otra vez', () => abrir(j, d)], cambia = [`Probar en ${DIF[m.nivel].toLowerCase()}`, () => abrir(j, m.nivel)];
  const ops = m.nivel !== d ? [cambia, otra] : [otra];
  $('jarvis').hidden = false;
  decir(`${gana ? azar(['Victoria impecable.', 'Impresionante.', 'Magnífico trabajo.']) : azar(['Ha estado cerca.', 'Un esfuerzo admirable.'])} ${puntos} puntos${nuevo && puntos ? ', ¡nuevo récord!' : '.'} ` +
    (m.nivel > d ? `¿Subimos a ${DIF[m.nivel].toLowerCase()}?` : m.nivel < d ? `¿Probamos en ${DIF[m.nivel].toLowerCase()}?` : '¿Jugamos otra?'),
    ops.concat([['Otro juego', () => abrir('MENU')]]));
}
function restarVida(seguir) {
  vidas--; pintarVidas();
  if (!vidas) return terminar(false, 'Te quedaste sin vidas');
  expresion(vidas > 1 ? 'SORPRENDIDO' : 'ENOJADO'); enviar('error ' + vidas);
  mensaje('¡Cuidado! Te queda' + (vidas > 1 ? 'n ' + vidas + ' vidas' : ' 1 vida'));
  hablar(vidas > 1 ? 'Con cuidado.' : 'Le queda una vida.');
  luego(() => { expresion('CONCENTRADO'); seguir(); }, 950);
}
function botonFisico() {
  ultimoToque = performance.now();
  if (!despierto) { despertar(); return saludar(); }
  if (juego === 'MENU' || terminado) { if (opciones.length) opciones[0][1](); }   // acepta la opción recomendada
  else if (juego === 'REFLEJOS') superbomba();
  else if (juego === 'PONG') cargarTurbo();
  else abrir(juego, dif);
}

// ============ 1. PULSO TÁCTIL ============
const PISTAS = [
  { ancho: 62, p: [70,150, 180,-30, 240,330, 340,150, 430,-12, 480,310, 570,150] },
  { ancho: 54, p: [70,230, 190,300, 170,20, 310,70, 450,120, 400,320, 570,220] },
  { ancho: 48, p: [70,70, 260,10, 60,290, 270,235, 440,190, 360,-20, 570,75] },
  { ancho: 46, p: [70,240, 130,-60, 260,40, 270,150, 290,330, 420,280, 570,60] },
  { ancho: 44, p: [70,150, 110,-10, 220,-10, 250,150, 280,310, 370,310, 400,150, 430,-10, 540,-10, 570,150] }
];
// limite: segundos por pista (0 = sin límite) | bolas: posición 0..1 de cada bola roja | desde: primera pista con bolas
const NIVEL_LAB = [
  { pistas: 3, ancho: 1.25, limite: 0,  bolas: [], desde: 9 },
  { pistas: 4, ancho: 1,    limite: 20, bolas: [.5], desde: 1 },
  { pistas: 5, ancho: .88,  limite: 12, bolas: [.35, .65], desde: 0 }
];
PISTAS.forEach(q => {
  const p = q.p; q.pts = [];
  for (let o = 0; o + 7 < p.length; o += 6) for (let i = 0; i <= 120; i++) {
    const t = i / 120, u = 1 - t, f = j => u*u*u*p[o+j] + 3*u*u*t*p[o+2+j] + 3*u*t*t*p[o+4+j] + t*t*t*p[o+6+j];
    q.pts.push([f(0), f(1)]);
  }
});
const lienzo = $('pista'), ctx = lienzo.getContext('2d'), fondo = document.createElement('canvas');
let nPista = 0, dedo = null, pos = null, bloqLab = false, rastro = [], estrellas = [], relojLab = 0, faseLab = 0, escala = 1;
const anchoLab = () => PISTAS[nPista].ancho * NIVEL_LAB[dif].ancho;
const dentro = (x, y) => PISTAS[nPista].pts.some(q => Math.hypot(q[0] - x, q[1] - y) <= anchoLab() / 2);
function enPista(f, lado) {                      // punto a la fracción f, desplazado hacia un lado
  const p = PISTAS[nPista].pts, i = Math.round(f * (p.length - 1)), a = p[Math.max(0, i - 2)], b = p[Math.min(p.length - 1, i + 2)];
  const dx = b[0] - a[0], dy = b[1] - a[1], n = Math.hypot(dx, dy) || 1;
  return [p[i][0] - dy / n * lado, p[i][1] + dx / n * lado];
}
const bolas = () => { const n = NIVEL_LAB[dif]; return nPista < n.desde ? [] : n.bolas.map((f, i) => enPista(f, Math.sin(faseLab * 2.6 + i * 2) * anchoLab() / 2)); };
function linea(c, pts, color, w) {
  c.strokeStyle = color; c.lineWidth = w; c.lineCap = c.lineJoin = 'round';
  c.beginPath(); pts.forEach(a => c.lineTo(a[0], a[1])); c.stroke();
}
function dibujarFondo() {                        // la pista sólo se dibuja una vez por tamaño
  escala = Math.min(3, devicePixelRatio || 1) * (lienzo.clientWidth || 640) / 640;
  for (const c of [lienzo, fondo]) { c.width = Math.round(640 * escala); c.height = Math.round(300 * escala); }
  const c = fondo.getContext('2d'), q = PISTAS[nPista], w = anchoLab(); c.setTransform(escala, 0, 0, escala, 0, 0);
  linea(c, q.pts, '#38bdf8', w + 4); linea(c, q.pts, '#17233a', w);
  c.setLineDash([2, 12]); linea(c, q.pts, '#4b6489', 3); c.setLineDash([]);
  c.font = '700 12px system-ui, sans-serif'; c.textAlign = 'center'; c.textBaseline = 'middle';
  [[q.pts[0], '#22c55e', '#02040a', 'INICIO'], [q.pts[q.pts.length - 1], '#2563eb', '#fff', 'META']].forEach(([a, f, t, s]) => {
    c.fillStyle = f; c.beginPath(); c.arc(a[0], a[1], 27, 0, 7); c.fill(); c.fillStyle = t; c.fillText(s, a[0], a[1]);
  });
}
function dibujar() {
  ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.clearRect(0, 0, lienzo.width, lienzo.height); ctx.drawImage(fondo, 0, 0);
  ctx.setTransform(escala, 0, 0, escala, 0, 0);
  if (rastro.length > 1) linea(ctx, rastro, '#38e8ff', 7);
  ctx.fillStyle = '#facc15';
  for (const [x, y] of estrellas) {
    ctx.beginPath(); for (let i = 0; i < 10; i++) { const r = i % 2 ? 4.5 : 10, a = i * Math.PI / 5 - Math.PI / 2; ctx.lineTo(x + r * Math.cos(a), y + r * Math.sin(a)); } ctx.fill();
  }
  for (const [x, y] of bolas()) {
    ctx.fillStyle = '#ef444455'; ctx.beginPath(); ctx.arc(x, y, 13, 0, 7); ctx.fill();
    ctx.fillStyle = '#ef4444'; ctx.beginPath(); ctx.arc(x, y, 8, 0, 7); ctx.fill();
  }
}
const textoLab = t => mensaje(`Pista ${nPista + 1} de ${NIVEL_LAB[dif].pistas} · ${puntos} puntos. ${t}`);
function ponerEstrellas() { estrellas = [.22, .5, .8].map((f, i) => enPista(f, (i % 2 ? -1 : 1) * anchoLab() * .18)); }
function prepararPista(n) {
  nPista = n; dedo = null; bloqLab = false; rastro = []; relojLab = 0; ponerEstrellas(); dibujarFondo(); dibujar();
  barra(NIVEL_LAB[dif].limite ? 1 : 0); textoLab('Toca INICIO');
}
function chocar(texto) {
  dedo = null; bloqLab = true; dibujar();
  restarVida(() => { bloqLab = false; rastro = []; relojLab = 0; barra(NIVEL_LAB[dif].limite ? 1 : 0); textoLab(texto); });
}
JUEGOS.LABERINTO = () => {
  prepararPista(0);
  bucle = dt => {
    faseLab += dt;
    const lim = NIVEL_LAB[dif].limite;
    if (dedo !== null) {
      relojLab += dt;
      if (lim) { barra(1 - relojLab / lim); if (relojLab >= lim) return chocar('Se acabó el tiempo. Vuelve a INICIO'); }
      if (bolas().some(b => Math.hypot(b[0] - pos[0], b[1] - pos[1]) < 11)) return chocar('¡Bola roja! Vuelve a INICIO');
    }
    dibujar();
  };
};
const aLienzo = (e, c = lienzo) => { const r = c.getBoundingClientRect(); return [(e.clientX - r.left) * 640 / r.width, (e.clientY - r.top) * 300 / r.height]; };

lienzo.addEventListener('pointerdown', e => {
  e.preventDefault();
  if (terminado || bloqLab || dedo !== null) return;
  const p = aLienzo(e), i = PISTAS[nPista].pts[0];
  if (Math.hypot(p[0] - i[0], p[1] - i[1]) > 32) return;
  dedo = e.pointerId; pos = i; rastro = [i]; relojLab = 0;
  try { lienzo.setPointerCapture(dedo); } catch (_) {}
  expresion('CONCENTRADO'); enviar('nota 900 100'); textoLab('¡Avanza!');
});
lienzo.addEventListener('pointermove', e => {
  if (e.pointerId !== dedo) return;
  mirarA(e.clientX, e.clientY);
  const p = aLienzo(e), a = pos, pasos = Math.max(1, Math.ceil(Math.hypot(p[0] - a[0], p[1] - a[1]) / 4));
  const pts = PISTAS[nPista].pts, m = pts[pts.length - 1], rojas = bolas();
  for (let i = 1; i <= pasos; i++) {          // se revisa todo el tramo: un gesto rápido no puede saltarse nada
    const x = a[0] + (p[0] - a[0]) * i / pasos, y = a[1] + (p[1] - a[1]) * i / pasos;
    pos = [x, y];
    const quedan = estrellas.filter(s => Math.hypot(s[0] - x, s[1] - y) > 17);
    if (quedan.length < estrellas.length) { estrellas = quedan; puntos += 50; enviar('nota 1568 70'); textoLab('¡Estrella!'); }
    if (Math.hypot(x - m[0], y - m[1]) <= 24) {
      dedo = null; bloqLab = true; rastro.push(pos); puntos += 100; dibujar();
      if (nPista + 1 === NIVEL_LAB[dif].pistas) return terminar(true, '¡Meta alcanzada!');
      expresion('FELIZ'); enviar('nota 1320 160'); textoLab('¡Bien! Siguiente pista…');
      const sig = nPista + 1; return luego(() => { expresion('NEUTRAL'); prepararPista(sig); }, 1100);
    }
    if (rojas.some(b => Math.hypot(b[0] - x, b[1] - y) < 11)) { rastro.push(pos); return chocar('¡Bola roja! Vuelve a INICIO'); }
    if (!dentro(x, y) && Math.hypot(x - pts[0][0], y - pts[0][1]) > 34) { rastro.push(pos); return chocar('Te saliste. Vuelve a INICIO'); }
  }
  rastro.push(p);
});
for (const ev of ['pointerup', 'pointercancel']) lienzo.addEventListener(ev, e => {
  if (e.pointerId !== dedo) return;
  dedo = null; rastro = []; barra(NIVEL_LAB[dif].limite ? 1 : 0); textoLab('Soltaste el dedo. Vuelve a INICIO');
});
addEventListener('resize', () => { if (juego === 'LABERINTO') { dibujarFondo(); dibujar(); } });

// ============ 2. SIMÓN DICE ============
const NOTAS = [330, 440, 554, 659];
// paso: ms entre colores | limite: segundos para cada toque | reves: cada cuántas rondas se repite al revés
const NIVEL_SIMON = [
  { rondas: 5,  paso: 760, limite: 0, reves: 0 },
  { rondas: 8,  paso: 640, limite: 6, reves: 0 },
  { rondas: 10, paso: 520, limite: 3, reves: 4 }
];
$('pads').innerHTML = [['#4ade80','Verde','▲'],['#f87171','Rojo','■'],['#60a5fa','Azul','●'],['#fbbf24','Amarillo','◆']]
  .map(([c, n, s]) => `<button class="pad" style="--c:${c}" aria-label="${n}">${s}</button>`).join('');
let seq = [], idx = 0, bloqSimon = true, relojSimon = 0, alReves = false;
const apagado = [];

function iluminar(c, ms) {
  const p = $('pads').children[c]; p.classList.add('activo');
  const r = p.getBoundingClientRect(); mirarA(r.left + r.width / 2, r.top + r.height / 2); enviar(`simon ${c} ${NOTAS[c]} ${ms}`);
  clearTimeout(apagado[c]); apagado[c] = setTimeout(() => p.classList.remove('activo'), ms);
}
JUEGOS.SIMON = () => {
  seq = []; bloqSimon = true; mensaje('Prepárate…'); luego(() => rondaSimon(true), 1200);
  bucle = dt => {
    const lim = NIVEL_SIMON[dif].limite;
    if (!lim || bloqSimon) return;
    relojSimon += dt; barra(1 - relojSimon / lim);
    if (relojSimon >= lim) fallarSimon();
  };
};
function rondaSimon(nueva) {
  const n = NIVEL_SIMON[dif];
  bloqSimon = true; idx = 0; barra(0);
  if (nueva) seq.push(Math.floor(Math.random() * 4));   // al fallar se repite la MISMA secuencia
  alReves = n.reves > 0 && seq.length % n.reves === 0;
  expresion('CURIOSO'); mensaje(`Ronda ${seq.length} de ${n.rondas} · ${puntos} puntos. ${alReves ? '¡Ojo, al revés!' : 'Observa…'}`);
  if (alReves) hablar('¡Al revés!');
  const paso = Math.max(330, n.paso - seq.length * 22), ini = alReves ? 1100 : 350;
  seq.forEach((c, i) => luego(() => iluminar(c, paso * .6 | 0), ini + i * paso));
  luego(() => { bloqSimon = false; relojSimon = 0; expresion('NEUTRAL'); mensaje(alReves ? '¡Tu turno, al revés!' : '¡Tu turno!'); }, ini + seq.length * paso);
}
function fallarSimon() { bloqSimon = true; barra(0); restarVida(() => rondaSimon(false)); }
function tocarSimon(c) {
  if (bloqSimon || terminado) return;
  if (c !== seq[alReves ? seq.length - 1 - idx : idx]) return fallarSimon();
  iluminar(c, 220); relojSimon = 0; puntos += 10;
  if (++idx < seq.length) return;
  bloqSimon = true; puntos += 50; barra(0);
  if (seq.length >= NIVEL_SIMON[dif].rondas) return luego(() => terminar(true, '¡Superaste todas las rondas!'), 320);
  expresion('FELIZ'); mensaje(`¡Bien! ${puntos} puntos`); luego(() => rondaSimon(true), 1000);
}

// ============ 3. REFLEJOS ============
// vida y cada: [al empezar, al final] en segundos; el juego acelera de uno a otro
const NIVEL_REF = [
  { celdas: 8,  meta: 25, vida: [1.6, 1.15], cada: [1.0, .8],  bomba: .15, max: 1, cargas: 3 },
  { celdas: 8,  meta: 45, vida: [1.3, .9],   cada: [.75, .52], bomba: .25, max: 2, cargas: 2 },
  { celdas: 12, meta: 70, vida: [1.4, 1.0],  cada: [.56, .38], bomba: .32, max: 3, cargas: 1 }
];
const TIPOS = { objetivo: '⚡', bomba: '💣', estrella: '🌟', reloj: '⏰' };
let tiempo = 30, cargas = 3, combo = 0, vivas = [], proxima = 0, ultimaCelda = -1, ultimoSeg = 0;
const multi = () => combo >= 10 ? 3 : combo >= 5 ? 2 : 1;
const textoRef = () => mensaje(`${Math.ceil(tiempo)} s · ${puntos} de ${NIVEL_REF[dif].meta}${multi() > 1 ? ' · combo ×' + multi() : ''} · ${cargas} superbomba${cargas === 1 ? '' : 's'}`);
function quitar(a) { vivas = vivas.filter(x => x !== a); const c = $('celdas').children[a.i]; c.className = 'celda'; c.textContent = ''; }

JUEGOS.REFLEJOS = () => {
  const n = NIVEL_REF[dif];
  $('celdas').innerHTML = Array.from({ length: n.celdas }, (_, i) => `<button class="celda" aria-label="Celda ${i + 1}"></button>`).join('');
  alTocar($('celdas'), tocarCelda);
  tiempo = 30; cargas = n.cargas; combo = 0; vivas = []; proxima = 0; ultimaCelda = -1; barra(1);
  [3, 2, 1].forEach((k, i) => luego(() => { mensaje(`${k}… consigue ${n.meta} puntos`); enviar('nota 660 80'); }, i * 700));
  luego(() => { expresion('CONCENTRADO'); enviar('nota 1320 160'); bucle = cicloRef; }, 2100);
};
function cicloRef(dt) {
  const n = NIVEL_REF[dif], antes = Math.ceil(tiempo); tiempo -= dt; proxima -= dt;
  const av = Math.min(1, Math.max(0, 1 - tiempo / 30)), entre = r => r[0] + (r[1] - r[0]) * av;
  barra(tiempo / 30);
  for (const a of [...vivas]) if ((a.queda -= dt) <= 0) { if (a.tipo === 'objetivo') combo = 0; quitar(a); }
  if (tiempo <= 0) {
    [...vivas].forEach(quitar);
    return terminar(puntos >= n.meta, puntos >= n.meta ? '¡Meta conseguida!' : `Tiempo agotado: ${puntos} de ${n.meta}`);
  }
  if (Math.ceil(tiempo) !== antes) { textoRef(); if (antes === 11) hablar('Diez segundos.'); }
  if (proxima <= 0 && vivas.length < n.max) {
    const libres = [...$('celdas').children].map((_, i) => i).filter(i => i !== ultimaCelda && !vivas.some(a => a.i === i));
    const r = Math.random(), tipo = r < n.bomba ? 'bomba' : r < n.bomba + .07 ? 'estrella' : r < n.bomba + .12 ? 'reloj' : 'objetivo';
    const a = { i: azar(libres), tipo, queda: entre(n.vida) * (tipo === 'estrella' ? .8 : 1) };
    ultimaCelda = a.i; vivas.push(a); proxima = entre(n.cada);
    const c = $('celdas').children[a.i]; c.className = 'celda ' + tipo; c.textContent = TIPOS[tipo];
  }
}
function atrapar(a) {
  quitar(a); combo++;
  if (a.tipo === 'reloj') tiempo = Math.min(30, tiempo + 3);
  puntos += (a.tipo === 'estrella' ? 5 : 1) * multi();
  enviar(`nota ${a.tipo === 'objetivo' ? 1000 + Math.min(combo, 12) * 60 : 1760} 80`);
  if (combo === 5 || combo === 10) hablar('¡Combo por ' + multi() + '!');
}
function tocarCelda(i) {
  const a = vivas.find(x => x.i === i);
  if (terminado || !a) return;
  if (a.tipo === 'bomba') { quitar(a); combo = 0; return restarVida(textoRef); }
  atrapar(a); textoRef();
}
function superbomba() {                          // recoge todo lo bueno y elimina las bombas
  if (!cargas || !vivas.length) return;
  cargas--; [...vivas].forEach(a => a.tipo === 'bomba' ? quitar(a) : atrapar(a)); puntos += 2; enviar('nota 1400 180'); textoRef();
}

// ============ 4. PING-PONG CONTRA EL ROBOT ============
// goles para ganar | vel: velocidad de saque | tope: máxima | tuya, mia: alto de cada paleta
// robot: rapidez de mi paleta | error: cuánto fallo al calcular (px) | turbos por partido
const NIVEL_PONG = [
  { goles: 3, vel: 250, tope: 430, tuya: 96, mia: 58, robot: 130, error: 56, turbos: 3 },
  { goles: 4, vel: 330, tope: 560, tuya: 78, mia: 64, robot: 200, error: 54, turbos: 2 },
  { goles: 5, vel: 410, tope: 680, tuya: 70, mia: 70, robot: 270, error: 52, turbos: 1 }
];
const mesa = $('mesa'), mtx = mesa.getContext('2d'), X_TU = 26, X_ROBOT = 614, R = 9;
let pelota = null, tuY = 150, tuObjetivo = 150, robotY = 150, robotError = 0, goles = 0, turbos = 0, turboListo = false, estela = [];
const textoPong = t => mensaje(`${goles} de ${NIVEL_PONG[dif].goles} goles · ${puntos} puntos · ${turbos} turbo${turbos === 1 ? '' : 's'}${t ? '. ' + t : ''}`);
function medirMesa() {
  const e = Math.min(3, devicePixelRatio || 1) * (mesa.clientWidth || 640) / 640;
  mesa.width = Math.round(640 * e); mesa.height = Math.round(300 * e); mtx.setTransform(e, 0, 0, e, 0, 0);
}
function dibujarMesa() {
  const n = NIVEL_PONG[dif], c = mtx; c.clearRect(0, 0, 640, 300);
  c.setLineDash([4, 14]); linea(c, [[320, 8], [320, 292]], '#26364f', 4); c.setLineDash([]);
  c.fillStyle = '#26364f'; c.font = '800 90px system-ui, sans-serif'; c.textAlign = 'center'; c.textBaseline = 'middle';
  c.fillText(goles, 220, 154); c.fillText(3 - vidas, 420, 154);
  linea(c, [[X_TU, tuY - n.tuya / 2 + 6], [X_TU, tuY + n.tuya / 2 - 6]], turboListo ? '#fb923c' : '#38e8ff', 12);
  linea(c, [[X_ROBOT, robotY - n.mia / 2 + 6], [X_ROBOT, robotY + n.mia / 2 - 6]], '#fb7185', 12);
  estela.forEach(([x, y], i) => { c.fillStyle = `rgba(56,232,255,${.05 * i})`; c.beginPath(); c.arc(x, y, R * i / estela.length, 0, 7); c.fill(); });
  if (pelota) { c.fillStyle = pelota.turbo ? '#fb923c' : '#facc15'; c.beginPath(); c.arc(pelota.x, pelota.y, R, 0, 7); c.fill(); }
}
function sacar(lado) {                           // lado -1: hacia ti, 1: hacia el robot
  const v = NIVEL_PONG[dif].vel, a = Math.random() * .8 - .4;
  pelota = { x: 320, y: 60 + Math.random() * 180, vx: lado * v * Math.cos(a), vy: v * Math.sin(a), v, turbo: false };
  estela = []; apuntar(); expresion('CONCENTRADO'); textoPong();
}
const apuntar = () => { robotError = (Math.random() * 2 - 1) * NIVEL_PONG[dif].error; };
function rebotar(lado, y, alto) {                // cuanto más al borde golpea, más se inclina
  const n = NIVEL_PONG[dif], p = pelota, a = Math.max(-1, Math.min(1, (p.y - y) / (alto / 2))) * .95;
  p.v = Math.min(n.tope, p.v * 1.06); p.turbo = false;
  let v = p.v;
  if (lado > 0 && turboListo) { turboListo = false; p.turbo = true; v = Math.max(n.vel * 1.9, p.v * 1.5); }
  p.vx = lado * v * Math.cos(a); p.vy = v * Math.sin(a);
}
function cargarTurbo() {
  if (!turbos || turboListo) return;
  turbos--; turboListo = true; enviar('nota 1400 120'); textoPong('¡Turbo listo!');
}
function gol() {
  goles++; puntos += 100; pelota = null; estela = []; enviar('nota 1320 200');
  if (goles >= NIVEL_PONG[dif].goles) return terminar(true, '¡Me ganaste el partido!');
  expresion(goles % 2 ? 'SORPRENDIDO' : 'ENOJADO'); textoPong('¡Gol!');
  hablar(azar(['Buen tiro.', 'Admirable.', 'No lo vi venir.', 'Recalculando.']));
  luego(() => sacar(1), 1200);
}
function cicloPong(dt) {
  const n = NIVEL_PONG[dif], hacia = (y, obj, max) => y + Math.max(-max, Math.min(max, obj - y));
  const cabe = (y, alto) => Math.max(alto / 2, Math.min(300 - alto / 2, y));
  dt = Math.min(dt, .1);
  for (let queda = dt; queda > 0; queda -= .004) {      // pasos cortos: la pelota nunca atraviesa una paleta
    const h = Math.min(.004, queda), p = pelota;
    tuY = cabe(hacia(tuY, tuObjetivo, 1500 * h), n.tuya);
    robotY = cabe(hacia(robotY, p && p.vx > 0 ? p.y + robotError : 150, n.robot * (p && p.vx > 0 ? 1 : .5) * h), n.mia);
    if (!p) continue;
    p.x += p.vx * h; p.y += p.vy * h;
    if (p.y < R && p.vy < 0 || p.y > 300 - R && p.vy > 0) { p.vy = -p.vy; enviar('nota 440 30'); }
    if (p.vx < 0 && p.x <= X_TU + 6 + R && p.x > X_TU - 6 && Math.abs(p.y - tuY) <= n.tuya / 2 + R) {
      rebotar(1, tuY, n.tuya); apuntar(); puntos += 10; enviar(p.turbo ? 'nota 1760 120' : 'nota 880 50'); textoPong();
    } else if (p.vx > 0 && p.x >= X_ROBOT - 6 - R && p.x < X_ROBOT + 6 && Math.abs(p.y - robotY) <= n.mia / 2 + R) {
      rebotar(-1, robotY, n.mia); enviar('nota 660 50');
    } else if (p.x > 640 + R) { gol(); break; }
    else if (p.x < -R) { pelota = null; estela = []; restarVida(() => sacar(-1)); break; }
  }
  if (pelota) {
    estela.push([pelota.x, pelota.y]); if (estela.length > 9) estela.shift();
    const r = mesa.getBoundingClientRect(); mirarA(r.left + pelota.x * r.width / 640, r.top + pelota.y * r.height / 300);
  }
  dibujarMesa();
}
JUEGOS.PONG = () => {
  const n = NIVEL_PONG[dif];
  goles = 0; turbos = n.turbos; turboListo = false; pelota = null; estela = []; tuY = tuObjetivo = robotY = 150;
  medirMesa(); bucle = cicloPong; textoPong('Prepárate'); luego(() => sacar(-1), 1600);
};
for (const ev of ['pointerdown', 'pointermove']) mesa.addEventListener(ev, e => {
  e.preventDefault(); if (ev === 'pointerdown') try { mesa.setPointerCapture(e.pointerId); } catch (_) {}
  tuObjetivo = aLienzo(e, mesa)[1];
});
addEventListener('resize', () => { if (juego === 'PONG') { medirMesa(); dibujarMesa(); } });

// ============ ENTRADAS ============
$('btnMenu').onclick = () => abrir('MENU');
$('btnTodas').onclick = () => { todas = !todas; pintarEmociones(); };
$('btnOtraVoz').onclick = otraVoz;
$('btnVoz').onclick = () => cambiarVoz(!memoria.voz);
$('hablar').onsubmit = e => { e.preventDefault(); const t = $('orden').value; $('orden').value = ''; $('orden').blur(); ultimoToque = performance.now(); entender(t); };
document.querySelectorAll('[data-juego]').forEach(b => b.onclick = () => elegir(b.dataset.juego));
document.querySelectorAll('[data-reiniciar]').forEach(b => b.onclick = () => abrir(juego, dif));
// pointerdown responde al tocar; click con detail 0 cubre teclado y lectores de pantalla
function alTocar(cont, fn) {
  [...cont.children].forEach((e, i) => {
    e.addEventListener('pointerdown', ev => { ev.preventDefault(); fn(i); });
    e.addEventListener('click', ev => { if (ev.detail === 0) fn(i); });
  });
}
alTocar($('pads'), tocarSimon);
$('boton').onclick = botonFisico;
if (demo) addEventListener('keydown', e => { if (e.code === 'Space' && !e.repeat && !e.target.closest('button,input')) { e.preventDefault(); botonFisico(); } });

pintarVidas(); requestAnimationFrame(cuadro);
pintarRecords(); pintarVoz(); pintarEmociones(); expresion('DORMIDO');
decir('Zzz… Toque la pantalla para despertarme', [['Despertar', saludar]], null, false);
if (demo) enviar('menu'); else conectar();
}
</script>
</body>
</html>
)rawliteral";

// ================= CONFIGURACIÓN =================
const char* NOMBRE_RED_WIFI = "Arcade_RGB_ESP32";
const char* CLAVE_WIFI      = "CambiaEstaClave"; // pon la tuya antes de subirlo a la placa: mínimo 8 caracteres

const int PIN_ROJO         = 25;
const int PIN_VERDE        = 26;
const int PIN_AZUL         = 27;
const int PIN_BUZZER       = 13;
const int PIN_BOTON_ARCADE = 14;

const bool LED_ANODO_COMUN = false;           // true si la pata larga va a 3.3V
// Balance de blancos (0-255): baja el canal que domine en tu LED.
const int GANANCIA_R = 255, GANANCIA_G = 255, GANANCIA_B = 255;

// Canales PWM fijos. El buzzer usa un temporizador distinto al del LED:
// si lo compartieran, cada nota cambiaría el brillo del color.
const int CANAL_R = 0, CANAL_G = 1, CANAL_B = 2, CANAL_BUZZER = 6;

const unsigned long MS_REBOTE       = 25;
const unsigned long MS_SIN_CONEXION = 6000;   // la página manda "ping" cada 1.5 s

// ================= TIPOS =================
struct Color { uint8_t r, g, b; };
struct Nota  { uint16_t hz, ms; };            // hz = 0 es silencio
struct Orden { char texto[32]; };
enum Efecto { ESPERA, FIJO, ARCOIRIS, PULSO };

const int MAX_NOTAS = 12;
struct Emocion { Efecto efecto; Color color; int n; Nota notas[MAX_NOTAS]; };

const Color CIAN = {0, 220, 255}, ROJO = {255, 0, 0}, APAGADO = {0, 0, 0};
const Color COLOR_VIDAS[4] = {{255, 0, 0}, {255, 45, 0}, {255, 160, 0}, {0, 255, 0}};
const Color COLOR_SIMON[4] = {{0, 255, 0}, {255, 0, 0}, {0, 80, 255}, {255, 180, 0}};

// Mismo orden que EMOCIONES en la página. Cambia aquí colores y melodías a tu gusto.
const Emocion EMOCIONES[8] = {
  /* Feliz       */ {FIJO,     {0, 255, 120},  3, {{784, 90}, {988, 90}, {1175, 160}}},
  /* Emocionado  */ {PULSO,    {255, 180, 0},  6, {{784, 70}, {988, 70}, {1175, 70}, {1568, 70}, {1175, 70}, {1568, 180}}},
  /* Cariñoso    */ {PULSO,    {255, 20, 60},  3, {{659, 180}, {784, 180}, {1047, 320}}},
  /* Curioso     */ {FIJO,     {0, 220, 255},  3, {{587, 120}, {0, 60}, {880, 200}}},
  /* Dormilón    */ {PULSO,    {30, 40, 160},  3, {{392, 300}, {330, 300}, {262, 500}}},
  /* Enojado     */ {FIJO,     {255, 0, 0},    5, {{185, 140}, {0, 40}, {185, 140}, {0, 40}, {147, 350}}},
  /* Sorprendido */ {FIJO,     {255, 110, 0},  3, {{523, 60}, {1047, 60}, {1760, 220}}},
  /* A bailar    */ {ARCOIRIS, {0, 0, 0},     12, {{523, 180}, {659, 180}, {784, 180}, {659, 180}, {880, 180}, {784, 360},
                                                  {587, 180}, {698, 180}, {880, 180}, {698, 180}, {1047, 180}, {1047, 360}}},
};

// ================= ESTADO =================
QueueHandle_t  colaOrdenes = NULL;
httpd_handle_t servidor    = NULL;
DNSServer      dns;

Efecto efecto = ESPERA;
Color  colorBase = CIAN;
Color  colorDestello = APAGADO;
unsigned long inicioDestello = 0, msDestello = 0;
unsigned long inicioVoz = 0, msVoz = 0;       // el LED vibra mientras el robot habla
unsigned long ultimoMensaje = 0;

Nota melodia[MAX_NOTAS];
int  numNotas = 0, notaActual = 0;
unsigned long inicioNota = 0;

// ================= PWM (núcleo 2.x y 3.x) =================
void pwmIniciar(int pin, int canal, int hz, int bits) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pin, hz, bits, canal);
#else
  ledcSetup(canal, hz, bits);
  ledcAttachPin(pin, canal);
#endif
}

void pwmEscribir(int pin, int canal, uint32_t valor) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, valor);
#else
  ledcWrite(canal, valor);
#endif
}

void buzzerTono(uint32_t hz) {                // 0 = pin en LOW: transistor cortado
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, hz);
#else
  ledcWriteTone(CANAL_BUZZER, hz);
#endif
}

// ================= LED =================
void ponerColor(Color c, uint8_t brillo) {
  int r = c.r * brillo / 255 * GANANCIA_R / 255;
  int g = c.g * brillo / 255 * GANANCIA_G / 255;
  int b = c.b * brillo / 255 * GANANCIA_B / 255;
  if (LED_ANODO_COMUN) { r = 255 - r; g = 255 - g; b = 255 - b; }
  pwmEscribir(PIN_ROJO, CANAL_R, r);
  pwmEscribir(PIN_VERDE, CANAL_G, g);
  pwmEscribir(PIN_AZUL, CANAL_B, b);
}

Color rueda(uint8_t h) {                      // arcoíris continuo 0-255
  if (h < 85)  return Color{(uint8_t)(255 - h * 3), (uint8_t)(h * 3), 0};
  if (h < 170) { h -= 85; return Color{0, (uint8_t)(255 - h * 3), (uint8_t)(h * 3)}; }
  h -= 170;    return Color{(uint8_t)(h * 3), 0, (uint8_t)(255 - h * 3)};
}

uint8_t respiracion(unsigned long periodo) {  // brillo 40-255
  float f = (1.0f + sinf(millis() % periodo * TWO_PI / periodo)) / 2;
  return 40 + (uint8_t)(215 * f * f);
}

void fijarEfecto(Efecto e, Color c) {
  efecto = e; colorBase = c; msDestello = 0;
}

void destello(Color c, unsigned long ms) {
  colorDestello = c; inicioDestello = millis(); msDestello = ms;
}

uint8_t brilloVoz() {
  if (msVoz && millis() - inicioVoz >= msVoz) msVoz = 0;
  return msVoz ? 70 + (uint8_t)(185 * fabsf(sinf(millis() / 95.0f) * sinf(millis() / 230.0f + 1))) : 255;
}

void actualizarLed() {
  static unsigned long ultimo = 0;
  if (millis() - ultimo < 10) return;
  ultimo = millis();

  if (msDestello) {
    if (millis() - inicioDestello < msDestello) { ponerColor(colorDestello, 255); return; }
    msDestello = 0;
  }
  switch (efecto) {
    case ESPERA:   ponerColor(CIAN, respiracion(3000)); break;
    case FIJO:     ponerColor(colorBase, brilloVoz()); break;
    case ARCOIRIS: ponerColor(rueda(millis() / 7), 255); break;
    case PULSO:    ponerColor(colorBase, respiracion(1800)); break;
  }
}

// ================= SONIDO SIN delay() =================
void tocar(const Nota* notas, int n) {
  numNotas = min(n, MAX_NOTAS);
  memcpy(melodia, notas, numNotas * sizeof(Nota));
  notaActual = 0;
  inicioNota = millis();
  buzzerTono(numNotas ? melodia[0].hz : 0);
}

void tocarNota(int hz, int ms) {
  Nota n = {(uint16_t)constrain(hz, 60, 5000), (uint16_t)constrain(ms, 10, 2000)};
  tocar(&n, 1);
}

void actualizarSonido() {
  if (notaActual >= numNotas || millis() - inicioNota < melodia[notaActual].ms) return;
  notaActual++;
  inicioNota = millis();
  buzzerTono(notaActual < numNotas ? melodia[notaActual].hz : 0);
}

// ================= ÓRDENES DE LA PÁGINA =================
void ejecutar(const char* t) {
  static const Nota FANFARRIA[] = {{523, 140}, {0, 20}, {659, 140}, {784, 140}, {1047, 320}};
  static const Nota LAMENTO[]   = {{350, 250}, {0, 20}, {200, 500}};
  int a = 0, b = 0, c = 0;
  ultimoMensaje = millis();

  if (!strcmp(t, "ping")) {
    if (efecto == ESPERA) fijarEfecto(FIJO, CIAN);
  } else if (!strcmp(t, "menu")) {
    fijarEfecto(FIJO, CIAN);
  } else if (!strcmp(t, "inicio")) {
    fijarEfecto(FIJO, COLOR_VIDAS[3]);
    tocarNota(880, 120);
  } else if (sscanf(t, "vidas %d", &a) == 1) {
    fijarEfecto(FIJO, COLOR_VIDAS[constrain(a, 0, 3)]);
  } else if (sscanf(t, "error %d", &a) == 1) {
    fijarEfecto(FIJO, COLOR_VIDAS[constrain(a, 0, 3)]);
    destello(ROJO, 350);
    tocarNota(220, 350);
  } else if (!strcmp(t, "perder")) {
    fijarEfecto(PULSO, ROJO);
    tocar(LAMENTO, 3);
  } else if (!strcmp(t, "ganar")) {
    fijarEfecto(ARCOIRIS, CIAN);
    tocar(FANFARRIA, 5);
  } else if (sscanf(t, "emo %d", &a) == 1) {
    const Emocion& e = EMOCIONES[constrain(a, 0, 7)];
    fijarEfecto(e.efecto, e.color);
    tocar(e.notas, e.n);
  } else if (sscanf(t, "hablar %d", &a) == 1) {
    inicioVoz = millis();
    msVoz = constrain(a, 0, 15000);
  } else if (sscanf(t, "nota %d %d", &a, &b) == 2) {
    tocarNota(a, b);
  } else if (sscanf(t, "simon %d %d %d", &a, &b, &c) == 3) {
    fijarEfecto(FIJO, APAGADO);               // se apaga entre colores: dos iguales seguidos se distinguen
    destello(COLOR_SIMON[constrain(a, 0, 3)], constrain(c, 10, 2000));
    tocarNota(b, c);
  }
}

// ================= SERVIDOR (tarea httpd) =================
esp_err_t rutaInicio(httpd_req_t* req) {
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, PAGINA_HTML, HTTPD_RESP_USE_STRLEN);
}

// iOS pregunta esto al conectarse. Con "Success" no abandona una red sin internet.
esp_err_t rutaApple(httpd_req_t* req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_sendstr(req, "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
}

esp_err_t rutaAndroid(httpd_req_t* req) {
  httpd_resp_set_status(req, "204 No Content");
  return httpd_resp_send(req, NULL, 0);
}

esp_err_t rutaWs(httpd_req_t* req) {
  if (req->method == HTTP_GET) return ESP_OK;          // apertura del WebSocket

  Orden orden = {};
  httpd_ws_frame_t trama = {};
  esp_err_t e = httpd_ws_recv_frame(req, &trama, 0);   // primero sólo la longitud
  if (e != ESP_OK) return e;
  if (trama.len >= sizeof(orden.texto)) return ESP_FAIL;
  trama.payload = (uint8_t*)orden.texto;
  if (trama.len && (e = httpd_ws_recv_frame(req, &trama, trama.len)) != ESP_OK) return e;
  if (trama.type != HTTPD_WS_TYPE_TEXT) return ESP_OK;

  xQueueSend(colaOrdenes, &orden, 0);
  if (strcmp(orden.texto, "ping")) return ESP_OK;
  httpd_ws_frame_t r = {};
  r.final = true; r.type = HTTPD_WS_TYPE_TEXT; r.payload = (uint8_t*)"pong"; r.len = 4;
  return httpd_ws_send_frame(req, &r);
}

void difundirBoton(void*) {                            // la ejecuta la tarea httpd
  int fds[16];
  size_t n = 16;
  if (httpd_get_client_list(servidor, &n, fds) != ESP_OK) return;
  httpd_ws_frame_t f = {};
  f.final = true; f.type = HTTPD_WS_TYPE_TEXT; f.payload = (uint8_t*)"boton"; f.len = 5;
  for (size_t i = 0; i < n; i++)
    if (httpd_ws_get_fd_info(servidor, fds[i]) == HTTPD_WS_CLIENT_WEBSOCKET)
      httpd_ws_send_frame_async(servidor, fds[i], &f);
}

void ruta(const char* uri, esp_err_t (*fn)(httpd_req_t*), bool esWs) {
  httpd_uri_t u = {};
  u.uri = uri; u.method = HTTP_GET; u.handler = fn; u.is_websocket = esWs;
  httpd_register_uri_handler(servidor, &u);
}

bool iniciarServidor() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.lru_purge_enable = true;                         // Safari abre conexiones de más: recicla la más vieja
  cfg.stack_size = 6144;
  if (httpd_start(&servidor, &cfg) != ESP_OK) return false;
  ruta("/", rutaInicio, false);
  ruta("/ws", rutaWs, true);
  ruta("/hotspot-detect.html", rutaApple, false);
  ruta("/library/test/success.html", rutaApple, false);
  ruta("/generate_204", rutaAndroid, false);
  return true;
}

// ================= BOTÓN: un aviso por pulsación =================
void actualizarBoton() {
  static bool estable = HIGH, anterior = HIGH;
  static unsigned long cambio = 0;
  bool lectura = digitalRead(PIN_BOTON_ARCADE);
  if (lectura != anterior) { anterior = lectura; cambio = millis(); }
  if (lectura == estable || millis() - cambio < MS_REBOTE) return;
  estable = lectura;
  if (estable == LOW) httpd_queue_work(servidor, difundirBoton, NULL);
}

// ================= ARRANQUE =================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTON_ARCADE, INPUT_PULLUP);
  pwmIniciar(PIN_ROJO, CANAL_R, 5000, 8);
  pwmIniciar(PIN_VERDE, CANAL_G, 5000, 8);
  pwmIniciar(PIN_AZUL, CANAL_B, 5000, 8);
  pwmIniciar(PIN_BUZZER, CANAL_BUZZER, 2000, 10);
  buzzerTono(0);

  // Autoprueba: debe verse ROJO, VERDE, AZUL y oírse un pitido. Si no, revisa el cableado.
  const Color prueba[] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
  for (const Color& c : prueba) { ponerColor(c, 255); delay(250); }
  buzzerTono(1000); delay(80); buzzerTono(0);

  colaOrdenes = xQueueCreate(16, sizeof(Orden));
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(NOMBRE_RED_WIFI, CLAVE_WIFI, 6, 0, 2);
  WiFi.setSleep(false);
  dns.start(53, "*", WiFi.softAPIP());
  if (!ok || !colaOrdenes || !iniciarServidor()) {
    Serial.println("ERROR: no arranco el Wi-Fi o el servidor. Reinicio en 5 s.");
    ponerColor(ROJO, 255);
    delay(5000);
    ESP.restart();
  }
  Serial.printf("Red: %s   Abre: http://%s\n", NOMBRE_RED_WIFI, WiFi.softAPIP().toString().c_str());
}

void loop() {
  Orden orden;
  while (xQueueReceive(colaOrdenes, &orden, 0) == pdTRUE) ejecutar(orden.texto);

  if (efecto != ESPERA && millis() - ultimoMensaje > MS_SIN_CONEXION) fijarEfecto(ESPERA, CIAN);

  dns.processNextRequest();
  actualizarBoton();
  actualizarSonido();
  actualizarLed();
  delay(1);
}
