"""Museum, market hall, church and hospital."""
from bouw import *
from publiek import balustrade, vlag_schuin, lantaarnpaal, beeldje, boekenkast
from winkels import awning

BOT = "#efe6cf"


def bot(q, a, b, r, r2=None, col=BOT):
    """A bone: thin in the middle, thick at its ends."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    r2 = r2 or r
    q.cyl(a, b, r * .62, "gloss", col, 9, r2 * .62)
    for p_, s in ((a, r), (b, r2)):
        q.ball(p_, s, "gloss", col, 9, 6)


def trex():
    """A tyrannosaur of bones that looks along +x; feet on z 0; without its head. Returns the part and where the neck ends."""
    q = Part()
    rug = buig([(-5.4, 0, 2.0), (-3.6, 0, 2.5), (-1.6, 0, 3.0), (0, 0, 3.2), (1.6, 0, 3.75), (2.5, 0, 4.7), (3.0, 0, 5.35)], 34)
    for k, c in enumerate(rug):
        t = k / 33
        s = .10 + .13 * math.exp(-((t - .58) / .24) ** 2) + .03
        d = unit(rug[min(33, k + 1)] - rug[max(0, k - 1)])
        q.cyl(c - d * .07, c + d * .07, s, "gloss", BOT, 9)
        n = np.array([-d[2], 0, d[0]])
        q.sweep([c + n * s * .8, c + n * (s * 1.5 + .30 * math.exp(-((t - .55) / .2) ** 2)) - d * .06], rect(-.03, .03, -.06, .06), "gloss", BOT, up=(0, 1, 0), scale=[1, .6])
    q.pipe(rug, .05, "steel", "#5a6268", 6)
    for k in range(9):                                     # ribs
        c = rug[15 + k]
        r = .95 - .055 * abs(k - 3)
        for s in (-1, 1):
            q.pipe(curve([c, c + [.05, s * r * .8, -.15], c + [.16, s * r * .85, -.95], c + [.35, s * r * .25, -1.55 + .03 * k]], 10), .05, "gloss", BOT, 7)
    q.pipe(curve([(-.3, 0, 1.75), (.8, 0, 1.75), (1.9, 0, 2.5)], 8), .09, "gloss", BOT, 7)
    heup = np.array([-.5, 0, 2.95])
    for s in (-1, 1):
        ell(q, heup + [0, s * .32, -.05], (.62, .10, .42), BOT, "gloss", 16, 8)
        v = .55 * s
        a, b, c, d = heup + [0, s * .45, -.2], (.55 + v * .5, s * .62, 1.75), (-.35 + v, s * .66, .85), (.15 + v, s * .68, .16)
        bot(q, a, b, .17, .15)
        bot(q, b, c, .13, .11)
        bot(q, c, d, .10, .09)
        for t in (-.4, 0, .4):
            bot(q, d, (d[0] + .55 * math.cos(t), d[1] + .55 * math.sin(t), .09), .075, .05)
            q.cyl((d[0] + .55 * math.cos(t), d[1] + .55 * math.sin(t), .09), (d[0] + .78 * math.cos(t), d[1] + .78 * math.sin(t), .02), .05, "gloss", "#4a4238", 7, .005)
        e = (1.9, s * .55, 3.05)
        bot(q, e, (2.15, s * .62, 2.6), .07)
        bot(q, (2.15, s * .62, 2.6), (2.5, s * .58, 2.75), .055, .045)
        for t in (-.15, .15):
            q.cyl((2.5, s * .58, 2.75), (2.72, s * .58 + t * .4, 2.62), .03, "gloss", "#4a4238", 6, .005)
    return q, rug[-1]


def trexkop():
    """The skull and the lower jaw; the joint with the neck in the origin, looking along +x."""
    k, j = Part(), Part()
    for s in (-1, 1):
        zij = np.array([(-.15, .05), (.15, -.12), (.6, -.16), (1.55, -.10), (1.72, .12), (1.62, .42), (1.2, .62), (.75, .82), (.2, .86), (-.2, .6)])
        w = Part()
        w.plate(zij, [circle(.32, .46, .17, 14)[::-1], circle(.86, .32, .20, 14)[::-1], circle(1.36, .24, .09, 10)[::-1]], .05, .10, "gloss", BOT)
        k.put(w, [(0, s * .30, 0)], R=STAND @ rotx(0) if s > 0 else STAND)
        ell(k, (.32, s * .30, .46), (.09, .04, .09), "#ffb43a", "lamp", 10, 6)
        for x in np.linspace(.35, 1.62, 11):
            k.cyl((x, s * .30, -.10), (x + .02, s * .31, -.10 - .15 - .08 * math.sin((x - .3) * 2.4)), .042, "gloss", WHITE, 6, .006)
            if x < 1.55:
                j.cyl((x - .02, s * .25, -.36), (x, s * .26, -.22), .035, "gloss", WHITE, 6, .006)
        j.sweep(curve([(-.05, s * .30, -.05), (.3, s * .30, -.42), (1.0, s * .27, -.44), (1.5, s * .12, -.40), (1.58, 0, -.38)], 14), rrect(-.045, .045, -.11, .11, .03, 2), "gloss", BOT, up=(0, 0, 1))
    ell(k, (.45, 0, .78), (.65, .30, .12), BOT, "gloss", 16, 8)
    ell(k, (1.3, 0, .48), (.45, .26, .14), BOT, "gloss", 16, 8)
    ell(k, (.0, 0, .35), (.25, .26, .32), BOT, "gloss", 14, 8)
    k.box(.2, 1.6, -.26, .26, -.10, -.04, "gloss", tone(BOT, .9), .02)
    return k, j


def museum():
    """The museum: a white hall with a window as tall as the building, and behind it a tyrannosaur that looks round when he comes."""
    w, d = 27.0, 18.0
    g = Gebouw("Museum", w, d, 81)
    g.grond = [blokvorm(w, d)]
    p, rng = g.p, g.rng
    mat, col, dk = "blok", "#f4ecdc", "#2a4a5a"
    H, S = 5.0, 4.0
    top = 13.6
    hw = 6.6
    o = blokvorm(w, d)
    # the hall: an arch of thirteen metres wide, open to the eye
    front = Part()
    slab(front, w, top, mat, col, [gat(-hw, hw, 1.0, 7.2, 5.2)] + [gat(s * 10.2 - 1.6, s * 10.2 + 1.6, z0, z0 + 3.0) for s in (-1, 1) for z0 in (1.4,)], .7)
    p.merge(bak(front))
    lijn(p, boog(-hw - .25, hw + .25, 7.2, 5.45, 34), .55, .95, .22, "stone", STONE)
    for s in (-1, 1):
        p.box(s * hw, s * (hw + .52), -.7, .22, 0, 7.2, "stone", STONE, .03)
    # frame and glass
    q = Part()
    for x in np.linspace(-hw, hw, 7)[1:-1]:
        zt = 7.2 + 5.2 * math.sqrt(max(0, 1 - (x / hw) ** 2))
        q.box(x - .05, x + .05, -.55, -.40, 1.0, zt, "paint", dk, .01)
    for zz in (4.0, 7.2):
        q.box(-hw, hw, -.55, -.42, zz - .05, zz + .05, "paint", dk, .01)
    x10 = hw * math.sqrt(1 - ((10.0 - 7.2) / 5.2) ** 2)
    q.box(-x10, x10, -.55, -.42, 9.95, 10.05, "paint", dk, .01)
    lijn(q, boog(-hw + .08, hw - .08, 7.2, 5.1, 30), .16, .16, -.40, "paint", dk)
    p.merge(q)
    p.box(-hw - .3, hw + .3, -8.4, .5, 0, 1.0, "stone", "#d9d0c0", .03)
    # inside: a jungle painted on the back wall, a floor of sand, big leaves, lamps from above
    p.box(-hw - .4, hw + .4, -8.6, -8.4, 0, top - .8, "stuc", "#8fd0c8", 0)
    for s in (-1, 1):
        p.box(s * (hw + .1), s * (hw + .3), -8.4, -.7, 0, top - .8, "stuc", "#bfe3d6", 0)
    p.box(-hw - .3, hw + .3, -8.4, -.7, top - 1.0, top - .8, "paint", "#24404a", 0)
    for k, (x, r, c) in enumerate(((-4.6, 2.6, "#5fae7a"), (-1.4, 3.4, "#4a9a6c"), (2.6, 3.0, "#5fae7a"), (5.2, 2.4, "#3f8a60"))):
        ell(p, (x, -8.35, 1.2), (r, .10, r * 1.1), c, "stuc", 22, 10)
    ell(p, (3.8, -8.36, 9.2), (1.5, .08, 1.5), "#ffe08a", "stuc", 24, 10)
    q = Part()                                             # a volcano on the wall
    q.plate(np.array([(-3.0, 0), (-.7, 4.2), (.7, 4.2), (3.0, 0)]), (), .05, .1, "stuc", "#a86a52")
    q.plate(np.array([(-.7, 4.2), (-.35, 3.2), (0, 3.7), (.3, 2.9), (.7, 4.2)])[::-1], (), .09, .05, "glowpaint", rgb("#ff7a2e", .6))
    p.put(q, [(-3.6, -8.34, 3.0)], R=STAND)
    p.box(-hw + .3, hw - .3, -7.6, -1.6, 1.0, 1.35, "wood", "#6a4a30", .03)
    p.box(-hw + .45, hw - .45, -7.45, -1.75, 1.35, 1.40, "rock", "#e6cf9a", 0)
    for x, y in ((-5.4, -6.8), (5.4, -6.8), (-5.5, -2.4), (4.6, -7.0), (-2.2, -7.1)):
        for a in np.arange(9) * .7:
            r = rng.uniform(.8, 1.3)
            L_ = buig([(x, y, 1.4), (x + r * .5 * math.cos(a), y + r * .3 * math.sin(a), 2.5 + r * .5), (x + r * 1.1 * math.cos(a), y + r * .55 * math.sin(a), 2.1 + r * .3)], 7)
            p.sweep(L_, rect(-.16, .16, -.012, .012), "gloss", ("#3f8a3c", "#5fae4a", "#2f7a4a")[int(a * 10) % 3], up=(0, 0, 1), scale=[.3, .8, 1.1, 1.1, .8, .45, .1])
    rex, nek = trex()
    s_ = 1.62
    at = np.array([-1.15, -4.7, 1.40])
    p.put(rex, [at], 0., s_)
    for u in (-2.2, 1.0):
        p.cyl(at + np.array([u, 0, 0]) * s_, at + np.array([u, 0, 2.9 if u < 0 else 3.3]) * s_, .045, "steel", "#5a6268", 8)
    g.plek["RexNek"] = tuple(at + nek * s_)
    # an egg nest and a sign; ropes with children behind them
    for k in range(4):
        ell(p, (4.6 + .42 * math.cos(k * 1.6), -2.6 + .34 * math.sin(k * 1.6), 1.68), (.24, .24, .33), "#f4e3c0", "gloss", 14, 9)
    p.lathe([(.7, 0), (.95, .1), (.8, .3), (.5, .12)], "bark", "#8a6a44", 20, (4.6, -2.6, 1.40))
    for x in np.linspace(-5.6, 5.6, 6):
        p.lathe([(0, 0), (.14, 0), (.03, .06), (.03, .85), (.06, .9), (0, .95)], "gloss", GOLD, 10, (x, -1.2, 1.0))
    p.pipe(curve([(x, -1.2, 1.85 - (.18 if k % 2 else 0)) for k, x in enumerate(np.linspace(-5.6, 5.6, 11))], 44), .025, "fabric", "#c0282a", 6)
    for x in (-4.4, -3.5, 3.0):
        mens(p, x, -.95, 1.0, rng, x > 0, .85)
    # wings: a window with a planet and one with a ship, the door on the right under a canopy
    raam(p, 8.6, 11.8, 1.4, 4.4, -.5, dk, "kruis", sill=STONE, lintel=None, rng=None)
    raam(p, -11.8, -8.6, 1.4, 4.4, -.5, dk, "kruis", sill=STONE, lintel=None, rng=None)
    p.ball((-10.2, -.36, 2.9), .0 + .02, "gloss", GOLD)
    zij = raamvak(mat, col, 2.0, 1.4, 4.0, soort="kruis", lintel=None, sill=STONE, frame=dk)
    g.ring(o, 0, H, [None, [zij] * 4, [zij] * 6, [zij] * 4])
    g.ring(o, H, S, [None, [zij] * 4, [zij] * 6, [zij] * 4])
    g.ring(o, H + S, top - H - S, [None, [blind(mat, col)] * 4, [blind(mat, col)] * 6, [blind(mat, col)] * 4])
    p.box(-hw, hw, .5, 1.6, 0, .5, "stone", "#d9d0c0", .03)
    kroon(p, o, top, 1.0, .6)
    dakrand(p, dij(o, -.3), top + .9, .5, mat, col)
    for s in (-1, 1):                                      # posters of cloth on both sides
        x = s * 10.2
        c = ("#c8453a", "#2f7a6a")[s > 0]
        rows = [[(x + u * 1.35, .22 + .05 * math.sin(v * 9 + u), 12.4 - v * 6.4) for u in (-1, -.5, 0, .5, 1)] for v in np.linspace(0, 1, 10)]
        p.sheet(np.array(rows), "fabric", c, two=True)
        p.cyl((x - 1.5, .22, 12.45), (x + 1.5, .22, 12.45), .05, "gloss", GOLD, 8)
        if s < 0:                                          # a footprint
            for a in (-.55, 0, .55):
                ell(p, (x + .62 * math.sin(a), .33, 9.6 + .75 * math.cos(a)), (.20, .03, .52), "#fff1d8", "fabric", 12, 6, R=roty(a))
            ell(p, (x, .33, 9.2), (.42, .03, .40), "#fff1d8", "fabric", 14, 6)
        else:                                              # an ammonite
            t = np.linspace(0, 5.2 * PI, 70)
            r = .10 + .062 * t
            p.pipe(np.column_stack([x + r * np.cos(t), np.full(70, .33), 9.5 + r * np.sin(t)]), .075, "fabric", "#fff1d8", 7)
    words(p, "MUSEUM", 0, .30, top + .42, .95, dk, .10, wide=9)
    # an enormous ammonite and a globe on the roof
    q = Part()
    t = np.linspace(.6, 5.4 * PI, 90)
    r = .14 + .125 * t
    q.sweep(np.column_stack([r * np.cos(t), r * np.sin(t) * 0, r * np.sin(t)]), circle(0, 0, 1., 10), "gloss", "#e8b25a", scale=.10 + .034 * t, up=(0, 1, 0))
    p.put(q, [(0, -2.6, top + 3.6)], 0, 1.05)
    p.box(-1.6, 1.6, -3.4, -1.8, top + .9, top + 1.5, "stone", STONE, .04)
    zonnepanelen(p, -12, 12, -16.5, -9.5, top + .95, 3)
    g.doos(-w / 2, -hw - .1, -d, 0, top + 1.5)
    g.doos(hw + .1, w / 2, -d, 0, top + 1.5)
    g.doos(-hw - .2, hw + .2, -d, -.35, top + 1.5)
    g.doos(-hw - .3, hw + .3, -.4, .5, 1.0, 0, True)
    g.doos(-hw, hw, .4, 1.6, .5, 0, True)
    g.lamp(-2.5, -3.0, 10.6, 1100., "#fff0d0", .3)
    g.lamp(3.2, -3.0, 10.6, 1100., "#fff0d0", .3)
    for x in (-10.2, 10.2):
        g.lamp(x, 1.2, 1.0, 420., "#fff0d0", .1)
    return g.klaar()


def markthal():
    """The covered market: a hall of iron and glass he can walk and drive through, with stalls on both sides and a cock on the ridge."""
    w, d = 31.4, 22.4
    g = Gebouw("Markthal", w, d, 82)
    g.grond = [blokvorm(w, d)]
    p, rng = g.p, g.rng
    mat, col, ijzer = "baksteen", BRICKS["rood"], "#2f6a5a"
    tr = "#f3e6cc"
    B, K = 8.2, 5.4                                        # half the width of the middle nave, height of the side walls
    # low brick walls of the side aisles
    ho = raamvak(mat, col, 1.9, 1.3, 3.6, soort="hoog", hoog=.6, sill=tr, lintel=tr, frame=ijzer)
    kr = {0: ("GROENTE", "#3fa06a"), 1: ("KAAS", "#ffc52e"), 2: ("VIS", "#2f8fd0"), 3: ("BROOD", "#e8804a")}
    for s, i in ((-1, 0), (1, 2)):
        x0, x1 = sorted((s * B, s * w / 2))
        for y, a, b in ((0, x0, x1), (-d, x1, x0)):
            k = i + (1 if y else 0)
            t, c = kr[k]

            def kraam(q, bb, h, r, t=t, c=c):
                slab(q, bb, h, mat, col, [gat(-2.6, 2.6, .95, 3.3)])
                q.box(-2.75, 2.75, -.5, .55, .85, .98, "wood", "#c08a52", .02)
                waren(q, t, -2.5, 2.5, -.4, .45, .98, r)
                q.box(-2.6, 2.6, -1.4, -1.3, .9, 3.4, "paint", tone(c, .6), 0)
                mens(q, -.6, -.9, 1.0, r, True)
                awning(q, -2.8, 2.8, 3.5, 1.5, .7, c, "#fff6e6", 9)
                q.box(-2.4, 2.4, -.02, .10, 4.0, 4.75, "gloss", tone(c, .55), .03)
                words(q, t, 0, .10, 4.38, .58, "#fff1d8", .06)
            g.wand((a, y), (b, y), 0, K, [kraam])
        a, b = ((w / 2, 0), (w / 2, -d)) if s > 0 else ((-w / 2, -d), (-w / 2, 0))
        g.wand(a, b, 0, K, [ho] * 6)
        # roof of the aisle
        m = np.array([s * (B + 3), -d / 2, 0])
        vlak(p, [(s * (w / 2 + .3), .35, K + .15), (s * B, .35, K + 2.0), (s * B, -d - .35, K + 2.0), (s * (w / 2 + .3), -d - .35, K + .15)], m, "leisteen", WHITE)
        p.box(s * w / 2, s * (w / 2 + .35), .35, -d - .35, K - .1, K + .12, "paint", ijzer, .02)
        for y in (0.02, -d - .02):
            uy = .28 if y > -1 else -.28
            q = np.array([(x0, K), (x1, K), (s * B, K + 1.95)])
            upright(p, q if s > 0 else np.array([(x0, K), (x1, K), (s * B, K + 1.95)]), (), y if y > -1 else y + .3, .3, mat, col)
            lijn(p, [(s * (w / 2 + .3), K + .05), (s * B, K + 1.9)], .24, .4, (y if y > -1 else y + .3) + .06, "stone", tr)
    # corner posts of stone with globes
    for x in (-w / 2, -B, B, w / 2):
        for y in (-.15, -d + .15):
            p.box(x - .42, x + .42, y - .42, y + .42, 0, (K + .9) if abs(x) > B else K + 2.6, "stone", tr, .04)
            zt = (K + .9) if abs(x) > B else K + 2.6
            p.box(x - .55, x + .55, y - .55, y + .55, zt, zt + .22, "stone", tr, .03)
            p.ball((x, y, zt + .55), .36, "glow", rgb("#ffe2a8"), 16, 9)
    # the nave: iron arches with glass between them
    top, st = 13.2, K + 2.3
    n = 6
    a = np.linspace(0, PI, 23)
    ring = np.array([(-B * math.cos(t), st + (top - st) * math.sin(t)) for t in a])
    for k in range(n + 1):
        y = -.1 - (d - .2) * k / n
        for s in (-1, 1):
            p.lathe([(.26, 0), (.26, .3), (.14, .5), (.12, st - .6), (.26, st - .2), (.26, st)], "gloss", ijzer, 12, (s * (B - .25), y, 0))
        p.sweep([(x * .985, y, z) for x, z in ring], rrect(-.09, .09, -.16, .16, .03, 1), "gloss", ijzer, up=(0, 1, 0))
        if 0 < k < n:
            p.pipe([(-B + .3, y, st), (B - .3, y, st)], .035, "gloss", ijzer, 6)
            p.lathe([(0, 0), (.42, .10), (.36, .38), (.08, .5), (0, .52)], "glow", rgb("#ffe7bd"), 16, (0, y, st + 1.4))
            p.cyl((0, y, st + 1.9), (0, y, top), .02, "gloss", ijzer, 6)
    P = np.array([[(x, .1, z), (x, -d - .1, z)] for x, z in ring[::1]])
    # glass in the upper half, slates in strips below it
    for i in range(22):
        q0, q1 = P[i], P[i + 1]
        glas = 5 <= i < 17
        m_ = np.array([0, -d / 2, st])
        vlak(p, [q0[0], q1[0], q1[1], q0[1]], m_, "darkglass" if glas else "leisteen", rgb("#cfe6e6") if glas else WHITE)
        in_ = np.array([q0[0], q1[0], q1[1], q0[1]]) * [.985, 1, 1] - [0, 0, .06]
        vlak(p, in_, 2 * in_.mean(0) - m_, "paint", rgb("#e2f0ee", .25 if glas else 0))
    for i in range(5, 18, 2):
        p.cyl(P[i][0], P[i][1], .05, "gloss", ijzer, 6)
    for s in (-1, 1):                                      # the glass wall above the roof of the aisles
        for k in range(n):
            y0, y1 = -.1 - (d - .2) * k / n, -.1 - (d - .2) * (k + 1) / n
            p.box(s * B, s * (B - .12), y1 + .1, y0 - .1, K + 1.9, st, "glow", rgb("#ffe9c0", .4), 0)
    # both fronts: a fan of glass, letters and a clock
    for v, y in ((1, .05), (-1, -d - .05)):
        q = Part()
        fan = np.vstack([ring, [(B, st), (-B, st)]])
        for k, t in enumerate(np.linspace(0, PI, 11)):
            q.sweep([(-2.2 * math.cos(t), 0, st + 1.4 * math.sin(t)), (-B * math.cos(t), 0, st + (top - st) * math.sin(t))], rect(-.06, .06, -.07, .07), "gloss", ijzer, up=(0, 1, 0))
        lijn(q, ring, .5, .4, .2, "gloss", ijzer)
        lijn(q, [(x * .62, st + (z - st) * .62) for x, z in ring], .12, .14, .07, "gloss", ijzer)
        q.box(-B, B, -.15, .15, st - .9, st, "gloss", ijzer, .02)
        q.boxes([[x - .3, x + .3, .15, .19, st - .75, st - .15] for x in np.linspace(-B + .6, B - .6, 17)], "gloss", tone(ijzer, 1.35), 0)
        for k in range(20):
            t0, t1 = PI * k / 20, PI * (k + 1) / 20
            f = lambda t, r: (-B * r * math.cos(t), -.06, st + (top - st) * r * math.sin(t))
            kl = ("#ffd98a", "#ff9a6a", "#8fd0c0", "#ffe9b8")[k % 4]
            q.add("glow", np.array([f(t0, .28), f(t1, .28), f(t1, .60), f(t0, .60)]), np.array([(0, 2, 1), (0, 3, 2)]), None, None, rgb(kl, .5))
            q.add("glow", np.array([f(t0, .64), f(t1, .64), f(t1, .97), f(t0, .97)]), np.array([(0, 2, 1), (0, 3, 2)]), None, None, rgb("#fff0c8", .4))
        klokplaat(q, 0, st + 1.35, 1.25, .12)
        q.box(-6.0, 6.0, -.1, .30, st - 2.0, st - .95, "gloss", "#c8342c", .04)
        words(q, "MARKTHAL", 0, .30, st - 1.47, .85, GOLD, .08, wide=10.5)
        looplicht(q, punten([(-5.9, .34, st - 1.92), (5.9, .34, st - 1.92)], .4), .055, ("#ffe08a",), 6)
        p.put(q, [(0, y, 0)], 0 if v > 0 else PI)
    # a lantern along the ridge, and the cock
    p.box(-1.3, 1.3, -d + 2, -2, top - .1, top + .7, "glow", rgb("#fff0cc", .4), 0)
    schilddak(p, rechthoek(-1.4, 1.4, -1.9, -d + 1.9), top + .7, .9, .2, "leisteen")
    q = Part()
    ell(q, (0, 0, .55), (.62, .28, .42), GOLD, "gloss", 18, 10)
    q.pipe(curve([(.4, 0, .75), (.62, 0, 1.1), (.60, 0, 1.4)], 7), .15, "gloss", GOLD, 9)
    ell(q, (.64, 0, 1.5), (.20, .16, .18), GOLD, "gloss", 12, 8)
    q.cyl((.8, 0, 1.5), (1.05, 0, 1.44), .07, "gloss", "#e8a02e", 7, .01)
    for t in (.5, .68, .84):
        ell(q, (t, 0, 1.70), (.08, .04, .13), "#e8362f", "gloss", 8, 6)
    ell(q, (.80, 0, 1.30), (.05, .05, .11), "#e8362f", "gloss", 8, 6)
    for t in (.7, 1.0, 1.3):
        q.pipe(curve([(-.45, 0, .7), (-1.0, 0, .75 + t * .5), (-1.25, 0, .3 + t * .8)], 9), .09, "gloss", ("#2f8f6a", GOLD, "#c8342c")[int(t * 3) % 3], 7)
    q.cyl((0, 0, -.7), (0, 0, .3), .06, "gloss", GOLD, 8)
    p.put(q, [(0, -2.4, top + 2.3)], .5, 1.3)
    # inside: a floor of tiles, stalls along the lane, garlands and paper lanterns
    p.box(-w / 2 + .3, w / 2 - .3, -d + .02, -.02, 0, .03, "stone", "#d9cdb8", 0)
    for k in range(4):
        y = -3.6 - k * 5.05
        for s in (-1, 1):
            t = ("GROENTE", "KAAS", "BLOEMEN", "BROOD", "VIS", "FRUIT", "SNOEP", "NOTEN")[k * 2 + (s > 0)]
            c = ("#3fa06a", "#ffc52e", "#ff7fa8", "#e8804a", "#2f8fd0", "#e8362f", "#8a5bd0", "#b8743a")[k * 2 + (s > 0)]
            q = Part()
            q.box(-1.9, 1.9, -.7, .5, 0, .85, "wood", "#a8703c", .02)
            q.boxes([[u - .22, u + .22, .5, .53, .08, .78] for u in np.linspace(-1.6, 1.6, 7)], "paint", c, .01)
            q.box(-2.0, 2.0, -.8, .62, .85, .93, "wood", "#c08a52", .02)
            waren(q, t, -1.8, 1.8, -.6, .5, .93, rng)
            for u in (-1.95, 1.95):
                q.cyl((u, .55, 0), (u, .55, 2.7), .04, "paint", WHITE, 7)
                q.cyl((u, -1.5, 0), (u, -1.5, 3.1), .04, "paint", WHITE, 7)
            for j in range(8):
                u0, u1 = -2.05 + 4.1 * j / 8, -2.05 + 4.1 * (j + 1) / 8
                q.sheet([[(u0, -1.55, 3.15), (u1, -1.55, 3.15)], [(u0, .3, 2.85), (u1, .3, 2.85)], [(u0, .85, 2.62), (u1, .85, 2.62)], [(u0, .87, 2.38), (u1, .87, 2.38)]], "fabric", c if j % 2 else "#fff6e6", two=True)
            mens(q, .3, -1.1, .95, rng, k % 2 == 0)
            zet(p, q, [(s * 5.4, y, .03)], -s * PI / 2, 0., rng)
        garland(p, (-B + .5, y + 1.2, st - .3), (B - .5, y + 1.2, st - .3), .9, .55, ("#ffdca0", "#ffb0d0", "#a8ecff"), .07)
    g.doos(-w / 2, -B, -d, 0, K + .6)
    g.doos(B, w / 2, -d, 0, K + .6)
    g.doos(-B - .2, B + .2, -d, 0, top + .3, st + .2)
    for s in (-1, 1):
        for k in range(4):
            y = -3.6 - k * 5.05
            x0, x1 = sorted((s * 4.8, s * 6.4))
            g.doos(x0, x1, y - 1.9, y + 1.9, .95)
        x0, x1 = sorted((s * (B - .5), s * B))
        g.doos(x0, x1, -d, 0, K)
    for y in (-3.5, -9.0, -14.5, -19.):
        g.lamp(0, y, st + 1.0, 520., "#ffe2b0", .3)
    g.lamp(0, 1.4, st - 2.2, 300.)
    g.plek["Klok0"] = (0, .24, st + 1.35)
    g.plek["Klok2"] = (0, -d - .24, st + 1.35)
    return g.klaar()


def waren(p, wat, x0, x1, y0, y1, z, rng):
    """What lies on a stall."""
    n = 5
    b = (x1 - x0) / n
    for k in range(n):
        a = x0 + b * k + .04
        m = (a + b / 2 - .04, (y0 + y1) / 2)
        if wat in ("GROENTE", "FRUIT", "NOTEN", "SNOEP"):
            c = dict(GROENTE=("#3f9a3c", "#e8702a", "#c8342c", "#8a3f8a", "#d8d86a"), FRUIT=("#e8362f", "#ffb02e", "#8fc83a", "#ffd23f", "#6a3f9a"), NOTEN=("#a8703c", "#c8965a", "#7a4a2a", "#d8b07a", "#8a5a34"), SNOEP=("#ff7fa8", "#7fd0f0", "#ffd23f", "#8a5bd0", "#e8362f"))[wat][k]
            p.box(a, a + b - .08, y0, y1, z, z + .16, "wood", "#d8a86a", .01)
            r = .085 if wat in ("GROENTE", "FRUIT") else .055
            u, v = np.meshgrid(np.arange(a + r, a + b - .08 - r * .5, r * 1.9), np.arange(y0 + r, y1, r * 1.9))
            q = np.column_stack([u.ravel(), v.ravel(), np.full(u.size, z + .17)])
            q[:, 2] += rng.uniform(0, r * .8, len(q))
            p.put(Part().ball((0, 0, 0), r, "gloss", c, 9, 6), q)
        elif wat == "KAAS":
            for j in range(3):
                p.cyl((*m, z + .17 * j), (*m, z + .17 * j + .155), b * .40 - .02 * j, "gloss", ("#ffc52e", "#e8362f", "#ffd98a", "#ff9a2e", "#ffc52e")[k], 20)
        elif wat == "BROOD":
            for j in range(4):
                ell(p, (m[0] + (j % 2 - .5) * .28, y0 + .2 + (j // 2) * .5, z + .09), (.14, .24, .10), ("#c8803a", "#d89a52", "#b86a2e")[(k + j) % 3], "fabric", 12, 7)
        elif wat == "VIS":
            p.box(a, a + b - .08, y0, y1, z, z + .10, "gloss", "#eaf4fa", .02)
            for j in range(3):
                q = Part()
                ell(q, (0, 0, 0), (.20, .07, .06), ("#8fb0c8", "#ff9a7a", "#6a8fa8")[(k + j) % 3], "gloss", 12, 7)
                q.cyl((-.18, 0, 0), (-.30, 0, 0), .02, "gloss", "#6a8fa8", 6, .07)
                p.put(q, [(m[0], y0 + .2 + j * .32, z + .14)], .35)
        else:
            p.lathe([(0, 0), (.13, 0), (.17, .34), (.13, .34), (0, .3)], "steel", "#c8d0d4", 12, (*m, z))
            groen(p, (m[0] - .24, m[1] - .24, z + .3), (m[0] + .24, m[1] + .24, z + .62), 40, rng, .15)
            bloesem(p, (m[0] - .26, m[1] - .26, z + .42), (m[0] + .26, m[1] + .26, z + .78), 20, rng, COLS[k % 4], 1.6)


def kerk():
    """The church on the hill: brick with bands of light stone, tall windows of coloured glass, and a tower under a slate spire.
    The clock hands, the bells and their sound come from the game (IslandWest.inl, Church): their places are fixed."""
    w, d = 18.0, 34.0
    g = Gebouw("Kerk", w, d, 83)
    p, rng = g.p, g.rng
    mat, col, tr = "baksteen", BRICKS["rood"], "#f0e2c4"
    glas = ("#e8483a", "#ffc52e", "#2f8fd0", "#3fa06a", "#8a5bd0", "#ff8fb0")

    def hoograam(q, x, b, z0, z1, h, y=-.22, roos=False):
        """Coloured glass in a pointed window."""
        n, m = 3, int((z1 - z0) / .55)
        for i in range(n):
            for j in range(m):
                c = glas[int(rng.integers(0, 6))]
                x0 = x - b / 2 + b * i / n
                zz = z0 + (z1 - z0) * j / m
                q.box(x0 + .02, x0 + b / n - .02, y - .02, y, zz + .02, zz + (z1 - z0) / m - .02, "glow", rgb(c, .45), 0)
        t = spits(x, b, z1, h)
        q2 = Part()
        upright(q2, np.array(t), (), y, .03, "glow", rgb("#ffd98a", .5))
        q.merge(q2)
        for i in range(1, n):
            u = x - b / 2 + b * i / n
            q.box(u - .035, u + .035, y - .02, y + .07, z0, z1 + h * .45, "stone", tr, 0)
        lijn(q, [(x - b / 2, z0)] + t + [(x + b / 2, z0)], .16, .3, .07, "stone", tr)
        q.box(x - b / 2 - .15, x + b / 2 + .15, -.2, .14, z0 - .16, z0, "stone", tr, .02)

    def spits(x, b, z1, h, n=8):
        """A pointed arch from left to right."""
        r = b * 1.0
        a = np.linspace(PI, PI - math.acos(1 - b / 2 / r), n)
        l = [(x + b / 2 + r * math.cos(t), z1 + r * math.sin(t) * h / (r * math.sin(a[-1]))) for t in a]
        return l + [(2 * x - u, v) for u, v in l[::-1][1:]]
    # the nave: y -9 to -33, 13 wide, walls nine metres
    X, y0, y1, Z = 6.5, -9.0, -33.0, 9.0

    def travee(q, b, h, r):
        slab(q, b, h, mat, col, [np.array([(-1.0, 1.6)] + spits(0, 2.0, 6.0, 1.6) + [(1.0, 1.6)])])
        hoograam(q, 0, 2.0, 1.6, 6.0, 1.6)
        q.box(-b / 2, b / 2, -.1, .10, h - .5, h, "stone", tr, .02)
        q.box(-b / 2, b / 2, -.1, .06, 1.0, 1.2, "stone", tr, .01)
    g.wand((X, y0), (X, y1), 0, Z, [travee] * 5, soorten=3)
    g.wand((-X, y1), (-X, y0), 0, Z, [travee] * 5, soorten=3)
    for s in (-1, 1):                                      # buttresses in steps, with little roofs
        for k in range(6):
            y = y0 - 4.8 * k
            y = min(y0 - .4, max(y1 + .4, y))
            for u, h in ((1.3, 3.4), (.9, 6.2), (.5, 8.2)):
                a, b = sorted((s * X, s * (X + u)))
                p.box(a, b, y - .4, y + .4, 0, h, mat, col, 0)
                q0 = [(s * (X + u + .06), y - .46, h), (s * (X + u + .06), y + .46, h), (s * (X + u - .42), y + .46, h + .5), (s * (X + u - .42), y - .46, h + .5)]
                vlak(p, q0, np.array([s * X, y, h - 1]), "stone", tr)
    # both gables, a rose window at the back, and the roof
    for yy, v in ((y0, 1), (y1, -1)):
        q = Part()
        upright(q, np.array([(-X, 0), (X, 0), (X, Z), (0, Z + 7.0), (-X, Z)]), [circle(0, 8.0, 1.9, 28)] if v < 0 else [gat(-1.3, 1.3, .02, 3.2, 1.0)], 0, .4, mat, col)
        lijn(q, [(X + .2, Z - .1), (0, Z + 7.25), (-X - .2, Z - .1)][::-1], .3, .55, .1, "stone", tr)
        if v < 0:
            for k in range(12):
                a0, a1 = k * PI / 6 + .05, (k + 1) * PI / 6 - .05
                f = lambda t, r: (r * math.cos(t), -.2, 8.0 + r * math.sin(t))
                q.add("glow", np.array([f(a0, .6), f(a1, .6), f(a1, 1.75), f(a0, 1.75)]), np.array([(0, 1, 2), (0, 2, 3)]), None, None, rgb(glas[k % 6], .45))
            ell(q, (0, -.2, 8.0), (.5, .04, .5), rgb("#ffd98a", .5), "glow", 16, 6)
            lijn(q, np.vstack([circle(0, 8.0, 1.95, 32), circle(0, 8.0, 1.95, 32)[:1]]), .22, .4, .12, "stone", tr)
        zet(p, q, [(0, yy, 0)], 0. if v > 0 else PI, 0.)
    m = np.array([0, (y0 + y1) / 2, Z])
    for s in (-1, 1):
        vlak(p, [(s * (X + .55), y0 + .3, Z - .45), (0, y0 + .3, Z + 7.2), (0, y1 - .3, Z + 7.2), (s * (X + .55), y1 - .3, Z - .45)], m, "leisteen", WHITE)
        for k in range(4):                                 # small dormers in the roof
            dakkapel(p, s * (X - 1.6), y0 - 4.8 * k - 4.8, Z + 1.2, .9, .9, 1.4, None, "zadel", "leisteen", wang=tr, yaw=-s * PI / 2)
    p.cyl((0, y0 + .3, Z + 7.2), (0, y1 - .3, Z + 7.2), .13, "gloss", COPPER, 8)
    for k in range(12):
        p.lathe([(0, 0), (.05, 0), (.10, .18), (0, .45)], "gloss", COPPER, 6, (0, y0 - 1 - k * 2.05, Z + 7.3))
    # low rooms at the back
    p.box(-3.4, 3.4, -34.0, -33.0, 0, 3.4, mat, col, 0)
    vlak(p, [(-3.7, -34.2, 3.3), (3.7, -34.2, 3.3), (3.7, -33, 4.4), (-3.7, -33, 4.4)], np.array([0, -33, 0]), "leisteen", WHITE)
    # the tower, 7.4 m square, its middle at y -5.4
    c, T = np.array([0, -5.4]), 3.7
    to = np.array([(-T, c[1] + T), (T, c[1] + T), (T, c[1] - T), (-T, c[1] - T)])
    for i in range(4):
        a, b = to[i], to[(i + 1) % 4]
        e = unit(b - a)
        yaw = math.atan2(e[1], e[0])
        q = Part()
        g0 = [np.array([(-1.3, .2)] + spits(0, 2.6, 3.0, 1.6) + [(1.3, .2)])] if i == 0 else [np.array([(-.7, 2.2)] + spits(0, 1.4, 5.4, 1.2) + [(.7, 2.2)])] if i != 2 else [gat(-1.3, 1.3, .02, 3.2, 1.0)]
        slab(q, 2 * T, 8.0, mat, col, g0, .5)
        if i == 0:                                         # the porch
            for k, r in enumerate((1.45, 1.75, 2.05)):
                lijn(q, spits(0, 2 * r, 3.0, 1.6 + .3 * k), .28, .3, .10 + .12 * k, "stone", tr if k % 2 == 0 else "#c98a5c")
                for s in (-1, 1):
                    q.cyl((s * r, .05 + .1 * k, 0), (s * r, .05 + .1 * k, 3.0), .12, "stone", tr, 10)
            for s in (-1, 1):                              # the way in, under the tower
                binnen = Part()
                upright(binnen, np.array([(-3.4, 0), (3.4, 0), (3.4, 4.6), (-3.4, 4.6)]), (), 0, .05, "stuc", "#fbf0da")
                q.put(binnen, [(s * 1.36, -3.95, 0)], s * PI / 2)
            q.box(-1.4, 1.4, -7.4, -.5, 4.6, 4.7, "glowpaint", rgb("#fff0d4", .3), 0)
            q.box(-1.5, 1.5, -7.6, .1, -.02, .018, "stone", "#d8c8a8", 0)
            q.cyl((0, -3.9, 4.6), (0, -3.9, 3.9), .015, "paint", IRON, 5)
            q.lathe([(0, 0), (.16, .06), (.20, .22), (.14, .40), (0, .46)], "glow", rgb("#ffd9a0", .9), 8, (0, -3.9, 3.45), 20)
            for s in (-1, 1):                              # both doors stand open
                d_ = Part().box(0, 1.25, -.05, .05, .1, 3.2, "wood", "#7a4a28", .01)
                for zz in (.7, 1.6, 2.5):
                    d_.box(.05, 1.0, .05, .08, zz, zz + .10, "paint", IRON, 0)
                q.put(d_, [(s * 1.28, -.45, 0)], -PI / 2 + (.35 if s < 0 else -.35))
            fronton(q, -2.7, 2.7, 5.2, 2.2, -.2, .42, tr, veld=col)
        elif i != 2:
            hoograam(q, 0, 1.4, 2.2, 5.4, 1.2, -.3)
        s2 = Part()
        slab(s2, 2 * T, 10.4, mat, col)
        s2.box(-2.4, 2.4, -.05, .06, 2.4, 7.6, "stone", tr, .04)
        klokplaat(s2, 0, 5.0, 1.72, .04)
        q.put(bak(s2), [(0, 0, 8.0)])
        s3 = Part()                                        # the bells: open between 18.7 and 24.4
        slab(s3, 2 * T, 7.6, mat, col, [np.array([(x - .95, .9)] + spits(x, 1.9, 4.2, 1.5) + [(x + .95, .9)]) for x in (-1.45, 1.45)], .5)
        for x in (-1.45, 1.45):
            lijn(s3, spits(x, 2.05, 4.2, 1.6), .2, .3, .08, "stone", tr)
            s3.box(x - 1.1, x + 1.1, -.4, .16, .72, .9, "stone", tr, .02)
        s3.cyl((0, .02, .9), (0, .02, 4.3), .16, "stone", tr, 12)
        q.put(bak(s3), [(0, 0, 18.4)])
        zet(p, q, [(*((a + b) / 2), 0)], yaw, 0.)
    for zz, h in ((8.0, .4), (18.4, .4), (25.6, .45)):
        strook(p, to, [(0, 0), (.18, .04), (.24, .14), (.24, h - .1), (0, h)], "stone", tr, z=zz)
    for x, y in to:                                        # corner buttresses and little spires
        s = np.sign(np.array([x, y]) - c)
        p.box(x - .55, x + .55, y - .55, y + .55, 0, 8.2, mat, tone(col, .93), .02)
        p.box(x - .42, x + .42, y - .42, y + .42, 8.2, 26.0, mat, tone(col, .93), .02)
        p.box(x - .62, x + .62, y - .62, y + .62, 8.0, 8.4, "stone", tr, .02)
        p.lathe([(.62, 0), (.62, 1.2), (.75, 1.25), (.75, 1.5), (.55, 1.55), (.05, 4.6), (0, 4.6)], "stone", tr, 8, (x, y, 26.0), 20)
        p.ball((x, y, 30.8), .18, "gloss", GOLD, 10, 6)
    p.plate(dij(to, -.4), (), 18.3, .3, "wood", "#7a5232")
    p.plate(dij(to, -.4), (), 26.1, .3, "wood", "#5a3a22")
    # the spire
    p.lathe([(4.75, 0), (3.6, 2.2), (2.35, 8.0), (.10, 22.2), (0, 22.2)], "leisteen", WHITE, 8, (*c, 26.0), 20, turn=(PI / 8, 2 * PI + PI / 8))
    for a in range(4):
        dakkapel(p, c[0] + 2.75 * math.sin(a * PI / 2), c[1] + 2.75 * math.cos(a * PI / 2), 29.6, 1.2, 1.5, 1.6, None, "zadel", "leisteen", wang=tr, yaw=-a * PI / 2)
    p.ball((*c, 48.3), .36, "gloss", GOLD, 14, 8)
    p.cyl((*c, 48.0), (*c, 50.2), .06, "gloss", GOLD, 8)
    q = Part()
    ell(q, (0, 0, 0), (.62, .12, .34), GOLD, "gloss", 16, 8)
    q.pipe(curve([(.4, 0, .1), (.62, 0, .42), (.66, 0, .62)], 6), .10, "gloss", GOLD, 7)
    q.cyl((.7, 0, .66), (.9, 0, .62), .05, "gloss", GOLD, 6, .01)
    for t in (.3, .6, .9):
        q.pipe(curve([(-.4, 0, .1), (-.85, 0, .2 + t * .5), (-1.05, 0, t * .7)], 7), .06, "gloss", GOLD, 6)
    p.put(q, [(*c, 50.3)], .6, 1.2)
    # steps to the door, lanterns, flowers along the walls
    for k in range(2):
        p.box(-2.6 + .3 * k, 2.6 - .3 * k, -1.9, -.75 - .35 * k + .4, .0, .12 * (k + 1), "stone", "#cfc6b4", .02)
    for s in (-1, 1):
        q = Part()
        lantaarnpaal(q, 0, .5, 3.4)
        p.put(q, [(s * 2.85, c[1] + T, 0)])
        plantenbak(p, s * 5.3 - 1.0, s * 5.3 + 1.0, y0 + .3, y0 + 1.1, 0, .5, rng, "#8a5a40", .5)
        g.doos(s * 5.3 - 1.0, s * 5.3 + 1.0, y0, y0 + 1.1, .5, 0, True)
        plint(p, [(X, y0), (X, y1)] if s > 0 else [(-X, y1), (-X, y0)], 1.0, "#a39c90", .12, False)
    g.doos(-X, X, y1, y0, Z)
    g.doos(-T, T, c[1] - T, c[1] + T, 26.0)
    g.doos(-1.6, 1.6, c[1] - 1.6, c[1] + 1.6, 40.0)
    t = Part()
    kuil(t, 2.6, 7.45, 4.6, 2.6, 1)
    p.put(t, [(0, c[1] + T, 0)])
    from zalen import kerkzaal
    kerkzaal(g, p, X, y0, y1, Z, spits, rng)
    for k in range(5):
        for s in (-1, 1):
            g.lamp(s * 7.4, -11.4 - 4.8 * k, 4.0, 120., "#ffb870", .0)
    return g.klaar()


def ziekenhuis():
    """The hospital, 50 by 42 and flat on top at 25 m for the helicopter: white with sea green, balconies full of plants,
    a round glass hall, and painted animals that climb up the wall."""
    w, d, T = 50.0, 42.0, 25.0
    g = Gebouw("Ziekenhuis", w, d, 84)
    p, rng = g.p, g.rng
    mat, col, zee, fr = "stuc", "#f7f6f0", "#3fae9a", "#2f5a5a"
    H, S, n = 5.2, 3.8, 5
    R = 5.0
    o = rond(blokvorm(w, d), [R, R, 1.6, 1.6], n=8)
    kort = lambda L: L < 1.3
    hw = 7.5
    ra = raamvak(mat, col, 3.0, .85, 3.0, soort="strak", lintel=None, sill=None, frame=fr, kans=.75)
    rb = raamvak(mat, col, .8, .85, 3.0, soort="strak", lintel=None, sill=None, frame=fr, kans=.1)
    lo = loggia(mat, col, 1.6, fr, "glas", "#9fe0d0", vol=.8, plafond="#e2f4ee", dicht=.12)

    def hal(q, b, h, r):
        q.box(-b / 2, b / 2, -6.0, -5.8, 0, h, mat, "#e2f4ee", 0)
        q.box(-b / 2, b / 2, -6.0, 0, h - .25, h, "paint", WHITE, 0)
        for x in np.linspace(-5, 5, 3):
            q.box(x - 1.4, x + 1.4, -3.4, -3.0, h - .30, h - .25, "glow", rgb("#fff6e2"), 0)
        q.box(-2.4, 2.4, -4.9, -4.1, 0, 1.1, "gloss", zee, .1)
        q.box(-2.5, 2.5, -5.0, -4.0, 1.1, 1.18, "teak", WHITE, .02)
        mens(q, -.8, -5.2, .75, r, True, trui="#f4fbfa")
        mens(q, 1.0, -5.2, .75, r, trui="#8fd0c8")
        ell(q, (0, -5.78, 2.9), (.75, .06, .75), "#e02020", "gloss", 24, 8)
        for x0, x1, z0, z1 in ((-.5, .5, 2.76, 3.04), (-.14, .14, 2.4, 2.76), (-.14, .14, 3.04, 3.4)):
            q.box(x0, x1, -5.74, -5.68, z0, z1, "paint", WHITE, 0)
        for s in (-1, 1):
            q.box(s * b / 2, s * (b / 2 - .2), -6, 0, 0, h, mat, col, 0)
            t = Part()                                     # a bed on wheels: it bounces
            t.box(-1.0, 1.0, -.46, .46, .26, .34, "steel", WHITE, .02)
            t.box(-.98, .98, -.44, .44, .34, .52, "fabric", WHITE, .06)
            t.box(-.98, .42, -.47, .47, .40, .545, "fabric", zee, .05)
            t.box(.50, .92, -.32, .32, .50, .62, "fabric", "#fff6d8", .06)
            for e in (-1, 1):
                t.box(e * 1.0 - .03, e * 1.0 + .03, -.46, .46, .26, .98 if e > 0 else .80, "gloss", "#dff2ee", .02)
                for v in (-.38, .38):
                    t.cyl((e * .86, v, .08), (e * .86, v, .28), .025, "steel", WHITE, 7)
                    t.cyl((e * .86, v - .03, .07), (e * .86, v + .03, .07), .07, "rubber", "#3a4046", 10)
            q.put(t, [(s * 5.0, -3.4, 0)], 0. if s > 0 else PI)
            g.binnen.append((s * 5.0 - 1.0, s * 5.0 + 1.0, -3.86, -2.94, 0., .53, True)) if len(g.binnen) < 2 else None
            groen(q, (s * 6.4 - .5, -2.4, .6), (s * 6.4 + .5, -1.4, 2.0), 160, r, .22)
            q.lathe([(0, 0), (.36, 0), (.42, .62), (0, .55)], "gloss", WHITE, 16, (s * 6.4, -1.9, 0))
            # fixed glass beside the doorway
            for k in range(4):
                x0 = s * (2.0 + 1.35 * k)
                q.box(x0 - .045, x0 + .045, -.18, .06, 0, h - .4, "paint", fr, .01)
        from zalen import ziekenzaal
        ziekenzaal(g, q, r)
        q.box(-b / 2, b / 2, -.2, .06, 3.0, 3.14, "paint", fr, .01)
        q.box(-b / 2, b / 2, -.25, .10, h - .5, h, "paint", fr, .01)
    voor = [i for i in range(len(o)) if np.linalg.norm(o[(i + 1) % len(o)] - o[i]) > 35 and o[i][1] > -1][0]
    g.ring(o, 0, H, lambda i, L: [rb] if kort(L) else [ra] * 3 + [(hal, hw * 2)] + [ra] * 3 if i == voor else [ra] * max(1, int(L / 4.1)))
    for k in range(n):
        h = S if k < n - 1 else T - H - S * (n - 1)
        rij = [ra, lo, lo, ra, lo, ra, lo, lo, ra] if k < n - 1 else [ra] * 9
        g.ring(o, H + S * k, h, lambda i, L: [rb] if kort(L) else rij if i == voor else ([lo, ra] * 5)[:max(1, int(L / 4.1))] if L > 25 and i != voor and k < n - 1 and abs(o[i][0]) > w / 2 - .1 else [ra] * max(1, int(L / 4.1)))
        strook(p, o, [(0, 0), (.30, .03), (.30, .30), (0, .34)], "gloss", zee if k in (0, n - 1) else WHITE, z=H + S * k - .17)
    strook(p, o, [(0, -.6), (.45, -.55), (.45, .30), (0, .30), (0, .0)], "stone", WHITE, z=T)
    strook(p, o, [(.451, -.28), (.47, -.28), (.47, -.02), (.451, -.02)], "gloss", zee, z=T)
    p.plate(o, (), T, .4, "concrete", "#a4aaab")
    plint(p, np.vstack([[(hw, 0)], np.roll(o, -(voor + 1), 0), [(-hw, 0)]]), .8, "#8fa09c", .10, False)
    # the round canopy on slim columns, with its red cross
    kap = cirkel(0, .6, 8.2, 40, 4.2)
    p.plate(kap, (), 4.9, .42, "gloss", WHITE)
    strook(p, kap, [(0, -.46), (.05, -.46), (.05, .04), (-.05, .04)], "gloss", zee, z=4.9)
    for x in np.linspace(-6, 6, 7):
        ell(p, (x, 2.4, 4.48), (.20, .20, .05), rgb("#fff6e2"), "lamp", 12, 5)
    for x in (-5.4, 5.4):
        p.cyl((x, 3.0, 0), (x, 3.0, 4.6), .16, "gloss", WHITE, 14)
    # the sign on the front and on the right side: where the game used to hang its own
    for yaw, at, b in ((0., (0, .46, 13.2), 8.6), (-PI / 2, (w / 2 + .46, -d / 2, 13.2), 8.6)):
        q = Part()
        q.box(-b, b, -.75, 0, -1.9, 1.9, "gloss", WHITE, .08)
        q.box(-b + .15, b - .15, 0, .03, -1.75, 1.75, "gloss", "#f3fbf8", 0)
        q.box(-7.3, -5.0, .03, .12, -.38, .38, "glowpaint", rgb("#e02020", .7), .03)
        q.box(-6.53, -5.77, .03, .12, -1.15, 1.15, "glowpaint", rgb("#e02020", .7), .03)
        words(q, "ZIEKENHUIS", 1.7, .03, 0, 1.75, "#1f8f78", .10, wide=11.6)
        p.put(q, [at], yaw)
    # a giraffe on the left, a monkey and a bear on the right, painted as flat figures
    dier(p, -19.4, 0.36, 5.6, "giraf")
    dier(p, 19.6, 0.36, 9.4, "aap")
    dier(p, 16.0, 0.36, 5.6, "beer")
    for s in (-1, 1):
        plantenbak(p, s * 13 - 3.2, s * 13 + 3.2, .7, 1.7, 0, .5, rng, WHITE, .55, True)
        g.doos(s * 13 - 3.2, s * 13 + 3.2, 0, 1.7, .5, 0, True)
        vlaggetje(p, s * 9.6, 3.2, 0, 8.0, ((zee, WHITE, zee), (WHITE, "#e02020", WHITE))[s > 0], 2.0)
    # on the roof, away from the pad in the middle
    p.box(-22.5, -13, -39.5, -31, T, T + 3.0, mat, "#e6ecea", .08)
    p.box(-22.9, -12.6, -39.9, -30.6, T + 3.0, T + 3.25, "gloss", zee, .06)
    for x in (12.5, 16.5, 20.5):
        airco(p, x, -36.5, T + .02, 0, 1.3)
    zonnepanelen(p, -21, -10.5, -13, -4, T + .02, 4)
    dakterras(p, 11.5, 21.5, -13.0, -4.5, T + .02, rng, 2)
    g.doos(-w / 2 + R * .3, w / 2 - R * .3, -d, -6.0, T)
    g.doos(-w / 2, w / 2, -d, -R * .9, T)
    g.doos(-w / 2 + R * .3, -hw, -6.1, 0, T)
    g.doos(hw, w / 2 - R * .3, -6.1, 0, T)
    g.doos(-hw - .1, hw + .1, -6.1, 0, T, H - .3)
    for s in (-1, 1):
        a, b = sorted((s * 2.0, s * hw))
        g.doos(a, b, -.25, .1, H)
        g.doos(s * 5.4 - .2, s * 5.4 + .2, 2.8, 3.2, 4.6)
    g.doos(-2.5, 2.5, -5.0, -4.0, 1.2)
    g.doos(-7.0, 7.0, .1, 3.6, 4.92, 4.45)
    for x in (-4.5, 4.5):
        g.lamp(x, 2.4, 4.2, 420., "#fff4e0", .3)
    g.lamp(0, -3.2, 4.2, 600., "#fff4e0", .4)
    g.plek["Schuif"] = (0, 0, 0)
    g.zalen.append((0, 0, 0, 0, 14.6, 5.8, 4.9, 3.8, 6))
    g.top = (0, -21, T, 7.)
    return g.klaar()


def dier(p, x, y, z, wie):
    """A flat painted animal on the wall."""
    q = Part()
    e = lambda u, v, a, b, c, dy=0., R=None: ell(q, (u, dy, v), (a, .07, b), c, "gloss", 20, 8, R=R)
    if wie == "giraf":
        c, k = "#ffc85a", "#b8682a"
        q.sweep(buig([(0, 0, 0), (.1, 0, 4.0), (.7, 0, 8.6)], 14), np.column_stack([.06 * np.cos(np.arange(12) * PI / 6), .62 * np.sin(np.arange(12) * PI / 6)]), "gloss", c, up=(0, 1, 0), scale=np.linspace(1.35, .85, 14))
        for u, v, r in ((-.1, 1.0, .34), (.35, 2.1, .30), (-.05, 3.2, .32), (.45, 4.3, .28), (.15, 5.4, .28), (.62, 6.4, .25), (.45, 7.4, .24)):
            e(u, v, r, r * 1.2, k, .07)
        e(1.05, 9.1, 1.05, .62, c, .06, roty(.25))
        e(1.75, 8.85, .48, .42, "#ffe2a8", .09)
        for u in (1.7, 1.95):
            e(u, 9.0, .06, .08, "#5a3018", .15)
        for s in (0, .5):
            q.cyl((.55 + s, 0, 9.5), (.45 + s, 0, 10.3), .08, "gloss", c, 8)
            q.ball((.45 + s, 0, 10.35), .16, "gloss", k, 10, 7)
        e(.05, 9.45, .42, .18, c, .02, roty(-.4))
        e(1.05, 9.3, .17, .22, WHITE, .13)
        e(1.10, 9.3, .09, .13, "#1c1c20", .18)
        q.pipe(curve([(1.45, .16, 8.68), (1.72, .17, 8.58), (2.0, .16, 8.68)], 6), .035, "gloss", "#5a3018", 6)
        q.pipe(curve([(2.1, .1, 8.7), (2.5, .1, 8.5), (2.7, .1, 8.75)], 8), .05, "gloss", "#3f9a3c", 6)
        e(2.75, 8.8, .22, .12, "#5cb84a", .1)
    elif wie == "aap":
        c, l = "#8a5230", "#f3c89a"
        q.pipe(curve([(-.3, 0, 5.6), (-.35, 0, 3.6), (-.2, 0, 1.6)], 10), .20, "gloss", c, 9)
        e(.0, 1.2, .78, 1.05, c)
        e(.08, 1.05, .48, .68, l, .06)
        e(.05, 2.65, .74, .68, c, .05)
        for s in (-1, 1):
            e(.05 + s * .75, 2.75, .26, .28, c, .02)
            e(.05 + s * .75, 2.75, .15, .17, l, .07)
            e(.05 + s * .22, 2.80, .13, .17, WHITE, .14)
            e(.07 + s * .20, 2.80, .07, .10, "#1c1c20", .19)
        e(.05, 2.45, .46, .34, l, .10)
        q.pipe(curve([(-.2, .18, 2.42), (.05, .2, 2.28), (.32, .18, 2.42)], 7), .035, "gloss", "#7a2a22", 6)
        q.pipe(curve([(.5, 0, 1.6), (1.2, 0, 1.3), (1.5, 0, 2.2)], 10), .17, "gloss", c, 9)
        q.pipe(curve([(1.42, .1, 2.2), (1.75, .1, 2.5), (1.65, .1, 3.0)], 8), .12, "gloss", "#ffd23f", 8)
        q.pipe(curve([(-.5, 0, .5), (-1.4, 0, .4), (-1.5, 0, 1.4), (-1.0, 0, 1.5)], 14), .09, "gloss", c, 7)
        for s in (-1, 1):
            q.pipe(curve([(s * .4, 0, .5), (s * .8, 0, -.1), (s * .5, 0, -.7)], 8), .18, "gloss", c, 8)
        q.pipe([(-.3, -.02, 5.6), (-.3, -.02, 14.0)], .06, "gloss", "#3f9a3c", 6)
    else:
        c, l = "#e8a86a", "#ffe6c2"
        e(0, 1.3, 1.15, 1.35, c)
        e(0, 1.15, .72, .90, l, .06)
        e(0, 3.1, .95, .88, c, .05)
        for s in (-1, 1):
            e(s * .72, 3.8, .32, .32, c, .02)
            e(s * .72, 3.8, .17, .17, l, .07)
            e(s * .33, 3.28, .10, .14, "#1c1c20", .15)
            e(s * 1.15, 1.7, .32, .75, c, .03, roty(s * .5))
            e(s * .62, .15, .42, .34, c, .08)
            e(s * .62, .13, .22, .18, l, .14)
        e(0, 2.85, .44, .34, l, .11)
        e(0, 3.0, .15, .11, "#4a2a18", .18)
        q.pipe(curve([(-.2, .2, 2.78), (0, .22, 2.68), (.2, .2, 2.78)], 6), .035, "gloss", "#4a2a18", 6)
        q.box(.35, 1.15, .10, .18, 1.35, 1.75, "gloss", WHITE, .05)     # a plaster
        q.box(.65, .85, .18, .20, 1.42, 1.68, "gloss", "#e02020", 0)
    p.put(q, [(x, y, z)])


def lijst():
    return [("Museum", museum), ("Markthal", markthal), ("Kerk", kerk), ("Ziekenhuis", ziekenhuis)]
