"""The yard of the farm: a henhouse on legs with a ladder and nests, a stall with pumpkins, eggs and cheese, a heap of loose hay with a fork in it,
and a hand pump over a stone trough. Front towards +y, feet at z 0."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *

RED, YELLOW, ORANGE, GREEN, WOODY, DARK_ = "#c8322b", "#f7c522", "#f0801e", "#3f8f4a", "#b8834c", "#7a5230"


def shade(c, f):
    q = np.array(rgb(c), float)
    q[:3] = np.clip(q[:3] * f, 0, 1)
    return q


def halmen(p, at, n, rng, spread, long=.28, up=.25, cols=("#e3c25e", "#d4ac45", "#f0d780", "#c1963a")):
    """Loose straw: thin stalks lying about."""
    at = np.asarray(at, float)
    for i in range(n):
        q = at + rng.normal(0, 1, 3) * spread
        q[2] = max(at[2] + .004, q[2])
        d = unit(np.array([rng.normal(), rng.normal(), rng.normal(0, up)]))
        p.cyl(q - d * long / 2, q + d * long / 2, rng.uniform(.004, .007), "wood", shade(cols[i % len(cols)], rng.uniform(.85, 1.12)), 4, caps=False)


def planken(p, x0, x1, y, z0, z1, col, rng, n=8, t=.03, holes=()):
    """A wall of upright boards in the plane y."""
    for i in range(n):
        a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n
        m = (a + b) / 2
        lo, hi = z0, z1(m) if callable(z1) else z1
        for hx0, hx1, hz0, hz1 in holes:
            if hx0 < m < hx1:
                p.box(a + .004, b - .004, y - t / 2, y + t / 2, lo, hz0, "wood", shade(col, rng.uniform(.88, 1.1)), .006)
                lo = hz1
        p.box(a + .004, b - .004, y - t / 2, y + t / 2, lo, hi, "wood", shade(col, rng.uniform(.88, 1.1)), .006)


def kippenhok():
    """2.6 m wide, 1.7 deep, floor at .7 m; a red house with white edges and a green roof, nests at the side, a ladder and a perch."""
    p, rng = Part(), np.random.default_rng(6)
    for x in (-1.15, 1.15):
        for y in (-.7, .7):
            p.box(x - .06, x + .06, y - .06, y + .06, 0, 2.05, "wood", DARK_, .012)
    p.box(-1.28, 1.28, -.85, .85, .62, .70, "wood", WOODY, .012)
    gable = lambda x: 1.95 + .55 * (1 - abs(x) / 1.25)
    planken(p, -1.2, 1.2, .78, .70, gable, RED, rng, 14, holes=((-.95, -.30, .74, 1.38),))
    planken(p, -1.2, 1.2, -.78, .70, gable, RED, rng, 14)
    for s in (-1, 1):
        q = Part()
        planken(q, -.78, .78, 1.2, .70, 1.95, RED, rng, 9)
        p.put(q, [(0, 0, 0)], R=rotz(-s * PI / 2))
        p.box(s * 1.2 - .05, s * 1.2 + .05, .74, .84, .68, 1.98, "paint", WHITE, .01)
    p.box(-1.1, 1.1, -.7, .7, .70, .74, "wood", "#d9b24c", .005)
    p.box(-1.0, -.25, .60, .62, .70, 1.45, "rubber", "#17110d", .0)
    for x0, x1, z0, z1 in ((-1.0, -.93, .70, 1.45), (-.32, -.25, .70, 1.45), (-1.0, -.25, 1.38, 1.46)):
        p.box(x0, x1, .79, .83, z0, z1, "paint", WHITE, .008)
    # window with a cross and shutters with hearts, a door handle
    p.box(.20, .86, .79, .81, 1.12, 1.72, "darkglass", "#8fb6c4", .004)
    for a in ((.16, .22, 1.08, 1.76), (.84, .90, 1.08, 1.76), (.16, .90, 1.08, 1.14), (.16, .90, 1.70, 1.76), (.51, .55, 1.1, 1.74), (.18, .88, 1.40, 1.44)):
        p.box(a[0], a[1], .80, .84, a[2], a[3], "paint", WHITE, .006)
    p.box(.10, .96, .82, 1.0, .98, 1.06, "wood", WOODY, .01)
    groen(p, (.14, .84, 1.04), (.92, 1.0, 1.20), 60, rng, .09)
    bloesem(p, (.16, .86, 1.10), (.90, 1.02, 1.24), 16, rng, ("#ff5f8f", "#ffd23f", "#ffffff"))
    # roof of overlapping boards
    for s in (-1, 1):
        q = Part()
        for i in range(6):
            x0 = i * .245 - .02
            a, b = sorted((s * x0, s * (x0 + .28)))
            q.box(a, b, -1.05, 1.05, .02 if i % 2 else 0, .035 + (.02 if i % 2 else 0), "paint", shade(GREEN, rng.uniform(.9, 1.08)), .006)
        p.put(q, [(0, 0, 2.53)], R=roty(s * math.atan2(.55, 1.25)))
    p.cyl((0, -1.08, 2.57), (0, 1.08, 2.57), .05, "paint", GREEN, 10)
    # a cockerel on the ridge that shows the wind
    p.cyl((0, .9, 2.55), (0, .9, 3.05), .015, "steel", "#33383d", 6)
    o = np.array([(-.24, .02), (-.10, -.05), (.06, -.05), (.14, .05), (.17, .17), (.23, .20), (.17, .24), (.13, .30), (.08, .24), (.06, .14), (-.06, .10), (-.14, .20), (-.26, .24), (-.30, .14)])
    p.put(Part().plate(o, (), 0, .02, "gloss", YELLOW), [(0, .9, 3.08)], R=STAND)
    # nests at the side with a sloping lid, one open with eggs
    p.box(1.22, 1.72, -.72, .72, .78, .86, "wood", WOODY, .01)
    for y in (-.72, -.24, .24, .72):
        p.box(1.22, 1.72, y - .015, y + .015, .82, 1.26, "wood", shade(RED, .92), .006)
    p.box(1.69, 1.73, -.73, .73, .82, 1.06, "wood", RED, .008)
    q = Part().box(0, .60, -.78, .26, 0, .03, "paint", GREEN, .006)
    p.put(q, [(1.20, 0, 1.40)], R=roty(.42))
    halmen(p, (1.46, .48, .88), 90, rng, np.array([.10, .09, .02]), .18)
    for x, y in ((1.42, .44), (1.50, .50), (1.46, .56)):
        ell(p, (x, y, .93), (.032, .032, .042), "#f4dfc8", "gloss", 12, 8)
    # ladder with cleats, a perch, a lantern
    q = Part().box(-.20, .20, 0, 1.38, -.02, .02, "wood", WOODY, .006)
    for i in range(8):
        q.box(-.19, .19, .10 + i * .16, .13 + i * .16, .02, .045, "wood", DARK_, .004)
    p.put(q, [(-.625, .84, .72)], R=rotx(-math.asin(.70 / 1.38)))
    p.cyl((-1.05, 1.5, .55), (1.0, 1.5, .55), .03, "wood", WOODY, 8)
    for x in (-1.0, .95):
        p.cyl((x, 1.5, 0), (x, 1.5, .57), .035, "wood", DARK_, 8)
    p.ball((-.10, .92, 1.62), .06, "glow", rgb("#ffd890"), 10, 6)
    p.box(-.14, -.06, .84, .98, 1.68, 1.71, "steel", "#33383d", .004)
    halmen(p, (0, 1.2, .0), 160, rng, np.array([.7, .5, .015]), .22, .08)
    halmen(p, (0, 0, .02), 120, rng, np.array([.6, .4, .04]), .24)
    # feed bowl and a drinking bell
    p.lathe([(0, .0), (.22, .0), (.25, .08), (.23, .08), (.20, .03), (0, .03)], "steel", "#c9d0d4", 20, (.55, 1.95, 0))
    p.lathe([(0, .035), (.19, .035), (0, .07)], "wood", "#e2b34a", 16, (.55, 1.95, 0))
    p.lathe([(0, .0), (.2, .0), (.2, .05), (.12, .05), (.12, .30), (.05, .37), (0, .37)], "gloss", RED, 20, (-.45, 2.05, 0))
    return p


def pompoen(p, at, r, col=ORANGE, rng=None):
    x, y, z = at
    for k in range(9):
        a = k * 2 * PI / 9
        ell(p, (x + r * .42 * math.cos(a), y + r * .42 * math.sin(a), z + r * .72), (r * .56, r * .56, r * .72), shade(col, .94 if k % 2 else 1.06), "gloss", 12, 8)
    p.pipe(curve([(x, y, z + r * 1.3), (x + r * .05, y, z + r * 1.6), (x + r * .25, y, z + r * 1.8)], 5), r * .09, "wood", "#5d7a34", 6)


def kraam():
    """The farm shop: a table of 2.4 m with crates under a striped cloth: pumpkins, eggs, cheese, apples, milk and a jar of flowers."""
    p, rng = Part(), np.random.default_rng(9)
    for x in (-1.3, 1.3):
        p.cyl((x, -.55, 0), (x, -.55, 2.55), .045, "wood", DARK_, 10)
        p.cyl((x, .60, 0), (x, .60, 2.15), .045, "wood", DARK_, 10)
        p.cyl((x, -.55, 2.5), (x, 1.0, 2.0), .03, "wood", DARK_, 8)
    n = 12
    for i in range(n):
        x0, x1 = -1.45 + i * 2.9 / n, -1.45 + (i + 1) * 2.9 / n
        c = GREEN if i % 2 else WHITE
        rows = [[(x0, y, z), (x1, y, z)] for y, z in ((-.65, 2.56), (-.1, 2.36), (.5, 2.15), (1.05, 2.00))]
        p.sheet(rows, "fabric", c, None, True, two=True)
        t = np.linspace(PI, 2 * PI, 9)
        o = np.vstack([np.column_stack([(x0 + x1) / 2 + np.cos(t) * (x1 - x0) / 2, np.sin(t) * .10 - .08]), [(x1, 0), (x0, 0)]])
        p.put(Part().plate(o, (), 0, .015, "fabric", c), [(0, 1.05, 2.0)], R=STAND)
    planken(p, -1.3, 1.3, -.56, .1, .95, WOODY, rng, 14)
    planken(p, -1.3, 1.3, .52, .1, .72, WOODY, rng, 14)
    p.box(-1.35, 1.35, -.6, .62, .74, .80, "wood", WOODY, .012)
    # crates that lean forward
    def kist(x, y, z, w, d, fill, R):
        q = Part()
        q.box(-w, w, -d, d, 0, .02, "wood", WOODY, .003)
        for s in (-1, 1):
            for k in range(2):
                q.box(-w, w, s * d - .01, s * d + .01, .02 + k * .09, .10 + k * .09, "wood", shade("#d2a468", rng.uniform(.9, 1.1)), .003)
                q.box(s * w - .01, s * w + .01, -d, d, .02 + k * .09, .10 + k * .09, "wood", shade("#d2a468", rng.uniform(.9, 1.1)), .003)
        fill(q, w, d)
        p.put(q, [(x, y, z)], R=R)
    tilt = rotx(-.32)
    def balls(c, r):
        def f(q, w, d):
            for i in range(int(w / r * d / r * .95) + 4):
                ell(q, (rng.uniform(-w + r, w - r), rng.uniform(-d + r, d - r), .10 + rng.uniform(0, .07)), (r, r, r * .94), shade(c[i % len(c)], rng.uniform(.9, 1.1)), "gloss", 10, 7)
        return f
    kist(-.95, .22, .86, .30, .24, balls(("#d62f2a", "#e2523a", "#c9c23a"), .055), tilt)
    kist(-.28, .22, .86, .30, .24, balls(("#8fbf3f", "#79a832"), .055), tilt)
    kist(.40, .22, .86, .30, .24, balls(("#f08a24", "#f5a03a"), .05), tilt)
    halmen(p, (1.0, .25, .82), 90, rng, np.array([.15, .13, .015]), .2, .1)
    for i in range(12):
        ell(p, (.86 + (i % 4) * .095, .14 + (i // 4) * .10, .855), (.034, .034, .045), ("#f4dfc8", "#e2b48c")[i % 2], "gloss", 10, 7)
    for i, (x, y, r) in enumerate(((-1.0, -.30, .20), (-.62, -.32, .20))):       # cheeses
        p.lathe([(0, 0), (r - .02, 0), (r, .03), (r, .11), (r - .02, .14), (0, .14)], "gloss", "#f2b632", 28, (x, y, .80))
        p.lathe([(0, 0), (r - .03, 0), (r - .01, .03), (r - .01, .10), (r - .03, .13), (0, .13)], "gloss", "#d8492e", 28, (x, y, .94)) if i else None
    for i in range(4):                                                          # bottles of milk
        x = .0 + i * .17
        p.lathe([(0, 0), (.055, 0), (.055, .17), (.03, .24), (.03, .28), (0, .28)], "gloss", "#fdfdf8", 14, (x, -.34, .80))
        p.lathe([(0, .28), (.034, .28), (.034, .31), (0, .31)], "gloss", ("#d8492e", "#2f6fd0")[i % 2], 12, (x, -.34, .80))
    for x, y, r in ((-1.55, .85, .30), (-1.10, 1.0, .22), (-1.75, .45, .20), (1.62, .8, .34), (1.25, 1.05, .18)):
        pompoen(p, (x, y, 0), r)
    p.lathe([(0, 0), (.09, 0), (.12, .2), (.10, .22), (.0, .2)], "gloss", "#3f7fd0", 18, (1.05, -.35, .80))
    groen(p, (.92, -.48, 1.0), (1.18, -.22, 1.26), 40, rng, .09)
    bloesem(p, (.90, -.48, 1.15), (1.20, -.20, 1.34), 14, rng, ("#ffd23f", "#ff8a3a", "#ffffff"))
    p.box(-.62, .62, .60, .64, .22, .64, "gloss", "#3a2a1c", .01)               # a board with an egg, a carrot and an apple, for who cannot read
    ell(p, (-.35, .65, .42), (.09, .02, .12), "#f4dfc8", "gloss", 16, 10)
    p.put(Part().plate(np.array([(0, -.14), (.055, .05), (0, .09), (-.055, .05)]), (), 0, .02, "gloss", ORANGE), [(0, .64, .42)], R=STAND)
    ell(p, (.35, .65, .41), (.10, .02, .095), "#d62f2a", "gloss", 16, 10)
    return p


def hooiberg():
    """Loose hay, 3.6 m wide and 1.5 m high, with a fork in it."""
    p, rng = Part(), np.random.default_rng(12)
    a = np.linspace(0, 2 * PI, 37)
    rows = []
    for r, z in ((1.85, -.05), (1.70, .28), (1.38, .72), (.95, 1.12), (.45, 1.40), (.02, 1.48)):
        w = 1 + .09 * np.sin(a * 3 + 1) + .05 * np.sin(a * 7)
        rows.append([(r * k * math.cos(b), r * k * math.sin(b) * .82, z) for b, k in zip(a, w)])
    p.sheet(rows, "concrete", "#e0b850", flip=True)
    cols = ("#f3d878", "#e9c65c", "#fbe79a", "#d9b04a", "#efd06c")
    R = np.array(rows)
    for i in range(5200):
        t, j = 4.95 * rng.uniform(0, 1) ** 1.25, rng.integers(0, 36)
        k, f = int(t), t - int(t)
        q = R[k, j] * (1 - f) + R[k + 1, j] * f
        n = unit(np.array([q[0], q[1] * 1.3, .55 + q[2] * .5]))
        d = unit(np.cross(n, rng.normal(size=3)) + n * rng.normal(.10, .15) + np.array([0, 0, -.45]))
        L = rng.uniform(.20, .55)
        q = q + n * rng.uniform(.005, .055)
        w = unit(np.cross(d, n)) * rng.uniform(.006, .012)
        c = shade(cols[i % 5], rng.uniform(.82, 1.12))
        p.add("wood", [q - d * L / 2 - w, q - d * L / 2 + w, q + d * L / 2], [(0, 1, 2), (0, 2, 1)], None, None, c)
    halmen(p, (0, 0, .0), 260, rng, np.array([1.25, 1.05, .012]), .26, .06)
    p.cyl((.75, .35, .75), (1.25, .75, 2.15), .022, "wood", WOODY, 8)
    for s in (-1, 0, 1):
        p.cyl((.75 + s * .07, .35 - s * .08, .78), (.62 + s * .07, .24 - s * .08, .40), .009, "steel", "#6d7479", 5)
    return p


def pomp():
    """A green hand pump over a stone trough with water."""
    p = Part()
    p.box(-.9, .9, .15, .85, 0, .12, "stone", "#a9a293", .03)
    for y in (.17, .83):
        p.box(-.9, .9, y - .07, y + .07, .1, .58, "stone", "#b9b2a2", .03)
    for x in (-.86, .86):
        p.box(x - .07, x + .07, .15, .85, .1, .58, "stone", "#b9b2a2", .03)
    p.box(-.80, .80, .22, .78, .44, .47, "darkglass", "#4f8fa6", .0)
    p.lathe([(0, 0), (.17, 0), (.17, .05), (.085, .09), (.08, .95), (.11, .99), (.11, 1.05), (.075, 1.09), (.075, 1.28), (.10, 1.32), (.02, 1.42), (0, 1.42)], "gloss", "#2f7d46", 20, (0, -.10, 0))
    p.ball((0, -.10, 1.45), .045, "gloss", YELLOW, 12, 8)
    p.pipe(curve([(0, -.05, .98), (0, .16, 1.0), (0, .34, .96), (0, .40, .84)], 10), .04, "gloss", "#2f7d46", 10)
    p.pipe(curve([(0, -.12, 1.22), (0, -.40, 1.30), (0, -.62, 1.12), (0, -.72, .80), (0, -.80, .72)], 12), .022, "gloss", "#33383d", 8)
    return p


def kluit():
    """What hangs under a tree that is knocked over: a clump of earth one metre across the middle, with grass on its rim and torn roots. Its top is the ground (z 0)."""
    p, rng = Part(), np.random.default_rng(31)
    a = np.arange(30) / 30 * 2 * np.pi
    t = np.array([0, .10, .24, .40, .56, .72, .87, 1.0])          # from the rim down to the bottom
    prof = np.array([[1.0, .0], [1.03, -.09], [.97, -.24], [.84, -.40], [.66, -.54], [.45, -.65], [.22, -.71], [.001, -.73]])
    lump = lambda q, w: 1 + .085 * np.sin(q * 5 + w * 7) + .06 * np.sin(q * 9 - w * 11 + 1.3) + .05 * np.sin(q * 14 + w * 17)
    P = np.array([[(r * np.cos(q) * lump(q, w), r * np.sin(q) * lump(q, w), z * (1 + .08 * np.sin(q * 4 + 1))) for q in a] for (r, z), w in zip(prof, t)])
    C = np.array([[shade("#5c3d26", (1.08 - .38 * w) * (1 + .13 * np.sin(q * 7 + w * 13))) for q in a] for w in t])
    p.sheet(P, "concrete", C, closed_v=True)
    top = np.array([[(r * np.cos(q) * lump(q, 0), r * np.sin(q) * lump(q, 0), z) for q in a] for r, z in ((.001, .06), (.45, .055), (.8, .035), (1.0, .0))])
    p.sheet(top, "concrete", np.array([[shade(c, 1 + .1 * np.sin(q * 6)) for q in a] for c in ("#5f4429", "#5f4429", "#55702c", "#4f6a2a")]), closed_v=True)
    # Crumbs of earth stick out all over, and a few pebbles.
    for k in range(64):
        i, j = rng.integers(0, len(prof) - 1), rng.integers(0, 30)
        f = rng.uniform(0, 1)
        at = P[i][j] * (1 - f) + P[i + 1][j] * f
        r = rng.uniform(.05, .13) * (1. if k % 9 else .7)
        ell(p, at * .985, (r, r * rng.uniform(.75, 1.1), r * rng.uniform(.6, .95)), shade("#9b9488" if k % 9 == 0 else ("#5c3d26", "#6e4b31", "#4c311e")[k % 3], rng.uniform(.88, 1.1)), "concrete", 7, 5)
    # Roots: thick near the clump, thin and curled at the end.
    for k in range(17):
        q = k * 2.39996 + rng.uniform(-.2, .2)
        el = rng.uniform(-1.15, -.05)
        d = np.array([np.cos(q) * np.cos(el), np.sin(q) * np.cos(el), np.sin(el)])
        at = np.array([d[0] * .80, d[1] * .80, d[2] * .55 - .04])
        L, r = rng.uniform(.35, .85), rng.uniform(.030, .065)
        side = unit(np.cross(d, (0, 0, 1.0)) + rng.normal(0, .2, 3))
        way = [at - d * .15]
        for i in range(7):
            d = unit(d + side * rng.uniform(-.1, .42) + np.array([0, 0, -.10]))
            way.append(way[-1] + d * L / 6)
        way = np.array(way)
        for i in range(7):
            f = lambda j: r * (1 - .13 * j)
            p.cyl(way[i], way[i + 1], f(i), "bark", shade("#8a6242", rng.uniform(.9, 1.1)), 6, r2=f(i + 1), caps=i == 6)
    # Grass that came along.
    for k in range(120):
        q, r = rng.uniform(0, 2 * np.pi), rng.uniform(.62, 1.02)
        at = np.array([np.cos(q) * r, np.sin(q) * r, .01])
        out = np.array([np.cos(q), np.sin(q), 0]) * rng.uniform(.0, .8) + np.array([rng.normal(0, .25), rng.normal(0, .25), 1])
        w = unit(np.array([-np.sin(q), np.cos(q), 0]) + rng.normal(0, .4, 3)) * .014
        p.add("fabric", [at - w, at + w, at + unit(out) * rng.uniform(.10, .24)], [(0, 1, 2), (0, 2, 1)], None, None, shade(("#5f8f2f", "#7aa83a", "#8fb84a")[k % 3], rng.uniform(.85, 1.1)))
    return p


def alle(parts):
    parts["Kluit"] = kluit()
    parts["Kippenhok"], parts["Boerenkraam"], parts["Hooiberg"], parts["Pomp"] = kippenhok(), kraam(), hooiberg(), pomp()


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        for k, n in enumerate(("Kippenhok", "Boerenkraam", "Hooiberg", "Pomp")):
            ob = to_blender(ps[n].pack(), n, material)
            ob.location = (k * 5, 0, 0)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "erf1.jpg", (-1.5, 5.6, 1.9), (.1, 0, 1.2), 28, (1100, 620), 24)
        shoot(out / "erf2.jpg", (4.0, 5.2, 1.7), (5.0, 0, 1.0), 28, (1100, 620), 24)
        shoot(out / "erf3.jpg", (12, 6.8, 2.0), (12, 0, .8), 28, (1100, 620), 24)
