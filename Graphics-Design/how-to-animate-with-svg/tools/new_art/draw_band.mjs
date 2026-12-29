// Draws the four band players: 72 poses each, 9 strips of 8, same cells and foot points as data/band.csv.
//   node tools/draw_band.mjs
// The player tints by the BLUE byte, so every colour here is just an amount of stage light.
import fs from 'fs'; import path from 'path'; import { fileURLToPath } from 'url';
const OUT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..', 'assets'), PI = Math.PI, sin = Math.sin, cos = Math.cos;
const BODY = '#05060a', PLANE = '#10151e', EDGE = '#9fb4c4', DIM = '#4a5d6c'; // black, a face just catching light, the lit edge, inner detail
const CELL = { bass: [190, 270, 130, 260], keys: [180, 260, 90, 250], drums: [270, 250, 130, 240], guitar: [180, 280, 70, 270] };
let O;
const fill = (p, c = BODY) => O.push({ p, c }), line = (p, c = EDGE, w = 2, z = false) => O.push({ p, s: c, w, z });
const F = (p, c = BODY) => { fill(p, c); line(p, EDGE, 2, true); };                 // solid shape with a lit edge
const panel = p => fill(p, PLANE), seam = (p, z) => line(p, DIM, 1.4, z);
const ring = (x, y, a, b, n = 12, t = 0) => Array.from({ length: n }, (_, i) => { const u = i * 2 * PI / n, X = a * cos(u), Y = b * sin(u); return [x + X * cos(t) - Y * sin(t), y + X * sin(t) + Y * cos(t)]; });
const at = (ox, oy, ux, uy, m = 1) => (x, y) => [ox + ux * x - uy * y * m, oy + uy * x + ux * y * m]; // local frame, x along (ux,uy)
const map = (f, P) => P.map(([x, y]) => f(x, y));
function limb(a, b, w0, w1, bev = .22) { // a tapered armour tube with cut corners
  const L = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, f = at(a[0], a[1], (b[0] - a[0]) / L, (b[1] - a[1]) / L), c = L * bev;
  F(map(f, [[0, -w0 * .7], [c, -w0], [L - c, -w1], [L, -w1 * .7], [L, w1 * .7], [L - c, w1], [c, w0], [0, w0 * .7]]));
}
function elbow(a, h, l1, l2, side) { const dx = h[0] - a[0], dy = h[1] - a[1], d = Math.min(l1 + l2 - .5, Math.max(Math.abs(l1 - l2) + .5, Math.hypot(dx, dy))), q = Math.atan2(dy, dx), k = Math.acos(Math.max(-1, Math.min(1, (l1 * l1 + d * d - l2 * l2) / (2 * l1 * d)))); return [a[0] + l1 * cos(q + side * k), a[1] + l1 * sin(q + side * k)]; }
function hand(x, y, t = 0, s = 1) { const f = at(x, y, cos(t), sin(t)); F(map(f, [[-8 * s, -5 * s], [-2 * s, -8 * s], [6 * s, -7 * s], [9 * s, -1 * s], [6 * s, 6 * s], [-4 * s, 7 * s], [-9 * s, 2 * s]])); seam(map(f, [[0, -2 * s], [7 * s, -2 * s]])); seam(map(f, [[0, 2 * s], [6 * s, 2 * s]])); }
function arm(sh, h, l1, l2, side, t) { const e = elbow(sh, h, l1, l2, side); limb(sh, e, 7, 6); limb(e, h, 7.5, 6); hand(h[0], h[1], t); }
function shoulder(x, y, s) { F([[x - 13 * s, y - 2], [x - 6 * s, y - 13], [x + 9 * s, y - 13], [x + 15 * s, y - 2], [x + 12 * s, y + 9], [x - 9 * s, y + 9]]); seam([[x - 9 * s, y + 3], [x + 12 * s, y + 3]]); }
function legs(hipX, hipY, bob, sp) {
  for (const s of [-1, 1]) { const hip = [hipX + s * 13, hipY], ank = [s * sp, -14], k = elbow(hip, ank, 41, 40, -s); limb(hip, k, 11, 9); limb(k, ank, 10, 12); F([[k[0] - 8, k[1] - 7], [k[0] + 8, k[1] - 7], [k[0] + 10, k[1] + 3], [k[0], k[1] + 9], [k[0] - 10, k[1] + 3]]);
    F([[s * sp - 11, -16], [s * sp + 11, -16], [s * (sp + 0) + 13 + (s > 0 ? 7 : 0), -5], [s * sp + 13 + (s > 0 ? 7 : 0), 0], [s * sp - 13 - (s < 0 ? 7 : 0), 0], [s * sp - 13 - (s < 0 ? 7 : 0), -5]]); seam([[s * sp - 14, -5], [s * sp + 14, -5]]); }
}
function torso(x, hipY, chY) {
  const w = x * .5; F([[w - 20, hipY + 7], [w + 20, hipY + 7], [w + 22, hipY - 10], [w - 22, hipY - 10]]);
  F([[x - 27, chY - 17], [x + 27, chY - 17], [x + 33, chY - 4], [w + 25, hipY - 22], [w + 21, hipY - 8], [w - 21, hipY - 8], [w - 25, hipY - 22], [x - 33, chY - 4]]);
  panel([[x - 22, chY - 11], [x - 3, chY - 6], [x - 4, chY + 14], [x - 19, chY + 8]]); panel([[x + 22, chY - 11], [x + 3, chY - 6], [x + 4, chY + 14], [x + 19, chY + 8]]);
  seam([[x - 24, chY - 13], [x, chY - 5], [x + 24, chY - 13]]); seam([[x, chY - 5], [x, chY + 17]]); seam([[w - 20, hipY - 16], [w + 20, hipY - 16]]);
  F([[x - 9, chY - 24], [x + 9, chY - 24], [x + 12, chY - 15], [x - 12, chY - 15]]);
}
const HEAD = { // helmet, visor, cheek seam, crest pieces, ears
  bass: { h: [[-27, 8], [-31, -18], [-33, -40], [-24, -61], [-6, -53], [20, -50], [31, -28], [28, 2], [14, 13], [-14, 11]], v: [[-27, -29], [25, -26], [26, -10], [6, -7], [-26, -12]], x: [[[-24, -61], [-14, -44], [-31, -38]]], s: [[-24, 2], [2, 4], [27, -3]], e: [[-34, -22], [32, -20]] },
  guitar: { h: [[-25, 9], [-32, -14], [-30, -34], [-16, -47], [6, -51], [24, -42], [32, -22], [29, 0], [16, 12], [-12, 13]], v: [[-27, -25], [4, -29], [28, -23], [27, -8], [4, -5], [-26, -10]], x: [[[-22, -42], [-29, -66], [-10, -56], [4, -50]], [[-10, -50], [-6, -63], [8, -51]]], s: [[-24, 3], [2, 6], [28, 0]], e: [[-34, -16], [33, -16]] },
  keys: { h: [[-29, 8], [-31, -44], [-27, -49], [27, -49], [31, -44], [29, 8], [20, 13], [-20, 13]], v: [[-25, -31], [25, -31], [25, -13], [-25, -13]], x: [], s: [[-26, 0], [26, 0]], e: [[-34, -20], [34, -20]] },
  drums: { h: [[-31, 2], [-39, -14], [-35, -34], [-19, -46], [19, -46], [35, -34], [39, -14], [31, 2], [9, 7], [6, 14], [-6, 14], [-9, 7]], v: [[-32, -27], [0, -23], [32, -27], [31, -11], [0, -6], [-31, -11]], x: [[[-7, -46], [-4, -54], [4, -54], [7, -46]]], s: [[-30, -2], [0, 2], [30, -2]], e: [[-41, -16], [41, -16]] } };
const LOOK = { bass: [22, 25], guitar: [49, 52], keys: [31, 34], drums: [67, 70] }; // the few poses when the eyes are lit
function head(kind, x, y, tilt, i) {
  const f = at(x, y, cos(tilt), sin(tilt)), H = HEAD[kind]; for (const [ex, ey] of H.e) F(map(f, [[ex - 5, ey - 10], [ex + 5, ey - 10], [ex + 6, ey + 8], [ex - 6, ey + 8]]));
  for (const c of H.x) F(map(f, c)); F(map(f, H.h)); panel(map(f, H.v)); seam(map(f, H.v), true); seam(map(f, H.s));
  if (i >= LOOK[kind][0] && i <= LOOK[kind][1]) for (const s of [-1, 1]) fill(map(f, [[s * 6, -19], [s * 20, -22], [s * 19, -17], [s * 7, -14]]), EDGE);
}
// one pose
const hitAt = f => f < .88 ? Math.exp(-f * 4.6) : (f - .88) / .12 * .55;              // lands on the beat, lifts just before the next
function pose(kind, i) {
  O = []; const q = i / 9, fr = q % 1, hit = hitAt(fr), off = hitAt((q + .5) % 1), lean = sin(q * PI), bob = 5 * hit, x = 3 * lean;
  if (kind === 'bass' || kind === 'guitar') {
    const B = kind === 'bass', m = B ? -1 : 1, hipY = -86 + bob, chY = hipY - 58, a = (B ? .43 : .42) - .05 * lean * m - .03 * hit, ox = x * .6 + (B ? 12 : -14), oy = hipY - 15;
    const f = at(ox, oy, m * cos(a), -sin(a), m), nk = B ? 104 : 84, sl = q % 4 < 2 ? 0 : 1, slide = [0, 1][sl] * 0 + (B ? 9 : 8) * (sin(q * PI / 2) > 0 ? Math.min(1, (q % 2) * 5) : 1 - Math.min(1, (q % 2) * 5));
    legs(x * .3, hipY + 4, bob, 27); torso(x, hipY, chY); line([[x - 18 * m, chY - 15], [ox + 12 * m, oy - 14]], DIM, 3); // strap
    const body = B ? [[-41, -4], [-36, -19], [-22, -25], [-6, -18], [6, -20], [21, -31], [29, -25], [19, -8], [17, 6], [25, 17], [17, 24], [3, 17], [-12, 23], [-28, 24], [-39, 13]]
                   : [[-39, -2], [-35, -19], [-22, -26], [-9, -20], [2, -21], [13, -29], [20, -23], [13, -8], [12, 6], [20, 18], [12, 25], [0, 18], [-10, 21], [-23, 27], [-35, 19]];
    F(map(f, body)); panel(map(f, B ? [[-8, 5], [15, 4], [18, 13], [2, 14], [-14, 19]] : [[-10, 5], [10, 4], [13, 15], [0, 14], [-12, 18]])); seam(map(f, B ? [[-8, 5], [15, 4], [18, 13], [2, 14], [-14, 19]] : [[-10, 5], [10, 4], [13, 15], [0, 14], [-12, 18]]), true);
    F(map(f, [[12, -4.4], [nk, -3.4], [nk, 3.4], [12, 4.4]])); for (let k = 1; k < 8; k++) { const X = nk - (nk - 20) * (1 - Math.pow(.86, k)) * 1.25; seam(map(f, [[X, -3.4], [X, 3.4]])); }
    F(map(f, B ? [[nk, -4], [nk + 5, -8], [nk + 19, -9], [nk + 23, -3], [nk + 18, 5], [nk, 4]] : [[nk, -4], [nk + 4, -9], [nk + 22, -10], [nk + 20, 1], [nk + 6, 5], [nk, 4]]));
    const pegs = B ? 4 : 6; for (let k = 0; k < pegs; k++) fill(ring(...f(nk + 5 + (B ? 4.2 : 2.8) * k, B ? -11.5 : -12.5), 1.8, 1.8, 6), EDGE);
    F(map(f, [[-31, -7], [-26, -7], [-26, 7], [-31, 7]])); for (const X of B ? [-13] : [-16, -2]) { fill(map(f, [[X - 2.5, -7], [X + 2.5, -7], [X + 2.5, 7], [X - 2.5, 7]]), DIM); }
    const ns = B ? 4 : 6, ring1 = (B ? hit : Math.max(hit, off)) * 1.1; for (let k = 0; k < ns; k++) { const y = -2.7 + 5.4 * k / (ns - 1), w = (k % 2 ? 1 : -1) * ring1; line(map(f, [[-28, y], [-8, y + w], [nk + 2, y * .8]]), k === 0 || k === ns - 1 ? EDGE : DIM, .7); }
    head(kind, x * 1.5, chY - 34 + bob * .5, (B ? -.05 : .05) + lean * .07 + hit * .05 * m, i);
    const shP = [x + 28 * -m, chY - 6], shF = [x + 28 * m, chY - 6], strum = B ? [-10 + 3 * hit, 3 + 5 * hit] : [-9 + 3 * cos(q * 2 * PI), 13 * cos(q * 2 * PI)], hp = f(...strum), hf = f(nk * .6 + slide, 3);
    arm(shF, hf, 33, 34, m > 0 ? 1 : -1, -a * m - 1.2 * m); for (const d of [-4, 0, 4]) line(map(f, [[nk * .6 + slide + d, 4], [nk * .6 + slide + d + 1, -4]]), EDGE, 2);
    arm(shP, hp, 33, 32, m > 0 ? 1 : -1, m > 0 ? .1 : PI - .1); shoulder(shP[0], shP[1], -m); shoulder(shF[0], shF[1], m);
  } else if (kind === 'keys') {
    const hipY = -80 + bob, chY = hipY - 56; legs(x * .3, hipY + 4, bob, 24); torso(x, hipY, chY); head(kind, x * 1.5, chY - 32 + bob * .5, lean * .08, i);
    for (const s of [-1, 1]) { limb([s * 58, -84], [s * 66, -2], 3.2, 2.6, .05); F([[s * 66 - 9, -4], [s * 66 + 9, -4], [s * 66 + 9, 0], [s * 66 - 9, 0]]); } line([[-61, -48], [61, -48]], EDGE, 2);
    F([[-72, -102], [72, -102], [80, -90], [-80, -90]]); const K = 20; for (let k = 1; k < K; k++) { const u = k / K; seam([[-70 + 140 * u, -101], [-78 + 156 * u, -91]]); }
    for (let k = 0; k < K; k++) if ([0, 1, 3, 4, 5].includes(k % 7)) { const u = (k + 1) / K; fill([[-70 + 140 * u - 1.9, -102], [-70 + 140 * u + 1.9, -102], [-75 + 150 * u + 2.1, -95.5], [-75 + 150 * u - 2.1, -95.5]], EDGE); }
    F([[-80, -90], [80, -90], [79, -78], [-79, -78]]); for (let k = 0; k < 5; k++) fill(ring(-66 + 9 * k, -84, 2.2, 2.2, 6), DIM); fill([[34, -87], [66, -87], [66, -81], [34, -81]], PLANE); seam([[34, -87], [66, -87], [66, -81], [34, -81]], true);
    const run = 9 * sin(q * PI / 2), hl = [-38 + run, -112 + 7 * hit - 4 * (1 - hit)], hr = [38 + 8 * sin(q * PI / 4), -112 + 7 * off - 4 * (1 - off)], sl = [x - 28, chY - 5], sr = [x + 28, chY - 5];
    arm(sl, hl, 27, 25, 1, 1.2); arm(sr, hr, 27, 25, -1, 1.9); shoulder(sl[0], sl[1], -1); shoulder(sr[0], sr[1], 1);
  } else {
    const hipY = -70 + bob, chY = hipY - 52, bar = q % 4 < 1 ? Math.exp(-(q % 4) * 2.5) : 0, stick = f => { const s = sin(PI * f); return Math.pow(Math.max(0, s), .75) * 40; };
    const hh = .1 + .07 * hit * cos(fr * 14), cr = -.2 + .1 * bar * cos((q % 4) * 13);
    line([[-100, -108], [-100, -3]], EDGE, 2); line([[-112, 0], [-100, -16], [-88, 0]], EDGE, 2); line([[108, -150], [104, -3]], EDGE, 2); line([[92, 0], [104, -16], [117, 0]], EDGE, 2);
    torso(x, hipY, chY); head(kind, x * 1.5, chY - 30 + bob * .5, lean * .07, i);
    F(ring(-100, -106, 25, 4.5, 14, hh)); F(ring(-100, -112 - 3 * (1 - hit), 25, 4.5, 14, hh)); fill(ring(-100, -116 - 3 * (1 - hit), 3, 2.5, 6), EDGE); F(ring(104, -152, 32, 5.5, 14, cr)); fill(ring(104, -157, 4, 2.5, 6), EDGE);
    const drum = (X, Y, a, b, d, k) => { F([[X - a, Y], [X + a, Y], [X + a * .94, Y + d], [X + a * .5, Y + d + b * .8], [X - a * .5, Y + d + b * .8], [X - a * .94, Y + d]]); panel([[X - a * .8, Y + b + 1], [X - a * .35, Y + b + 3], [X - a * .35, Y + d - 1], [X - a * .8, Y + d - 2]]); for (const u of [-.45, 0, .45]) line([[X + u * a, Y + b + 2], [X + u * a, Y + d]], DIM, 1.4); F(ring(X, Y, a, b + k, 14), PLANE); };
    drum(-24, -98, 21, 5.5, 20, 0); drum(24, -98, 21, 5.5, 20, 0); drum(68, -66, 25, 6.5, 40, off * 1.2); for (const s of [-1, 1]) line([[68 + s * 21, -28], [68 + s * 22, 0]], EDGE, 2); drum(-66, -72, 23, 6, 16, hit * 1.2); line([[-66, -52], [-66, -14]], EDGE, 2); line([[-80, 0], [-66, -16], [-52, 0]], EDGE, 2);
    const kk = 1.4 * hit; F([[-40, -66], [-26, -80], [26, -80], [40, -66], [46, -38], [40, -10], [26, 0], [-26, 0], [-40, -10], [-46, -38]]); F(ring(0, -40, 39 + kk, 39 + kk, 20)); line(ring(0, -40, 32 + kk, 32 + kk, 20), DIM, 1.6, true); panel(ring(0, -40, 26 + kk, 26 + kk, 16));
    line([[-17, -40], [-10, -40], [-6, -50], [0, -28], [6, -47], [10, -40], [17, -40]], EDGE, 2); // the lead's scope line, on the kick drum
    for (let k = 0; k < 8; k++) { const u = k * PI / 4 + PI / 8; fill(ring(39 * cos(u) * 1.02, -40 + 39 * sin(u) * 1.02, 2.4, 2.4, 6), EDGE); }
    const ul = stick(fr), ur = stick((q + .5) % 1), hl = [-46 + 4 * (ul / 40), -96 - ul * .55], hr = [50 - 2 * (ur / 40), -92 - ur * .55], sl = [x - 29, chY - 5], sr = [x + 29, chY - 5];
    const st = (h, tx, ty, up) => { const a = Math.atan2(ty - h[1], tx - h[0]) + up, c = cos(a), s = sin(a), L = 34; fill([[h[0] - c * 9 - s * 1.8, h[1] - s * 9 + c * 1.8], [h[0] + c * L - s, h[1] + s * L + c], [h[0] + c * L + s, h[1] + s * L - c], [h[0] - c * 9 + s * 1.8, h[1] - s * 9 - c * 1.8]], EDGE); fill(ring(h[0] + c * L, h[1] + s * L, 2.4, 2.4, 6), EDGE); };
    st(hl, -72, -74, ul / 40 * 1.0); st(hr, 74, -68, -ur / 40 * 1.0); arm(sl, hl, 26, 25, 1, 2.2); arm(sr, hr, 26, 25, -1, .9); shoulder(sl[0], sl[1], -1); shoulder(sr[0], sr[1], 1);
  }
  return O;
}
const f1 = v => { const s = v.toFixed(1); return s.endsWith('.0') ? s.slice(0, -2).replace(/^-0$/, '0') : s; };
for (const [kind, [w, h, fx, fy]] of Object.entries(CELL)) {
  let bad = 0, n = 0, ext = [1e9, 1e9, -1e9, -1e9];
  for (let k = 0; k < 9; k++) { let s = ''; for (let j = 0; j < 8; j++) for (const o of pose(kind, k * 8 + j)) { n++; const r = o.s ? o.w / 2 : 0; for (const [x, y] of o.p) { const X = x + fx, Y = y + fy; ext = [Math.min(ext[0], X - r), Math.min(ext[1], Y - r), Math.max(ext[2], X + r), Math.max(ext[3], Y + r)]; if (X - r < 0 || Y - r < 0 || X + r > w || Y + r > h) bad++; }
      const d = 'M' + o.p.map(([x, y]) => f1(x + fx + j * w) + ' ' + f1(y + fy)).join('L'); s += o.s ? `<path fill="none" stroke="${o.s}" stroke-width="${o.w}" stroke-linejoin="round" stroke-linecap="round" d="${d}${o.z ? 'Z' : ''}"/>` : `<path fill="${o.c}" d="${d}Z"/>`; }
    fs.writeFileSync(path.join(OUT, `band-${kind}-${k}-strip.svg`), `<svg xmlns="http://www.w3.org/2000/svg" width="${w * 8}" height="${h}" viewBox="0 0 ${w * 8} ${h}">${s}</svg>\n`); }
  console.log(kind, 'paths per pose', Math.round(n / 72), 'extent', ext.map(Math.round).join(), 'of', w + 'x' + h, bad ? 'POINTS OUTSIDE: ' + bad : 'inside');
}
