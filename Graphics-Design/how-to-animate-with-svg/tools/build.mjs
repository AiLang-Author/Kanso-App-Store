// Builds the sprite map and the frame table from the preview source. No packages needed (Node 18+).
//   node tools/build.mjs [tolerance, default 2]
// Tolerance is how far any joint may be from the ideal pose, in rig units, before a new cell is made. Higher = fewer cells.
import fs from 'fs'; import path from 'path'; import { fileURLToPath } from 'url';
const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), P = f => path.join(ROOT, f), TOL = +(process.argv[2] || 2);
const { makeShow, HOME } = await import('../preview/performance.js'), { solve, draw } = await import('../preview/rig.js'), { lights, LIGHTS_OUT, CURTAIN_UP } = await import('../preview/cues.js');
const FPS = 30, CELLS = 8, N = HOME * FPS, scope = JSON.parse(fs.readFileSync(P('preview/scope.json')));
const cl = (x, a = 0, b = 1) => Math.max(a, Math.min(b, x)), sm = (a, b, x) => { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); }, mix = (a, b, t) => a + (b - a) * t;
const level = t => { const x = t * FPS, i = Math.floor(x), a = scope.level; return (a[i] || 0) * (1 - x + i) + (a[i + 1] || 0) * (x - i); }, soft = t => t < .2 ? 0 : (level(t - .12) + level(t - .06) + level(t) + level(t + .06)) / 4;

// ---------- 1. unique poses ----------
const PT = { head: [[160,50,0],[230,110,0],[160,110,60]], chest: [[160,200,40],[100,190,0]], pelvis: [[160,250,30]], leftH: [[84,275,0],[70,262,8]], rightH: [[236,275,0],[250,262,8]], leftF: [[85,240,0]], rightF: [[235,240,0]], leftA: [[133,322,30],[110,322,0]], rightA: [[189,322,30],[212,322,0]], leftC: [[133,286,18]], rightC: [[189,286,18]], katana: [[275,60,-48]] };
const feat = c => { const B = solve(c), o = []; for (const b in PT) for (const p of PT[b]) { const w = B.fix(B[b].m.map((r, i) => r[0]*p[0] + r[1]*p[1] + r[2]*p[2] + B[b].t[i])), k = 720 / (720 - w[2]); o.push(160 + (w[0]-160)*k, 190 + (w[1]-190)*k); }
  for (const k of ['eyeL','eyeR','happy','sad']) o.push(c[k][0]*8); for (const k of ['openL','openR','pointL','pointR']) o.push(c[k][0]*10); o.push(c.lookX[0], c.lookY[0]); return o; };
const pose = makeShow(() => 0), U = [], C = [], cellOf = [];
for (let i = 0; i < N; i++) { const c = pose(i / FPS), a = feat(c); let best = -1, bd = 1e9; for (let j = 0; j < U.length; j++) { const b = U[j]; let m = 0; for (let k = 0; k < a.length && m <= TOL; k++) m = Math.max(m, Math.abs(a[k] - b[k])); if (m <= TOL && m < bd) { bd = m; best = j; } } if (best < 0) { best = U.length; U.push(a); C.push(c); } cellOf.push(best); }

// ---------- 2. strips ----------
const f1 = v => { const s = v.toFixed(1); return s.endsWith('.0') ? s.slice(0, -2) : s === '-0' ? '0' : s; };
const shift = (d, dx, dy) => d.replace(/(-?[\d.]+) (-?[\d.]+)/g, (_, x, y) => f1(+x + dx) + ' ' + f1(+y + dy));
const pts = d => [...d.matchAll(/(-?[\d.]+) (-?[\d.]+)/g)].map(m => [+m[1], +m[2]]);
const info = C.map(c => { const fr = draw(c), items = []; let mouth = null, eyes = {}, x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
  for (const g of fr.groups) for (const i of g.items) { if (i.mouth) { if (i.visible) mouth = i.mouth; continue; } if (!i.d) continue; if (i.id) eyes[i.id] = pts(i.d); for (const [x, y] of pts(i.d)) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); } items.push(i); }
  return { items, mouth, eyes, shadow: fr.shadow, box: [x0 - 2.5, y0 - 2.5, x1 + 2.5, y1 + 2.5] }; });
fs.rmSync(P('assets'), { recursive: true, force: true }); fs.mkdirSync(P('assets'), { recursive: true });
const strips = [], svg = (w, h, s) => `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">${s}</svg>\n`;
for (let k = 0; k * CELLS < C.length; k++) {
  const L = info.slice(k * CELLS, k * CELLS + CELLS), x0 = Math.floor(Math.min(...L.map(i => i.box[0])) / 10) * 10, y0 = Math.floor(Math.min(...L.map(i => i.box[1])) / 10) * 10, w = Math.ceil((Math.max(...L.map(i => i.box[2])) - x0) / 10) * 10, h = Math.ceil((Math.max(...L.map(i => i.box[3])) - y0) / 10) * 10; let s = '';
  L.forEach((q, j) => { for (const i of q.items) { const d = shift(i.d, j * w - x0, -y0), st = i.fill ? (i.ink ? `stroke="#111b25" stroke-width="${i.ink}"` : i.id ? '' : `stroke="${i.fill}" stroke-width="0.7"`) : `stroke="#111b25" stroke-width="${i.ink}"`; s += `<path fill="${i.fill || 'none'}" ${st ? st + ' stroke-linejoin="round" stroke-linecap="round" ' : ''}d="${d}"/>`; } });
  fs.writeFileSync(P(`assets/k${String(k).padStart(4, '0')}-strip.svg`), svg(w * CELLS, h, s)); strips.push([k, x0, y0, w, h, L.length]);
}
fs.writeFileSync(P('data/strips.csv'), 'strip,x,y,w,h,cells\n' + strips.map(r => r.join()).join('\n') + '\n');

// ---------- 3. the band, eight beats each, 15 fps, edges in one neutral colour ----------
const src = fs.readFileSync(P('preview/stage.js'), 'utf8').replace(/import .*?;\n/, 'const BEAT=.6,BEAT0=.42;\n').replace(/const peek = [^;]+;/, 'const peek = 0;').replace('function figure(', 'export function figure(');
const { figure } = await import('data:text/javascript,' + encodeURIComponent(src));
class Rec { // a canvas that writes flattened SVG paths
  constructor() { this.m = [1,0,0,1,0,0]; this.st = []; this.out = []; this.p = []; this.lineWidth = 1; this.globalAlpha = 1; }
  save() { this.st.push([this.m, this.globalAlpha, this.lineWidth]); } restore() { [this.m, this.globalAlpha, this.lineWidth] = this.st.pop(); }
  mul(a) { const m = this.m; this.m = [m[0]*a[0]+m[2]*a[1], m[1]*a[0]+m[3]*a[1], m[0]*a[2]+m[2]*a[3], m[1]*a[2]+m[3]*a[3], m[0]*a[4]+m[2]*a[5]+m[4], m[1]*a[4]+m[3]*a[5]+m[5]]; }
  translate(x, y) { this.mul([1,0,0,1,x,y]); } scale(x, y) { this.mul([x,0,0,y,0,0]); } rotate(a) { this.mul([Math.cos(a), Math.sin(a), -Math.sin(a), Math.cos(a), 0, 0]); }
  pt(x, y) { const m = this.m; return [m[0]*x+m[2]*y+m[4], m[1]*x+m[3]*y+m[5]]; } beginPath() { this.p = []; } moveTo(x, y) { this.p.push(this.pt(x, y)); } lineTo(x, y) { this.p.push(this.pt(x, y)); } closePath() {}
  ellipse(x, y, a, b) { for (let i = 0; i < 28; i++) this.p.push(this.pt(x + a * Math.cos(i * Math.PI / 14), y + b * Math.sin(i * Math.PI / 14))); }
  fill() { this.out.push({ p: this.p, f: this.fillStyle }); } stroke() { this.out.push({ p: this.p, s: this.strokeStyle, w: this.lineWidth }); }
}
const bandRows = [];
for (const kind of ['bass', 'keys', 'drums', 'guitar']) {
  const F = Array.from({ length: 72 }, (_, i) => { const r = new Rec(); figure(r, kind, .42 + i / 15 + 1e-4, 1, '#9fb4c4'); return r.out; }), all = F.flat().flatMap(o => o.p), x0 = Math.floor(Math.min(...all.map(p => p[0])) / 10 - .3) * 10, y0 = Math.floor(Math.min(...all.map(p => p[1])) / 10 - .3) * 10, w = Math.ceil(Math.max(...all.map(p => p[0])) / 10 + .3) * 10 - x0, h = Math.ceil(Math.max(...all.map(p => p[1])) / 10 + .3) * 10 - y0;
  for (let k = 0; k < 9; k++) { let s = ''; F.slice(k * 8, k * 8 + 8).forEach((L, j) => { for (const o of L) { const d = 'M' + o.p.map(([x, y]) => f1(x - x0 + j * w) + ' ' + f1(y - y0)).join('L') + 'Z'; s += o.f ? `<path fill="${o.f}" d="${d}"/>` : `<path fill="none" stroke="${o.s}" stroke-width="${o.w}" stroke-linejoin="round" d="${d}"/>`; } }); fs.writeFileSync(P(`assets/band-${kind}-${k}-strip.svg`), svg(w * 8, h, s)); }
  bandRows.push([kind, x0, y0, w, h, 72]);
}
fs.writeFileSync(P('data/band.csv'), 'player,x,y,w,h,cells\n' + bandRows.map(r => r.join()).join('\n') + '\n');

// ---------- 4. floor and curtain as flat polygons, 1920 x 1080 stage ----------
{ const W = 1920, hz = 800, fh = 280, q = (c, ...p) => `<path fill="${c}" d="M${p.map(([x, y]) => f1(x) + ' ' + f1(y)).join('L')}Z"/>`; let s = q('#0c0d12', [0,0],[W,0],[W,hz],[0,hz]);
  for (let x = -20, i = 0; x < W + 40; i++) { const w = 48 + 30 * Math.abs(Math.sin(i * 2.3)) + 14 * Math.sin(i * 5.1); [['#07080c',0,.14],['#12131a',.14,.27],['#20222b',.27,.4],['#2d2f39',.4,.58],['#1d1e26',.58,.73],['#101117',.73,.88],['#07080c',.88,1]].forEach(([c, a, b]) => s += q(c, [x+w*a,0],[x+w*b,0],[x+w*b,hz],[x+w*a,hz])); x += w; }
  fs.writeFileSync(P('assets/curtain.svg'), svg(W, hz, s));
  const tone = ['#8a5630','#7c4b29','#935d35','#74452a','#865231','#9a6339'], n = 26, sp = W / n * 1.35, vx = W / 2, vy = -fh * 1.5, k0 = -vy / (fh - vy); s = q('#7a4a28', [0,0],[W,0],[W,fh],[0,fh]);
  for (let i = -n; i < n; i++) { const xb = vx + i * sp, at = (x, y) => [vx + (x - vx) * (y - vy) / (fh - vy), y]; s += q(tone[((i*7)%6+6)%6], at(xb,0), at(xb+sp,0), [xb+sp,fh], [xb,fh]); s += q('#45281a', at(xb,0), at(xb+3,0), [xb+3,fh], [xb,fh]); const y = fh * ((((i*37)%100)+100)%100) / 100; s += q('#45281a', at(xb,y), at(xb+sp,y), at(xb+sp,Math.min(fh,y+2)), at(xb,Math.min(fh,y+2))); }
  fs.writeFileSync(P('assets/floor.svg'), svg(W, fh, s)); }

// ---------- 5. one integer row per frame ----------
const m = v => Math.round(v * 1000), hex = c => (c[0] << 16) | (c[1] << 8) | (c[2] | 0), H = ['frame','cell'], rows = [];
H.push('x_c','zoom','spot','wash','haze','beams','band','stars','rain','leaves','sea','doors','wide','col_a','col_b','grow','drop','dim','night','lit','dark_eyes','voice','bandcell','sh_cx','sh_cy','sh_rx','sh_ry','sh_o','m_on','m_a','m_b','m_c','m_d','m_e','m_f');
for (let k = 0; k < 17; k++) H.push('v' + k); for (const e of ['el','er','co']) for (let k = 0; k < (e === 'co' ? 5 : 6); k++) H.push(e + k + 'x', e + k + 'y');
for (let i = 0; i < N; i++) {
  const T = i / FPS, c = lights(T), q = info[cellOf[i]], out = sm(CURTAIN_UP, HOME - .6, T); let drop = cl((T - 2.1) / 1.5); drop = drop < 1 ? drop * drop : 1 - .035 * Math.exp(-(T - 3.6) * 5) * Math.abs(Math.sin((T - 3.6) * 9)); drop *= 1 - out;
  const grow = sm(3.4, 5.3, T) * (T > LIGHTS_OUT + 2.2 ? 0 : 1), work = sm(3.2, 4.6, T) * .45, gone = sm(8.4, 10.2, T), flick = T > 13.02 && T < 15 ? 1 - .45 * Math.exp(-(T - 13.02) * 7) * Math.cos((T - 13.02) * 40) : 1, spot = cl(c.spot * flick), night = cl(mix(work, mix(.975, .34, c.wash), gone)) * (1 - sm(LIGHTS_OUT + 2.6, CURTAIN_UP + .4, T)), lit = cl(Math.max(spot, c.wash)) * gone, self = gone * (1 - lit) * (1 - sm(LIGHTS_OUT + 1.7, LIGHTS_OUT + 2.1, T));
  const r = [i, cellOf[i], Math.round(c.x * grow * 100), m(mix(1, Math.max(1, c.zoom), grow * (1 - out))), m(spot), ...['wash','haze','beams','band','stars','rain','leaves','sea','doors','wide'].map(k => m(c[k])), hex(c.a), hex(c.b), m(grow), m(drop), m(.8 * sm(.3, 1.8, T) * (1 - out)), m(night), m(lit), m(self), m(soft(T))];
  r.push(c.band > .3 && T > 94 ? ((Math.floor((T - .42) * 15 + 1e-6) % 72) + 72) % 72 : 0, ...['cx','cy','rx','ry'].map(k => Math.round(q.shadow[k] * 10)), m(q.shadow.o));
  r.push(q.mouth ? 1 : 0, ...(q.mouth || [0,0,0,0,0,0]).map((v, k) => Math.round(v * (k < 4 ? 10000 : 10)))); r.push(...(scope.y[i] || Array(17).fill(0)));
  for (const [e, n] of [['left-eye',6],['right-eye',6],['core',5]]) { const p = q.eyes[e]; for (let k = 0; k < n; k++) r.push(...(p ? p[k].map(v => Math.round(v * 10)) : [0, 0])); }
  if (r.length !== H.length || r.some(v => !Number.isInteger(v))) throw Error('row ' + i + ' ' + r.length + ' ' + H.length); rows.push(r);
}
fs.writeFileSync(P('data/timeline.csv'), H.join() + '\n' + rows.map(r => r.join()).join('\n') + '\n');
fs.writeFileSync(P('data/timeline.i32'), Buffer.from(Int32Array.from(rows.flat()).buffer));

// ---------- report ----------
let worst = 0, at = 0; for (let i = 0; i < N; i++) { const s = new Set(); for (let j = i; j < Math.min(N, i + 90); j++) s.add(cellOf[j] >> 3); let b = 0; for (const k of s) b += strips[k][3] * strips[k][4] * 1.44 * 4 * CELLS; if (b > worst) { worst = b; at = i / FPS; } }
let loads = 0; { const lru = []; for (const c of cellOf) { const k = c >> 3, j = lru.indexOf(k); if (j < 0) loads++; else lru.splice(j, 1); lru.push(k); if (lru.length > 40) lru.shift(); } }
console.log({ frames: N, cells: C.length, strips: strips.length, columns: H.length, allCellsMB: Math.round(strips.reduce((s, r) => s + r[3]*r[4]*1.44*4*CELLS, 0) / 1e6), worst3sWindowMB: Math.round(worst / 1e6), atSecond: at, loadsWithA40StripCache: loads, distinct: strips.length });
