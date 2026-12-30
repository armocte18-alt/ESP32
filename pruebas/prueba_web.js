// Finge un ESP32 (HTTP + WebSocket) y juega de verdad en Chromium táctil.
const http = require('http'), crypto = require('crypto'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');
const html = fs.readFileSync(path.join(__dirname, '../web/index.html'));
const out = process.argv[2] || '/tmp';
// Uso: node prueba_web.js CARPETA_FOTOS [1|2|3]   (sin número: todo)
const parte = n => !process.argv[3] || process.argv[3] == n;
let log = [], socks = new Set(), fallos = 0;
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(html); });
const trama = s => Buffer.concat([Buffer.from([0x81, s.length]), Buffer.from(s)]);
srv.on('upgrade', (q, s) => {
  const k = crypto.createHash('sha1').update(q.headers['sec-websocket-key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  s.write('HTTP/1.1 101 X\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ' + k + '\r\n\r\n'); socks.add(s);
  s.on('error', () => {}); s.on('close', () => socks.delete(s));
  s.on('data', d => { while (d.length >= 6) { const n = d[1] & 127, m = d.subarray(2, 6), p = Buffer.from(d.subarray(6, 6 + n)); p.forEach((b, i) => p[i] = b ^ m[i % 4]);
    if ((d[0] & 15) === 1) { const t = p.toString(); if (t === 'ping') s.write(trama('pong')); else log.push(t); } d = d.subarray(6 + n); } });
});
const boton = () => socks.forEach(s => s.write(trama('boton')));
const ok = (c, t) => { console.log((c ? 'OK    ' : 'FALLA ') + t); if (!c) fallos++; };
const esperar = ms => new Promise(r => setTimeout(r, ms));
(async () => {
  await new Promise(r => srv.listen(0, r)); const url = 'http://localhost:' + srv.address().port;
  const b = await chromium.launch(), errores = [];
  const c = await b.newContext({ viewport: { width: 1180, height: 820 }, hasTouch: true });
  const p = await c.newPage(); p.on('pageerror', e => errores.push(e.message));
  await p.goto(url); await esperar(500);
  const foto = n => p.screenshot({ path: `${out}/${n}.png` });
  const msg = () => p.locator('.vista.activa .msg').textContent();
  const vidas = async () => 3 - await p.locator('.vidas .perdida').count();
  ok(log[0] === 'menu', 'conecta y anuncia menú'); await foto('menu');

  if (parte(1)) {
  // ---- Pulso táctil: dedo real por CDP
  const cdp = await c.newCDPSession(p);
  const toque = async (type, x, y) => { const r = await p.locator('#pista').boundingBox();
    await cdp.send('Input.dispatchTouchEvent', { type, touchPoints: type === 'touchEnd' ? [] : [{ x: r.x + x * r.width / 640, y: r.y + y * r.height / 300 }] }); };
  const src = html.toString(), pistas = eval(src.match(/const PISTAS = (\[[\s\S]*?\n\]);/)[1]);
  const camino = q => { const a = []; for (const o of [0, 6]) for (let i = 0; i <= 40; i++) { const t = i / 40, u = 1 - t, f = j => u*u*u*q.p[o+j]+3*u*u*t*q.p[o+2+j]+3*u*t*t*q.p[o+4+j]+t*t*t*q.p[o+6+j]; a.push([f(0), f(1)]); } return a; };
  await p.locator('[data-juego=LABERINTO]').tap(); await esperar(200);
  const c0 = camino(pistas[0]);
  await toque('touchStart', ...c0[0]); for (let i = 1; i < 20; i++) await toque('touchMove', ...c0[i]);
  await esperar(150); await foto('pulso'); await toque('touchEnd');
  ok(/Soltaste/.test(await msg()) && await vidas() === 3, 'soltar el dedo devuelve a INICIO sin perder vida');
  await toque('touchStart', 480, 150); await toque('touchMove', ...c0[81]); await toque('touchEnd');
  ok(!log.includes('ganar') && !/Bien/.test(await msg()), 'no se puede levantar el dedo y tocar META');
  await toque('touchStart', ...c0[0]); await toque('touchMove', ...c0[81]); await toque('touchEnd');
  ok(await vidas() === 2 && log.includes('error 2'), 'un salto rápido INICIO→META cuesta una vida');
  await esperar(1050);
  for (let n = 0; n < 3; n++) { const q = camino(pistas[n]); await toque('touchStart', ...q[0]); for (const a of q) await toque('touchMove', ...a); await toque('touchEnd'); await esperar(1250); }
  ok(log.at(-1) === 'ganar', 'las 3 pistas se pueden completar'); await foto('feliz');
  log = []; boton(); await esperar(200); ok(log[0] === 'inicio' && await vidas() === 3, 'el botón físico reinicia al terminar');

  }
  if (parte(2)) {
  // ---- Emociones
  log = []; const chips = p.locator('#emociones button');
  for (let i = 0; i < 8; i++) { await chips.nth(i).tap(); await esperar(600); await p.locator('.visor').screenshot({ path: `${out}/emo${i}.png` }); }
  ok(log.filter(x => x.startsWith('emo')).join() === [0,1,2,3,4,5,6,7].map(i => 'emo ' + i).join(), 'las 8 emociones se envían al ESP32');
  log = []; boton(); await esperar(200); ok(log[0] === 'emo 0', 'el botón físico pasa a la siguiente emoción');
  await esperar(3100); ok(log.at(-1) === 'menu', 'tras la emoción vuelve al reposo');
  await p.locator('#cara').tap(); await esperar(150); ok(log.at(-1) === 'emo 2', 'acariciar la cara la pone cariñosa'); log = [];
  // ---- Simón
  await p.locator('#btnMenu').tap(); log = []; await p.locator('[data-juego=SIMON]').tap();
  let previa = null;
  for (let n = 1; n <= 5; n++) {
    await p.waitForFunction(() => /turno/.test(document.querySelector('#vSIMON .msg').textContent));
    let s = log.filter(x => x.startsWith('simon')).slice(-n).map(x => +x.split(' ')[1]);
    if (n === 3 && !previa) { previa = s.join(); await p.locator('.pad').nth((s[0] + 1) % 4).tap(); await foto('susto'); await esperar(300);
      await p.waitForFunction(() => /turno/.test(document.querySelector('#vSIMON .msg').textContent));
      s = log.filter(x => x.startsWith('simon')).slice(-n).map(x => +x.split(' ')[1]); ok(s.join() === previa, 'al fallar se repite la misma secuencia'); }
    if (n === 4) await foto('simon');
    for (const k of s) { await p.locator('.pad').nth(k).tap(); await esperar(60); }
    if (n < 5) await p.waitForFunction(() => !/turno/.test(document.querySelector('#vSIMON .msg').textContent));
  }
  await esperar(450); ok(log.at(-1) === 'ganar', 'Simón: 5 niveles superados');
  await p.locator('#btnMenu').tap(); await p.locator('[data-juego=SIMON]').tap(); await esperar(700); await p.locator('#btnMenu').tap(); log = []; await esperar(2500);
  ok(log.length === 0, 'al volver al menú no quedan temporizadores vivos');

  }
  if (parte(3)) {
  // ---- Reflejos
  await p.locator('[data-juego=REFLEJOS]').tap(); await p.waitForSelector('.celda.objetivo'); await foto('reflejos');
  for (let i = 0; i < 12; i++) { boton(); await esperar(700); }
  ok(/ 6 de 15/.test(' ' + (await msg()).split('·')[1]), 'superbomba limitada a 3 usos: ' + await msg());
  const fin = Date.now() + 40000;
  while (Date.now() < fin && !/Ganaste|agotado|perdido/.test(await msg())) { const t = p.locator('.celda.bomba'); if (await t.count()) await t.first().tap({ timeout: 300 }).catch(() => {}); await esperar(60); }
  await esperar(500); await foto('triste'); ok(log.at(-1) === 'perder' && /perdido|agotado/.test(await msg()), 'Reflejos termina en derrota: ' + await msg());

  // ---- Reconexión
  log = []; socks.forEach(s => s.destroy()); await esperar(3500);
  ok(await p.locator('#estado').textContent() === 'Conectado' && log.length === 1, 'se reconecta sola y reenvía el estado: ' + log);

  }
  if (parte(1)) {
  for (const [n, w, h] of [['movil', 390, 844], ['ipad_vertical', 820, 1180], ['movil_h', 844, 390], ['estrecho', 320, 568]]) {
    await p.setViewportSize({ width: w, height: h });
    for (const j of ['MENU', 'LABERINTO', 'SIMON', 'REFLEJOS']) { await p.locator('#btnMenu').tap(); if (j !== 'MENU') await p.locator(`[data-juego=${j}]`).tap();
      const s = await p.evaluate(() => document.documentElement.scrollWidth - innerWidth); if (s > 0) ok(false, `${n}/${j} desborda ${s}px`); await esperar(150); if (n !== 'estrecho') await foto(n + '_' + j); }
  }
  // ---- Demo (sin ESP32)
  const d = await c.newPage(); d.on('pageerror', e => errores.push(e.message));
  await d.goto('file://' + path.join(__dirname, '../web/index.html')); await d.locator('[data-juego=SIMON]').tap(); await d.locator('#boton').tap(); await esperar(300);
  ok(await d.locator('.demo').isVisible(), 'modo demo activo'); await d.screenshot({ path: out + '/demo.png' });
  }
  ok(!errores.length, 'sin errores de JavaScript ' + errores);
  await b.close(); srv.close(); socks.forEach(s => s.destroy()); process.exit(fallos ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
