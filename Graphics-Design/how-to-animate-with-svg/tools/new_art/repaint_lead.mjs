// Snaps the lead's shading to the CHARACTER.md palette and joins faces that end up the same colour.
//   node tools/repaint_lead.mjs            Run it once, on the original sheets.
// Touches only assets/k*-strip.svg. Never changes size, viewBox, crop, outlines, eyes or core. A strip whose drawing no longer
// matches the rig (a hand repair) is left alone and listed.
import fs from 'fs'; import path from 'path'; import { fileURLToPath } from 'url';
const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), P = f => path.join(ROOT, f);
// front-facing colour -> [lit, turned, away]
const RAMP = {
  '#667d89': ['#687e8c', '#637987', '#566b78'], '#5b7381': ['#637987', '#566b78', '#344452'],
  '#edf2ef': ['#edf2ef', '#d7e1e4', '#aebdc5'], '#d7e1e4': ['#d7e1e4', '#b9c7cd', '#8b9da8'], '#d5dfe2': ['#d7e1e4', '#b9c7cd', '#8b9da8'], '#c6d1d5': ['#c6d1d5', '#b9c7cd', '#8b9da8'],
  '#b9c7cd': ['#c6d1d5', '#b9c7cd', '#8b9da8'], '#b9c6cb': ['#c6d1d5', '#b9c7cd', '#8b9da8'], '#aebdc5': ['#b9c7cd', '#aebdc5', '#8b9da8'], '#8b9da8': ['#aebdc5', '#8b9da8', '#687e8c'], '#94a4ab': ['#aebdc5', '#8b9da8', '#687e8c'],
  '#687e8c': ['#687e8c', '#637987', '#566b78'], '#708693': ['#687e8c', '#637987', '#566b78'], '#637987': ['#687e8c', '#637987', '#566b78'], '#566b78': ['#637987', '#566b78', '#344452'],
  '#344452': ['#344452', '#293945', '#263744'], '#354352': ['#344452', '#293945', '#263744'], '#293945': ['#344452', '#293945', '#263744'], '#2b3844': ['#344452', '#293945', '#263744'], '#263744': ['#293945', '#263744', '#263744'],
  '#192936': ['#192936', '#192936', '#192936'], '#22343f': ['#22343f', '#22343f', '#22343f'], '#e6ad47': ['#e6ad47', '#e6ad47', '#c98f33'], '#c98f33': ['#e6ad47', '#c98f33', '#c98f33'], '#63e3d5': ['#63e3d5', '#63e3d5', '#63e3d5'],
};
const CUT = [.965, .8]; // how far a face turns from the lamp before it drops a step
let src = fs.readFileSync(P('preview/rig.js'), 'utf8');
const tag = "const k = 1 + amt * (dot(n, L) - L[2]), v ="; if (!src.includes(tag)) throw Error('rig.js changed');
src = src.replace(tag, `const k = 1 + amt * (dot(n, L) - L[2]); { const R = RAMP[hex]; if (!R) throw Error('no ramp ' + hex); return R[k > ${CUT[0]} ? 0 : k > ${CUT[1]} ? 1 : 2]; } const v =`).replace(/^/, 'const RAMP = ' + JSON.stringify(RAMP) + ';\n');
fs.writeFileSync(P('preview/_rig2.js'), src);
const { draw } = await import('../preview/_rig2.js'), { makeShow, HOME } = await import('../preview/performance.js'); fs.unlinkSync(P('preview/_rig2.js'));
const rows = fs.readFileSync(P('data/timeline.csv'), 'utf8').split('\n').slice(1, -1), first = []; rows.forEach((r, i) => { const c = +r.split(',', 2)[1]; first[c] ??= i; });
const pose = makeShow(() => 0), strips = fs.readFileSync(P('data/strips.csv'), 'utf8').split('\n').slice(1, -1).map(r => r.split(',').map(Number));
const f1 = v => { const s = v.toFixed(1); return s.endsWith('.0') ? s.slice(0, -2) : s === '-0' ? '0' : s; }, shift = (d, dx, dy) => d.replace(/(-?[\d.]+) (-?[\d.]+)/g, (_, x, y) => f1(+x + dx) + ' ' + f1(+y + dy));
// join touching faces of one part and one colour into a single outline; give up if the result is not one simple loop
function join(F) {
  const E = new Map(); for (const d of F) { const p = d.slice(1, -1).split('L'); p.forEach((a, i) => { const b = p[(i + 1) % p.length]; if (a === b) return; const r = b + '|' + a; if (E.has(r)) E.delete(r); else { if (E.has(a + '|' + b)) E.set('x', 1); E.set(a + '|' + b, 1); } }); }
  if (E.has('x')) return null; const nx = new Map(); for (const k of E.keys()) { const [a, b] = k.split('|'); if (nx.has(a)) return null; nx.set(a, b); }
  const loops = []; while (nx.size) { const s = nx.keys().next().value, L = [s]; let c = nx.get(s); nx.delete(s); while (c !== s) { if (!nx.has(c)) return null; L.push(c); const n = nx.get(c); nx.delete(c); c = n; } loops.push(L); }
  return loops.length === 1 ? 'M' + loops[0].join('L') + 'Z' : null;
}
function groups(F) { // connected faces of the same colour
  const G = F.map(d => ({ m: [d], v: new Set(d.slice(1, -1).split('L')) })); let hit = 1;
  while (hit) { hit = 0; out: for (let i = 0; i < G.length; i++) for (let j = i + 1; j < G.length; j++) { let n = 0; for (const v of G[i].v) if (G[j].v.has(v)) n++; if (n < 2) continue; const m = [...G[i].m, ...G[j].m]; if (!join(m)) continue; G[i] = { m, v: new Set([...G[i].v, ...G[j].v]) }; G.splice(j, 1); hit = 1; break out; } }
  return G.map(g => g.m.length > 1 ? join(g.m) : g.m[0]);
}
let before = 0, after = 0, cols = new Set(), skipped = [];
for (const [k, x0, y0, w, , cells] of strips) {
  const f = P(`assets/k${String(k).padStart(4, '0')}-strip.svg`), old = fs.readFileSync(f, 'utf8'), D = [...old.matchAll(/ d="([^"]+)"/g)].map(m => m[1]); let n = 0, ok = true, s = '';
  for (let j = 0; j < cells && ok; j++) for (const g of draw(pose(first[k * 8 + j] / 30)).groups) {
    const it = g.items.filter(i => i.d).map(i => ({ ...i, d: shift(i.d, j * w - x0, -y0) })); for (const i of it) if (D[n++] !== i.d) ok = false;
    const flat = it.filter(i => i.fill && !i.ink && !i.id); let lead = 0; while (lead < it.length && it[lead].fill && !it[lead].ink && !it[lead].id) lead++;
    const by = new Map(); for (const i of it.slice(0, lead)) { if (!by.has(i.fill)) by.set(i.fill, []); by.get(i.fill).push(i.d); }
    const put = (d, c) => { cols.add(c); after++; s += `<path fill="${c}" stroke="${c}" stroke-width="0.7" stroke-linejoin="round" d="${d}"/>`; };
    for (const [c, F] of by) for (const d of groups(F)) put(d, c);
    for (const i of it.slice(lead)) { if (i.fill && !i.ink && !i.id) { put(i.d, i.fill); continue; } after++; if (i.fill) cols.add(i.fill); s += i.fill ? `<path fill="${i.fill}" ${i.ink ? `stroke="#111b25" stroke-width="${i.ink}" stroke-linejoin="round" ` : ''}d="${i.d}"/>` : `<path fill="none" stroke="#111b25" stroke-width="${i.ink}" stroke-linejoin="round" stroke-linecap="round" d="${i.d}"/>`; }
  }
  before += D.length; if (!ok || n !== D.length) { skipped.push(k); after += D.length; continue; }
  fs.writeFileSync(f, old.slice(0, old.indexOf('>') + 1) + s + '</svg>\n');
}
console.log({ paths_before: before, paths_after: after, fill_colours: cols.size, left_alone: skipped });
