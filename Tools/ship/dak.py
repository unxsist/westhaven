"""The roof of the terminal, which every deck of the ship looks down on: a painted lagoon with a beach, five jellyfish that throw him up, a sea dragon
whose tongue is the slide back to the quay, and the lantern jellyfish over the glass lift that brings him there. Where everything is stands in layout.py
(dak()). The lagoon is cut out of one sheet that lies on the wave of the roof: nothing lies on top of anything."""
import math
import numpy as np
import layout as L
import mural
import zee
from mural import curve as line2, ribbon, disc, INK, FOAM
from kit import *
import atlas
from props import palm, parasol, lounger, towel, tone
from slides import dense

TAU = 2 * math.pi
X0, X1, Y0, Y1 = L.ROOF
top = L.terminal_top
TEAL, LIGHT, BELLY, FIN, FINTIP, TONGUE, DEEPT = "#14b39c", "#55d8bd", "#ffe08a", "#ff8a2b", "#ffd24a", "#ff5f90", "#e03a70"
BELLS = [("#ff6fae", "#ffd0e4", "#e8468f"), ("#ff9a3c", "#ffe2b0", "#ee7414"), ("#8fd64a", "#eaffc4", "#5cae24"), ("#3fb6f2", "#cdf1ff", "#1c86d4"), ("#a678f0", "#e6d8ff", "#7a4fd0")]
RAIN = zee.RAIN


# ------------------------------------------------------------------ the lagoon, back to front
def lagoon(d):
    """The outline of the water, d metres inside its edge."""
    ya, yb = -30.5 + d, 64.5 - d
    y = np.linspace(ya, yb, 90)
    u = (y - ya) / (yb - ya)
    round_ = np.clip(1 - np.abs(2 * u - 1) ** 7, 0, 1) ** .5
    west = 14.0 - d + .55 * np.sin(y * .33 + .4) + .35 * np.sin(y * .81)
    east = 13.9 - d + .60 * np.sin(y * .29 + 2.0) + .30 * np.sin(y * .73 + 1.)
    m = 62.0
    return np.concatenate([np.stack([m - west * round_, y], 1), np.stack([m + east * round_, y], 1)[::-1][1:-1]])


def to_ship(shapes, x, y, size=1., turn=0., flip=False):
    """An animal as whoever looks from the ship sees it upright: right in the picture is +y, up is +x."""
    return [(p[:, ::-1], c, w) for p, c, w in mural.place(shapes, y, x, size, turn, flip)]


def trail():
    """Little fishes that swim from the lift past the jellyfish to the back of the dragon."""
    return [(48.6, -5.8), (50.6, -5.6), (58.0, 12.6), (59.6, 15.4), (60.5, 18.4), (60.3, 21.4), (58.6, 24.2), (56.0, 26.4), (53.6, 27.0)]


def inside(ring, x, y):
    a, b = ring, np.roll(ring, -1, 0)
    c = (a[:, 1] > y) != (b[:, 1] > y)
    with np.errstate(divide="ignore", invalid="ignore"):
        return bool((c & (x < (b[:, 0] - a[:, 0]) * (y - a[:, 1]) / (b[:, 1] - a[:, 1]) + a[:, 0])).sum() % 2)


def shapes():
    out = [(rect(X0 + .3, X1 - .3, Y0 + .3, Y1 - .3), "#f7e2ae", None)]
    for d, c in ((-.55, "#efd193"), (0., "#fdfaf0"), (.38, "#a9ecec"), (1.5, "#5fd6e0"), (3.4, "#35b9d9"), (6.2, "#2597cd")):
        out.append((lagoon(d), c, None))
    rng = np.random.default_rng(11)

    def add(some):
        n = len(out)
        for p, c, w in some:
            out.append((p, c, None if w is None else w + n))
    # light that dances on the water
    legs = [(hx + s * r * math.cos(a), hy + s * r * math.sin(a), th) for hx, hy, r, th, a in L.DRAAK_HUMPS for s in (-1, 1)] + [(*L.DRAAK_TAIL, .62)]
    busy = [(x, y, 4.6) for x, y in L.KWALLEN] + [(x, y, 2.2) for x, y, _ in legs] + [(62.6, 53.0, 8.4), (68.0, -22.0, 6.4), (50.0, 27.0, 5.0), (68.5, 13.5, 5.4)] + [(x, y, 1.8) for x, y in trail() + L.BUBBLES]
    k, shore = 0, lagoon(2.6)
    for _ in range(900):
        x, y = rng.uniform(50.5, 74.5), rng.uniform(-27.5, 61.5)
        if k >= 74 or not inside(shore, x, y) or any(math.hypot(x - a, y - b) < r for a, b, r in busy):
            continue
        busy.append((x, y, 2.3))
        w, t = rng.uniform(.8, 1.7), np.linspace(-1, 1, 15)
        rise = .26 * np.abs(np.sin(t * PI)) ** .8
        add([(np.concatenate([np.stack([x + rise, y + t * w], 1), np.stack([x + rise + .13 * (1 - t ** 2) + .012, y + t * w], 1)[::-1]]), ("#8fe3ef", "#d9f8fb")[k % 2], None)])
        k += 1
    sea = len(out)
    # rings where the dragon comes out of the water
    for x, y, th in legs:
        for r, c in ((th + 1.05, "#d9f8fb"), (th + .78, "#35b9d9"), (th + .42, "#ffffff")):
            add([(disc(x, y, r, n=30), c, None)])
    # the arms of the jellyfish that lie in the water, all colours
    for i, (x, y) in enumerate(L.KWALLEN):
        col, light, deep = BELLS[i]
        for j in range(12):
            a = j * TAU / 12 + .13
            r = np.linspace(1.3, 3.5 + .5 * (j % 3), 26)
            b = a + .20 * np.sin(r * 2.6 + j) * (r - 1.2) / 2.2
            add([(ribbon(np.stack([x + r * np.cos(b), y + r * np.sin(b)], 1), .34 if j % 2 else .24, .07), (col, light, deep)[j % 3], None)])
    # who swims here
    add(to_ship(mural.turtle(), 62.6, 53.0, 1.42, -.10))
    for x, y, s, a in ((69.6, 44.6, .36, .35), (55.2, 44.2, .34, -.25), (69.8, 60.2, .32, .1)):
        add(to_ship(mural.turtle("#4fb878", "#d6ee8a", "#2f8a55"), x, y, s, a))
    add(to_ship(mural.dolphin(), 69.4, -20.4, .74, .26))
    add(to_ship(mural.dolphin("#3a6fc0", "#6fa4e8"), 65.6, -23.6, .62, .10))
    add(to_ship(mural.octopus() if hasattr(mural, "octopus") else mural.puffer(), 68.6, 13.8, .62))
    add(to_ship(mural.puffer(), 51.6, 40.4, .46, 0, True))
    for i, (x, y, s, f) in enumerate(((66.8, 5.6, .42, 0), (68.6, 24.6, .46, 1), (52.6, 34.4, .38, 0), (72.0, 31.6, .40, 1), (65.0, -4.6, .36, 1), (69.8, -6.6, .44, 0), (51.8, -12.4, .36, 0), (53.4, 57.8, .44, 1), (60.0, -26.0, .34, 0), (52.0, 16.6, .40, 0))):
        add(to_ship(mural.fish(*zee.KINDS[i % 5]), x, y, s, .12 * (-1) ** i, bool(f)))
    row = trail()
    for i, (x, y) in enumerate(row):
        x2, y2 = row[i + 1] if i + 1 < len(row) else (50., 27.)
        add(zee.turned(zee.little(*zee.KINDS[(i + 2) % 5]), x, y, math.atan2(y2 - y, x2 - x)))
    # the beach: starfish and shells, towels are models
    for x, y, s, c in ((52.4, -34.6, .62, 0), (72.6, -42.4, .55, 1), (59.0, -34.4, .42, 2), (75.0, -35.0, .5, 0), (48.4, 69.6, .5, 1), (60.0, 69.4, .62, 0), (72.4, 68.8, .46, 2), (48.0, -22.0, .34, 1), (48.0, 57.0, .34, 2)):
        add(to_ship(mural.star(*(("#ff7a4d", "#ffc39c"), ("#ee4f9c", "#ffc4de"), ("#ffb021", "#ffe9a8"))[c]), x, y, s * 1.35, .4 * c))
    # a red carpet for whoever goes to the dragon: her footprints
    return out, sea


def paint(parts):
    from hull import cut_out
    some, sea = shapes()
    faces = [p if area(p) > 0 else p[::-1] for p, _, _ in some]
    e = some[0][0]
    grid = [(x, y) for x in np.arange(X0 + 2, X1 - 1, 2.6) for y in np.arange(Y0 + .3, Y1, 2.36)] + [(x, y) for x in (X0 + .3, X1 - .3) for y in np.arange(Y0 + 2, Y1 - 1, 2.0)]
    V, T, on = cut_out(faces, grid, [c for _, c, _ in some], [w for _, _, w in some])
    P = np.column_stack([V, [top(y) + .012 for y in V[:, 1]]])
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])[:, 2]
    T = np.where((n < 0)[:, None], T[:, ::-1], T)
    good = np.abs(n) > 1e-7
    T, on = T[good], on[good]
    table = np.array([rgb(c) for _, c, _ in some])
    d = np.array([(top(y + .05) - top(y - .05)) / .1 for y in V[:, 1]])
    N = unit(np.column_stack([np.zeros(len(V)), -d, np.ones(len(V))]))
    t = parts["TerminalDak"]
    for mat, pick in (("mosaic", on < sea), ("paint", on >= sea)):
        t.add(mat, P, T[pick], N[T[pick]], P[T[pick]][:, :, :2] / 1.0, table[on[pick]])


# ------------------------------------------------------------------ the edge, the domes over the hall, the beach
def edge(parts):
    t = parts["TerminalDak"]
    lift, tongue = L.KWALLIFT[1], L.DRAAK[1]

    def crest(v):
        return L.RIM + .10 + .34 * (1 - np.abs(np.sin(PI * v / 2.95))) ** .75

    def run(ps, inward):
        """ps: points along the edge; inward: the direction to the roof."""
        ps = np.asarray(ps, float)
        far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ps, axis=0), axis=1))])
        z = np.array([top(y) for y in ps[:, 1]])
        h = z + crest(far)
        i = np.asarray(inward, float) * .35
        rows = [np.column_stack([ps, z - .75]), np.column_stack([ps, h - .10]), np.column_stack([ps + i * .5, h]), np.column_stack([ps + i, h - .10]), np.column_stack([ps + i, z])]
        cols = np.array([[rgb(c)] * (len(ps) - 1) for c in ("#2aa3dc", "#ffffff", "#ffffff", "#63d3e8")])
        a = np.asarray(rows)
        nn = np.cross(a[1, 1] - a[1, 0], a[0, 0] - a[1, 0])
        t.sheet(a, "gloss", cols, flip=bool(nn @ np.array([*(-np.asarray(inward)), 0]) < 0))
        for e in (0, -1):                                   # the ends, where it is open
            q = a[:, e]
            t.add("gloss", q, [(0, 1, 2), (0, 2, 3), (0, 3, 4)], None, None, rgb("#eafafd"))
            t.add("gloss", q, [(2, 1, 0), (3, 2, 0), (4, 3, 0)], None, None, rgb("#eafafd"))
        t.pipe(np.column_stack([ps - np.asarray(inward) * .03, h - .24]), .035, "glow", rgb("#7fe9ff"), 6)
    step = lambda a, b: np.linspace(a, b, max(3, int(abs(b - a) / .37)))
    for a, b in ((Y0, lift - 1.35), (lift + 1.35, tongue - 1.45), (tongue + 1.45, Y1)):
        run([(X0, y) for y in step(a, b)], (1, 0))
    run([(X1, y) for y in step(Y0, Y1)], (-1, 0))
    run([(x, Y0) for x in step(X0, X1)], (0, 1))
    run([(x, Y1) for x in step(X0, X1)], (0, -1))


def domes(parts):
    t, g = parts["TerminalDak"], parts["TerminalGlass"]
    a = np.linspace(0, PI / 2, 8)
    for x, y in L.BUBBLES:
        z = top(y)
        t.lathe([(1.16, -.12), (1.18, .10), (1.10, .17), (.98, .17), (.96, .05)], "gloss", "#ffffff", 32, (x, y, z), hard=50)
        t.plate(circle(x, y, .97, 32), (), z + .06, 0, "glow", rgb("#ffdf9e"))
        g.lathe(np.stack([np.maximum(1e-3, np.cos(a)) * .99, .14 + np.sin(a) * .60], 1), "domeglass", "#bfefff", 28, (x, y, z), hard=80)
        t.ball((x - .46, y + .30, z + .60), .085, "gloss", "#ffffff", 8, 5)


def beach(parts):
    t = parts["TerminalDak"]
    for i, (x, y) in enumerate(L.DAKPALMS):
        t.put(palm(4.4 + .5 * (i % 2), i, 14, True, 2.3), [(x, y, top(y) - .05)], i * 1.3)
        t.lathe([(.0, 0), (.95, .0), (.72, .16), (.36, .26), (.0, .27)][1:], "mosaic", "#f2d79a", 20, (x, y, top(y)), hard=60)
    for i, (x, y) in enumerate(L.DAKBEDDEN):
        t.put(lounger(), [(x, y, top(y))], PI)
        t.put(towel(("#2f8df0", "#ff5f90", "#ffc928", "#4fbf4f")[i % 4]), [(x, y, top(y))], PI)
    for i, (x, y) in enumerate(L.DAKSCHERM):
        t.put(parasol(*(("#ff5f5f", "#fff6e6"), ("#ffc928", "#ffffff"))[i % 2]), [(x, y, top(y))], .2)
    # the sand castle, with a flag
    x, y = L.KASTEEL
    z, s = top(y), "#eac888"
    t.lathe([(1.05, -.05), (.98, .16), (.88, .26), (.0, .27)], "mosaic", s, 24, (x, y, z), hard=40)
    for a in range(4):
        cx, cy = x + .62 * math.cos(a * PI / 2 + PI / 4), y + .62 * math.sin(a * PI / 2 + PI / 4)
        t.lathe([(.24, .2), (.20, .58), (.25, .60), (.25, .68), (.0, .69)], "mosaic", s, 14, (cx, cy, z), hard=40)
        t.lathe([(.22, .68), (.0, .98)], "gloss", ("#ff5f90", "#2f8df0", "#ffc928", "#4fbf4f")[a], 12, (cx, cy, z), hard=40)
    t.lathe([(.36, .2), (.30, .92), (.37, .95), (.37, 1.05), (.0, 1.06)], "mosaic", s, 16, (x, y, z), hard=40)
    t.cyl((x, y, z + 1.0), (x, y, z + 1.75), .018, "paint", WHITE, 6)
    t.add("fabric", [(x, y, z + 1.74), (x, y, z + 1.44), (x, y + .42, z + 1.59)], [(0, 1, 2), (2, 1, 0)], None, None, rgb("#e2262c"))
    # a beach ball
    bx, by = 66.2, -34.0
    for k in range(6):
        t.lathe([(max(1e-3, .30 * math.cos(v)), .30 + .30 * math.sin(v)) for v in np.linspace(-PI / 2, PI / 2, 9)], "gloss", RAIN[k] if k % 2 else "#ffffff", 4, (bx, by, top(by)), hard=80, turn=(k * PI / 3, (k + 1) * PI / 3))


# ------------------------------------------------------------------ the sea dragon
def face(t, at, r, look, ink=INK, lid=None):
    """An eye that looks along `look`: white, a big pupil with two lights in it, half a lid."""
    at, d = np.asarray(at, float), unit(np.asarray(look, float))
    t.ball(at, r, "gloss", "#ffffff", 22, 14)
    side = unit(np.cross([0, 0, 1.], d))
    up = np.cross(d, side)
    R = np.stack([side, up, d], 1)
    a = np.linspace(0, .66, 7)                              # a cap on the ball, a little proud of it
    cap = Part().lathe([(math.sin(v) * r * 1.012, math.cos(v) * r * 1.012) for v in a[::-1]], "gloss", ink, 22, hard=80)
    t.put(cap, [at], R=R)
    for du, dv, q in ((.20, .24, .26), (-.16, -.20, .13)):
        p = at + (d * .93 + side * du + up * dv) * r
        t.ball(p, r * q * .62, "gloss", "#ffffff", 10, 7)
    if lid:
        b = np.linspace(-.35, PI / 2, 8)
        half = Part().lathe([(max(1e-3, math.cos(v)) * r * 1.07, math.sin(v) * r * 1.07) for v in b], "gloss", lid, 22, hard=80, turn=(PI * .02, PI * .98))
        tilt = np.stack([side, -d, np.cross(side, -d)], 1)
        t.put(half, [at], R=tilt @ rotx(.12))


def dragon(parts):
    t = parts["TerminalDraak"]
    cx, cy = L.DRAAK
    z0 = top(cy) - .10
    # ---- the head is an arch: a ring of skin from inside to outside, bent over the way through
    prof = []                                               # (forward, how far from the inside 0 to the outside 1)
    prof += [(f, 0.) for f in np.linspace(-1.3, 1.9, 7)]                          # the roof of her mouth, from the back to the lips
    prof += [(1.95 + .62 * math.sin(v), .5 - .5 * math.cos(v)) for v in np.linspace(.25, PI - .25, 8)]                  # her lips
    prof += [(f, 1.) for f in np.linspace(1.9, -1.3, 10)]                         # over her snout and forehead to the back
    prof += [(-1.3 - .25 * math.sin(v), .5 + .5 * math.cos(v)) for v in np.linspace(.35, PI - .35, 5)]
    prof.append(prof[0])
    th = np.linspace(-.02, PI + .02, 41)

    def skin(f, k):
        u = np.clip((f + 1.3) / 3.2, 0, 1)
        wo = 2.62 + .28 * math.sin(u * PI) + .16 * u
        ho = 4.55 + .55 * math.sin(np.clip(u * 1.25, 0, 1) * PI) - .42 * u
        wi, hi = 1.60, 3.50 - .10 * u
        w, h = wi + (wo - wi) * k, hi + (ho - hi) * k
        c, s = np.cos(th), np.sin(th)
        q = 2 / 2.45                                        # rounder than a box, squarer than an egg
        return np.stack([np.full(len(th), cx - f), cy + w * np.sign(c) * np.abs(c) ** q, z0 + h * np.sign(s) * np.abs(s) ** q], 1)
    P = np.array([skin(f, k) for f, k in prof])
    cols = np.zeros((len(prof) - 1, len(th) - 1, 4), F)
    for i in range(len(prof) - 1):
        k = (prof[i][1] + prof[i + 1][1]) / 2
        for j in range(len(th) - 1):
            low = min(j, len(th) - 2 - j)
            c = "#c92f63" if k < .12 else ("#ffb3a0" if k < .62 and prof[i][0] > 1.8 else (BELLY if low < 5 else TEAL))
            cols[i, j] = rgb(c)
    probe = np.cross(P[14 + 3, 20] - P[14 + 2, 20], P[14 + 2, 21] - P[14 + 2, 20])
    t.sheet(P, "gloss", cols, flip=bool(probe[2] < 0))
    # spots on her forehead and cheeks
    for f, a, r in ((-.6, 1.05, .34), (-.2, 1.32, .24), (-.75, 1.57, .30), (-.2, 1.84, .26), (-.6, 2.12, .32), (.1, .62, .30), (.1, PI - .62, .30), (-.7, .52, .24), (-.7, PI - .52, .24)):
        q = skin(f, 1.0)
        i = int(np.argmin(abs(th - a)))
        n = unit(q[i] - np.array([cx - f, cy, z0 + 1.6]))
        t.lathe([(r, -.02), (r * .85, .05), (.0, .07)], "gloss", LIGHT, 16, hard=80) if False else t.put(Part().lathe([(r, -.06), (r * .84, .045), (1e-3, .065)], "gloss", LIGHT, 16, hard=80), [q[i]], R=along((0, 0, 0), n))
    # nostrils, with a light in them; teeth like pegs; cheeks that blush
    for s in (-1, 1):
        q = np.array([cx - 2.05, cy + s * .78, z0 + 4.28])
        t.lathe([(.46, -.30), (.42, .02), (.30, .14), (.20, .10)], "gloss", LIGHT, 18, q, hard=80)
        t.plate(circle(q[0], q[1], .22, 16), (), q[2] + .10, 0, "gloss", "#0b5f57")
        t.put(Part().lathe([(1e-3, -.50), (.10, -.47), (.19, -.28), (.21, .10)], "gloss", "#fffdf4", 14, hard=80), [(cx - 2.12, cy + s * .62, z0 + 3.36)])
        t.put(Part().lathe([(.42, -.04), (.36, .05), (1e-3, .09)], "gloss", "#ff9d9d", 18, hard=80), [(cx - 1.55, cy + s * 2.92, z0 + 2.35)], R=along((0, 0, 0), (-.35, s, .12)))
        # her eyes stand on her head and look at the ship and a little down
        t.lathe([(.96, -1.0), (1.16, -.55), (1.20, -.15), (1.10, .16), (.94, .34)], "gloss", TEAL, 28, (cx - .15, cy + s * 1.42, z0 + 5.0), hard=80)
        face(t, (cx - .25, cy + s * 1.42, z0 + 5.42), .98, (-1., s * .10, -.20), lid=TEAL)
        # little horns
        h = np.array([cx + .75, cy + s * 1.55, z0 + 4.6])
        t.sweep([h, h + [.25, s * .22, .7], h + [.62, s * .34, 1.25], h + [1.08, s * .34, 1.62]], [(.24 * math.cos(v), .24 * math.sin(v)) for v in np.arange(12) * TAU / 12], "gloss", rgb(FINTIP), hard=80, scale=[1, .8, .5, .12])
    # the frill behind her head: a fan with points, orange to yellow
    fan = np.linspace(.10, PI - .10, 57)
    base = skin(-1.25, 1.0)
    ang = lambda v, k: np.interp(v, th, base[:, k])
    rows = []
    for u in np.linspace(0, 1, 5):
        spread = 1.95 * u * (.60 + .40 * np.abs(np.cos(fan * 4.5 - PI * .25)) ** 1.6)
        b = np.stack([ang(fan, 0), ang(fan, 1), ang(fan, 2)], 1)
        n = unit(np.stack([np.zeros(57), b[:, 1] - cy, (b[:, 2] - z0 - 1.4)], 1))
        rows.append(b + n * spread[:, None] + np.array([1., 0, 0]) * (.10 + 1.0 * u ** 1.4))
    c = np.array([[mix(FIN, FINTIP, i / 3 if j % 2 else i / 4) for j in range(56)] for i in range(4)])
    t.sheet(rows, "gloss", c, two=True)
    # ---- the loops of her body
    ring = np.arange(18) * TAU / 18
    circle_ = np.stack([np.cos(ring), np.sin(ring)], 1)

    def body(path, radius, out_, side):
        """A round body along a path; `out_` where her back is. Her belly is yellow with stripes."""
        m = len(path)
        cc = np.zeros((m - 1, 18, 4), F)
        for i in range(m - 1):
            for j in range(18):
                d = math.sin((j + .5) * TAU / 18)
                cc[i, j] = rgb((BELLY if i % 4 < 2 else "#ffcf5e") if d < -.62 else (LIGHT if d > .9 and i % 3 == 0 else TEAL))
        t.sweep(path, circle_, "gloss", cc, hard=80, frames=(side, out_), scale=radius)
        for i in range(1, m - 3, 3):                        # the fins on her back
            a, b = path[i], path[i + 2]
            r = radius[i + 1]
            if a[2] < z0 - .3 and b[2] < z0 - .3:
                continue
            tip = (a + b) / 2 + out_[i + 1] * r * 1.85 + (b - a) * .35
            for s in (-1, 1):
                w = side[i + 1] * s * .07
                q = np.array([a + out_[i] * r * .93 + w, b + out_[i + 2] * r * .93 + w, tip])
                f = np.cross(q[1] - q[0], q[2] - q[0]) @ (side[i + 1] * s) > 0
                t.add("gloss", q if f else q[[1, 0, 2]], [(0, 1, 2)], None, None, rgb(FIN))
    for hx, hy, r, thick, a in L.DRAAK_HUMPS:
        v = np.linspace(-.42, PI + .42, 34)
        u = np.array([math.cos(a), math.sin(a), 0])
        path = np.stack([hx + r * np.cos(v) * u[0], hy + r * np.cos(v) * u[1], top(hy) + r * 1.18 * np.sin(v)], 1)
        tang = unit(np.gradient(path, axis=0))
        side = np.broadcast_to(np.cross(u, [0, 0, 1.]), path.shape)
        o = np.cross(tang, side)
        o = o * np.sign((o * (path - [hx, hy, top(hy)])).sum(1))[:, None]
        if np.cross(side[0], o[0]) @ tang[0] < 0:
            side = -side
        body(path, np.full(34, thick) * (1 - .10 * np.abs(np.cos(v))), o, side)
    # ---- her tail, a leaf at the end
    hx, hy = L.DRAAK_TAIL
    z = top(hy)
    path = np.array([(hx + .5 * math.sin(k * 2.6) * k, hy + .9 * k * k, z - .8 + 4.6 * k) for k in np.linspace(0, 1, 22)])
    tang = unit(np.gradient(path, axis=0))
    o = unit(np.cross(np.cross(tang, [0, -1., .2]), tang))
    side = np.cross(o, tang)
    if np.cross(side[0], o[0]) @ tang[0] < 0:
        side = -side
    body(path, np.linspace(.68, .16, 22), o, side)
    e, d = path[-1], tang[-1]
    for s in (-1, 1):
        leaf = line2([(0, 0, 1), (.7, .55), (1.7, .75), (2.1, .2, 1), (1.25, -.12), (.55, -.10)])
        R, U = np.array([0, s * 1., 0]), unit(d + np.array([0, s * .55, 0]))
        q = np.array([e - d * .15 + U * a_ + R * b_ for a_, b_ in leaf])
        m = len(q)
        c0 = q.mean(0)
        for w, flip in ((.05, False), (-.05, True)):
            W = np.vstack([q, c0 + np.array([1., 0, 0]) * w * 3])
            T = [(i, (i + 1) % m, m) for i in range(m)]
            n = np.cross(W[T[0][1]] - W[T[0][0]], W[m] - W[T[0][0]])[0]
            T = np.array(T)
            t.add("gloss", W, T if (n > 0) == (w > 0) else T[:, ::-1], None, None, rgb(FIN if s > 0 else "#ff9d3a"))
    tongue(parts)


def mix(a, b, k):
    return rgb(a) * (1 - k) + rgb(b) * k


def tongue(parts):
    """What he slides on: soft, pink, wider than he is, with a fold down the middle and a round tip."""
    t = parts["TerminalDraak"]
    ln = np.array(next(g for g in L.GLIDES if g["id"] == "draaktong")["line"])
    q, tt, R, U = dense(ln)
    m = len(q)
    half = [(0., -.015), (.10, .02), (.42, .035), (.74, .10), (.98, .27), (1.10, .47), (1.17, .52), (1.24, .47), (1.22, .28), (1.05, -.02), (.72, -.20), (.30, -.27)]
    prof = np.array(half + [(-x, y) for x, y in half[1:]][::-1])
    n = len(prof)
    far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    left = far[-1] - far
    scale = np.clip(np.sqrt(np.clip(1 - (1 - np.clip((left + .06) / 1.5, 0, 1)) ** 2, 0, 1)), .12, 1) * (1 + .10 * np.sin(far * .5))
    col = np.zeros((m - 1, n, 4), F)
    for i in range(m - 1):
        for j in range(n):
            x = abs((prof[j][0] + prof[(j + 1) % n][0]) / 2)
            up = (prof[j][1] + prof[(j + 1) % n][1]) / 2
            low = x < .9 and up < -.05
            col[i, j] = rgb(DEEPT if (x < .12 and not low) or low else ("#ff86ab" if .9 < x and up > .2 else (TONGUE if (i // 3) % 2 else "#ff6c99")), .25)
    ar = area(prof)
    t.sweep(q, prof if ar > 0 else prof[::-1], "gloss", col if ar > 0 else col[:, ::-1], hard=60, frames=(R, U), scale=scale)
    for s in (-1, 1):                                       # a thread of light along both edges
        p = q + R * (s * 1.245 * scale)[:, None] + U * (.40 * scale)[:, None]
        t.pipe(p[:-3], .026, "glow", rgb("#ffb0d0"), 5)
    # her under lip lies on the edge of the roof, and the floor of her mouth behind it
    x, y = L.DRAAK
    v = np.linspace(-1.35, 1.35, 21)
    lip = np.stack([x - 2.1 - 1.02 * np.cos(v), y + 1.95 * np.sin(v) / math.sin(1.35), np.full(21, top(y) + .06) + .16 * np.abs(np.sin(v))], 1)
    t.pipe(lip, .24, "gloss", rgb("#ffb3a0"), 12)
    t.plate(np.concatenate([lip[:, :2], [(x + 1.25, y + 1.60), (x + 1.25, y - 1.60)]]), (), top(y) + .026, 0, "gloss", rgb("#c92f63"))
    # the root of it, flat on the roof, from the back of her mouth
    x, y = L.DRAAK
    z = top(y) + .03
    o = line2([(x + 1.2, y - .75), (x + 1.75, y), (x + 1.2, y + .75), (x - .2, y + 1.18), (x - .9, y + 1.2, 1), (x - .9, y - 1.2, 1), (x - .2, y - 1.18)])
    t.plate(o, (), z + .012, 0, "gloss", rgb(TONGUE))
    # what carries it: coral
    for i, (px, py, pz) in enumerate(L.TONGPALEN):
        c = ("#ffffff", "#ffd24a")[i % 2]
        t.lathe([(0, 0), (.48, 0), (.46, .10), (.24, .34), (.17, .9), (.16, pz - L.ZQ - .5), (.34, pz - L.ZQ - .02)], "gloss", "#ffffff", 18, (px, py, L.ZQ), hard=60)
        for zz in np.arange(L.ZQ + 1.2, pz - .7, 1.5):
            t.lathe([(.172, 0), (.172, .16)], "glowpaint", rgb(TONGUE, .8), 14, (px, py, zz))


# ------------------------------------------------------------------ the jellyfish
def bell(t, r, h, col, light, deep, eyes, look=PI, n=48, spots=True):
    """A round body with a scalloped hem, h high, its foot at 0; it looks along `look`."""
    a = np.arange(n + 1) * TAU / n
    rows, cols = [], []
    for u, (rr, zz) in enumerate(((.93, -.42), (1.02, -.16), (1.045, .06), (1.0, .28), (.90, .54), (.70, .80), (.40, .96), (.002, 1.0))):
        hem = 1. if u else 1 - .05 * np.cos(a * 12)
        dz = -.16 * np.abs(np.sin(a * 6)) * h if u == 0 else 0.
        rows.append(np.stack([r * rr * hem * np.cos(a), r * rr * hem * np.sin(a), np.full(n + 1, zz * h) + dz], 1))
        cols.append([rgb(deep if u == 0 else (light if u == 1 else col), .55 if u < 2 else .25)] * n)
    t.sheet(rows, "gloss", np.array(cols[:-1]), flip=True)
    t.sheet([q * [.985, .985, 1] for q in rows[:4]], "gloss", np.array(cols[:3]))          # the inside of the hem
    if spots:                                               # the clover in its crown
        z = h * 1.0
        for k in range(4):
            b = k * PI / 2 + PI / 4
            p = Part().lathe([(r * .20, -.10 * h), (r * .17, .035 * h), (1e-3, .06 * h)], "gloss", rgb(light, .5), 16, hard=80)
            rr, zz = r * .36, h * .955
            t.put(p, [(rr * math.cos(b), rr * math.sin(b), zz - .01)])
        for k in range(8):
            b = k * TAU / 8
            if abs((b - look + PI) % TAU - PI) < .75:
                continue
            p = Part().lathe([(r * .085, -.12 * h), (r * .07, .02 * h), (1e-3, .05 * h)], "gloss", rgb(light, .5), 12, hard=80)
            t.put(p, [(r * .82 * math.cos(b), r * .82 * math.sin(b), h * .66)], R=along((0, 0, 0), (math.cos(b) * .5, math.sin(b) * .5, .8)))
    d = np.array([math.cos(look), math.sin(look), 0])
    s = np.array([-d[1], d[0], 0])
    for k in (-1, 1):
        face(t, d * r * .90 + s * k * r * .30 + [0, 0, h * .40], eyes, d + [0, 0, .10])
    c = [d * r * (1.035 + .012 * math.cos(v)) + s * r * .15 * math.sin(v) + [0, 0, h * (.16 - .15 * math.cos(v))] for v in np.linspace(-1.2, 1.2, 9)]
    t.pipe(c, max(.018, r * .018), "gloss", INK, 6)


def jellies(parts):
    for i, (c, l, d) in enumerate(BELLS):
        t = parts["TerminalKwal%d" % i]
        bell(t, L.KWAL_R, L.KWAL_UP, c, l, d, .20)
        t.lathe([(L.KWAL_R * 1.052, .0), (L.KWAL_R * 1.052, .035)], "glow", rgb(l), 40, hard=80)
        for k in range(16):                                 # frills under the hem
            a = k * TAU / 16
            p = np.array([(L.KWAL_R * r * math.cos(a + .06 * w), L.KWAL_R * r * math.sin(a + .06 * w), z) for r, z, w in ((.92, -.10, 0), (1.06, -.24, 1), (1.18, -.34, -1), (1.34, -.40, 1))])
            t.pipe(curve3(p, 8), .055, "gloss", rgb(l if k % 2 else d, .4), 6)


def curve3(p, n):
    from props import curve
    return curve([tuple(q) for q in p], n)


def lantern(parts):
    """The shaft of the lift with the big jellyfish on top; by night it is the lamp of the quay."""
    t, g = parts["TerminalLantaarn"], parts["TerminalGlass"]
    x, y = L.KWALLIFT
    z0, z1 = L.ZQ, top(y)
    h = z1 + 3.35
    for sx in (-1.28, 1.28):
        for sy in (-1.34, 1.34):
            if sx > 0 and False:
                continue
            t.cyl((x + sx, y + sy, z0), (x + sx, y + sy, h + .2), .085, "gloss", "#ffffff", 14)
            t.lathe([(0, 0), (.24, 0), (.24, .06), (.12, .22)], "gloss", "#a678f0", 16, (x + sx, y + sy, z0))
            for zz in np.arange(z0 + 1.6, h, 1.6):
                t.lathe([(.09, 0), (.09, .12)], "glowpaint", rgb("#c9a6ff", .9), 12, (x + sx, y + sy, zz))
    for zz in np.arange(z0 + 3.35, z1 - 1, 3.3):            # hoops of the shaft
        t.pipe([(x - 1.28, y - 1.34, zz), (x + 1.28, y - 1.34, zz), (x + 1.28, y + 1.34, zz), (x - 1.28, y + 1.34, zz)], .05, "gloss", rgb("#ffffff"), 8, loop=True)
    # glass where he stands: below at both sides, above at both sides and towards the ship
    for zz in (z0, z1):
        for s in (-1, 1):
            g.sheet([[(x - 1.28, y + s * 1.34, zz + .1), (x + 1.28, y + s * 1.34, zz + .1)], [(x - 1.28, y + s * 1.34, zz + 3.0), (x + 1.28, y + s * 1.34, zz + 3.0)]], "glass", "#dcf2fa", two=True)
            t.pipe([(x - 1.28, y + s * 1.34, zz + 1.0), (x + 1.28, y + s * 1.34, zz + 1.0)], .03, "steel", WHITE, 8)
    g.sheet([[(x - 1.33, y - 1.34, z1 + .1), (x - 1.33, y + 1.34, z1 + .1)], [(x - 1.33, y - 1.34, z1 + 3.0), (x - 1.33, y + 1.34, z1 + 3.0)]], "glass", "#dcf2fa", two=True)
    t.pipe([(x - 1.33, y - 1.34, z1 + 1.0), (x - 1.33, y + 1.34, z1 + 1.0)], .03, "steel", WHITE, 8)
    # a step between the car and the roof, and a mat before it on the quay
    t.box(X0 - .32, X0 + .36, y - 1.28, y + 1.28, z1 - .16, z1 + .012, "gloss", "#ffffff", .03)
    t.plate(rrect(x - 3.6, x - 1.4, y - 1.2, y + 1.2, .3, 5), (), z0 + .012, 0, "rubber", "#7a4fd0")
    t.plate([(x - 3.1, y - .42), (x - 2.5, y - .42), (x - 2.5, y - .85), (x - 1.7, y), (x - 2.5, y + .85), (x - 2.5, y + .42), (x - 3.1, y + .42)], (), z0 + .016, 0, "paint", "#ffffff")
    t.box(x - 1.42, x - 1.30, y - .75, y + .75, z0 + 3.10, z0 + 4.55, "gloss", "#7a4fd0", .06)
    atlas.panel(t, "p_lift", (x - 1.43, y, z0 + 3.82), (0, 1, 0), h=1.2)
    # the jellyfish itself
    b = Part()
    bell(b, 2.55, 2.05, "#a86cf0", "#ffc4ec", "#ff6fae", .46)
    b.lathe([(2.70, .10), (2.70, .24)], "glow", rgb("#ffd0f4"), 48, hard=80)
    b.plate(circle(0, 0, 2.60, 40), (), -.10, 0, "glow", rgb("#ffb8ea"), down=True)
    t.put(b, [(x, y, h + .55)])
    for k in range(11):                                     # its arms, round the shaft on the side of the ship
        a = PI * .36 + k * (PI * 1.28) / 10
        long = 4.2 + 2.6 * ((k * 7) % 5) / 4
        s = np.linspace(0, 1, 26)
        r = 2.05 + .22 * np.sin(s * 7 + k) * s
        p = np.stack([x + r * np.cos(a + .10 * np.sin(s * 9 + k * 2) * s), y + r * np.sin(a + .10 * np.sin(s * 9 + k * 2) * s), h + .45 - s * long], 1)
        t.sweep(p, [(.10 * math.cos(v), .10 * math.sin(v)) for v in np.arange(8) * TAU / 8], "gloss", rgb(("#ff8ac8", "#c9a6ff", "#ffffff")[k % 3], .7), hard=80, scale=np.linspace(1, .25, 26))


def car(parts):
    """The car of that lift: a bubble, open to the quay and to the roof."""
    t = parts["LiftKwal"]
    r, h = 1.17, 2.9
    t.plate(circle(0, 0, r, 40), (), .0, .15, "gloss", "#ffffff")
    t.plate(circle(0, 0, r * .86, 40), (), .006, 0, "rubber", "#a678f0")
    for k in range(5):
        b = k * TAU / 5
        t.plate(circle(.48 * math.cos(b), .48 * math.sin(b), .19, 18), (), .010, 0, "paint", BELLS[k][0])
    t.lathe([(r + .01, -.12), (r + .01, -.05)], "lamp", rgb("#ffc4ec"), 40, hard=80)
    t.lathe([(r, h), (r + .05, h + .10), (r * .7, h + .24), (1e-3, h + .30)], "gloss", "#ff8ac8", 40, hard=50)
    t.plate(circle(0, 0, r, 40), (), h, 0, "gloss", "#fff3fb", down=True)
    t.plate(circle(0, 0, .5, 28), (), h - .012, 0, "lamp", rgb("#ffe6c8"), down=True)
    for s in (-1, 1):
        a = np.linspace(-PI * .30, PI * .30, 13) + s * PI / 2
        t.sheet([[(r * .97 * math.cos(v), r * .97 * math.sin(v), zz) for v in a] for zz in (.04, h)], "glass", "#f3d6ff", two=True)
        for v in (a[0], a[-1]):
            t.cyl((r * .97 * math.cos(v), r * .97 * math.sin(v), 0), (r * .97 * math.cos(v), r * .97 * math.sin(v), h), .04, "gloss", "#ffffff", 10)
        t.pipe([(r * .90 * math.cos(v), r * .90 * math.sin(v), .95) for v in a], .026, "steel", WHITE, 8)


DONE = {"terminalroof", "dakrand", "liftvloer", "kwal", "draak", "luchtbel", "dakpalm", "tongpaal", "strandbed", "strandscherm", "zandkasteel"}


def make(parts, origins):
    paint(parts)
    edge(parts)
    domes(parts)
    beach(parts)
    dragon(parts)
    jellies(parts)
    lantern(parts)
    car(parts)


def preview(file, k=16):
    """The lagoon from above, as from the ship: the north at the left."""
    from PIL import Image, ImageDraw, ImageChops
    im = Image.new("RGB", (int((Y1 - Y0 + 2) * k), int((X1 - X0 + 2) * k)), "#8a8a8a")
    X = lambda p: [((y - Y0 + 1) * k, (X1 + 1 - x) * k) for x, y in p]
    some, _ = shapes()
    for i, (p, c, w) in enumerate(some):
        m = Image.new("L", im.size, 0); ImageDraw.Draw(m).polygon(X(p), fill=255)
        while w is not None:
            m2 = Image.new("L", im.size, 0); ImageDraw.Draw(m2).polygon(X(some[w][0]), fill=255); m = ImageChops.multiply(m, m2); w = some[w][2]
        im.paste(c, (0, 0), m)
    d = ImageDraw.Draw(im)
    for a, b, c, e, lo, hi, tag in L.SLABS:
        if tag in DONE - {"terminalroof"}:
            d.rectangle([(c - Y0 + 1) * k, (X1 + 1 - b) * k, (e - Y0 + 1) * k, (X1 + 1 - a) * k], outline="#d02020", width=1)
    im.save(file)


if __name__ == "__main__":
    L.build()
    preview("tmp/dak.png")
