"""What rides on a line of the magic pencil, and what stands beside it: a train of coloured pencils, mine carts, a rubber duck and
a flamingo, a cloud, a bee on a cable, a rubber on wheels; a gate of two pencils, balloons, lamps, flags, a pot of gold.
usage: blender -b --python build.py -- [fbx] [shots]
fbx: write Art/Pen/SM_Pen*.fbx and stats.json, imported by Tools/ImportPen.py. Metres, +x ahead, +y to the right, z up.
The origin of a car lies on its rails (coaster, mine), on the road, in the water of the slide, .25 above the rainbow, .75 under
the line of the cable: see UIslandPenShow::Trains and island::pen::Pencil::Place (where the hips are)."""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "park"))
from base import *
from coaster import seats, bogie

LEAD = "#40f3e5"
TOX = np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]])                   # turns what stands up so that it points ahead
FULL = np.arange(72) / 72 * 2 * PI


def cells(path, colours):
    """One colour per face of a profile, all along a path of so many points."""
    return np.broadcast_to(np.array([rgb(c) if isinstance(c, str) else c for c in colours], np.float32)[None], (path - 1, len(colours), 4)).copy()


def star(p, at, right, up, r, mat="glowpaint", col=GOLD, thick=.05, inner=.5):
    """A star with five points; it looks to where right x up... away from both sides."""
    a = np.arange(10) / 10 * 2 * PI
    q = np.stack([np.sin(a), np.cos(a)], 1) * np.where(np.arange(10) % 2, inner, 1.)[:, None] * r
    at, right, up = np.asarray(at, float), unit(right), unit(up)
    face = np.cross(right, up)
    path = np.array([at - face * thick / 2, at + face * thick / 2])
    c = rgb(col, .9) if mat == "glowpaint" else col
    if np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]) < 0:
        q = q[::-1]
    rr, uu = np.tile(right, (2, 1)), np.tile(up, (2, 1))
    if np.dot(np.cross(rr[0], uu[0]), face) < 0:                        # sweep wants right-hand frames of whoever travels along it
        path = path[::-1]
    p.sweep(path, q, mat, c, True, False, True, frames=(rr, uu), hard=10)


def eyes(p, at, side, look_, r, lid=None, pupil="#16181a"):
    """A friendly pair, mirrored in the middle."""
    for s in (-1, 1):
        e = np.array([at[0], s * side, at[1]])
        d = unit(np.array([look_[0], s * look_[1], look_[2]]))
        p.ball(e, r, "gloss", "#ffffff", 20, 12)
        p.ball(e + d * r * .52, r * .62, "gloss", pupil, 16, 10)
        p.ball(e + d * r * 1.02 + np.array([0, -s * r * .1, r * .26]), r * .17, "gloss", "#ffffff", 8, 6)
        if lid:
            p.ball(e - d * r * .16 + [0, 0, r * .16], r * 1.02, "gloss", lid, 20, 12)


# ---------------------------------------------------------------- the coaster: a box of coloured pencils
HEX = np.array([(-.60, .14), (.60, .14), (1.0, .54), (.72, .97), (-.72, .97), (-1.0, .54)])


def hexr(a, mid=.545):
    """How far the outside of the pencil is, seen from its middle, for angles a (0 is right, up is a quarter)."""
    d = np.stack([np.cos(a), np.sin(a)], 1)
    out = np.full(len(a), 9.)
    for k in range(6):
        u, v = HEX[k] - [0, mid], HEX[(k + 1) % 6] - [0, mid]
        e = v - u
        den = d[:, 0] * e[1] - d[:, 1] * e[0]
        with np.errstate(divide="ignore", invalid="ignore"):
            t = (u[0] * e[1] - u[1] * e[0]) / den
            w = (u[0] * d[:, 1] - u[1] * d[:, 0]) / den
        ok = (t > 0) & (w >= -1e-6) & (w <= 1 + 1e-6)
        out = np.where(ok, np.minimum(out, t), out)
    return out


def tub(p, x0, x1, tone, dark, light, seat):
    """The open part of a pencil: six sides, the top one gone."""
    o = [(-.60, .14), (.60, .14), (1.0, .54), (.72, .97), (.63, .97), (.86, .55), (.56, .27), (-.56, .27), (-.86, .55), (-.63, .97), (-.72, .97), (-1.0, .54)]
    xs = np.array([x0, x0 + .09, x0 + .16, x1 - .16, x1 - .09, x1])
    side = [dark, tone, light, CREAM, DARK, DARK, "#30363b", DARK, DARK, CREAM, light, tone]
    band = [GOLD if k in (0, 1, 2, 10, 11) else c for k, c in enumerate(side)]
    C = np.concatenate([cells(2, band if k in (1, 3) else side) for k in range(5)])
    path = np.column_stack([xs, np.zeros(6), np.zeros(6)])
    p.sweep(path, o, "gloss", C, up=(0, 0, 1), hard=20)
    for x in (x0, x1 - .07):
        p.sweep([(x, 0, 0), (x + .07, 0, 0)], [(-.58, .2), (.58, .2), (.90, .55), (.66, .93), (-.66, .93), (-.90, .55)], "gloss", dark, up=(0, 0, 1), hard=20)
    seats(p, -.25, seat)
    bogie(p, .1)
    p.sweep([(.62, -.68, .62), (.62, .68, .62)], [(-.16, -.32), (.14, -.32), (.22, .16), (.10, .26), (-.08, .24)], "gloss", dark, up=(0, 0, 1), hard=30)
    for s in (-1, 1):
        n = unit(np.array([0, s * .43, .28]))
        star(p, np.array([-.12, s * .875, .765]) + n * .012, np.array([1., 0, 0]) * s, np.cross(n, np.array([1., 0, 0]) * s), .15, "glowpaint", "#fff3b8", .03)
        bulbs(p, [(x1 - .22 - .23 * i, s * .675, .985) for i in range(9)], .03, ("#ffe9b0",))
    p.cyl((x0, 0, .30), (x0 - .46, 0, .24), .05, "steel", "#8b949b", 10)
    p.ball((x0 - .46, 0, .24), .085, "steel", "#8b949b", 10, 6)


def pencils():
    tub(parts["Head"], -1.16, 1.12, "#ffc21a", "#f09a00", "#ffd95a", "#d8322b")
    tub(parts["CarA"], -1.16, 1.12, "#ee3b34", "#b81f22", "#ff6a55", "#274a8f")
    tub(parts["CarB"], -1.16, 1.12, "#2a86f0", "#1a56b8", "#5fb0ff", "#d8322b")
    tub(parts["Tail"], -1.16, 1.12, "#35b558", "#1d8240", "#6fdc7f", "#274a8f")
    # ---- The sharpened point. Where a cone cuts six flat sides the paint ends in scallops: that comes out by itself.
    h = parts["Head"]
    xs = np.concatenate([np.linspace(1.12, 2.2, 45), np.linspace(2.24, 3.12, 20)])
    hx, tip = hexr(FULL), 3.16
    cone = np.stack([np.cos(FULL) * 1.06, np.sin(FULL) * .50], 1)
    G, K = np.zeros((len(xs), 72, 3)), np.zeros((len(xs) - 1, 72, 4), np.float32)
    for i, x in enumerate(xs):
        c = (tip - x) / (tip - 1.30)
        rc = np.linalg.norm(cone, axis=1) * c
        ang = np.arctan2(cone[:, 1], cone[:, 0])
        rh = hexr(ang)
        r = np.minimum(rh, rc)
        mid = .545 - .10 * max(0., (x - 1.12) / 2.)
        G[i] = np.stack([np.full(72, x), np.cos(ang) * r, mid + np.sin(ang) * r], 1)
        if i < len(xs) - 1:
            wavy = 2.60 + .045 * np.sin(FULL * 6)
            sector = np.floor(((np.degrees(FULL) + 0.) % 360) / 60.).astype(int)
            paint = [rgb("#ffd95a"), rgb("#ffcf3a"), rgb("#ffd95a"), rgb("#f09a00"), rgb("#ffc21a"), rgb("#f09a00")]
            for j in range(72):
                K[i, j] = paint[sector[j]] if rh[j] < rc[j] else (rgb(LEAD, .6) if x > wavy[j] else rgb("#f2cf9a" if j % 2 else "#eec489"))
    h.sheet(G, "gloss", K, closed_v=True, flip=True)
    h.ball((3.10, 0, .447), .035, "glow", LEAD, 12, 8)
    # Its face.
    eyes(h, (1.98, .80), .27, (.80, .30, .30), .17, "#ffc21a")
    h.pipe(wave([(2.36, -.30, .50), (2.50, -.17, .385), (2.55, 0, .345), (2.50, .17, .385), (2.36, .30, .50)], 18), .022, "gloss", "#7a2c1c", 8)
    for s in (-1, 1):
        h.ball((2.16, s * .455, .60), .075, "gloss", "#ff8f8f", 14, 8)
    # ---- And at the end the metal ring and the rubber.
    t = parts["Tail"]
    a = np.arange(36) / 36 * 2 * PI
    pr = np.stack([np.cos(a) * .86, .52 + np.sin(a) * .42], 1)
    ferr = np.array([-1.16, -1.20, -1.24, -1.30, -1.36, -1.42, -1.48, -1.54, -1.60, -1.66, -1.72])[::-1]
    w = np.array([1., 1.05, .97, 1.05, .97, 1.05, .97, 1.05, .97, 1.05, 1.])
    G = np.array([np.stack([np.full(36, x), pr[:, 0] * k, .52 + (pr[:, 1] - .52) * k], 1) for x, k in zip(ferr, w)])
    t.sheet(G, "steel", "#dfe4e8", closed_v=True, flip=True)
    xs = np.array([-1.72, -1.80, -2.0, -2.16, -2.26, -2.32, -2.34])[::-1]
    w = np.array([.98, 1.0, 1.0, .95, .82, .5, .004])[::-1]
    G = np.array([np.stack([np.full(36, x), pr[:, 0] * k, .52 + (pr[:, 1] - .52) * k], 1) for x, k in zip(xs, w)])
    t.sheet(G, "gloss", "#ff7fa8", closed_v=True, flip=True)


# ---------------------------------------------------------------- the mine
IRON, PLANKS = "#4d555c", ("#a5713f", "#94602f", "#b07d49", "#8a5829")
GEMS = ("#7fe9ff", "#ff8ae0", "#a8ff9a", "#ffd36b", "#b79bff")


def crystal(p, at, d, h, r, col):
    at, d = np.asarray(at, float), unit(d)
    p.cyl(at, at + d * h * .72, r, "glow", col, 6, r * 1.06)
    p.cyl(at + d * h * .72, at + d * h, r * 1.06, "glow", lerp(col, "#ffffff", .45), 6, .004)


def cart(p, seat, k0):
    wide = lambda z: .70 + (z - .32) * .32
    zs = np.linspace(.32, 1.0, 5)
    for s in (-1, 1):
        for k in range(4):
            a, b = zs[k] + .008, zs[k + 1] - .008
            o = [(s * wide(a), a), (s * wide(b), b), (s * (wide(b) - .06), b), (s * (wide(a) - .06), a)]
            p.sweep([(-1.04, 0, 0), (1.04, 0, 0)], o if s > 0 else o[::-1], "wood", PLANKS[(k + k0) % 4], up=(0, 0, 1), hard=20)
    for x in (-1.04, .98):
        for k in range(4):
            a, b = zs[k] + .008, zs[k + 1] - .008
            p.sweep([(x, 0, 0), (x + .06, 0, 0)], [(-wide(a) + .05, a), (wide(a) - .05, a), (wide(b) - .05, b), (-wide(b) + .05, b)], "wood", PLANKS[(k + k0 + 2) % 4], up=(0, 0, 1), hard=20)
    p.box(-1.02, 1.02, -.68, .68, .26, .33, "wood", "#7a4c22", .01)
    # Iron round it, with rivets.
    for x in (-.99, 0., .99):
        path = [(x, -wide(1.) - .015, 1.0), (x, -wide(.33) - .015, .33), (x, -.66, .245), (x, .66, .245), (x, wide(.33) + .015, .33), (x, wide(1.) + .015, 1.0)]
        for a, b in zip(path[:-1], path[1:]):
            a, b = np.array(a), np.array(b)
            n = unit(np.cross([1., 0, 0], b - a))
            q = [(-.05, -.014), (.05, -.014), (.05, .014), (-.05, .014)]
            p.sweep([a, b], q, "steel", IRON, frames=(np.tile([1., 0, 0], (2, 1)) if np.dot(np.cross(n, [1., 0, 0]), b - a) < 0 else np.tile([-1., 0, 0], (2, 1)), np.tile(n, (2, 1))), hard=20)
        for s in (-1, 1):
            z = np.array([.44, .62, .80, .94])
            bolts(p, np.stack([np.full(4, x), s * (wide(z) + .028), z], 1), (0, s * .92, -.4), .026, .02, "#8f989e", "steel")
    c = np.array([(-1.02, -wide(1.)), (1.02, -wide(1.)), (1.02, wide(1.)), (-1.02, wide(1.))])
    for a, b in zip(c, np.roll(c, -1, 0)):
        p.cyls([(*a, 1.01)], [(*b, 1.01)], .045, "steel", IRON, 10)
    for a in c:
        p.ball((*a, 1.01), .058, "steel", "#6d767d", 10, 6)
    # Wheels with spokes.
    for x in (-.62, .62):
        p.cyl((x, -.60, .21), (x, .60, .21), .045, "steel", "#6d767d", 10)
        for s in (-1, 1):
            w = Part()
            w.lathe([(.17, -.045), (.255, -.045), (.255, -.02), (.215, -.012), (.215, .045), (.17, .045), (.17, -.045)], "steel", "#8f989e", 24)
            w.lathe([(0, -.05), (.06, -.05), (.06, .05), (0, .05)], "steel", IRON, 12)
            an = np.arange(6) / 6 * 2 * PI
            v = np.stack([np.cos(an), np.sin(an), np.zeros(6)], 1)
            w.cyls(v * .05, v * .18, .018, "steel", IRON, 6, caps=False)
            p.put(w, [(x, s * .46, .215)], R=np.array([[1., 0, 0], [0, 0, float(-s)], [0, float(s), 0]]))
        p.box(x - .10, x + .10, -.52, .52, .19, .29, "steel", IRON, .02)
    g = Part()
    seats(g, -.25, seat)
    p.put(g, [(0, 0, .05)], scale=np.array([[1., .86, 1.]]))
    p.cyl((.58, -.62, .93), (.58, .62, .93), .032, "steel", "#8f989e", 10)
    p.cyl((-1.06, 0, .34), (-1.46, 0, .28), .045, "steel", "#6d767d", 10)
    p.ball((-1.46, 0, .28), .075, "steel", "#6d767d", 10, 6)


def lantern(p, at, s=1.):
    x, y, z = at
    p.box(x - .10 * s, x + .10 * s, y - .10 * s, y + .10 * s, z, z + .03 * s, "steel", IRON, .008)
    p.lathe([(.055 * s, 0), (.075 * s, .06 * s), (.075 * s, .16 * s), (.05 * s, .22 * s)], "glow", "#ffc46b", 12, (x, y, z + .03 * s), hard=80)
    for a, b in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
        p.cyl((x + a * .085 * s, y + b * .085 * s, z + .02 * s), (x + a * .085 * s, y + b * .085 * s, z + .25 * s), .010 * s, "steel", IRON, 6)
    p.lathe([(1e-4, .25 * s), (.14 * s, .25 * s), (.06 * s, .33 * s), (.02 * s, .35 * s), (1e-4, .35 * s)], "steel", IRON, 12, (x, y, z), hard=30)
    a = np.linspace(0, PI, 10)
    p.pipe(np.stack([np.full(10, x), y + np.cos(a) * .06 * s, z + .34 * s + np.sin(a) * .06 * s], 1), .010 * s, "steel", IRON, 6)


def mine():
    cart(parts["MineHead"], "#d8322b", 0)
    cart(parts["MineCar"], "#2f7d4a", 1)
    cart(parts["MineTail"], "#274a8f", 2)
    h = parts["MineHead"]
    # In front: a buffer, a lantern on a bent arm, a pickaxe on its nose.
    h.box(1.04, 1.14, -.62, .62, .30, .46, "wood", "#7a4c22", .02)
    for s in (-1, 1):
        h.cyl((1.10, s * .42, .38), (1.32, s * .42, .38), .05, "steel", "#6d767d", 10)
        h.cyl((1.30, s * .42, .38), (1.36, s * .42, .38), .12, "steel", "#8f989e", 16)
    h.pipe(wave([(1.03, 0, .70), (1.12, 0, 1.15), (1.25, 0, 1.36), (1.45, 0, 1.36)], 14), .026, "steel", IRON, 8)
    lantern(h, (1.45, 0, .98), 1.05)
    d = unit(np.array([0, .82, .57]))
    m = np.array([1.085, 0, .74])
    h.cyl(m - d * .46, m + d * .46, .026, "wood", "#d9a566", 8)
    q = wave([m + d * .40 + np.array([0, -.57, .82]) * .32 - d * .10, m + d * .43, m + d * .40 - np.array([0, -.57, .82]) * .32 - d * .10], 12)
    h.sweep(q, rrect(-.03, .03, -.035, .035, .01, 1), "steel", "#aab2b8", up=(1, 0, 0), scale=np.concatenate([np.linspace(.25, 1, 6), np.linspace(1, .25, len(q) - 6)]))
    # Behind: what they found.
    t = parts["MineTail"]
    rng = np.random.default_rng(5)
    t.box(-1.62, -1.06, -.66, .66, .34, .42, "wood", "#7a4c22", .02)
    for s in (-1, 1):
        t.box(-1.62, -1.06, s * .66 - .03, s * .66 + .03, .42, .70, "wood", PLANKS[1], .01)
    t.box(-1.65, -1.59, -.69, .69, .42, .70, "wood", PLANKS[2], .01)
    for k in range(26):
        y, x = rng.uniform(-.55, .55), rng.uniform(-1.52, -1.14)
        t.ball((x, y, .50 + rng.uniform(0, .16)), rng.uniform(.07, .13), "steel", "#ffc63a", 6, 4)
    for k in range(9):
        y = -.52 + k * .13
        crystal(t, (rng.uniform(-1.45, -1.2), y, .48), (rng.uniform(-.35, .1), y * .7 + rng.uniform(-.2, .2), 1.), rng.uniform(.38, .72), rng.uniform(.05, .085), GEMS[k % 5])


# ---------------------------------------------------------------- the water slide
def torus(p, a, b, z, r, mat, colours, seg=48, tube=20):
    u, v = np.arange(seg) / seg * 2 * PI, np.arange(tube) / tube * 2 * PI
    P = np.stack([np.stack([(a + r * np.cos(v)) * np.cos(t), (b + r * np.cos(v)) * np.sin(t), z + r * np.sin(v)], 1) for t in u])
    K = np.array([[rgb(colours(i / seg, j / tube)) for j in range(tube)] for i in range(seg)], np.float32)
    p.sheet(P, mat, K, closed_u=True, closed_v=True)


def swim(name, tone, dark, light, neck, head):
    p = parts[name]
    torus(p, .60, .50, .20, .25, "gloss", lambda u, v: light if .60 < v < .90 else tone)
    p.lathe([(1e-4, .06), (.42, .06), (.44, .10), (.40, .15), (1e-4, .13)], "fabric", dark, 28, hard=60)
    for s in (-1, 1):
        # Wings, and a grip on each.
        g = Part()
        n = 16
        t = np.linspace(0, 1, n)
        for k, (l, h) in enumerate(((.62, .30), (.50, .22), (.36, .15))):
            top = np.stack([.18 - l * t - .10 * k * 0, np.zeros(n) + .012 * k + .05 * np.sin(PI * t) ** .6, .10 * t + h * np.sin(PI * np.clip(t, 0, 1)) ** .7 * .8 - .02], 1)
            low = np.stack([.18 - l * t, np.zeros(n), .10 * t - h * .5 * np.sin(PI * t) ** .7 - .02], 1)
            mid = (top + low) / 2 + [0, .05 + .02 * k, 0]
            for q in (top, mid, low):                                          # it lies against the ring
                q[:, 1] += .75 * np.sqrt(1 - (q[:, 0] / .87) ** 2) - .75
            g.sheet(np.stack([top, mid, low], 1), "gloss", (dark, tone, light)[k], two=True)
        p.put(g, [(0, .735, .24)] if s > 0 else [(0, -.735, .24)], scale=np.array([[1., float(s), 1.]]))
        p.pipe(wave([(.32, s * .52, .44), (.26, s * .54, .56), (.10, s * .54, .56), (.04, s * .52, .45)], 12), .026, "rubber", "#2b2f33", 8)
    q = wave([(-.72, 0, .26), (-.96, 0, .38), (-1.06, 0, .60)], 10)
    a = np.arange(16) / 16 * 2 * PI
    p.sweep(q, np.stack([np.cos(a) * .26, np.sin(a) * .13], 1), "gloss", tone, up=(0, 0, 1), hard=80, scale=np.linspace(1, .12, len(q)))
    neck = wave(neck, 20)
    p.sweep(neck, np.stack([np.cos(a), np.sin(a)], 1), "gloss", tone, up=(0, 1, 0), hard=80, scale=np.interp(np.linspace(0, 1, len(neck)), [0, .5, 1], head["neck"]))
    p.ball(head["at"], head["r"], "gloss", tone, 24, 16)
    return p


def duck():
    y = swim("Duck", "#ffd21f", "#f5a800", "#ffe878", [(.62, 0, .28), (.80, 0, .50), (.86, 0, .72), (.86, 0, .86)], dict(neck=[.24, .19, .20], at=(.90, 0, .96), r=.27))
    b = Part()
    b.lathe([(1e-4, 0), (.15, .0), (.17, .05), (.13, .20), (1e-4, .25)], "gloss", "#ff8a1c", 20, hard=60, squash=1.)
    y.put(b, [(1.11, 0, .925)], R=TOX, scale=np.array([[.42, 1., 1.]]))
    y.put(b, [(1.09, 0, .845)], R=TOX, scale=np.array([[.30, .85, .82]]))
    eyes(y, (1.04, 1.06), .135, (.80, .45, .16), .062)
    for k, (dx, dz, h) in enumerate(((0, .0, .20), (-.06, -.02, .15), (-.12, -.05, .11))):       # a tuft
        y.sweep(wave([(.88 + dx, 0, 1.18 + dz), (.84 + dx, 0, 1.28 + dz), (.74 + dx, 0, 1.22 + dz + h)], 8), np.stack([np.cos(FULL[::9]), np.sin(FULL[::9])], 1) * .034, "gloss", "#ffd21f", up=(0, 1, 0), hard=80, scale=np.linspace(1, .15, len(wave([(0, 0, 0), (1, 0, 0), (2, 0, 1)], 8))))
    f = swim("Flamingo", "#ff6fa5", "#e03c80", "#ffb3cf", [(.62, 0, .28), (.86, 0, .44), (.96, 0, .74), (.82, 0, 1.0), (.84, 0, 1.16)], dict(neck=[.19, .105, .115], at=(.90, 0, 1.22), r=.165))
    q = wave([(1.0, 0, 1.22), (1.14, 0, 1.21), (1.24, 0, 1.12), (1.27, 0, 1.0)], 12)
    a = np.arange(14) / 14 * 2 * PI
    sc = np.linspace(1, .2, len(q))
    f.sweep(q[:8], np.stack([np.cos(a) * .085, np.sin(a) * .085], 1), "gloss", "#fff1e6", up=(0, 1, 0), hard=80, scale=sc[:8])
    f.sweep(q[7:], np.stack([np.cos(a) * .086, np.sin(a) * .086], 1), "gloss", "#23292f", up=(0, 1, 0), hard=80, scale=sc[7:])
    eyes(f, (.97, 1.28), .115, (.70, .65, .16), .042)


# ---------------------------------------------------------------- over the rainbow, and along the cable
def puffs(p, balls, mat="glowpaint"):
    """A cloud: white above, a little blue below, and it glows softly in the dark."""
    for x, y, z, r in balls:
        t = np.linspace(-PI / 2, PI / 2, 15)
        prof = np.stack([np.maximum(1e-4, np.cos(t)) * r, np.sin(t) * r], 1)
        c = np.array([rgb(lerp("#b9d6f5", "#ffffff", min(1., max(0., .5 + .75 * math.sin((a + b) / 2)))), .10) for a, b in zip(t[:-1], t[1:])], np.float32)
        p.lathe(prof, mat, c, 28, (x, y, z), hard=80)


def cloud():
    p = parts["Cloud"]
    puffs(p, [(.95, 0, .30, .52), (.62, .62, .26, .44), (.62, -.62, .26, .44), (0, .92, .24, .46), (0, -.92, .24, .46), (-.62, .84, .30, .46), (-.62, -.84, .30, .46), (-1.05, .40, .36, .52), (-1.05, -.40, .36, .52), (0, 0, .02, .62), (-.75, 0, .50, .50), (1.28, .34, .16, .28), (1.28, -.34, .16, .28)])
    g = Part()
    seats(g, -.12, "#ff8fc0")
    p.put(g, [(0, 0, -.06)])
    # It smiles.
    for s in (-1, 1):
        a = np.linspace(.15, PI - .15, 10)
        p.pipe(np.stack([np.full(10, 1.0) + .465 * np.cos(np.full(10, .30)), s * .19 + np.cos(a) * .065, .42 + np.sin(a) * .062], 1), .018, "gloss", "#28425e", 8)
        p.ball((1.38, s * .30, .30), .052, "gloss", "#ff9ab8", 12, 8)
        star(p, (.35, s * 1.30, .62), np.array([1., 0, 0]) * -s, (0, 0, 1), .17, "glow", "#ffd92e", .06)
        p.cyl((.35, s * 1.27, .20), (.35, s * 1.30, .50), .018, "gloss", GOLD, 8)
    a = np.linspace(PI + .35, 2 * PI - .35, 14)
    p.pipe(np.stack([np.full(14, 1.468), np.cos(a) * .12, .35 + np.sin(a) * .085], 1), .018, "gloss", "#28425e", 8)
    p.pipe(wave([(.52, -.55, .72), (.60, -.30, .84), (.60, .30, .84), (.52, .55, .72)], 16), .035, "gloss", GOLD, 10)


def bee():
    p = parts["Bee"]
    t = np.linspace(-PI / 2, PI / 2, 25)
    g = Part()
    c = np.array([rgb("#ffcf24" if int(k / 24 * 7.99) % 2 else "#2a2622") for k in range(24)], np.float32)
    g.lathe(np.stack([np.maximum(1e-4, np.cos(t)) ** .8 * .36, np.sin(t) * .92], 1), "gloss", c, 28, hard=80)
    p.put(g, [(-.10, 0, .12)], R=TOX)
    p.ball((.92, 0, .22), .34, "gloss", "#ffcf24", 28, 18)
    eyes(p, (1.10, .30), .165, (.85, .32, .14), .115)
    p.pipe(wave([(1.235, -.12, .155), (1.262, 0, .105), (1.235, .12, .155)], 12), .016, "gloss", "#5a2a14", 8)
    for s in (-1, 1):
        p.ball((1.17, s * .235, .17), .045, "gloss", "#ff8f8f", 12, 8)
        p.pipe(wave([(.95, s * .10, .53), (1.02, s * .15, .72), (1.16, s * .20, .80)], 10), .016, "gloss", "#2a2622", 8)
        p.ball((1.16, s * .20, .80), .05, "glow", "#ffe28a", 12, 8)
        # Wings: a rim and a pane.
        for (l, w, x, z, tilt) in ((.95, .36, .22, .34, .30), (.66, .27, -.22, .28, .12)):
            a = np.arange(28) / 28 * 2 * PI
            o = np.stack([x + np.sin(a) * w * (.75 + .35 * (1 - np.cos(a)) / 2) - .18 * (1 - np.cos(a)) / 2, s * (.26 + l * (1 - np.cos(a)) / 2), z + tilt * (1 - np.cos(a)) / 2], 1)
            p.pipe(o, .018, "gloss", "#ffffff", 8, loop=True)
            m = o.mean(0)
            p.sheet(np.stack([np.tile(m, (28, 1)), o], 1), "tubeglass", "#d6f4ff", closed_u=True, two=True)
        p.cyl((.42, s * .10, .40), (.42, s * .24, .72), .022, "steel", "#8b949b", 8)
        p.cyl((.42, s * .20, .72), (.42, s * .38, .74), .032, "rubber", "#2b2f33", 10)
        p.pipe(wave([(.10, s * .34, .06), (.26, s * .42, -.22), (.36, s * .42, -.40)], 10), .035, "gloss", "#2a2622", 8)
        p.ball((.40, s * .42, -.43), .07, "gloss", "#ff8a1c", 12, 8)
    g = Part()
    g.lathe([(.09, 0), (.05, .12), (1e-4, .24)], "gloss", "#2a2622", 14, hard=80)
    p.put(g, [(-1.0, 0, .12)], R=np.array([[0, 0, -1.], [0, 1., 0], [1., 0, 0]]))
    # The saddle, its back, and the arm that hangs on the cable.
    p.box(-.34, .26, -.21, .21, .42, .49, "fabric", RED, .03)
    p.sweep(wave([(-.36, 0, .46), (-.46, 0, .72), (-.50, 0, .98)], 10), rrect(-.22, .22, -.035, .035, .03, 3), "fabric", RED, up=(1, 0, 0))
    p.pipe(wave([(-.56, 0, .30), (-.66, 0, 1.0), (-.62, 0, 1.9), (-.30, 0, 2.6), (0, 0, 2.86)], 26), .042, "gloss", "#f4f6f7", 12)
    p.box(-.30, .30, -.05, .05, 2.80, 3.0, "gloss", RED, .03)
    for x in (-.20, .20):
        w = Part()
        w.lathe([(0, -.04), (.13, -.04), (.13, -.03), (.10, 0), (.13, .03), (.13, .04), (0, .04)], "steel", "#dfe4e8", 20)
        p.put(w, [(x, 0, 3.05 + .13)], R=rotx(PI / 2))
        for s in (-1, 1):
            p.box(x - .05, x + .05, s * .07 - .012, s * .07 + .012, 2.9, 3.22, "steel", IRON2, .008)


# A chairlift for two: a bench of coloured slats on one arm that hangs on the cable, a bar for the feet. The arm goes up behind the
# back and beside the head, so that nothing hangs in the picture of whoever rides it. The hips are where those on the bee are.
def chair(name, a, b):
    p = parts[name]
    for k in range(4):                                     # the seat
        p.box(-.34 + k * .155, -.34 + k * .155 + .135, -.66, .66, .43, .485, "gloss", a if k % 2 == 0 else b, .02)
    for k in range(3):                                     # and its back: lower than he is, or from behind there is nobody on it
        z = .56 + k * .12
        x = -.40 - k * .024
        p.box(x - .028, x + .028, -.66, .66, z, z + .102, "gloss", b if k % 2 == 0 else a, .02)
    for s in (-1, 1):
        q = s * .70
        p.pipe(wave([(.31, q, .36), (-.10, q, .36), (-.36, q, .42), (-.43, q, .66), (-.48, q, .94)], 22), .036, "gloss", "#f4f6f7", 10)
        p.pipe(wave([(-.45, q, .76), (-.18, q, .78), (.12, q, .75), (.24, q, .58), (.31, q, .36)], 22), .030, "gloss", "#f4f6f7", 10)
        p.ball((.31, q, .36), .05, "gloss", a, 12, 8)
        p.pipe(wave([(.31, q, .36), (.48, q, .10), (.55, q, -.08)], 12), .026, "gloss", "#f4f6f7", 8)
    p.cyl((.55, -.74, -.08), (.55, .74, -.08), .034, "rubber", "#2b2f33", 10)
    p.cyl((-.48, -.72, .94), (-.48, .72, .94), .040, "gloss", "#f4f6f7", 12)
    p.cyl((.31, -.70, .36), (.31, .70, .36), .030, "gloss", "#f4f6f7", 10)
    p.pipe(wave([(-.48, 0, .94), (-.66, 0, 1.6), (-.56, 0, 2.25), (-.28, 0, 2.7), (0, 0, 2.90)], 26), .048, "gloss", "#f4f6f7", 12)
    p.ball((-.48, 0, .94), .085, "gloss", a, 14, 10)
    p.box(-.26, .26, -.05, .05, 2.84, 3.0, "gloss", a, .03)
    for x in (-.17, .17):
        w = Part()
        w.lathe([(0, -.04), (.13, -.04), (.13, -.03), (.10, 0), (.13, .03), (.13, .04), (0, .04)], "steel", "#dfe4e8", 20)
        p.put(w, [(x, 0, 3.05 + .13)], R=rotx(PI / 2))
        for s in (-1, 1):
            p.box(x - .05, x + .05, s * .07 - .012, s * .07 + .012, 2.9, 3.22, "steel", IRON2, .008)


# ---------------------------------------------------------------- the road: a rubber on wheels
def gum():
    p = parts["Gum"]
    o = [(-.70, .30), (.70, .30), (.80, .40), (.80, .86), (.74, .94), (.66, .94), (.64, .42), (-.64, .42), (-.66, .94), (-.74, .94), (-.80, .86), (-.80, .40)]
    xs = np.array([-.86, -.60, -.52, .30, .38, .62])
    blue, paper, band = ["#2f7fe8"] * 12, ["#fff8ea"] * 12, ["#23467a"] * 12
    inside = lambda c: [DARK if 5 <= k <= 7 else v for k, v in enumerate(c)]
    C = np.concatenate([cells(2, inside(c)) for c in (blue, band, paper, band, ["#ff6f9c"] * 12)])
    p.sweep(np.column_stack([xs, np.zeros(6), np.zeros(6)]), o, "gloss", C, up=(0, 0, 1), hard=20)
    r = rrect(-.80, .80, -.32, .32, .12, 5)
    for x0, d, col in ((.62, 1, "#ff6f9c"), (-.86, -1, "#2f7fe8")):
        k = np.array([0, .45, .68, .80, .86, .88])
        s = np.array([1, 1, .97, .90, .78, .55])
        path = np.column_stack([x0 + d * k, np.zeros(6), np.full(6, .62)])
        if d < 0:
            path, s = path[::-1], s[::-1]
        p.sweep(path, r, "gloss", col, up=(0, 0, 1), hard=40, scale=s)
    g = Part()
    seats(g, -.10, "#ffc21a")
    p.put(g, [(0, 0, .10)])
    a = np.arange(24) / 24 * 2 * PI
    for s in (-1, 1):
        star(p, (-.11, s * .812, .64), np.array([1., 0, 0]) * -s, (0, 0, 1), .17, "glowpaint", "#ffc21a", .03)
        for x in (-.98, 1.0):
            w = Part()
            w.lathe([(.16, -.13), (.27, -.14), (.33, -.09), (.345, 0), (.33, .09), (.27, .14), (.16, .13), (.16, -.13)], "rubber", "#23272b", 28, hard=50)
            w.lathe([(0, -.10), (.165, -.10), (.165, .10), (.10, .145), (0, .145)], "gloss", "#ffc21a", 18)
            w.ball((0, 0, .15), .05, "gloss", RED, 10, 6)
            p.put(w, [(x, s * .84, .345)], R=np.array([[1., 0, 0], [0, 0, float(s)], [0, float(-s), 0]]))
            p.cyl((x, s * .4, .345), (x, s * .8, .345), .05, "steel", IRON2, 8)
        p.cyl((1.43, s * .48, .72), (1.52, s * .48, .72), .125, "gloss", "#ffffff", 20)
        p.cyl((1.51, s * .48, .72), (1.535, s * .48, .72), .10, "glow", "#fff0c0", 20)
        p.cyl((-1.70, s * .52, .72), (-1.745, s * .52, .72), .08, "glow", "#ff4a3a", 16)
    p.pipe(wave([(1.47, -.26, .56), (1.505, 0, .46), (1.47, .26, .56)], 14), .026, "gloss", "#7a1f3a", 8)
    p.cyl((.52, -.42, .78), (.36, -.42, .92), .022, "steel", IRON2, 8)
    b = np.arange(20) / 20 * 2 * PI
    ax = unit(np.array([-.75, 0, .66]))
    u = np.array([0, 1., 0])
    v = np.cross(ax, u)
    p.pipe(np.array([.36, -.42, .92]) + (np.cos(b)[:, None] * u + np.sin(b)[:, None] * v) * .17, .022, "rubber", "#23272b", 8, loop=True)


# ---------------------------------------------------------------- beside the line
def pencil(p, at, h, r, tone, dark, light, tip):
    """An upright pencil with its point in the air."""
    x, y, z = at
    a = np.arange(6) / 6 * 2 * PI
    o = np.stack([np.cos(a) * r, np.sin(a) * r], 1)
    p.sweep([(x, y, z), (x, y, z + h * .10)], o * 1.04, "steel", "#dfe4e8", hard=20)
    p.sweep([(x, y, z + h * .10), (x, y, z + h * .82)], o, "gloss", cells(2, [tone, dark, tone, light, tone, light]), hard=20)
    p.lathe([(r * .93, h * .82), (r * .36, h * .945)], "gloss", "#f2cf9a", 24, (x, y, z), hard=80)
    p.lathe([(r * .36, h * .945), (1e-4, h)], "glowpaint", rgb(tip, .8), 24, (x, y, z), hard=80)


def beside():
    # The gate he leaves through: two pencils, a bow with bulbs, a big star. On the rails, 2.25 to either side.
    p = parts["Gate"]
    for s, c in ((-1, ("#ee3b34", "#b81f22", "#ff6a55", "#ff4a2e")), (1, ("#2a86f0", "#1a56b8", "#5fb0ff", "#7fe9ff"))):
        pencil(p, (0, s * 2.25, -.2), 5.4, .24, *c)
    a = np.linspace(PI, 0, 41)
    bow = np.stack([np.zeros(41), np.cos(a) * 2.05, 3.35 + np.sin(a) * 1.15], 1)
    for k in range(40):
        q = bow[k:k + 2]
        p.sweep(q, rrect(-.16, .16, -.24, .24, .03, 1), "gloss", ("#ffc21a", "#ffffff")[(k // 4) % 2], up=(0, 0, 1), caps=k in (0, 39), hard=30)
    for off in (-.17, .17):
        m = np.stack([np.full(21, off), np.cos(a[::2]) * 2.05, 3.35 + np.sin(a[::2]) * 1.15], 1)
        bulbs(p, m, .055, ("#fff0c0", "#ff9ad0", "#7fe9ff"))
    star(p, (0, 0, 5.05), (0, 1, 0), (0, 0, 1), .62, "glow", "#ffd92e", .22)
    for off in (-.02, .02):
        star(p, (off * 7, 0, 5.05), (0, 1, 0), (0, 0, 1), .44, "gloss", "#fff6cf", .05)
    # Balloons that carry a mast or a cable; the string hangs from (0,0,0).
    p = parts["Balloons"]
    rng = np.random.default_rng(3)
    spots = [(0, 0, 3.3), (.72, .1, 2.7), (-.70, .18, 2.75), (.12, .74, 2.8), (-.05, -.76, 2.65), (.52, -.52, 3.35), (-.5, .55, 3.45), (-.50, -.50, 2.15), (.48, .56, 2.1)]
    for k, (x, y, z) in enumerate(spots):
        c = ("#ff4a4a", "#ffc21a", "#2f8dff", "#35c96a", "#ff6fb5", "#9a5be8", "#ff8a1c", "#7fe9ff", "#ffffff")[k]
        b = Part()
        t = np.linspace(-PI / 2, PI / 2, 15)
        rr = np.cos(t) * .42 * np.where(t < 0, 1 - .12 * np.sin(-t) ** 2, 1.)
        b.lathe(np.stack([np.maximum(1e-4, rr), np.sin(t) * np.where(t < 0, .54, .45)], 1), "gloss", c, 22, hard=80)
        b.lathe([(.06, -.60), (.02, -.53), (1e-4, -.53)], "gloss", c, 10, hard=80)
        lean = np.array([x, y, z]) * .16
        p.put(b, [(x, y, z)], R=along((0, 0, 0), np.array([lean[0], lean[1], 1.])))
        p.pipe(wave([(0, 0, 0), (x * .45, y * .45, z * .5), (x, y, z - .56)], 10), .008, "gloss", "#f4f6f7", 5)
        p.ball((x + .16, y - .14, z + .22), .05, "gloss", "#ffffff", 8, 6)
    # A lamp beside the road, 5 m; its arm reaches over it along +y.
    p = parts["Lamp"]
    p.lathe([(.22, 0), (.22, .12), (.13, .22), (.10, .5), (.07, .8), (1e-4, .8)], "gloss", "#e8f0f4", 18, hard=30)
    p.pipe(wave([(0, 0, .7), (0, 0, 3.6), (0, .25, 4.75), (0, 1.1, 5.1), (0, 1.75, 4.95)], 30), .06, "gloss", "#ffffff", 12)
    p.lathe([(.04, .34), (.10, .26), (.34, .10), (.36, .04), (.33, .04), (1e-4, .12)], "gloss", "#ff5a36", 24, (0, 1.80, 4.62), hard=50)
    p.ball((0, 1.80, 4.66), .19, "glow", "#ffe9b0", 18, 10)
    # A pennant.
    p = parts["Flag"]
    p.cyl((0, 0, -.3), (0, 0, 3.1), .035, "gloss", "#ffffff", 10, .028)
    p.ball((0, 0, 3.13), .08, "gloss", GOLD, 12, 8)
    u, v = np.linspace(0, 1, 13), np.linspace(0, 1, 5)
    G = np.array([[(-.04 - 1.25 * a, .10 * math.sin(a * 7.) * a ** .6, 3.0 - .75 * (b * (1 - a) + .5 * a) - .10 * a * a) for b in v] for a in u])
    K = np.array([[rgb("#ff4a4a" if (i // 3) % 2 == 0 else "#ffc21a") for j in range(4)] for i in range(12)], np.float32)
    p.sheet(G, "fabric", K, two=True)
    # Where a rainbow touches the ground: a cloud on either side, and at its end a pot of gold.
    p = parts["Foot"]
    puffs(p, [(0, 0, .3, .95), (.9, .2, .25, .72), (-.9, -.1, .2, .78), (.35, -.7, .15, .62), (-.35, .75, .2, .66), (1.45, -.15, .1, .5), (-1.5, .25, .1, .52), (.1, .1, .95, .6)])
    p = parts["Gold"]
    p.lathe([(.34, 0), (.62, .16), (.74, .46), (.68, .76), (.60, .88), (.70, .94), (.70, 1.02), (.58, 1.02), (.54, .9), (1e-4, .88)], "gloss", "#23292f", 32, hard=35)
    rng = np.random.default_rng(8)
    for k in range(70):
        a, r = rng.uniform(0, 2 * PI), .54 * math.sqrt(rng.uniform(0, 1))
        g = Part()
        g.cyl((0, 0, -.018), (0, 0, .018), .11, "steel", "#ffc63a", 14)
        p.put(g, [(math.cos(a) * r, math.sin(a) * r, .94 + (.54 - r) * .55 + rng.uniform(0, .08))], R=rotx(rng.uniform(-.7, .7)) @ roty(rng.uniform(-.7, .7)))
    bulbs(p, [(math.cos(a) * .3, math.sin(a) * .3, 1.25) for a in np.arange(3) * 2.1], .05, ("#fff3b8",))
    for a in (0, 2.1, 4.2):
        p.cyl((math.cos(a) * .42, math.sin(a) * .42, .1), (math.cos(a) * .5, math.sin(a) * .5, -.12), .07, "gloss", "#23292f", 8)
    # Pillars: one metre high, one metre round, stretched by the game. Of tree trunks for the mine, of stone for a road.
    p = parts["Trunk"]
    a = np.arange(14) / 14 * 2 * PI
    p.sweep([(0, 0, 0), (0, 0, 1.)], np.stack([np.cos(a) * (1 + .06 * np.sin(a * 5)), np.sin(a) * (1 + .06 * np.sin(a * 5))], 1), "bark", "#8f6238", hard=80)
    p = parts["Column"]
    a = np.arange(8) / 8 * 2 * PI + PI / 8
    p.sweep([(0, 0, 0), (0, 0, 1.)], np.stack([np.cos(a), np.sin(a)], 1) * 1.05, "concrete", "#d3d1c8", hard=20)


pencils()
mine()
duck()
cloud()
bee()
chair("Chair", RED, "#ffd23a")
chair("ChairB", "#2f8dff", "#ffffff")
gum()
beside()
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = HERE.parents[1]
for ob in list(bpy.data.objects):          # Blender's own cube, lamp and camera
    bpy.data.objects.remove(ob)
obs = export("Pen", parts, origins, fbx="fbx" in argv)
if "shots" in argv:
    stage()
    look.gpu()
    row = dict(Head=(0, 0), CarA=(-2.75, 0), CarB=(-5.5, 0), Tail=(-8.25, 0), MineHead=(0, 4), MineCar=(-2.5, 4), MineTail=(-5, 4), Duck=(0, 7.4), Flamingo=(-3.4, 7.4), Cloud=(0, 11), Bee=(-4.5, 11), Chair=(-7, 14), ChairB=(-7, 17), Gum=(-9, 9),
               Gate=(-14, 9), Balloons=(-3, -7), Lamp=(-7, -7), Flag=(-10, -7), Foot=(-14, -5), Gold=(-13, 0))
    for k, ob in obs.items():
        if k in row:
            place(ob, *row[k], {"Bee": .75, "Chair": .75, "ChairB": .75, "Balloons": 1.}.get(k, 0.))
        else:
            ob.location = (0, 0, -50)
    want = [a[1:] for a in argv if a[0] == "="]
    for name, at, to, lens in (("stoel", (-3.4, 12.2, 2.6), (-7, 15.2, 1.9), 40), ("trein", (7, -4.5, 2.6), (-2.6, 0, .5), 40), ("kop", (5.4, -1.6, 1.5), (1.4, 0, .6), 45), ("mijn", (5, 6.6, 2.2), (-2, 4, .6), 40), ("eend", (3.6, 8.9, 1.5), (-1.2, 7.4, .5), 40), ("wolkbij", (4.5, 13, 2.8), (-2.2, 11, 1.2), 34), ("gum", (-5.6, 11.6, 1.9), (-9, 9, .5), 42), ("poort", (-4.5, 6.4, 2.6), (-14, 9, 2.3), 34), ("staart", (-13, -3.4, 2.2), (-6.5, 0, .5), 40), ("naast", (2, -13, 3.), (-8, -6, 2.), 30)):
        if want and name not in want:
            continue
        shoot(OUT / "obj" / "art" / (name + ".png"), at, to, lens, (800, 450), 10)
