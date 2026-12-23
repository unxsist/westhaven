"""At the water: wooden boathouses for the old cove, with a slipway, and a boathouse with three round roofs for the new city.
Their front looks at the water, which lies one metre below the floor."""
from bouw import *
from berg import sloep, WIT, ROOM, boogdeur, dorpje
from huizen_ import kleren


def planken(p, x0, x1, z0, z1, y, col, rng, b=.21, dik=.05, gaten=(), kap=None):
    """Upright boards from x0 to x1 on the plane y; kap(x): the height of their top."""
    n = max(1, int(round((x1 - x0) / b)))
    for k in range(n):
        a, c = x0 + (x1 - x0) * k / n, x0 + (x1 - x0) * (k + 1) / n
        m = (a + c) / 2
        top = kap(m) if kap else z1
        stuk = [(z0, top)]
        for g0, g1, h0, h1 in gaten:
            if g0 - .02 < m < g1 + .02:
                stuk = [q for s in stuk for q in ((s[0], min(s[1], h0)), (max(s[0], h1), s[1])) if q[1] - q[0] > .03]
        t = tone(col, 1. + .10 * math.sin(k * 2.7) + .05 * (k % 3 - 1))
        for s0, s1 in stuk:
            p.box(a + .008, c - .008, y - dik, y + .012 * (k % 2), s0, s1, "wood", t, 0)


def raampje(p, x, z, b, h, y, rng, frame=WIT):
    """A small window on a wall of boards, with a room behind it."""
    q = Part()
    ruit(q, -b / 2, b / 2, 0, h, .0)
    achterglas(q, -b / 2, b / 2, 0, h, .0, rng, 1.)
    for a in ((-b / 2 - .10, -b / 2 + .02, -.08, h + .08), (b / 2 - .02, b / 2 + .10, -.08, h + .08), (-b / 2, b / 2, -.08, .03), (-b / 2, b / 2, h - .03, h + .08)):
        q.box(a[0], a[1], -.04, .12, a[2], a[3], "paint", frame, .01)
    q.box(-.02, .02, -.01, .05, 0, h, "paint", frame, 0)
    q.box(-b / 2, b / 2, -.01, .05, h * .55, h * .55 + .04, "paint", frame, 0)
    zet(p, q, [(x, y, z)], 0., 0., rng)


def boei(col="#e8362f", r=.30):
    q = Part()
    q.lathe([(r - .08, -.07), (r + .03, -.05), (r + .05, 0), (r + .03, .05), (r - .08, .07), (r - .12, 0), (r - .08, -.07)], "gloss", col, 24, hard=80)
    for k in range(4):
        a = k * PI / 2 + PI / 4
        q.box(r * math.cos(a) - .10, r * math.cos(a) + .10, r * math.sin(a) - .10, r * math.sin(a) + .10, -.085, .085, "gloss", WHITE, .02)
    return q


def meeuw(p, x, y, z, a=0., s=1.):
    q = Part()
    ell(q, (0, 0, .20), (.21, .10, .11), "#f6f4ee", "gloss", 14, 8)
    ell(q, (-.03, 0, .245), (.21, .105, .075), "#9aa6b0", "gloss", 12, 7)
    ell(q, (.17, 0, .36), (.075, .065, .07), "#f6f4ee", "gloss", 12, 7)
    q.cyl((.12, 0, .26), (.17, 0, .36), .055, "gloss", "#f6f4ee", 9)
    q.cyl((.23, 0, .355), (.33, 0, .335), .022, "gloss", "#ffb52e", 6, .006)
    for t in (-1, 1):
        q.ball((.205, t * .05, .385), .012, "gloss", "#1c1c20", 6, 4)
        q.cyl((0, t * .04, .12), (0, t * .04, 0), .012, "gloss", "#ffb52e", 5)
    q.cyl((-.18, 0, .22), (-.34, 0, .20), .05, "gloss", "#2f343a", 7, .02)
    p.put(q, [(x, y, z)], a, s)


def helling(g, x0, x1, y0, L, z1, rng):
    """A slipway of beams into the water, with rails: from the floor at y0 down to z1 at y0+L."""
    p = g.p
    a, b = np.array([y0, .0]), np.array([y0 + L, z1])
    n = int(L / .30)
    for k in range(n):
        t = (k + .5) / n
        y, z = a + (b - a) * t
        p.box(x0, x1, y - .12, y + .12, z - .14, z + .0, "wood", tone("#8f7355", 1. + .12 * math.sin(k * 1.9)), .012)
    m = (x0 + x1) / 2
    for s in (-1, 1):
        p.sweep([(m + s * .62, a[0], a[1] + .05), (m + s * .62, b[0], b[1] + .05)], rect(-.05, .05, -.05, .05), "steel", "#8c969c")
        p.sweep([((x0 if s < 0 else x1), a[0], a[1] - .22), ((x0 if s < 0 else x1), b[0], b[1] - .22)], rect(-.12, .12, -.16, .16), "wood", "#6f5840")
        for t in (.35, .72):
            y, z = a + (b - a) * t
            p.cyl((x0 if s < 0 else x1, y, z - 2.6), (x0 if s < 0 else x1, y, z + .05), .13, "wood", "#5f4a36", 9)
    k = 6
    for i in range(k):
        g.doos(x0, x1, y0 + L * i / k, y0 + L * (i + 1) / k + .02, z1 * (i + .5) / k, 0, True)


def leien(p, A, C, B, weg, col, rng, k=11, m=7):
    """A roof of slates: k courses from the eave A up to the ridge C, along to B; every course lies over the one below it, in patches of slightly other colour."""
    A, C, B = (np.array(v, float) for v in (A, C, B))
    v = rgb(col)[:3]
    mat = "leisteen" if max(v) - min(v) < .12 else "wood"   # the slate of the game has its own grey; a coloured roof is of painted shingles
    op, langs = (C - A) / k, (B - A) / m
    n = unit(np.cross(op, langs))
    if np.dot(n, A - weg) < 0:
        n = -n
    for i in range(k):
        for j in range(m):
            c = tone(col, 1. + .16 * (rng.random() - .5))
            q = A + op * i + langs * j
            u, v_ = q + n * .055, q + op * 1.02 + n * .012
            vlak(p, np.array([u, u + langs, v_ + langs, v_]), weg, mat, c)
            vlak(p, np.array([q - n * .02, q + langs - n * .02, u + langs, u]), q + op + n * .02, mat, tone(c, .7))


def bootshuis(naam, w, d, seed, col, bootcol, dubbel=False, dakcol="#cfd8dc"):
    g = Gebouw(naam, w, d, seed)
    g.voet = None
    p, rng = g.p, g.rng
    H = 3.1
    B = w if not dubbel else 5.0                           # the hall; beside it a porch
    x0, x1 = -w / 2, -w / 2 + B
    m = (x0 + x1) / 2
    nok = H + B * .52
    kap = lambda x: H + (nok - H) * (1 - abs(x - m) / (B / 2))
    # piles and a wall of stone under the floor
    p.box(-w / 2 + .15, w / 2 - .15, -d + .1, -2.4, -DIEP, -.18, "blok", "#a89d8b", 0)
    for x in np.linspace(-w / 2 + .3, w / 2 - .3, 4 if not dubbel else 5):
        for y in (-.35, -1.9):
            p.cyl((x, y, -DIEP), (x, y, -.12), .15, "wood", "#6a543e", 10)
            p.lathe([(.158, 0), (.158, .35)], "wood", "#4f6a4a", 10, (x, y, -1.5))      # weed where the tide comes
    p.box(-w / 2, w / 2, -d, .0, -.20, -.06, "wood", "#6a543e", 0)
    n = int(d / .24)
    for k in range(n):
        y = -d + d * k / n
        p.box(-w / 2, w / 2, y + .008, y + d / n - .008, -.06, .0, "wood", tone("#a5845c", 1. + .09 * math.sin(k * 2.3)), 0)
    # the hall: front with a wide opening, sides, back
    b = min(B - 1.1, 3.3) / 2
    planken(p, x0, x1, 0, 0, 0, col, rng, gaten=[(m - b, m + b, 0, 2.75)], kap=kap)
    planken(p, -x1, -x0, 0, 0, 0, col, rng, kap=lambda x: H + (nok - H) * (1 - abs(x + m) / (B / 2))) if False else None
    q = Part()
    planken(q, -B / 2, B / 2, 0, 0, 0, col, rng, kap=lambda x: H + (nok - H) * (1 - abs(x) / (B / 2)))
    raampje(q, 0, 1.2, 1.2, 1.1, .02, rng)
    p.put(bak(q), [(m, -d, 0)], PI)
    for s in (-1, 1):
        q = Part()
        planken(q, -d / 2, d / 2, 0, H, 0, col, rng)
        for u in (-d * .25, d * .22):
            raampje(q, u, 1.25, 1.0, 1.0, .02, rng)
        q.box(-d / 2, d / 2, -.02, .06, 0, .22, "wood", tone(col, .7), 0)
        p.put(bak(q), [(m + s * B / 2, -d / 2, 0)], -s * PI / 2)
        for y in (0, -d):
            p.box(m + s * B / 2 - .09, m + s * B / 2 + .09, y - .09, y + .09, 0, H, "paint", WIT, .012)
    # inside: warm boards, a lamp, shelves, the boat on the slipway
    p.box(x0 + .10, x1 - .10, -d + .10, -d + .16, 0, H, "wood", "#c89a68", 0)
    for x in (x0 + .08, x1 - .13):
        p.box(x, x + .05, -d + .1, -.1, 0, H, "wood", "#b98a58", 0)
    for y in np.arange(-d + 1.5, -.4, 2.1):
        p.box(x0 + .1, x1 - .1, y - .07, y + .07, H - .1, H + .08, "wood", "#7a5a3a", 0)
        for s in (-1, 1):
            p.sweep([(m + s * (B / 2 - .2), y, H), (m, y, nok - .22)], rect(-.05, .05, -.07, .07), "wood", "#7a5a3a")
    ell(p, (m, -2.2, H - .35), (.17, .17, .11), rgb("#ffe0a0"), "glow", 12, 7)
    p.cyl((m, -2.2, H - .25), (m, -2.2, H), .012, "paint", IRON, 5)
    for z in (1.1, 1.75):
        p.box(x0 + .13, x0 + .55, -d + .4, -d + 3.4, z, z + .05, "wood", "#a8703c", 0)
        for k in range(6):
            c = ("#e8362f", "#ffc52e", "#2f8fd0", "#4fb86a", "#ffffff", "#ff8a3d")[k]
            p.lathe([(0, 0), (.13, 0), (.13, .26), (.10, .30), (0, .30)], "gloss", c, 12, (x0 + .34, -d + .65 + k * .5, z + .05))
    for k in range(3):                                     # oars against the wall
        p.cyl((x1 - .2, -d + 1.0 + k * .25, .05), (x1 - .16, -d + 1.1 + k * .25, 2.6), .025, "wood", "#d8a86a", 6)
        p.box(x1 - .20, x1 - .14, -d + 1.0 + k * .25, -d + 1.2 + k * .25, 2.4, 2.95, "gloss", ("#e8362f", "#2f8fd0", "#ffc52e")[k], .01)
    L = 3.9 if B < 5.5 else 4.4
    p.put(sloep(bootcol, WIT), [(m, -2.6, .10)], PI / 2, L / 4.4)
    # doors, open, with crosses on them
    for s in (-1, 1):
        q = Part()
        q.box(0, b, -.035, .035, .05, 2.7, "wood", tone(col, .82), .01)
        for a in ((.05, b - .05, .08, .24), (.05, b - .05, 2.5, 2.66), (.05, b - .05, 1.28, 1.42)):
            q.box(a[0], a[1], -.05, .05, a[2], a[3], "paint", WIT, .01)
        for (u0, z0), (u1, z1) in (((.1, .24), (b - .1, 1.28)), ((.1, 1.42), (b - .1, 2.5))):
            q.cyl((u0, 0, z0), (u1, 0, z1), .045, "paint", WIT, 6)
        p.put(q, [(m + s * b, .05, 0)], (.35 if s > 0 else PI - .35))
    p.box(m - b - .12, m + b + .12, -.02, .09, 2.75, 2.93, "paint", WIT, .012)
    for s in (-1, 1):
        p.box(m + s * b - .07, m + s * b + .07, -.02, .09, 0, 2.8, "paint", WIT, .012)
    raampje(p, m, H + .15, .8, .85, .03, rng)
    # the roof: planks with a red edge, a ridge, a gull
    for s in (-1, 1):
        A, C = np.array([m + s * (B / 2 + .35), H - .36 * (nok - H) / (B / 2)]), np.array([m, nok + .05])
        nn = unit(np.array([-(C - A)[1], (C - A)[0]])) * (1 if s > 0 else -1)
        if nn[1] < 0:
            nn = -nn
        P = np.array([(A[0], .45, A[1]), (C[0], .45, C[1]), (C[0], -d - .3, C[1]), (A[0], -d - .3, A[1])])
        P[:, [0, 2]] += nn * .09
        leien(p, P[0], P[1], P[3], np.array([m, -d / 2, H]), dakcol, rng)
        p.sweep([(A[0], -d / 2 + .075, A[1]), (C[0], -d / 2 + .075, C[1])], rect(-(d + .75) / 2, (d + .75) / 2, -.06, .06), "wood", "#8a6a4a", up=(nn[0], 0, nn[1]), hard=20)
        for y in (.47, -d - .32):
            p.sweep([(A[0], y, A[1]), (C[0], y, C[1] + .05)], rect(-.04, .04, -.12, .12), "paint", WIT, up=(0, 1, 0)) if False else p.sweep([(A[0], y, A[1] + .02), (C[0], y, C[1] + .04)], rect(-.035, .035, -.13, .13), "paint", WIT, up=(0, 1, 0))
    p.cyl((m, .48, nok + .14), (m, -d - .33, nok + .14), .10, "leisteen", tone(dakcol, .8), 8)
    meeuw(p, m, -.7, nok + .22, .6, 1.25)
    if dubbel:
        meeuw(p, m, -4.4, nok + .22, 2.4, 1.2)
    # what hangs on the front
    ring = boei()
    p.put(ring, [(m - b - .42, .12, 1.75)] if B > 4 else [(m - b - .35, .12, 1.8)], R=STAND)
    p.pipe(curve([(m + b + .30, .06, 2.4), (m + b + .20, .1, 1.7), (m + b + .38, .12, 1.35), (m + b + .52, .1, 1.7), (m + b + .42, .06, 2.4)], 16), .03, "fabric", "#d9c49a", 6)
    for k, c in enumerate(("#ff8a3d", "#ffd23f", "#e8362f")):
        ell(p, (m + b + .26 + k * .16, .15, 2.35 - .22 * (k % 2)), (.10, .10, .14), c, "gloss", 12, 7)
    p.pipe(curve([(m, .02, nok - .55), (m, .35, nok - .40), (m, .55, nok - .62)], 8), .02, "paint", IRON, 6)
    p.lathe([(0, -.34), (.10, -.34), (.15, -.06), (.05, .04), (0, .1)], "glow", rgb("#ffdf9f"), 8, (m, .55, nok - .66), hard=20)
    p.lathe([(.05, .04), (.18, -.05), (.18, -.03), (.02, .14)], "paint", IRON, 8, (m, .55, nok - .66), hard=20)
    g.lamp(m, .7, nok - .9, 170.)
    g.lamp(m, -2.2, H - .5, 200.)
    helling(g, m - 1.15, m + 1.15, -.1, 5.0, -2.05, rng)
    if dubbel:
        # the porch: a low roof on posts, a bench, a net with floats, a jetty with a ladder
        a, c = x1, w / 2
        planken(p, a, c, 0, 2.7, -d * .45, tone(col, 1.15), rng, gaten=[(a + 1.0, a + 2.0, 0, 2.2)])
        p.box(a + 1.0, a + 2.0, -d * .45 - .14, -d * .45 - .08, 0, 2.2, "gloss", bootcol, .01)
        p.box(a, c - .05, -d, -d * .45 - .05, 0, 2.38, "wood", tone(col, 1.05), 0)
        for y in (-.1, -d * .22):
            p.box(c - .16, c - .02, y - .07, y + .07, 0, 2.55, "paint", WIT, .012)
        P = np.array([(a - .02, .35, 2.95), (c + .0, .35, 2.45), (c + .0, -d - .2, 2.45), (a - .02, -d - .2, 2.95)]) + [0, 0, .10]
        leien(p, P[1], P[0], P[2], np.array([a, -d / 2, 0]), dakcol, rng)
        p.sweep([(a, -d / 2 + .07, 2.95), (c, -d / 2 + .07, 2.45)], rect(-(d + .55) / 2, (d + .55) / 2, -.05, .05), "wood", "#8a6a4a", up=(0, 0, 1), hard=20)
        p.box(a + .3, c - .4, -d * .45 + .05, -d * .45 + .5, .42, .48, "wood", bootcol, .01) if False else None
        p.box(a + 2.1, c - .1, -d * .45 + .05, -d * .45 + .5, .42, .48, "wood", "#c89a5e", .01)
        for k in range(3):
            p.lathe([(0, 0), (.24, 0), (.27, .30), (.20, .34), (0, .30)], "wood", ("#a8703c", "#8a5a34", "#c89a5e")[k], 12, (c - .5, -1.0 - k * .6, 0))
            ell(p, (c - .5, -1.0 - k * .6, .36), (.2, .2, .1), ("#5a8a9a", "#c8573a", "#d9c49a")[k], "fabric", 12, 6)
        leuning(p, [(c - .08, -.2), (c - .08, -d * .45)], 0, .9, "#e9e4d8", stap=.3)
        kat(p, a + 2.5, -d * .45 + .28, .48, "#e8923a", 1.2)
        g.doos(a, c, -d, -d * .45, 2.7)
        g.doos(a, c, -d, .35, 2.75, 2.35)
        g.lamp(a + 1.4, -1.6, 2.2, 140.)
    g.doos(x0, x0 + .2, -d, 0, H)
    g.doos(x1 - .2, x1, -d, 0, H)
    g.doos(x0, x1, -d, -d + .2, H)
    g.doos(x0, m - b, -.15, .1, H)
    g.doos(m + b, x1, -.15, .1, H)
    g.doos(x0, x1, -d, .1, H + .3, 2.75)
    g.doos(m - B * .28, m + B * .28, -d, .3, H + (nok - H) * .55, H)
    g.doos(m - .35, m + .35, -d, .3, nok, H)
    g.doos(m - .75, m + .75, -2.6 - L / 2 + .1, -2.6 + L / 2 - .1, .85)
    g.doos(-w / 2, w / 2, -d, 0, 0, -.5, True)
    g.deuren = [(m, -.1, 0., 0.)]
    return g.klaar()


def botenhuis():
    """Three round roofs of glass and wood side by side, each with a boat under it, on a deck over the water."""
    w, d = 21., 14.
    g = Gebouw("Botenhuis", w, d, 303)
    g.voet = None
    p, rng = g.p, g.rng
    B = w / 3
    H, R = 2.6, B / 2
    wit, hout = "#f4f6f4", "#c98f56"
    p.box(-w / 2 + .1, w / 2 - .1, -d + .1, -2.6, -DIEP, -.22, "concrete", "#b5b8b4", 0)
    for x in np.linspace(-w / 2 + .5, w / 2 - .5, 7):
        for y in (-.4, -2.1):
            p.cyl((x, y, -DIEP), (x, y, -.2), .20, "concrete", "#b5b8b4", 12)
    p.box(-w / 2, w / 2, -d, 0, -.24, -.05, "paint", wit, .01)
    p.box(-w / 2, w / 2, -d, 0, -.05, 0, "teak", WHITE, 0)
    t = np.linspace(PI, 0, 21)
    hh = R * .80
    for j in range(3):
        m = -w / 2 + B * (j + .5)
        acc = ("#e8573a", "#2f9fc8", "#ffc52e")[j]
        boog_ = np.array([(m + R * math.cos(a), H + hh * math.sin(a)) for a in t])
        # the vault: white outside, wood inside, ribs
        P = np.array([[(x, .8, z), (x, -d - .2, z)] for x, z in boog_])
        p.sheet(P + [0, 0, .12], "gloss", wit, flip=True)
        p.sheet(P, "wood", hout, flip=False)
        for y in np.arange(-d + .4, .6, 1.7):
            p.sweep([(x, y, z - .08) for x, z in boog_], rect(-.07, .07, -.10, .10), "wood", tone(hout, .8), up=(0, 1, 0))
        for y in (.80, -d - .2):
            p.sweep([(x, y, z + .06) for x, z in boog_], rect(-.09, .09, -.14, .14), "gloss", acc if y > 0 else wit, up=(0, 1, 0))
        # a round window in the front, above the opening, with bars
        q = Part()
        hoog = np.array([(m + (R - .25) * math.cos(a), H + (hh - .2) * math.sin(a)) for a in t])
        o = np.vstack([hoog, [(m + R - .25, H + .02), (m - R + .25, H + .02)]])
        for y in (-.42,):
            s_ = Part()
            s_.plate(np.vstack([hoog])[::-1] if False else hoog, (), .0, .03, "darkglass", rgb("#9fd0de"))
            for mat, l in s_.mats.items():
                for c in l:
                    V = c[0]
                    N = np.column_stack([V[:, 0], V[:, 2] + y, V[:, 1]])
                    p.add(mat, N, c[1][:, ::-1], None, None, c[4][0, 0] if c[4].ndim == 3 else c[4][0])
        for k in range(1, 6):
            a = PI * k / 6
            p.sweep([(m, -.40, H + .05), (m + (R - .2) * math.cos(a), -.40, H + (hh - .15) * math.sin(a))], rect(-.035, .035, -.05, .05), "gloss", wit, up=(0, 1, 0))
        p.box(m - R, m + R, -.55, -.25, H - .14, H + .12, "gloss", wit, .02)
        looplicht(p, [(x, .92, z + .06) for x, z in boog_[1:-1]], .07, ("#ffe9b8", "#a8ecff"), 6, j)
        # the boat inside
        if j == 0:
            p.put(sloep("#e8573a", wit), [(m, -4.2, .28)], PI / 2, 1.25)
        elif j == 1:                                       # a little sailing boat, its mast laid down
            p.put(sloep("#2f9fc8", wit), [(m, -4.6, .28)], PI / 2, 1.45)
            p.cyl((m, -8.6, 1.9), (m, -.9, 2.1), .06, "gloss", wit, 8)
            p.sheet([[(m + .05 * math.sin(u * 9) + s * .16, -8.2 + u * 6.4, 1.95 - .30 * s * s + .2 * u) for u in np.linspace(0, 1, 14)] for s in (-1, 0, 1)], "fabric", "#ffd23f", two=True)
        else:                                              # canoes and boards on racks
            for k, c in enumerate(("#ffc52e", "#4fb86a", "#e85fa8")):
                q = sloep(c, wit)
                p.put(q, [(m - 1.5 + k * 1.5, -4.0, .35 + .0)], PI / 2, np.array([[1.05, .52, .55]]))
        for y in (-5.8, -2.6):
            p.box(m - 1.0, m + 1.0, y - .09, y + .09, 0, .34, "wood", "#8a5a34", .01)
        for x in (m - R + .5, m + R - .5):
            p.put(boei(acc), [(x, -.22, 1.7)], R=STAND)
        ell(p, (m, -4.5, H + hh - .5), (.35, .35, .10), rgb("#fff0d0"), "glow", 14, 7)
        g.lamp(m, -3.5, H + 1.2, 260., "#fff0d0")
        g.doos(m - R * .9, m + R * .9, -d, .8, H + hh * .55, H + .1)
        g.doos(m - R * .55, m + R * .55, -d, .8, H + hh + .1, H + .1)
        g.doos(m - .8, m + .8, -7.0, -1.6, 1.2)
        helling(g, m - 1.2, m + 1.2, -.1, 5.0, -2.05, rng)
    for k in range(4):                                     # the walls between, on slender piers
        x = -w / 2 + B * k
        x_ = min(max(x, -w / 2 + .15), w / 2 - .15)
        p.box(x_ - .12, x_ + .12, -d, -.1, 0, .9, "gloss", wit, .02)
        for y in np.arange(-d + .2, 0, 1.7):
            p.box(x_ - .09, x_ + .09, y - .09, y + .09, .9, H, "wood", hout, .01)
        p.box(x_ - .03, x_ + .03, -d + .2, -.2, .9, H, "darkglass", rgb("#9fd0de"), 0)
        p.box(x_ - .16, x_ + .16, -d - .1, .7, H - .12, H + .14, "gloss", wit, .02)
        g.doos(x_ - .15, x_ + .15, -d, 0, H + .2)
    # the back: boards with round windows
    q = Part()
    planken(q, -w / 2, w / 2, 0, H, 0, hout, rng, .3)
    for j in range(3):
        m = -w / 2 + B * (j + .5)
        boog_ = np.array([(m + (R - .02) * math.cos(a), H + (hh - .02) * math.sin(a)) for a in t])
        s_ = Part()
        s_.plate(boog_, [circle(m, H + .95, .75, 24)[::-1]], 0., .08, "wood", hout)
        for mat, l in s_.mats.items():
            for c in l:
                V = c[0]
                q.add(mat, np.column_stack([V[:, 0], V[:, 2], V[:, 1]]), c[1][:, ::-1], None, None, c[4][0, 0] if c[4].ndim == 3 else c[4][0])
        q.quad((m, -.03, H + .95), RIGHT, UP, 1.5, 1.5, "kamer", (0, 0, 1, 1), rgb(WHITE, .3 + .2 * j))
        q.pipe([(m + .75 * math.cos(a), .02, H + .95 + .75 * math.sin(a)) for a in np.linspace(0, 2 * PI, 25)[:-1]], .07, "gloss", wit, 7, loop=True)
    p.put(bak(q), [(0, -d, 0)], PI)
    g.doos(-w / 2, w / 2, -d, -d + .25, H)
    g.doos(-w / 2, w / 2, -d, 0, 0, -.5, True)
    meeuw(p, -w / 2 + B, -.2, H + .14, 1.9, 1.3)
    meeuw(p, w / 2 - B * .5, -3.0, H + hh + .12, .4, 1.3)
    g.deuren = [(0., -.1, 0., 0.)]
    return g.klaar()


def lijst():
    return [("Bootshuis1", lambda: bootshuis("Bootshuis1", 6., 9., 311, "#a8402f", "#2f7fb0")),
            ("Bootshuis2", lambda: bootshuis("Bootshuis2", 8., 11., 312, "#3f7f8a", "#e8a02e", True)),
            ("Botenhuis", botenhuis)]
