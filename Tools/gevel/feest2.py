"""Two broad blocks of flats beside the wave and the coloured stack: a birthday cake of three layers with candles that burn at night, and a robot that waves."""
import math
from bouw import *
from torens import lobby
W, D = 31.4, 14.9


def druip(p, o, z, col, rng, vak=3.9, lang=1.7, kort=.42, uit=.17):
    """Icing that has run down over the edge of a layer: a lobe of its own between every two windows, so that no window hangs behind one."""
    n_, e = normalen(o)
    for i in range(len(o)):
        a, b = o[i], o[(i + 1) % len(o)]
        L = float(np.linalg.norm(b - a))
        k = max(1, int(round(L / vak)))
        s = np.linspace(0, L, int(L / .085) + 1)
        d = np.full(len(s), .30)
        for j in range(k + 1):                             # long ones between the windows, short ones over them
            r = rng.uniform(.34, .46)
            t = np.abs(s - L * j / k) / r
            d = np.maximum(d, .30 + (lang * rng.uniform(.55, 1.)) * np.sqrt(np.clip(1 - t ** 4, 0, 1)))
        for j in range(k * 3):
            c, r = L * (j + .5) / (k * 3), L / (k * 6) * 1.02
            t = np.abs(s - c) / r
            d = np.maximum(d, .18 + kort * (.75 + .5 * (j % 2)) * np.sqrt(np.clip(1 - t ** 2, 0, 1)))
        q = Part()
        pts = np.vstack([np.column_stack([s - L / 2, -d]), [(L / 2, .12), (-L / 2, .12)]])
        upright(q, pts if area(pts) > 0 else pts[::-1], (), uit, uit + .10, "gloss", col)
        zet(p, q, [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, z)], math.atan2(e[i][1], e[i][0]))
    r = rond(dij(o, .02), .3)
    p.pipe([(*v, z + .12) for v in np.vstack([r, r[:1]])], .27, "gloss", col, 12)


def toef(q, r=.42, col="#fffaf0"):
    """A rosette of cream."""
    for k, (z, m) in enumerate(((0, 1.), (.42, .74), (.78, .46))):
        for j in range(5):
            a = (j + k * .5) * 2 * PI / 5
            ell(q, (r * m * .56 * math.cos(a), r * m * .56 * math.sin(a), r * (z + .24)), (r * m * .54, r * m * .54, r * .36), col, "stuc", 8, 5)
    ell(q, (0, 0, r * 1.05), (r * .22, r * .22, r * .42), col, "stuc", 7, 5)


def aardbei(q, s=1.):
    v = Part()
    v.lathe([(0, 0), (.20, .06), (.40, .30), (.52, .62), (.50, .84), (.34, .98), (0, 1.02)], "gloss", "#e8262f", 22, (0, 0, 0), 60)
    for k in range(26):
        z = .16 + .74 * ((k * .618) % 1.)
        r = float(np.interp(z, [.06, .30, .62, .84, .98], [.20, .40, .52, .50, .34]))
        ell(v, (r * math.cos(k * 2.4), r * math.sin(k * 2.4), z), (.030, .030, .045), "#ffe07a", "gloss", 6, 5)
    for k in range(6):
        a = k * PI / 3
        ell(v, (.22 * math.cos(a), .22 * math.sin(a), 1.03), (.24, .085, .035), "#4fae3a", "gloss", 10, 6, R=rotz(a))
    v.pipe([(0, 0, 1.0), (.03, 0, 1.16), (.10, 0, 1.26)], .035, "gloss", "#4fae3a", 6)
    q.put(v, [(0, 0, 0)], 0, s)


def kaars(p, x, y, z, h, col, rng):
    """A candle with a stripe that winds round it, and a flame of light."""
    p.lathe([(.42, 0), (.42, h - .12), (.34, h), (.10, h - .06), (0, h - .06)], "gloss", "#fffaf0", 22, (x, y, z), 60)
    T = np.linspace(0, 1, 46)
    p.pipe([(x + .43 * math.cos(t * 2 * PI * 3.2), y + .43 * math.sin(t * 2 * PI * 3.2), z + .08 + t * (h - .26)) for t in T], .105, "gloss", col, 8)
    for k in range(3):
        a = rng.uniform(0, 6.28)
        ell(p, (x + .40 * math.cos(a), y + .40 * math.sin(a), z + h - .3 - .22 * k), (.10, .10, .30), "#fffaf0", "gloss", 9, 7)
    p.cyl((x, y, z + h - .08), (x + .02, y, z + h + .30), .035, "gloss", "#2a2320", 6)
    p.lathe([(0, 0), (.20, .14), (.30, .40), (.24, .72), (.12, 1.02), (0, 1.36)], "glow", rgb("#ffb53a", .9), 18, (x, y, z + h + .14), 70)


def strooi(q, b, h, rng, n, gat_):
    """Hundreds and thousands on the wall, not on the window."""
    C = ("#e8483c", "#ffc52e", "#3f9fd8", "#5fb85a", "#a878d8", "#ffffff")
    k = 0
    for _ in range(n * 6):
        x, z = rng.uniform(-b / 2 + .2, b / 2 - .2), rng.uniform(.15, h - .75)
        if abs(x) < gat_[0] and gat_[1] < z < gat_[2]:
            continue
        a, c = rng.uniform(0, PI), C[k % 6]
        u, v = .13 * math.cos(a), .13 * math.sin(a)
        q.cyl((x - u, .02, z - v), (x + u, .02, z + v), .045, "gloss", c, 7)
        k += 1
        if k >= n:
            return


def taart():
    """The birthday cake: three layers of homes, icing that drips between the windows, cream and strawberries on every edge and seven candles on top."""
    g = Gebouw("Taart", W, D, 191)
    p, rng = g.p, g.rng
    H, S = 4.6, 3.3
    roze, munt, room, choco = "#ff9fc4", "#8fdcca", "#fff0cf", "#6a3a22"

    def vak(col, kozijn, n=0, bloem=0.):
        kaal_ = raamvak("stuc", col, 1.7, .75, 2.45, soort="kruis", hoog=.0, lintel=None, sill=WHITE, frame=kozijn, bloem=bloem, kans=.7)

        def maak(q, b, h, r):
            kaal_(q, b, h, r)
            lijn(q, [(-.98, .62), (-.98, 2.58), (.98, 2.58), (.98, .62), (-.98, .62)], .16, .14, .02, "gloss", kozijn)
            if n:
                strooi(q, b, h, r, n, (1.3, .3, 2.9))
        return maak
    lagen = ((blokvorm(W, D), 0., 2, roze, "#fffaf0", WHITE), (dij(blokvorm(W, D), -1.75), H + S * 2, 3, munt, choco, "#fffaf0"), (dij(blokvorm(W, D), -3.5), H + S * 5, 2, room, "#ff5f98", "#e8483c"))
    A, B = pui(5, "TAART", "#e8508c", "#8a2450", "#fff6e6", "#ff9fc4", "#ffffff"), pui(11, "IJSJES", "#2fae98", "#1a6656", "#fff6e6", "#8fdcca", "#ffffff")
    for k, (o, z, n, col, ijs, koz) in enumerate(lagen):
        L, C = float(np.linalg.norm(o[1] - o[0])), float(np.linalg.norm(o[2] - o[1]))
        nv, nz = int(round(L / 3.9)), max(1, int(round(C / 3.9)))
        if k == 0:
            v = vak(col, koz)
            g.ring(o, 0, H, [[A, (lobby("DE TAART", "#c8386e", 2.2, licht="#fff0d8"), 7.4), B], [v] * nz, [v] * nv, [v] * nz])
        for e in range(n):
            z_ = z + (H if k == 0 else 0) + S * e
            v = vak(col, koz, 9 if k == 2 else 0, .35 if k == 0 else 0.)
            voor = [v] * nv
            if k == 1 and e == 1:                          # the word in icing
                bord = lambda q, b, h, r: slab(q, b, h, "stuc", munt, ())
                m = L / nv
                voor = [(v, m), (v, m), (bord, L - 4 * m), (v, m), (v, m)]
            g.ring(o, z_, S, [voor, [v] * nz, [v] * nv, [v] * nz])
        top = z + (H if k == 0 else 0) + S * n
        p.plate(o, (), top + .10, .30, "stuc", ijs), druip(p, o, top, ijs, rng, L / nv, 1.55)
        if k < 2:                                          # piping halfway a layer
            for e in range(1 if k == 0 else 1, n + (1 if k == 0 else 0)):
                zz = z + (H if k == 0 else 0) + S * (e - (1 if k == 0 else 0))
                langs(p, dij(o, .02), .56, lambda q, c=ijs if k == 0 else "#fffaf0": q.ball((0, .06, 0), .20, "gloss", c, 8, 5), zz + .02)
        # cream along the foot of the next layer or round the edge, with strawberries between
        rand = dij(o, -.62)
        langs(p, rand, 1.75, lambda q: toef(q, .50), top + .10)
    z1, z2, z3 = H + S * 2 + .1, H + S * 5 + .1, H + S * 7 + .1
    for z, d, n in ((z1, 1.12, 5), (z2, 2.87, 4)):
        for x in np.linspace(-W / 2 + d + 2.2, W / 2 - d - 2.2, n):
            q = Part()
            aardbei(q, 1.25)
            p.put(q, [(x + .4, -d + .10, z)], rng.uniform(0, 6))
    words(p, "HOERA!", 0, -1.75 + .10, H + S * 3 + 1.55, 2.45, "#e8407c", .18, "gloss")
    pts = [(-6.3 + .45 * k, -1.62, H + S * 3 + 3.06) for k in range(29)] + [(-6.3 + .45 * k, -1.62, H + S * 3 + .12) for k in range(29)]
    looplicht(p, pts, .09, ("#ffd97a", "#ff8fb0", "#8fe0ff"), 6)
    for k, x in enumerate(np.linspace(-9.6, 9.6, 7)):
        kaars(p, float(x), -7.4 + (.9 if k % 2 else -.9), z3, 3.1 + .35 * (k % 3), ("#e8483c", "#ff9a2e", "#ffc52e", "#5fb85a", "#3f9fd8", "#7a62d8", "#ff5f98")[k], rng)
    for x, y in ((-7.9, -5.4), (-1.6, -5.2), (4.9, -5.3), (8.4, -9.8), (-4.6, -9.8)):
        q = Part()
        aardbei(q, 1.7)
        p.put(q, [(x, y, z3)], x)
    mens(p, -12.4, -1.30, z1 + .02, rng, True, .95), mens(p, 9.9, -1.30, z1 + .02, rng, True, .8)
    for (o, z, n, *_), t in zip(lagen, (z1, z2, z3)):
        a, b = o.min(0), o.max(0)
        g.doos(float(a[0]), float(b[0]), float(a[1]), float(b[1]), t, 0. if z == 0 else z)
    g.doos(-10.2, 10.2, -8.9, -5.9, z3 + 5.4, z3)
    g.plek["Kaarsen"] = (0, -5.0, z3 + 1.0)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8"), g.lamp(0, -7.4, z3 + 5.6, 1500., "#ffc46a", .8)
    for x in (-11, 11):
        g.lamp(x, 1.0, 3.6, 260., "#ffd8e6")
    return g.klaar()


def robot():
    """The robot: his chest is a block of flats with a beating heart, dials and buttons, his head looks over the street with two great eyes, and he waves."""
    g = Gebouw("Robot", W, D, 201)
    p, rng = g.p, g.rng
    H, S, N = 4.6, 3.4, 4
    licht, blauw, donker, geel, rood = "#9ecbe0", "#5f9fc4", "#2f4a5c", "#ffc52e", "#e8483c"
    bx, yv = 11.6, -.9
    o = rechthoek(-bx, bx, yv, -D)
    kl = ("#e8483c", "#ffc52e", "#5fb85a", "#3f9fd8", "#ff8a3a", "#a878d8")

    def plaat_(col, rand):
        def maak(q, b, h, r):
            R = .98
            slab(q, b, h, "gloss", col, [rond(rechthoek(-R, R, h * .5 + R * .92, h * .5 - R * .92), .42)[::-1]])
            q.quad((0, -.22, h * .5), RIGHT, UP, 2 * R, 2 * R, "kamer", (0, 0, 1, 1), rgb(WHITE, float(r.random())))
            v = rond(rechthoek(-R, R, h * .5 + R * .92, h * .5 - R * .92), .42)
            lijn(q, np.vstack([v, v[:1]]), .22, .30, .06, "gloss", rand)
            q.box(-.035, .035, -.2, -.1, h * .5 - R * .9, h * .5 + R * .9, "gloss", rand, 0), q.box(-R, R, -.2, -.1, h * .5 - .035, h * .5 + .035, "gloss", rand, 0)
            for x in (-b / 2 + .24, b / 2 - .24):          # rivets, and the seam between two plates
                for z in (.24, h - .24):
                    ell(q, (x, .02, z), (.10, .07, .10), "#e8f2f6", "gloss", 12, 8)
            q.box(-b / 2, b / 2, -.02, .035, -.04, .04, "gloss", donker, 0), q.box(b / 2 - .035, b / 2 + .035, -.02, .035, 0, h, "gloss", donker, 0)
        return maak
    ramen = [plaat_(licht, geel), plaat_("#b6dae8", rood), plaat_("#8cbfd6", geel)]
    zij = [ramen[0]] * 4
    g.ring(o, 0, H, [[pui(8, "ROBOTS", blauw, donker, "#e8f2f6", rood, "#ffffff"), (lobby("DE ROBOT", donker, 2.2, licht="#d8f2ff"), 7.4), pui(8, "KNOPPEN", rood, "#7a1f1a", "#fff6e6", geel, "#ffffff")], zij, [ramen[2]] * 7, zij])
    cw = 9.2                                               # the plate on his chest
    dicht = lambda q, b, h, r: slab(q, b, h, "gloss", "#dcebf1", ())
    for e in range(N):
        v = ramen[e % 3]
        voor = [v, v, (dicht, cw), v, v] if e in (1, 2) else [v] * 6
        g.ring(o, H + S * e, S, [voor, [ramen[(e + 1) % 3]] * 4, [v] * 7, [ramen[(e + 1) % 3]] * 4])
    z = H + S * N
    p.box(-bx - .25, bx + .25, -D - .0, yv + .25, z - .1, z + .45, "gloss", blauw, .16), p.box(-bx - .2, bx + .2, -D, yv + .3, H - .28, H + .14, "gloss", blauw, .12)

    # ---- the chest: a heart that glows, a dial, buttons, a row of lights
    c = H + S * 2
    rnd = rond(rechthoek(-cw / 2 + .15, cw / 2 - .15, c + S - .15, c - S + .15), .7)
    lijn(p, np.vstack([rnd, rnd[:1]]), .34, .40, yv + .22, "gloss", blauw)
    t = np.linspace(0, 2 * PI, 49)[:-1]
    hart = np.column_stack([16 * np.sin(t) ** 3, 13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)])
    hart = hart if area(hart) > 0 else hart[::-1]
    upright(p, hart * .108 + [-1.95, c + .55], (), yv + .16, .16, "gloss", WHITE), upright(p, hart * .090 + [-1.95, c + .55], (), yv + .26, .12, "glow", rgb("#ff3a4f", .85))
    q = Part()                                             # the dial
    upright(q, circle(0, 0, 1.45, 40), (), .16, .16, "gloss", geel), upright(q, circle(0, 0, 1.22, 40), (), .20, .06, "glowpaint", rgb("#fffbe8", .35))
    for k in range(9):
        a = PI * (1.15 - 1.3 * k / 8)
        q.cyl((.86 * math.cos(a), .23, .86 * math.sin(a)), (1.10 * math.cos(a), .23, 1.10 * math.sin(a)), .05, "gloss", kl[(2, 2, 2, 1, 1, 1, 4, 0, 0)[k]], 7)
    q.cyl((0, .27, 0), (.62, .27, .70), .055, "gloss", rood, 8), q.ball((0, .26, 0), .16, "gloss", donker, 12, 8)
    p.put(q, [(2.35, yv, c + .95)])
    for j in range(2):
        for k in range(6):
            x_, z_ = -3.4 + k * 1.36, c - 1.45 - j * .98
            if j == 0 and k < 3:
                continue
            q = Part()
            q.lathe([(.44, 0), (.44, .10), (.36, .16)], "gloss", donker, 20, (0, 0, 0), 40), q.lathe([(.34, .10), (.34, .24), (.24, .34), (0, .37)], "glowpaint", rgb(kl[(k + j * 3) % 6], .55), 20, (0, 0, 0), 50)
            p.put(q, [(x_, yv + .06, z_)], R=rotx(-PI / 2))
    for k in range(9):
        p.box(-3.7 + k * .40, -3.42 + k * .40, yv, yv + .16, c - 1.75, c - 1.1 + .28 * math.sin(k * 1.1), "glowpaint", rgb(kl[2 if k < 5 else 1 if k < 7 else 0], .6), .03)

    # ---- the head
    q = Part()
    q.lathe([(2.3, 0), (2.3, .3), (1.7, .4), (1.7, .62), (2.1, .7), (2.1, .92), (1.7, 1.0), (1.7, 1.4)], "gloss", donker, 32, (0, -4.6, .4), 40)
    hw, hh, y0, y1, zz = 5.6, 6.2, -9.0, -.3, 1.5
    kop = rond(rechthoek(-hw, hw, zz + hh, zz), 1.3, n=8)
    P = [np.column_stack([dij(kop, d)[:, 0], np.full(len(kop), y), dij(kop, d)[:, 1]]) for d, y in ((-.55, y0), (-.15, y0 + .18), (0, y0 + .55), (0, y1 - .55), (-.15, y1 - .18), (-.55, y1))]
    G = np.array(P)
    q.sheet(np.concatenate([G, G[:, :1]], 1), "gloss", licht, None, 40, flip=True)
    upright(q, dij(kop, -.55)[::-1], (), y1, .02, "gloss", licht), q.put(upright(Part(), dij(kop, -.55)[::-1], (), 0, .02, "gloss", licht), [(0, y0, 0)], PI)
    for e in (-1, 1):                                      # eyes
        v = Part()
        v.lathe([(1.62, 0), (1.62, .42), (1.50, .54), (1.34, .46), (1.34, .20)], "gloss", geel, 40, (0, 0, 0), 40), v.lathe([(1.36, .22), (0, .22)], "glow", rgb("#fff6d8", .75), 40, (0, 0, 0))
        v.lathe([(.72, .22), (.72, .30), (.60, .36), (0, .38)], "gloss", "#16222c", 30, (.10 * -e, -.12, 0), 50)
        ell(v, (.10 * -e + .24, -.34, .40), (.20, .20, .06), WHITE, "gloss", 14, 8), ell(v, (.10 * -e - .20, .12, .38), (.09, .09, .04), WHITE, "gloss", 10, 7)
        q.put(v, [(e * 2.35, y1, zz + 3.75)], R=rotx(-PI / 2))
        q.sweep(curve([(e * 1.2, y1 + .2, zz + 5.52 - (.0 if e < 0 else .1)), (e * 2.4, y1 + .25, zz + 5.80), (e * 3.6, y1 + .2, zz + 5.42)], 12), rect(-.16, .16, -.12, .12), "gloss", donker, up=(0, 1, 0))
        q.cyl((e * hw, -4.6, zz + 3.4), (e * (hw + .55), -4.6, zz + 3.4), 1.25, "gloss", blauw, 28), q.cyl((e * (hw + .5), -4.6, zz + 3.4), (e * (hw + .95), -4.6, zz + 3.4), .8, "gloss", geel, 24), q.ball((e * (hw + .98), -4.6, zz + 3.4), .42, "glow", rgb("#ff6a4a", .8), 16, 10)
        q.pipe(curve([(e * 1.9, -4.6, zz + hh - .1), (e * 2.3, -4.6, zz + hh + 1.0), (e * 3.1, -4.6, zz + hh + 2.2)], 14), .12, "gloss", donker, 10), q.ball((e * 3.12, -4.6, zz + hh + 2.4), .42, "glow", rgb("#8fe8ff" if e < 0 else "#ffd84a", .9), 18, 12)
        for k in range(3):
            a = (1.9 + .13 * k, 2.02 + .16 * k, 2.2 + .26 * k)[k]
            q.lathe([(.26, -.05), (.30, 0), (.26, .05)], "gloss", geel, 16, (e * a, -4.6, zz + hh + .35 + .5 * k), 60)
    ell(q, (0, y1 + .15, zz + 2.75), (.42, .42, .42), rood, "gloss", 20, 14)
    lach = [(x_, zz + .95 + .52 * (x_ / 2.9) ** 2) for x_ in np.linspace(-2.9, 2.9, 15)]             # a smile of lights
    rand = np.array([(x_, z_ + .52) for x_, z_ in lach][::-1] + [(x_, z_ - .52) for x_, z_ in lach])
    upright(q, rand if area(rand) > 0 else rand[::-1], (), y1 + .14, .16, "gloss", donker)
    for k in range(8):
        x_ = -2.36 + k * .675
        q.box(x_ - .25, x_ + .25, y1 + .1, y1 + .24, zz + .62 + .52 * (x_ / 2.9) ** 2, zz + 1.28 + .52 * (x_ / 2.9) ** 2, "glowpaint", rgb("#ffffff", .5), .06)
    p.put(q, [(0, 0, z)])

    # ---- the arms: the left one holds a flower, the right one waves
    def buis(a, b, r=.95, p=p):
        a, b = np.array(a, float), np.array(b, float)
        n = max(2, int(np.linalg.norm(b - a) / .72))
        p.cyl(a, b, r * .80, "gloss", donker, 20)
        for k in range(n):
            m = a + (b - a) * (k + .5) / n
            u = (b - a) / np.linalg.norm(b - a) * .24
            p.cyl(m - u, m + u, r, "gloss", (licht, blauw)[k % 2], 24)
    y = -3.4
    for e in (-1, 1):
        p.cyl((e * bx, y, z - 1.9), (e * (bx + .7), y, z - 1.9), 1.9, "gloss", geel, 32), p.ball((e * (bx + 1.75), y, z - 1.9), 1.62, "gloss", blauw, 28, 18)
    s = bx + 1.9
    buis((-s, y, z - 3.2), (-s, y + .2, z - 7.4)), p.ball((-s, y + .2, z - 7.9), 1.15, "gloss", geel, 24, 16), buis((-s, y + .3, z - 8.4), (-s, y + 1.1, 4.6)), p.ball((-s, y + 1.2, 4.1), 1.18, "gloss", blauw, 24, 16)
    buis((s, y, z - .6), (s, y, z + 3.2)), p.ball((s, y, z + 3.8), 1.15, "gloss", geel, 24, 16)
    g.plek["RobotArm"] = (s, y, z + 3.8)                   # from his elbow on he waves (IslandGevel.cpp)
    arm = Part()
    buis((0, 0, .5), (-.1, .6, 3.8), .95, arm), arm.ball((-.1, .7, 4.4), 1.18, "gloss", blauw, 24, 16)
    for k, a in enumerate((-.75, -.25, .25, .75)):         # his open hand
        b0 = np.array([-.1, .7, 4.8]) + [.95 * math.sin(a), 0, .55 * math.cos(a)]
        b1 = b0 + [1.0 * math.sin(a * 1.15) * .8, .06, 1.75 * math.cos(a * .9)]
        arm.cyl(b0, b1, .34, "gloss", licht, 16), arm.ball(b1, .36, "gloss", rood, 16, 10)
    for a in (-.62, 0., .62):                              # the other one, round the stalk of a sunflower
        b0 = np.array([-s, y + 1.2, 3.5]) + [.7 * math.sin(a), .35, 0]
        p.pipe(curve([b0, b0 + [.25 * math.sin(a), .75, -.55], b0 + [.0, 1.15, -1.1]], 9), .30, "gloss", licht, 12)
    v = Part()
    v.pipe(curve([(0, 0, 0), (.08, 0, 2.2), (-.05, .05, 4.4), (.0, .25, 6.2)], 24), .15, "gloss", "#4fae3a", 10)
    for zz_, e in ((1.5, 1), (2.6, -1)):
        ell(v, (e * .62, .05, zz_), (.70, .10, .28), "#5fc04a", "gloss", 18, 8, R=roty(-e * .45))
    b = Part()
    for k in range(16):
        a = k * PI / 8
        ell(b, (1.18 * math.cos(a), .04 * (k % 2), 1.18 * math.sin(a)), (.52, .07, .23), "#ffcf2e" if k % 2 else "#ffb01f", "gloss", 14, 7, R=roty(-a))
    ell(b, (0, .10, 0), (.80, .26, .80), "#7a4a22", "gloss", 26, 12)
    for e in (-1, 1):
        b.ball((e * .26, .33, .16), .09, "gloss", "#16181c", 10, 7)
    b.pipe(curve([(-.34, .30, -.16), (0, .36, -.36), (.34, .30, -.16)], 10), .045, "gloss", "#16181c", 6)
    v.put(b, [(0, .40, 6.7)], R=rotx(.18))
    p.put(v, [(-s, y + 2.15, .1)])
    vlaggetje(p, 9.6, -11.8, z + .4, 3.6, (rood, WHITE, geel), 1.6)
    airco(p, -8.4, -11.4, z + .45), airco(p, 8.0, -7.4, z + .45)
    mens(p, 9.0, -2.2, z + .46, rng, True, .95), mens(p, -8.8, -2.4, z + .46, rng, True, .8)
    g.doos(-bx, bx, -D, yv, z + .45), g.doos(-hw - 1., hw + 1., -9.0, -.3, z + 7.7, z + .4)
    g.doos(-s - 1.6, -bx, y - 1.6, y + 1.6, z - .3, 3.9), g.doos(bx, s + 1.6, y - 1.6, y + 1.6, z + 10.6, z - 3.6)
    g.lamp(0, .4, 2.8, 320., "#d8f2ff"), g.lamp(0, 1.4, z + 5.2, 1400., "#fff0c0", .8), g.lamp(-1.95, .6, c + .5, 420., "#ff5a6a", .5)
    for x in (-8.4, 8.4):
        g.lamp(x, .4, 3.6, 260., "#fff0d8")
    return [g.klaar(), ("RobotArm", arm)]


def lijst():
    return [("Taart", taart), ("Robot", robot)]
