"""What the two halves of the fair share: the kit, the colours, and small things that everything is made of.
Game axes, metres: +x ahead, +y to the right, z up."""
import re
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "rail"))
sys.path.insert(0, str(HERE.parent / "ship"))
from maker import *
import look
import props
for up_ in HERE.parents:
    if (up_ / "Art" / "Ship" / "textures").exists():
        look.TEX = up_ / "Art" / "Ship" / "textures"
        break
FONTS = next((u / "Art" / "Fonts" for u in HERE.parents if (u / "Art" / "Fonts" / "Barlow-ExtraBold.ttf").exists()), None)
FAT = str(FONTS / "Barlow-ExtraBold.ttf") if FONTS else None
FAST = str(FONTS / "BarlowCondensed-BlackItalic.ttf") if FONTS else None

RAILC, POST, DARK, IRON2 = "#ffc21a", "#13b3ae", "#23292f", "#59636c"
GREEN, GREEND, BELLY, RED, CREAM, GOLD, BLUE, PINK, TEAL = "#2fa84a", "#1b7a36", "#ffa62b", "#e2322b", "#fff1d2", "#ffc63a", "#1f5fd0", "#ff5c93", "#12a59f"
PAINTS = (RED, GOLD, BLUE, GREEN, "#ff7a1a", "#9a4bd0")
WARM = "#ffd890"
parts, origins = Parts(), {}
look.TABLE.setdefault("poster", dict(kind="solid", tex="Paint"))        # the sheet of pictures.py; ImportPark.py makes its material


def picture(p, at, right, w, z0, z1, which, arch=0.):
    """A painted picture, upright: its middle at `at`, `right` is to the right of whoever looks at it. which: 0-7 the panels, 8-10 the posters."""
    at, right = np.asarray(at, float), unit(np.asarray(right, float))
    u0, u1, v0, v1 = (which / 8, (which + 1) / 8, .5, 1.) if which < 8 else ((which - 8) * 1365 / 4096, (which - 7) * 1365 / 4096, 1. - 1934 / 2048, .5)
    s = np.linspace(-1, 1, 13 if arch else 2)
    top = z1 - arch * (1 - np.sqrt(np.clip(1 - s ** 2, 0, 1)))
    k = (top - z0) / (z1 - z0)
    G = np.stack([np.stack([at + right * w / 2 * q + [0, 0, z] for q, z in zip(s, zz)]) for zz in (np.full(len(s), z0), top)], 1)
    e = .004
    U = np.stack([np.stack([u0 + e + (u1 - u0 - 2 * e) * (s + 1) / 2, np.full(len(s), v) + (v1 - v0 - e) * kk + e / 2], 1) for v, kk in ((v0, np.zeros(len(s))), (v0, k))], 1)
    p.sheet(G, "poster", "#ffffff", uv=U, smooth=False, flip=True)


def lerp(a, b, k):
    a, b = np.asarray(rgb(a), float), np.asarray(rgb(b), float)
    return tuple(a + (b - a) * k)


def bulbs(p, pts, r=.05, cols=(WARM,), mat="glow"):
    """Round bulbs, each colour in one go."""
    pts = np.asarray(pts, float).reshape(-1, 3)
    for k, c in enumerate(cols):
        q = pts[k::len(cols)]
        if len(q):
            b = Part()
            b.lathe([(1e-4, -r), (r * .75, -r * .6), (r, 0), (r * .75, r * .6), (1e-4, r)], mat, rgb(c), 8, hard=80)
            p.put(b, q)


def ring(r, z, n, x=0., y=0., a0=0.):
    a = a0 + np.arange(n) / n * 2 * PI
    return np.stack([x + r * np.cos(a), y + r * np.sin(a), np.full(n, float(z))], 1)


def line(a, b, step):
    a, b = np.asarray(a, float), np.asarray(b, float)
    n = max(1, int(round(np.linalg.norm(b - a) / step)))
    return a + (b - a) * ((np.arange(n) + .5) / n)[:, None]


def bolts(p, pts, axis, r=.03, h=.018, col="#c9ced2", mat="paint"):
    """Rivets and bolt heads."""
    pts = np.asarray(pts, float).reshape(-1, 3)
    axis = unit(np.asarray(axis, float))
    p.cyls(pts, pts + axis * h, r, mat, col, 6)


def wave(q, n):
    return props.curve(q, n)


def cone_roof(p, r0, z0, r1, z1, n, cols, mat="fabric", sag=.0, fold=.0, at=(0, 0, 0), rows=8, sub=4):
    """A striped roof of cloth: n panels from (r0, z0) up to (r1, z1); it hangs between its ribs."""
    at = np.asarray(at, float)
    for k in range(n):
        a = (k + np.arange(sub + 1) / sub) / n * 2 * PI
        t = np.linspace(0, 1, rows + 1)
        r = r0 + (r1 - r0) * t
        z = z0 + (z1 - z0) * t - sag * 4 * t * (1 - t)
        dip = fold * np.sin(np.arange(sub + 1) / sub * PI)
        P = np.stack([r[:, None] * np.cos(a)[None], r[:, None] * np.sin(a)[None], z[:, None] - dip[None] * (1 - t[:, None])], 2) + at
        p.sheet(P, mat, cols[k % len(cols)], two=True, flip=True)


def valance(p, r, z, n, cols, drop=.5, mat="fabric", at=(0, 0, 0), sub=6):
    """Scallops along the edge of a roof."""
    at = np.asarray(at, float)
    for k in range(n):
        u = np.arange(sub + 1) / sub
        a = (k + u) / n * 2 * PI
        low = z - drop * (.55 + .45 * np.sin(u * PI))
        P = np.stack([np.stack([r * np.cos(a), r * np.sin(a), np.full(sub + 1, z)], 1), np.stack([(r + .02) * np.cos(a), (r + .02) * np.sin(a), low], 1)]) + at
        p.sheet(P, mat, cols[k % len(cols)], two=True)


def word(p, text, at, right, size, col, out=.09, back=None, up=(0, 0, 1), font=FAT, night=True, bulb=0., spacing=1.0):
    """Fat letters that glow at night, on a darker rim."""
    at, right, up = np.asarray(at, float), unit(right), unit(up)
    face = np.cross(up, right)
    if back:
        write_on(p, text, at - face * .01, right, up, size * 1.0, out * .6, "gloss", back, font, spacing=spacing)
    return write_on(p, text, at + face * (out * .5), right, up, size * .96, out * .5, "glowpaint" if night else "gloss", rgb(col, 1.0 if night else 0.), font, spacing=spacing)


def fence(p, pts, h=1.05, col=CREAM, top=RED, step=.16, base=0.):
    """A low painted fence with pointed bars."""
    pts = np.asarray(pts, float)
    for a, b in zip(pts[:-1], pts[1:]):
        L = np.linalg.norm(b - a)
        if L < .05:
            continue
        q = line(a, b, step)
        p.cyls(q + [0, 0, .12], q + [0, 0, h - .1], .014, "paint", col, 5, caps=False)
        for z in (.12, h - .1):
            p.cyls([a + [0, 0, z]], [b + [0, 0, z]], .024, "paint", top, 6)
        m = max(1, int(round(L / 2.)))
        k = a + (b - a) * (np.arange(m + 1) / m)[:, None]
        p.cyls(k - [0, 0, .1], k + [0, 0, h], .04, "paint", top, 8)
        p.put(BALL, k + [0, 0, h + .03])


BALL = Part()
BALL.lathe([(1e-4, -.06), (.045, -.04), (.06, 0), (.045, .04), (1e-4, .06)], "gloss", GOLD, 8, hard=80)
