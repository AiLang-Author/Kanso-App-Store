// Kanso Assistant depth rig. Pure functions, no dependencies.
// Axes: x right, y down, z toward the viewer. "left"/"right" are screen sides, as in the v2 rig.
// Rotations are authored as [yaw, pitch, roll] in degrees:
//   yaw + = face turns to screen right, pitch + = nods down, roll + = clockwise on screen.

export const VIEW = [-65, -15, 450, 400];
export const FLOOR = 327;
const F = 720, CX = 160, CY = 190; // perspective
const INK = '#111b25';

// ---------- math ----------
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const len = a => Math.hypot(a[0], a[1], a[2]);
const norm = a => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const mv = (m, v) => [dot(m[0], v), dot(m[1], v), dot(m[2], v)];
const mm = (a, b) => a.map(r => [0, 1, 2].map(j => r[0] * b[0][j] + r[1] * b[1][j] + r[2] * b[2][j]));
const tr = m => [0, 1, 2].map(i => [m[0][i], m[1][i], m[2][i]]);
const I3 = [[1, 0, 0], [0, 1, 0], [0, 0, 1]];
const D = Math.PI / 180;
const qmul = (a, b) => [
  a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3],
  a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2],
  a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1],
  a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0]];
export function eulerQ([y = 0, p = 0, r = 0]) {
  const h = D / 2;
  const qy = [Math.cos(y * h), 0, Math.sin(y * h), 0];
  const qx = [Math.cos(p * h), -Math.sin(p * h), 0, 0];
  const qz = [Math.cos(r * h), 0, 0, Math.sin(r * h)];
  return qmul(qmul(qy, qx), qz);
}
function qm(q) {
  const l = Math.hypot(...q) || 1, [w, x, y, z] = q.map(v => v / l);
  return [
    [1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)],
    [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)],
    [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)]];
}
// transform = {m, t}: p -> m*p + t
const about = (m, pivot, to = pivot) => ({ m, t: sub(to, mv(m, pivot)) });
const chain = (a, b) => ({ m: mm(a.m, b.m), t: add(mv(a.m, b.t), a.t) });
const ap = (T, p) => add(mv(T.m, p), T.t);

// ---------- geometry built from the original polygons ----------
const pc = p => { const k = (F - p[2]) / F; return [CX + (p[0] - CX) * k, CY + (p[1] - CY) * k, p[2]]; };
const parts = {};
// faces: [{c, v:[idx], soft}]
function part(name, bone, verts, faces, opt = {}) {
  const V = opt.raw ? verts : verts.map(pc);
  const cen = mul(V.reduce(add, [0, 0, 0]), 1 / V.length);
  const FS = faces.map(f => {
    let v = f.v.slice();
    const n = newell(v.map(i => V[i]));
    const fc = mul(v.reduce((s, i) => add(s, V[i]), [0, 0, 0]), 1 / v.length);
    if (dot(n, sub(fc, cen)) < 0) v.reverse();
    return { c: f.c, v, n: norm(newell(v.map(i => V[i]))) };
  });
  // edges
  const E = new Map();
  FS.forEach((f, fi) => f.v.forEach((a, k) => {
    const b = f.v[(k + 1) % f.v.length], key = a < b ? a + '_' + b : b + '_' + a;
    if (!E.has(key)) E.set(key, { a, b, f: [] });
    E.get(key).f.push(fi);
  }));
  const th = Math.cos((opt.crease ?? 42) * D);
  const edges = [...E.values()].map(e => ({ ...e, crease: e.f.length < 2 || FS[e.f[0]].c !== FS[e.f[1]].c || dot(FS[e.f[0]].n, FS[e.f[1]].n) < th }));
  parts[name] = { name, bone, V, faces: FS, edges, decals: (opt.decals || []).map(d => ({ ...d, v: d.v.map(opt.raw ? (x => x) : pc) })), bias: opt.bias || 0, group: opt.group || name, ink: opt.ink ?? 3.5 };
}
function newell(P) {
  let n = [0, 0, 0];
  for (let i = 0; i < P.length; i++) {
    const a = P[i], b = P[(i + 1) % P.length];
    n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1]);
  }
  return n;
}
// loft between rings of equal length; caps first and last
function loft(rings, col, capF, capB) {
  const n = rings[0].length, V = rings.flat(), fs = [];
  for (let r = 0; r + 1 < rings.length; r++) for (let i = 0; i < n; i++) {
    const j = (i + 1) % n; fs.push({ c: typeof col === 'function' ? col(r, i) : col, v: [r * n + i, r * n + j, (r + 1) * n + j, (r + 1) * n + i] });
  }
  fs.push({ c: capF ?? (typeof col === 'function' ? col(0, 0) : col), v: rings[0].map((_, i) => i) });
  fs.push({ c: capB ?? capF ?? (typeof col === 'function' ? col(0, 0) : col), v: rings[0].map((_, i) => (rings.length - 1) * n + i) });
  return [V, fs];
}
const ring = (P, z, s = 1, c) => {
  c = c || [P.reduce((a, p) => a + p[0], 0) / P.length, P.reduce((a, p) => a + p[1], 0) / P.length];
  return P.map((p, i) => [c[0] + (p[0] - c[0]) * s, c[1] + (p[1] - c[1]) * s, typeof z === 'function' ? z(p, i) : z]);
};
const mirror = (P, ax = 320) => P.map(p => [ax - p[0], p[1], ...(p.length > 2 ? [p[2]] : [])]);

// --- head
{
  const M = [[91, 79], [117, 48], [160, 36], [203, 48], [229, 79], [234, 142], [209, 169], [160, 179], [111, 169], [86, 142]];
  const W = '#edf2ef', G = '#aebdc5';
  const V = [...ring(M, (p) => p[1] < 60 ? 2 : 4), ...ring(M, -34, .97, [160, 108]), ...ring(M, -64, .62, [160, 104]),
    [123, 92, 46], [160, 76, 55], [197, 92, 46], [118, 148, 38], [202, 148, 38]];
  const f = [];
  const tone = i => (i === 0 || i === 1 || i === 2 || i === 3) ? W : G; // dome is white all the way round
  for (let r = 0; r < 2; r++) for (let i = 0; i < 10; i++) { const j = (i + 1) % 10; f.push({ c: tone(i), v: [r * 10 + i, r * 10 + j, r * 10 + 10 + j, r * 10 + 10 + i] }); }
  f.push({ c: W, v: [20, 21, 22, 23, 24] }, { c: G, v: [20, 24, 25, 26, 27, 28, 29] });
  f.push({ c: W, v: [0, 1, 30] }, { c: W, v: [1, 2, 31, 30] }, { c: W, v: [2, 3, 32, 31] }, { c: W, v: [3, 4, 32] });
  f.push({ c: G, v: [0, 30, 33, 9] }, { c: G, v: [9, 33, 8] }, { c: G, v: [30, 31, 32, 34, 33] }, { c: G, v: [32, 4, 5, 34] }, { c: G, v: [34, 5, 6] }, { c: G, v: [33, 34, 6, 7, 8] });
  part('skull', 'head', V, f, { group: 'head', crease: 62 });

  const zv = x => { const d = Math.abs(x - 160); return d < 36 ? 65 - d * .17 : 58.9 - (d - 36) * 1.0; };
  const O = [[99, 99], [124, 90], [160, 100], [196, 90], [221, 99], [216, 136], [186, 151], [160, 150], [134, 151], [104, 136]];
  const vv = [...O.map(p => [p[0], p[1], zv(p[0])]), ...O.map(p => [160 + (p[0] - 160) * .98, p[1], zv(p[0]) - 13])];
  const N = '#192936', vf = [[0, 1, 8, 9], [1, 2, 7, 8], [2, 3, 6, 7], [3, 4, 5, 6]].map(v => ({ c: N, v }));
  for (let i = 0; i < 10; i++) { const j = (i + 1) % 10; vf.push({ c: '#22343f', v: [i, j, 10 + j, 10 + i] }); }
  vf.push({ c: N, v: O.map((_, i) => 10 + i) });
  part('visor', 'head', vv, vf, { group: 'head', crease: 50 });
  parts.visor.zv = zv;

  const J = [[99, 139, 25], [134, 151, 60], [160, 139, 67], [186, 151, 60], [221, 139, 25], [209, 169, 26], [160, 179, 44], [111, 169, 26]];
  const jv = [...J, ...J.map(p => [160 + (p[0] - 160) * .96, p[1], 6])], C = '#d7e1e4';
  const jf = [{ c: C, v: [0, 1, 7] }, { c: C, v: [1, 2, 6, 7] }, { c: C, v: [2, 3, 5, 6] }, { c: C, v: [3, 4, 5] }];
  for (let i = 0; i < 8; i++) { const j = (i + 1) % 8; jf.push({ c: '#aebdc5', v: [i, j, 8 + j, 8 + i] }); }
  jf.push({ c: C, v: [8, 9, 10, 11, 12, 13, 14, 15] });
  part('jaw', 'head', jv, jf, { group: 'head', crease: 58 });

  const m1 = [[137, 153], [183, 153], [175, 168], [145, 168]];
  part('mouth-plate', 'head', ...loft([ring(m1, (p) => p[1] < 160 ? 70 : 66), ring(m1, 42)], '#293945', '#344452'), { group: 'head' });

  const ear = [[86, 105], [76, 109], [76, 144], [92, 153], [101, 133], [97, 107]];
  for (const [s, P] of [['left', ear], ['right', mirror(ear)]]) {
    const zz = k => (p, i) => k * (i === 1 || i === 2 ? 11 : 19) + 0;
    part(s + '-ear', 'head', ...loft([ring(P, zz(1)), ring(P, zz(-1))], '#687e8c'), { group: 'head' });
  }
  const horn = [[158, 78], [123, 58], [105, 25], [150, 53], [160, 66]];
  for (const [s, P] of [['left', horn], ['right', mirror(horn)]]) {
    const z = d => (p, i) => [62, 42, 22, 48, 60][i] + d;
    part(s + '-horn', 'head', ...loft([ring(P, z(0)), ring(P, z(-9), .97)], '#c98f33', '#e6ad47', '#c98f33'), { group: 'head' });
  }
  const gem = [[151, 41], [169, 41], [173, 65], [160, 79], [147, 65]];
  part('crest', 'head', ...loft([ring(gem, (p) => p[1] < 50 ? 50 : 70), ring(gem, (p) => p[1] < 50 ? 14 : 40)], '#344452'), {
    group: 'head', decals: [{ c: '#63e3d5', v: [[156, 47, 53.6], [164, 47, 53.6], [164, 62, 66], [156, 62, 66]] }] });
  part('neck', 'chest', ...loft([ring([[143, 157], [177, 157], [177, 182], [143, 182]], 15), ring([[143, 157], [177, 157], [177, 182], [143, 182]], -20)], '#293945'));
}
// --- body
{
  const B = [[112, 171], [208, 171], [219, 207], [204, 243], [116, 243], [101, 207]];
  part('torso', 'chest', ...loft([ring(B, p => p[1] < 180 ? 14 : 22, 1), ring(B, -26, .94)], '#293945'), { bias: -4 });
  const P = [[111, 180], [160, 192], [209, 180], [200, 222], [160, 239], [120, 222]];
  const zp = [20, 40, 20, 26, 34, 26];
  const V = [...P.map((p, i) => [...p, zp[i]]), [124, 213, 30], [147, 219, 40], [196, 213, 30], [173, 219, 40], ...P.map(p => [...p, 6])];
  const f = [{ c: '#edf2ef', v: [0, 1, 7, 6] }, { c: '#d7e1e4', v: [2, 1, 9, 8] }, { c: '#aebdc5', v: [6, 7, 4, 5] }, { c: '#aebdc5', v: [8, 9, 4, 3] }, { c: '#aebdc5', v: [1, 9, 4, 7] }, { c: '#aebdc5', v: [0, 6, 5] }, { c: '#aebdc5', v: [2, 8, 3] }];
  for (let i = 0; i < 6; i++) { const j = (i + 1) % 6; f.push({ c: '#8b9da8', v: [i, j, 10 + j, 10 + i] }); }
  f.push({ c: '#8b9da8', v: [10, 11, 12, 13, 14, 15] });
  part('chest-plate', 'chest', V, f, { crease: 60, group: 'torso' });
  const g = [[151, 198], [169, 198], [177, 213], [160, 226], [143, 213]];
  part('core', 'chest', ...loft([ring(g, 47), ring(g, 28)], '#263744'), { group: 'torso', decals: [{ c: '#63e3d5', id: 'core', v: [[156, 204], [164, 204], [169, 212], [160, 219], [151, 212]].map(p => [...p, 47.5]) }] });
  // backpack: gives the back view something to read
  const bp = [[128, 178], [192, 178], [198, 224], [122, 224]];
  part('backpack', 'chest', ...loft([ring(bp, -22), ring(bp, -40, .86)], '#637987'), { group: 'torso' });
  const S = [[122, 239], [160, 239], [160, 258], [142, 271], [112, 263]], zs = [22, 27, 30, 28, 25];
  for (const [nm, Q] of [['skirt-left', S], ['skirt-right', mirror(S)]])
    part(nm, 'pelvis', ...loft([Q.map((p, i) => [...p, zs[i]]), Q.map((p, i) => [p[0], p[1], -zs[i] * .95])], '#566b78', '#637987'), { group: 'torso', bias: 2 });
  const b = [[148, 241], [172, 241], [172, 255], [148, 255]];
  part('belt', 'pelvis', ...loft([ring(b, 34), ring(b, 18)], '#c98f33', '#e6ad47'), { group: 'torso', bias: 2 });
}
// --- katana on the back
{
  const box = (P, z0, z1, c, cf) => loft([ring(P, z1), ring(P, z0)], c, cf);
  part('scabbard', 'katana', ...box([[214, 229], [270, 59], [282, 63], [229, 235]], -54, -43, '#2b3844', '#354352'), { group: 'sheathed-katana' });
  part('grip', 'katana', ...box([[261, 84], [274, 45], [287, 49], [274, 88]], -56, -41, '#94a4ab', '#b9c6cb'), { group: 'sheathed-katana', decals: [
    { line: 1, v: [[270, 55, -40.5], [281, 65, -40.5]] }, { line: 1, v: [[266, 66, -40.5], [277, 76, -40.5]] }] });
  part('guard', 'katana', ...box([[257, 82], [282, 90], [279, 98], [254, 90]], -60, -37, '#c98f33', '#e6ad47'), { group: 'sheathed-katana' });
}
// --- arms
for (const s of ['left', 'right']) {
  const mx = P => s === 'left' ? P : mirror(P), g = s + '-arm';
  const U = mx([[99, 193], [83, 233], [98, 247], [116, 207]]);
  part(s + '-upperarm', s + 'U', ...loft([ring(U, 10), ring(U, -10)], '#344452'), { group: g, bias: -3 });
  const A = mx([[82, 218], [108, 231], [99, 261], [74, 253], [70, 238]]);
  part(s + '-forearm', s + 'F', ...loft([ring(A, 14, 1), ring(A, -14, 1)], '#b9c7cd', '#d7e1e4'), { group: g });
  const H = mx([[76, 253], [98, 261], [93, 276], [75, 274], [68, 264]]);
  part(s + '-hand', s + 'H', ...loft([ring(H, 10), ring(H, -10)], '#293945'), { group: g, bias: -1 });
  const P = mx([[98, 175], [75, 183], [66, 210], [97, 219], [115, 196], [110, 179]]);
  const Q = mx([[75, 183], [66, 210], [77, 213], [89, 184]]);
  const zf = k => (p, i) => k * [21, 19, 19, 23, 22, 20][i];
  part(s + '-pauldron', s + 'S', ...loft([ring(P, zf(1)), ring(P, zf(-1))], (r, i) => i === 1 ? '#708693' : '#c6d1d5', '#edf2ef'), { group: g, bias: 3,
    decals: [{ c: '#708693', ink: 1, v: Q.map(p => [...p, 20]) }, { c: '#708693', ink: 1, back: 1, v: Q.map(p => [...p, -20]) }] });
}
// --- legs (not perspective-corrected, so soles stay flat on the floor)
for (const s of ['left', 'right']) {
  const mx = P => s === 'left' ? P : mirror(P, 322), g = s + '-leg', o = { group: g, raw: 1 };
  const T = mx([[122, 250], [153, 252], [150, 295], [119, 296]]);
  part(s + '-thigh', s + 'T', ...loft([ring(T, 13), ring(T, -13)], '#344452'), { ...o, bias: -3 });
  const C = mx([[116, 280], [152, 280], [156, 318], [110, 318], [108, 308]]);
  const zc = (p, i) => [19, 19, 17, 17, 18][i];
  part(s + '-shin', s + 'C', ...loft([ring(C, zc), ring(C, -13)], '#b9c7cd', '#d5dfe2'), { ...o,
    decals: [{ c: '#667d89', ink: 1, v: mx([[116, 280], [152, 280], [147, 293], [118, 293]]).map(p => [...p, 19.5]) }] });
  const f = mx([[110, 314], [156, 314], [156, 327], [108, 327]]);
  const top = 314, FV = [...f.map((p, i) => [p[0], i < 2 ? top + 2 : p[1], 32]), ...f.map(p => [...p, -18])];
  const [, FF] = loft([f.map(p => [...p, 0]), f.map(p => [...p, 1])], '#293945');
  const x0 = Math.min(f[2][0], f[3][0]) + 7, x1 = Math.max(f[2][0], f[3][0]) - 7;
  part(s + '-foot', s + 'A', FV, FF, { ...o, decals: [
    { c: '#667d89', v: [[x0, 327.4, 26], [x1, 327.4, 26], [x1, 327.4, 8], [x0, 327.4, 8]], up: 1 },
    { c: '#667d89', v: [[x0, 327.4, 2], [x1, 327.4, 2], [x1, 327.4, -12], [x0, 327.4, -12]], up: 1 }] });
}

// fingers are generated per frame from the "open" and "point" channels
function fingerParts(s, open, point) {
  const out = [], sg = s === 'left' ? 1 : -1, X = x => s === 'left' ? x : 320 - x;
  const box = (nm, cx, cy, ang, w, L, d, zc = 0) => {
    const a = ang * sg * D, u = [Math.sin(a), Math.cos(a)], n = [u[1], -u[0]], c = [X(cx), cy];
    const P = [[-w, -3], [w, -3], [w * .8, L], [-w * .8, L]].map(([p, q]) => [c[0] + n[0] * p + u[0] * q, c[1] + n[1] * p + u[1] * q]);
    const [V, f] = loft([ring(P, zc + d), ring(P, zc - d)], '#5b7381');
    out.push(mk(s + nm, s + 'H', V, f, s + '-arm', 3));
  };
  if (open > .06) {
    box('-f1', 89, 272, 16, 6.4, 18 * open, 7); box('-f2', 77, 270, -14, 6.4, 17 * open, 7);
    box('-th', 92, 263, 74, 5.4, 18 * open, 6.5);
  }
  if (point > .06) { box('-ix', 86, 272, 2, 5.6, 24 * point, 6.5); if (open <= .06) box('-th', 92, 262, 66, 5, 12 * point, 6); }
  return out;
}
function mk(name, bone, V, f, group, ink) { part(name, bone, V, f, { group, ink }); const p = parts[name]; delete parts[name]; return p; }

for (const p of Object.values(parts)) if (/thigh|upperarm/.test(p.name)) p.limb = 1; else if (/shin|forearm|pauldron/.test(p.name)) p.limb = 2;
const BASE = { ...parts };

// ---------- joints ----------
const J = {
  pelvis: [160, 250, 0], waist: [160, 240, -2], neck: [160, 172, -6], katana: [222, 212, -48],
  left: { S: [98, 192, 0], E: [90, 233, 0], W: [86, 258, 0], H: [137, 254, 0], K: [135, 286, 0], A: [133, 316, 0] },
  right: { S: [222, 192, 0], E: [230, 233, 0], W: [234, 258, 0], H: [185, 254, 0], K: [187, 286, 0], A: [189, 316, 0] },
};
function basis(d, n) { const r = cross(n, d); return tr([d, r, n]); }
// Smallest rotation taking a to b. Arm twist is measured from a forward-down reference, so the only
// direction with no stable answer is up-and-behind, where a hand never goes: no sudden flips.
const swing = (a, b) => { const c = dot(a, b), x = cross(a, b), k = 1 / Math.max(1e-4, 1 + c); return [
  [c + k * x[0] * x[0], k * x[0] * x[1] - x[2], k * x[0] * x[2] + x[1]],
  [k * x[1] * x[0] + x[2], c + k * x[1] * x[1], k * x[1] * x[2] - x[0]],
  [k * x[2] * x[0] - x[1], k * x[2] * x[1] + x[0], c + k * x[2] * x[2]]]; };
function ik(S, E0, W0, T, pole, pole0, S0, maxStretch, chestM) {
  const L1 = len(sub(E0, S0)), L2 = len(sub(W0, E0));
  let v = sub(T, S), d = len(v); const dir = norm(v);
  let k = 1; const R = (L1 + L2) * .995;
  if (d > R) { k = Math.min(d / R, maxStretch); d = Math.min(d, R * k); }
  const lo = Math.abs(L1 - L2) + 7; if (d < lo) d = lo;
  const l1 = L1 * k, l2 = L2 * k;
  let p = sub(pole, mul(dir, dot(pole, dir))); p = len(p) < 1e-3 ? [0, 0, 1] : norm(p);
  const a = Math.max(-1, Math.min(1, (l1 * l1 + d * d - l2 * l2) / (2 * l1 * d))), sn = Math.sqrt(1 - a * a);
  const E = add(S, add(mul(dir, l1 * a), mul(p, l1 * sn))), W = add(S, mul(dir, d));
  const n = norm(cross(dir, p));
  const seg = (A0, B0, A, B) => {
    const d0 = norm(sub(B0, A0)), p0 = norm(sub(pole0, mul(d0, dot(pole0, d0)))), n0 = norm(cross(d0, p0));
    const d1 = norm(sub(B, A));
    const ref = norm([S0[0] < 160 ? -.4 : .4, .6, .7]);
    const m = chestM ? mm(chestM, mm(swing(ref, mv(tr(chestM), d1)), tr(swing(ref, d0)))) : mm(basis(d1, n), tr(basis(d0, n0)));
    // stretch along the bone
    const sc = I3.map((r, i) => r.map((x, j) => x + (k - 1) * d0[i] * d0[j]));
    return { full: about(mm(m, sc), A0, A), m };
  };
  const up = seg(S0, E0, S, E), lo2 = seg(E0, W0, E, W);
  return { U: up.full, L: lo2.full, mL: lo2.m, mU: up.m, W, E };
}

// channel list: name -> size (4 = rotation)
export const CHANNELS = {
  pos: 3, root: 4, waist: 4, head: 4, headPos: 3, squash: 1, kat: 4, katPos: 3,
  handL: 3, handR: 3, handLw: 1, handRw: 1, poleL: 3, poleR: 3, wristL: 4, wristR: 4, openL: 1, openR: 1, pointL: 1, pointR: 1, shL: 3, shR: 3,
  footL: 3, footR: 3, ankL: 4, ankR: 4, kneeL: 3, kneeR: 3,
  eyeL: 1, eyeR: 1, happy: 1, sad: 1, lookX: 1, lookY: 1,
};
export const REST = {
  pos: [0, 0, 0], root: [0, 0, 0], waist: [0, 0, 0], head: [0, 0, 0], headPos: [0, 0, 0], squash: 1, kat: [0, 0, 0], katPos: [0, 0, 0],
  handL: J.left.W, handR: J.right.W, handLw: 0, handRw: 0, poleL: [0, 0, -1], poleR: [0, 0, -1], wristL: [0, 0, 0], wristR: [0, 0, 0],
  openL: 0, openR: 0, pointL: 0, pointR: 0, shL: [0, 0, 0], shR: [0, 0, 0],
  footL: J.left.A, footR: J.right.A, ankL: [0, 0, 0], ankR: [0, 0, 0], kneeL: [0, 0, 1], kneeR: [0, 0, 1],
  eyeL: 1, eyeR: 1, happy: 0, sad: 0, lookX: 0, lookY: 0,
};
export function compile(p) { // euler -> quaternion, scalars -> arrays
  const o = {};
  for (const k in CHANNELS) { const v = p[k] ?? REST[k]; o[k] = CHANNELS[k] === 4 ? (v.length === 4 ? v : eulerQ(v)) : CHANNELS[k] === 1 ? [+v] : v.slice(); }
  return o;
}

// ---------- pose -> bone transforms ----------
export function solve(c) {
  const B = {}, sq = c.squash[0], sx = 1 / Math.sqrt(sq);
  B.pelvis = about(qm(c.root), J.pelvis, add(J.pelvis, c.pos));
  B.chest = chain(B.pelvis, about(qm(c.waist), J.waist));
  B.head = chain(B.chest, about(qm(c.head), J.neck, add(J.neck, c.headPos)));
  B.katana = chain(B.chest, about(qm(c.kat), J.katana, add(J.katana, c.katPos)));
  for (const s of ['left', 'right']) {
    const K = s === 'left' ? 'L' : 'R', j = J[s];
    const S = ap(B.chest, add(j.S, c['sh' + K]));
    const w = c['hand' + K + 'w'][0], tl = c['hand' + K];
    const T = add(mul(ap(B.chest, tl), 1 - w), mul(tl, w));
    const arm = ik(S, j.E, j.W, T, mv(B.chest.m, c['pole' + K]), [0, 0, -1], j.S, 1.42, B.chest.m);
    B[s + 'U'] = arm.U; B[s + 'F'] = arm.L;
    B[s + 'H'] = about(mm(arm.mL, qm(c['wrist' + K])), j.W, arm.W);
    // pauldron follows the arm part-way
    const half = mm(B.chest.m, qm(slerpHalf(mm(tr(B.chest.m), arm.mU), .55)));
    B[s + 'S'] = about(half, j.S, S);
    const H = ap(B.pelvis, j.H);
    const leg = ik(H, j.K, j.A, c['foot' + K], mv(B.pelvis.m, c['knee' + K]), [0, 0, 1], j.H, 1.12);
    B[s + 'T'] = leg.U; B[s + 'C'] = leg.L; B[s + 'A'] = about(qm(c['ank' + K]), j.A, leg.W);
  }
  B.fix = p => [CX + (p[0] - CX - c.pos[0]) * sx + c.pos[0], FLOOR + (p[1] - FLOOR) * sq, p[2]];
  return B;
}
function slerpHalf(m, t) {
  const tc = m[0][0] + m[1][1] + m[2][2]; let q;
  if (tc > 0) { const s = Math.sqrt(tc + 1) * 2; q = [s / 4, (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s]; }
  else {
    const i = m[0][0] > m[1][1] && m[0][0] > m[2][2] ? 0 : m[1][1] > m[2][2] ? 1 : 2, a = (i + 1) % 3, b = (i + 2) % 3;
    const s = Math.sqrt(1 + m[i][i] - m[a][a] - m[b][b]) * 2; q = [0, 0, 0, 0];
    q[0] = (m[b][a] - m[a][b]) / s; q[i + 1] = s / 4; q[a + 1] = (m[a][i] + m[i][a]) / s; q[b + 1] = (m[b][i] + m[i][b]) / s;
  }
  if (q[0] < 0) q = q.map(x => -x);
  const h = Math.acos(Math.min(1, q[0])), sn = Math.sin(h); if (sn < 1e-4) return q;
  const k = Math.sin(t * h) / sn; return [Math.cos(t * h), q[1] * k, q[2] * k, q[3] * k];
}

const proj = p => { const k = F / (F - p[2]); return [CX + (p[0] - CX) * k, CY + (p[1] - CY) * k, p[2]]; };
const L = norm([-.42, -.62, .66]);
function shade(hex, n, amt = .34) {
  const k = 1 + amt * (dot(n, L) - L[2]), v = [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16));
  const cool = [.96, 1, 1.05], o = v.map((x, i) => Math.max(0, Math.min(255, Math.round(k < 1 ? x * (1 - (1 - k) * (2 - cool[i])) : x + (255 - x) * (k - 1) * .6))));
  return '#' + o.map(x => x.toString(16).padStart(2, '0')).join('');
}
const area = P => { let a = 0; for (let i = 0; i < P.length; i++) { const p = P[i], q = P[(i + 1) % P.length]; a += p[0] * q[1] - q[0] * p[1]; } return a / 2; };

// eyes: six-point shapes lying on the visor surface
function eyeShape(s, c) {
  const open = Math.max(.05, c[s === 'left' ? 'eyeL' : 'eyeR'][0]), hp = c.happy[0], sd = c.sad[0];
  const T0 = [[110, 111], [129, 114.6], [148, 118]], B0 = [[112, 123], [128.5, 126], [145, 129]];
  const lx = c.lookX[0], ly = c.lookY[0], pts = [];
  const lerp = (a, b, t) => a + (b - a) * t;
  const hT = [[110, 121], [129, 107], [148, 121]], hB = [[115, 126], [129, 115], [143, 126]];
  const sT = [[111, 123], [129, 114], [147, 108]], sB = [[112, 131], [129, 127], [147, 123]];
  const mixp = (a, h, sP, i) => [lerp(lerp(a[i][0], sP[i][0], sd), h[i][0], hp), lerp(lerp(a[i][1], sP[i][1], sd), h[i][1], hp)];
  const Tt = [0, 1, 2].map(i => mixp(T0, hT, sT, i)), Bb = [0, 1, 2].map(i => mixp(B0, hB, sB, i));
  for (let i = 0; i < 3; i++) { const m = (Tt[i][1] + Bb[i][1]) / 2 + (1 - Math.min(1, open)) * 2; Tt[i][1] = m + (Tt[i][1] - m) * open; Bb[i][1] = m + (Bb[i][1] - m) * open; }
  const all = [...Tt, Bb[2], Bb[1], Bb[0]].map(([x, y]) => {
    let X = (s === 'left' ? x : 320 - x) + lx; X = Math.max(103, Math.min(217, X));
    return pc([X, y + ly, parts.visor.zv(X) + .8]);
  });
  return all;
}

// ---------- render: pose -> ordered draw list ----------
const r1 = x => { const v = Math.round(x * 10) / 10; return Object.is(v, -0) ? 0 : v; };
const poly = P => 'M' + P.map(p => r1(p[0]) + ' ' + r1(p[1])).join('L') + 'Z';
export function draw(c) {
  const B = solve(c), list = [];
  const all = [...Object.values(BASE), ...fingerParts('left', c.openL[0], c.pointL[0]), ...fingerParts('right', c.openR[0], c.pointR[0])];
  let minY = -1e9;
  for (const p of all) {
    const T = B[p.bone], W = p.V.map(v => B.fix(ap(T, v))), S = W.map(proj);
    for (const w of W) if (w[1] > minY) minY = w[1];
    const fs = p.faces.map(f => {
      const P = f.v.map(i => S[i]), a = area(P), vis = a > .05;
      return { f, P, vis, z: P.reduce((s, q) => s + q[2], 0) / P.length };
    });
    const vis = fs.filter(f => f.vis).sort((a, b) => a.z - b.z);
    if (!vis.length) continue;
    const xs = S.map(q => q[0]), ys = S.map(q => q[1]);
    list.push({ p, W, S, fs, vis, x0: Math.min(...xs), x1: Math.max(...xs), y0: Math.min(...ys), y1: Math.max(...ys), z: S.reduce((s, q) => s + q[2], 0) / S.length });
  }
  const order = sortParts(list), out = [];
  for (const o of order) {
    const items = [], T = B[o.p.bone];
    for (const f of o.vis) {
      const n = norm(newell(f.f.v.map(i => o.W[i])));
      items.push({ d: poly(f.P), fill: shade(f.f.c, n, o.p.name === 'jaw' ? .2 : .34) });
    }
    const segs = [];
    for (const e of o.p.edges) {
      const v = e.f.filter(i => o.fs[i].vis).length;
      if (v && (e.crease || v < e.f.length)) segs.push([e.a, e.b]);
    }
    items.push({ d: chainSegs(segs, o.S), ink: o.p.ink });
    // details painted on the surface
    const dec = o.p.decals.slice();
    if (o.p.name === 'visor') for (const s of ['left', 'right']) dec.push({ c: '#63e3d5', id: s + '-eye', glow: 1, v: eyeShape(s, c) });
    for (const d of dec) {
      const wv = d.v.map(v => B.fix(ap(T, v))), P = wv.map(proj);
      if (d.line) { // visible only with the front of its part
        if (!o.fs[o.fs.length - 2].vis) continue;
        items.push({ d: 'M' + P.map(p => r1(p[0]) + ' ' + r1(p[1])).join('L'), ink: 3 }); continue;
      }
      let ref = d.v.map(v => v), a = area(P);
      const a0 = d.up ? areaUp(ref) : area(ref) * (d.back ? -1 : 1);
      if (a * Math.sign(a0) <= .3) continue;
      const n = norm(newell(wv));
      const nn = dot(n, [0, 0, 1]) < 0 ? mul(n, -1) : n;
      items.push({ d: poly(P), fill: d.glow || d.id === 'core' ? d.c : shade(d.c, nn), ink: d.ink ? 3.5 : 0, id: d.id });
    }
    if (o.p.name === 'mouth-plate') {
      const plate = o.fs[o.fs.length - 2].vis, H = q => proj(B.fix(ap(T, pc([q[0], q[1], 70 - (q[1] - 153) * .27 + .4]))));
      const a = H([145, 160]), b = H([175, 160]), u = H([160, 156]), v = H([160, 164]);
      const m = [(b[0] - a[0]) / 30, (b[1] - a[1]) / 30, (v[0] - u[0]) / 8, (v[1] - u[1]) / 8];
      const mid = H([160, 160]);
      items.push({ mouth: [...m, mid[0] - m[0] * 160 - m[2] * 160, mid[1] - m[1] * 160 - m[3] * 160].map(x => Math.round(x * 1e4) / 1e4), visible: plate });
    }
    out.push({ part: o.p.name, group: o.p.group, items });
  }
  // contact shadow
  const h = B.pelvis, feet = [c.footL, c.footR], up = -mv(h.m, [0, -1, 0])[1];
  const ex = [];
  for (const o of list) for (const w of o.W) if (w[1] > FLOOR - 95) ex.push(w);
  const air = Math.max(0, FLOOR - minY), pts = ex.length ? ex : list.flatMap(o => o.W);
  const X0 = Math.min(...pts.map(p => p[0])), X1 = Math.max(...pts.map(p => p[0])), zc = pts.reduce((s, p) => s + p[2], 0) / pts.length;
  const cc = proj([(X0 + X1) / 2, FLOOR, zc]), k = 1 / (1 + air / 70);
  const shadow = { cx: r1(cc[0]), cy: r1(cc[1] + 1), rx: r1((X1 - X0) / 2 * .98 * (.55 + .45 * k)), ry: r1(9.5 * (.6 + .4 * k)), o: Math.round(.2 * k * 100) / 100 };
  return { groups: out, shadow, minY };
}
const areaUp = P => { let a = 0; for (let i = 0; i < P.length; i++) { const p = P[i], q = P[(i + 1) % P.length]; a += p[0] * q[2] - q[0] * p[2]; } return -a / 2; };

function chainSegs(segs, S) {
  const left = segs.slice(), out = [];
  while (left.length) {
    const [a, b] = left.pop(), path = [a, b]; let hit = true;
    while (hit) {
      hit = false;
      for (let i = 0; i < left.length; i++) {
        const [p, q] = left[i], e = path[path.length - 1];
        if (p === e || q === e) { path.push(p === e ? q : p); left.splice(i, 1); hit = true; break; }
        if (p === path[0] || q === path[0]) { path.unshift(p === path[0] ? q : p); left.splice(i, 1); hit = true; break; }
      }
      if (path[0] === path[path.length - 1]) break;
    }
    const closed = path[0] === path[path.length - 1]; if (closed) path.pop();
    out.push('M' + path.map(i => r1(S[i][0]) + ' ' + r1(S[i][1])).join('L') + (closed ? 'Z' : ''));
  }
  return out.join('');
}

// front-surface depth of a part at a screen point, or null
function depthAt(o, x, y) {
  let best = null;
  for (const f of o.vis) {
    const P = f.P;
    for (let i = 1; i + 1 < P.length; i++) {
      const a = P[0], b = P[i], c = P[i + 1], d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1]);
      if (Math.abs(d) < 1e-6) continue;
      const u = ((b[1] - c[1]) * (x - c[0]) + (c[0] - b[0]) * (y - c[1])) / d, v = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / d;
      if (u >= -1e-6 && v >= -1e-6 && u + v <= 1 + 1e-6) { const z = u * a[2] + v * b[2] + (1 - u - v) * c[2]; if (best === null || z > best) best = z; }
    }
  }
  return best;
}
function sortParts(L) {
  const n = L.length, w = Array.from({ length: n }, () => new Float64Array(n)); // w[i][j]>0: i drawn before j
  for (let i = 0; i < n; i++) for (let j = i + 1; j < n; j++) {
    const a = L[i], b = L[j], x0 = Math.max(a.x0, b.x0), x1 = Math.min(a.x1, b.x1), y0 = Math.max(a.y0, b.y0), y1 = Math.min(a.y1, b.y1);
    if (x1 <= x0 || y1 <= y0) continue;
    let s = 0, hits = 0; const N = 8;
    for (let u = 0; u < N; u++) for (let v = 0; v < N; v++) {
      const x = x0 + (x1 - x0) * (u + .5) / N, y = y0 + (y1 - y0) * (v + .5) / N;
      const za = depthAt(a, x, y); if (za === null) continue; const zb = depthAt(b, x, y); if (zb === null) continue;
      hits++;
      s += Math.max(-25, Math.min(25, (zb + b.p.bias) - (za + a.p.bias)));
    }
    if (s && a.p.group === b.p.group && a.p.limb && b.p.limb) s += (b.p.limb - a.p.limb) * 9 * hits;
    if (s > 0) w[i][j] = s; else if (s < 0) w[j][i] = -s;
  }
  const left = new Set(L.map((_, i) => i)), out = [];
  while (left.size) {
    let best = -1, bs = Infinity, bz = Infinity;
    for (const i of left) { let s = 0; for (const j of left) s += w[j][i]; if (s < bs - 1e-9 || (Math.abs(s - bs) <= 1e-9 && L[i].z < bz)) { bs = s; bz = L[i].z; best = i; } }
    out.push(L[best]); left.delete(best);
  }
  return out;
}

export const QUIET = 'M145 160L175 160';
export function toSVG(fr, { mouth = QUIET, shadow = true, inner = false } = {}) {
  const [x, y, w, h] = VIEW; let s = '';
  if (shadow) s += `<ellipse id="ground-shadow" cx="${fr.shadow.cx}" cy="${fr.shadow.cy}" rx="${fr.shadow.rx}" ry="${fr.shadow.ry}" fill="${INK}" fill-opacity="${fr.shadow.o}"/>`;
  s += `<g id="character" fill="none" stroke="${INK}" stroke-width="3.5" stroke-linejoin="round" stroke-linecap="round">`;
  for (const g of fr.groups) {
    s += `<g id="${g.part}">`;
    for (const i of g.items) {
      if (i.mouth) { if (i.visible) s += `<g id="mouth" transform="matrix(${i.mouth.join(' ')})"><path id="voice-trace" fill="none" stroke="#63e3d5" stroke-width="2" d="${mouth}"/></g>`; continue; }
      if (!i.d) continue;
      const id = i.id ? ` id="${i.id}"` : '';
      if (i.fill) s += `<path${id} fill="${i.fill}" ${i.ink ? '' : i.id ? 'stroke="none" ' : `stroke="${i.fill}" stroke-width=".7" `}d="${i.d}"/>`;
      else s += `<path ${i.ink === 3.5 ? '' : `stroke-width="${i.ink}" `}d="${i.d}"/>`;
    }
    s += '</g>';
  }
  s += '</g>';
  return inner ? s : `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="${x} ${y} ${w} ${h}">${s}</svg>`;
}
export function mouthMatrix(fr) { for (const g of fr.groups) for (const i of g.items) if (i.mouth) return i.visible ? i.mouth : null; return null; }

// ---------- clip sampling ----------
// keys: [{t, p(compiled), e}] . Curves pass through keys without stopping unless e === 'hold'.
export function sampler(clip) {
  const K = clip.keys, n = K.length, dur = clip.dur, loop = clip.loop;
  const lag = clip.lag || {};
  const tan = (k, ch, i, s) => { // finite-difference tangent, clamped to avoid overshoot
    const q = (m) => K[m].p[ch][i] * (s ? s[m] : 1);
    if (K[k].e === 'hold') return 0;
    let a, b, ta, tb;
    if (k === 0) { if (!loop) return 0; a = n - 2; ta = K[a].t - dur; } else { a = k - 1; ta = K[a].t; }
    if (k === n - 1) { if (!loop) return 0; b = 1; tb = K[b].t + dur; } else { b = k + 1; tb = K[b].t; }
    const d1 = (q(k) - q(a)) / (K[k].t - ta), d2 = (q(b) - q(k)) / (tb - K[k].t);
    if (d1 * d2 <= 0) return 0;
    return 2 * d1 * d2 / (d1 + d2) ;
  };
  const cache = {};
  for (const ch in CHANNELS) {
    const N = CHANNELS[ch]; let sg = null;
    if (N === 4) { sg = [1]; for (let m = 1; m < n; m++) { let d = 0; for (let i = 0; i < 4; i++) d += K[m].p[ch][i] * K[m - 1].p[ch][i]; sg.push(d < 0 ? -sg[m - 1] : sg[m - 1]); } }
    cache[ch] = { sg, T: K.map((_, k) => Array.from({ length: N }, (_, i) => tan(k, ch, i, sg))) };
  }
  const at = (ch, t) => {
    if (loop) t = ((t % dur) + dur) % dur; else t = Math.max(0, Math.min(dur, t));
    let k = 0; while (k < n - 2 && t >= K[k + 1].t) k++;
    const h = K[k + 1].t - K[k].t, u = (t - K[k].t) / h, { sg, T } = cache[ch], u2 = u * u, u3 = u2 * u;
    const r = K[k].p[ch].map((v, i) => {
      const a = v * (sg ? sg[k] : 1), b = K[k + 1].p[ch][i] * (sg ? sg[k + 1] : 1);
      return (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * h * T[k][i] + (-2 * u3 + 3 * u2) * b + (u3 - u2) * h * T[k + 1][i];
    });
    if (sg) { const l = Math.hypot(...r) || 1; return r.map(x => x / l); }
    return r;
  };
  const f = t => {
    const c = {};
    for (const ch in CHANNELS) {
      let L = lag[ch] || 0; // follow-through: later channels settle later, and still land on the last key
      let tt = t - L; if (!loop && L) { const s = dur - L; tt = t < L ? 0 : (t - L) / s * dur; }
      c[ch] = at(ch, loop ? tt : tt);
    }
    if (clip.post) clip.post(c, t, dur);
    const low = bodyLow(c); if (low > 328) c.pos[1] -= low - 328;
    return c;
  };
  // sword sway: a damped spring dragged by the upper body
  const step = 1 / 120, total = Math.ceil(dur / 1000 / step), sway = [];
  let x = 0, v = 0, y = 0, vy = 0; const w = 15, z = .32;
  const lean = c => { const m = solve(c).chest.m; return [Math.atan2(m[1][0], m[0][0]) , c.pos[0] * .006 , c.pos[1] * .007 * c.squash[0]]; };
  const ang = i => { const c = f(i / total * dur); return lean(c); };
  const drive = Array.from({ length: total + 1 }, (_, i) => ang(i));
  const wrap = a => Math.atan2(Math.sin(a), Math.cos(a));
  for (let pass = 0; pass < (loop ? 4 : 1); pass++) for (let i = 0; i < total; i++) {
    sway[i] = [x, y];
    const g = (j, k) => wrap(drive[j + 1][k] - drive[j][k]) / step;
    const p = (j) => loop ? (j + total) % total : Math.max(0, j);
    const jerk = k => i || loop ? (g(i, k) - g(p(i - 1), k)) : 0;
    v += (-w * w * x - 2 * z * w * v) * step - (jerk(0) * .5 - jerk(1)) * .8; vy += (-w * w * y - 2 * z * w * vy) * step - jerk(2) * .55;
    x += v * step; y += vy * step;
  }
  sway[total] = loop ? sway[0] : [x, y];
  const lim = a => 9 * Math.tanh(a / D / 9);
  return t => {
    const c = f(t); let tt = loop ? ((t % dur) + dur) % dur : Math.max(0, Math.min(dur, t));
    const q = tt / dur * total, i = Math.min(total - 1, Math.floor(q)), u = q - i;
    let fade = loop ? 1 : Math.min(1, (dur - tt) / 220);
    const sx = lim(sway[i][0] * (1 - u) + sway[i + 1][0] * u) * fade, sy = lim(sway[i][1] * (1 - u) + sway[i + 1][1] * u) * fade;
    c.kat = qmul(c.kat, eulerQ([0, sy * .6, sx + sy * .5]));
    return c;
  };
}
export function lowest(c) { const B = solve(c); return Object.values(BASE).map(p => [p.name, Math.max(...p.V.map(v => B.fix(ap(B[p.bone], v))[1]))]).sort((a, b) => b[1] - a[1]); }
const SOLID = ['skull', 'left-ear', 'right-ear', 'torso', 'backpack', 'skirt-left', 'skirt-right', 'left-pauldron', 'right-pauldron'];
function bodyLow(c) { const B = solve(c); let m = -1e9; for (const n of SOLID) { const p = BASE[n], T = B[p.bone]; for (const v of p.V) m = Math.max(m, B.fix(ap(T, v))[1]); } return m; }
