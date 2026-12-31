// Finge un ESP32 (HTTP + WebSocket) y juega de verdad en Chromium táctil.
// Uso: node prueba_web.js CARPETA_FOTOS [1|2|3|4|5]   (sin número: todo)
const http = require('http'), crypto = require('crypto'), fs = require('fs'), path = require('path'), os = require('os');
const { chromium } = require('playwright');
const html = fs.readFileSync(path.join(__dirname, '../web/index.html'));
const out = process.argv[2] || os.tmpdir(), parte = n => !process.argv[3] || process.argv[3] == n;
let log = [], socks = new Set(), fallos = 0;
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(html); });
const trama = s => Buffer.concat([Buffer.from([0x81, s.length]), Buffer.from(s)]);
srv.on('upgrade', (q, s) => {
  const k = crypto.createHash('sha1').update(q.headers['sec-websocket-key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  s.write('HTTP/1.1 101 X\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ' + k + '\r\n\r\n'); socks.add(s);
  s.on('error', () => {}); s.on('close', () => socks.delete(s));
  s.on('data', d => { while (d.length >= 6) { const n = d[1] & 127, m = d.subarray(2, 6), p = Buffer.from(d.subarray(6, 6 + n)); p.forEach((b, i) => p[i] = b ^ m[i % 4]);
    if ((d[0] & 15) === 1) { const t = p.toString(); if (t.length > 31) { console.log('FALLA orden demasiado larga ' + t); fallos++; } if (t === 'ping') s.write(trama('pong')); else if (!t.startsWith('hablar')) log.push(t); else voz.push(t); } d = d.subarray(6 + n); } });
});
let voz = [];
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
  const msg = () => p.locator('.vista.activa .msg').textContent(), dice = () => p.locator('#dice').textContent();
  const vidas = async () => 3 - await p.locator('.vidas .perdida').count();
  const activa = () => p.locator('.vista.activa').getAttribute('id');
  const orden = async t => { await p.locator('#orden').fill(t); await p.locator('#orden').press('Enter'); await esperar(60); };
  const menu = async () => { await p.locator('#btnMenu').tap(); await esperar(60); };
  const jugar = async t => { await menu(); log = []; await orden(t); };
  const turno = () => p.waitForFunction(() => /turno/i.test(document.querySelector('#vSIMON .msg').textContent));
  const simon = n => log.filter(x => x.startsWith('simon')).slice(-n).map(x => +x.split(' ')[1]);
  ok(log[0] === 'menu' && /despertarme/.test(await dice()), 'arranca dormido y conectado'); await foto('dormido');
  await p.locator('#opciones .btn').first().tap(); await esperar(150);
  ok(/Qué desea jugar/.test(await dice()) && voz.length > 0, 'al tocarlo saluda y pregunta: ' + await dice()); await esperar(300); await foto('menu');

  if (parte(1)) {
    // ---- Pulso táctil
    const cdp = await c.newCDPSession(p);
    const toque = async (type, x, y) => { const r = await p.locator('#pista').boundingBox();
      await cdp.send('Input.dispatchTouchEvent', { type, touchPoints: type === 'touchEnd' ? [] : [{ x: r.x + x * r.width / 640, y: r.y + y * r.height / 300 }] }); };
    const pistas = eval(html.toString().match(/const PISTAS = (\[[\s\S]*?\n\]);/)[1]);
    const camino = q => { const a = []; for (let o = 0; o + 7 < q.p.length; o += 6) for (let i = 0; i <= 40; i++) { const t = i / 40, u = 1 - t, f = j => u*u*u*q.p[o+j]+3*u*u*t*q.p[o+2+j]+3*u*t*t*q.p[o+4+j]+t*t*t*q.p[o+6+j]; a.push([f(0), f(1)]); } return a; };
    await jugar('pulso fácil'); const c0 = camino(pistas[0]);
    await toque('touchStart', ...c0[0]); for (let i = 1; i < 30; i++) await toque('touchMove', ...c0[i]); await esperar(100); await foto('pulso');
    ok(log.includes('nota 1568 70'), 'recoge estrellas'); await toque('touchEnd');
    ok(/Soltaste/.test(await msg()) && await vidas() === 3, 'soltar no quita vida');
    await toque('touchStart', 480, 150); await toque('touchMove', ...c0[81]); await toque('touchEnd'); ok(!/Bien/.test(await msg()), 'no se puede tocar META directamente');
    await toque('touchStart', ...c0[0]); await toque('touchMove', ...c0[81]); await toque('touchEnd'); ok(await vidas() === 2, 'un salto rápido cuesta una vida'); await esperar(1050);
    for (let n = 0; n < 3; n++) { const q = camino(pistas[n]); await toque('touchStart', ...q[0]); for (const a of q) await toque('touchMove', ...a); await toque('touchEnd'); await esperar(1250); }
    ok(log.at(-1) === 'ganar' && /normal/.test(await dice()), 'gana y propone subir: ' + await dice()); await foto('final');
    log = []; boton(); await esperar(200); ok(log[0] === 'inicio' && /de 4/.test(await msg()), 'el botón físico acepta la propuesta (normal)');
      await jugar('pulso difícil'); await foto('dificil');
    const q0 = camino(pistas[0]), medio = q0[Math.round(.35 * (q0.length - 1))];
    await toque('touchStart', ...q0[0]); for (const a of q0.slice(1, 29)) await toque('touchMove', ...a); await toque('touchMove', ...medio); await esperar(2600);
    ok(await vidas() < 3, 'la bola roja quita vida: ' + await msg()); await toque('touchEnd');
    for (const [n, q] of pistas.entries()) { const m = camino(q), w = q.ancho * (n < 3 ? 1.25 : 1) / 2; ok(m.every(a => a[1] - w > -4 && a[1] + w < 304), `la pista ${n + 1} cabe en pantalla`); }
  }
  if (parte(2)) {
    // ---- Simón
    await jugar('quiero jugar Simón en fácil'); let previa = null;
    for (let n = 1; n <= 5; n++) {
      await turno(); let s = simon(n);
      if (n === 3 && !previa) { previa = s.join(); await p.locator('.pad').nth((s[0] + 1) % 4).tap(); await esperar(300); await turno(); s = simon(n); ok(s.join() === previa, 'al fallar se repite la misma secuencia'); await foto('simon'); }
      for (const k of s) { await p.locator('.pad').nth(k).tap(); await esperar(60); }
      if (n < 5) await p.waitForFunction(() => !/turno/i.test(document.querySelector('#vSIMON .msg').textContent));
    }
    await esperar(450); ok(log.at(-1) === 'ganar', 'Simón fácil superado');
    ok(/fácil \d+/.test(await p.locator('[data-juego=SIMON] em').textContent()), 'guarda el récord: ' + await p.locator('[data-juego=SIMON] em').textContent());
    await jugar('simon dificil');
    for (let n = 1; n <= 4; n++) { await turno(); const s = simon(n); if (n === 4) { ok(/al revés/.test(await msg()), 'ronda 4 al revés'); s.reverse(); }
      for (const k of s) { await p.locator('.pad').nth(k).tap(); await esperar(50); } await esperar(150); }
    ok(await vidas() === 3 && /Bien/.test(await msg()), 'la ronda al revés se valida bien');
    await turno(); await esperar(3300); ok(await vidas() === 2, 'agotar el tiempo quita una vida');
    await menu(); log = []; await esperar(2500); ok(!log.length, 'al salir no quedan temporizadores');
  }
  if (parte(3)) {
    // ---- Reflejos: juega de verdad los tres niveles a la vez, en páginas separadas
    const robot = async (nivel, bueno) => {
      const q = await (await b.newContext({ viewport: { width: 1180, height: 820 }, hasTouch: true })).newPage(); q.on('pageerror', e => errores.push(e.message));
      await q.goto('file://' + path.join(__dirname, '../web/index.html')); await q.locator('#opciones .btn').first().tap();
      await q.locator('#orden').fill('reflejos ' + nivel); await q.locator('#orden').press('Enter');
      await q.evaluate(([bueno]) => { window.max = 0; setInterval(() => { const c = [...document.querySelectorAll('.celda')], v = c.filter(e => e.textContent); window.max = Math.max(window.max, v.length);
        for (const e of v) if (bueno === (e.textContent !== '💣')) { if (!e.t) e.t = Date.now(); else if (Date.now() - e.t > 330) { e.t = 0; e.dispatchEvent(new PointerEvent('pointerdown', { bubbles: true, cancelable: true })); } } else e.t = 0; }, 30); }, [bueno]);
      await esperar(9000); await q.screenshot({ path: `${out}/reflejos_${nivel}.png` });
      await q.waitForFunction(() => !document.querySelector('#jarvis').hidden, null, { timeout: 75000 });
      return { dice: await q.locator('#dice').textContent(), msg: await q.locator('#vREFLEJOS .msg').textContent(), max: await q.evaluate(() => window.max), nota: await q.evaluate(() => JSON.parse(localStorage.eilik).juegos.REFLEJOS) };
    };
    const [f, n, d, m] = await Promise.all([robot('facil', true), robot('normal', true), robot('dificil', true), robot('dificil', false)]);
    ok(/conseguida/.test(f.msg) && f.max === 1, 'fácil se gana con reacción de 0,33 s: ' + f.dice);
    ok(/conseguida/.test(n.msg) && n.max === 2, 'normal se gana: ' + n.dice);
    ok(/conseguida/.test(d.msg) && d.max === 3, 'difícil se gana: ' + d.dice);
    ok(/sin vidas/.test(m.msg), 'tocar bombas hace perder: ' + m.dice);
    await jugar('reflejos normal'); await p.waitForSelector('.celda.objetivo'); boton(); await esperar(200); ok(/1 superbomba\b/.test(await msg()), 'superbomba con el botón: ' + await msg());
  }
  if (parte(4)) {
    // ---- Conversación
    const prueba = async (t, r, vista) => { await menu(); await orden(t); const d = await dice(), v = await activa(); ok(r.test(d) && (!vista || v === vista), `«${t}» → ${vista || d}`); };
    await prueba('Me llamo José', /José/); await prueba('¿Cómo se juega Simón?', /secuencia/); await prueba('quiero jugar', /Qué desea jugar/);
    await prueba('cuéntame un chiste', /\?.+/); await prueba('mis récords', /Reflejos/); await prueba('asdfgh', /no le he entendido/); await prueba('¡BAILA!', /baile/);
    await prueba('algo de memoria', /dificultad/); await orden('difícil'); ok(await activa() === 'vSIMON', 'pregunta dificultad y la entiende después');
    await prueba('en normal', /Qué juego/); await orden('reflejos'); ok(await activa() === 'vREFLEJOS', 'también al revés: primero dificultad y luego juego');
    await prueba('sorpréndeme', /./); ok(await activa() !== 'vMENU', 'elige por ti');
    await menu(); boton(); await esperar(150); ok(/dificultad/.test(await dice()), 'botón físico: elige juego'); boton(); await esperar(200); ok(await activa() !== 'vMENU', 'botón físico: elige dificultad y empieza');
    await menu(); await p.locator('#btnVoz').tap(); voz = []; await menu(); await esperar(150); ok(!voz.length, 'en silencio no habla');
    await p.reload(); await esperar(400); await p.locator('#dice').tap(); await esperar(100); ok(/José/.test(await dice()), 'recuerda tu nombre: ' + await dice());
    log = []; const chips = p.locator('#emociones button'); for (let i = 0; i < 8; i++) { await chips.nth(i).tap(); await esperar(120); }
    ok(log.filter(x => x.startsWith('emo')).length === 8, 'las 8 emociones llegan al ESP32');
    await prueba('pon cara de mareado', /mareado/); await prueba('Jarvis', /a su servicio/); await prueba('estoy aburrido', /aburrido/);
    // voces como las de un iPad: debe preferir la masculina en español, hablar grave y poder cambiarla
    await p.evaluate(() => { window.dicho = []; window.SpeechSynthesisUtterance = function (t) { this.text = t; };
      const v = [['Samantha', 'en-US'], ['Paulina', 'es-MX'], ['Mónica', 'es-ES'], ['Jorge', 'es-ES'], ['Eddy (Español (México))', 'es-MX']].map(([name, lang]) => ({ name, lang, voiceURI: name }));
      speechSynthesis.getVoices = () => [...v]; speechSynthesis.speak = u => window.dicho.push([u.voice && u.voice.name, u.pitch, u.text]); });
    await p.evaluate(() => document.querySelector('#btnVoz').getAttribute('aria-pressed') === 'false' && document.querySelector('#btnVoz').click());
    await prueba('hola Jarvis', /a su servicio/); let u = await p.evaluate(() => window.dicho.at(-1)); ok(/Eddy/.test(u[0]) && u[1] < 1, 'elige voz masculina grave: ' + u.slice(0, 2));
    await prueba('cambia de voz', /Jorge/); u = await p.evaluate(() => window.dicho.at(-1)); ok(u[0] === 'Jorge', 'y puede cambiarla');
    await menu(); await p.locator('#btnTodas').tap(); const nCaras = await chips.count(); log = [];
    for (let i = 0; i < nCaras; i++) await chips.nth(i).evaluate(e => e.click());
    await esperar(200); const emos = log.filter(x => x.startsWith('emo')); ok(nCaras >= 45 && emos.length === nCaras && emos.every(x => /^emo [0-7]$/.test(x)), nCaras + ' expresiones, todas con luz y sonido válidos');
    await p.locator('#emociones').screenshot({ path: out + '/caras.png' }); await p.locator('#btnTodas').tap();
    await orden('<img src=x onerror=alert(1)>'); await orden('me llamo <b>x</b>'); ok(!await p.locator('#dice *').count(), 'lo escrito nunca se interpreta como HTML');
    // ---- Reconexión y tamaños
    log = []; socks.forEach(s => s.destroy()); await esperar(3500); ok(await p.locator('#estado').textContent() === 'Conectado' && log.includes('menu'), 'se reconecta sola');
    for (const [n, w, h] of [['movil', 390, 844], ['ipad', 1180, 820], ['ipad_vertical', 820, 1180], ['movil_h', 844, 390], ['estrecho', 320, 568]]) {
      await p.setViewportSize({ width: w, height: h });
      for (const j of ['MENU', 'LABERINTO', 'SIMON', 'REFLEJOS', 'PONG']) { await menu(); if (j !== 'MENU') await orden({ LABERINTO: 'pulso dificil', SIMON: 'simon dificil', REFLEJOS: 'reflejos dificil', PONG: 'pong dificil' }[j]);
        const s = await p.evaluate(() => [document.documentElement.scrollWidth - innerWidth, document.documentElement.scrollHeight - innerHeight]); if (s[0] > 0) ok(false, `${n}/${j} desborda ${s[0]}px`);
        if (n.startsWith('ipad') && s[1] > 0) ok(false, `${n}/${j} no cabe por ${s[1]}px`); await esperar(150); if (n !== 'estrecho') await foto(n + '_' + j); }
    }
  }
  if (parte(5)) {
    // ---- Ping-pong: partidos completos con reloj acelerado
    const partido = async (nivel, juega) => {
      const x = await b.newContext({ viewport: { width: 900, height: 820 } }), q = await x.newPage(); q.on('pageerror', e => errores.push(e.message));
      await q.clock.install(); await q.goto('file://' + path.join(__dirname, '../web/index.html')); await q.clock.runFor(200);
      await q.locator('#opciones .btn').first().click(); await q.locator('#orden').fill('ping pong ' + nivel); await q.locator('#orden').press('Enter');
      // ve la pelota en los píxeles, mueve el dedo a 420 px/s y se equivoca hasta 30 px
      await q.evaluate(juega => { const m = document.querySelector('#mesa'); let y = 150, e = 0, antes = 0;
        setInterval(() => { if (!juega || !m.width) return; const d = m.getContext('2d').getImageData(0, 0, m.width, m.height).data; let sx = 0, sy = 0, n = 0;
          for (let j = 0; j < m.height; j += 4) for (let i = 0; i < m.width; i += 4) { const k = (j * m.width + i) * 4; if (d[k] > 235 && d[k + 1] > 140 && d[k + 2] < 70) { sx += i; sy += j; n++; } }
          if (!n) return; const X = sx / n * 640 / m.width, Y = sy / n * 640 / m.width; if (X > antes && antes) e = Math.random() * 60 - 30; antes = X;
          y += Math.max(-21, Math.min(21, Y + e - y)); const r = m.getBoundingClientRect();
          m.dispatchEvent(new PointerEvent('pointermove', { bubbles: true, cancelable: true, clientX: r.left + 40, clientY: r.top + y * r.height / 300 })); }, 50); }, juega);
      let t = 0; while (t < 240 && await q.locator('#jarvis').isHidden()) { await q.clock.runFor(3000); t += 3; if (t === 9 && juega) await q.screenshot({ path: `${out}/pong_${nivel}.png` }); }
      const r = { gana: /ganaste el partido/.test(await q.locator('#vPONG .msg').textContent()), t, dice: await q.locator('#dice').textContent() }; await x.close(); return r;
    };
    const r = await Promise.all([partido('facil', true), partido('facil', true), partido('normal', true)]);
    ok(r.every(x => x.t < 240), 'los partidos terminan, en ' + r.map(x => x.t) + ' s'); ok(r[0].gana || r[1].gana, 'fácil se puede ganar: ' + (r.find(x => x.gana) || r[0]).dice);
    await jugar('quiero jugar contra ti en normal'); ok(await activa() === 'vPONG', 'entiende «contra ti»'); boton(); await esperar(200); ok(/1 turbo\./.test(await msg()), 'el botón carga el turbo: ' + await msg());
    await menu(); log = []; await esperar(2500); ok(!log.length, 'al salir se detiene');
  }
  ok(!errores.length, 'sin errores de JavaScript ' + errores);
  await b.close(); srv.close(); socks.forEach(s => s.destroy()); process.exit(fallos ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
