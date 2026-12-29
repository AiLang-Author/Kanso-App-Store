// Converts assets/*.svg to assets_tvg/*.tvg (TinyVG version 1). Flat fills and straight lines only, which is all the sheets use.
//   node tools/to_tvg.mjs
import fs from 'fs'; import path from 'path'; import { fileURLToPath } from 'url';
const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), A = path.join(ROOT, 'assets'), O = path.join(ROOT, 'assets_tvg'), BITS = 3; // coordinates are eighths of a unit, signed 16-bit
fs.rmSync(O, { recursive: true, force: true }); fs.mkdirSync(O); let total = 0, n = 0;
for (const f of fs.readdirSync(A).filter(f => f.endsWith('.svg'))) {
  const s = fs.readFileSync(path.join(A, f), 'utf8'), [, W, H] = s.match(/width="(\d+)" height="(\d+)"/), out = [], pal = new Map();
  const u8 = v => out.push(v & 255), vu = v => { while (v > 127) { u8(v & 127 | 128); v >>>= 7; } u8(v); }, un = v => { const q = Math.round(v * (1 << BITS)); if (q < -32768 || q > 32767) throw Error(f + ' out of range ' + v); u8(q); u8(q >> 8); }, col = c => { if (!pal.has(c)) pal.set(c, pal.size); return pal.get(c); };
  for (const [, a] of s.matchAll(/<path ([^>]*)\/>/g)) {
    const g = k => (a.match(new RegExp('(?:^| )' + k + '="([^"]*)"')) || [])[1], subs = g('d').split('M').slice(1).map(x => ({ z: x.endsWith('Z'), p: x.replace('Z', '').split('L').map(q => q.split(' ').map(Number)) })), fill = g('fill'), st = g('stroke'), w = +(g('stroke-width') || 0);
    const dots = P => P.forEach(([x, y]) => { un(x); un(y); });
    if (fill !== 'none') { if (subs.length !== 1) throw Error(f + ' compound fill'); const P = subs[0].p; if (st && P.length <= 64) { u8(8); u8(P.length - 1); vu(col(fill)); vu(col(st)); un(w); dots(P); } else { u8(1); vu(P.length - 1); vu(col(fill)); dots(P); } }
    else { const S = subs.filter(q => q.p.length > 1); for (let i = 0; i < S.length; i += 1000) { const Q = S.slice(i, i + 1000); u8(7); vu(Q.length - 1); vu(col(st)); un(w); for (const q of Q) vu(q.p.length - 1 + (q.z ? 1 : 0) - 1); for (const q of Q) { dots([q.p[0]]); for (const p of q.p.slice(1)) { u8(0); dots([p]); } if (q.z) u8(6); } } }
  }
  u8(0); const head = [0x72, 0x56, 1, BITS, W & 255, W >> 8, H & 255, H >> 8]; for (let v = pal.size; ;) { if (v > 127) { head.push(v & 127 | 128); v >>>= 7; } else { head.push(v); break; } }
  for (const c of pal.keys()) head.push(...[1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)), 255);
  const b = Buffer.concat([Buffer.from(head), Buffer.from(out)]); fs.writeFileSync(path.join(O, f.replace('.svg', '.tvg')), b); total += b.length; n++;
}
console.log(n + ' files, ' + (total / 1e6).toFixed(1) + ' MB');
