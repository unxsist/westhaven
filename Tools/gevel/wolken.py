"""More for the new city: a tower like a pencil, a pair of towers holding hands, toy blocks piled up, a crystal, a music house
with headphones on; and for the working streets a garage with a car on its lift and a warehouse with a saw-tooth roof."""
from bouw import *
from torens import lobby
from oever import liftbaan

WIT = "#f7f5ef"


def zeshoek(r, m=(0, 0)):
    """Six sides, one of them flat to the front; clockwise from the front left."""
    a = np.array([120, 60, 0, -60, -120, 180]) * PI / 180
    return np.column_stack([m[0] + r * np.cos(a), m[1] + r * np.sin(a)])


def potlood():
    """A pencil of eighty-eight metres: yellow sides, a tip of bare wood, a red point that shines at night. It stands in its own shavings."""
    w = d = 20.4
    g = Gebouw("Potlood", w, d, 801)
    p, rng = g.p, g.rng
    m = np.array([0, -d / 2])
    R = w / 2 - .2
    r = R * math.cos(PI / 6)
    m = np.array([0, -r - .3])
    H, S, n = 5.0, 3.4, 16
    geel, oranje, hout, rood = "#ffc52e", "#f49a1e", "#e8c08a", "#e8362f"
    o = zeshoek(R, m)
    g.ring(o, 0, H, lambda i, L: [lobby("HET POTLOOD", "#8a4a1e", 2.2)] if i == 0 else [glasvak("#8a4a1e", oranje, "kantoor", n=2, band=.5)] * 3)
    strook(p, o, [(0, -.3), (.5, -.26), (.5, .16), (0, .2)], "gloss", WIT, z=H)
    # the sides: vertical ribs of yellow with glass between them; every second floor a balcony with flowers
    rib = glasvak(geel, geel, "kantoor", n=2, vinuit=.34, band=.95)
    bal = loggia("stuc", geel, 1.3, "#8a4a1e", "glas", "#ffe9a8", vol=.7, dicht=.22, plafond=WHITE, uit=0.)
    z = H + .2
    for e in range(n):
        g.ring(o, z + S * e, S, lambda i, L: [rib, (bal if (e + i) % 3 == 0 else rib), rib])
    top = z + S * n
    for x, y in o:                                          # the rounded edges of the wood
        p.cyl((x, y, H), (x, y, top + .4), .34, "gloss", oranje, 12)
    # gold print, as on a real one
    for k, (zz, t) in enumerate(((14., "HB"), (22., "2"))):
        words(p, t, 0, .42, zz, 3.2 if k == 0 else 2.6, "#fff2c0", .18)
    for i in (2, 4):
        q = Part()
        words(q, "HB", 0, .42, 14., 3.0, "#fff2c0", .18)
        a, b = o[i], o[(i + 1) % 6]
        c = (a + b) / 2
        p.put(q, [(*c, 0)], math.atan2(b[1] - a[1], b[0] - a[0]))
    # the cut: scallops where the paint ends, then the cone of wood in rings, a deck round it
    hk = 21.
    N = 72
    A = np.linspace(0, 2 * PI, N + 1)
    def rand(t):                                            # the outline of the hexagon at an angle
        k = (t - PI / 6) % (PI / 3) - PI / 6
        return R * math.cos(PI / 6) / math.cos(k - 0.) if True else R
    hoek = lambda t: r / math.cos(((t - PI / 2 + PI / 6) % (PI / 3)) - PI / 6)
    P = np.array([[(m[0] + hoek(t) * math.cos(t), m[1] + hoek(t) * math.sin(t), top + .02), (m[0] + (r * .985) * math.cos(t), m[1] + (r * .985) * math.sin(t), top + .4 + 3.2 * (hoek(t) - r) / (R - r))] for t in A])
    p.sheet(P, "gloss", geel, None, two=True)
    rk = lambda u: (r * .985) * (1 - u) + .0
    for k in range(14):
        u0, u1 = k / 20, (k + 1) / 20
        p.lathe([(rk(u0), hk * u0), (rk(u1), hk * u1)], "wood", tone(hout, 1. + .05 * (k % 2)), 48, (*m, top + .2), 70)
        if k > 1 and k % 2 == 0 and k < 12:                 # round windows in the wood
            for a in np.arange(8) * PI / 4 + (PI / 8) * ((k // 2) % 2):
                u = (u0 + u1) / 2
                c = (m[0] + (rk(u) + .02) * math.cos(a), m[1] + (rk(u) + .02) * math.sin(a), top + .2 + hk * u)
                q = Part()
                q.quad((0, .05, 0), RIGHT, UP, 1.1, 1.1, "kamer", (0, 0, 1, 1), rgb(WHITE, float(rng.random())))
                c_ = circle(0, 0, .56, 20)
                lijn(q, np.vstack([c_, c_[:1]]), .16, .14, .12, "paint", WIT)
                p.put(q, [c], R=rotz(a - PI / 2) @ rotx(math.atan2(r, hk)))
    p.lathe([(rk(.7) + .02, hk * .7), (rk(.7) + .05, hk * .7 + .1), (rk(.93), hk * .93), (.32, hk * .985), (0, hk)], "glowpaint", rgb(rood, .55), 36, (*m, top + .2), 40)
    # shavings on the pavement: curls of wood with a yellow edge, to sit on
    for x, a, s in ((-6.8, .4, 1.), (6.4, -.5, 1.15)):
        q = Part()
        t = np.linspace(.0, 1.7 * PI, 26)
        for k, (b0, b1, c) in enumerate(((0, .62, hout), (.62, .78, geel))):
            Q = np.array([[((.30 + .10 * u) * math.cos(u) * (1 + b * .5), (.30 + .10 * u) * math.sin(u) * (1 + b * .5), b) for b in (b0, b1)] for u in t])
            q.sheet(Q, "wood" if k == 0 else "gloss", c, None, two=True)
        p.put(q, [(x, 1.3, 0)], a, s)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8")
    g.lamp(m[0], m[1], top + hk + 1., 900., "#ff5a4a", .6)
    c = R * .86
    g.doos(-R * .5, R * .5, m[1] - r, m[1] + r, top)
    g.doos(-c, c, m[1] - r * .55, m[1] + r * .55, top)
    g.doos(-R + .1, R - .1, m[1] - r * .16, m[1] + r * .16, top)
    for u in (.0, .25, .5, .75):
        q = rk(u) * .72
        g.doos(-q, q, m[1] - q, m[1] + q, top + .2 + hk * (u + .25), top + hk * u)
    return g.klaar()


def twee():
    """Two towers, father and child, that hold hands: three bridges between them, a pool in the lowest one, a face of light on each crown."""
    w, d = 40.0, 17.0
    g = Gebouw("Twee", w, d, 802)
    p, rng = g.p, g.rng
    H, S = 5.2, 3.45
    voet_ = rond(blokvorm(w, d), 1.8, n=4)
    kort = lambda L: L < 1.2
    fr = "#2f4a52"
    ijs = pui(14, "IJS", "#ff9ab8", "#a83f6a", "#ffffff", "#ff7fa8", "#fff6e6")
    koek = pui(16, "BAKKER", "#4fa8a0", "#235a56", "#ffffff", "#ffb84a", "#fff6e6")
    g.ring(voet_, 0, H, lambda i, L: [glasvak(fr, "#7fc4bc", "kantoor", n=1, band=.4)] if kort(L) else [(ijs, 8.), (lobby("DE TWEELING", fr, 2.4), 9.), (glasvak(fr, "#7fc4bc", "kantoor", n=2, band=.4), 3.6), (koek, 8.), glasvak(fr, "#7fc4bc", "kantoor", n=2, band=.4)] if o_voor(voet_, i) else [glasvak(fr, "#7fc4bc", "kantoor", n=2, band=.4)] * max(1, int(L / 3.4)))
    strook(p, voet_, [(0, -.3), (.6, -.26), (.6, .2), (-.1, .24)], "paint", WIT, z=H)
    p.plate(voet_, (), H + .1, .3, "teak", WHITE)
    glaswand(p, dij(voet_, .4), H + .2, 1.0, "#bfe6e0", closed=True)
    torens_ = ((-11.2, 14.4, 13.2, 19, "#d8765a", "#f7e2c8", "stuc"), (12.2, 11.6, 11.2, 13, "#4fb0a4", "#e8f4ee", "stuc"))
    tops = []
    for j, (cx, b, t, n, kl, li, mat) in enumerate(torens_):
        o = rond(rechthoek(cx - b / 2, cx + b / 2, -1.9, -1.9 - t), 2.2, n=5)
        lo = loggia(mat, kl, 1.4, fr, "glas", li, vol=.8, dicht=.12, plafond=li, uit=.35)
        ra = raamvak(mat, kl, 2.3, .35, 2.95, soort="strak", lintel=None, sill=None, frame=fr, kans=.6)
        rb = raamvak(mat, li, 2.3, .35, 2.95, soort="strak", lintel=None, sill=None, frame=fr, kans=.6)
        gl = glasvak(li, li, "kamer", n=1, band=.3, vinuit=.03)
        for e in range(n):
            z = H + .1 + S * e
            g.ring(o, z, S, lambda i, L: [gl] if kort(L) else [((lo, ra, rb)[(q * 2 + e + j) % 3]) for q in range(max(1, int(round(L / 3.4))))])
            strook(p, o, [(0, -.10), (.10, -.08), (.10, .08), (0, .10)], "paint", li, z=z)
        z = H + .1 + S * n
        strook(p, o, [(0, -.2), (.3, -.16), (.3, 1.05), (-.25, 1.05), (-.25, .0)], "paint", li, z=z)
        p.plate(o, (), z + .1, .3, "turf", "#8fc85a")
        for q in range(5):
            boompje(p, cx + rng.uniform(-b * .33, b * .33), -1.9 - t / 2 + rng.uniform(-t * .33, t * .1), z + .1, .95, 1.7, rng, LOOF[q % 3])
        # the crown: a happy face of light tubes that looks over the bay
        y = -1.55
        for s in (-1, 1):
            p.lathe([(0, 0), (.55, 0), (.55, .16), (0, .16)], "glow", rgb("#fff2c8", .6), 20, (cx + s * 1.9, y - .02, z - 1.9)) if False else p.cyl((cx + s * 1.9, y - .1, z - 1.6), (cx + s * 1.9, y + .12, z - 1.6), .55, "glow", rgb("#fff2c8", .6), 20)
        l = np.array([(cx + 2.9 * math.sin(a), y + .1, z - 2.4 - 1.7 * math.cos(a)) for a in np.linspace(-1.15, 1.15, 20)])
        p.pipe(l, .17, "glow", rgb("#fff2c8", .6), 9)
        p.cyl((cx, -1.9 - t / 2, z + .1), (cx, -1.9 - t / 2, z + (9. if j == 0 else 6.)), .12, "steel", "#cfd6da", 8)
        p.ball((cx, -1.9 - t / 2, z + (9.3 if j == 0 else 6.3)), .45, "glow", rgb("#ff6a5a", .5), 14, 8)
        tops.append((cx, b, t, z))
    # the bridges: tubes of glass with a floor of wood, like arms
    x0, x1 = torens_[0][0] + torens_[0][1] / 2 - .4, torens_[1][0] - torens_[1][1] / 2 + .4
    for k, (e, c) in enumerate(((4, "#ffc52e"), (8, "#ff7fa8"), (11, "#6fa8e8"))):
        z = H + .1 + S * e
        X = np.linspace(x0, x1, 15)
        for a in (-1, 1):
            p.sweep([(x, -7.4 + a * 1.9, z + .3 - .5 * math.sin(PI * (x - x0) / (x1 - x0))) for x in X], rect(-.12, .12, -.35, .25), "gloss", c, up=(0, 0, 1))
        P = np.array([[(x, -7.4 + v, z + .2 - .5 * math.sin(PI * (x - x0) / (x1 - x0))) for v in (-1.8, 1.8)] for x in X])
        p.sheet(P, "teak", WHITE, np.stack([P[:, :, 0], P[:, :, 1]], 2) / 2.4, two=True)
        for i in range(0, 15, 2):
            zz = z + .2 - .5 * math.sin(PI * (X[i] - x0) / (x1 - x0))
            p.pipe([(X[i], -7.4 + 1.9 * math.cos(a), zz + .3 + 2.5 * math.sin(a) ** .8) for a in np.linspace(.02, PI - .02, 13)], .08, "gloss", c, 7)
        for i in range(14):                                 # glass between the ribs
            za, zb = (z + .5 - .5 * math.sin(PI * (X[q] - x0) / (x1 - x0)) for q in (i, i + 1))
            A = np.linspace(.35, PI - .35, 9)
            Q = np.array([[(X[i + q], -7.4 + 1.85 * math.cos(a), (za, zb)[q] + 2.4 * math.sin(a) ** .8) for a in A] for q in (0, 1)])
            p.sheet(Q, "darkglass", rgb("#bfe6ee"), None, two=True)
        for i in range(1, 14, 3):
            q = X[i]
            zz = z + .2 - .5 * math.sin(PI * (q - x0) / (x1 - x0))
            if k == 0:
                continue
            mens(p, q, -6.4, zz + .4, rng, i % 2 == 0, 1.0)
    # the pool that hangs in the lowest arm is on the foot between them, with a slide and ducks
    p.box(-3.6, 5.4, -11.6, -3.6, H + .1, H + .85, "mosaic", "#bfe6ee", .05)
    p.box(-3.3, 5.1, -11.3, -3.9, H + .78, H + .82, "glow", rgb("#4fc8e4", .22), 0)
    for x, y, c in ((-1.6, -5.8, "#ff7fa8"), (2.8, -7.6, "#ffd23f"), (.6, -10., "#4fb86a")):
        p.lathe([(.5, 0), (.6, .1), (.5, .2), (.4, .1), (.5, 0)], "gloss", c, 20, (x, y, H + .8), 80)
    for x in (-2.8, 1.2, 5.0):
        p.put(parasol(("#e8452e", "#ffc52e", "#2f8fd0")[int(x) % 3], "#fff6e2", 1.2, 2.3), [(x, -2.2, H + .1)])
        p.put(chair("#ffffff"), [(x - .8, -2.1, H + .1), (x + .8, -2.1, H + .1)], [PI / 2, -PI / 2])
    g.lamp(-4., 1.0, 2.8, 320., "#fff0d8")
    g.lamp(1., -7., H + 3.2, 420., "#a8ecff", .5)
    g.doos(-w / 2, w / 2, -d, 0, H + .1)
    for cx, b, t, z in tops:
        g.doos(cx - b / 2, cx + b / 2, -1.9 - t, -1.9, z + .1)
    for e in (4, 8, 11):
        z = H + .1 + S * e
        g.doos(x0, x1, -9.4, -5.4, z + 3.0, z - .4, True)
    return g.klaar()


def o_voor(o, i):
    a, b = o[i], o[(i + 1) % len(o)]
    return a[1] > -.1 and b[1] > -.1 and abs(b[0] - a[0]) > 5


def stapel():
    """Toy blocks piled up by a giant: five of them, none straight above the other, each its own colour, with a shape cut in its side."""
    w, d = 24.0, 21.0
    g = Gebouw("Stapel", w, d, 803)
    p, rng = g.p, g.rng
    S = 3.4
    m = np.array([0, -d / 2])
    fr = "#33403e"
    B = [(21.0, 19.4, 3, "#e8574a", (0, 0), 0., 4.6), (17.6, 16.4, 3, "#ffc84a", (1.6, .6), .16, 3.4), (15.4, 15.4, 3, "#4fa8d8", (-1.5, -.6), -.13, 3.4), (13.0, 13.0, 3, "#6fbf6a", (1.2, .5), .24, 3.4), (10.4, 10.4, 2, "#b88ae0", (-.6, 0.), -.20, 3.4)]
    z = 0.
    for k, (b, t, n, col, (dx, dy), a, h0) in enumerate(B):
        c = m + (dx, dy)
        q = rechthoek(-b / 2, b / 2, t / 2, -t / 2)
        o = draai(q, a) + c
        ra = raamvak("stuc", col, 2.2, .45, 2.8, soort="strak", lintel=None, sill=None, frame=WIT, kans=.7)
        kl = raamvak("stuc", col, 1.1, .8, 2.6, soort="strak", lintel=None, sill=None, frame=WIT, kans=.5)
        lo = loggia("stuc", col, 1.3, fr, "glas", "#fff6e2", vol=.8, dicht=.25, plafond=WHITE)
        h = 0
        for e in range(n):
            hh = h0 if e == 0 else S
            nm = max(3, int(round(b / 3.6)))
            if k == 0 and e == 0:
                g.ring(o, 0, hh, lambda i, L: [(pui(13, "SPEELGOED", "#4fa8d8", "#1f4a7a", "#fff6e6", "#ffc84a", "#fff6e6"), 8.4), (lobby("DE BLOKKEN", fr, 2.2), 7.4), glasvak(fr, col, "kantoor", n=2, band=.5)] if i == 0 else [glasvak(fr, col, "kantoor", n=2, band=.5)] * 5)
            else:
                g.ring(o, z + h, hh, lambda i, L: [(lo if (j + e + k + i) % 3 == 0 else kl if (j + e * 2 + i) % 3 == 1 else ra) for j in range(nm)])
            h += hh
        # white edges all round, like a wooden block
        for zz in (.14, h - .14):
            strook(p, o, [(0, -.16), (.16, -.16), (.16, .16), (0, .16)], "paint", tone(col, 1.18), z=z + zz)
        for x, y in o:
            p.box(x - .2, x + .2, y - .2, y + .2, z, z + h, "paint", tone(col, 1.18), .03)
        z += h
        p.plate(o, (), z + .05, .1, "turf" if k % 2 == 0 else "teak", "#8fc85a" if k % 2 == 0 else WHITE)
        if k < len(B) - 1:
            b1, t1, _, _, (dx1, dy1), a1, _ = B[k + 1]
            for s in range(10):
                u = draai(np.array([[(rng.uniform(-.46, .46)) * b, (rng.uniform(-.46, .46)) * t]]), a)[0] + c
                v = draai(np.array([u - m - (dx1, dy1)]), -a1)[0]
                if abs(v[0]) < b1 / 2 + .9 and abs(v[1]) < t1 / 2 + .9:
                    continue
                boompje(p, u[0], u[1], z + .05, .75, 1.2, rng, LOOF[s % 4])
            glaswand(p, dij(o, -.15), z + .05, 1.0, "#e8f4ee", closed=True)
        g.doos(c[0] - b / 2 * .97, c[0] + b / 2 * .97, c[1] - t / 2 * .97, c[1] + t / 2 * .97, z, z - h if k else 0)
        # its shape on the front, as big as a floor: a star, a heart, a sun, a duck, a moon
        if k:
            q_ = Part()
            vorm = teken(k)
            upright(q_, vorm if area(vorm) > 0 else vorm[::-1], (), .32, .22, "glowpaint", rgb("#fff6e2", .5))
            e_ = np.array([math.cos(a), math.sin(a)])
            f_ = c + np.array([-math.sin(a), math.cos(a)]) * t / 2
            p.put(q_, [(*(f_ - e_ * b * .32), z - h + 1.0)], a, 1.15) if k != 4 else None
    # on top a ball on a rod, as if the giant forgot it
    c = m + B[-1][4]
    p.ball((c[0] + 1.6, c[1] + .5, z + 1.75), 1.7, "gloss", "#e8362f", 26, 16)
    p.lathe([(1.705, -.35), (1.72, 0), (1.705, .35)], "gloss", WHITE, 30, (c[0] + 1.6, c[1] + .5, z + 1.75), 60)
    g.lamp(1.2, 1.0, 2.8, 320., "#fff0d8")
    return g.klaar()


def teken(k):
    if k == 1:                                              # a star
        return np.array([((1.5 if i % 2 == 0 else .66) * math.sin(i * PI / 5), 1.5 + (1.5 if i % 2 == 0 else .66) * math.cos(i * PI / 5)) for i in range(10)])
    if k == 2:                                              # a heart
        t = np.linspace(0, 2 * PI, 41)[:-1]
        return np.column_stack([1.5 * np.sin(t) ** 3, 1.55 + .094 * (13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t))])
    t = np.linspace(0, 2 * PI, 33)[:-1]                     # a flower
    return np.column_stack([(1.15 + .35 * np.cos(t * 6)) * np.sin(t), 1.5 + (1.15 + .35 * np.cos(t * 6)) * np.cos(t)])


def kristal():
    """A crystal that grew out of the ground: slanting sides of glass, edges of light, small crystals round its foot."""
    w, d = 23.0, 21.0
    g = Gebouw("Kristal", w, d, 804)
    p, rng = g.p, g.rng
    m = np.array([0, -d / 2 - .2])

    def punt_(c, r, h, spits, n, tint, helling=(0, 0), laag=True, hal=0.):
        """One crystal: a prism that widens a little and ends in a slanting point."""
        A = np.arange(n) * 2 * PI / n + PI / n - PI / 2
        A = A[::-1]
        l = []
        for zz, k in ((0., .86), (h * .42, 1.0), (h, .74)):
            l.append(np.column_stack([c[0] + helling[0] * zz + r * k * np.cos(A), c[1] + helling[1] * zz + r * k * np.sin(A), np.full(n, zz)]))
        top = np.array([c[0] + helling[0] * (h + spits) + r * .18, c[1] + helling[1] * (h + spits), h + spits])
        for u, v in zip(l[:-1], l[1:]):
            for i in range(n):
                a, b, c2, d2 = u[i], u[(i + 1) % n], v[(i + 1) % n], v[i]
                vloeren = max(1, int(round((d2[2] - a[2]) / 3.5))) if laag else 1
                br = max(1, int(round(np.linalg.norm(b - a) / 2.6))) if laag else 1
                for e in range(vloeren):
                    t0, t1 = e / vloeren, (e + 1) / vloeren
                    if hal and a[2] + (d2[2] - a[2]) * t0 < hal - .1 and a[1] > m[1] + 4 and b[1] > m[1] + 4:
                        if a[2] + (d2[2] - a[2]) * t1 < hal + .4:
                            continue
                        t0 = (hal - a[2]) / (d2[2] - a[2])              # the glass above the entrance hall
                    for j in range(br):
                        s0, s1 = j / br, (j + 1) / br
                        pt = lambda s, t: (a + (b - a) * s) * (1 - t) + (d2 + (c2 - d2) * s) * t
                        P = np.array([pt(s0, t0), pt(s1, t0), pt(s1, t1), pt(s0, t1)])
                        kl = tone(tint, rng.uniform(.82, 1.25))
                        n_ = np.cross(P[1] - P[0], P[2] - P[0])
                        T = np.array([(0, 1, 2), (0, 2, 3)]) if n_ @ (P.mean(0) - [c[0], c[1], P[0, 2]]) > 0 else np.array([(0, 2, 1), (0, 3, 2)])
                        U = np.array([(0, 0), (1, 0), (1, 1), (0, 1)], float)
                        p.add("kantoor" if laag else "darkglass", P, T, None, U[T] if laag else None, rgb(kl, float(rng.random()) if laag else 0.))
                if laag:
                    for e in range(vloeren):
                        t = e / vloeren
                        A0, B0 = a + (d2 - a) * t, b + (c2 - b) * t
                        p.cyl(A0, B0, .06, "paint", "#e8f2f6", 5)
                    for j in range(1, br):
                        p.cyl(a + (b - a) * j / br, d2 + (c2 - d2) * j / br, .045, "paint", "#e8f2f6", 5)
        for i in range(n):
            a, b = l[-1][i], l[-1][(i + 1) % n]
            vlak(p, [a, b, top], np.array([c[0], c[1], h * .9]), "darkglass", tone(tint, rng.uniform(.8, 1.25)))
            for u, v in zip(l[:-1], l[1:]):
                p.cyl(u[i], v[i], .11 if laag else .05, "glow", rgb(licht[i % 4], .35), 6)
            p.cyl(l[-1][i], top, .10 if laag else .05, "glow", rgb(licht[i % 4], .35), 6)
        return l, top
    licht = ("#a8ecff", "#c8b0ff", "#ffb0e0", "#b0ffe0")
    l, top = punt_(m + (0, .4), 10.0, 62., 17., 6, "#8fc8e0", hal=4.4)
    # the way in
    q = Part()
    lobby("KRISTAL", "#5a6a8a", 2.4)(q, 9.4, 4.4, rng)
    p.put(q, [(0, -1.4, 0)])
    # the little ones at its foot
    for x, y, r, h, s, c in ((-9.0, -5.0, 1.9, 11., 4., "#c8a8f0"), (-8.3, -1.6, 1.2, 5.5, 2.6, "#ffb0dc"), (9.2, -4.0, 1.7, 8.5, 3.6, "#9fe8d8"), (8.4, -1.4, 1.05, 4.2, 2.2, "#a8d8ff"), (9.3, -13., 1.6, 13., 4.5, "#c8a8f0"), (-9.2, -14.5, 1.7, 8., 3.2, "#a8d8ff")):
        punt_((x, y), r, h, s, 6, c, ((x) * .012, (y - m[1]) * .012), False)
        g.doos(x - r * .8, x + r * .8, y - r * .8, y + r * .8, h)
    g.deuren = [(0., -1.4, 3.6, 0.)]
    g.voet = None
    g.lamp(0, -.2, 2.8, 320., "#e8f0ff")
    g.lamp(-7.6, -.3, 1.6, 260., "#ff9ae0", .3)
    g.lamp(7.8, -.3, 1.6, 260., "#8ff0e0", .3)
    for h0, h1, k in ((0, 26, .80), (26, 45, .84), (45, 62, .68), (62, 72, .38)):
        q = 10.0 * k
        g.doos(-q * .98, q * .98, m[1] - q * .55, m[1] + q * .55 if h0 else min(m[1] + q * .55, -1.5), h1, h0)
        g.doos(-q * .6, q * .6, m[1] - q * .9, m[1] + q * .9 if h0 else -1.5, h1, h0)
    return g.klaar()


def muziek():
    """The music house: a round-cornered block of warm wood with headphones over it as big as a bus; its windows are the bars of a sound."""
    w, d = 25.0, 14.0
    g = Gebouw("Muziek", w, d, 805)
    p, rng = g.p, g.rng
    H, S, n = 4.8, 3.4, 4
    hout, zw, koper = "#c88f5a", "#2b2f38", "#ff9a4a"
    o = rond(blokvorm(w, d), 3.2, n=7)
    kort = lambda L: L < 1.2
    g.ring(o, 0, H, lambda i, L: [glasvak(zw, "#5a3a78", "kantoor", n=1, band=.4)] if kort(L) else [(pui(12, "GITAREN", "#5a3a78", "#2f1f48", "#ffe9b8", "#ffb84a", "#5a3a78"), 7.0), (lobby("RADIO", zw, 2.4), 7.6), glasvak(zw, "#5a3a78", "kantoor", n=2, band=.4)] if o_voor(o, i) else [glasvak(zw, "#5a3a78", "kantoor", n=2, band=.4)] * max(1, int(L / 3.4)))
    top = H + S * n
    kaal_ = blind("stuc", "#e8c79a")
    # bars of glass, high and low like music
    hoogtes = lambda i, k: .28 + .68 * abs(math.sin(k * 1.31 + i * 2.1) * math.cos(k * .47 + i))
    n_, e_ = normalen(o)
    for i in range(len(o)):
        a, b = np.array(o[i]), np.array(o[(i + 1) % len(o)])
        L = np.linalg.norm(b - a)
        nb = max(1, int(round(L / 1.02)))
        yaw = math.atan2(b[1] - a[1], b[0] - a[0])
        q = Part()
        for k in range(nb):
            x0, x1 = -L / 2 + L * k / nb, -L / 2 + L * (k + 1) / nb
            h_ = hoogtes(i, k) * (top - H - 1.4)
            mid = H + (top - H) * .5
            z0, z1 = mid - h_ / 2, mid + h_ / 2
            q.box(x0, x1, -.35, .0, H, z0, "wood", tone(hout, .95 + .1 * (k % 2)), 0)
            q.box(x0, x1, -.35, .0, z1, top, "wood", tone(hout, .95 + .1 * (k % 2)), 0)
            q.box(x0, x0 + .13, -.35, .12, H, top, "wood", tone(hout, 1.1), .02)
            m_ = max(1, int((z1 - z0) / 2.2))
            for j in range(m_):
                ruit(q, x0 + .13, x1, z0 + (z1 - z0) * j / m_, z0 + (z1 - z0) * (j + 1) / m_, -.16, "kantoor")
            for zz in (z0, z1):
                q.box(x0 + .1, x1 + .02, -.2, .05, zz - .06, zz + .06, "glow", rgb(("#ff7fa8", "#ffc52e", "#4fc0c8", "#8fc04a")[k % 4], .4), 0)
        p.put(q, [(*((a + b) / 2), 0)], yaw)
    strook(p, o, [(0, -.3), (.25, -.26), (.25, .5), (-.3, .5), (-.3, 0)], "paint", zw, z=top)
    p.plate(o, (), top + .02, .3, "concrete", "#a8adb0")
    dakterras(p, -8., 8., -d + 2.5, -3.0, top + .02, rng, 3)
    # the headphones: a band over the roof, cups of leather on both ends of the house
    ym = -d / 2
    X = w / 2 + 1.35
    boog_ = np.array([(X * math.cos(a) if abs(math.cos(a)) < 1 else X, ym, 9.5 + 17.5 * math.sin(a) ** .85) for a in np.linspace(.0, PI, 49)])
    p.sweep(boog_, rrect(-1.9, 1.9, -.45, .45, .4, 4), "gloss", zw, up=(0, 1, 0), hard=40)
    p.sweep(boog_[14:35] - [0, 0, .55], rrect(-1.6, 1.6, -.6, .45, .4, 4), "fabric", koper, up=(0, 1, 0), hard=40)
    for s in (-1, 1):
        c = np.array([s * (w / 2 + .10), ym, 9.5])
        R_ = np.column_stack([(0, 1, 0), (0, 0, 1), (s, 0, 0)]).astype(float)
        q = Part()
        q.lathe([(2.0, -.1), (3.5, .0), (3.75, .5), (3.5, 1.0), (2.4, 1.1), (0, 1.1)], "fabric", koper, 40, hard=60)
        q.lathe([(0, 1.1), (3.0, 1.1), (3.15, 1.5), (2.7, 2.1), (1.8, 2.3), (0, 2.35)], "gloss", zw, 40, hard=30)
        q.lathe([(1.35, 2.34), (1.75, 2.34), (1.75, 2.44), (1.35, 2.44), (1.35, 2.34)], "glow", rgb("#ffc52e", .5), 36)
        if np.linalg.det(R_) < 0:
            R_[:, 0] *= -1
        p.put(q, [c], R=R_)
        g.doos(*sorted((s * w / 2, s * (w / 2 + 2.3))), ym - 2.6, ym + 2.6, 13.0, 6.0)
    # a big note at the door
    q = Part()
    ell(q, (-.55, 0, .55), (.62, .32, .46), "#ff7fa8", "gloss", 20, 12)
    ell(q, (1.35, 0, .85), (.62, .32, .46), "#ff7fa8", "gloss", 20, 12)
    q.cyl((-.05, 0, .55), (-.05, 0, 3.5), .11, "gloss", "#ff7fa8", 10)
    q.cyl((1.85, 0, .85), (1.85, 0, 3.8), .11, "gloss", "#ff7fa8", 10)
    q.sweep([(-.1, 0, 3.45), (1.9, 0, 3.75)], rect(-.12, .12, -.25, .25), "gloss", "#ff7fa8", up=(0, 0, 1))
    p.put(q, [(8.6, 1.1, 0)], .15)
    g.doos(7.5, 10.9, .7, 1.5, 3.6)
    g.lamp(-1.5, 1.0, 2.8, 320., "#ffe0c0")
    g.lamp(8.6, 1.9, 1.8, 180., "#ff9ac0", .3)
    g.doos(-w / 2, w / 2, -d, 0, top)
    return g.klaar()


def garage():
    """The garage: two wide doors with a car on the lift behind one of them, tyres in a pile, tools on the wall, a spanner on the roof."""
    w, d, H = 18.0, 13.0, 5.0
    g = Gebouw("Garage", w, d, 806)
    p, rng = g.p, g.rng
    from villa import wagentje, busje
    wit, blauw, rood, zw = "#f4efe2", "#2f7fc0", "#e8482e", "#2f363c"
    X = (-w / 2, -2.6, 3.8, w / 2)                          # two bays, then the office
    open_ = [(X[0] + .6, X[1] - .4, 0.0, 4.0), (X[1] + .4, X[2] - .4, 0.0, 4.0)]
    o = np.array([(X[0], 0), (open_[0][0], 0), (open_[0][0], 4.0), (open_[0][1], 4.0), (open_[0][1], 0), (open_[1][0], 0), (open_[1][0], 4.0), (open_[1][1], 4.0), (open_[1][1], 0), (X[2], 0), (X[2], H), (X[0], H)])
    upright(p, o, (), 0, .35, "stuc", wit)
    # the office
    g.wand((X[2], 0), (X[3], 0), 0, H, [raam_kantoor(wit, blauw)])
    g.wand((w / 2, 0), (w / 2, -d), 0, H, [raamvak("baksteen", BRICKS["wit"], 2.0, 1.2, 3.4, soort="kruis", lintel=STONE, frame=blauw)] * 3)
    g.wand((w / 2, -d), (-w / 2, -d), 0, H, [raamvak("baksteen", BRICKS["wit"], 2.4, 2.2, 3.9, soort="kruis", lintel=STONE, frame=blauw)] * 4)
    g.wand((-w / 2, -d), (-w / 2, 0), 0, H, [raamvak("baksteen", BRICKS["wit"], 2.4, 2.2, 3.9, soort="kruis", lintel=STONE, frame=blauw)] * 3)
    # inside
    p.box(X[0] + .35, X[2] - .1, -d + .3, 0, -.02, .02, "concrete", "#b4b8ba", 0)
    for a in np.linspace(X[0] + 1.4, X[2] - 1.4, 5):
        p.box(a - .06, a + .06, -d + .5, -.4, .02, .026, "glowpaint", rgb("#ffc52e", .2), 0) if False else None
    p.box(X[0] + .3, X[2], -d + .35, -d + .45, 0, H - .3, "paint", "#e8ecec", 0)
    p.box(X[0] + .35, X[0] + .45, -d + .4, -.35, 0, H - .3, "paint", "#dfe6e8", 0)
    p.box(X[2] - .1, X[2], -d + .4, -.05, 0, H - .3, "paint", "#dfe6e8", 0)
    p.box(X[0] + .3, X[2], -d + .4, -.3, H - .35, H - .25, "paint", "#f4f4f0", 0)
    for y in (-3., -6.5, -10.):
        for x in (-6.0, .6):
            p.box(x - 1.5, x + 1.5, y - .12, y + .12, H - .5, H - .4, "glow", rgb("#f4faff", .35), 0)
    p.box(X[0] + .45, X[0] + .5, -d + 1.0, -1.0, 1.2, 1.35, "gloss", rood, 0)
    p.box(X[0] + .4, X[2] - .1, -d + .45, -d + .5, 1.1, 2.9, "wood", "#c8a06a", 0)
    for k in range(22):                                     # spanners and screwdrivers, a row in every colour
        x = X[0] + .9 + k * .52
        h = .35 + .25 * ((k * 7) % 5) / 4
        q = Part()
        q.box(-.035, .035, 0, .03, 0, h, "steel", "#c8d0d4", .008)
        if k % 2:
            q.box(-.055, .055, 0, .05, -.25, .02, "gloss", (rood, "#ffc52e", blauw, "#4fb86a")[k % 4], .02)
        else:
            c_ = circle(0, h + .06, .09, 12)
            lijn(q, c_[2:-1], .04, .03, .04, "steel", "#c8d0d4")
        p.put(q, [(x, -d + .5, 1.6 + .45 * (k % 3 == 0))])
    p.box(-2.4, .8, -d + .5, -d + 1.3, 0, .95, "gloss", rood, .03)
    for k in range(5):
        p.box(-2.3 + k * .62, -1.75 + k * .62, -d + 1.3, -d + 1.33, .15, .85, "gloss", tone(rood, 1.15), .02)
    # the lift with a little car on it
    xm = (open_[0][0] + open_[0][1]) / 2
    for s in (-1, 1):
        p.box(xm + s * 1.6 - .16, xm + s * 1.6 + .16, -5.9, -5.5, 0, 4.2, "gloss", blauw, .03)
        for y in (-4.6, -6.8):
            p.box(*sorted((xm + s * 1.55, xm + s * .55)), y - .08, y + .08, 1.62, 1.78, "gloss", "#ffc52e", .02)
    wagentje(p, xm, -5.7, 1.62, "#4fb86a")
    # a van in the other
    busje(p, (open_[1][0] + open_[1][1]) / 2, -6.4, .02, "#ff8a4a", "#fdf6e4")
    # tyres, a cat on them, drums
    for x, y, n in ((X[1], .75, 4), (X[1] - .1, 1.5, 2), (X[2] - .1, .8, 3)):
        for k in range(n):
            c = (x + .05 * math.sin(k * 3), y + .04 * math.cos(k * 2), .13 + k * .25)
            p.lathe([(.20, -.10), (.36, -.12), (.42, -.06), (.42, .06), (.36, .12), (.20, .10), (.20, -.10)], "rubber", ("#26282c", "#26282c", "#e8482e", "#ffc52e")[(k + n) % 4], 22, c, 35)
        g.doos(x - .42, x + .42, y - .42, y + .42, .25 * n)
    kat(p, X[1], .75, 1.0, "#e8923a", 1.2)
    # a band with a chequered edge, the picture of a car, and on the roof the spanner
    strook(p, blokvorm(w, d), [(0, -.55), (.10, -.55), (.10, .55), (-.25, .55), (-.25, 0)], "gloss", blauw, z=H + .1)
    for k in range(36):
        for j in range(2):
            if (k + j) % 2:
                p.box(-w / 2 + k * .5, -w / 2 + (k + 1) * .5, .10, .115, H - .40 + j * .22, H - .18 + j * .22, "paint", WHITE, 0)
    words(p, "GARAGE", -2.6, .12, H + .28, .62, WHITE, .06)
    p.box(-w / 2 + .2, w / 2 - .2, -d + .2, -.2, H - .05, H + .05, "concrete", "#a8adb0", 0)
    q = Part()
    c_ = np.array([(1.05 * math.cos(a), 1.05 * math.sin(a)) for a in np.linspace(PI * .5 + .62, PI * 2.5 - .62, 26)])
    ov = np.vstack([c_, [(-.0 + .42, .55), (.42, .0), (-.42, .0), (-.42, .55)]]) if False else c_
    lijn(q, c_, .62, .5, .25, "gloss", "#ffc52e")
    q.box(-.34, .34, -.25, .25, -6.2, -.95, "gloss", "#ffc52e", .06)
    c2 = np.array([(1.0 * math.cos(a), -7.0 + 1.0 * math.sin(a)) for a in np.linspace(-PI * .5 + .62, PI * 1.5 - .62, 26)])
    lijn(q, c2, .62, .5, .25, "gloss", "#ffc52e")
    p.put(q, [(5.8, -2.4, H + 5.6)], R=roty(.75))
    p.cyl((6.8, -2.6, H), (6.8, -2.6, H + 2.8), .12, "steel", "#8a9298", 9)
    p.cyl((3.9, -2.6, H), (3.9, -2.6, H + 4.8), .12, "steel", "#8a9298", 9)
    airco(p, -5., -9., H + .06)
    # lamps over the doors, a pump for air
    for x in (xm, (open_[1][0] + open_[1][1]) / 2):
        p.pipe(curve([(x, .02, H - .55), (x, .5, H - .45), (x, .7, H - .65)], 6), .03, "paint", zw, 6)
        p.lathe([(.06, .06), (.26, -.10), (.26, -.12), (.0, .02)], "paint", zw, 14, (x, .7, H - .72))
        ell(p, (x, .7, H - .80), (.09, .09, .09), rgb("#ffe6b0"), "glow", 8, 5)
        g.lamp(x, 1.1, H - 1.1, 200.)
    g.lamp(xm, -4., 3.9, 420., "#eef6ff")
    g.lamp((open_[1][0] + open_[1][1]) / 2, -4., 3.9, 320., "#eef6ff")
    g.deuren = [((X[2] + X[3]) / 2, 0, 1.6, 0.), (xm, 0, 5.4, 0.), ((open_[1][0] + open_[1][1]) / 2, 0, 5.4, 0.)]
    for k, q in enumerate(open_):
        g.plek["Rol%d" % k] = ((q[0] + q[1]) / 2, .0, 0.)
    g.grond = [blokvorm(w, d)]
    g.doos(X[0], open_[0][0], -d, 0, H)
    g.doos(open_[0][1], open_[1][0], -.4, 0, H)
    g.doos(open_[1][1], X[2], -d, 0, H)
    g.doos(X[2], w / 2, -d, 0, H)
    g.doos(X[0], X[2], -d, -d + 1.3, H)
    g.doos(X[0], X[2], -d, 0, H + .05, 4.0, True)
    g.doos(xm - 1.75, xm + 1.75, -7.4, -4.0, 3.0, 1.55)
    for s in (-1, 1):
        g.doos(xm + s * 1.6 - .16, xm + s * 1.6 + .16, -5.9, -5.5, 4.0)
    q = (open_[1][0] + open_[1][1]) / 2
    g.doos(q - .9, q + .9, -8.5, -4.3, 2.1)
    return g.klaar()


def raam_kantoor(wit, blauw):
    def maak(p, w, h, rng):
        slab(p, w, h, "stuc", wit, [(-w / 2 + .5, -.2, .02, 2.5), (.2, w / 2 - .4, .8, 2.6), (-w / 2 + .5, w / 2 - .4, 3.0, 4.2)])
        voordeur(p, (-w / 2 + .3) / 2, w / 2 - .7, .02, 2.5, "#ffc52e", -.26, 0., False, True)
        raam(p, .2, w / 2 - .4, .8, 2.6, -.24, blauw, "strak", 0., STONE, None, rng, kans=1.)
        raam(p, -w / 2 + .5, w / 2 - .4, 3.0, 4.2, -.24, blauw, "strak", 0., None, None, rng, kans=.3)
        bloembak(p, .2, w / 2 - .4, .06, .32, .55, .2, rng, "#2f7fc0", COLS[1], 1.)
    maak.deur = lambda w: ((-w / 2 + .3) / 2, 1.4)
    return maak


def loods():
    """The warehouse: a saw-tooth roof with glass, three doors with coloured frames, crates and a fork-lift truck inside the open one."""
    w, d, H = 26.0, 17.0, 6.0
    g = Gebouw("Loods", w, d, 807)
    p, rng = g.p, g.rng
    st, groen_, geel = BRICKS["rood"], "#2f8f7a", "#ffc52e"
    doors = ((-8.6, 4.6, 4.4), (0., 4.6, 4.4), (8.6, 4.6, 4.4))
    o = [(-w / 2, 0)]
    for x, b, h in doors:
        o += [(x - b / 2, 0), (x - b / 2, h), (x + b / 2, h), (x + b / 2, 0)]
    o += [(w / 2, 0), (w / 2, H), (-w / 2, H)]
    upright(p, np.array(o), (), 0, .40, "baksteen", st)
    rij_ = raamvak("baksteen", st, 2.2, 2.4, 4.6, hoog=.5, soort="kruis", lintel=STONE, frame=groen_)
    g.wand((w / 2, 0), (w / 2, -d), 0, H, [rij_] * 4)
    g.wand((w / 2, -d), (-w / 2, -d), 0, H, [rij_] * 6)
    g.wand((-w / 2, -d), (-w / 2, 0), 0, H, [rij_] * 4)
    for x in (-w / 2 + .4, -4.3, 4.3, w / 2 - .4):
        pilaster(p, x, 0, H - .1, .75, .16, tone(st, 1.12) if False else "#d8c4a4")
    strook(p, blokvorm(w, d), [(0, -.35), (.14, -.30), (.22, .1), (.0, .14)], "stone", STONE, z=H)
    # the teeth: glass to the front, slates behind
    nt = 4
    for k in range(nt):
        y1, y0 = -d * k / nt - .15, -d * (k + 1) / nt + .15 - .15
        z1 = H + 2.6
        n = 9
        for j in range(n):
            x0, x1 = -w / 2 + .2 + (w - .4) * j / n, -w / 2 + .2 + (w - .4) * (j + 1) / n
            q = Part()
            ruit(q, x0 + .05, x1 - .05, .15, 2.4, 0, "kantoor")
            q.box(x0 - .05, x0 + .05, -.05, .08, 0, 2.55, "paint", groen_, .01)
            q.box(x0, x1, -.05, .07, 1.2, 1.28, "paint", groen_, 0)
            p.put(q, [(0, y1, H)])
        p.box(-w / 2 + .1, w / 2 - .1, y1 - .1, y1 + .12, H, H + .16, "paint", groen_, .01)
        p.box(-w / 2 + .1, w / 2 - .1, y1 - .1, y1 + .2, H + 2.45, H + 2.65, "paint", groen_, .02)
        vlak(p, [(-w / 2 + .1, y1 + .15, H + 2.66), (w / 2 - .1, y1 + .15, H + 2.66), (w / 2 - .1, y0, H + .1), (-w / 2 + .1, y0, H + .1)], np.array([0, (y0 + y1) / 2, H - 1]), "leisteen", "#dfe6e8")
        for s in (-1, 1):
            tri = np.array([(y0, H), (y1, H), (y1, H + 2.6)])
            P = np.array([(s * (w / 2 - .1), a, b) for a, b in tri])
            t = np.array([(0, 1, 2)])
            f = np.cross(P[1] - P[0], P[2] - P[0])
            p.add("baksteen", P, t if f[0] * s > 0 else t[:, ::-1], None, None, rgb(st))
        g.doos(-w / 2, w / 2, y1 - 1.6, y1 + .1, H + 2.4, H)
        g.doos(-w / 2, w / 2, y0, y1 - 1.6, H + 1.2, H)
    # the doors: two shut with bright boards, the middle one open
    for k, (x, b, h) in enumerate(doors):
        c = ("#e8573a", geel, "#2f8fd0")[k]
        lijn(p, [(x - b / 2, 0), (x - b / 2, h), (x + b / 2, h), (x + b / 2, 0)], .28, .30, .10, "gloss", c)
        if k != 1:
            for zz in np.arange(.05, h - .1, .31):
                p.box(x - b / 2 + .1, x + b / 2 - .1, -.28, -.20, zz, zz + .29, "gloss", tone(c, 1.06 if int(zz / .31) % 2 else .96), .012)
            for s in (-1, 1):
                ruit(p, x + s * 1.0 - .5, x + s * 1.0 + .5, 2.5, 3.1, -.17)
        p.pipe(curve([(x, .02, h + 1.1), (x, .6, h + 1.2), (x, .85, h + .95)], 6), .035, "paint", IRON, 6)
        p.lathe([(.06, .06), (.32, -.12), (.32, -.14), (.0, .02)], "gloss", groen_, 14, (x, .85, h + .88))
        ell(p, (x, .85, h + .78), (.1, .1, .1), rgb("#ffe6b0"), "glow", 8, 5)
        g.lamp(x, 1.2, h + .3, 210.)
        words(p, str(k + 1), x, .16, h + .35, .95, WHITE, .05, mat="paint")
    # what one sees inside: shelves up to the roof, crates, the truck
    p.box(-5.2, 5.2, -12.1, -12.0, 0, H, "paint", "#d8d2c4", 0)
    for s in (-1, 1):
        p.box(s * 5.2 - .05, s * 5.2 + .05, -12, -.4, 0, H, "paint", "#cfc8ba", 0)
    p.box(-5.2, 5.2, -12, 0, -.02, .02, "concrete", "#b0b2b0", 0)
    p.box(-5.2, 5.2, -12, -.3, H - .1, H, "paint", "#e8e4da", 0)
    for y in (-3.5, -8.):
        p.box(-1.6, 1.6, y - .12, y + .12, H - .3, H - .2, "glow", rgb("#fff4e0", .3), 0)
    kist = ("#c8965a", "#d8a86a", "#e8573a", "#2f8fd0", "#ffc52e", "#4fb86a", "#b88ae0")
    for z in (.1, 1.75, 3.4):
        p.box(-4.9, 4.9, -11.9, -10.8, z - .1, z, "gloss", "#e8772e", .01)
        x = -4.8
        while x < 4.0:
            b, hh = rng.uniform(.7, 1.3), rng.uniform(.6, 1.4)
            p.box(x, x + b, -11.8, -10.9, z, z + hh, "wood", kist[int(rng.integers(0, 7))], .02)
            x += b + .08
    for s in (-1, 1):
        for y in (-9.6, -7.9, -6.2):
            zz = 0.
            for j in range(int(rng.integers(1, 4))):
                hh = rng.uniform(.8, 1.15)
                b = hh * .55
                p.box(s * 4.2 - b, s * 4.2 + b, y - b, y + b, zz, zz + hh, "wood", kist[int(rng.integers(0, 7))], .03)
                zz += hh
            g.doos(s * 4.2 - .6, s * 4.2 + .6, y - .6, y + .6, zz)
    heftruck(p, 1.5, -5.4, .02, .35)
    # at the wall outside: crates, a barrow, climbing green
    for x, y, h, c in ((-4.3, .9, 1.0, "#c8965a"), (-4.0, .85, .7, "#e8573a"), (4.35, .9, .9, "#d8a86a")):
        p.box(x - h / 2, x + h / 2, y - h / 2, y + h / 2, 0 if c != "#e8573a" else 1.0, h if c != "#e8573a" else 1.0 + h, "wood", c, .03)
        g.doos(x - h / 2, x + h / 2, y - h / 2, y + h / 2, h if c != "#e8573a" else 1.7)
    groen(p, (-w / 2 + .1, .02, 1.5), (-w / 2 + 1.7, .25, H + .5), 420, rng, .2)
    groen(p, (w / 2 - 1.3, .02, .1), (w / 2 - .1, .25, H - .6), 300, rng, .2)
    g.lamp(0, -4.5, 5.0, 700., "#fff0dc", .5)
    g.deuren = [(x, 0, b, 0.) for x, b, h in doors]
    g.grond = [blokvorm(w, d)]
    g.doos(-w / 2, -5.2, -d, 0, H)
    g.doos(5.2, w / 2, -d, 0, H)
    g.doos(-5.2, -2.3, -.4, 0, H)
    g.doos(2.3, 5.2, -.4, 0, H)
    g.doos(-5.2, 5.2, -d, -10.8, H)
    g.doos(-5.2, 5.2, -d, 0, H + .1, 4.4, True)
    g.doos(.7, 2.3, -6.8, -4.0, 2.2)
    return g.klaar()


def heftruck(p, x, y, z, a):
    """A yellow fork-lift truck with a crate on its fork; nose to +y."""
    q = Part()
    q.box(-.55, .55, -1.1, .55, .25, .95, "gloss", "#ffc52e", .07)
    q.box(-.55, .55, -1.35, -.9, .30, 1.25, "gloss", "#3a4048", .08)
    q.box(-.30, .30, -.75, -.25, .95, 1.10, "fabric", "#2a2c30", .03)
    q.box(-.30, .30, -.85, -.72, 1.05, 1.60, "fabric", "#2a2c30", .03)
    for s in (-1, 1):
        q.cyl((s * .5, -.9, .9), (s * .45, -.75, 2.1), .035, "paint", "#3a4048", 6)
        q.cyl((s * .5, .45, .9), (s * .45, .30, 2.1), .035, "paint", "#3a4048", 6)
        q.box(s * .35 - .05, s * .35 + .05, .66, .78, .12, 2.5, "steel", "#8a9298", .01)
        q.box(s * .32 - .06, s * .32 + .06, .78, 1.85, .42, .47, "steel", "#8a9298", .01)
        for yy, r in ((-.85, .26), (.3, .32)):
            q.cyl((s * .42, yy, r), (s * .62, yy, r), r, "rubber", "#1c1e22", 16)
            q.cyl((s * .60, yy, r), (s * .64, yy, r), r * .5, "gloss", "#e8573a", 12)
        ell(q, (s * .38, .58, .82), (.09, .05, .09), rgb("#fff4d0", .3), "glow", 10, 6)
    q.box(-.55, .55, -.80, .35, 2.1, 2.16, "gloss", "#ffc52e", .02)
    q.box(-.5, .5, .85, 1.75, .47, 1.35, "wood", "#d8a86a", .03)
    q.cyl((0, .1, .95), (0, -.05, 1.35), .02, "paint", "#2a2c30", 6)
    q.lathe([(.17, 0), (.19, .02), (.17, .04), (.15, .02), (.17, 0)], "rubber", "#2a2c30", 16, (0, -.05, 1.36), 80)
    ell(q, (0, -.2, 2.24), (.09, .09, .09), rgb("#ff9a2e", .5), "glow", 10, 6)
    p.put(q, [(x, y, z)], a)


def lijst():
    return [("Potlood", potlood), ("Twee", twee), ("Stapel", stapel), ("Kristal", kristal), ("Muziek", muziek), ("Garage", garage), ("Loods", loods)]
