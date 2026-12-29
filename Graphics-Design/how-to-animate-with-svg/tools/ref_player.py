#!/usr/bin/env python3
"""Reference player: rebuilds any frame using ONLY assets/ and data/, the way a blit engine would.
Needs Pillow, numpy and rsvg-convert.   python3 tools/ref_player.py out_folder 21 95.5 131.35 ...   (times in seconds)
Every step here is a cell blit, a flat polygon, or a full-screen multiply. Stage is 960 x 540."""
import sys, os, io, csv, math, subprocess, numpy as np
from PIL import Image, ImageDraw
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); W, H, HZ, FX, FY, S = 960, 540, 400, 480, 472, 12   # S = pixels per 10 rig units
rows = [list(map(int, r)) for r in list(csv.reader(open(f'{R}/data/timeline.csv')))[1:]]; col = {n: i for i, n in enumerate(open(f'{R}/data/timeline.csv').readline().strip().split(','))}
strips = [list(map(int, r)) for r in list(csv.reader(open(f'{R}/data/strips.csv')))[1:]]; bandt = {r[0]: list(map(int, r[1:])) for r in list(csv.reader(open(f'{R}/data/band.csv')))[1:]}
cache = {}
def sheet(name, w, h):
    if (name, w, h) not in cache: cache[name, w, h] = Image.open(io.BytesIO(subprocess.run(['rsvg-convert', '-w', str(w), '-h', str(h), f'{R}/assets/{name}.svg'], capture_output=True, check=True).stdout)).convert('RGBA')
    return cache[name, w, h]
rgb = lambda v: (v >> 16, v >> 8 & 255, v & 255)
def over(dst, src, x, y, a=1.):                                             # alpha blit
    if a <= 0: return
    if a < 1: src = src.copy(); src.putalpha(src.getchannel('A').point(lambda v: int(v * a)))
    t = Image.new('RGBA', dst.size); t.paste(src, (x, y)); dst.alpha_composite(t)
def add(dst, layer):                                                        # additive blit of a premultiplied RGB float layer
    a = np.asarray(dst).astype(np.float32); a[..., :3] = np.minimum(255, a[..., :3] + layer); dst.paste(Image.fromarray(a.astype(np.uint8), 'RGBA'))
YY, XX = np.mgrid[0:H, 0:W].astype(np.float32)
def pool(cx, cy, rx, ry, flat=.72):                                         # soft-edged ellipse, 0..1. In the engine: one greyscale sprite, scaled.
    d = np.sqrt(((XX - cx) / rx) ** 2 + ((YY - cy) / ry) ** 2); return np.clip((1 - d) / (1 - flat), 0, 1)
def beam(x0, x1, w0, w1, y1, top=-8):                                       # straight-sided light cone, 0..1
    u = np.clip((YY - top) / (y1 - top), 0, 1); return ((np.abs(XX - (x0 + (x1 - x0) * u)) < w0 + (w1 - w0) * u) & (YY <= y1)) * (1 - .8 * u)
def frame(t):
    r = rows[min(len(rows) - 1, int(t * 30))]; g = lambda n: r[col[n]]; f = lambda n: g(n) / 1000
    im = Image.new('RGBA', (W, H), (40, 48, 56, 255)); u = S / 10
    if f('grow') < 1 or f('drop') < .999: return im                         # opening and exit: see PROMPT.md, the blits are the same
    over(im, sheet('floor', W, H - HZ), 0, HZ); over(im, sheet('curtain', W, HZ), 0, 0)
    fx = FX + g('x_c') * S // 1000                                          # his feet, stage pixels
    PX = lambda x: fx + (x - 160) * u; PY = lambda y: FY + (y - 327) * u     # rig units -> stage pixels
    d = Image.new('RGBA', im.size); q = [g(k) / 10 for k in ('sh_cx', 'sh_cy', 'sh_rx', 'sh_ry')]
    ImageDraw.Draw(d).ellipse([PX(q[0] - q[2]), PY(q[1] - q[3]), PX(q[0] + q[2]), PY(q[1] + q[3])], fill=(8, 8, 12, int(255 * min(1, f('sh_o') * 2.6)))); im.alpha_composite(d)
    # darkness, with a hole where the key light falls
    cx = fx + (q[0] - 160) * u * .6; rr = u * 245 * (1 + .36 * f('wide')); dark = np.full((H, W), f('night'), np.float32)
    if f('spot'):
        for a in (pool(cx, FY + 4, rr, rr * .27), pool(cx, FY - 150 * u, rr * .98, 235 * u)): dark *= 1 - a * f('spot')
        dark *= 1 - pool(cx, FY - 120 * u, rr * 2.4, H * .75, 0) * .5 * f('wide') * f('spot')
    a = np.asarray(im).astype(np.float32); a[..., :3] = a[..., :3] * (1 - dark[..., None]) + np.array([3, 4, 8]) * dark[..., None]; im = Image.fromarray(a.astype(np.uint8), 'RGBA')
    A, B = [np.array(rgb(g(k)), np.float32) for k in ('col_a', 'col_b')]; beat = (t - .42) / .6; pul = math.exp(-(beat / 2 % 1) * 3.2)
    if g('haze'):                                                           # five tinted copies of one glow sprite
        L = np.zeros((H, W, 3), np.float32)
        for x, c in ((.16, A), (.5, B), (.84, A), (.33, B), (.67, A)): L += (pool(W * x, HZ, 335, 335, 0) ** 1.6 * f('haze') * (.26 + .07 * pul))[..., None] * c
        L[HZ:] = 0; add(im, L)
    if g('band'):                                                           # riser and four looping sprites
        ImageDraw.Draw(im).rectangle([FX - 258, 379, FX + 258, 406], fill=(5, 6, 10, 255)); k = .8
        for n, x, y in (('keys', -.19, 1), ('drums', .19, 1), ('bass', -.36, 0), ('guitar', .36, 0)):
            bx, by, bw, bh, _ = bandt[n]; c = g('bandcell'); w, h = int(bw * k), int(bh * k); s = sheet(f'band-{n}-{c // 8}-strip', w * 8, h).crop((c % 8 * w, 0, c % 8 * w + w, h))
            p = np.asarray(s).astype(np.float32) / 255; tint = rgb(g('col_a') if x < 0 else g('col_b')); edge = p[..., 2:3]; o = p.copy(); o[..., :3] = edge * np.array(tint) / 255 * 1.2 * (.25 + .6 * f('haze')); s = Image.fromarray((np.clip(o, 0, 1) * 255).astype(np.uint8), 'RGBA')
            over(im, s, int(FX + x * W + bx * k), int(406 - y * 27 + by * k), min(1, f('band') * 1.2))
    if g('beams'):
        L = np.zeros((H, W, 3), np.float32)
        for i in range(6):
            U = (i + .5) / 6; sw = math.sin(beat * math.pi / 8 + i * 1.1) * W * .13; x1 = W * (U * .75 + .125) + sw; y1 = HZ + (H - HZ) * (.25 + .5 * (i % 2)); al = f('beams') * (.15 + .06 * math.exp(-(beat / 2 % 1) * 4)); c = B if i % 2 else A
            L += (beam(W * U, x1, 7, 59, y1) * al * 2.0 + pool(x1, y1, 68, 16) * al * 1.2)[..., None] * c
        add(im, L)
    if g('spot'): add(im, (beam(FX, cx, 16, rr * .97, FY + 4, -54) * .19 * f('spot') * (1 - .55 * f('wash')) + pool(cx, FY + 4, rr, rr * .27, .2) * .16 * f('spot'))[..., None] * np.array([255, 232, 195], np.float32))
    # him: one cell, then the live mouth on top
    c = g('cell'); st = strips[c // 8]; w, h = st[3] * S // 10, st[4] * S // 10; cell = sheet(f'k{c // 8:04d}-strip', w * 8, h).crop((c % 8 * w, 0, c % 8 * w + w, h)); over(im, cell, round(PX(st[1])), round(PY(st[2])), f('lit'))
    dr = ImageDraw.Draw(im)
    if g('m_on') and (g('lit') > 500 or g('dark_eyes')):
        m = [g('m_' + k) / (10000 if k in 'abcd' else 10) for k in 'abcdef']; P = [(145 + k * 1.875, 160 + g(f'v{k}') / 10) for k in range(17)]
        dr.line([(PX(m[0] * x + m[2] * y + m[4]), PY(m[1] * x + m[3] * y + m[5])) for x, y in P], fill=(99, 227, 213, 255), width=2, joint='curve')
    if g('dark_eyes') > 500:                                                # lights out: only what glows
        for e, n in (('el', 6), ('er', 6), ('co', 5)): dr.polygon([(PX(g(f'{e}{k}x') / 10), PY(g(f'{e}{k}y') / 10)) for k in range(n)], fill=(99, 227, 213, 255))
    return im
if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for t in map(float, sys.argv[2:]): frame(t).convert('RGB').save(f'{sys.argv[1]}/{t:06.2f}.png')
