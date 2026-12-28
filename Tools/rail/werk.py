"""Shared by the scripts that model the railway (stoom, snel, panorama, goederen, lijn, halte), inside Blender: shapes that every
train has (walls with real windows, wheels, bogies, seats, railings, rivets), our own slots, writing Art/Rail and small previews.
Game axes, metres: +x is the way the train runs, +y right of the line, the top of the rails at z 0."""
try:
    import fcntl
except ImportError:                                                # on the Windows PC (smid.sh) one at a time
    fcntl = None
import hashlib
import json
import math
import os
import struct
import subprocess
import sys
import time
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "ship")]
import bpy
import numpy as np
import look
from kit import *
import kit
import maker
from maker import Parts, shell_check

ROOT = HERE.parents[1]
ART = ROOT / "Art" / "Rail"
FONT = str(next(p for p in (ROOT / "Art/Fonts/Barlow-ExtraBold.ttf", ROOT.parents[2] / "Art/Fonts/Barlow-ExtraBold.ttf") if p.exists()))
GAUGE, BED, BALLAST, FLOOR, EDGE, WIDTH, HALFWAY = 1.435, .85, .2, 1.05, 1.75, 6.5, 55.0
BORE, ROOF, DECK = 4.6, 6.8, 3.3
GOLD, IVORY, INK = "#e8b23c", "#fff1d2", "#1b1d20"

# Our own slots (Tools/ImportRail.py makes them): roughness, metal, light, see-through, only for the previews.
OWN = dict(lak=(.22, 0, 0, 1), messing=(.24, 1, 0, 1), chroom=(.16, 1, 0, 1), ijzer=(.62, 0, 0, 1), hout=(.35, 0, 0, 1), plankhout=(.7, 0, 0, 1),
           glas=(.05, 0, 0, .28), vuur=(.9, 0, 4., 1), bord=(.4, 0, .25, 1), nacht=(.3, 0, 0, 1), kool=(.55, 0, 0, 1), ballast=(.95, 0, 0, 1), spoorstaal=(.4, 1, 0, 1),
           biels=(.9, 0, 0, 1), beton=(.85, 0, 0, 1), metselsteen=(.9, 0, 0, 1), blok=(.9, 0, 0, 1), leien=(.6, 0, 0, 1), pannen=(.7, 0, 0, 1),
           pleister=(.9, 0, 0, 1), tegel=(.7, 0, 0, 1), stof=(.95, 0, 0, 1), brugstaal=(.45, 0, 0, 1), schijn=(.5, 0, 3., 1), zand=(.95, 0, 0, 1),
           kamer=(.08, 0, .1, 1), steen=(.9, 0, 0, 1), sneeuw=(.8, 0, .1, 1), gras=(.95, 0, 0, 1))
for k, v in dict(lak=3., nacht=3., messing=1., chroom=1., ijzer=1.5, hout=1.6, plankhout=2., kool=1.4, ballast=2.4, spoorstaal=1., biels=1.6, beton=3., metselsteen=1.6, blok=2.6,
                 leien=2.4, pannen=2.4, pleister=4., tegel=3., stof=.8, brugstaal=2.5, zand=3., steen=2.4, sneeuw=2., gras=2.).items():
    kit.TILE[k] = v
TINT = dict(kamer="#5a6f7a", messing="#e3a22e", chroom="#dfe3e6", kool="#ffffff")
SHIP = dict(gloss=(.25, 0, 0, 1), paint=(.5, 0, 0, 1), steel=(.4, 1, 0, 1), lamp=(.5, 0, 3., 1), glowpaint=(.5, 0, 0, 1), darkglass=(.06, 0, 0, 1), glow=(.5, 0, 2., 1), leaf=(.6, 0, 0, 1))


def chaikin(p, n=2):
    """Rounds the corners of a closed outline."""
    p = np.asarray(p, float)
    for _ in range(n):
        q = np.roll(p, -1, 0)
        p = np.stack([p * .75 + q * .25, p * .25 + q * .75], 1).reshape(-1, 2)
    return p


def side(s):
    """Turns a plate (outline x, z) so that its face looks out on side s (+1 right, -1 left)."""
    return np.array([[1.0, 0, 0], [0, 0, float(s)], [0, 1.0, 0]])


FRONT = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])            # a plate (outline y, z) that looks along +x
BACK = np.array([[0, 0, -1.0], [1.0, 0, 0], [0, 1.0, 0]])


def plaat(part, outer, holes=(), y=0.0, s=1, thick=.05, mat="lak", col=WHITE, sidecol=None, x=None):
    """An upright plate. Along the train: outline (x, z), its face at distance y on side s. With x set: across it, outline (y, z), facing s along x."""
    q = Part()
    q.plate(np.asarray(outer, float), [np.asarray(h, float) for h in holes], 0, thick, mat, col, None, sidecol)
    if x is None:
        part.put(q, [(0, s * y, 0)], R=side(s))
    else:
        part.put(q, [(x, 0, 0)], R=FRONT if s > 0 else BACK)
    return part


def turned(part, prof, at, axis="y", mat="lak", col=WHITE, seg=28, hard=30., s=1):
    """A turned shape: profile (radius, along) round an axis through `at`; `along` counts in the direction s."""
    q = Part().lathe(np.asarray(prof, float), mat, col, seg, hard=hard)
    R = dict(y=rotx(-PI / 2 * s), x=roty(PI / 2 * s), z=np.diag([1., 1., 1.]) if s > 0 else rotx(PI))[axis]
    part.put(q, [at], R=R)
    return part


def rivets(part, pts, normal, r=.018, mat="lak", col="#1b1d20", seg=6):
    """Heads of rivets: half balls on a surface."""
    pts = np.asarray(pts, float).reshape(-1, 3)
    if not len(pts):
        return part
    t = np.linspace(0, PI / 2, 3)
    q = Part().lathe(np.stack([np.maximum(1e-3, np.cos(t)) * r, np.sin(t) * r * .75], 1), mat, col, seg, hard=80)
    n = np.asarray(normal, float)
    if n.ndim == 1:
        R = along((0, 0, 0), n)
    else:
        R = np.stack([along((0, 0, 0), k) for k in n])
    part.put(q, pts, R=R)
    return part


def row(a, b, step):
    """Points at even distances from a to b, both ends included."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    n = max(1, int(round(np.linalg.norm(b - a) / step)))
    return a + (b - a) * np.linspace(0, 1, n + 1)[:, None]


def line(part, x0, x1, z0, z1, y, s, w=.022, r=.09, col=GOLD, mat="messing", x=None):
    """A gold line painted round a panel (x along, z up); with x set the panel stands across the train and x0, x1 are its y."""
    out, inn = rrect(x0, x1, z0, z1, r, 5), rrect(x0 + w, x1 - w, z0 + w, z1 - w, max(.01, r - w), 5)
    return plaat(part, out, [inn], y + (.004 if x is None else 0), s, .004, mat, col, None, None if x is None else x + s * .004)


def grime(part, slots=("lak",), z0=.6, z1=1.7, most=.8):
    """Dust from the road below: the alpha of the lacquer says how clean it is."""
    for m in slots:
        for c in part.mats.get(m, []):
            if c[4].ndim == 2:
                c[4] = np.repeat(c[4][:, None], 3, 1)
            z = c[0][c[1]][..., 2]
            c[4] = np.array(c[4], F)
            c[4][..., 3] = np.minimum(c[4][..., 3], 1 - most * np.clip((z1 - z) / (z1 - z0), 0, 1) ** 1.5)
    return part


def rail(part, path, r=.02, posts=(), foot=None, mat="messing", col=WHITE, seg=8):
    """A handrail with its knobs. posts: indices of the path where a stanchion goes to the wall, `foot` (dx, dy, dz) away."""
    path = np.asarray(path, float)
    part.pipe(path, r, mat, col, seg)
    if foot is not None:
        for i in posts:
            p = path[i]
            part.cyl(p, p + np.asarray(foot, float), r * .8, mat, col, 6)
            part.ball(p, r * 1.7, mat, col, 8, 5)
    return part


def beam(part, x0, x1, outline, mat="lak", col=WHITE, hard=38., scale=None):
    """A closed outline (y, z) drawn out along the train from x0 to x1."""
    o = np.asarray(outline, float)
    q = np.roll(o, -1, 0)
    if (o[:, 0] * q[:, 1] - q[:, 0] * o[:, 1]).sum() < 0:
        o = o[::-1]
    return part.sweep([(min(x0, x1), 0, 0), (max(x0, x1), 0, 0)], o, mat, col, True, up=(0, 0, 1), hard=hard)


def hoop(part, x, pts, w, d, mat="lak", col=WHITE, off=0.):
    """A flat band across the train that follows pts (y, z) over the top: w wide along x, d thick, `off` above them."""
    p = np.asarray(pts, float)
    if p[0, 0] < p[-1, 0]:
        p = p[::-1]
    t = unit(np.gradient(p, axis=0))
    n = np.stack([np.zeros(len(p)), t[:, 1], -t[:, 0]], 1)
    n *= np.sign(n[len(p) // 2, 2])
    return part.sweep([(x, a, b) for a, b in p], [(-w / 2, off), (w / 2, off), (w / 2, off + d), (-w / 2, off + d)], mat, col, True, frames=(np.tile([1.0, 0, 0], (len(p), 1)), n))


def ring(part, x, y, z, r, w, d, mat="messing", col=WHITE, seg=36, a0=0., a1=2 * PI):
    """A band round a boiler: across x, w wide, d thick, from radius r."""
    a = np.linspace(a0, a1, seg + 1)
    P = np.array([[(x + dx, y + (r + dr) * math.cos(t), z + (r + dr) * math.sin(t)) for t in a] for dx, dr in ((-w / 2, 0), (-w / 2, d), (w / 2, d), (w / 2, 0))])
    for i in range(3):
        part.sheet(P[i:i + 2], mat, col, None, True, flip=True)
    return part


def wheel(part, r, y, s, n=14, hub=.16, wide=.13, rim=.085, col="#c22a20", line=None, tyre="#c9ccce", crank=None, weight=0., rough=False):
    """A spoked wheel on side s, its middle in the xz plane at y (the inside of the tyre), axle through the origin along y."""
    w = Part()
    # the tyre with its flange, turned round z; outside is +z
    w.lathe([(r - rim, 0), (r + .028, 0), (r + .028, .028), (r, .036), (r - .004, wide), (r - rim, wide)], "chroom", tyre, 48, hard=20)
    w.lathe([(r - rim, .012), (r - rim, wide - .012)][::-1], "lak", col, 48)
    w.lathe([(r - rim - .05, .025), (r - rim + .001, .025), (r - rim + .001, wide - .02), (r - rim - .05, wide - .02), (r - rim - .05, .025)][0:4], "lak", col, 48, hard=20)
    w.lathe([(r - rim - .05, wide - .02), (r - rim - .05, .025)], "lak", col, 48)
    if line:
        w.lathe([(r - rim - .018, wide - .018), (r - rim - .002, wide - .018)][::-1], "lak", line, 48)
    w.lathe([(hub, .0), (hub, wide + .02), (hub * .72, wide + .045), (.02, wide + .045)], "lak", col, 24)
    w.lathe([(hub * .55, wide + .044), (hub * .5, wide + .07), (.01, wide + .07)], "chroom", tyre, 20)
    a = np.arange(n) / n * 2 * PI
    L = r - rim - hub
    sp = Part()
    prof = np.array([(-.042, .034), (.042, .034), (.03, wide - .035), (-.03, wide - .035)])
    m = hub + L / 2
    x0, x1 = hub - .02, r - rim - .035
    k0, k1 = 1.15, .72
    P = []
    for x, k in ((x0, k0), (x1, k1)):
        P.append([(x, q[0] * k, q[1]) for q in prof])
    P = np.array(P)
    sp.sheet(P, "lak", col, None, False, closed_v=True, flip=True)
    w.put(sp, np.zeros((n, 3)), a)
    if weight:                                              # the counterweight between the spokes, away from the crank
        t = np.linspace(-weight, weight, 13) + PI
        ro = r - rim - .02
        out = [(ro * math.cos(q), ro * math.sin(q)) for q in t]
        inn = [(ro * math.cos(weight) * -1.0, ro * math.sin(q)) for q in t[::-1]]
        w.plate(np.array(out + [(-ro * math.cos(weight) * .92, ro * math.sin(t[-1])), (-ro * math.cos(weight) * .92, ro * math.sin(t[0]))]), (), wide + .012, wide - .02, "lak", col)
    if crank:                                               # the pin for the rods
        w.plate(np.vstack([circle(0, 0, hub * 1.02, 20)]), (), wide + .03, .02, "lak", col)
        web = np.array([(-hub * .8, -hub * .8), (crank, -.085), (crank + .08, 0), (crank, .085), (-hub * .8, hub * .8)])
        w.plate(web, (), wide + .035, .05, "lak", col)
        w.cyl((crank, 0, wide + .02), (crank, 0, wide + .24), .05, "chroom", tyre, 16)
    # stand it up: its outside looks out on side s
    part.put(w, [(0, s * y, 0)], R=np.array([[1.0, 0, 0], [0, 0, float(s)], [0, 1.0, 0]]))
    return part


def disc(part, r, y, s, col="#3b3f43", tyre="#c4c8cb", brake=False, wide=.13):
    """A modern wheel: a solid dished plate."""
    w = Part()
    w.lathe([(.05, .02), (r * .5, .05), (r - .11, .02), (r - .09, .0), (r + .028, 0), (r + .028, .028), (r, .036), (r - .004, wide), (r - .075, wide), (r - .10, wide - .03), (r * .5, .055), (.12, .075), (.11, .14), (.02, .15)], "ijzer", col, 40, hard=25)
    w.lathe([(r - .076, wide + .001), (r - .004, wide + .001)][::-1], "chroom", tyre, 40)
    w.lathe([(r - .004, wide + .0005), (r + .0005, .036)][::-1], "chroom", tyre, 40)
    if brake:
        w.lathe([(.16, .10), (r * .62, .10), (r * .62, .125), (.16, .125)], "chroom", "#9ea4a8", 32, hard=20)
        for a in np.arange(12) / 12 * 2 * PI:
            w.cyl((r * .5 * math.cos(a), r * .5 * math.sin(a), .12), (r * .5 * math.cos(a), r * .5 * math.sin(a), .128), .016, "ijzer", INK, 6)
    part.put(w, [(0, s * y, 0)], R=np.array([[1.0, 0, 0], [0, 0, float(s)], [0, 1.0, 0]]))
    return part


def axle(part, r, kind="disc", **kw):
    """A pair of wheels on an axle through the origin."""
    for s in (-1, 1):
        (disc if kind == "disc" else wheel)(part, r, GAUGE / 2 - .02, s, **kw)
    part.cyl((0, -GAUGE / 2, 0), (0, GAUGE / 2, 0), .075, "ijzer", "#4a4e52", 14)
    return part


def bogie(part, x, r=.46, base=2.5, col="#33373b", spring="#d8b43a", kind="modern"):
    """The frame of a bogie without its wheels (those turn): side beams, springs, axle boxes, brakes. Its middle at x."""
    h = base / 2
    for s in (-1, 1):
        y = s * 1.02
        o = np.array([(-h - .42, r - .02), (-h - .30, r + .13), (-.55, r + .16), (-.38, r + .02), (.38, r + .02), (.55, r + .16), (h + .30, r + .13), (h + .42, r - .02),
                      (h + .40, r + .30), (h + .1, r + .36), (.62, r + .38), (.4, r + .30), (-.4, r + .30), (-.62, r + .38), (-h - .1, r + .36), (-h - .40, r + .30)])
        q = Part().plate(o[np.argsort(np.arctan2(o[:, 1] - r - .18, o[:, 0]))] if False else np.vstack([o[:8], o[8:]]), (), 0, .14, "ijzer", col)
        part.put(q, [(x, y + s * .07, 0)], R=side(s))
        for d in (-h, h):
            part.box(x + d - .16, x + d + .16, y - .10, y + .10, r - .16, r + .16, "ijzer", "#24272a", .03)
            part.cyl((x + d, y + s * .10, r), (x + d, y + s * .15, r), .12, "ijzer", col, 18)
            part.cyl((x + d, y + s * .15, r), (x + d, y + s * .165, r), .085, "lak", spring, 16)
            for a in np.arange(6) / 6 * 2 * PI:
                part.cyl((x + d + .1 * math.cos(a), y + s * .15, r + .1 * math.sin(a)), (x + d + .1 * math.cos(a), y + s * .162, r + .1 * math.sin(a)), .013, "chroom", "#aab0b4", 6)
            for e in (-.27, .27):                            # coil springs on both sides of the box
                coil = [(x + d + e + .055 * math.cos(t), y + .055 * math.sin(t), r - .02 + .30 * t / (2 * PI * 5)) for t in np.linspace(0, 2 * PI * 5, 50)]
                part.pipe(coil, .014, "lak", spring, 5)
        for e in (-.17, .17):                                # the big springs that carry the carriage
            coil = [(x + e + .10 * math.cos(t), y + .10 * math.sin(t), r + .06 + .36 * t / (2 * PI * 5)) for t in np.linspace(0, 2 * PI * 5, 60)]
            part.pipe(coil, .024, "lak", spring, 6)
        part.cyl((x - .5, y + s * .12, r + .22), (x + .42, y + s * .12, r + .34), .035, "chroom", "#aab0b4", 10)      # a damper
        part.cyl((x - .5, y + s * .12, r + .22), (x - .05, y + s * .12, r + .28), .05, "ijzer", INK, 10)
        for d in (-h, h):                                    # brake shoes
            for e in (-1, 1):
                part.box(x + d + e * (r + .05) - .04, x + d + e * (r + .05) + .04, s * .74 - .05, s * .74 + .05, r - .18, r + .2, "ijzer", "#4b4036", .015)
    part.box(x - .35, x + .35, -1.0, 1.0, r + .05, r + .30, "ijzer", col, .04)
    for d in (-h - .36, h + .30):
        part.box(x + d, x + d + .06, -1.0, 1.0, r + .1, r + .24, "ijzer", col, .02)
    return part


def bench(part, x, y, w, face, z=FLOOR, cloth="#a3242b", frame="#7a4a28", mat="stof", high=1.18, gold=True):
    """A seat w wide (its middle at y) that looks along face (+1 or -1 in x); x is the front edge of its cushion."""
    f = -face
    cush = np.array([(0, .30), (.02, .24), (.50, .22), (.56, .30), (.52, .40), (.30, .44), (.06, .45), (.0, .40)])
    back = np.array([(.42, .34), (.56, .30), (.72, high - .10), (.70, high), (.62, high + .03), (.55, high - .02), (.50, .80), (.44, .55)])
    n = 7
    ys = np.linspace(-w / 2, w / 2, n)
    sc = 1 - .10 * np.abs(np.linspace(-1, 1, n)) ** 6
    for o in (cush, back):
        c = o.mean(0)
        P = np.array([[(x + f * (c[0] + (q[0] - c[0]) * k), y + v, z + c[1] + (q[1] - c[1]) * k) for q in o] for v, k in zip(ys, sc)])
        part.sheet(P, mat, cloth, None, True, False, True, flip=f < 0)
        for e, fl in ((0, True), (-1, False)):
            Q = P[e]
            T = np.array([(0, i, i + 1) for i in range(1, len(o) - 1)])
            part.add(mat, Q, T if (fl != (f < 0)) else T[:, ::-1], None, None, cloth)
    if frame:
        for v in (-w / 2 - .02, w / 2 + .02):
            q = np.array([(.0, 0), (.09, 0), (.10, .20), (.48, .18), (.50, 0), (.60, 0), (.76, high + .02), (.68, high + .06), (.60, .62), (.10, .62), (.0, .56)])
            arm = Part().plate(q, (), .02, .04, "hout" if mat == "stof" else "lak", frame)
            part.put(arm, [(x, y + v, z)], R=np.array([[float(f), 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
        if gold:
            part.cyl((x + f * .655, y - w / 2 + .02, z + high + .075), (x + f * .655, y + w / 2 - .02, z + high + .075), .018, "messing", WHITE, 8)
    return part


class Nose:
    """The front of a train as one smooth skin: S(u, v) with u 0..1 from the body to the tip and v the angle round it (pi/2 is the top)."""

    def __init__(self, x0, x1, hw, top, bot, n=4.5, wide=lambda u: (1 - u ** 3) ** .5, high=lambda u: (1 - u ** 2.2) ** .75, tip=1.3, tipbot=.9, low=lambda u: u ** 6):
        self.a = (x0, x1, hw, top, bot, n, wide, high, tip, tipbot, low)

    def at(self, u, v, off=0.):
        u, v = np.broadcast_arrays(np.asarray(u, float), np.asarray(v, float))
        if np.any(off):
            e = 2e-3
            a, b = self.at(np.clip(u + e, 0, .9995), v) - self.at(np.clip(u - e, 0, .9995), v), self.at(u, v + e) - self.at(u, v - e)
            return self.at(u, v) + unit(np.cross(a, b)) * -np.asarray(off, float)[..., None] * self.sign
        x0, x1, hw, top, bot, n, wide, high, tip, tipbot, low = self.a
        u = np.clip(u, 0, 1)
        w = hw * wide(u)
        zt, zb = tip + (top - tip) * high(u), bot + (tipbot - bot) * low(u)
        c, s = np.cos(v), np.sin(v)
        r = (np.abs(c) ** n + np.abs(s) ** n) ** (-1 / n)
        return np.stack([x0 + (x1 - x0) * u, w * r * c, (zt + zb) / 2 + (zt - zb) / 2 * r * s], -1)

    sign = 1.

    @staticmethod
    def disc(n=2.6, k=17, m=0):
        """A grid over a rounded field: (k, k, 2) in -1..1."""
        t = np.linspace(-1, 1, k)
        a, b = np.meshgrid(t, t, indexing="ij")
        big = np.maximum(np.abs(a), np.abs(b))
        q = (np.abs(a) ** n + np.abs(b) ** n) ** (1 / n)
        f = np.where(q > 1e-9, big / np.maximum(q, 1e-9), 0)
        return np.stack([a * f, b * f], -1)

    @staticmethod
    def edge(n=2.6, k=96):
        t = np.arange(k) / k * 2 * PI
        r = (np.abs(np.cos(t)) ** n + np.abs(np.sin(t)) ** n) ** (-1 / n)
        return np.stack([r * np.cos(t), r * np.sin(t)], -1)

    def skin(self, part, mat, col, holes=(), nu=44, nv=96, off=0., two=None, u0=0., paint=None, inner="#d9dcdf"):
        """The skin itself. holes: (u, v, hu, hv, n): the cells inside are left out. paint(u, v) -> rgba per cell."""
        w = np.linspace(0, 1, nu + 1)
        u = u0 + (1 - u0) * (1 - (1 - w) ** 1.9)
        v = np.linspace(-PI / 2, 1.5 * PI, nv + 1)
        U, V = np.meshgrid(u, v, indexing="ij")
        P = self.at(U, V, off)
        cu, cv = (U[1:, 1:] + U[:-1, :-1]) / 2, (V[1:, 1:] + V[:-1, :-1]) / 2
        keep = np.ones(cu.shape, bool)
        for a, b, hu, hv, n in holes:
            keep &= np.abs((cu - a) / hu) ** n + np.abs((cv - b) / hv) ** n > .92
        a, b = P.shape[:2]
        i, j = np.nonzero(keep)
        q = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + (j + 1), i * b + j + 1], 1)
        T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        flat_ = P.reshape(-1, 3)
        g = np.linalg.norm(np.cross(flat_[T[:, 1]] - flat_[T[:, 0]], flat_[T[:, 2]] - flat_[T[:, 0]]), axis=1) > 1e-9
        # smooth across the seam below: normals from the skin itself
        e = 2e-3
        uu, vv = np.clip(U, e, .995), V
        N = unit(np.cross(self.at(uu + e, vv) - self.at(uu - e, vv), self.at(uu, vv + e) - self.at(uu, vv - e))).reshape(-1, 3)
        C = rgb(col) if paint is None else np.tile(paint(cu, cv)[i, j], (2, 1))[g]
        T = T[g]
        f = np.cross(flat_[T[:, 1]] - flat_[T[:, 0]], flat_[T[:, 2]] - flat_[T[:, 0]])
        out = flat_[T].mean(1) - np.array([self.a[0], 0, (self.a[3] + self.a[4]) / 2])
        if (f * out).sum() < 0:
            T = T[:, ::-1]
        if (N[T].mean(1) * out).sum() < 0:
            N = -N
        if two != "in":
            part.add(mat, flat_, T, N[T], None, C)
        if two:
            Q = self.at(U, V, -.05).reshape(-1, 3)
            part.add("lak" if two == "in" else mat, Q, T[:, ::-1], -N[T[:, ::-1]], None, rgb(inner))
        return part

    def patch(self, part, mat, col, u, v, hu, hv, n=2.6, off=.006, k=17):
        """A rounded field that follows the skin."""
        g = self.disc(n, k)
        part.sheet(self.at(u + hu * g[..., 0], v + hv * g[..., 1], np.full((k, k), off)), mat, col, None, True, flip=self.flip)
        return part

    flip = True

    def frame(self, part, mat, col, u, v, hu, hv, n=2.6, off=.008, w0=.93, w1=1.08, k=96, inner=None, sv=None):
        """The rim round such a field; w0 and w1 are its inside and outside, as a part of the field (sv: as a part of this in the v direction, for a field that is much wider than high)."""
        sv = sv or hv
        e = self.edge(n, k)
        e = np.vstack([e, e[:1]])
        ks = (w0, w0 + (w1 - w0) * .25, w0 + (w1 - w0) * .75, w1)
        P = np.stack([self.at(u + hu * e[:, 0] * q, v + (hv + sv * (q - 1)) * e[:, 1], np.full(len(e), o)) for q, o in zip(ks, (off - .03 if inner is None else inner, off, off, off - .012))])
        part.sheet(P, mat, col, None, True, flip=self.flip)
        return part

    def rim(self, part, mat, col, u, v, hu, hv, n=2.6, w0=.90, w1=1.16, k=96, sv=None):
        """The rim of a window as seen from inside the cab: it hides the stepped edge of the skin."""
        sv = sv or hv
        e = self.edge(n, k)
        e = np.vstack([e, e[:1]])
        P = np.stack([self.at(u + hu * e[:, 0] * q, v + (hv + sv * (q - 1)) * e[:, 1], np.full(len(e), o)) for q, o in ((w0, -.045), (w0 + .02, -.065), (w1 - .02, -.065), (w1, -.045))])
        part.sheet(P, mat, col, None, True, flip=not self.flip)
        return part

    def ribbon(self, part, mat, col, u, v0, v1, off=.004, k=7):
        """A painted band: u (n), and its two edges v0 and v1 (n)."""
        u, v0, v1 = np.broadcast_arrays(np.asarray(u, float), v0, v1)
        t = np.linspace(0, 1, k)[None]
        P = self.at(np.repeat(u[:, None], k, 1), v0[:, None] * (1 - t) + v1[:, None] * t, np.full((len(u), k), off))
        part.sheet(P, mat, col, None, True, flip=self.flip)
        return part


def chair(part, x, y, face, cloth="#2456a8", shell="#e9ebed", z=FLOOR, w=.46, high=1.22, arm=True, mat="stof"):
    """A modern seat with a head rest; x is the front edge of its cushion, face the way it looks."""
    f = -face
    n = 9
    t = np.linspace(-1, 1, n)
    ys = t * w / 2
    for o, k0, m, c, sc_ in ((np.array([(0, .33), (.03, .28), (.44, .27), (.50, .34), (.48, .42), (.25, .445), (.05, .45), (-.01, .41)]), 0, mat, cloth, .06),
                       (np.array([(.40, .38), (.49, .36), (.62, .80), (.68, high), (.60, high + .02), (.55, high - .06), (.51, .85), (.43, .56)]), 0, mat, cloth, .08)):
        cen = o.mean(0)
        s = 1 - sc_ * np.abs(t) ** 5
        wing = .035 * np.abs(t) ** 3                          # the sides come forward a little
        P = np.array([[(x + f * (cen[0] + (q[0] - cen[0]) * k - g), y + v, z + cen[1] + (q[1] - cen[1]) * k) for q in o] for v, k, g in zip(ys, s, wing)])
        part.sheet(P, m, c, None, True, False, True, flip=f < 0)
        for e, fl in ((0, True), (-1, False)):
            T = np.array([(0, i, i + 1) for i in range(1, len(o) - 1)])
            part.add(m, P[e], T if (fl != (f < 0)) else T[:, ::-1], None, None, c)
    b = np.array([(.52, .30), (.60, .34), (.74, high + .01), (.70, high + .04), (.66, high)])                        # the shell behind
    q = Part().plate(b, (), w / 2 - .01, w - .02, "lak", shell)
    part.put(q, [(x, y, z)], R=np.array([[float(f), 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
    part.box(x + f * .16, x + f * .40, y - w * .3, y + w * .3, z, z + .29, "ijzer", "#4a4f55", .03)
    if arm:
        for v in (-w / 2 - .015, w / 2 + .015):
            part.box(x + f * .10, x + f * .50, y + v - .022, y + v + .022, z + .60, z + .635, "lak", INK, .015)
    part.box(x + f * .555, x + f * .60, y - w * .32, y + w * .32, z + high - .20, z + high - .03, "stof", "#ffffff", .012)     # a clean cloth for his head
    return part


def bar(part, x0, x1, h, t):
    """A forged rod with a fluted side."""
    o = np.array([(x0, -h), (x1, -h * .8), (x1, h * .8), (x0, h)])
    for s in (-1, 1):
        plaat(part, o, [np.array([(x0 + .22, -h * .45), (x1 - .22, -h * .36), (x1 - .22, h * .36), (x0 + .22, h * .45)])], t * .5, s, t * .5, "chroom", "#cfd2d4")
    part.box(x0 + .2, x1 - .2, -t * .12, t * .12, -h * .5, h * .5, "lak", "#c3261c", 0)


def coal(part, x0, x1, y0, y1, z, rng, high=.95, col="#17181a"):
    """A heap of coal: a rough skin with lumps on it."""
    nx, ny = 34, 16
    X, Y = np.meshgrid(np.linspace(x0, x1, nx), np.linspace(y0, y1, ny), indexing="ij")
    u, v = (X - x0) / (x1 - x0), (Y - y0) / (y1 - y0)
    top = lambda u, v: z + high * (np.sin(PI * np.clip(v, 0, 1)) ** .6) * (1 - .55 * u) * np.clip(u * 9, 0, 1)
    H = top(u, v) + rng.normal(0, .035, X.shape)
    part.sheet(np.stack([X, Y, H], 2), "kool", col, None, False)
    n = 420
    a, b = rng.uniform(.02, .98, n), rng.uniform(.04, .96, n)
    lump = Part()
    P = unit(rng.normal(size=(9, 3))) * rng.uniform(.7, 1.1, (9, 1))
    import bmesh
    bm = bmesh.new()
    for p in P:
        bm.verts.new(p)
    r = bmesh.ops.convex_hull(bm, input=bm.verts)
    bm.verts.index_update(); bm.faces.ensure_lookup_table()
    V = np.array([v_.co for v_ in bm.verts]); T = np.array([[q.index for q in f.verts] for f in bm.faces if len(f.verts) == 3])
    bm.free()
    n_ = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); c = V[T].mean(1)
    T = np.where(((n_ * c).sum(1) < 0)[:, None], T[:, ::-1], T)
    lump.add("kool", V, T, None, None, col)
    size = rng.uniform(.05, .13, n)
    q = rng.uniform(0, 2 * PI, n)
    R = np.einsum("nij,njk->nik", np.stack([rotz(t) for t in q]), np.stack([rotx(t) for t in rng.uniform(0, 6, n)]))
    part.put(lump, np.stack([x0 + a * (x1 - x0), y0 + b * (y1 - y0), top(a, b) + .01], 1), R=R, scale=size)


def old_bogie(part, x, base, col="#c3261c", r=.45):
    """The bogie of a wooden coach or a tender: a riveted frame outside the wheels, leaf springs, axle boxes."""
    h = base / 2
    for s in (-1, 1):
        y = s * 1.03
        o = np.array([(-h - .34, r - .16), (-h - .34, r + .16), (-h + .24, r + .28), (h - .24, r + .28), (h + .34, r + .16), (h + .34, r - .16), (h - .16, r - .16), (h - .3, r + .02), (-h + .3, r + .02), (-h + .16, r - .16)])
        plaat(part, o + [x, 0], (), y + .03 * s if s > 0 else -(y - .03), s, .06, "lak", col)
        rivets(part, [(x + d, y + s * .03, r + .21) for d in np.linspace(-h + .3, h - .3, 7)], (0, s, 0), .018, "lak", col)
        for d in (-h, h):
            part.box(x + d - .12, x + d + .12, y - .07, y + .10, r - .13, r + .13, "ijzer", "#202226", .025)
            part.cyl((x + d, y + s * .10, r), (x + d, y + s * .125, r), .07, "messing", WHITE, 16)
        for i in range(6):                                      # leaf spring in the middle
            q = .46 - i * .065
            part.sweep([(x - q, y, r + .16 - .11 * (1 - (q / .46) ** 2) - i * .022 + .03), (x, y, r + .03 + i * .022 + .02), (x + q, y, r + .16 - .11 * (1 - (q / .46) ** 2) - i * .022 + .03)], [(-.05, -.010), (.05, -.010), (.05, .010), (-.05, .010)], "ijzer", "#34373b", True, up=(0, 0, 1)) if False else \
                part.box(x - q, x + q, y - .05, y + .05, r - .05 + i * .024, r - .03 + i * .024, "ijzer", "#34373b", .004)
        part.box(x - .07, x + .07, y - .07, y + .07, r - .09, r + .14, "ijzer", "#202226", .01)
    part.box(x - .16, x + .16, -1.0, 1.0, r + .06, r + .26, "ijzer", "#202226", .02)
    return part


def plaat_in(part, outer, holes, y, s, thick, mat, col):
    """The lining of a side wall: a plate whose face looks to the middle of the coach."""
    q = Part()
    q.plate(np.asarray(outer, float), [np.asarray(h, float) for h in holes], 0, thick, mat, col)
    part.put(q, [(0, s * y, 0)], R=side(-s))


def curtain(part, x, d, y, z0, z1, col, s):
    """Folded cloth from x, .22 wide towards d, drawn in at two thirds."""
    n, m = 13, 9
    P = np.zeros((n, m, 3))
    for i in range(n):
        for j in range(m):
            u, v = i / (n - 1), j / (m - 1)
            w = .24 - .13 * math.exp(-((v - .36) / .16) ** 2)
            P[i, j] = (x + d * w * u, y - s * (.018 * math.sin(u * PI * 5) + .02), z0 + (z1 - z0) * v)
    part.sheet(P, "stof", col, None, True, flip=(d > 0) == (s > 0), two=True)
    zt = z0 + (z1 - z0) * .36
    part.box(min(x, x + d * .115), max(x, x + d * .115), y - s * .02 - .03, y - s * .02 + .03, zt - .02, zt + .02, "messing", WHITE, .008)


def fence(part, a, b, h, col=INK):
    """Wrought iron between two points: bars, a rail of brass, and a curl between every pair."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = unit(b - a); L = np.linalg.norm(b - a)
    part.pipe([a + [0, 0, h], b + [0, 0, h]], .024, "messing", WHITE, 8)
    for z in (.10, h - .14):
        part.pipe([a + [0, 0, z], b + [0, 0, z]], .014, "lak", col, 6)
    n = max(2, int(round(L / .16)))
    for k in range(n + 1):
        p = a + d * L * k / n
        part.cyl(p, p + [0, 0, h], .012, "lak", col, 6)
        if k < n:
            c = a + d * L * (k + .5) / n
            for z, r in ((h - .07, .045), (h * .48, .055)):
                part.pipe([c + d * r * math.cos(t) + np.array([0, 0, z + r * math.sin(t)]) for t in np.linspace(0, 2 * PI, 13)[:-1]], .008, "lak", col, 5, loop=True)


def case(part_, x, y, z, rng, size=1., col=None):
    """A suitcase, a hat box or a rucksack."""
    part, at, x, y, z = Part(), (x, y, z), 0., 0., 0.
    k = rng.integers(3)
    dice = ("#8a4a24", "#2f6f8f", "#c0392b", "#d8a23c", "#4c7a3a")[rng.integers(5)]
    col = col or dice
    if k < 2:
        w, h = rng.uniform(.5, .72), rng.uniform(.17, .24)
        part.box(x - w / 2, x + w / 2, y - .15, y + .15, z, z + h, "lak", col, .035)
        for d in (-w * .28, w * .28):
            part.box(x + d - .02, x + d + .02, y - .155, y + .155, z - .004, z + h + .005, "hout", "#5b3a20", .006)
        part.pipe([(x - .07, y - .155, z + h * .55), (x - .05, y - .19, z + h * .6), (x + .05, y - .19, z + h * .6), (x + .07, y - .155, z + h * .55)], .010, "hout", "#5b3a20", 6)
    else:
        part.cyl((x, y, z), (x, y, z + .20), .16, "lak", col, 24); part.cyl((x, y, z + .17), (x, y, z + .215), .168, "lak", IVORY, 24)
    part_.put(part, [at], scale=size)


def scene(items):
    """Everything of a preview in one part: [(part, at, yaw)]."""
    all_ = Part()
    for it in items:
        p, at, yaw = (list(it) + [0.0])[:3]
        all_.put(p, [at], yaw)
    return all_


JOBS = []


def look_at(part, views, out, size=(960, 540), ground=None, night=False):
    """Photographs with proof/kijk: views = {name: (eye, aim, fov)}. KIJK_ONLY=a,b in the environment makes only those."""
    only = os.environ.get("KIJK_ONLY")
    views = {k: v for k, v in views.items() if not only or k in only.split(",")}
    if not views:
        return
    part.pack()
    if ground is not None:
        c = np.concatenate([c[0] for l in part.mats.values() for c in l])
        lo, hi = c.min(0), c.max(0)
        part = Part().merge(part)
        part.box(lo[0] - 3, hi[0] + 3, lo[1] - 4, hi[1] + 4, ground - .1, ground, "paint", "#7d9a55", 0)
        part.pack()
    names = sorted(part.mats)
    M = np.array([OWN.get(m) or SHIP.get(m) or (.8, 0, 0, 1) for m in names], F)
    P, N, C, I = [], [], [], []
    for i, m in enumerate(names):
        for p, T, n, u, c in part.mats[m]:
            P.append(p[T].reshape(-1, 9)); N.append(n.reshape(-1, 9)); C.append((c if c.ndim == 3 else np.repeat(c[:, None], 3, 1)).reshape(-1, 12)); I.append(np.full(len(T), i, np.int32))
    P, N, C, I = np.concatenate(P), np.concatenate(N), np.concatenate(C), np.concatenate(I)
    C = np.array(C, F)
    for m, t in TINT.items():                              # the metals bring their own colour in the game
        if m in names:
            C[I == names.index(m)] *= np.tile(np.r_[rgb(t)[:3], 1.0], 3)
    rec = np.zeros(len(P), dtype=[("m", "<i4"), ("p", "<f4", 9), ("n", "<f4", 9), ("c", "<f4", 12)])
    rec["m"], rec["p"], rec["n"], rec["c"] = I, P, N, C
    work = ROOT / "tmp"
    work.mkdir(exist_ok=True)
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    key = "k%d" % (abs(hash(str(out) + str(sorted(views)))) % 10 ** 8)
    b, v = work / (key + ".bin"), work / (key + ".txt")
    with open(b, "wb") as f:
        f.write(struct.pack("<i", len(names))); f.write(M.tobytes()); f.write(struct.pack("<i", len(rec))); f.write(rec.tobytes())
    v.write_text("".join("%s %d %d %f %f %f %f %f %f %f\n" % (work / (key + n + ".ppm"), *size, *e, *a, fov) for n, (e, a, fov) in views.items()))
    while sum(j[0].poll() is None for j in JOBS) >= 2:       # two at once, the machine is shared
        time.sleep(.05)
    JOBS.append((subprocess.Popen(([str(ROOT / "obj" / "kijk.exe")] if os.name == "nt" else ["nice", str(ROOT / "obj" / "kijk")]) + [str(b), str(v)]), key, b, v, list(views), out, len(rec)))


def seen():
    """Waits for the previews and turns them into pictures."""
    for job, key, b, v, views, out, n in JOBS:
        assert job.wait() == 0
        for name in views:
            ppm = ROOT / "tmp" / (key + name + ".ppm")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(ppm), "-q:v", "3", str(out / (name + ".jpg"))], check=True)
            ppm.unlink()
        b.unlink(); v.unlink()
        print("KIJK", n, "tris", " ".join(views), flush=True)
    JOBS.clear()


def material(slot):
    """Only its name matters: the game makes the material."""
    return bpy.data.materials.get(slot) or bpy.data.materials.new(slot)


def export(parts, fbx=True, loose=(), only=None):
    """Every part becomes Art/Rail/SM_Rail<Name>.fbx; an unchanged one keeps its file. `loose`: parts that are single sheets on purpose."""
    if shell_check(parts, loose) and fbx:
        raise SystemExit("SHELLS: faces turned inside out, no FBX written")
    file = ART / "stats.json"
    stats = json.loads(file.read_text()) if file.exists() else {}
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        for m in p.mats:
            assert m in OWN or m in look.TABLE, "%s uses %s" % (name, m)
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
        h = hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        old, path = stats.get(name, {}).get("digest"), ART / ("SM_Rail%s.fbx" % name)
        stats[name] = dict(tris=p.tris(), slots=sorted(p.mats), inside=False, box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        new = old != stats[name]["digest"] or not path.exists()
        print("PART %-18s %8d tris %s %s" % (name, p.tris(), "*" if new else " ", " ".join(sorted(p.mats))), flush=True)
        if fbx and new:
            ART.mkdir(parents=True, exist_ok=True)
            ob = to_blender(p, "SM_Rail" + name, material)
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
            bpy.data.objects.remove(ob)
    if fbx:                                                        # two modules may be built side by side
        with open(ART / ".lock", "w") as lock:
            if fcntl:
                fcntl.flock(lock, fcntl.LOCK_EX)
            now = json.loads(file.read_text()) if file.exists() else {}
            now.update({k: stats[k] for k in parts if k in stats})
            stats = now
            file.write_text(json.dumps(stats, indent=1))
    print("TOTAL %d tris, %d meshes" % (sum(s["tris"] for s in stats.values()), len(stats)), flush=True)
