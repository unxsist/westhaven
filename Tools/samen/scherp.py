#!/usr/bin/env python3
"""What is sharp in one set of photographs and a blur in the other? scherp.py <folder A> <folder B> [sheet.jpg]
The package loads its textures bit by bit, the game straight from the project (as photographs are taken) has all of them: a sheet with many pictures on it
can stay too coarse in the package without anybody seeing it. Both sets show the same places; per block of the picture the fine detail of A is held against
that of B. People, cars and clouds differ of themselves, so look at the places it puts on top."""
import sys, pathlib, numpy as np
from PIL import Image
A, B = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]); H, N = 1080, 24
def load(p):
    im = Image.open(p).convert('RGB'); return im.resize((round(im.width * H / im.height), H), Image.LANCZOS)
def fine(im):
    g = np.asarray(im.convert('L'), float); d = np.abs(4 * g[1:-1, 1:-1] - g[:-2, 1:-1] - g[2:, 1:-1] - g[1:-1, :-2] - g[1:-1, 2:])
    h, w = d.shape[0] // N * N, d.shape[1] // N * N; return d[:h, :w].reshape(h // N, N, w // N, N).mean((1, 3))
rows = []
for a in sorted(A.glob('*.[pj][np]g')):
    b = next(B.glob(a.stem + '.*'), None)
    if b is None: continue
    x, y = load(a), load(b); w = min(x.width, y.width)
    x, y = (i.crop(((i.width - w) // 2, 0, (i.width - w) // 2 + w, H)) for i in (x, y)); f, g = fine(x), fine(y)
    bad = (g > 6) & (f < g * .4); m = bad.copy()                                # detail there, and less than half of it here; a lone block says nothing
    m[1:] &= bad[:-1] | np.roll(bad, 1, 1)[1:]; share = m.sum() / m.size * 100; rows.append((share, a.stem, x, y, m))
rows.sort(key=lambda r: -r[0])
for r in rows: print(f'{r[0]:5.1f} % coarser  {r[1]}')
if len(sys.argv) > 3 and rows:
    top = rows[:8]; W = Image.new('RGB', (2 * 640, 0 + 420 * len(top)))
    for i, (s, n, x, y, m) in enumerate(top):
        v = np.asarray(x, float).copy(); mm = np.kron(m, np.ones((N, N)))[..., None]; v[:mm.shape[0], :mm.shape[1]] = v[:mm.shape[0], :mm.shape[1]] * (1 - .35 * mm) + np.array([255, 0, 0]) * .35 * mm
        for k, q in enumerate((Image.fromarray(v.astype('uint8')), y)): q.thumbnail((636, 418)); W.paste(q, (k * 640, i * 420))
    W.save(sys.argv[3], quality=86)
