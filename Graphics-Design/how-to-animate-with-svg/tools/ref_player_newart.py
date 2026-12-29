#!/usr/bin/env python3
"""Reference player: rebuilds any frame using ONLY assets/ and data/, the way a blit engine would.
Needs Pillow, numpy and rsvg-convert.   python3 tools/ref_player.py out_folder 21 95.5 131.35 ...   (times in seconds)
Every step here is a blit, a tinted additive blit, a flat polygon, or a full-screen multiply. Stage is 960 x 540.
Light masks are grey: brightness times tint times amount is what gets added to the screen."""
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
def mask(name, w, h): return sheet(name, max(1, round(w)), max(1, round(h)))
def glow(L, name, cx, cy, w, h, c, a):                                      # tinted additive blit, centred
    if a <= 0: return
    m = np.asarray(mask(name, w, h)).astype(np.float32); m = m[..., 0] * m[..., 3] / 255; put(L, m[..., None] / 255 * a * c, round(cx - w / 2), round(cy - h / 2))
def put(L, p, x, y):                                                        # add a block, clipped to the layer
    h, w = p.shape[:2]; X0, Y0, X1, Y1 = max(0, x), max(0, y), min(W, x + w), min(L.shape[0], y + h)
    if X1 > X0 and Y1 > Y0: L[Y0:Y1, X0:X1] += p[Y0 - y:Y1 - y, X0 - x:X1 - x]
def lum(im): a = np.asarray(im).astype(np.float32); return a[..., :3] * a[..., 3:] / 255   # a coloured sheet as light
def cone(L, name, w, h, x0, x1, y0, y1, c, a, sx=1.):                       # sheared cone: each row slides sideways, nothing else
    im = mask(name, w, h); g = Image.merge('RGBA', im.split()); hh = y1 - y0; k = (x1 - x0) / hh
    g = g.transform((W, H), Image.AFFINE, (1 / sx, -k / sx, w / 2 - (x0 - k * y0) / sx, 0, h / hh, -y0 * h / hh), Image.BILINEAR); m = np.asarray(g).astype(np.float32); L += (m[..., 0] * m[..., 3] / 65025)[..., None] * a * c
def rnd(i): x = math.sin(i * 127.1 + 11.7) * 43758.5453; return x - math.floor(x)
def pictures(t, f):                                                         # light thrown on the curtain; clip at the hem
    L = np.zeros((HZ, W, 3), np.float32)
    if f('stars'):
        p = lum(sheet('stage-stars', W, HZ)); d = int(t * 2) % W; L += np.roll(p, d, 1) * f('stars') * .85
    if f('rain'):
        L += lum(sheet('stage-rain-panes', W, HZ)) * f('rain') * 1.5; d = lum(sheet('stage-rain-drops', 130, 240)); o = int(t * 75) % 240
        for i in range(4):                                                  # the tile scrolls down inside a fixed clip box per pane
            x, y = 125 + i % 2 * 141, 40 + (i >> 1) * 131; put(L, np.roll(np.roll(d, i * 37, 1), o + i * 61, 0)[:104] * f('rain') * .75, x, y + 14)
    if f('sea'):
        L += lum(sheet('stage-sea-moon', W, HZ)) * f('sea') * .85; L += np.roll(lum(sheet('stage-sea-waves', W, HZ)), int(t * 14) % W, 1) * f('sea') * .7
    if f('doors'):
        s = sheet('stage-doors', W, HZ)
        for i in range(5):                                                  # each door is a 192 px column, widening as it opens
            o = min(1, max(0, f('doors') * 2.2 - i * .28)); w = round(192 * o)
            if w > 4: put(L, lum(s.crop((192 * i, 0, 192 * i + 192, HZ)).resize((w, HZ))) * o * .8, 192 * i + 96 - w // 2, 0)
    return L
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
    L = np.zeros((H, W, 3), np.float32)
    if g('haze'):                                                           # five tinted copies of light-glow
        for x, c in ((.16, A), (.5, B), (.84, A), (.33, B), (.67, A)): glow(L, 'light-glow', W * x, HZ, 720, 720, c, f('haze') * (.30 + .08 * pul))
    L[HZ:] = 0; L[:HZ] += pictures(t, f); add(im, L)
    if g('band'):                                                           # riser and four looping sprites
        ImageDraw.Draw(im).rectangle([FX - 258, 379, FX + 258, 406], fill=(5, 6, 10, 255)); k = .8
        for n, x, y in (('keys', -.19, 1), ('drums', .19, 1), ('bass', -.36, 0), ('guitar', .36, 0)):
            bx, by, bw, bh, _ = bandt[n]; c = g('bandcell'); w, h = int(bw * k), int(bh * k); s = sheet(f'band-{n}-{c // 8}-strip', w * 8, h).crop((c % 8 * w, 0, c % 8 * w + w, h))
            p = np.asarray(s).astype(np.float32) / 255; tint = rgb(g('col_a') if x < 0 else g('col_b')); edge = p[..., 2:3]; o = p.copy(); o[..., :3] = edge * np.array(tint) / 255 * 1.2 * (.25 + .6 * f('haze')); s = Image.fromarray((np.clip(o, 0, 1) * 255).astype(np.uint8), 'RGBA')
            over(im, s, int(FX + x * W + bx * k), int(406 - y * 27 + by * k), min(1, f('band') * 1.2))
    L = np.zeros((H, W, 3), np.float32)
    if g('beams'):
        for i in range(6):
            U = (i + .5) / 6; sw = math.sin(beat * math.pi / 8 + i * 1.1) * W * .13; x1 = W * (U * .75 + .125) + sw; y1 = 505 if i % 2 else 435; al = f('beams') * (.15 + .06 * math.exp(-(beat / 2 % 1) * 4)); c = B if i % 2 else A
            cone(L, 'light-beam', 128, 520, W * U, x1, 2, y1, c, al * 1.5); glow(L, 'light-pool', x1, y1, 150, 36, c, al * 1.6)
    if g('spot'):
        warm = np.array([255, 232, 195], np.float32); k = f('spot'); cone(L, 'light-key', 600, 540, FX, cx, -54, 484, warm, .16 * k * (1 - .55 * f('wash')), rr * .97 / 285)
        glow(L, 'light-pool', cx, FY + 4, rr * 2.05, rr * .56, warm, .20 * k); glow(L, 'light-pool', cx, FY - 150 * u, rr * 1.5, 400 * u, warm, .05 * k)
    add(im, L)
    # him: one cell, then the live mouth on top
    c = g('cell'); st = strips[c // 8]; w, h = st[3] * S // 10, st[4] * S // 10; cell = sheet(f'k{c // 8:04d}-strip', w * 8, h).crop((c % 8 * w, 0, c % 8 * w + w, h)); over(im, cell, round(PX(st[1])), round(PY(st[2])), f('lit'))
    dr = ImageDraw.Draw(im)
    if g('m_on') and (g('lit') > 500 or g('dark_eyes')):
        m = [g('m_' + k) / (10000 if k in 'abcd' else 10) for k in 'abcdef']; P = [(145 + k * 1.875, 160 + g(f'v{k}') / 10) for k in range(17)]
        dr.line([(PX(m[0] * x + m[2] * y + m[4]), PY(m[1] * x + m[3] * y + m[5])) for x, y in P], fill=(99, 227, 213, 255), width=2, joint='curve')
    if g('leaves'):                                                         # in front of him
        for i in range(46):
            q = (rnd(i + 40) + t * (.045 + .04 * rnd(i))) % 1; z = .6 + .9 * rnd(i + 200); w = int(20 * z); sq = .35 + .65 * abs(math.sin(t * 1.7 + i))
            s_ = sheet('stage-leaf' + (f'-{i % 4}' if i % 4 else ''), 64, 64).resize((max(3, int(w * sq)), w), Image.LANCZOS).rotate(-math.degrees(t * (.8 + rnd(i + 5)) + i), expand=True, resample=Image.BICUBIC)
            over(im, s_, int(W * rnd(i + 9) + 48 * math.sin(t * .9 + i * 2) - s_.width / 2), int(-20 + q * 520 - s_.height / 2), f('leaves') * .95 * min(1, (1 - q) * 8))
    tr = max(f('wash'), f('beams'))
    if tr > .02:                                                            # truss last; its white lenses take the beam colours
        s_ = sheet('stage-truss', W, 12); over(im, s_, 0, 0, min(1, tr * 3)); d_ = ImageDraw.Draw(im)
        for i in range(6): d_.ellipse([80 + 160 * i - 8, 7, 80 + 160 * i + 8, 12], fill=tuple(int(v * f('beams')) for v in (B if i % 2 else A)) + (255,))
    if g('dark_eyes') > 500:                                                # lights out: only what glows
        for e, n in (('el', 6), ('er', 6), ('co', 5)): dr.polygon([(PX(g(f'{e}{k}x') / 10), PY(g(f'{e}{k}y') / 10)) for k in range(n)], fill=(99, 227, 213, 255))
    return im
if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for t in map(float, sys.argv[2:]): frame(t).convert('RGB').save(f'{sys.argv[1]}/{t:06.2f}.png')
