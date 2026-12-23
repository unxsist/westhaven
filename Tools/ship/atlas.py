"""Where the pictures are: cabins, halls and signs, and the quads that show them."""
import json
from pathlib import Path
import numpy as np
from kit import *

ROOT = Path(__file__).resolve().parents[2]
FONT = ROOT / "Art" / "Fonts" / "Barlow-ExtraBold.ttf"
SLIM = ROOT / "Art" / "Fonts" / "BarlowCondensed-BlackItalic.ttf"
CABINS = 32                      # 8 x 4 pictures of cabins seen through the balcony door
_signs = None


def signs():
    global _signs
    if _signs is None:
        _signs = json.loads((ROOT / "Art" / "Ship" / "signs.json").read_text())
    return _signs


def cabin_uv(i):
    """Picture i of the cabins (the upper half of the sheet)."""
    c, r = int(i) % 8, int(i) // 8
    e = .0015
    return np.array([c / 8 + e, 1 - (r + 1) / 8 + e, (c + 1) / 8 - e, 1 - r / 8 - e])


def hall_uv(i):
    """Four wide pictures of restaurants and halls."""
    c = int(i) % 4
    e = .0015
    return np.array([c / 4 + e, 3 / 8 + e, (c + 1) / 4 - e, 4 / 8 - e])


def rail_uv(i):
    """Eight pictures of the glass of a balcony with what stands behind it."""
    c = int(i) % 8
    e = .0015
    return np.array([c / 8 + e, 5 / 16 + e, (c + 1) / 8 - e, 6 / 16 - e])


def shop_uv(i):
    """Four large square pictures: the inside of shops and of the terminal."""
    c = int(i) % 4
    e = .0015
    return np.array([c / 4 + e, e, (c + 1) / 4 - e, 1 / 4 - e])


def light(lit, rng, n=None):
    """Colour of the light behind a window: mostly warm, some cooler, some a television."""
    if n is None:
        lit, n1 = np.array([lit]), 1
    else:
        n1 = n
    k = rng.random(n1)
    warm = np.array([1., .80, .56]) * np.ones((n1, 1))
    warm[k > .55] = (1., .88, .70)
    warm[k > .85] = (.92, .94, 1.)
    warm[k > .95] = (.55, .72, 1.)
    b = .45 + .55 * rng.random(n1)
    out = np.column_stack([warm * .999, 1 - np.where(lit, b, 0.)]).astype(F)
    return out[0] if n is None else out


def pictures(part, centres, right, up, w, h, uvs, cols, mat="cabin"):
    """Many pictures at once. centres (k,3), uvs (k,4), cols (k,4)."""
    c = np.asarray(centres, float).reshape(-1, 3)
    k = len(c)
    if not k:
        return
    r = np.broadcast_to(unit(right), (k, 3))
    u = np.broadcast_to(unit(up), (k, 3))
    w, h = np.broadcast_to(w, (k,))[:, None] / 2, np.broadcast_to(h, (k,))[:, None] / 2
    P = np.stack([c - r * w - u * h, c + r * w - u * h, c + r * w + u * h, c - r * w + u * h], 1)
    uv = np.broadcast_to(np.asarray(uvs, float), (k, 4))
    U = np.stack([uv[:, [0, 1]], uv[:, [2, 1]], uv[:, [2, 3]], uv[:, [0, 3]]], 1)
    t = np.array([(0, 2, 1), (0, 3, 2)])
    N = np.cross(u, r)
    part.add(mat, P.reshape(-1, 3), (t[None] + (np.arange(k) * 4)[:, None, None]).reshape(-1, 3), np.repeat(N, 2, 0)[:, None].repeat(3, 1),
             U[:, t].reshape(-1, 3, 2), np.repeat(np.broadcast_to(np.asarray(cols, F), (k, 4)), 2, 0))


def window(part, p, right, w, h, i, lit, rng, kind="cabin", up=(0, 0, 1)):
    uv = hall_uv(i) if kind == "hall" else cabin_uv(i)
    if kind == "hall":                          # a part of the wide picture
        a = rng.uniform(0, .6)
        s = uv[2] - uv[0]
        uv = np.array([uv[0] + a * s, uv[1], uv[0] + (a + .4) * s, uv[3]])
    pictures(part, [p], right, up, w, h, [uv], [light(lit, rng)])


def disc(part, p, right, up, r, i, lit, rng, n=16):
    """A round window."""
    uv = cabin_uv(i)
    a = np.arange(n) / n * 2 * PI
    p, right, up = np.asarray(p, float), unit(right), unit(up)
    P = np.vstack([p[None], p + r * np.cos(a)[:, None] * right + r * np.sin(a)[:, None] * up])
    c = (uv[:2] + uv[2:]) / 2
    U = np.vstack([c[None], c + np.stack([np.cos(a), np.sin(a)], 1) * (uv[2:] - uv[:2]) * .3])
    T = np.array([(0, 1 + (k + 1) % n, 1 + k) for k in range(n)])
    part.add("cabin", P, T, None, U[T], light(lit, rng))


def sign(part, name, p, right, w=None, h=None, up=(0, 0, 1), col=WHITE, mat="sign"):
    """A picture from the sheet of signs. Give the width or the height, the other follows."""
    u0, v0, u1, v1, aspect = signs()[name]
    if w is None:
        w = h * aspect
    if h is None:
        h = w / aspect
    part.quad(p, right, up, w, h, mat, (u0, v0, u1, v1), col)
    return w, h


def panel(part, name, p, right, w=None, h=None, up=(0, 0, 1), depth=.08, edge=.05, col="#f2f4f5", mat="sign"):
    """A sign with a box behind it."""
    aspect = signs()[name][4]
    w = w if w is not None else h * aspect
    h = h if h is not None else w / aspect
    right, up = unit(right), unit(up)
    out = np.cross(up, right)
    R = np.stack([right, out, up], 1)
    p = np.asarray(p, float)
    c = p - out * depth / 2
    part.boxes([[c[0] - w / 2 - edge, c[0] + w / 2 + edge, c[1] - depth / 2, c[1] + depth / 2, c[2] - h / 2 - edge, c[2] + h / 2 + edge]], "paint", col, .015, R)
    sign(part, name, p + out * .006, right, w, h, up, WHITE, mat)
    return w, h
