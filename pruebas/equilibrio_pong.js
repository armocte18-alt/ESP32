// Juega cientos de partidos de ping-pong con el código real de la página, sin navegador.
// Uso: node equilibrio_pong.js
const fs = require('fs'), path = require('path');
const html = fs.readFileSync(path.join(__dirname, '../web/index.html'), 'utf8');
const codigo = html.slice(html.indexOf('// ============ 4. PING-PONG'), html.indexOf('// ============ ENTRADAS'));
const crear = new Function('cfg', `
  let dif = cfg.dif, vidas = 3, puntos = 0, bucle = null, fin = null, t = 0, cola = []; const JUEGOS = {};
  const nada = new Proxy(function () {}, { get: () => nada, apply: () => nada, set: () => true });
  const $ = () => ({ getContext: () => nada, addEventListener() {}, clientWidth: 640, getBoundingClientRect: () => ({ left: 0, top: 0, width: 640, height: 300 }) });
  const devicePixelRatio = 1, linea = () => {}, mensaje = () => {}, enviar = () => {}, hablar = () => {}, expresion = () => {}, mirarA = () => {}, aLienzo = () => [0, 0], azar = a => a[0], addEventListener = () => {};
  const luego = (f, ms) => cola.push([t + ms / 1000, f]);
  const terminar = g => { fin = g; bucle = null; };
  const restarVida = seguir => { vidas--; if (!vidas) return terminar(false); luego(seguir, 950); };
  ${codigo}
  JUEGOS.PONG();
  let y = 150, err = 0, iba = false; const vistas = [];
  while (fin === null && t < 400) {
    t += 1 / 60; for (const c of cola.filter(c => c[0] <= t)) { cola.splice(cola.indexOf(c), 1); c[1](); }
    vistas.push(pelota && pelota.y); const visto = vistas[vistas.length - 1 - Math.round(cfg.reaccion * 60)];
    if (pelota && pelota.vx < 0 && !iba) err = (Math.random() * 2 - 1) * cfg.error; iba = !!pelota && pelota.vx < 0;
    if (visto != null) y += Math.max(-cfg.dedo / 60, Math.min(cfg.dedo / 60, visto + err - y));
    tuObjetivo = y; if (cfg.turbo && pelota && pelota.vx < 0 && Math.random() < .01) cargarTurbo();
    if (bucle) bucle(1 / 60);
  }
  return { gana: fin, t };`);
let mal = 0;
const quieto = Array.from({ length: 300 }, () => crear({ dif: 0, reaccion: 0, dedo: 0, error: 0 })).filter(x => x.gana).length / 3;
console.log(`paleta quieta, fácil: gana ${quieto.toFixed(0)} %`); if (quieto > 25) mal = 1;
for (const [quien, j] of [['principiante', { reaccion: .25, dedo: 300, error: 40 }], ['normal', { reaccion: .17, dedo: 480, error: 32 }], ['experto', { reaccion: .1, dedo: 800, error: 24 }]])
  for (const dif of [0, 1, 2]) {
    const r = Array.from({ length: 300 }, () => crear({ dif, turbo: true, ...j })), g = r.filter(x => x.gana).length / 3;
    console.log(`${quien.padEnd(13)}${['fácil', 'normal', 'difícil'][dif].padEnd(9)} gana ${g.toFixed(0).padStart(3)} %   dura ${(r.reduce((a, x) => a + x.t, 0) / 300).toFixed(0)} s`);
    if (r.some(x => x.gana === null) || quien === 'experto' && g < 30 || quien === 'principiante' && dif === 0 && g < 40) mal = 1;
  }
process.exit(mal);
