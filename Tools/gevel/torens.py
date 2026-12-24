"""Five towers for the new city, each with an outline of its own: in terraces, twisted, with a garden, with a ball, and the tallest
with a needle and a lift of glass."""
from bouw import *


def muurbeeld(q, x0, x1, z0, z1, y, keus):
    """A painting as wide as the wall, cut out of coloured boards."""
    w, h, m = x1 - x0, z1 - z0, (x0 + x1) / 2
    lucht = ("#8fd4f0", "#1f3f78", "#f8b48a", "#bfe6d8", "#5a4a9a")[keus % 5]
    q.box(x0 - .06, x1 + .06, y, y + .05, z0 - .06, z1 + .06, "gloss", GOLD, .01)
    q.quad((m, y + .055, (z0 + z1) / 2), RIGHT, UP, w, h, "glowpaint", (0, 0, 1, 1), rgb(lucht, .34))
    laag = [0]

    def bord(o, col, g=.28):
        laag[0] += 1
        o = np.asarray(o, float)
        o = np.column_stack([np.clip(o[:, 0], x0, x1), np.clip(o[:, 1], z0, z1)])
        o = o[[k for k in range(len(o)) if np.linalg.norm(o[k] - o[k - 1]) > .004]]
        upright(q, o, (), y + .058 + .012 * laag[0], .02, "glowpaint", rgb(col, g))

    def rond_(x, z, r, col, rz=None, n=26, g=.28):
        bord([(x + r * math.cos(t), z + (rz or r) * math.sin(t)) for t in np.linspace(0, 2 * PI, n + 1)[:-1]], col, g)

    def heuvel(z, a, f, fase, col):
        xs = np.linspace(x0, x1, 25)
        bord([(x0, z0), (x1, z0)] + [(x, z0 + z + a * math.sin(x * f + fase)) for x in xs[::-1]], col)
    if keus % 5 == 0:                                      # a whale under the sun
        rond_(x0 + w * .82, z1 - h * .26, h * .15, "#ffd23f", g=.5)
        heuvel(h * .38, .05, 3.1, 0, "#2f7fc0")
        rond_(m - w * .08, z0 + h * .44, w * .22, "#2b4f86", h * .22)
        bord([(m + w * .10, z0 + h * .48), (m + w * .25, z0 + h * .56), (m + w * .33, z0 + h * .80), (m + w * .25, z0 + h * .72), (m + w * .17, z0 + h * .80), (m + w * .19, z0 + h * .62)], "#2b4f86")
        rond_(m - w * .12, z0 + h * .34, w * .15, "#e8f2f6", h * .09)
        rond_(m - w * .22, z0 + h * .50, .05, "#ffffff", g=.5, n=12)
        heuvel(h * .24, .06, 4.2, 1.2, "#4fa8e0")
    elif keus % 5 == 1:                                    # a rocket on its way to a planet with a ring
        for k in range(14):
            rond_(x0 + w * ((k * .377) % 1), z0 + h * (.12 + .8 * ((k * .618) % 1)), .025 + .02 * (k % 3), "#fff2c0", g=.7, n=7)
        rond_(x0 + w * .78, z0 + h * .62, h * .20, "#ff9a4a")
        rond_(x0 + w * .78, z0 + h * .62, h * .34, "#ffe08a", h * .05)
        c, s_ = x0 + w * .30, h * .30
        bord([(c - s_ * .8, z0 + h * .18), (c - s_ * .1, z0 + h * .30), (c - s_ * .5, z0 + h * .42)], "#ffc52e", .6)
        bord([(c - s_ * .55, z0 + h * .30), (c - s_ * .1, z0 + h * .22), (c + s_ * .75, z0 + h * .66), (c + s_ * .95, z0 + h * .88), (c + s_ * .5, z0 + h * .80), (c - s_ * .35, z0 + h * .48)], "#f4f6f7", .4)
        rond_(c + s_ * .32, z0 + h * .60, s_ * .15, "#3f9fd8", g=.4, n=16)
    elif keus % 5 == 2:                                    # hills with a big sun and a giraffe
        rond_(m, z0 + h * .50, h * .30, "#ffe07a", g=.6)
        heuvel(h * .34, .10, 1.7, .4, "#c86a8a")
        heuvel(h * .22, .08, 2.3, 2., "#7a4a8a")
        gx = x0 + w * .70
        bord([(gx, z0 + .1), (gx + .07, z0 + .1), (gx + .10, z0 + h * .30), (gx + .42, z0 + h * .30), (gx + .44, z0 + .1), (gx + .51, z0 + .1), (gx + .53, z0 + h * .42), (gx + .12, z0 + h * .46), (gx + .02, z0 + h * .84), (gx - .22, z0 + h * .80), (gx - .20, z0 + h * .74), (gx - .08, z0 + h * .74)], "#ffb84a", .4)
        for k in range(6):
            rond_(gx + .10 + .07 * (k % 5), z0 + h * (.34 + .05 * (k % 2)) + (0 if k < 5 else h * .2), .026, "#a8622a", n=8)
    elif keus % 5 == 3:                                    # balloons above a town
        for k in range(9):
            x, b_ = x0 + w * k / 9, w / 9 - .02
            t_ = z0 + h * (.20 + .16 * ((k * 5) % 3) / 2)
            bord([(x, z0), (x + b_, z0), (x + b_, t_), (x + b_ / 2, t_ + .16), (x, t_)], ("#e8604a", "#f3c86a", "#4f8fb0", "#f4efe2")[k % 4])
        for k, (u, v, r) in enumerate(((.2, .72, .17), (.52, .80, .13), (.80, .66, .19))):
            x, z = x0 + w * u, z0 + h * v
            bord([(x - .08, z - h * r * 1.5), (x + .08, z - h * r * 1.5), (x + .06, z - h * r * 1.2), (x - .06, z - h * r * 1.2)], "#8a5a34")
            rond_(x, z, h * r, ("#ff5f8f", "#ffc52e", "#e8362f")[k], h * r * 1.1)
            rond_(x, z, h * r * .36, "#ffffff", h * r * 1.08)
    else:                                                  # a dragon sleeps round the moon
        rond_(m, z0 + h * .55, h * .34, "#fff0b8", g=.6)
        pts = [(m + math.cos(t) * h * (.46 + .03 * math.sin(t * 9)), z0 + h * .52 + math.sin(t) * h * .40) for t in np.linspace(2.6, 7.6, 34)]
        dik = np.sin(np.linspace(.25, PI, 34)) * .13 + .02
        n_ = [unit(np.array(pts[min(k + 1, 33)]) - np.array(pts[max(k - 1, 0)])) for k in range(34)]
        bord([(a[0] - e[1] * d, a[1] + e[0] * d) for a, e, d in zip(pts, n_, dik)][::-1] + [(a[0] + e[1] * d, a[1] - e[0] * d) for a, e, d in zip(pts, n_, dik)], "#5fc88a")
        rond_(pts[0][0], pts[0][1], .20, "#5fc88a", .16)
        rond_(pts[0][0] - .05, pts[0][1] + .04, .03, "#1c1a1e", n=8)
        heuvel(h * .10, .05, 3., 0, "#3f3478")


TOETS = ("#ff4b3e", "#ff9a2e", "#ffd92e", "#5fd35a", "#35c4c0", "#4a8cff", "#9a62e8", "#ff6fb0")


def ballenautomaat(q, x, y, z=0.):
    """A machine as tall as he is, full of balls: he touches it and out they roll."""
    q.lathe([(0, 0), (.42, 0), (.44, .06), (.36, .14), (.33, .55), (.40, .72), (.40, .80), (0, .80)], "gloss", "#e8362f", 22, (x, y, z), 30)
    q.lathe([(.40, .78), (.45, .80), (.45, .86), (.40, .88)], "gloss", GOLD, 22, (x, y, z))
    q.box(x - .13, x + .13, y + .28, y + .40, z + .20, z + .42, "gloss", "#3a2a2a", .02)
    q.box(x - .16, x + .16, y + .28, y + .56, z + .14, z + .20, "gloss", GOLD, .02)
    q.cyl((x, y + .36, z + .60), (x, y + .44, z + .60), .07, "gloss", GOLD, 12)
    r = np.random.default_rng(int(abs(x) * 97) + 5)
    for k in range(64):                                    # the balls lie against the inside of a globe that is only suggested
        a, h = k * 2.39996, 1 - 2 * (k + .5) / 64
        R = .40 * math.sqrt(max(0, 1 - h * h))
        if h > .72:
            continue
        ell(q, (x + R * math.cos(a), y + R * math.sin(a), z + 1.32 + .42 * h), (.085, .085, .085), TOETS[int(r.integers(0, 8))], "gloss", 8, 6)
    q.lathe([(.30, 1.60), (.36, 1.63), (.34, 1.72), (.18, 1.82), (.05, 1.86), (.05, 1.92), (0, 1.94)], "gloss", "#e8362f", 22, (x, y, z), 40)
    for k in range(6):
        a = k * PI / 3
        q.pipe(curve([(x + .43 * math.cos(a), y + .43 * math.sin(a), z + .86), (x + .52 * math.cos(a), y + .52 * math.sin(a), z + 1.3), (x + .34 * math.cos(a), y + .34 * math.sin(a), z + 1.66)], 8), .014, "gloss", GOLD, 5)


def springbank(q, x, y, b=1.7, col="#3f8fd0"):
    """A sofa with fat cushions: it bounces (IslandGevelHal.cpp)."""
    q.box(x - b / 2, x + b / 2, y - .42, y + .42, .10, .30, "fabric", tone(col, .8), .05)
    for s in (-1, 1):
        q.box(x + (s * b / 4) - b / 4 + .02, x + (s * b / 4) + b / 4 - .02, y - .28, y + .44, .28, .47, "fabric", col, .07)
        q.box(*sorted((x + s * b / 2, x + s * (b / 2 + .18))), y - .44, y + .44, .06, .66, "fabric", tone(col, 1.12), .07)
        for t in (-.36, .36):
            q.cyl((x + s * (b / 2), y + t, 0), (x + s * (b / 2), y + t, .12), .03, "wood", "#7a4a2a", 7)
    q.box(x - b / 2, x + b / 2, y - .52, y - .28, .28, .98, "fabric", tone(col, 1.12), .08)
    ell(q, (x - b * .28, y - .18, .64), (.20, .08, .19), "#ffc52e", "fabric", 12, 8)
    ell(q, (x + b * .30, y - .18, .63), (.19, .08, .18), "#ff7fa8", "fabric", 12, 8)


def inrichting(q, b, h, r, kleur, b2, keus, licht="#fff0d8", slot="ruit13", D=3.5):
    """What is in a hall behind a front: painted wall, a floor that plays, a machine with balls, a sofa; he can walk in (kuil)."""
    muur = ("#f3e4c8", "#dbe8ee", "#f6d9c8", "#dfe9d4", "#e6def0")[keus]
    q.box(-b / 2, b / 2, -D - .1, -D, 0, h, "glowpaint", rgb(muur, .22), 0)
    q.box(-b / 2, b / 2, -D, -.1, h - .3, h - .2, "paint", WHITE, 0)
    for x in np.linspace(-b / 2 + 1.5, b / 2 - 1.5, max(2, int(b / 3))):
        q.box(x - .8, x + .8, -2.1, -1.7, h - .35, h - .3, "glow", rgb(licht), 0)
    q.box(-b / 2, b / 2, -D, .0, -.02, .012, "gloss", "#efe9dc", 0)
    for s in (-1, 1):
        q.box(s * b / 2, s * (b / 2 - .15), -D, 0, 0, h, "paint", kleur, 0)
        x = s * (b / 2 - .62)
        q.lathe([(0, 0), (.26, 0), (.36, .55), (0, .50)], "gloss", WHITE, 16, (x, -.72, 0))
        groen(q, (x - .42, -1.14, .55), (x + .42, -.32, 2.2), 150, r, .24)
    if b2:
        for k in range(8):                                 # the floor that plays: eight tiles from the door to the wall
            q.box(-.92, .92, -.32 - .36 * k - .34, -.32 - .36 * k, .0, .022, "gloss", TOETS[k], .006)
        vrij = b / 2 - 1.0
        muurbeeld(q, -min(vrij, 2.7), min(vrij, 2.7), 1.25, h - .75, -D, keus)
        ballenautomaat(q, -max(1.55, min(2.2, b / 2 - .85)), -D + .68)
        springbank(q, max(1.95, min(2.5, b / 2 - 1.15)), -D + .62, 1.4, ("#3f8fd0", "#e8604a", "#3f9a6a", "#8a5ac8", "#ff9a3f")[keus])
    else:
        q.quad((0, -D + .02, h * .45), RIGHT, UP, b * .55, h * .72, slot, (0, 0, 1, 1))
    if b2:
        kuil(q, b - .3, D, h - .3, b2)


def lobby(tekst=None, kleur="#2f3a42", b2=2.2, h1=4.4, slot="ruit13", licht="#fff0d8", letter=WHITE):
    """The hall of a modern tower. He can walk in: the doors slide, the floor plays a tune, a machine with balls, a sofa to jump on."""
    def maak(q, b, h, r):
        inrichting(q, b, h, r, kleur, b2, int(sum(ord(c) for c in (tekst or kleur))) % 5, licht, slot)
        for s in (-1, 1):                                  # glass, seen by its sill, its rail and the dots on it
            u0, u1 = sorted((s * (b2 / 2 + .06), s * (b / 2 - .1)))
            if u1 - u0 > .3:
                q.box(u0, u1, -.12, .03, 0, .16, "paint", kleur, .01)
                q.box(u0, u1, -.07, -.03, .96, 1.02, "gloss", GOLD, 0)
                for k in range(int((u1 - u0) / .24)):
                    q.lathe([(0, 0), (.055, 0), (.055, .012), (0, .012)], "gloss", TOETS[k % 8], 10, (0, 0, 0)) if False else q.box(u0 + .12 + k * .24 - .045, u0 + .12 + k * .24 + .045, -.056, -.044, 1.14, 1.23, "gloss", TOETS[k % 8], .02)
        n = max(4, int(round(b / 1.5)))
        for k in range(n + 1):
            x = -b / 2 + b * k / n
            if abs(x) > b2 / 2 - .05 or b2 == 0:
                q.box(x - .04, x + .04, -.14, .05, 0, h - .2, "paint", kleur, .01)
        for x in (-b2 / 2, b2 / 2):
            q.box(x - .06, x + .06, -.16, .08, 0, 2.7, "gloss", GOLD, .01)
        q.box(-b2 / 2, b2 / 2, -.16, .08, 2.6, 2.75, "gloss", GOLD, .01)
        q.box(-b / 2, b / 2, -.16, .06, h - .3, h, "paint", kleur, .01)
        q.box(-b2 / 2 - .8, b2 / 2 + .8, -.1, 1.7, 3.0, 3.16, "gloss", kleur, .03)
        q.box(-b2 / 2 - .7, b2 / 2 + .7, 0, 1.6, 2.97, 3.0, "glow", rgb(licht), 0)
        if tekst:
            lang = words(q, tekst, 0, 1.72, 3.40, .46, letter, .07, wide=b2 + 3)
            q.box(-lang / 2 - .20, lang / 2 + .20, 1.63, 1.715, 3.14, 3.68, "gloss", kleur, .03)       # a board behind the letters: white ones against a light front could not be read
            q.box(-lang / 2 - .23, lang / 2 + .23, 1.62, 1.725, 3.67, 3.71, "gloss", GOLD, .008)
    maak.deur = lambda w: (0., max(3., b2 + 1.6))
    return maak


def terras():
    """The mountain: every three floors a step back, with woods, pools and tents on the steps and a tent on top."""
    w, d = 22.4, 22.9
    g = Gebouw("Terras", w, d, 91)
    p, rng = g.p, g.rng
    H, S = 5.2, 3.5
    wit, hout, fr = "#f6f4ee", "#c98f56", "#33403e"
    o = rond(blokvorm(w, d), 1.6, n=4)
    kort = lambda L: L < 1.0
    g.ring(o, 0, H, lambda i, L: [glasvak("#33403e", hout, "kantoor", n=1, band=.5)] if kort(L) else [lobby("DE BERG", "#33403e", 2.4)] if L > 15 and o[i][1] > -.1 else [glasvak("#33403e", hout, "kantoor", n=2, band=.5)] * max(1, int(L / 3.2)))
    lo = loggia("stuc", wit, 1.4, fr, "glas", "#bfe6e0", vol=.7, dicht=.10, plafond=hout, uit=.5, vloer=WHITE)
    ra = raamvak("stuc", wit, 2.6, .35, 3.0, soort="strak", lintel=None, sill=None, frame=fr, kans=.6)
    rh = raamvak("wood", hout, 2.3, .35, 3.0, soort="strak", lintel=None, sill=None, frame=fr, kans=.6)
    kl = glasvak(wit, wit, "kamer", n=1, band=.35, vinuit=.03)
    z = H
    stap = [(0, 0, 0, 0, 5), (0, 1.9, 2.8, 0, 4), (1.6, 3.6, 5.2, 2.2, 3), (3.4, 5.2, 7.4, 4.4, 3), (5.4, 6.8, 9.4, 6.6, 2)]    # left, right, front, back, floors
    for j, (l, r_, v, a, n) in enumerate(stap):
        q = rond(rechthoek(-w / 2 + l, w / 2 - r_, -v, -d + a), 1.6, n=4)
        for e in range(n):
            g.ring(q, z + S * e, S, lambda i, L: [kl] if kort(L) else [(lo if (m + e + j) % 2 else (ra if (m + j) % 3 else rh)) for m in range(max(1, int(round(L / 3.7))))])
            strook(p, q, [(.0, -.16), (.55, -.14), (.55, .12), (0, .14)], "paint", WHITE, z=z + S * e)
        z += S * n
        strook(p, q, [(-.02, -.2), (.6, -.18), (.6, .22), (-.02, .24)], "paint", WHITE, z=z)
        p.plate(q, (), z + .1, .3, "teak" if j % 2 == 0 else "stone", WHITE if j % 2 == 0 else "#d8d2c4")
        glaswand(p, dij(q, .45), z + .2, 1.0, "#bfe6e0", closed=True)
        if j < len(stap) - 1:
            l1, r1, v1, a1, _ = stap[j + 1]
            z1 = z + .1
            # the garden on the step: front, and the right side
            x0, x1 = -w / 2 + l + .8, w / 2 - r_ - .8
            if v1 - v > 1.5:
                plantenbak(p, x0, x1 - 1, -v - .75, -v - .15, z1, .5, rng, (WHITE, hout)[j % 2], .5)
                for x in np.linspace(x0 + 1.2, x1 - 1.6, 4):
                    k = rng.random()
                    if k < .45:
                        boompje(p, x, -v - 1.7, z1, rng.uniform(.75, 1.05), rng.uniform(1.4, 2.0), rng, LOOF[rng.integers(0, 3)])
                    elif k < .8:
                        p.put(parasol(("#e8452e", "#ffc52e", "#2f8fd0")[rng.integers(0, 3)], "#fff6e2", 1.15, 2.3), [(x, -v - 1.75, z1)])
                        p.put(chair("#ffffff"), [(x - .7, -v - 1.6, z1), (x + .7, -v - 1.6, z1)], [PI / 2, -PI / 2])
                        p.put(table(.32), [(x, -v - 1.75, z1)])
            if r1 - r_ > 1.4:
                for y in np.linspace(-v - 4, -d + a + 3, 4):
                    boompje(p, w / 2 - r_ - .85, y, z1, rng.uniform(.6, .8), rng.uniform(1.3, 1.9), rng, LOOF[rng.integers(0, 3)])
    # a pool on the first step that hangs over the front, a tipi on the top
    zz = H + S * 5 + .1
    p.box(3.2, 8.4, -2.3, .35, zz - .25, zz + .75, "darkglass", rgb("#7fd8ea"), .03)
    p.box(3.3, 8.3, -2.2, .25, zz + .70, zz + .76, "glow", rgb("#5fd4ea", .25), 0)
    for x in (4.4, 6.9):
        ell(p, (x, -1.0, zz + .82), (.42, .42, .12), ("#ff7fa8", "#ffd23f")[x > 5], "gloss", 16, 7)
    q = stap[-1]
    c = ((-w / 2 + q[0] + w / 2 - q[1]) / 2, (-q[2] - d + q[3]) / 2)
    p.lathe([(2.2, 0), (.12, 4.6), (0, 4.6)], "fabric", "#fff1d8", 10, (*c, z + .1), 20)
    for k in range(5):
        a = k * 2 * PI / 5
        p.cyl((c[0] + 2.25 * math.cos(a), c[1] + 2.25 * math.sin(a), z + .1), (c[0] - .4 * math.cos(a), c[1] - .4 * math.sin(a), z + 5.6), .05, "wood", hout, 6)
    for zz_, cc in ((.9, "#e8453a"), (2.2, "#2f8fb0")):
        r0, r1 = 2.2 - 2.08 * zz_ / 4.6 + .02, 2.2 - 2.08 * (zz_ + .4) / 4.6 + .02
        p.lathe([(r0, zz_), (r1, zz_ + .4)], "fabric", cc, 10, (*c, z + .1), 20)
    p.lathe([(0, 0), (.55, 0), (.55, 1.6), (.05, 2.2)], "glow", rgb("#ffd08a", .6), 8, (c[0], c[1] + 1.55, z + .12))
    garland(p, (c[0] - 3, c[1] + 2.6, z + 2.6), (c[0] + 3, c[1] + 2.6, z + 2.6), .5, .5, ("#ffdca0", "#ffb0d0", "#a8ecff"), .06)
    for x in (c[0] - 3, c[0] + 3):
        p.cyl((x, c[1] + 2.6, z + .1), (x, c[1] + 2.6, z + 2.7), .04, "paint", WHITE, 6)
    z1 = H
    for l, r_, v, a, n in stap:
        z1 += S * n
        g.doos(-w / 2 + l, w / 2 - r_, -d + a, -v, z1 + .1)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8")
    g.top = (c[0], c[1], z + .2, 2.)
    return g.klaar()


def draai_():
    """The candy cane: a tower that turns a quarter between its foot and its roof, white floors with bands of colour between them."""
    w = d = 21.9
    g = Gebouw("Draai", w, d, 92)
    p, rng = g.p, g.rng
    H, S, n = 5.6, 3.45, 20
    m = np.array([0, -d / 2])
    # a foot that fills the plot
    o = rond(blokvorm(w, d), 3.0, n=5)
    kort = lambda L: L < 1.2
    g.ring(o, 0, H, lambda i, L: [glasvak("#e9f0f2", "#1f6f8a", "kantoor", n=1, band=.4)] if kort(L) else [lobby("DE ZUURSTOK", "#1f5f7a", 2.6)] if o[i][1] > -.1 and L > 10 else [glasvak("#e9f0f2", "#1f6f8a", "kantoor", n=2, band=.4)] * 5)
    strook(p, o, [(0, -.4), (.5, -.36), (.5, .2), (-.2, .24)], "gloss", WHITE, z=H)
    p.plate(o, (), H + .1, .4, "stone", "#d8d2c4")
    for a in np.arange(4) * PI / 2 + PI / 4:
        c = m + 12.6 * np.array([math.cos(a), math.sin(a)])
        boompje(p, *c, H + .1, 1.0, 1.6, rng, LOOF[0])
    vorm = rond(np.array([(-7.9, 7.9), (7.9, 7.9), (7.9, -7.9), (-7.9, -7.9)]), 2.6, n=4)
    K = len(vorm)
    kleur = ["#e8362f", "#ff7a2e", "#ffc52e", "#4fb85a", "#2f9fd8", "#7a5bd0", "#e85fa8"]
    draaiing = PI / 2
    stap = draaiing / n
    for e in range(n + 1):
        a = -stap * e
        q = draai(vorm, a) + m
        z = H + .1 + S * e
        # the slab: a balcony all round, and a coloured edge
        lip = dij(q, 1.0)
        p.plate(lip, (), z + .14, .34, "paint", WHITE)
        strook(p, lip, [(0, -.24), (.05, -.22), (.05, .12), (0, .14)], "gloss", kleur[(e // 3) % 7], z=z)
        if e == n:
            break
        glaswand(p, dij(lip, -.10), z + .14, .95, "#cfeaf0", "#f4f6f7", closed=True)
        L = np.linalg.norm(np.roll(q, -1, 0) - q, axis=1)
        g.ring(q, z + .14, S - .34, lambda i, l: [glasvak("#f4f6f7", "#bfe0ea", "kantoor", n=1, band=.12, vinuit=.03)] if l < 2 else [glasvak("#f4f6f7", "#bfe0ea", "kamer", n=1, band=.12, vinuit=.03)] * 4, soorten=4)
        # somebody's things, two per floor
        for _ in range(3):
            i = int(rng.integers(0, 4)) * 5
            u, v = q[(i + 4) % K], q[(i + 5) % K]
            t = rng.uniform(.15, .85)
            nn = unit(np.array([-(v - u)[1], (v - u)[0]]))
            c = u + (v - u) * t + nn * .5
            k = rng.random()
            if k < .6:
                p.lathe([(0, 0), (.2, 0), (.26, .36), (.2, .36), (0, .3)], "gloss", kleur[int(rng.integers(0, 7))], 12, (*c, z + .14))
                groen(p, (c[0] - .32, c[1] - .32, z + .45), (c[0] + .32, c[1] + .32, z + 1.5), 60, rng, .2)
            else:
                p.put(chair(kleur[int(rng.integers(0, 7))]), [(*c, z + .14)], float(rng.uniform(0, 6)))
    # a lollipop on the roof that everybody sees
    z = H + S * n + .3
    p.lathe([(2.4, 0), (2.4, 2.4), (2.6, 2.5), (2.6, 2.7), (0, 2.7)], "stuc", WHITE, 32, (*m, z))
    p.cyl((*m, z + 2.6), (*m, z + 7.4), .22, "gloss", WHITE, 14)
    q = Part()
    N = 72
    t = np.linspace(0, 6 * PI, N)
    for k, c in enumerate(("#e8362f", "#ffffff")):
        r = .12 + (t / (6 * PI)) * 2.7
        r2 = r + .43
        A = np.column_stack([r * np.cos(t + k * PI), r * np.sin(t + k * PI)])
        B = np.column_stack([r2 * np.cos(t + k * PI), r2 * np.sin(t + k * PI)])
        for s in (-1, 1):
            q.sheet(np.stack([np.column_stack([A, np.full(N, s * .34)]), np.column_stack([B, np.full(N, s * .30)])], 1), "gloss", c, two=True)
    q.lathe([(3.0, -.30), (3.18, -.18), (3.22, 0), (3.18, .18), (3.0, .30)], "gloss", "#e8362f", 48, hard=70)
    p.put(q, [(*m, z + 10.0)], R=STAND)
    for k in range(4):
        a = k * PI / 2
        c = m + 5.2 * np.array([math.cos(a), math.sin(a)])
        airco(p, *c, z - .1, a) if k % 2 else plantenbak(p, c[0] - 1.6, c[0] + 1.6, c[1] - .5, c[1] + .5, z - .1, .6, rng, WHITE, .6)
    g.doos(-w / 2, w / 2, -d, 0, H + .1)
    h1 = (H + S * n * .5, H + S * n + .3)
    g.doos(-9.0, 9.0, -d / 2 - 9.0, -d / 2 + 9.0, h1[1])
    g.doos(-2.5, 2.5, -d / 2 - 2.5, -d / 2 + 2.5, z + 2.7)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8")
    return g.klaar()


def tuin_():
    """The wood in the sky: balconies that stick out on every side with whole trees on them, birds' houses and a hammock."""
    w, d = 22.4, 22.9
    g = Gebouw("Tuin", w, d, 93)
    p, rng = g.p, g.rng
    H, S, n = 5.0, 3.4, 15
    hout, gr = "#b9793f", "#e9e4d8"
    o = blokvorm(w, d)
    k_ = dij(o, -2.6)
    g.ring(o, 0, H, lambda i, L: [(pui(15, "PLANTEN", "#3f6a4a", "#22402c", "#f3ead2", "#3fa06a", "#fff6e6"), 7.4), (lobby("HET BOS", "#3a2a1c", 2.2), 7.6), (pui(1, "KOFFIE", "#6a4a30", "#3a2618", "#f3ead2", "#c8702a", "#fff6e6"), 7.4)] if i == 0 else [glasvak("#3a2a1c", hout, "kantoor", n=2, band=.6, bandmat="wood")] * 5)
    strook(p, o, [(0, -.5), (.35, -.45), (.35, .1), (0, .14)], "wood", hout, z=H)
    p.plate(o, (), H + .06, .3, "stone", "#d2ccbe")
    ra = raamvak("wood", hout, 2.4, .12, 2.9, soort="strak", lintel=None, sill=None, frame="#2f2a24", kans=.6)
    rb = glasvak("#2f2a24", hout, "kamerbreed", n=1, band=.12, bandmat="wood", vinuit=.02)
    W = [k_[1][0] - k_[0][0], k_[1][1] - k_[2][1]]
    for e in range(n):
        z = H + .06 + S * e
        g.ring(k_, z, S, lambda i, L: [(ra if (m + e) % 2 else rb) for m in range(5)])
        strook(p, k_, [(0, -.12), (.25, -.10), (.25, .10), (0, .12)], "stone", gr, z=z)
        # balconies on alternate places
        for i in range(4):
            a, b = k_[i], k_[(i + 1) % 4]
            L = np.linalg.norm(b - a)
            yaw = math.atan2((b - a)[1], (b - a)[0])
            nr = 2
            for j in range(nr):
                br = float(rng.uniform(5.2, 7.2))
                c = (j + .5) / nr * L + (.9 if (e + i) % 2 else -.9)
                c = min(L - br / 2 + 1.6, max(br / 2 - 1.6, c))
                uit = 2.4 if (e + j) % 2 else 2.05
                q = Part()
                q.box(-br / 2, br / 2, -.1, uit, -.14, .12, "stone", gr, .03)
                q.box(-br / 2, br / 2, uit - .62, uit, .12, .78, "stone", gr, .03)
                groen(q, (-br / 2 + .1, uit - .6, .74), (br / 2 - .1, uit + .1, 1.15), int(br * 38), rng, .2)
                groen(q, (-br / 2 + .2, uit - .05, -.35), (br / 2 - .2, uit + .16, .75), int(br * 13), rng, .19)
                if rng.random() < .6:
                    bloesem(q, (-br / 2 + .1, uit - .6, .85), (br / 2 - .1, uit + .1, 1.25), int(br * 6), rng, COLS[rng.integers(0, 4)], 1.6)
                glaswand(q, [(-br / 2 + .04, 0), (-br / 2 + .04, uit - .6)][::1], .12, 1.0)
                glaswand(q, [(br / 2 - .04, uit - .6), (br / 2 - .04, 0)], .12, 1.0)
                boompje(q, float(rng.uniform(-br / 2 + .9, br / 2 - .9)), uit - .55, .7, float(rng.uniform(.85, 1.25)), float(rng.uniform(1.1, 1.9)), rng, LOOF[int(rng.choice([0, 0, 1, 2, 2, 3]))], .06, .8)
                kk = rng.random()
                if kk < .3:
                    spullen(q, -br / 2 + .2, br / 2 - .2, .1, uit - .7, .12, rng)
                elif kk < .42:                             # a hammock
                    q.sheet([[(u * 1.3, .75 + v * .32, 1.15 - .55 * (1 - u * u) + .10 * v * v) for v in (-1, -.5, 0, .5, 1)] for u in np.linspace(-1, 1, 11)], "fabric", ("#ff7fa8", "#ffd23f", "#36a6c8")[int(rng.integers(0, 3))], two=True)
                    for s in (-1, 1):
                        q.cyl((s * 1.3, .75, 1.15), (s * 1.8, .75, 1.6), .02, "wood", hout, 5)
                        q.cyl((s * 1.8, .75, .12), (s * 1.8, .75, 1.75), .05, "wood", hout, 7)
                elif kk < .52:                             # a bird house on a pole
                    q.cyl((br / 2 - .5, .5, .1), (br / 2 - .5, .5, 1.6), .035, "wood", hout, 6)
                    q.box(br / 2 - .68, br / 2 - .32, .34, .66, 1.6, 1.95, "paint", ("#e8362f", "#2f8fd0", "#ffd23f")[int(rng.integers(0, 3))], .01)
                    q.lathe([(.32, 0), (0, .3)], "wood", hout, 4, (br / 2 - .5, .5, 1.95), 20, turn=(PI / 4, 2 * PI + PI / 4))
                    q.cyl((br / 2 - .5, .66, 1.80), (br / 2 - .5, .67, 1.80), .06, "paint", "#24180e", 10)
                m = a + unit(b - a) * c
                zet(p, q, [(*m, z)], yaw, 0., rng)
    z = H + .06 + S * n
    strook(p, k_, [(0, -.12), (.3, -.10), (.3, .5), (-.3, .5), (-.3, .1)], "stone", gr, z=z)
    p.plate(dij(k_, -.2), (), z + .1, .3, "turf", "#6f9a4a")
    c = k_.mean(0)
    for a, r in ((.4, 4.6), (1.9, 5.0), (3.3, 4.4), (4.4, 5.4), (5.5, 4.2)):
        boompje(p, c[0] + r * math.cos(a), c[1] + r * math.sin(a), z + .1, 1.7, 2.4, rng, LOOF[int(a * 3) % 3], .14, .75)
    # a tree house on top
    p.cyl((*c, z), (*c, z + 5.4), .42, "bark", "#7a5a3a", 12)
    p.box(c[0] - 1.9, c[0] + 1.9, c[1] - 1.9, c[1] + 1.9, z + 3.2, z + 3.4, "wood", hout, .02)
    q = Part()
    slab(q, 3.0, 2.0, "wood", "#d9a05a", [(-.5, .5, .5, 1.5)], .12)
    q.box(-.5, .5, -.3, -.2, .5, 1.5, "glow", rgb("#ffdf9f", .7), 0)
    for a in range(4):
        zet(p, q, [(c[0] + 1.5 * math.sin(a * PI / 2), c[1] + 1.5 * math.cos(a * PI / 2), z + 3.4)], -a * PI / 2, 0.)
    schilddak(p, rechthoek(c[0] - 1.5, c[0] + 1.5, c[1] + 1.5, c[1] - 1.5), z + 5.4, 1.7, .4, "gloss", "#e8453a", 0.)
    leuning(p, rechthoek(c[0] - 1.85, c[0] + 1.85, c[1] + 1.85, c[1] - 1.85), z + 3.4, .8, hout, True, .3, "wood")
    for s in (-.25, .25):
        p.cyl((c[0] + 2.1 + .3, c[1] + s, z), (c[0] + 1.9, c[1] + s, z + 3.5), .04, "wood", hout, 6)
    p.cyls([(c[0] + 2.38 - .13 * k, c[1] - .25, z + .3 + k * .8) for k in range(4)], [(c[0] + 2.38 - .13 * k, c[1] + .25, z + .3 + k * .8) for k in range(4)], .03, "wood", hout, 6)
    g.doos(-w / 2, w / 2, -d, 0, H + .1)
    g.doos(-w / 2 + 2.6, w / 2 - 2.6, -d + 2.6, -2.6, z + .3)
    for x in (-7, 7):
        g.lamp(x, 1.4, 3.9, 260.)
    g.lamp(0, 1.0, 2.8, 300., "#fff0d8")
    return g.klaar()


def bol():
    """The tower that carries a ball: two slim blue wings, and high between them a globe with a restaurant that shines at night."""
    w = d = 29.9
    g = Gebouw("Bol", w, d, 94)
    p, rng = g.p, g.rng
    H, S = 6.0, 3.6
    m = np.array([0, -d / 2])
    o = rond(blokvorm(w, d), 5.0, n=7)
    kort = lambda L: L < 1.4
    bl, wit = "#2f8fc0", "#f2f6f8"
    g.ring(o, 0, H, lambda i, L: [glasvak(wit, bl, "kantoor", n=1, band=.5)] if kort(L) else [glasvak(wit, bl, "kantoor", n=2, band=.5)] * 2 + [(lobby("DE WERELDBOL", "#1f4a6a", 2.6), 9.0)] + [glasvak(wit, bl, "kantoor", n=2, band=.5)] * 2 if o[i][1] > -.1 and L > 10 else [glasvak(wit, bl, "kantoor", n=2, band=.5)] * 6)
    strook(p, o, [(0, -.5), (.7, -.4), (.7, .25), (0, .3)], "gloss", wit, z=H)
    p.plate(o, (), H + .1, .4, "stone", "#d8d2c4")
    dakterras(p, -6.5, 6.5, -4.6, -1.2, H + .1, rng, 3)
    # the wings: two lenses in plan, higher at the back
    n = 21
    for s in (-1, 1):
        a = np.linspace(-.80, .80, 11)
        R = 10.6
        buiten = np.array([(s * (R * math.cos(t) - 1.2), R * math.sin(t)) for t in a])
        binnen = np.array([(s * (5.2 + .9 * math.cos(t * 1.9) - .9), 7.5 * math.sin(t) / math.sin(.80)) for t in np.linspace(.78, -.78, 7)])
        q = np.vstack([buiten, binnen])
        if s > 0:
            q = q[::-1]
        # clockwise seen with x right and y up
        ar = np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1])
        if ar > 0:
            q = q[::-1]
        q = q + m
        nn = n if s > 0 else n - 4
        gv = glasvak(wit, bl, "kantoor", n=1, band=.62, vinuit=.16)
        for e in range(nn):
            g.ring(q, H + .1 + S * e, S, [[gv]] * len(q), soorten=4)
        zt = H + .1 + S * nn
        strook(p, q, [(0, 0), (.3, .05), (.3, 1.3), (-.3, 1.3), (-.3, .1)], "gloss", wit, z=zt)
        p.plate(dij(q, -.2), (), zt + .15, .2, "concrete", "#9aa2a6")
        c = q.mean(0)
        airco(p, c[0], c[1] - 1.6, zt + .15, PI / 2)
        p.lathe([(.16, 0), (.10, 6), (.03, 9), (0, 9)], "steel", "#dfe5e8", 10, (c[0], c[1] + 2.4, zt + .1))
        p.ball((c[0], c[1] + 2.4, zt + 9.1), .18, "lamp", rgb("#ff5a3a"), 8, 5)
    # the ball
    r = 8.4
    zc = H + S * 13.2
    c = np.array([0, m[1] + 4.6, zc])
    rows = 14
    P = [(r * math.cos(t), r * math.sin(t)) for t in np.linspace(-PI / 2, PI / 2, rows + 1)]
    seg = 32
    for j in range(rows):
        t0, t1 = -PI / 2 + PI * j / rows, -PI / 2 + PI * (j + 1) / rows
        mid = (t0 + t1) / 2
        if 5 <= j <= 8:                                    # the restaurant: rooms behind the glass
            for k in range(seg):
                a = (k + .5) * 2 * PI / seg
                u = np.array([math.sin(a), math.cos(a), 0]) * -1
                right = np.array([math.sin(a), -math.cos(a), 0])
                n_ = np.array([math.cos(a) * math.cos(mid), math.sin(a) * math.cos(mid), math.sin(mid)])
                up = unit(np.cross(n_, right)) * 1.
                if up[2] < 0:
                    up = -up
                b = 2 * r * math.cos(mid) * math.sin(PI / seg)
                h = 2 * r * math.sin((t1 - t0) / 2)
                p.quad(c + n_ * r * .985, right, up, b * 1.02, h * 1.02, "kantoor", (0, 0, 1, 1), rgb((1., .97, .9), float(rng.random())))
        else:
            wereld = (tone(bl, 1.0), "#3fae6a", tone(bl, 1.15), "#3f9fd0")
            p.lathe([(r * math.cos(t0), r * math.sin(t0)), (r * math.cos(t1), r * math.sin(t1))], "gloss", wereld[(j * 3 + 1) % 4] if j not in (0, 1) else "#1f6f9a", seg, tuple(c), 80)
        p.lathe([((r + .02) * math.cos(t1), (r + .02) * math.sin(t1) - .07), ((r + .13) * math.cos(t1), (r + .13) * math.sin(t1)), ((r + .02) * math.cos(t1), (r + .02) * math.sin(t1) + .07)], "gloss", wit, seg, tuple(c), 80)
    for k in range(16):
        a = k * PI / 8
        p.pipe([(c[0] + (r + .03) * math.cos(t) * math.cos(a), c[1] + (r + .03) * math.cos(t) * math.sin(a), c[2] + (r + .03) * math.sin(t)) for t in np.linspace(-PI / 2 + .1, PI / 2 - .1, 22)], .07, "gloss", wit, 6)
    # continents in relief, a ring of light, and the arms that hold it
    for t, a, s_ in ((.35, 1.6, 2.4), (.62, 2.3, 1.9), (.85, .8, 2.2), (-.45, 1.2, 2.2), (-.6, 2.6, 1.8), (.55, 3.9, 2.3), (-.5, 4.6, 2.2), (.9, 5.4, 1.7)):
        for k in range(5):
            tt, aa = t + rng.uniform(-.13, .13), a + rng.uniform(-.2, .2)
            q = c + (r + .02) * np.array([math.cos(tt) * math.cos(aa), math.cos(tt) * math.sin(aa), math.sin(tt)])
            nn = unit(q - c)
            ell(p, q, (s_ * .42, s_ * .42, .14), ("#4fb85a", "#7fc85a", "#e8c96a")[k % 3], "gloss", 14, 6, R=along((0, 0, 0), nn))
    p.lathe([(r + .9, -.18), (r + 1.5, -.16), (r + 1.55, 0), (r + 1.5, .16), (r + .9, .18), (r + .9, -.18)], "gloss", GOLD, 48, tuple(c), 60)
    looplicht(p, [(c[0] + (r + 1.6) * math.cos(a), c[1] + (r + 1.6) * math.sin(a), c[2]) for a in np.linspace(0, 2 * PI, 73)[:-1]], .13, ("#ffe08a",), 6)
    for s in (-1, 1):
        for zz in (-3.4, 3.4):
            p.pipe(curve([(c[0] + s * (r - 1.0), c[1] - 1.0, c[2] + zz), (c[0] + s * (r + .2), c[1] - 3.0, c[2] + zz * 1.05), (s * 8.0, m[1] - .5, c[2] + zz * 1.1)], 10), .34, "gloss", wit, 12)
    g.doos(-w / 2, w / 2, -d, 0, H + .1)
    for s in (-1, 1):
        a, b = sorted((s * 4.4, s * 9.4))
        g.doos(a, b, -d / 2 - 7.4, -d / 2 + 7.4, H + S * (n if s > 0 else n - 4) + 1.3)
    q = r * .8
    g.doos(-q, q, c[1] - q, c[1] + q, zc + r * .92, zc - r * .9)
    g.lamp(0, 1.0, 2.8, 380., "#fff0d8")
    g.plek["Bol"] = tuple(c)
    return g.klaar()


def naald():
    """The needle: the tallest of all. Three petals of glass that lean together, a deck with a view, a glass lift on the front
    and a needle of light on top. The lift cage is a part of its own (los.py) and goes up and down along the rails."""
    w = d = 29.4
    g = Gebouw("Naald", w, d, 95)
    p, rng = g.p, g.rng
    H, S = 7.0, 4.0
    m = np.array([0, -d / 2])
    wit, bl, dk = "#f4f7f9", "#3f9fb8", "#1f3a4a"
    o = rond(blokvorm(w, d), 7.0, n=9)
    kort = lambda L: L < 1.6
    gr = glasvak(wit, dk, "kantoor", n=1, band=.5)
    g.ring(o, 0, H, lambda i, L: [gr] if kort(L) else [(lobby(None, dk, 0, slot="ruit13"), None)] if o[i][1] > -.1 and L > 8 else [glasvak(wit, dk, "kantoor", n=2, band=.5)] * 4)
    strook(p, o, [(0, -.6), (1.3, -.35), (1.3, .1), (0, .35)], "gloss", wit, z=H)
    p.plate(o, (), H + .2, .5, "stone", "#d8d2c4")
    langs(p, dij(o, 1.32), 1.5, lambda q: q.ball((0, 0, 0), .09, "lamp", rgb("#ffe2a0"), 8, 5), H - .12)
    # the shaft: a rounded triangle that gets slimmer, turned a little per floor
    n = 34
    basis = rond(np.array([(10.6 * math.cos(a), 10.6 * math.sin(a)) for a in PI / 2 - np.arange(3) * 2 * PI / 3]) * [1, 1], 4.6, n=6)
    slank = lambda e: .92 * (1 - .56 * (e / n) ** 1.35)
    zt = H + .2 + S * n
    K = len(basis)
    ring = [basis * slank(e) + m for e in range(n + 1)]
    for e in range(n):
        q0, q1 = ring[e], ring[e + 1]
        z = H + .2 + S * e
        for i in range(K):
            a, b, c, dd = [np.append(v, z_) for v, z_ in ((q0[i], z), (q0[(i + 1) % K], z), (q1[(i + 1) % K], z + S), (q1[i], z + S))]
            L = np.linalg.norm(b - a)
            stuk = max(1, int(round(L / 2.6)))
            for k in range(stuk):
                u0, u1 = k / stuk, (k + 1) / stuk
                P = np.array([a + (b - a) * u0, a + (b - a) * u1, dd + (c - dd) * u1, dd + (c - dd) * u0])
                f = .20
                Q = np.array([P[0] + (P[3] - P[0]) * f, P[1] + (P[2] - P[1]) * f, P[2], P[3]])
                nn = unit(np.cross(P[1] - P[0], P[3] - P[0]))
                t = np.array([(0, 1, 2), (0, 2, 3)])
                buiten = np.append(P[:, :2].mean(0) - m, 0)
                if nn @ buiten < 0:
                    t = t[:, ::-1]
                uv = np.array([(0, 0), (1, 0), (1, 1), (0, 1)], float)
                p.add("kantoor", Q, t, None, uv[t], rgb((1., 1., 1.), float(rng.random())))
                B = np.array([P[0], P[1], Q[1], Q[0]])
                p.add("gloss", B, t, None, None, rgb(bl if e % 6 else GOLD))
        if e % 2 == 0:
            strook(p, q0, [(-.05, -.09), (.16, -.07), (.16, .07), (-.05, .09)], "gloss", wit, z=z)
    for i in range(3):                                     # three white ribs along the corners, with lamps
        j = i * (K // 3) + 3
        rug = np.array([np.append(ring[e][j] + unit(ring[e][j] - m) * .12, H + .2 + S * e) for e in range(n + 1)])
        p.sweep(rug, rrect(-.42, .42, -.30, .30, .12, 2), "gloss", wit, up=tuple(np.append(unit(ring[0][j] - m), 0)))
        looplicht(p, punten(rug + np.append(unit(ring[0][j] - m) * .34, 0), 2.2), .12, ("#ffe9b8", "#a8ecff"), 6)
    # the deck with a view: a dish with a restaurant in it
    top = basis * slank(n) + m
    r = 7.4
    zc = zt
    p.lathe([(3.2, -3.4), (4.6, -2.6), (r, -.3), (r + .25, 0), (r + .25, .35), (r, .5)], "gloss", wit, 48, (*m, zc), 50)
    p.lathe([(r, .45), (0, .45)], "teak", WHITE, 48, (*m, zc))
    for k in range(30):
        a = (k + .5) * 2 * PI / 30
        q = Part()
        ruit(q, -.58, .58, 0, 2.7, 0, "kantoor")
        q.box(-.62, -.55, -.05, .08, 0, 2.7, "gloss", wit, 0)
        zet(p, q, [(m[0] + 5.6 * math.cos(a), m[1] + 5.6 * math.sin(a), zc + .45)], a - PI / 2, 0., rng)
    # its railing, open where the bridge of the lift comes and at the two gates of the long zip line (IslandKabel): red and blue
    leuning(p, [(m[0] + (r - .1) * math.cos(b), m[1] + (r - .1) * math.sin(b)) for b in np.linspace(PI / 2 + .57, PI * 2.5 - .57, 44)], zc + .45, 1.1, wit, False, .22, "gloss")
    for e, c in ((1, "#e8362f"), (-1, "#2f7fd0")):
        for d in (-.86, .86):
            p.cyl((e * 2.9 + d, m[1] + 6.62, zc + .45), (e * 2.9 + d, m[1] + 6.62, zc + 3.0), .075, "gloss", c, 10), g.doos(e * 2.9 + d - .08, e * 2.9 + d + .08, m[1] + 6.54, m[1] + 6.70, zc + 3.0, zc + .45)
        p.pipe([(e * 2.9 + .86 * math.cos(b), m[1] + 6.62, zc + 3.0 + .38 * math.sin(b)) for b in np.linspace(0, PI, 15)], .075, "gloss", c, 9)
        for k in range(3):
            y = m[1] + 5.55 + k * .42 - .25
            p.plate(np.array([(e * 2.9 - .30, y - .16), (e * 2.9, y + .14), (e * 2.9 + .30, y - .16), (e * 2.9 + .30, y), (e * 2.9, y + .30), (e * 2.9 - .30, y)]), (), zc + .465, .01, "glow", rgb(c, .35))
    p.lathe([(5.4, 0), (6.6, .1), (6.7, .3), (4.8, 1.0), (2.6, 1.9), (2.3, 2.4), (2.3, 4.4), (0, 4.4)], "gloss", wit, 48, (*m, zc + 3.1), 50)
    looplicht(p, [(m[0] + 6.72 * math.cos(a), m[1] + 6.72 * math.sin(a), zc + 3.3) for a in np.linspace(0, 2 * PI, 61)[:-1]], .13, ("#ffd97a",), 6)
    mens(p, 0, m[1] + 6.4, zc + 1.0, rng, True)
    # the needle: rings that get smaller, and a star
    z = zc + 7.4
    p.lathe([(1.5, 0), (.9, 3), (.5, 10), (.22, 20), (.06, 31), (0, 31)], "gloss", wit, 20, (*m, z), 60)
    for k, (zz, r_) in enumerate(((2.5, 2.1), (6.0, 1.7), (10., 1.35), (14.5, 1.0), (19.5, .75))):
        p.lathe([(r_, -.14), (r_ + .28, -.1), (r_ + .28, .1), (r_, .14), (r_, -.14)], "glow", rgb(("#ffd97a", "#ff9ad0", "#a8ecff", "#b8f0a0", "#ffd97a")[k]), 28, (*m, z + zz), 60)
        for a in np.arange(3) * 2 * PI / 3:
            p.cyl((*m, z + zz), (m[0] + r_ * math.cos(a), m[1] + r_ * math.sin(a), z + zz), .06, "gloss", wit, 6)
    q = Part()
    st = np.array([(r_ * math.sin(t), r_ * math.cos(t)) for t, r_ in zip(np.arange(10) * PI / 5, [1.5, .62] * 5)])
    q.plate(st, (), .2, .4, "glowpaint", rgb("#ffe08a", .8))
    p.put(q, [(*m, z + 31.6)], R=STAND)
    # the rails of the lift on the front, from the ground to the deck
    x0 = 1.55
    vy = lambda zz: float(np.interp(zz, H + .2 + S * np.arange(n + 1), [ring[e][:, 1].max() for e in range(n + 1)]))
    yl = 0.9                                               # the shaft of the lift stands free of the slope of the tower
    for s in (-1, 1):
        for y in (yl - 1.45, yl + 1.45):
            p.box(s * x0 - .09, s * x0 + .09, y - .09, y + .09, 0, zc + .4, "gloss", wit, 0)
    lagen = np.arange(H + .2, zc - 1, S * 2)
    for zz in lagen:
        p.box(-x0, x0, yl + 1.38, yl + 1.52, zz - .07, zz + .07, "gloss", wit, 0)
        p.box(-x0, x0, yl - 1.52, yl - 1.38, zz - .07, zz + .07, "gloss", wit, 0)
        for s in (-1, 1):
            p.box(s * x0 - .06, s * x0 + .06, yl - 1.4, yl + 1.4, zz - .07, zz + .07, "gloss", wit, 0)
            y1 = vy(zz)
            if y1 < yl - 1.6:
                p.cyl((s * x0, yl - 1.45, zz), (s * x0 * .7, y1 - .1, zz), .07, "gloss", wit, 6)
    for a, b in zip(lagen[:-1], lagen[1:]):
        for s in (-1, 1):
            p.cyl((s * x0, yl - 1.4, a), (s * x0, yl + 1.4, b), .035, "gloss", wit, 5)
    looplicht(p, punten([(x0 + .14, yl + 1.5, 1.), (x0 + .14, yl + 1.5, zc)], 1.6), .10, ("#a8ecff", "#ffe9b8"), 6)
    looplicht(p, punten([(-x0 - .14, yl + 1.5, 1.), (-x0 - .14, yl + 1.5, zc)], 1.6), .10, ("#a8ecff", "#ffe9b8"), 6)
    p.box(-x0 - .5, x0 + .5, yl - 1.7, yl + 1.7, 0, .10, "gloss", "#ffd23f", .02)
    # the bridge from the lift to the deck
    p.box(-1.6, 1.6, m[1] + r - .6, yl - 1.4, zc + .15, zc + .45, "gloss", wit, .04)
    for s in (-1, 1):
        glaswand(p, [(s * 1.55, m[1] + r - .5), (s * 1.55, yl - 1.4)] if s < 0 else [(s * 1.55, yl - 1.4), (s * 1.55, m[1] + r - .5)], zc + .45, 1.1)
    words(p, "DE NAALD", 0, 1.35 + 0, H - .12, .8, GOLD, .10)
    for s in (-1, 1):
        plantenbak(p, s * 8.2 - 2.6, s * 8.2 + 2.6, .5, 1.5, 0, .5, rng, wit, .55, True)
        g.doos(s * 8.2 - 2.6, s * 8.2 + 2.6, -.2, 1.5, .5, 0, True)
    g.doos(-w / 2 + 2, w / 2 - 2, -d, -.2, H + .3)
    g.doos(-w / 2, w / 2, -d + 4, -4, H + .3)
    for f0, f1 in ((0, 12), (12, 22), (22, n)):
        q = ring[f0]
        r0 = float(np.abs(q - m).max()) * .82
        g.doos(-r0, r0, m[1] - r0 * .9, m[1] + r0 * .9, H + .2 + S * f1)
    g.doos(-r * .92, r * .92, m[1] - r * .92, m[1] + r * .92, zc + .45, zc - .6, True)
    g.doos(-5.0, 5.0, m[1] - 5.0, m[1] + 5.0, zc + 5.0, zc + .4)
    g.doos(-1.6, 1.6, m[1] + r - 1.2, yl - 1.35, zc + .45, zc, True)
    g.plek["Lift"] = (0, yl, .10)
    g.plek["LiftBoven"] = (0, yl, zc + .45)
    g.plek["Dek"] = (0, m[1] + 6.5, zc + .45)
    g.lamp(0, 2.6, 5.6, 420., "#fff0d8")
    g.top = (*m, zc + .45, 0)
    return g.klaar()


def lijst():
    return [("Terras", terras), ("Draai", draai_), ("Tuin", tuin_), ("Bol", bol), ("Naald", naald)]
