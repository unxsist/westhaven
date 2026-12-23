"""Three blocks of flats for the ground of Bocht and Punt120, which stood more than fifty times each: a cheese with a mouse on it, a pile of toy blocks, and a house
with a great aquarium in its front."""
import math
from bouw import *
from torens import lobby
from rij import beer
W, D, H, S, N = 15.4, 13.9, 4.5, 3.3, 5
FR = "#2c3338"


def muis(q, x, y, z, s=1., yaw=0., c="#9aa3ad", kaas_=False):
    """A mouse that sits up and looks to +y."""
    v = Part()
    ell(v, (0, 0, .40), (.34, .30, .42), c, "fabric", 20, 14), ell(v, (0, .13, .36), (.22, .20, .30), "#f4ece4", "fabric", 16, 10)
    ell(v, (0, .06, .98), (.28, .27, .26), c, "fabric", 20, 14), v.lathe([(.17, 0), (.09, .20), (0, .26)], "fabric", c, 14, (0, 0, 0), 60) if False else ell(v, (0, .28, .92), (.13, .17, .11), "#f4ece4", "fabric", 14, 9)
    v.ball((0, .46, .95), .055, "gloss", "#ff8fa8", 10, 7)
    for e in (-1, 1):
        ell(v, (e * .27, -.02, 1.24), (.21, .05, .21), c, "fabric", 18, 10), ell(v, (e * .27, .025, 1.24), (.14, .035, .14), "#ffb8c4", "fabric", 16, 8)
        v.ball((e * .115, .265, 1.04), .052, "gloss", "#16181c", 10, 7), v.ball((e * .10, .308, 1.06), .016, "gloss", WHITE, 6, 4)
        ell(v, (e * .20, .24, .07), (.10, .17, .07), "#ffb8c4", "fabric", 12, 8), ell(v, (e * .24, .22, .56), (.075, .16, .075), c, "fabric", 12, 8)
        for k in (-1, 0, 1):
            v.cyl((e * .07, .42, .92 + k * .015), (e * .36, .40, .93 + k * .07), .007, "gloss", "#3a3f46", 4)
    v.pipe(curve([(0, -.28, .12), (.30, -.55, .08), (.75, -.50, .10), (.95, -.15, .16), (.80, .10, .30)], 26), .035, "gloss", "#ffb8c4", 7)
    if kaas_:
        q2 = Part()
        q2.plate(np.array([(-.26, 0), (.26, 0), (0, .44)]), (), .10, .20, "gloss", "#ffcf3a")
        v.put(q2, [(0, .40, .50)], R=STAND)
    q.put(v, [(x, y, z)], yaw, s)


def kaas():
    """The cheese: its cut side looks at the street, yellow and full of holes with rooms in them, and round it lies the red skin. A mouse lives on the roof."""
    g = Gebouw("Kaas", W, D, 161)
    p, rng = g.p, g.rng
    geel, rood, diep = "#ffcb3d", "#d2352c", "#d18f1a"
    o = blokvorm(W, D)

    def gaten(q, b, h, r):
        R = r.uniform(.92, 1.16)
        C = [(r.uniform(-b / 2 + R + .18, b / 2 - R - .18), r.uniform(R + .22, h - R - .22), R)]
        for _ in range(60):
            c = (r.uniform(-b / 2 + .2, b / 2 - .2), r.uniform(.2, h - .2), r.uniform(.13, .42))
            if len(C) < 6 and abs(c[0]) + c[2] < b / 2 - .06 and c[2] + .06 < c[1] < h - c[2] - .06 and all(math.hypot(c[0] - e[0], c[1] - e[1]) > c[2] + e[2] + .12 for e in C):
                C.append(c)
        slab(q, b, h, "stuc", geel, [circle(x, z, m, 30 if k == 0 else 20) for k, (x, z, m) in enumerate(C)])
        x, z, R = C[0]
        q.quad((x, -.24, z), RIGHT, UP, 2 * R, 2 * R, "kamer", (0, 0, 1, 1), rgb(WHITE, float(r.random())))
        c = circle(x, z, R, 34)
        lijn(q, np.vstack([c, c[:1]]), .13, .26, .035, "gloss", "#f0ae22")
        q.box(x - .03, x + .03, -.22, -.12, z - R, z + R, "paint", "#fff6da", 0)
        if r.random() < .55:
            muis(q, x + r.uniform(-.35, .35), -.10, z - R + .04, 1.0, r.uniform(-.4, .4), ("#9aa3ad", "#c9b8a4", "#f4f0ea")[int(r.integers(0, 3))], r.random() < .5)
        elif r.random() < .6:
            groen(q, (x - .5, -.14, z - R + .1), (x + .5, .06, z - R + .5), 40, r, .16), bloesem(q, (x - .4, -.10, z - R + .3), (x + .4, .10, z - R + .55), 7, r, COLS[int(r.integers(0, 4))], 1.3)
        for x, z, m in C[1:]:
            e = circle(x, z, m, 20)
            upright(q, e, (), -.20 - m * .1, .03, "stuc", diep)
    ro = raamvak("stuc", rood, 1.35, .8, 2.7, soort="strak", lintel=None, sill="#ffcb3d", frame="#ffcb3d", bloem=.4)
    g.ring(o, 0, H, [[lobby("KAAS", rood, 2.0, licht="#fff0c0")]] + [[raamvak("stuc", rood, 1.7, 1.0, 3.3, soort="strak", lintel=None, frame="#ffcb3d")] * 4] * 3)
    for e in range(N):
        g.ring(o, H + S * e, S, [[gaten] * 4, [ro] * 4, [ro] * 4, [ro] * 4], soorten=5)
    z = H + S * N
    # the skin: a thick round edge of red wax round the cut side and over the roof
    for x in (-W / 2, W / 2):
        p.cyl((x, -.14, 0), (x, -.14, z), .34, "gloss", rood, 18)
    p.cyl((-W / 2, -.14, z), (W / 2, -.14, z), .40, "gloss", rood, 18), p.cyl((-W / 2, -.14, H), (W / 2, -.14, H), .20, "gloss", rood, 14)
    for x in (-W / 2, W / 2):
        p.ball((x, -.14, z), .42, "gloss", rood, 18, 12)
    p.plate(blokvorm(W, D), (), z + .30, .34, "gloss", rood)
    kroon(p, o, z, .30, .18, rood, False)
    # a slice that lies on the roof, and who eats from it
    q = Part()
    pts = np.array([(0, 0), (6.4, -1.9), (6.4, 1.9)])
    q.plate(pts, (), 2.5, 2.5, "stuc", geel), q.sweep([(6.4, -1.98, 0), (6.4, -1.98, 2.55), (6.4, 1.98, 2.55), (6.4, 1.98, 0)], rect(-.10, .10, -.12, .12), "gloss", rood) if False else q.box(6.36, 6.62, -2.0, 2.0, 0, 2.55, "gloss", rood, .08)
    for x, y, zz, r in ((2.6, .78, 1.3, .36), (4.1, 1.22, .8, .50), (4.9, 1.46, 1.8, .34), (5.6, 1.68, .7, .28), (3.3, .99, 2.0, .22)):
        ell(q, (x, y, zz), (r, .10, r), diep, "stuc", 20, 10, R=rotz(math.atan2(1.9, 6.4)))
    for x, y, r in ((3.0, .1, .36), (4.6, -.6, .46), (5.4, .7, .32)):
        ell(q, (x, y, 2.5), (r, r, .06), diep, "stuc", 20, 8)
    p.put(q, [(-6.4, -6.2, z + .30)], .10)
    muis(p, 3.8, -1.75, z + .30, 3.1, .10, "#9aa3ad", True)
    muis(p, -5.4, -1.5, z + .30, 1.2, -.5, "#f4f0ea"), muis(p, -4.2, -1.3, z + .30, 1.0, .3, "#c9b8a4")
    vlaggetje(p, .6, -7.2, z + .2, 4.6, ("#d2352c", "#ffffff", "#2f64c0"), 1.9)
    for a, t in ((-W / 2, -1), (W / 2, 1)):                 # its label on the skin
        q = Part()
        upright(q, circle(0, 0, 1.75, 40), (), .02, .06, "gloss", "#fff8e4"), lijn(q, np.vstack([circle(0, 0, 1.6, 40), circle(0, 0, 1.6, 40)[:1]]), .10, .05, .06, "gloss", GOLD), words(q, "KAAS", 0, .07, .28, .82, rood, .05), muis(q, 0, .05, -1.28, .72)
        p.put(q, [(a, -D / 2, H + S * 2.5)], -t * PI / 2)
    g.doos(-W / 2 - .05, W / 2 + .05, -D, .05, z + .30), g.doos(-6.6, .2, -7.6, -4.6, z + 2.8, z + .3), g.doos(3.0, 4.7, -2.6, -.9, z + 3.9, z + .3)
    g.lamp(0, 1.0, 2.8, 320., "#fff0c0")
    return g.klaar()


SNOEP = ("#e8483c", "#ffc52e", "#3f9fd8", "#5fb85a", "#ff8a3a", "#a878d8", "#ff8fb0", "#3fb8b0")


def vorm_(q, wat, c):
    """What stands on a toy block: a letter, a figure or a shape, raised."""
    y, z = .10, S / 2
    if len(wat) == 1:
        words(q, wat, 0, y, z, 2.0, c, .09, "gloss")
        return
    if wat == "hart":
        t = np.linspace(0, 2 * PI, 41)[:-1]
        pts = np.column_stack([16 * np.sin(t) ** 3, 13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)]) * .056
    elif wat == "ster":
        pts = np.array([((.98 if k % 2 == 0 else .44) * math.sin(k * PI / 5), (.98 if k % 2 == 0 else .44) * math.cos(k * PI / 5)) for k in range(10)])
    elif wat == "maan":
        A, B = np.linspace(.9, 2 * PI - .9, 25), np.linspace(2 * PI - 1.25, 1.25, 21)
        pts = np.vstack([np.column_stack([.95 * np.cos(A), .95 * np.sin(A)]), np.column_stack([.36 + .74 * np.cos(B), .74 * np.sin(B)])])
    else:                                                  # a duck
        pts = np.array([(-1.0, .15), (-.86, -.42), (-.45, -.72), (.30, -.72), (.72, -.35), (.66, .10), (.52, .28), (.62, .46), (1.02, .50), (.98, .66), (.62, .78), (.40, .98), (.05, .92), (-.10, .62), (.02, .32), (-.15, .16), (-.55, .10), (-.78, .32)])
    if area(pts) < 0:
        pts = pts[::-1]
    upright(q, pts + [0, z], (), y, .10, "gloss", c)
    if wat == "eend":
        q.ball((.32, y + .01, z + .68), .07, "gloss", "#16181c", 9, 6)


def blokken():
    """A pile of toy blocks: every room is a block of its own colour, with a window, a letter or a shape on it; on the roof the last three and a bear."""
    g = Gebouw("Blokken", W, D, 171)
    p, rng = g.p, g.rng
    b = W / 4
    o = blokvorm(W, D)
    wat = ["A", None, "ster", None, None, "B", None, "eend", "hart", None, "C", None, None, "1", None, "maan", "2", None, "D", None]

    def blok(q, c, ding, r):
        licht = tone(c, 1.0)
        if ding:
            slab(q, b, S, "stuc", "#fff6e4", ())
            vorm_(q, ding, c)
        else:
            slab(q, b, S, "stuc", "#fff6e4", [gat(-1.12, 1.12, .62, 2.70)])
            raam(q, -1.12, 1.12, .62, 2.70, frame=c, soort="kruis", sill=None, lintel=None, rng=r, kans=.8)
        for x0, x1, z0, z1 in ((-b / 2 + .02, b / 2 - .02, .02, .36), (-b / 2 + .02, b / 2 - .02, S - .36, S - .02), (-b / 2 + .02, -b / 2 + .36, .36, S - .36), (b / 2 - .36, b / 2 - .02, .36, S - .36)):
            q.box(x0, x1, -.30, .13, z0, z1, "gloss", licht, .05)
    for e in range(N):
        for i in range(4):
            q = Part()
            blok(q, SNOEP[(i * 3 + e * 5) % 8], wat[e * 4 + i], rng)
            zet(p, bak(q), [(-W / 2 + b * (i + .5), (0., .22, .08, .30, .14)[(i * 2 + e * 3) % 5], H + S * e)], 0., 0., rng)
    vakken = [lambda q, b_, h, r, c=c: (slab(q, b_, h, "stuc", "#fff6e4", [gat(-.85, .85, .7, 2.6)]), raam(q, -.85, .85, .7, 2.6, frame=c, soort="kruis", sill=None, lintel=None, rng=r), [q.box(x0, x1, -.2, .10, z0, z1, "gloss", c, .04) for x0, x1, z0, z1 in ((-b_ / 2 + .02, b_ / 2 - .02, .02, .30), (-b_ / 2 + .02, b_ / 2 - .02, h - .30, h - .02), (-b_ / 2 + .02, -b_ / 2 + .30, .30, h - .30), (b_ / 2 - .30, b_ / 2 - .02, .30, h - .30))]) for c in SNOEP]
    g.ring(o, 0, H, [[lobby("BLOKKEN", "#e8483c", 2.0)]] + [[raamvak("stuc", "#fff6e4", 1.7, 1.0, 3.3, soort="kruis", lintel=None, frame="#e8483c")] * 4] * 3)
    for e in range(N):
        g.ring(o, H + S * e, S, [None] + [[vakken[(m + k * 3 + e * 5) % 8] for m in range(4)] for k in range(3)], soorten=1)
    z = H + S * N
    p.plate(o, (), z + .12, .3, "stuc", "#fff6e4"), dakrand(p, dij(o, -.1), z, .42, "gloss", "#3f9fd8", "#ffc52e")
    for x, y, a, s, zz, c, l in ((-4.6, -2.9, .24, 3.3, 0, "#ffc52e", "AB"), (-.9, -3.6, -.22, 3.3, 0, "#3f9fd8", "BC"), (-2.8, -3.2, .12, 3.0, 3.3, "#e8483c", "CA")):
        q = Part()
        q.box(-.5, .5, -.5, .5, 0, 1., "stuc", "#fff6e4", .02)
        for k in range(4):
            v = Part()
            for x0, x1, z0, z1 in ((-.5, .5, 0, .11), (-.5, .5, .89, 1.), (-.5, -.39, .11, .89), (.39, .5, .11, .89)):
                v.box(x0, x1, -.05, .03, z0, z1, "gloss", c, .012)
            words(v, l[k % 2], 0, .012, .5, .60, SNOEP[(k + 3) % 8], .03, "gloss")
            r_ = k * PI / 2
            q.put(v, [(-.5 * math.sin(r_), .5 * math.cos(r_), 0)], r_)
        for x0, x1, y0, y1 in ((-.5, .5, -.5, -.39), (-.5, .5, .39, .5), (-.5, -.39, -.39, .39), (.39, .5, -.39, .39)):
            q.box(x0, x1, y0, y1, .97, 1.03, "gloss", c, .012)
        p.put(q, [(x, y, z + .12 + zz)], a, s)
        g.doos(x - s * .56, x + s * .56, y - s * .56, y + s * .56, z + .15 + zz + s, z + zz)
    beer(p, 3.9, -1.9, z + .02, "#c98a4e", 3.4), g.doos(3.0, 4.8, -2.7, -1.1, z + 4.2, z)
    g.doos(-W / 2, W / 2, -D, .05, z + .14)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8")
    return g.klaar()


def vis(q, x, y, z, s, c, c2, kant=1):
    """A round fish that swims along the front, to the right when kant is 1."""
    v = Part()
    ell(v, (0, 0, 0), (.62, .20, .42), c, "glowpaint", 24, 14)
    for a, r in ((-.12, .43), (.20, .40)):
        ell(v, (a, 0, 0), (.07, .215, r), c2, "glowpaint", 14, 12)
    v.put(upright(Part(), np.array([(-.52, 0), (-1.0, .40), (-.90, 0), (-1.0, -.40)])[::-1], (), .03, .06, "glowpaint", c2), [(0, 0, 0)])
    v.put(upright(Part(), np.array([(-.30, .34), (.22, .37), (-.10, .66), (-.42, .60)])[::-1], (), .03, .06, "glowpaint", c2), [(0, 0, 0)])
    v.put(upright(Part(), np.array([(-.18, -.10), (.10, -.12), (-.10, -.34), (-.30, -.30)])[::-1], (), .24, .04, "glowpaint", c2), [(0, 0, 0)])
    v.ball((.36, .15, .10), .095, "gloss", WHITE, 12, 8), v.ball((.385, .225, .105), .05, "gloss", "#14161c", 9, 6)
    v.pipe([(.60, .10, -.06), (.50, .17, -.12), (.42, .19, -.10)], .018, "gloss", "#7a2a2a", 5)
    q.put(v, [(x, y, z)], R=np.diag([1., 1., 1.]) if kant > 0 else rotz(PI) @ np.diag([1., 1., 1.]), s=s) if False else q.put(v, [(x, y, z)], 0. if kant > 0 else PI, s)


def aqua():
    """The aquarium: between the round windows of a sea-blue house stands a tank four floors high, with fish, a turtle, an octopus and weed; by night it lights the street."""
    g = Gebouw("Aqua", W, D, 181)
    p, rng = g.p, g.rng
    o = blokvorm(W, D)
    zee = ("#1f6f9a", "#2f8fb4", "#46a9c4", "#6cc3d2", "#a4dfe2")
    A, z0, z1 = 3.9, H + .25, H + S * 4 - .15                 # half the width of the tank, its bottom and its top

    def patrijs(col):
        def maak(q, b, h, r):
            R = min(1.02, b * .36)
            slab(q, b, h, "stuc", col, [circle(0, h * .5, R, 30)])
            q.quad((0, -.22, h * .5), RIGHT, UP, 2 * R, 2 * R, "kamer", (0, 0, 1, 1), rgb(WHITE, float(r.random())))
            c = circle(0, h * .5, R, 34)
            lijn(q, np.vstack([c, c[:1]]), .20, .34, .08, "gloss", "#ffffff")
            for k in range(8):
                q.ball((( R + .02) * math.cos(k * PI / 4), .10, h * .5 + (R + .02) * math.sin(k * PI / 4)), .04, "gloss", GOLD, 7, 5)
            q.box(-.03, .03, -.2, -.1, h * .5 - R, h * .5 + R, "paint", WHITE, 0)
            if r.random() < .5:
                groen(q, (-.5, -.14, h * .5 - R + .1), (.5, .06, h * .5 - R + .5), 40, r, .16), bloesem(q, (-.4, -.1, h * .5 - R + .3), (.4, .1, h * .5 - R + .55), 7, r, COLS[int(r.integers(0, 4))], 1.3)
        return maak
    vak = [patrijs(c) for c in zee]
    g.ring(o, 0, H, [[lobby("AQUARIUM", "#1f6f9a", 2.2, licht="#d8f6ff")]] + [[raamvak("stuc", zee[0], 1.7, 1.0, 3.3, soort="strak", lintel=None, frame=WHITE)] * 4] * 3)
    for e in range(N):
        v = vak[e]
        rij = [v, v, v, v]
        g.ring(o, H + S * e, S, [[(v, W / 2 - A), (None, 2 * A), (v, W / 2 - A)] if e < 4 else rij, rij, rij, rij])
        # a wave between two floors
        t = np.linspace(-W / 2, W / 2, 97)
        for a, b_ in ((-W / 2, -A - .2), (A + .2, W / 2)) if e < 4 else ((-W / 2, W / 2),):
            T = [x for x in t if a <= x <= b_]
            p.pipe([(x, .06, H + S * e + .14 * math.sin(x * 2.6)) for x in T], .13, "gloss", WHITE, 8)
    z = H + S * N
    # the tank: water that gets lighter upward, sand, and a frame of white
    n = 12
    for k in range(n):
        a, b_ = z0 + (z1 - z0) * k / n, z0 + (z1 - z0) * (k + 1) / n
        f = (k + .5) / n
        c = tuple((1 - f) * u + f * w for u, w in zip(rgb("#0b4a86")[:3], rgb("#63dcea")[:3]))
        p.quad((0, -1.9, (a + b_) / 2), RIGHT, UP, 2 * A, b_ - a, "glowpaint", (0, 0, 1, 1), (*c, .55))
        for s in (-1, 1):
            p.quad((s * A, -.95, (a + b_) / 2), (0, s, 0), UP, 1.9, b_ - a, "glowpaint", (0, 0, 1, 1), (*(u * .85 for u in c), .5))
    p.box(-A, A, -1.9, .02, z0 - .25, z0 + .35, "rock", "#f0d9a0", .05), p.quad((0, -.95, z1), RIGHT, (0, 1, 0), 2 * A, 1.9, "glow", (0, 0, 1, 1), rgb("#c8f8ff", .9))
    lijn(p, [(-A, z0 - .1), (A, z0 - .1), (A, z1 + .1), (-A, z1 + .1), (-A, z0 - .1)], .42, .55, .22, "gloss", WHITE)
    for x in (-A / 3, A / 3):
        p.box(x - .05, x + .05, -.02, .10, z0, z1, "gloss", "#dff6fa", .01)
    p.box(-A, A, -.02, .10, (z0 + z1) / 2 - .05, (z0 + z1) / 2 + .05, "gloss", "#dff6fa", .01)
    for k, x in enumerate(np.linspace(-A + .4, A - .4, 9)):   # weed that waves
        h_, c = rng.uniform(2.2, 6.0), ("#3fae5a", "#2f8f4a", "#7ac85a", "#c84f8a")[k % 4]
        P = [(x + .30 * math.sin(t * 1.7 + k), -1.45 + .12 * (k % 3), z0 + .3 + t) for t in np.linspace(0, h_, 18)]
        p.sweep(P, rect(-.15, .15, -.02, .02), "glowpaint", rgb(c, .35), up=(0, 1, 0), scale=list(np.interp(np.linspace(0, 1, 18), [0, .2, .8, 1], [.7, 1.2, .9, .15])))
    for x, r, c in ((-2.9, .55, "#ff7f8a"), (-1.7, .38, "#ffb03a"), (1.2, .48, "#ff8ad0"), (3.0, .62, "#ff6a4a")):       # corals
        for a in np.arange(7) * .9:
            p.pipe(curve([(x, -.95, z0 + .3), (x + r * .5 * math.cos(a), -.95 + r * .3 * math.sin(a), z0 + .3 + r), (x + r * 1.1 * math.cos(a), -.95 + r * .5 * math.sin(a), z0 + .3 + r * 1.9)], 7), .085, "glowpaint", rgb(c, .4), 8), p.ball((x + r * 1.1 * math.cos(a), -.95 + r * .5 * math.sin(a), z0 + .3 + r * 1.9), .12, "glowpaint", rgb(c, .4), 9, 6)
    for x, zz, s, c, c2, kant in ((-2.3, 3.2, 1.0, "#ff8a2a", "#ffffff", 1), (1.9, 4.4, .8, "#ffd23f", "#2f64c0", -1), (-.7, 6.1, 1.25, "#ff6f9a", "#ffd23f", 1), (2.5, 7.4, .9, "#4fd08a", "#ffffff", -1), (-2.6, 8.4, .75, "#ffd23f", "#e8483c", 1), (.6, 2.3, .6, "#ff8a2a", "#ffffff", -1), (-1.2, 4.6, .55, "#a878ff", "#ffd23f", 1), (.4, 11.4, .8, "#ff8a2a", "#ffffff", 1), (-2.9, 11.2, .55, "#4fd08a", "#ffd23f", 1), (2.9, 10.6, .6, "#ff6f9a", "#ffffff", -1)):
        vis(p, x, -.85 + .25 * math.sin(x * 3), z0 + zz, s, rgb(c, .35), rgb(c2, .35), kant)
    # a turtle, an octopus on the sand, bubbles
    q = Part()
    ell(q, (0, 0, 0), (.85, .55, .34), rgb("#5a9a4a", .3), "glowpaint", 24, 12), ell(q, (0, .02, -.10), (.80, .50, .24), rgb("#f0dca0", .3), "glowpaint", 20, 10), ell(q, (1.02, .05, .10), (.26, .20, .19), rgb("#8fc86a", .3), "glowpaint", 16, 10), q.ball((1.12, .22, .16), .05, "gloss", "#14161c", 8, 6)
    for x, a in ((.45, .8), (-.55, -.5)):
        ell(q, (x, .42, -.18), (.22, .50, .07), rgb("#8fc86a", .3), "glowpaint", 14, 8, R=rotz(a))
    p.put(q, [(-.9, -.95, z0 + 9.6)], R=roty(-.25))
    ell(p, (.35, -.8, z0 + 1.15), (.52, .42, .62), rgb("#c05ad0", .35), "glowpaint", 24, 14)
    for k in range(6):
        a = (k + .5) * PI / 6 * 1.0 + PI
        x = .35 + .42 * math.cos(a) * -1
        p.pipe(curve([(x, -.62, z0 + .75), (x + .5 * math.cos(a) * -1, -.45, z0 + .42), (x + 1.0 * math.cos(a) * -1, -.42, z0 + .50 + .3 * (k % 2))], 12), .11, "glowpaint", rgb("#c05ad0", .35), 9)
    for e in (-1, 1):
        p.ball((.35 + e * .19, -.42, z0 + 1.28), .13, "gloss", WHITE, 12, 8), p.ball((.35 + e * .19, -.31, z0 + 1.28), .065, "gloss", "#14161c", 9, 6)
    for k in range(26):
        x = (-3.3, 1.6)[k % 2] + .16 * math.sin(k * 1.9)
        p.ball((x, -.6, z0 + 1.2 + k * .44), .05 + .05 * (k % 3), "glow", rgb("#e8fcff", .6), 8, 6)
    # on the roof: a pool with a whale's tail and a swimming ring
    p.plate(o, (), z + .12, .3, "stuc", WHITE), dakrand(p, dij(o, -.1), z, .5, "stuc", WHITE, "#1f6f9a")
    c = (-1.6, -5.4)
    p.lathe([(3.9, 0), (4.1, .55), (3.8, .7), (3.6, .55)], "gloss", "#ffffff", 40, (*c, z + .1)), p.lathe([(3.65, .50), (0, .50)], "glow", rgb("#4fc8e8", .3), 40, (*c, z + .1))
    q = Part()
    q.sweep(curve([(0, 0, -.2), (0, .1, 1.1), (0, -.15, 2.3)], 14), ellips_(.75, .55), "gloss", "#2f5f8f", up=(0, 1, 0), scale=list(np.linspace(1.15, .42, 15)))
    for e in (-1, 1):
        ell(q, (e * .95, -.22, 2.75), (1.12, .16, .42), "#2f5f8f", "gloss", 22, 12, R=roty(-e * .42))
    p.put(q, [(c[0] - .6, c[1] - .5, z + .5)], .25)
    ringen(p, c[0] + 1.9, c[1] + 1.4, z + .72)
    for x, y in ((4.8, -3.2), (4.8, -8.0)):
        p.put(parasol("#ffd23f", "#ffffff", 1.4, 2.5), [(x, y, z + .12)]), p.put(chair("#ffffff"), [(x - .8, y + .3, z + .12), (x + .8, y + .3, z + .12)], [PI / 2, -PI / 2])
    mens(p, 3.4, -5.6, z + .12, rng, True, .95)
    g.doos(-W / 2, W / 2, -D, 0., z + .14), g.doos(c[0] - 3.7, c[0] + 3.7, c[1] - 3.7, c[1] + 3.7, z + .62, z, True)
    g.lamp(0, 1.0, 2.8, 320., "#d8f6ff"), g.lamp(0, 1.6, H + S * 2, 1300., "#6fe0f0", .8)
    return g.klaar()


def ellips_(a, b, n=20):
    return [(a * math.cos(t), b * math.sin(t)) for t in np.arange(n) / n * 2 * PI]


def ringen(p, x, y, z):
    """A swimming ring, red and white."""
    for k in range(8):
        T = np.linspace(k * PI / 4, (k + 1) * PI / 4, 6)
        p.pipe([(x + .62 * math.cos(t), y + .62 * math.sin(t), z) for t in T], .20, "gloss", ("#e8483c", "#ffffff")[k % 2], 12)


def lijst():
    return [("Kaas", kaas), ("Blokken", blokken), ("Aqua", aqua)]
