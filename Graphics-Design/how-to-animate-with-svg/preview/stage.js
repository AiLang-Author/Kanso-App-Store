// Scenery, the shadow band and the light effects. All canvas 2D, all from a clock, no state between frames.
import { BEAT, BEAT0 } from './performance.js';
const TAU = Math.PI * 2, mix = (a, b, t) => a + (b - a) * t, cl = (x, a = 0, b = 1) => Math.max(a, Math.min(b, x));
export const beat = t => (t - BEAT0) / BEAT;
export const pulse = (t, every = 1, k = 5) => { const x = beat(t) / every; return Math.exp(-(x - Math.floor(x)) * every * k); };
const rgb = (c, a) => `rgba(${c[0] | 0},${c[1] | 0},${c[2] | 0},${a})`;
const hash = i => { const x = Math.sin(i * 127.1 + 11.7) * 43758.5453; return x - Math.floor(x); };
const poly = (g, P) => { g.beginPath(); P.forEach((p, i) => g[i ? 'lineTo' : 'moveTo'](p[0], p[1])); g.closePath(); };

// ---------- the band: black shapes, a thin edge of coloured light, eyes only now and then ----------
// each is drawn in a box about 200 wide and 260 tall, feet at 0,0
function limb(g, x0, y0, x1, y1, w0, w1) { const a = Math.atan2(y1 - y0, x1 - x0) + Math.PI / 2, c = Math.cos(a), s = Math.sin(a); poly(g, [[x0 + c * w0, y0 + s * w0], [x1 + c * w1, y1 + s * w1], [x1 - c * w1, y1 - s * w1], [x0 - c * w0, y0 - s * w0]]); }
function figure(g, kind, t, on, col) {
  const q = beat(t), hit = pulse(t) * on, b2 = Math.sin(q * Math.PI) * on, bob = 5 * hit, lean = 5 * b2;
  const S = f => { f(); g.fill(); g.stroke(); };
  g.lineWidth = 2; g.lineJoin = 'round'; g.fillStyle = '#05060a'; g.strokeStyle = col;
  const seat = kind === 'drums' ? 40 : 0, hipY = -92 + seat * .4 + bob, chY = hipY - 62, hx = lean * .6, headY = chY - 40 + bob * .8;
  if (kind !== 'drums') { S(() => limb(g, -16 + hx * .3, hipY, -30, 0, 13, 15)); S(() => limb(g, 16 + hx * .3, hipY, 30, 0, 13, 15)); }
  S(() => poly(g, [[-34 + hx, chY - 18], [34 + hx, chY - 18], [26 + hx * .5, hipY + 6], [-26 + hx * .5, hipY + 6]]));
  g.save(); g.translate(hx * 1.4, headY); g.rotate(b2 * .09 * (kind === 'bass' ? -1 : 1));
  const H = { drums: [[-30, 6], [-36, -26], [-18, -52], [18, -52], [36, -26], [30, 6], [0, 16]], bass: [[-27, 10], [-32, -40], [-12, -60], [22, -56], [32, -24], [26, 10]], guitar: [[-26, 10], [-34, -20], [-20, -50], [4, -64], [30, -40], [28, 10]], keys: [[-28, 10], [-30, -46], [30, -46], [28, 10]] }[kind];
  S(() => poly(g, H));
  const peek = on * cl(Math.sin(t * .31 + kind.length * 1.7) * 6 - 4.9); // a glimpse of eyes, a few seconds at a time
  if (peek > 0) { g.globalAlpha *= peek * .8; g.fillStyle = col; g.fillRect(-18, -20, 12, 4); g.fillRect(6, -20, 12, 4); }
  g.restore();
  const sh = [[-34 + hx, chY - 8], [34 + hx, chY - 8]], arm = (i, ex, ey, x, y) => { S(() => limb(g, sh[i][0], sh[i][1], ex, ey, 9, 8)); S(() => limb(g, ex, ey, x, y, 8, 7)); };
  if (kind === 'guitar' || kind === 'bass') {
    const m = kind === 'guitar' ? 1 : -1, tilt = -.42 * m + b2 * .06, L = kind === 'bass' ? 118 : 98;
    g.save(); g.translate(hx * .6 - 8 * m, hipY - 20); g.scale(m, 1); g.rotate(tilt * m);
    S(() => poly(g, [[0, -5], [L, -4], [L, 4], [0, 5]])); S(() => poly(g, [[L, -8], [L + 20, -10], [L + 16, 7], [L, 7]]));
    S(() => poly(g, kind === 'bass' ? [[-40, -14], [-14, -22], [10, -26], [6, -8], [10, 20], [-16, 22], [-38, 16]] : [[-44, -24], [-16, -12], [14, -26], [8, 0], [18, 20], [-14, 18], [-36, 26]])); g.restore();
    const st = kind === 'guitar' ? Math.sin(q * TAU) * 9 * on : hit * 6, fr = 10 * Math.sin(q * Math.PI / 4) * on, r = m > 0 ? 0 : 1, f = 1 - r;
    arm(r, -44 * m + hx, hipY - 20, -6 * m, hipY - 20 + st); arm(f, 56 * m + hx, hipY - 26, (72 + fr) * m, hipY - 52 - fr * .3);
  } else if (kind === 'keys') {
    S(() => poly(g, [[-78, -96], [78, -96], [82, -82], [-82, -82]])); S(() => limb(g, -50, -82, 34, 0, 3, 3)); S(() => limb(g, 50, -82, -34, 0, 3, 3));
    arm(0, -50 + hx, hipY - 22, -34 + 16 * Math.sin(q * Math.PI / 2) * on, -100 - 7 * pulse(t, .5) * on); arm(1, 50 + hx, hipY - 22, 34 + 14 * Math.sin(q * Math.PI / 2 + 1) * on, -100 - 7 * hit);
  } else {
    const up = on * Math.abs(Math.sin(q * Math.PI)), up2 = on * Math.abs(Math.cos(q * Math.PI));
    for (const [x, y, w] of [[-92, -138, 34], [92, -150, 38]]) { S(() => limb(g, x, y, x * .92, 0, 1.5, 1.5)); g.save(); g.translate(x, y); g.rotate((x < 0 ? .16 : -.16) + .07 * hit * Math.sin(t * 34)); S(() => { g.beginPath(); g.ellipse(0, 0, w, 5, 0, 0, TAU); }); g.restore(); }
    for (const [s, up1] of [[-1, up], [1, up2]]) { const x = s * 58, y = -92 - 46 * up1; arm(s < 0 ? 0 : 1, s * 56 + hx, chY + 26 - 12 * up1, s * 50, y); S(() => limb(g, s * 50, y, s * 22, y - 8 + 26 * (1 - up1), 2.4, 1.6)); }
    S(() => poly(g, [[-66, -92], [-26, -92], [-28, -62], [-64, -62]])); S(() => poly(g, [[66, -92], [26, -92], [28, -62], [64, -62]]));
    S(() => { g.beginPath(); g.ellipse(0, -40, 46 + 1.5 * hit, 42 + 1.5 * hit, 0, 0, TAU); }); g.globalAlpha *= .5; g.beginPath(); g.ellipse(0, -40, 34, 31, 0, 0, TAU); g.stroke();
  }
}
export function band(g, W, H, hz, s, t, c, c0) {
  if (c.band <= .01) return;
  const nar = W < 760, k = nar ? s * .5 : s * .66, base = hz + H * .012, R = nar ? H * .13 : H * .05;
  g.save(); g.globalAlpha = cl(c.band * 1.2);
  const play = cl((c.band - .3) / .5) * (t > 94 ? 1 : .25), edge = col => rgb(col, .25 + .6 * c.haze);
  const rw = nar ? W * .5 : 215 * s; // riser
  g.fillStyle = '#05060a'; g.fillRect(W / 2 - rw, base - R, rw * 2, R); g.fillStyle = edge(c.a); g.fillRect(W / 2 - rw, base - R, rw * 2, 1.5);
  for (const [kind, x, y] of nar ? [['drums', -.24, 1], ['keys', .26, 1]] : [['keys', -.19, 1], ['drums', .19, 1], ['bass', -.36, 0], ['guitar', .36, 0]]) {
    g.save(); g.translate(W / 2 + x * Math.min(W, H * 2.1), base - y * R); g.scale(k, k); figure(g, kind, t, play, edge(x < 0 ? c.a : c.b)); g.restore();
  }
  g.restore();
}

// ---------- behind the band ----------
export function backdrop(g, W, H, hz, t, c, level) {
  g.save(); g.beginPath(); g.rect(0, 0, W, hz); g.clip(); g.globalCompositeOperation = 'lighter';
  if (c.haze > .01) for (const [x, col, p] of [[.16, c.a, 0], [.5, c.b, 1.3], [.84, c.a, 2.6], [.33, c.b, 4], [.67, c.a, 5]]) {
    const r = H * .62, X = W * x + W * .03 * Math.sin(t * .23 + p), a = c.haze * (.26 + .1 * level + .07 * pulse(t, 2, 1.6)), q = g.createRadialGradient(X, hz, 0, X, hz, r);
    q.addColorStop(0, rgb(col, a)); q.addColorStop(.5, rgb(col, a * .4)); q.addColorStop(1, rgb(col, 0)); g.fillStyle = q; g.fillRect(X - r, hz - r, 2 * r, r);
  }
  if (c.stars > .01) for (let i = 0; i < 170; i++) {
    const x = (hash(i) + t * .0016 * (1 + i % 3)) % 1 * W, y = hash(i + 500) ** 1.2 * hz * .94, on = cl(c.stars * 1.7 - hash(i + 900) * .7), r = (.6 + 1.5 * hash(i + 77) ** 3) * Math.max(1, H / 900);
    g.fillStyle = rgb([225, 238, 255], on * (.55 + .4 * Math.sin(t * (.7 + hash(i + 3)) + i))); g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill();
    if (i % 17 === 0) { g.fillStyle = rgb(c.a, on * .3); g.fillRect(x - r * 6, y - .5, r * 12, 1); g.fillRect(x - .5, y - r * 6, 1, r * 12); }
  }
  const nar = W < 760;
  if (c.rain > .01) { // a window thrown on the curtain, with rain running down it
    const w = nar ? W * .62 : H * .5, h = hz * (nar ? .42 : .62), x = nar ? W * .19 : W * .13, y = hz * .1;
    for (let i = 0; i < 4; i++) { const X = x + (i % 2) * w * .52, Y = y + (i >> 1) * h * .52, pw = w * .48, ph = h * .48; g.fillStyle = rgb(c.b, .17 * c.rain); poly(g, [[X, Y + 14], [X + pw, Y], [X + pw, Y + ph], [X, Y + ph + 14]]); g.fill();
      g.save(); poly(g, [[X, Y + 14], [X + pw, Y], [X + pw, Y + ph], [X, Y + ph + 14]]); g.clip(); g.lineCap = 'round';
      for (let j = 0; j < 15; j++) { const u = (hash(i * 31 + j) + t * (.12 + .3 * hash(i * 7 + j * 3))) % 1.25, xx = X + pw * hash(i * 13 + j * 5) + 4 * Math.sin(u * 9 + j), yy = Y + ph * u, l = 12 + 30 * hash(j + i); g.strokeStyle = rgb([215, 235, 255], .42 * c.rain); g.lineWidth = 1.6; g.beginPath(); g.moveTo(xx, yy - l); g.lineTo(xx + 1, yy); g.stroke(); g.fillStyle = rgb([235, 245, 255], .6 * c.rain); g.beginPath(); g.arc(xx + 1, yy, 2.3, 0, TAU); g.fill(); }
      g.restore(); }
  }
  if (c.doors > .01) for (let i = 0; i < 5; i++) { // doors of light, opening one after another
    const o = cl(c.doors * 2.2 - i * .28), w = Math.min(W * .15, H * .2), h = hz * (.52 + .05 * (i % 2)), X = W * (.1 + .2 * i), y = hz - h; if (o <= 0) continue;
    const q = g.createLinearGradient(0, y, 0, hz); q.addColorStop(0, rgb([255, 236, 200], .5 * o)); q.addColorStop(1, rgb([255, 214, 150], .85 * o)); g.fillStyle = q; g.fillRect(X - w / 2, y, w * o, h);
    g.fillStyle = rgb([255, 214, 150], .12 * o); poly(g, [[X - w / 2, y], [X - w / 2 + w * o, y], [X + w * 1.1 * o, hz], [X - w * 1.1, hz]]); g.fill();
  }
  if (c.sea > .01) { // the far shore, drawn the way his voice is
    for (let l = 0; l < 7; l++) { const Y = hz * (.58 + .06 * l), A = 5 + l * 2.4; g.strokeStyle = rgb(l % 2 ? c.a : c.b, c.sea * (.25 + .08 * l)); g.lineWidth = 1.3 + l * .25; g.beginPath(); for (let x = 0; x <= W; x += 10) { const y = Y + A * Math.sin(x * (.012 - l * .0008) + t * (.8 + l * .12) + l * 2) + A * .4 * Math.sin(x * .031 - t * 1.3 + l); g[x ? 'lineTo' : 'moveTo'](x, y); } g.stroke(); }
    const mx = W * .74, my = hz * .4, r = H * .055; g.fillStyle = rgb([255, 226, 170], .6 * c.sea); g.beginPath(); g.arc(mx, my, r, 0, TAU); g.fill();
  }
  g.restore();
}
// overhead colour beams, and where they land
export function beams(g, W, H, hz, t, c, level) {
  if (c.beams <= .01) return; g.save(); g.globalCompositeOperation = 'lighter';
  const n = W < 760 ? 4 : 6;
  for (let i = 0; i < n; i++) {
    const u = (i + .5) / n, x0 = W * u, col = i % 2 ? c.b : c.a, sway = Math.sin(beat(t) * Math.PI / 8 + i * 1.1) * W * .13, x1 = mix(W * u, W / 2, .25) + sway, y1 = hz + (H - hz) * (.25 + .5 * (i % 2)), w = H * .11, a = c.beams * (.15 + .06 * pulse(t, 2, 2) + .05 * level);
    const q = g.createLinearGradient(x0, -10, x1, y1); q.addColorStop(0, rgb(col, a * 2.2)); q.addColorStop(1, rgb(col, a * .25)); g.fillStyle = q; poly(g, [[x0 - 7, -10], [x0 + 7, -10], [x1 + w, y1], [x1 - w, y1]]); g.fill();
    g.save(); g.translate(x1, y1); g.scale(1, .24); const p = g.createRadialGradient(0, 0, 0, 0, 0, w * 1.15); p.addColorStop(0, rgb(col, a * 1.7)); p.addColorStop(.7, rgb(col, a)); p.addColorStop(1, rgb(col, 0)); g.fillStyle = p; g.fillRect(-w * 1.2, -w * 1.2, w * 2.4, w * 2.4); g.restore();
  }
  g.restore();
}
export function truss(g, W, H, c, show) { // the lamps themselves
  if (show <= .01) return; const n = W < 760 ? 4 : 6, h = H * .022; g.save(); g.globalAlpha = show;
  g.fillStyle = '#0a0b10'; g.fillRect(0, 0, W, h); g.strokeStyle = '#2b2e39'; g.lineWidth = 1.5; g.beginPath(); for (let x = 0; x < W; x += h * 2) { g.moveTo(x, h); g.lineTo(x + h, 0); g.lineTo(x + 2 * h, h); } g.moveTo(0, h); g.lineTo(W, h); g.stroke();
  for (let i = 0; i < n; i++) { const x = W * (i + .5) / n; g.fillStyle = '#14161d'; g.fillRect(x - h * .75, h * .6, h * 1.5, h * 1.5); g.fillStyle = rgb(i % 2 ? c.b : c.a, .95 * c.beams); g.beginPath(); g.ellipse(x, h * 2.1, h * .62, h * .24, 0, 0, TAU); g.fill(); }
  g.restore();
}
export function leaves(g, W, H, t, c) { // falling in front of him, turning in the light
  if (c.leaves <= .01) return; const C = ['#e07a2e', '#c9482b', '#e6ad47', '#a8512a'];
  for (let i = 0; i < 46; i++) { const u = (hash(i + 40) + t * (.045 + .04 * hash(i))) % 1, x = W * hash(i + 9) + W * .05 * Math.sin(t * .9 + i * 2), y = -20 + u * H * .96, z = .6 + .9 * hash(i + 200), r = Math.max(6, H * .0105) * z; g.save(); g.globalAlpha = c.leaves * .92 * Math.min(1, (1 - u) * 8); g.translate(x, y); g.rotate(t * (.8 + hash(i + 5)) + i); g.scale(1, .35 + .65 * Math.abs(Math.sin(t * 1.7 + i))); g.fillStyle = C[i % 4]; poly(g, [[0, -r * 1.5], [r * .8, -r * .3], [r * .45, r], [0, r * 1.5], [-r * .45, r], [-r * .8, -r * .3]]); g.fill(); g.strokeStyle = '#0004'; g.lineWidth = 1; g.beginPath(); g.moveTo(0, -r * 1.4); g.lineTo(0, r * 1.9); g.stroke(); g.restore(); }
}
