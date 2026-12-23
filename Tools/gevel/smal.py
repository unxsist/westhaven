"""Small houses for the new city: narrow ones that stand between two others and long shallow ones for a corner. A bookcase, a house
of trees, three toy blocks, a fish, a steamer that ran ashore, and a radio as big as a block of flats."""
from bouw import *
from huizen_ import zijkant
from woningen import lampje

WIT = "#f7f5ef"
W, D = 7.4, 6.9


def achter(g, w, d, z0, z1, mat, col, S=3.2, fr="#2c3338", zij=True):
    """The sides and the back: simple walls with a window here and there."""
    n = max(1, int(round((z1 - z0) / S)))
    h = (z1 - z0) / n
    r = raamvak(mat, col, 1.1, .8, min(2.5, h - .4), soort="strak", lintel=None, sill=WHITE, frame=fr, kans=.4)
    b = blind(mat, col)
    for k in range(n):
        z = z0 + k * h
        g.wand((w / 2, -.34), (w / 2, -d), z, h, [b, r, b] if zij and k else [b])
        g.wand((-w / 2, -d), (-w / 2, -.34), z, h, [b, r, b] if zij and k else [b])
        g.wand((w / 2, -d), (-w / 2, -d), z, h, [r] * max(2, int(w / 2.6)))


def dak_terras(g, w, d, z, rng, col, ding=None):
    p = g.p
    o = np.array([(-w / 2, 0), (w / 2, 0), (w / 2, -d), (-w / 2, -d)])
    dakrand(p, o, z, .5, "paint", col, WHITE)
    p.box(-w / 2 + .3, w / 2 - .3, -d + .3, -.3, z, z + .1, "teak", WHITE, 0)
    p.box(-w / 2 + .4, -w / 2 + 2.6, -d + .4, -d + 2.4, z, z + 2.4, "paint", tone(col, 1.1), .03)
    p.box(-w / 2 + 1.0, -w / 2 + 2.0, -d + 2.4, -d + 2.43, z + .1, z + 2.1, "gloss", "#ffcf3a", .01)
    if ding:
        ding(p, z + .1, rng)
    g.doos(-w / 2, w / 2, -d, 0, z + .1)
    g.doos(-w / 2, w / 2, -.3, 0, z + .5)
    g.doos(-w / 2 + .4, -w / 2 + 2.6, -d + .4, -d + 2.4, z + 2.4)


def ligstoel(p, x, y, z, yaw, col):
    q = Part()
    q.sweep([(0, -.75, .62), (0, -.25, .30), (0, .75, .26)], rect(-.30, .30, -.025, .025), "fabric", col, up=(0, 0, 1))
    for s in (-1, 1):
        q.pipe([(s * .32, .75, 0), (s * .32, .75, .28), (s * .32, -.25, .32), (s * .32, -.75, .66)], .022, "steel", "#e6eaec", 6)
        q.cyl((s * .32, -.3, 0), (s * .32, -.3, .32), .02, "steel", "#e6eaec", 6)
    p.put(q, [(x, y, z)], yaw)


# ------------------------------------------------------------------ 1: a bookcase
BOEK = ("#c8302f", "#2f6fb0", "#f2b63a", "#3f8f5a", "#7a4fa8", "#e8703a", "#2f9f9a", "#d85a8a", "#22406a", "#f1ead8")


def boek(p, x, b, h, z, uit, col, goud, scheef=0., soort=0):
    """A book as tall as a storey, its round back to the street."""
    q = Part()
    k = 7
    a = np.linspace(0, PI, k)
    o = [(b / 2 * math.cos(t), .10 * math.sin(t)) for t in a] + [(-b / 2, -.55), (b / 2, -.55)]
    q.plate(np.array(o), (), h, h, "gloss", col)
    q.box(-b / 2 + .03, b / 2 - .03, -.5, .02, h, h + .015, "paint", "#f6efdc", 0)
    for v in (.12, .20, .80, .88) if soort % 2 else (.10, .30, .70, .90):
        q.sweep([(b / 2 * .985 * math.cos(t), .10 * math.sin(t) + .012, h * v) for t in a], rect(-.012, .012, -.03, .03), "gloss", goud, up=(0, 0, 1))
    s = min(b * .3, .17)
    if soort % 3 == 0:                                     # a star, a moon, a heart... on its back
        q.plate(np.array([(s * (1 if i % 2 else .45) * math.sin(i * PI / 5), s * (1 if i % 2 else .45) * math.cos(i * PI / 5)) for i in range(10)])[::-1], (), 0, .03, "gloss", goud) if False else None
        upright(q, np.array([(s * (1 if i % 2 == 0 else .45) * math.sin(-i * PI / 5), h * .5 + s * (1 if i % 2 == 0 else .45) * math.cos(i * PI / 5)) for i in range(10)]), (), .13, .05, "gloss", goud)
    elif soort % 3 == 1:
        ell(q, (0, .10, h * .5), (s, .03, s), goud, "gloss", 18, 5)
    else:
        for t in (-.1, 0, .1):
            q.box(-b * .28, b * .28, .08, .125, h * .5 + t - .02, h * .5 + t + .02, "gloss", goud, 0)
    p.put(q, [(x, uit, z)], R=roty(scheef))


def smal1():
    hout, fr = "#a8683a", "#6f4426"
    g = Gebouw("Smal1", W, D, 401)
    p, rng = g.p, g.rng
    H, S, n = 3.6, 3.2, 3
    for x in (-W / 2, W / 2 - .28):                        # the case itself
        p.box(x, x + .28, -.6, .30, 0, H + S * n + .3, "wood", hout, .03)
    q = Part()
    b = W - .56
    slab(q, b, H, "wood", tone(hout, .85), [gat(-2.9, -1.7, .14, 2.75), gat(-.9, 2.9, .5, 2.75)])
    voordeur(q, -2.3, 1.2, .14, 2.75, "#2f8f7a", dubbel=False, trim=fr)
    raam(q, -.9, 2.9, .5, 2.75, frame=fr, soort="roeden", sill=None, lintel=None, rng=rng, kans=1.)
    q.box(-3.0, -1.6, -.3, .4, 0, .14, "stone", "#c9c6bf", .02)
    for k in range(4):                                     # a pile of books as a bench
        q.box(.2 + .06 * (k % 2), 1.9 - .05 * (k % 3), .06, .52, k * .13, k * .13 + .11, "gloss", BOEK[(k * 3) % 10], .02)
        q.box(.23 + .06 * (k % 2), 1.91 - .05 * (k % 3), .09, .50, k * .13 + .02, k * .13 + .09, "paint", "#f6efdc", 0)
    lampje(q, -1.3, 2.3)
    words(q, "BOEKENKAST", 1.0, -.02, 3.08, .40, "#ffe6a8", .05)
    zet(p, bak(q), [(0, 0, 0)], 0., 0., rng)
    g.doos(.2, 1.9, 0, .52, .5)
    for e in range(n + 1):
        z = H + S * e
        p.box(-W / 2 - .06, W / 2 + .06, -.6, .42, z - .1, z + .1, "wood", tone(hout, 1.12), .03)
    for e in range(n):
        z, s = H + S * e + .1, 1 if e % 2 else -1
        q = Part()
        wx = s * 1.85                                      # the window; the books fill what is left
        slab(q, b, S - .2, "wood", tone(hout, .62), [gat(wx - 1.15, wx + 1.15, .35, 2.6)])
        raam(q, wx - 1.15, wx + 1.15, .35, 2.6, frame=WIT, soort="stolp", sill=ROOM_, lintel=None, rng=rng, kans=1.)
        if e != 1:
            bloembak(q, wx - 1.1, wx + 1.1, .02, .26, .12, .2, rng, "#e9e4d8", COLS[e], 1.)
        x, end, k = (-b / 2 + .06, wx - 1.32, 0) if s > 0 else (wx + 1.32, b / 2 - .06, 4)
        while x < end - .3:
            bb = min(rng.uniform(.30, .58), end - x)
            hh = rng.uniform(1.9, 2.75)
            scheef = 0.
            if end - x - bb < .3:                          # the last one leans on its neighbour
                scheef, hh, bb = -.10, 2.3, max(.26, bb * .7)
            boek(q, x + bb / 2, bb - .02, hh, .0, rng.uniform(.0, .22), BOEK[(k * 7 + e * 3) % 10], ("#ffd76a", "#fff3d0")[k % 2], scheef, k + e)
            x += bb
            k += 1
        zet(p, bak(q), [(0, 0, z)], 0., 0., rng)
    achter(g, W, D, 0, H + S * n, "wood", tone(hout, .9))

    def ding(p, z, rng):                                   # on top: a globe and somebody's enormous glasses
        c = (1.6, -2.2)
        p.lathe([(0, 0), (.62, 0), (.55, .10), (.12, .22), (.10, .5), (0, .5)], "gloss", GOLD, 22, (*c, z))
        ell(p, (*c, z + 1.45), (.95, .95, .95), "#3f8fd0", "gloss", 32, 20)
        for a, v, r in ((.3, .3, .42), (1.5, -.1, .5), (2.6, .5, .36), (3.9, -.3, .46), (5.1, .2, .5), (1.0, .9, .30)):
            d = np.array([math.cos(a) * math.cos(v), math.sin(a) * math.cos(v), math.sin(v)])
            ell(p, tuple(np.array([*c, z + 1.45]) + d * .80), (r * .62, r * .62, r * .55), "#6fb84a", "gloss", 12, 8)
        p.pipe([(c[0] + 1.08 * math.sin(t), c[1], z + 1.45 + 1.08 * math.cos(t)) for t in np.linspace(.15, PI - .15, 18)], .05, "gloss", GOLD, 7)
        ligstoel(p, -.6, -1.9, z, .5, "#e8573a")
        g.doos(c[0] - .8, c[0] + .8, c[1] - .8, c[1] + .8, z + 2.2)
    dak_terras(g, W, D, H + S * n + .1, rng, hout, ding)
    g.lamp(-1.3, .5, 2.4, 160.)
    g.deuren = [(-2.3, 0, 1.2, 0.)]
    return g.klaar()


ROOM_ = "#f2e6cd"


# ------------------------------------------------------------------ 2: a house of trees
def smal2():
    fr, lat = "#30383a", "#c48a50"
    g = Gebouw("Smal2", W, D, 402)
    p, rng = g.p, g.rng
    H, S, n = 3.4, 3.2, 3
    q = Part()
    slab(q, W, H, "wood", lat, [gat(1.2, 2.5, .14, 2.7), gat(-3.1, .4, .35, 2.7)])
    voordeur(q, 1.85, 1.3, .14, 2.7, "#3f8f4a", dubbel=False, trim=fr)
    raam(q, -3.1, .4, .35, 2.7, frame=fr, soort="strak", sill=None, lintel=None, rng=rng, kans=1.)
    plantenbak(q, -3.2, .5, .06, .50, 0, .42, rng, "#3a4244", .55)
    lampje(q, .8, 2.3)
    zet(p, bak(q), [(0, 0, 0)], 0., 0., rng)
    g.doos(-3.2, .5, 0, .5, .42)
    for e in range(n):
        z, s = H + S * e, 1 if e % 2 else -1
        q = Part()
        slab(q, W, S, "wood", tone(lat, 1. - .05 * e), [gat(-W / 2 + .5, W / 2 - .5, .12, 2.75)])
        raam(q, -W / 2 + .5, W / 2 - .5, .12, 2.75, frame=fr, soort="hoog", sill=None, lintel=None, rng=rng, kans=1.)
        q.box(-W / 2 + .1, W / 2 - .1, -.1, 1.25, -.16, .10, "paint", WIT, .03)       # a deck with a rail, and a real tree on it
        glashek(q, -W / 2 + .14, W / 2 - .14, 0, 1.22, .10, .95)
        x = s * 2.35
        q.box(x - .85, x + .85, .12, 1.12, .10, .72, "paint", ("#ffffff", "#e8603a", "#ffcf3a")[e], .05)
        boompje(q, x, .62, .70, 1.0, 1.35, rng, LOOF[(0, 1, 2)[e]], .09, 1.1)
        groen(q, (-s * 3.3 - (.0), .75, .5), (-s * 1.2, 1.15, .95), 0, rng) if False else None
        a, c = sorted((-s * 3.4, -s * .2))
        bloembak(q, a, c, .98, 1.18, .55, .22, rng, "#30383a", COLS[e], 1.)
        ligstoel(q, -s * 1.7, .55, .10, PI / 2 * s, ("#ff8f4a", "#3f9fd0", "#ff7fa8")[e])
        zet(p, bak(q), [(0, 0, z)], 0., 0., rng)
        for x in np.linspace(-W / 2 + .12, W / 2 - .12, 9):      # slender posts from deck to deck, with a vine
            if abs(x) > W / 2 - .3:
                p.box(x - .05, x + .05, 1.12, 1.22, z + .1, z + S - .16 if e < n - 1 else z + 2.9, "wood", "#8a5a34", .01)
        klim = s * -(W / 2 - .15)
        groen(p, (klim - .22, 1.02, z), (klim + .22, 1.34, z + S), 90, rng, .15, LOOF[2])
    z = H + S * n
    p.box(-W / 2, W / 2, -.3, 1.3, z - .22, z, "paint", WIT, .03)
    achter(g, W, D, 0, z, "wood", lat)

    def ding(p, z, rng):                                   # a tree house on the roof, with a rope ladder
        c = (1.3, -3.6)
        p.cyl((*c, z), (*c, z + 2.0), .24, "bark", "#7a5a3a", 10, .18)
        p.box(c[0] - 1.15, c[0] + 1.15, c[1] - 1.05, c[1] + 1.05, z + 1.7, z + 1.8, "wood", "#c8935a", .01)
        upright_ = [(-1., 0), (1., 0), (1., 1.25), (0, 1.95), (-1., 1.25)]
        for y in (c[1] + .95, c[1] - .85):
            q = Part()
            upright(q, np.array(upright_), [gat(-.42, .18, .02, .85, .3)] if y > c[1] else (), 0, .08, "wood", "#d8a86a")
            p.put(q, [(c[0], y, z + 1.8)])
        for s in (-1, 1):
            p.box(c[0] + s * .96, c[0] + s * 1.0, c[1] - .9, c[1] + .9, z + 1.8, z + 3.05, "wood", "#c8935a", 0)
            p.sweep([(c[0] + s * 1.25, c[1], z + 2.86), (c[0], c[1], z + 3.80)], rect(-1.15, 1.15, -.035, .035), "gloss", "#e8362f", up=(0, 0, 1))
        for s in (-.2, .2):
            p.pipe([(c[0] - .1 + s, c[1] + 1.05, z + 1.75), (c[0] - .1 + s, c[1] + 1.3, z)], .02, "fabric", "#e2cf9a", 5)
        for v in np.arange(.25, 1.7, .28):
            p.box(c[0] - .32, c[0] + .12, c[1] + 1.27 - .14 * v, c[1] + 1.33 - .14 * v, z + v, z + v + .035, "wood", "#c8935a", 0)
        groen(p, (c[0] - 1.6, c[1] - 1.6, z + 3.2), (c[0] + 1.7, c[1] + .6, z + 4.7), 420, rng, .30, LOOF[2])
        g.doos(c[0] - 1.1, c[0] + 1.1, c[1] - 1., c[1] + 1., z + 2.9, z + 1.7)
        p.put(chair("#ffcf2e"), [(-.9, -1.6, z)], .4)
    dak_terras(g, W, D, z, rng, WIT, ding)
    g.lamp(.8, .5, 2.4, 160.)
    g.deuren = [(1.85, 0, 1.3, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 3: toy blocks
def smal3():
    g = Gebouw("Smal3", W, D, 403)
    p, rng = g.p, g.rng
    b, S = 6.7, 4.3
    blok = (("#e8493a", "#ffd23f", "A", 0.), ("#2f86d0", "#ffffff", "B", .10), ("#4fb05a", "#ffe45a", "C", -.13))
    for k, (col, letter, t, a) in enumerate(blok):
        q = Part()
        h = S - .05
        links = k % 2 == 0
        s = 1 if links else -1
        # a frame as thick as an arm round a sunken field, like the wooden ones
        d2 = b / 2
        if k == 0:
            gaten = [gat(-2.35, -1.05, .14, 2.55), gat(-.1, 2.5, .7, 2.9)]
        else:
            gaten = [gat(s * 1.35 - 1.1, s * 1.35 + 1.1, .75, 3.1)]
        slab(q, b, h, "paint", col, gaten)
        for u0, u1, v0, v1 in ((-d2, d2, 0, .42 if k else .12), (-d2, d2, h - .42, h), (-d2, -d2 + .42, 0, h), (d2 - .42, d2, 0, h)):
            q.box(u0, u1, -.1, .16, v0, v1, "gloss", letter if k != 1 else WHITE, .05)
        if k == 0:
            voordeur(q, -1.7, 1.3, .14, 2.55, "#2f86d0", dubbel=False, trim=WHITE)
            raam(q, -.1, 2.5, .7, 2.9, frame=WHITE, soort="kruis", sill=WHITE, lintel=None, rng=rng, kans=1.)
            words(q, t, -1.7, .04, 3.25, 1.0, letter, .14, mat="gloss", glow=1.)
            lampje(q, -.6, 2.4)
        else:
            raam(q, *gaten[0][0:0], s * 1.35 - 1.1, s * 1.35 + 1.1, .75, 3.1, frame=WHITE, soort="kruis", sill=WHITE, lintel=None, rng=rng, kans=1.)
            words(q, t, -s * 1.45, .04, 2.15, 2.5, letter, .16, mat="gloss", glow=1.)
            bloembak(q, s * 1.35 - 1.1, s * 1.35 + 1.1, .12, .34, .58, .2, rng, WHITE, COLS[k], 1.)
        # the other three sides: a big star, a circle, a window
        for m, yaw in ((1, -PI / 2), (2, PI), (3, PI / 2)):
            r = Part()
            dd = D if m != 2 else b
            gg = [gat(-.8, .8, 1.0, 2.9)] if m == 2 else []
            slab(r, dd, h, "paint", tone(col, .97), gg, dik=.2)
            for u0, u1, v0, v1 in ((-dd / 2, dd / 2, 0, .3), (-dd / 2, dd / 2, h - .3, h), (-dd / 2, -dd / 2 + .3, 0, h), (dd / 2 - .3, dd / 2, 0, h)):
                r.box(u0, u1, -.1, .10, v0, v1, "gloss", letter if k != 1 else WHITE, .04)
            if m == 2:
                raam(r, -.8, .8, 1.0, 2.9, -.14, frame=WHITE, soort="kruis", sill=None, rng=rng)
            elif (m + k) % 2:
                ell(r, (0, .0, h / 2), (1.15, .12, 1.15), letter, "gloss", 26, 6)
            else:
                upright(r, np.array([(1.35 * (1 if i % 2 == 0 else .45) * math.sin(-i * PI / 5), h / 2 + 1.35 * (1 if i % 2 == 0 else .45) * math.cos(i * PI / 5)) for i in range(10)]), (), .1, .1, "gloss", letter)
            off = {1: (b / 2, -D / 2), 2: (0, -D), 3: (-b / 2, -D / 2)}[m]
            q.put(bak(r), [(off[0], off[1], 0)], yaw)
        q.box(-b / 2, b / 2, -D, 0, h - .06, h, "paint", tone(col, 1.1), 0)
        q.box(-b / 2, b / 2, -D, 0, -.0, .06, "paint", tone(col, .8), 0) if k else None
        # turned a little round its own middle
        R = rotz(a)
        c = np.array([0, -D / 2, 0])
        p.put(bak(q), [tuple(c - R @ c + [(.0, -.12, .10)[k], 0, S * k])], a)
        g.doos(-b / 2 - .1, b / 2 + .1, -D, .05 if k else 0, S * (k + 1) - .05, S * k)
    z = S * 3 - .05

    def ding(p, z, rng):                                   # what is left of the box: a ball, a cone, a wooden train
        ell(p, (1.9, -2.0, z + .85), (.85, .85, .85), "#ff7fa8", "gloss", 28, 18)
        p.pipe([(1.9 + .86 * math.cos(t), -2.0, z + .85 + .86 * math.sin(t)) for t in np.linspace(0, 2 * PI, 29)[:-1]], .05, "gloss", WHITE, 6, loop=True)
        p.lathe([(.9, 0), (.05, 1.9), (0, 1.92)], "gloss", "#ffd23f", 26, (-1.7, -4.6, z))
        for k, c in enumerate(("#e8493a", "#2f86d0", "#4fb05a")):
            x = -2.1 + k * 1.05
            p.box(x - .42, x + .42, -1.7, -1.1, z + .2, z + .7, "gloss", c, .05)
            for e in (-.24, .24):
                p.cyl((x + e, -1.05, z + .17), (x + e, -1.0, z + .17), .17, "gloss", "#ffd23f", 14)
                p.cyl((x + e, -1.8, z + .17), (x + e, -1.7, z + .17), .17, "gloss", "#ffd23f", 14)
        p.cyl((-2.3, -1.4, z + .7), (-2.3, -1.4, z + 1.15), .12, "gloss", "#22262a", 12, .17)
        g.doos(1.2, 2.6, -2.7, -1.3, z + 1.5)
        g.doos(-2.6, .5, -1.8, -1., z + .7)
        g.doos(-2.3, -1.1, -5.2, -4.0, z + 1.3)
    ding(p, z, rng)
    g.doos(-b / 2, b / 2, -D, 0, z)
    g.lamp(-.6, .5, 2.5, 160.)
    g.grond = [np.array([(-b / 2, 0), (b / 2, 0), (b / 2, -D), (-b / 2, -D)])]
    g.deuren = [(-1.7, 0, 1.3, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 4: a fish that stands on its tail
def schubben(p, w, z0, z1, gaten, rng, r=.34, y=.0):
    """Rows of scales that lie over each other, from sea green to pink; none where there is a window (x, z, radius)."""
    kl = np.array([[c ** 1. for c in rgb(k)[:3]] for k in ("#1f7f9a", "#2fa8a8", "#5fd0b0", "#ffd98a", "#ff9a8a")])
    a = np.linspace(PI, 2 * PI, 8)
    rij, dz = 0, r * .86
    z = z0 + r
    while z < z1 + r * .4:
        n = int(w / (2 * r)) + 1
        for k in range(n + 1):
            x = -w / 2 + (k + (.5 if rij % 2 else 0)) * w / n
            if x < -w / 2 + r * .3 or x > w / 2 - r * .3 or any(math.hypot(x - gx, z - r * .3 - gz) < gr + r * .72 for gx, gz, gr in gaten):
                continue
            t = np.clip((z - z0) / (z1 - z0), 0, .999) * 4
            c = kl[int(t)] * (1 - t % 1) + kl[int(t) + 1] * (t % 1)
            c = np.clip(c * rng.uniform(.86, 1.12), 0, 1)
            P = [(x, y + .085, z)] + [(x + r * .98 * math.cos(b), y + .10 - .03 * abs(math.cos(b)), z + r * 1.05 * math.sin(b)) for b in a] + [(x + r * .98, y + .02, z + r * .5), (x - r * .98, y + .02, z + r * .5)]
            P = np.array(P)
            m = len(a)
            T = [(0, 1 + i, 2 + i) for i in range(m - 1)] + [(0, m, m + 1), (0, m + 1, m + 2), (0, m + 2, 1)]
            p.add("gloss", P, np.array(T)[:, ::-1], None, None, (*c, 1.))
        z += dz
        rij += 1


def smal4():
    g = Gebouw("Smal4", W, D, 404)
    p, rng = g.p, g.rng
    H, z1 = 3.6, 13.4
    q = Part()
    slab(q, W, H, "paint", "#1f7f9a", [gat(-2.75, -1.45, .14, 2.0, .65), gat(-.3, 2.8, .7, 1.7, .9)])
    boograam = [(-.3, 2.8)]
    voordeur(q, -2.1, 1.3, .14, 2.0, "#ff8a5a", hoog=.65, licht=False, dubbel=False, trim=WHITE)
    raam(q, -.3, 2.8, .7, 1.7, hoog=.9, frame=WHITE, soort="stolp", sill=WHITE, lintel=None, rng=rng, kans=1.)
    lampje(q, -.95, 2.4)
    for k in range(9):                                     # a wave of foam over the pavement storey
        x = -W / 2 + W * (k + .5) / 9
        ell(q, (x, .02, H - .05), (.47, .16, .20), "#eaf8fb", "gloss", 14, 7)
    zet(p, bak(q), [(0, 0, 0)], 0., 0., rng)
    g.doos(-W / 2, W / 2, -D, 0, z1)
    vens = [(-1.9, 5.2, .72), (0., 5.6, .72), (1.9, 5.2, .72), (-1.9, 8.1, .72), (0, 8.5, .72), (1.9, 8.1, .72), (1.35, 11.3, 1.05)]
    q = Part()
    ring = lambda x, z, r, n=22: np.array([(x + r * math.cos(a), z + r * math.sin(a)) for a in np.linspace(0, 2 * PI, n + 1)[:-1]])
    slab(q, W, z1 - H, "paint", "#2a9098", [ring(x, z - H, r) for x, z, r in vens])
    zet(p, bak(q), [(0, 0, H)], 0., 0., rng)
    schubben(p, W, H, z1, [(x, z, r + .10) for x, z, r in vens] + [(-1.6, 11.4, .0)], rng)
    for i, (x, z, r) in enumerate(vens):
        c = ring(x, z, r + .06, 26)
        c = np.vstack([c, c[:1]])
        oog = i == 6
        lijn(p, c, .20 if not oog else .34, .30, .16, "gloss", GOLD if not oog else WHITE)
        p.quad((x, -.20, z), RIGHT, UP, 2 * r, 2 * r, "kamer", (0, 0, 1, 1), rgb(WHITE, float(rng.random())))
        if not oog:
            p.box(x - .025, x + .025, -.18, -.10, z - r, z + r, "gloss", GOLD, 0)
            p.box(x - r, x + r, -.18, -.10, z - .025, z + .025, "gloss", GOLD, 0)
        else:                                              # his eye: the window of the attic, with a pupil that looks down the street
            ell(p, (x - .22, -.05, z - .12), (.42, .10, .42), "#16202a", "gloss", 22, 8)
            ell(p, (x - .34, .05, z + .06), (.13, .05, .13), rgb(WHITE, .3), "glowpaint", 12, 6)
    p.pipe(curve([(-3.2, .12, 10.6), (-2.5, .2, 10.1), (-1.5, .22, 9.95), (-.6, .2, 10.2)], 16), .10, "gloss", "#ff6a7a", 8)       # it smiles
    for s in (-1, 1):                                      # fins on both sides
        P = np.array([(0, 0), (.62, .9), (.85, 1.9), (.45, 1.75), (.55, 2.6), (.15, 2.2), (0, 2.5)])
        P[:, 0] *= s
        upright(p, P + [s * (W / 2 - .05), 6.6], (), -.6, .14, "gloss", "#ffb04a")
    achter(g, W, D, 0, z1, "paint", "#2a9098")
    # a fin along the roof
    x = np.linspace(0, 1, 9)
    for k in range(8):
        y0, y1 = -.4 - k * .78, -.4 - (k + 1) * .78
        h0, h1 = 1.6 * math.sin(PI * (.1 + .85 * x[k])), 1.6 * math.sin(PI * (.1 + .85 * x[k + 1]))
        P = np.array([(-.07, y0, z1), (.07, y0, z1), (.07, y1, z1), (-.07, y1, z1), (-.04, y0 + .1, z1 + h0), (.04, y0 + .1, z1 + h0), (.04, y1 + .25, z1 + h1 * .86), (-.04, y1 + .25, z1 + h1 * .86)])
        T = [(0, 1, 5), (0, 5, 4), (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7), (4, 5, 6), (4, 6, 7)]
        p.add("gloss", P, np.array(T)[:, ::-1], None, None, rgb("#ffb04a" if k % 2 else "#ff8a5a"))
    o = np.array([(-W / 2, 0), (W / 2, 0), (W / 2, -D), (-W / 2, -D)])
    dakrand(p, o, z1, .35, "paint", "#2a9098", WHITE)
    g.lamp(-.9, .5, 2.4, 160.)
    g.deuren = [(-2.1, 0, 1.3, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 5: a steamer
def balk1():
    """A long house with round ends: decks all round, portholes, awnings, two funnels and a bridge with a wheel."""
    w, d = 15.4, 7.4
    g = Gebouw("Balk1", w, d, 411)
    p, rng = g.p, g.rng
    H, S, n = 3.7, 3.1, 2
    o = rond(blokvorm(w, d), [3.2, 3.2, 1.6, 1.6], n=7)
    navy, rood = "#23476f", "#d8402f"
    kort = lambda L: L < 1.6

    def romp(q, b, h, r):
        """The hull: rivets, a porthole."""
        rr = .46
        slab(q, b, h, "paint", navy, [circle(0, 2.1, rr, 20)] if b > 1.5 else [])
        if b > 1.5:
            q.quad((0, -.2, 2.1), RIGHT, UP, 2 * rr, 2 * rr, "kamer", (0, 0, 1, 1), rgb(WHITE, float(r.random())))
            c = circle(0, 2.1, rr + .05, 24)
            lijn(q, np.vstack([c, c[:1]]), .14, .28, .07, "gloss", GOLD)
        q.box(-b / 2, b / 2, -.1, .03, 0, .75, "paint", rood, 0)
        q.box(-b / 2, b / 2, -.1, .05, .75, .88, "paint", WHITE, 0)
    ing = pui(5, "DE STOOMBOOT", navy, "#16304c", WIT, "#d8402f", "#fff6e2", GOLD)
    g.ring(o, 0, H, lambda i, L: [romp] if kort(L) or o[i][1] < -.1 or L < 4 else [romp, (ing, 5.6), romp], soorten=1)
    ra = raamvak("paint", WIT, 1.35, .75, 2.45, soort="strak", lintel=None, sill=None, frame=navy, kans=.6, extra=lambda q, b, h, r: q.box(-b / 2, b / 2, -.05, .02, .30, .42, "paint", rood, 0))
    de = raamvak("paint", WIT, 1.7, .12, 2.45, soort="stolp", lintel=None, sill=None, frame=navy, kans=.5)
    ro = raamvak("paint", WIT, .62, .85, 2.35, soort="strak", lintel=None, sill=None, frame=navy, kans=.2)
    for e in range(n):
        z = H + S * e
        k_ = lambda i, L: [ro] if kort(L) else [(de if (m + e) % 3 == 0 else ra) for m in range(max(1, int(L / 2.3)))]
        g.ring(o, z, S, k_)
        # a deck all round with a white rail, life belts and awnings
        voor = [i for i in range(len(o)) if True]
        strook(p, o, [(0, -.16), (1.05, -.16), (1.12, -.04), (1.12, .10), (0, .10)], "teak", WHITE, z=z)
        q = pad(o, 1.04, True)
        leuning(p, q, z + .1, .95, WHITE, True, .24)
        for i, m in enumerate(langs_punten(o, 2.9)):
            (x, y), (nx, ny) = m
            if ny > .3 or abs(nx) > .5:
                a = math.atan2(ny, nx) - PI / 2
                if i % 3 == 1:
                    r = Part()
                    r.pipe([(.30 * math.cos(t), 0, .30 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]], .075, "gloss", WHITE, 8, loop=True)
                    for t in np.arange(4) * PI / 2 + .4:
                        r.pipe([(.30 * math.cos(t + v), 0, .30 * math.sin(t + v)) for v in (-.2, 0, .2)], .08, "gloss", rood, 8)
                    p.put(r, [(x + nx * 1.14, y + ny * 1.14, z + .62)], a)
                elif i % 3 == 2 and e == 0:
                    bloembak(p, x - .5, x + .5, y + .92, y + 1.1, z + .55, .2, rng, navy, COLS[i % 4], 1.) if ny > .95 else None
        if e == 1:
            pass
    z = H + S * n
    dakrand(p, o, z, .55, "paint", WIT, navy)
    p.plate(dij(o, -.3), (), z + .05, .2, "teak", WHITE)
    # the bridge
    bx, by = -3.2, -3.4
    p.box(bx - 2.2, bx + 2.2, by - 1.9, by + 1.9, z, z + 2.7, "paint", WIT, .08)
    for a in range(4):
        x = bx - 1.65 + a * 1.1
        ruit(p, x - .46, x + .46, z + 1.2, z + 2.2, by + 1.915)
        p.box(x - .5, x + .5, by + 1.90, by + 1.93, z + 1.14, z + 1.2, "paint", navy, 0)
    p.box(bx - 2.5, bx + 2.5, by - 2.1, by + 2.5, z + 2.7, z + 2.9, "paint", navy, .04)
    q = Part()                                             # the wheel, outside, where he can stand behind it
    q.pipe([(.42 * math.cos(t), 0, .42 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]], .035, "wood", "#a8683a", 7, loop=True)
    for t in np.arange(8) * PI / 4:
        q.cyl((0, 0, 0), (.58 * math.cos(t), 0, .58 * math.sin(t)), .022, "wood", "#c8935a", 6)
    q.ball((0, .03, 0), .08, "gloss", GOLD, 10, 7)
    p.put(q, [(bx + 3.6, -1.35, z + 1.15)])
    p.cyl((bx + 3.6, -1.45, z), (bx + 3.6, -1.45, z + 1.15), .09, "wood", "#7a4a2c", 9)
    for x, y in ((1.6, -4.1), (4.2, -4.1)):                # the funnels lean back; one smokes a little cloud
        q = Part()
        q.lathe([(.78, 0), (.78, 1.5)], "gloss", rood, 24, (0, 0, 0))
        q.lathe([(.785, 1.5), (.785, 1.95)], "gloss", WHITE, 24, (0, 0, 0))
        q.lathe([(.78, 1.95), (.80, 2.6), (.70, 2.62), (.68, 2.2), (0, 2.2)], "gloss", "#1f2a36", 24, (0, 0, 0))
        p.put(q, [(x, y, z)], R=roty(.12))
    for k, (dx, dz, r) in enumerate(((.55, 3.1, .34), (.95, 3.6, .46), (1.5, 4.05, .38), (1.25, 4.4, .30))):
        ell(p, (4.2 + dx, -4.1, z + dz), (r * 1.2, r, r), rgb("#ffffff", .8), "glowpaint", 14, 9)
    p.cyl((6.2, -2.0, z), (6.2, -2.0, z + 5.2), .06, "gloss", WHITE, 8)                 # a mast with little flags to the bridge
    a_, b_ = np.array([6.2, -2.0, z + 5.0]), np.array([bx + 2.2, by + 1.9, z + 3.0])
    p.pipe([a_, (a_ + b_) / 2 - [0, 0, .35], b_], .015, "fabric", WHITE, 4)
    for k in range(9):
        t = (k + .5) / 9
        c = a_ + (b_ - a_) * t - [0, 0, .35 * 4 * t * (1 - t) + .02]
        upright(p, np.array([(c[0] - .18, c[2]), (c[0], c[2] - .42), (c[0] + .18, c[2])]), (), c[1], .012, "fabric", ("#e8362f", "#ffd23f", "#3f8fd8", "#4fb86a")[k % 4])
    ligstoel(p, -6.0, -1.8, z + .06, .3, "#3f8fd8")
    ligstoel(p, .6, -1.5, z + .06, -.2, "#e8573a")
    g.doos(-w / 2 + .9, w / 2 - .9, -d, 0, z + .06)
    g.doos(-w / 2, w / 2, -d + .6, -1., z + .06)
    g.doos(bx - 2.2, bx + 2.2, by - 1.9, by + 1.9, z + 2.8)
    for x in (1.6, 4.2):
        g.doos(x - .75, x + .9, -4.9, -3.3, z + 2.3)
    g.lamp(0, 1.0, 2.8, 300., "#fff0d8")
    g.plek["Toeter"] = (4.4, -4.1, z + 2.7)
    return g.klaar()


def langs_punten(o, stap):
    """Points along an outline with the way out there."""
    o = np.asarray(o, float)
    n, e = normalen(o, True)
    uit = []
    L = np.linalg.norm(np.roll(o, -1, 0) - o, axis=1)
    s, t = np.concatenate([[0], np.cumsum(L)]), stap / 2
    while t < s[-1]:
        i = min(len(o) - 1, int(np.searchsorted(s, t, "right")) - 1)
        uit.append((o[i] + e[i] * (t - s[i]), n[i]))
        t += stap
    return uit


# ------------------------------------------------------------------ 6: a radio with an aerial
def konus(r, col):
    """The cone of a loudspeaker, for the game to move: its middle in 0,0,0, it looks along +y."""
    q = Part().lathe([(r * .96, .06), (r * .84, .0), (r * .34, -.30), (r * .30, -.30)], "rubber", "#2a2f36", 32, (0, 0, 0), 60)
    b = Part().lathe([(0, .10), (r * .16, .06), (r * .28, -.08), (r * .33, -.30)], "gloss", col, 28, (0, 0, 0), 70)
    p = Part()
    for a in (q, b):
        p.put(a, [(0, 0, 0)], R=np.array([[1., 0, 0], [0, 0, 1.], [0, -1., 0]]))
    return p


def balk2():
    w, d = 15.4, 7.4
    g = Gebouw("Balk2", w, d, 412)
    p, rng = g.p, g.rng
    H, top = 3.7, 12.6
    rood, chroom, don = "#e8573a", "#dfe5e8", "#2a3038"
    o = rond(blokvorm(w, d), [.9, .9, .5, .5], n=5)
    ing = pui(5, "RADIO", don, "#15191e", chroom, "#ffd23f", "#ffffff", "#ffd23f")
    zijr = raamvak("gloss", rood, 1.3, .9, 2.6, soort="strak", lintel=None, sill=None, frame=chroom, kans=.6)
    dicht = blind("gloss", rood)

    def knop(q, b, h, r):
        """Big round buttons beside the door: a stripe of light over each."""
        slab(q, b, h, "gloss", rood)
        k = max(1, int(b / 1.25))
        for i in range(k):
            x = -b / 2 + b * (i + .5) / k
            q.cyl((x, -.05, 1.9), (x, .16, 1.9), .40, "gloss", chroom, 24)
            q.cyl((x, .16, 1.9), (x, .24, 1.9), .30, "gloss", ("#ffd23f", "#4fc0e0", "#4fb86a", "#ff7fa8")[(i + int(b * 3)) % 4], 24)
            q.box(x - .3, x + .3, -.05, .04, 2.55, 2.66, "glow", rgb("#fff0b8", .5), .01)
    voor = lambda i, L: o[i][1] > -.1 and L > 5
    g.ring(o, 0, H, lambda i, L: [dicht] if L < 1 else [knop, (ing, 5.4), knop] if voor(i, L) else [dicht, zijr, dicht] if L > 5 else [dicht], soorten=1)
    # the face: two loudspeakers as high as two storeys, the deck between them
    q = Part()
    h, r = top - H, 2.05
    b = w - 1.8
    ux, uz = 4.55, 3.9
    ring = lambda x, z, rr, n=40: np.array([(x + rr * math.cos(a), z + rr * math.sin(a)) for a in np.linspace(0, 2 * PI, n + 1)[:-1]])
    slab(q, b, h, "gloss", rood, [ring(-ux, uz, r), ring(ux, uz, r), gat(-2.0, 2.0, 1.2, 4.0), gat(-2.05, 2.05, 5.6, 7.3)])
    for s in (-1, 1):
        x = s * ux
        for rr, wd, dk, yy, c in ((r + .02, .34, .5, .22, chroom), (r - .20, .14, .3, .04, don)):
            cc = ring(x, uz, rr, 44)
            lijn(q, np.vstack([cc, cc[:1]]), wd, dk, yy, "gloss", c)
        q.cyl((x, -.95, uz), (x, -.90, uz), r, "paint", "#14181c", 40)
        cc = ring(x, uz, r + .01, 40)
        q.sheet(np.array([[(u, y, v) for u, v in np.vstack([cc, cc[:1]])] for y in (-.95, -.05)]), "paint", "#1c2127", flip=False, two=True)
        for t in np.arange(8) * PI / 4 + .2:
            q.cyl((x + (r + .02) * math.cos(t), .2, uz + (r + .02) * math.sin(t)), (x + (r + .02) * math.cos(t), .26, uz + (r + .02) * math.sin(t)), .055, "steel", "#8f979d", 8)
        g.plek["Konus%d" % (s > 0)] = (x, -.36, H + uz)
        for k in range(5):                                 # sliders under each of them
            u = x - 1.2 + k * .6
            q.box(u - .03, u + .03, -.02, .03, .35, 1.25, "paint", don, 0)
            q.box(u - .15, u + .15, .0, .12, .5 + .15 * ((k * 3 + (s > 0)) % 4), .66 + .15 * ((k * 3 + (s > 0)) % 4), "gloss", chroom, .02)
    # the deck: a wide window with two reels before it, somebody's living room behind
    ruit(q, -2.0, 2.0, 1.2, 4.0, -.30, "kamerbreed")
    cc = [(-2.05, 1.15), (2.05, 1.15), (2.05, 4.05), (-2.05, 4.05), (-2.05, 1.15)]
    lijn(q, cc, .2, .4, .12, "gloss", chroom)
    for s in (-1, 1):
        for k in range(6):
            a = k * PI / 3
            q.box(s * .95 + .24 * math.cos(a) - .07, s * .95 + .24 * math.cos(a) + .07, -.12, -.04, 2.7 + .24 * math.sin(a) - .07, 2.7 + .24 * math.sin(a) + .07, "gloss", WHITE, .01)
        cc = ring(s * .95, 2.7, .40, 24)
        lijn(q, np.vstack([cc, cc[:1]]), .09, .10, -.03, "gloss", WHITE)
    q.box(-1.75, 1.75, -.12, .0, 1.35, 1.95, "gloss", "#ffd23f", .02)
    for k in range(5):
        q.box(-1.5 + k * .62, -1.05 + k * .62, .0, .012, 1.52, 1.78, "gloss", ("#e8362f", "#ff9a2e", "#4fb86a", "#3f8fd8", "#8a5fd0")[k], 0)
    # the dial: a band of light with a needle, a rail and a balcony before it
    q.box(-2.05, 2.05, -.4, -.3, 5.6, 7.3, "glowpaint", rgb("#ffeeb8", .35), 0)
    for k in range(21):
        x = -1.9 + k * .19
        q.box(x - .012, x + .012, -.3, -.285, 6.9 - (.35 if k % 5 == 0 else .2), 6.9, "paint", don, 0)
    q.box(.52, .58, -.3, -.26, 5.7, 7.2, "gloss", "#e8362f", 0)
    lijn(q, [(-2.1, 5.55), (2.1, 5.55), (2.1, 7.35), (-2.1, 7.35), (-2.1, 5.55)], .18, .4, .12, "gloss", chroom)
    for s in (-1, 1):                                      # and two windows above each loudspeaker
        for u in (-1.1, 1.1):
            x = s * ux + u
            q.box(x - .75, x + .75, -.05, .05, 6.75, 8.05, "gloss", chroom, .03)
            ruit(q, x - .65, x + .65, 6.85, 7.95, .055)
    zet(p, bak(q), [(0, 0, H)], 0., 0., rng)
    # its round corners, sides and back
    kant = lambda i, L: None if voor(i, L) else [zijr] * max(1, int(L / 2.6)) if L > 2 else [dicht]
    for e in range(3):
        g.ring(o, H + e * h / 3, h / 3, kant)
    p.plate(o, (), top, .1, "gloss", tone(rood, .8))
    strook(p, o, [(0, -.35), (.12, -.30), (.14, -.05), (.05, .10), (-.35, .10)], "gloss", chroom, z=top)
    # the handle: a bridge of chrome from end to end; the aerial, half pulled out
    for s in (-1, 1):
        p.box(s * 6.2 - .4, s * 6.2 + .4, -4.2, -3.2, top, top + 2.2, "gloss", don, .08)
    p.sweep(curve([(-6.2, -3.7, top + 2.0), (-5.6, -3.7, top + 2.55), (0, -3.7, top + 2.75), (5.6, -3.7, top + 2.55), (6.2, -3.7, top + 2.0)], 30), rrect(-.34, .34, -.16, .16, .10, 3), "gloss", chroom, up=(0, 0, 1))
    A, B = np.array([6.0, -6.3, top + .1]), np.array([10.2 - 3.0, -6.3, top + 9.0])
    for a, c, rr in ((0, .4, .12), (.38, .72, .085), (.70, 1., .055)):
        p.cyl(A + (B - A) * a, A + (B - A) * c, rr, "steel", "#eef2f4", 10)
    p.ball(B, .17, "glow", rgb("#ff5a4a", .4), 12, 8)
    ligstoel(p, -2.5, -1.4, top + .1, .4, "#ffd23f")
    p.put(parasol("#2f8fd0", "#ffffff", 1.2, 2.2), [(-.9, -1.6, top + .1)])
    g.doos(-w / 2, w / 2, -d, 0, top + .1)
    for s in (-1, 1):
        g.doos(s * 6.2 - .4, s * 6.2 + .4, -4.2, -3.2, top + 2.2)
    g.lamp(0, 1.0, 2.8, 300., "#fff0d8")
    g.lamp(0, .9, H + 6.4, 160., "#ffeeb8")
    return g.klaar()


def losse():
    return [("Konus", konus(1.86, "#ffd23f"))]


def lijst():
    return [("Smal1", smal1), ("Smal2", smal2), ("Smal3", smal3), ("Smal4", smal4), ("Balk1", balk1), ("Balk2", balk2), ("LosKonus", losse)]
