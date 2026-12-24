"""The winter village, second half: church, inn, bakery, the hut at the ice, a mug of chocolate as a stall, and all that goes up and down the mountain."""
from winter import *

STEEN_G = "#b9b0a4"


def uitoren(p, x, y, z, r, h, col="#4f9a86", mat="gloss", rng=None):
    """An onion of copper with a cap of snow, a ball and a cock."""
    prof = [(r * .98, 0), (r * 1.18, h * .10), (r * 1.24, h * .20), (r * 1.08, h * .34), (r * .70, h * .48), (r * .36, h * .60), (r * .20, h * .74), (r * .10, h * .90), (r * .04, h)]
    f = np.array(curve([(a, 0, b) for a, b in prof], 34))
    p.lathe([(a, c) for a, _, c in f], mat, col, 32, (x, y, z), 80)
    for k in range(16):
        t = 2 * PI * k / 16
        p.pipe([(x + (a + .015) * math.cos(t), y + (a + .015) * math.sin(t), z + c) for a, _, c in f[::2]], .035, mat, tone(col, .85), 5)
    s = [(a, c) for a, _, c in f if h * .21 < c < h * .47]
    P = np.array([[((a + .06 + .05 * math.sin(k * 1.7)) * math.cos(2 * PI * k / 30), (a + .06 + .05 * math.sin(k * 1.7)) * math.sin(2 * PI * k / 30), c + .04) for a, c in s] for k in range(31)])
    P += [x, y, z]
    p.sheet(P, "sneeuw", SNEEUW, None)
    p.ball((x, y, z + h + .12), .16, "gloss", GOLD, 12, 8)
    p.cyl((x, y, z + h), (x, y, z + h + 1.1), .03, "gloss", GOLD, 7)
    o = np.array([(-.42, .18), (-.34, .0), (-.10, -.08), (.16, .02), (.26, .22), (.36, .20), (.34, .30), (.26, .36), (.16, .30), (.08, .10), (-.14, .10), (-.26, .34), (-.46, .36)])
    q = Part()
    upright(q, o, (), .015, .03, "gloss", GOLD)
    upright(q, o * [-1, 1], (), .015, .001, "gloss", GOLD) if False else None
    p.put(q, [(x, y, z + h + 1.0)], .4), p.put(q, [(x, y, z + h + 1.0)], .4, R=rotz(.4) @ np.diag([1., -1., 1.])) if False else None


def glasinlood(p, x, z0, z1, b, y, rng, thema=0):
    """A window of coloured panes that glow, with a round top."""
    cs = ("#ff5a4a", "#ffc23a", "#4aa8ff", "#5fd07a", "#c07aff", "#ff8ac0")
    n, m = 3, max(3, int((z1 - z0) / .42))
    top = lambda u: z1 + math.sqrt(max(0, (b / 2) ** 2 - u * u))
    for i in range(n):
        for j in range(m + 2):
            u0, u1 = -b / 2 + b * i / n, -b / 2 + b * (i + 1) / n
            a, c = z0 + (z1 - z0) * j / m, z0 + (z1 - z0) * (j + 1) / m
            t0, t1 = min(c, top(u0)), min(c, top(u1))
            tm = min(c, top((u0 + u1) / 2))
            if max(t0, t1, tm) <= a + .02:
                continue
            o = [(x + u0 + .012, a + .012), (x + u1 - .012, a + .012), (x + u1 - .012, max(a + .013, t1 - .012)), (x + (u0 + u1) / 2, max(a + .014, tm - .012)), (x + u0 + .012, max(a + .013, t0 - .012))]
            upright(p, np.array(o), (), y, .02, "glowpaint", rgb(cs[(i * 2 + j + thema) % 6], .72))
    upright(p, gat(x - b / 2, x + b / 2, z0, z1, b / 2), (), y - .02, .02, "paint", "#2a2620")
    lijn(p, [(x - b / 2, z0)] + boog(x - b / 2, x + b / 2, z1, b / 2, 14) + [(x + b / 2, z0)], .10, .12, y + .06, "stone", STEEN_G)
    p.box(x - b / 2 - .12, x + b / 2 + .12, y - .02, .14, z0 - .12, z0, "stone", STEEN_G, .015), p.box(x - b / 2 - .06, x + b / 2 + .06, .0, .13, z0, z0 + .06, "sneeuw", SNEEUW, .025)


def kerkraam(col, n=1, b=1.0, z0=1.5, z1=3.4, extra=None, deur=None):
    def maak(p, w, h, rng):
        xs = [(-(n - 1) / 2 + k) * w / n for k in range(n)]
        gt = [gat(x - b / 2, x + b / 2, z0, z1, b / 2) for x in xs]
        if deur:
            gt.append(gat(-deur[0] / 2, deur[0] / 2, 0, deur[1], deur[0] / 2))
        slab(p, w, h, "stuc", col, gt)
        for k, x in enumerate(xs):
            glasinlood(p, x, z0, z1, b, -.20, rng, k * 2)
        if extra:
            extra(p, w, h, rng)
    return maak


def kerk():
    """The white church: a nave with coloured windows and a tower with an onion, a clock on four sides and a bell that he can ring."""
    w, d, H, h = 8.6, 15.5, 5.4, 4.6
    g = Huis("Kerk", 12, 22, 1210)
    p, rng = g.p, g.rng
    wit, T, tz = "#f6f1e6", 4.6, 13.2                       # the tower stands before the nave
    ty0 = -T
    for a, b, n in (((w / 2, ty0), (w / 2, ty0 - d), 4), ((-w / 2, ty0 - d), (-w / 2, ty0), 4)):
        g.wand(a, b, 0, H, [kerkraam(wit, n)], 0, 1)
    g.wand((w / 2, ty0 - d), (-w / 2, ty0 - d), 0, H, [kerkraam(wit, 2)], 0, 1)
    g.wand((-w / 2, ty0), (-T / 2, ty0), 0, H, [blind("stuc", wit)], 0, 1), g.wand((T / 2, ty0), (w / 2, ty0), 0, H, [blind("stuc", wit)], 0, 1)
    kapdak(p, -w / 2, w / 2, ty0 - d, ty0, H, h, "y", "leisteen", "#5a6670", "stuc", wit, .45, .30, "#e9e2d0", None, rng, True)
    dakvacht(p, -w / 2, w / 2, ty0 - d, ty0, H, h, rng, .48, .32, .34, "y")
    for s in (-1, 1):                                      # buttresses under the snow
        for k in range(5):
            y = ty0 - .4 - k * (d - .8) / 4
            p.box(*sorted((s * w / 2, s * (w / 2 + .62))), y - .28, y + .28, 0, 3.4, "stuc", tone(wit, .96), .03)
            p.sweep([(s * (w / 2 + .70), y, 3.36), (s * w / 2, y, 4.1)], rect(-.33, .33, -.05, .05), "stone", STEEN_G, up=(-s * .7, 0, .7))
            p.box(*sorted((s * w / 2, s * (w / 2 + .66))), y - .30, y + .30, 3.40, 3.62, "sneeuw", SNEEUW, .08)
            g.doos(*sorted((s * w / 2, s * (w / 2 + .62))), y - .28, y + .28, 3.4)

    def voor(q, W, hh, r):
        q.box(-W / 2, W / 2, -.05, .08, hh - .30, hh - .05, "stone", STEEN_G, .02)
    g.wand((-T / 2, 0), (T / 2, 0), 0, 5.2, [kerkraam(wit, 0, extra=voor, deur=(1.9, 1.7))], 0, 1)
    q = Part()                                              # two leaves of oak in the round door
    for s in (-1, 1):
        o = [(0, 0), (s * .94, 0), (s * .94, 1.7)] + [(s * .94 * math.cos(t), 1.7 + .94 * math.sin(t)) for t in np.linspace(0, PI / 2, 9)[1:]]
        o = np.array(o)[::(1 if s > 0 else -1)]
        upright(q, o, (), 0, .06, "wood", tone("#8a5a34", 1. if s > 0 else .95))
        for z in (.45, 1.35):
            q.box(*sorted((s * .10, s * .88)), 0, .025, z, z + .09, "paint", IRON, .008)
        q.ball((s * .12, .05, 1.05), .05, "gloss", GOLD, 9, 6)
    p.put(q, [(0, -.16, .02)])
    lijn(p, [(-1.07, 0), (-1.07, 1.7)] + boog(-1.07, 1.07, 1.7, 1.07, 14) + [(1.07, 1.7), (1.07, 0)], .24, .26, .07, "stone", STEEN_G)
    for a, b in (((T / 2, 0), (T / 2, -T)), ((-T / 2, -T), (-T / 2, 0))):
        g.wand(a, b, 0, 5.2, [kerkraam(wit, 1, .7, 2.0, 3.4, voor)], 0, 1)
    ringen = [((-T / 2, 0), (T / 2, 0)), ((T / 2, 0), (T / 2, -T)), ((T / 2, -T), (-T / 2, -T)), ((-T / 2, -T), (-T / 2, 0))]

    def klok(q, W, hh, r):
        klokplaat(q, 0, 2.6, .95, .02)
        voor(q, W, hh, r)
    for a, b in ringen:
        g.wand(a, b, 5.2, 4.2, [blind("stuc", wit, klok)], 0, 1)

    def galm(q, W, hh, r):                                 # open arches: the bell hangs behind them
        slab(q, W, hh, "stuc", wit, [gat(s * .85 - .55, s * .85 + .55, .75, 2.1, .55) for s in (-1, 1)], dik=.42)
        for s in (-1, 1):
            lijn(q, [(s * .85 - .55, .75)] + boog(s * .85 - .55, s * .85 + .55, 2.1, .55, 10) + [(s * .85 + .55, .75)], .11, .10, .05, "stone", STEEN_G)
            q.box(s * .85 - .66, s * .85 + .66, -.42, .12, .64, .76, "stone", STEEN_G, .015), q.box(s * .85 - .6, s * .85 + .6, -.2, .10, .75, .82, "sneeuw", SNEEUW, .03)
        q.box(-W / 2, W / 2, -.05, .10, hh - .26, hh, "stone", STEEN_G, .02)
    for a, b in ringen:
        g.wand(a, b, 9.4, 3.8, [galm], 0, 1)
    p.box(-T / 2 + .3, T / 2 - .3, -T + .3, -.3, 9.35, 9.45, "wood", "#7a5636", 0), p.box(-T / 2 + .3, T / 2 - .3, -T + .3, -.3, tz - .1, tz, "wood", "#7a5636", 0)
    p.box(-T / 2 + .3, T / 2 - .3, -T / 2 - .10, -T / 2 + .10, 12.3, 12.55, "wood", "#6b4426", .02)
    m = (0, -T / 2)
    p.box(-T / 2 - .18, T / 2 + .18, -T - .18, .18, tz, tz + .22, "stone", STEEN_G, .04)
    p.lathe([(T / 2 * 1.30, 0), (T / 2 * 1.02, .55), (T / 2 * .82, 1.05)], "gloss", "#4f9a86", 4, (*m, tz + .20), 20, (PI / 4, 2 * PI + PI / 4)), p.lathe([(T / 2 * 1.34, .04), (T / 2 * 1.10, .55), (T / 2 * .84, .98)], "sneeuw", SNEEUW, 4, (*m, tz + .28), 20, (PI / 4, 2 * PI + PI / 4))
    p.lathe([(1.75, 0), (1.75, 1.5), (1.95, 1.6), (1.95, 1.72)], "stuc", wit, 8, (*m, tz + 1.15), 20)
    for k in range(8):
        t = 2 * PI * (k + .5) / 8
        q = Part()
        upright(q, gat(-.26, .26, 0, .7, .26), (), .02, .02, "glowpaint", rgb("#ffcf7a", .7))
        p.put(q, [(m[0] + 1.62 * math.cos(t), m[1] + 1.62 * math.sin(t), tz + 1.45)], t - PI / 2)
    uitoren(p, *m, tz + 2.85, 1.85, 6.2)
    treden(p, -1.7, 1.7, 2, .15, .34, .0, STEEN_G, False)
    g.doos(-1.7, 1.7, 0, .68, .15, 0, True), g.doos(-1.7, 1.7, 0, .34, .30, 0, True)
    lantaarnhuis(p, -1.45, .06, 2.2), lantaarnhuis(p, 1.45, .06, 2.2)
    p.pipe([(2.62, -.9, 9.6), (2.62, -.9, 1.4)], .025, "fabric", "#d9c59a", 7), p.ball((2.62, -.9, 1.3), .10, "fabric", "#c8302f", 10, 7)      # the rope of the bell
    g.plek.update(Klok=(0, -T / 2, 12.3), Touw=(2.62, -.9, 1.3))
    for s in (-1, 1):
        kerstboompje(p, s * 2.75, .5, 0, 1.7, rng) if s < 0 else None
    g.lamp(0, 1.3, 2.7, 320), g.lamp(0, -T / 2, 10.6, 260, "#ffc987"), g.lamp(0, .8, 7.9, 120)
    g.doos(-T / 2, T / 2, -T, 0, tz + 4), g.doos(-w / 2, w / 2, ty0 - d, ty0, H + 2.4)
    for a, b in (((w / 2, ty0), (w / 2, ty0 - d)), ((-w / 2, ty0 - d), (-w / 2, ty0)), ((w / 2, ty0 - d), (-w / 2, ty0 - d)), ((T / 2, 0), (T / 2, -T)), ((-T / 2, -T), (-T / 2, 0))):
        keien(p, a, b, .6, rng)
    sneeuwrand(p, [(T / 2 + .9, -.6), (T / 2 + .9, ty0 + .3), (w / 2 + .85, ty0 - .2), (w / 2 + .85, ty0 - d - .3), (-w / 2 - .85, ty0 - d - .3), (-w / 2 - .85, ty0 - .2), (-T / 2 - .9, ty0 + .3), (-T / 2 - .9, -.6)], rng)
    return g.klaar()


def kerkklok():
    """The bell: hangs in the origin, swings about x."""
    p = Part()
    p.lathe([(0, -.10), (.12, -.10), (.16, -.20), (.34, -.34), (.40, -.75), (.50, -1.05), (.66, -1.22), (.66, -1.28), (.56, -1.26), (.34, -.80), (.20, -.35), (0, -.26)][::-1], "gloss", "#c8963a", 28)
    p.box(-.62, .62, -.10, .10, -.12, .12, "wood", "#6b4426", .02), p.cyl((0, 0, -.3), (0, 0, -1.22), .03, "steel", "#5a6068", 8), p.ball((0, 0, -1.25), .10, "steel", "#5a6068", 10, 7)
    return {"Kerkklok": p}


def herberg():
    """The inn: broad and high, balconies on two storeys, a terrace with a fire and a long table under furs."""
    w, d, h0, h1, h2, h = 17.4, 12.6, 3.2, 2.85, 2.75, 5.0
    g = Huis("Herberg", w + 3, d + 5, 1211)
    p, rng, hout = g.p, g.rng, HOUTEN[1]
    wit = "#f7efe0"
    g.wand((-w / 2, 0), (w / 2, 0), 0, h0, [muurvak("stuc", wit, [(-6.6, 1.7, .9, 2.4), (-3.9, 1.7, .9, 2.4), (3.9, 1.7, .9, 2.4), (6.6, 1.7, .9, 2.4)], "#2f6f8f", deur=(0, 2.2, 1.75, "#7a3a24", True, 1.1))], 0, 1)
    zij = [(-4.2, 1.4, .9, 2.3), (0, 1.4, .9, 2.3), (4.2, 1.4, .9, 2.3)]
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h0, [muurvak("stuc", wit, zij, "#2f6f8f")], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h0, [muurvak("stuc", wit, [(-5, 1.4, .9, 2.3), (-1.8, 1.4, .9, 2.3), (5, 1.4, .9, 2.3)], "#2f6f8f", deur=(2, 1.1, 2.15, "#7a4a2a", False, 0))], 0, 1)
    gw = .26
    W, D = w + gw, d + gw
    for z, hh, vol in ((h0, h1, 1), (h0 + h1, h2, 0)):
        v = [(-7.0, 1.15, .75, 2.05), (-4.9, 1.15, .75, 2.05), (-2.6, 1.4, .06, 2.15), (0, 1.15, .75, 2.05), (2.6, 1.4, .06, 2.15), (4.9, 1.15, .75, 2.05), (7.0, 1.15, .75, 2.05)]
        g.wand((-W / 2, gw / 2), (W / 2, gw / 2), z, hh, [muurvak("hout", hout, v, None, kans=.9)], 0, 1)
        for a, b in (((W / 2, gw / 2), (W / 2, gw / 2 - D)), ((-W / 2, gw / 2 - D), (-W / 2, gw / 2))):
            g.wand(a, b, z, hh, [muurvak("hout", hout, [(-4.4, 1.1, .75, 2.0), (-1.5, 1.1, .75, 2.0), (1.5, 1.1, .75, 2.0), (4.4, 1.1, .75, 2.0)], "#2f6f8f" if vol else ROOD, bak=.5)], 0, 1)
        g.wand((W / 2, gw / 2 - D), (-W / 2, gw / 2 - D), z, hh, [muurvak("hout", hout, [(-6, 1.1, .75, 2.0), (-2, 1.1, .75, 2.0), (2, 1.1, .75, 2.0), (6, 1.1, .75, 2.0)], "#2f6f8f")], 0, 1)
        hoekkoppen(p, W, D, z, hh, hout, rng, gw / 2)
        p.box(-W / 2 - .03, W / 2 + .03, -D + gw / 2 - .03, gw / 2 + .03, z - .16, z + .02, "wood", tone(hout, .62), .02)
    H = h0 + h1 + h2

    def top(q, W_, h_):
        gt = []
        for x in (-2.1, 0, 2.1):
            raam(q, x - .6, x + .6, .5, 1.9, -.2, CREME, "roeden", 0, None, None, rng, kans=1.)
            gt.append(gat(x - .6, x + .6, .5, 1.9))
        raam(q, -.4, .4, 2.75, 3.5, -.2, CREME, "kruis", 0, None, None, rng, kans=1.)
        for s in (-1, 1):
            hartje(q, s * 4.6, .7, .06, .2)
        return gt + [gat(-.4, .4, 2.75, 3.5)]
    bergdak(g, W, D, H, h, hout, "#e9dcc4", top, y=gw / 2, uit=1.25, kop=1.75, dik=.48)
    balkonbak(p, -W / 2 + .1, W / 2 - .1, gw / 2, h0, h1, hout, rng, 1.45), balkonbak(p, -W / 2 + .1, W / 2 - .1, gw / 2, h0 + h1, h2, hout, rng, 1.35)
    schouw(g, 4.6, -d * .4, H + 2.0, H + h + 1.0), schouw(g, -4.6, -d * .62, H + 2.0, H + h + .8, 1)
    for a, b in (((-w / 2, .02), (-1.3, .02)), ((1.3, .02), (w / 2, .02)), ((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0)), ((w / 2, -d), (-w / 2, -d))):
        keien(p, a, b, .7, rng)
    # the sign: a bed under a moon, big, over the door; antlers above it
    bordjehang(p, -1.9, .1, 2.35, "bed"), bordjehang(p, 1.9, .1, 2.35, "beker")
    eland(p, 0, gw / 2 + .06, h0 + 2.35, 0, .62)
    groenslinger(p, (-w / 2, 1.60, h0 - .15), (-3, 1.60, h0 - .15), .3, rng), groenslinger(p, (-3, 1.60, h0 - .15), (3, 1.60, h0 - .15), .35, rng), groenslinger(p, (3, 1.60, h0 - .15), (w / 2, 1.60, h0 - .15), .3, rng)
    # the terrace: planks swept clean, a rail with lanterns, a fire bowl, tables with furs
    ty = 6.2
    planken(p, -w / 2, w / 2, .05, ty, .16, rng, "y", .24, "#b08458")
    p.box(-w / 2, w / 2, ty - .08, ty + .02, -.1, .12, "wood", "#7a5636", .015)
    g.doos(-w / 2, w / 2, 0, ty, .16, 0, True)
    for a, b in ((-w / 2, -1.7), (1.7, w / 2)):
        balustrade(p, a, b, ty - .06, .16, .85, tone(hout, 1.15), rng=rng)
        p.box(a, b, ty - .16, ty + .0, 1.0, 1.10, "sneeuw", SNEEUW, .04), g.doos(a, b, ty - .16, ty + .02, 1.05)
        for x in (a + .1, b - .1):
            p.box(x - .11, x + .11, ty - .20, ty + .02, .16, 1.5, "wood", tone(hout, .8), .02)
            p.lathe([(.12, 1.5), (.15, 1.55), (.15, 1.62)], "steel", IRON, 8, (x, ty - .09, 0)), p.lathe([(.10, 1.62), (.13, 1.95)], "glow", rgb("#ffd592", .9), 8, (x, ty - .09, 0)), p.lathe([(.19, 1.95), (.10, 2.10), (0, 2.18)], "steel", IRON, 8, (x, ty - .09, 0)), p.lathe([(.17, 2.0), (.10, 2.13), (0, 2.22)], "sneeuw", SNEEUW, 8, (x, ty - .09, 0))
    for s in (-1, 1):
        balustrade_zij = Part()
        balustrade(balustrade_zij, -ty / 2 + .1, ty / 2 - .1, 0, 0, .85, tone(hout, 1.15), rng=rng)
        p.put(balustrade_zij, [(s * (w / 2 - .06), ty / 2, .16)], -s * PI / 2), g.doos(*sorted((s * w / 2, s * (w / 2 - .16))), 0, ty, 1.05)
    x, y = -5.6, 3.6                                        # the fire bowl with a ring of stumps
    p.lathe([(.30, .16), (.26, .30), (.62, .52), (.70, .62), (.66, .62), (.2, .48)], "steel", "#5a4a40", 22, (x, y, 0))
    for k in range(6):
        t = k * PI / 3
        p.cyl((x + .34 * math.cos(t), y + .34 * math.sin(t), .56), (x - .30 * math.cos(t), y - .30 * math.sin(t), .70), .06, "bark", "#5a4030", 7)
    for k in range(12):
        t = 2 * PI * k / 12
        p.ball((x + .32 * rng.random() * math.cos(t), y + .32 * rng.random() * math.sin(t), .62), .08, "glow", rgb(("#ff6a1e", "#ffb03a")[k % 2], .9), 7, 5)
    g.plek["Vuur"] = (x, y, .66)
    g.lamp(x, y, 1.5, 380, "#ff9a4a", .3), g.doos(x - .6, x + .6, y - .6, y + .6, .62)
    for k in range(5):
        t = 2 * PI * k / 5 + .5
        a, b = x + 1.65 * math.cos(t), y + 1.65 * math.sin(t)
        p.cyl((a, b, .16), (a, b, .58), .24, "bark", "#6f5138", 12), p.cyl((a, b, .58), (a, b, .60), .23, "wood", "#d6a873", 12), vacht(p, a, b, .60, .28, "#efe6d6", t)
        g.doos(a - .22, a + .22, b - .22, b + .22, .60)
        if k == 0:
            g.plek["Zit"] = (a, b, .60)
    for x in (4.4, 7.0):                                   # long tables
        p.box(x - .42, x + .42, 1.9, 5.1, .84, .92, "wood", "#c08a54", .015)
        for yy in (2.2, 4.8):
            p.box(x - .34, x + .34, yy - .05, yy + .05, .16, .84, "wood", "#7a5636", .015)
        for s in (-1, 1):
            p.box(x + s * .85 - .17, x + s * .85 + .17, 1.95, 5.05, .56, .62, "wood", "#c08a54", .012)
            for yy in (2.3, 4.7):
                p.box(x + s * .85 - .14, x + s * .85 + .14, yy - .04, yy + .04, .16, .56, "wood", "#7a5636", .012)
            for yy in (2.7, 4.2):
                vacht(p, x + s * .85, yy, .62, .26, ("#efe6d6", "#c8a888")[int(s > 0)], .3)
        for k in range(4):
            beker(p, x + rng.uniform(-.25, .25), 2.3 + k * .75, .92, ("#c8302f", "#2f7fb8", "#fff3e0")[k % 3])
        g.doos(x - .42, x + .42, 1.9, 5.1, .92)
    kaasfondue(p, 4.4, 3.5, .92)
    g.lamp(0, 1.6, 2.8, 420), g.lamp(5.7, 3.5, 3.4, 300), g.lamp(0, 1.4, h0 + 2.2, 160)
    ski(p, -8.2, .12, .16, "#e8462f"), ski(p, -7.75, .12, .16, "#3f9a5a"), ski(p, -7.3, .12, .16, "#ffb52e"), kerstboompje(p, -1.85, .7, .16, 1.9, rng), kerstboompje(p, 1.85, .7, .16, 1.9, rng)
    g.doos(-W / 2, W / 2, -D + gw / 2, 0, H + 2.5), g.doos(-W / 2 + .1, W / 2 - .1, 0, 1.55, h0 + .02, h0 - .2, True), g.doos(-W / 2 + .1, W / 2 - .1, 0, 1.45, h0 + h1 + .02, h0 + h1 - .2, True)
    sneeuwrand(p, [(w / 2 + .12, -.1), (w / 2 + .12, -d - .12), (-w / 2 - .12, -d - .12), (-w / 2 - .12, -.1)], rng, .9, .5)
    return g.klaar()


def beker(p, x, y, z, col, s=1.):
    """A mug of chocolate with a cloud of cream."""
    q = Part()
    q.lathe([(0, .005), (.045, .005), (.05, .02), (.05, .105), (.044, .105), (.043, .09)], "gloss", col, 14), q.lathe([(0, .092), (.044, .092)][::-1], "gloss", "#5a3018", 12)
    q.pipe(curve([(.048, 0, .085), (.085, 0, .08), (.085, 0, .04), (.05, 0, .03)], 9), .009, "gloss", col, 6)
    q.lathe([(.034, .092), (.030, .115), (.014, .13), (0, .14)], "sneeuw", "#fffaf0", 10, squash=.9)
    p.put(q, [(x, y, z)], x * 7, s)


def kaasfondue(p, x, y, z):
    p.lathe([(.10, .0), (.10, .10), (.17, .12), (.18, .24), (.165, .24), (.16, .20)], "gloss", "#c8302f", 18, (x, y, z)), p.lathe([(0, .215), (.165, .215)][::-1], "gloss", "#ffd86a", 16, (x, y, z)), p.cyl((x + .17, y, z + .2), (x + .38, y, z + .24), .016, "wood", "#8a5a34", 7)
    for k in range(5):
        t = k * 1.25
        p.cyl((x + .06 * math.cos(t), y + .06 * math.sin(t), z + .20), (x + .24 * math.cos(t), y + .24 * math.sin(t), z + .36), .006, "steel", "#cfd6da", 5), p.box(x + .27 * math.cos(t) - .02, x + .27 * math.cos(t) + .02, y + .27 * math.sin(t) - .02, y + .27 * math.sin(t) + .02, z + .36, z + .40, "gloss", "#c8302f", .008)


def bakker():
    """The bakery: a window full of gingerbread, a hatch where the warm things come out, a pretzel as large as a wheel."""
    w, d, h0, h = 10.2, 9.6, 3.3, 4.6
    g = Huis("Bakker", w + 2, d + 3, 1212)
    p, rng, hout = g.p, g.rng, HOUTEN[2]
    roze = "#f0b8a4"
    etal, luik_ = (-2.9, 3.4, .75, 2.55), (3.2, 2.3, 1.05, 2.35)
    dx = .35

    def front(q, W, H_, r):
        slab(q, W, H_, "stuc", roze, [gat(etal[0] - etal[1] / 2, etal[0] + etal[1] / 2, etal[2], etal[3]), gat(luik_[0] - luik_[1] / 2, luik_[0] + luik_[1] / 2, luik_[2], luik_[3]), gat(dx - .65, dx + .65, 0, 2.35)])
        voordeur(q, dx, 1.3, .05, 2.35, "#8a4a2a", -.22, 0, False, False, CREME)
    g.wand((-w / 2, 0), (w / 2, 0), 0, h0, [front], 0, 1)
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h0, [muurvak("stuc", roze, [(-2.6, 1.2, .9, 2.2), (2.6, 1.2, .9, 2.2)], "#8a4a2a", bak=1.)], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h0, [muurvak("stuc", roze, [(-2.6, 1.2, .9, 2.2)], "#8a4a2a", deur=(2.2, 1.1, 2.15, "#8a4a2a", False, 0))], 0, 1)
    x0, x1, z0, z1 = etal[0] - etal[1] / 2, etal[0] + etal[1] / 2, etal[2], etal[3]
    # the shop window: three shelves of light wood, with a gingerbread house, sugar canes, breads, cakes
    p.box(x0 - .1, x1 + .1, -1.35, -1.28, z0 - .3, z1 + .2, "glowpaint", rgb("#ffdf9e", .35), 0), p.box(x0, x1, -1.3, -.05, z0 - .06, z0, "wood", "#e0b880", 0), p.box(x0 - .02, x1 + .02, -1.3, -.3, z1, z1 + .05, "wood", "#e0b880", 0)
    for e in (x0 - .03, x1 + .0):
        p.box(e, e + .03, -1.3, -.05, z0 - .1, z1 + .1, "wood", "#d0a060", 0)
    p.box(x0, x1, -1.25, -.75, z0 + .82, z0 + .86, "wood", "#d8a868", .01)
    peperkoekhuis(p, x0 + .75, -.62, z0, .52), peperkoekhuis(p, x0 + 2.75, -.70, z0, .42)
    for k in range(6):
        t = x0 + 1.35 + k * .17
        p.pipe(curve([(t, -.35, z0), (t, -.35, z0 + .30), (t + .03, -.35, z0 + .38), (t + .10, -.35, z0 + .36)], 8), .022, "gloss", "#f7f2ea" if k % 2 else "#e8302f", 7)
    for k in range(9):
        t = x0 + .25 + k * .37
        p.lathe([(0, .16), (.10, .13), (.13, .06), (.11, 0)][::-1], "wood", ("#c8803c", "#d8984a", "#b86a2a")[k % 3], 12, (t, -1.0, z0 + .86), 80)
    for k, c in enumerate(("#f4a8c0", "#fff3e0", "#8a4a2a")):
        t = x0 + 1.35 + k * .42
        p.lathe([(.15, 0), (.15, .13), (0, .13)], "gloss", c, 16, (t, -.80, z0)), p.ball((t, -.80, z0 + .16), .035, "gloss", "#d8231f", 7, 5)
    for u in (x0 + .04, (x0 + x1) / 2, x1 - .04):
        p.box(u - .035, u + .035, -.22, -.12, z0, z1, "paint", CREME, .008)
    for zz in (z0 + .035, z1 - .035, z1 - .45):
        p.box(x0, x1, -.22, -.12, zz - .03, zz + .03, "paint", CREME, .008)
    p.box(x0 - .1, x1 + .1, -.05, .16, z0 - .12, z0, "wood", "#8a4a2a", .015)
    # the hatch: a counter, a kettle of chocolate on a stove, trays, an awning in stripes over both
    a, b = luik_[0] - luik_[1] / 2, luik_[0] + luik_[1] / 2
    p.box(a - .15, b + .15, -.36, .48, 1.0, 1.07, "wood", "#c08a54", .02), p.box(a, b, -1.7, -1.62, .9, 2.5, "glowpaint", rgb("#ffcf8a", .3), 0)
    for s in (-.25, .25):
        p.sweep([(luik_[0] + s * 3.6, .02, .55), (luik_[0] + s * 3.6, .42, .98)], rect(-.05, .05, -.05, .05), "wood", "#8a5a34", up=(1, 0, 0))
    p.lathe([(.24, 0), (.27, .12), (.27, .36), (.22, .40), (.20, .34)], "gloss", "#c8863a", 20, (a + .5, .05, 1.07)), p.lathe([(0, .33), (.22, .33)][::-1], "gloss", "#4a2412", 18, (a + .5, .05, 1.07)), p.pipe([(a + .5, .05, 1.38), (a + .72, .16, 1.68)], .016, "wood", "#d8a868", 7)
    for k in range(4):
        beker(p, a + 1.05 + k * .22, .20 + .05 * (k % 2), 1.07, ("#c8302f", "#fff3e0", "#2f7fb8", "#c8302f")[k], 1.35)
    g.plek["Damp0"], g.plek["Loket"] = (a + .5, .05, 1.45), (luik_[0], .55, 1.07)
    luifel_ = [(x0 - .25, x1 + .25), (a - .35, b + .35)]
    for u0, u1 in luifel_:
        n = int((u1 - u0) / .30)
        for k in range(n):
            v0, v1 = u0 + (u1 - u0) * k / n, u0 + (u1 - u0) * (k + 1) / n
            c = "#c8302f" if k % 2 else "#fff6e6"
            P = np.array([[(v, .03 + t * 1.15, 3.02 - t * .42 - .05 * math.sin(t * PI))for t in np.linspace(0, 1, 5)] for v in (v0, v1)])
            p.sheet(P, "fabric", c, None, two=True)
            tt = np.linspace(0, PI, 7)
            o = np.array([(v0 + (v1 - v0) * (1 - math.cos(q)) / 2, -.13 * math.sin(q)) for q in tt])
            upright(p, np.vstack([o, [(v1, .05), (v0, .05)]]) + [0, 2.60], (), 1.19, .012, "fabric", c)
        S = np.array([[(v, .02 + t * 1.12, 3.06 - t * .42 + .16 * math.sin(t * PI) ** .6 * (1 + .2 * math.sin(v * 3))) for t in np.linspace(0, 1, 7)] for v in np.linspace(u0 + .05, u1 - .05, 16)])
        p.sheet(S, "sneeuw", SNEEUW, None)
        pegels(p, (u0, 1.19), (u1, 1.19), 2.58, rng, lang=(.06, .22), r=.022)

    def top(q, W_, h_):
        raam(q, -1.9, -.7, .55, 1.85, -.2, CREME, "roeden", 0, None, None, rng, kans=1.), raam(q, .7, 1.9, .55, 1.85, -.2, CREME, "roeden", 0, None, None, rng, kans=1.)
        hartluik(q, -1.9, -.7, .55, 1.85, ROOD, .055), hartluik(q, .7, 1.9, .55, 1.85, ROOD, .055)
        # the pretzel
        k = Part()
        t = np.linspace(-.25, 2 * PI + .25, 60)
        kl = [(-.10, -.52), (.42, .05), (.62, .42), (.34, .66), (.06, .36), (0, .05), (-.06, .36) , (-.34, .66), (-.62, .42), (-.42, .05), (.10, -.52)]
        k.pipe(curve([(u, .06 * math.sin(i * 1.4), v) for i, (u, v) in enumerate(kl)], 60), .10, "gloss", "#b8682a", 9)
        for i in range(24):
            k.ball((rng.uniform(-.5, .5), .11, rng.uniform(.2, .62)), .018, "paint", "#fffaf0", 5, 4)
        q.put(k, [(0, .22, 2.55)], 0, 1.05)
        return [gat(-1.9, -.7, .55, 1.85), gat(.7, 1.9, .55, 1.85)]
    bergdak(g, w + .1, d + .1, h0, h, hout, "#f4e4c8", top, y=.05, kop=1.35)
    schouw(g, -2.6, -d * .5, h0 + 2.2, h0 + h + .9), schouw(g, 3.0, -d * .72, h0 + 1.6, h0 + h + .3, 1)
    for s, u in (((-w / 2, .02), (dx - .8, .02)), ((dx + .8, .02), (w / 2, .02))):
        keien(p, s, u, .5, rng)
    for s, u in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0)), ((w / 2, -d), (-w / 2, -d))):
        keien(p, s, u, .5, rng)
    bordjehang(p, dx - .95, .1, 2.75, "krakeling", "#8a4a2a")
    g.lamp(etal[0], -.6, 2.35, 200), g.lamp(luik_[0], .6, 2.3, 260), g.lamp(dx, 1.2, 2.5, 160)
    ton(p, 4.75, .55) if False else kerstboompje(p, 1.45, .5, 0, 1.4, rng)
    g.doos(-w / 2, w / 2, -d, 0, h0 + 2.5), g.doos(a - .15, b + .15, 0, .48, 1.07)
    sneeuwrand(p, [(w / 2 + .12, .1), (w / 2 + .12, -d - .12), (-w / 2 - .12, -d - .12), (-w / 2 - .12, .1)], rng)
    return g.klaar()


def peperkoekhuis(p, x, y, z, s=1.):
    """A house of gingerbread with icing."""
    q = Part()
    k = "#a8622e"
    q.box(-.42, .42, -.34, .34, 0, .52, "wood", k, .03)
    for e in (0, PI):
        r = Part()
        upright(r, np.array([(-.42, 0), (.42, 0), (0, .46)]), (), .34, .06, "wood", k), q.put(r, [(0, 0, .52)], e)
    for e in (-1, 1):
        q.sweep([(e * .56, 0, .40), (0, 0, 1.02)], rect(-.44, .44, -.035, .035), "wood", tone(k, .8), up=(e, 0, 1))
        q.sweep([(e * .58, 0, .45), (0, 0, 1.09)], rect(-.46, .46, -.022, .022), "sneeuw", SNEEUW, up=(e, 0, 1))
        for i in range(4):
            for j in range(3):
                u = (i + .5) / 4
                q.ball((e * .54 * (1 - u), -.3 + j * .3, .48 + .60 * u + .02), .045, "gloss", ("#e8302f", "#ffc52e", "#3f9a5a", "#3f8fd0")[(i + j) % 4], 7, 5)
    q.box(-.12, .12, .33, .37, 0, .32, "gloss", "#f4d8b0", .02)
    for e in (-1, 1):
        q.box(e * .28 - .07, e * .28 + .07, .33, .36, .20, .36, "glowpaint", rgb("#ffe08a", .6), .01), lijn(q, [(e * .28 - .08, .19), (e * .28 + .08, .19), (e * .28 + .08, .37), (e * .28 - .08, .37), (e * .28 - .08, .19)], .022, .02, .37, "paint", "#ffffff")
    lijn(q, [(-.40, .53), (0, .96), (.40, .53)], .03, .02, .415, "paint", "#ffffff")
    p.put(q, [(x, y, z)], 0, s)


def schaatshut():
    """The hut at the ice: a round-topped roof, skates in rows, a warm window, a bench to put them on."""
    w, d, h0, h = 8.4, 5.2, 2.8, 1.9
    g = Huis("Schaatshut", w + 1.5, d + 3, 1213)
    p, rng, hout = g.p, g.rng, HOUTEN[0]
    blauw = "#2f6fb0"
    loket = (1.6, 3.4, 1.0, 2.2)

    def front(q, W, H_, r):
        gt = [(loket[0] - loket[1] / 2, loket[0] + loket[1] / 2, loket[2], loket[3]), (-3.2, -2.0, 0, 2.15)]
        slab(q, W, H_, "wood", tone(hout, .7), [gat(*v) for v in gt]), plank(q, -W / 2, W / 2, 0, H_, 0, r, .2, hout, gt, "wood", True)
        voordeur(q, -2.6, 1.15, .05, 2.15, blauw, -.2, 0, False, False, CREME)
    g.wand((-w / 2, 0), (w / 2, 0), 0, h0, [front], 0, 1)
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h0, [muurvak("hout", hout, [(0, 1.6, .9, 2.1)], blauw, staand=True, bak=1.)], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h0, [muurvak("hout", hout, [(-2.2, 1.1, .9, 2.0), (2.2, 1.1, .9, 2.0)], blauw, staand=True)], 0, 1)
    a, b, z0, z1 = loket[0] - loket[1] / 2, loket[0] + loket[1] / 2, loket[2], loket[3]
    p.box(a - .1, b + .1, -.4, .42, z0 - .07, z0, "wood", "#d8a868", .02), p.box(a - .2, b + .2, -2.4, -2.3, .4, 2.6, "wood", "#c89058", 0), p.box(a - .2, b + .2, -2.3, -.34, z1 + .1, z1 + .14, "wood", "#e0b880", 0), p.box(a - .2, a - .16, -2.3, -.34, .4, 2.6, "wood", "#c89058", 0), p.box(b + .16, b + .2, -2.3, -.34, .4, 2.6, "wood", "#c89058", 0), p.box(a - .2, b + .2, -2.3, -.34, .36, .42, "wood", "#a87040", 0)
    for rij in range(3):                                   # skates on the shelves
        zz = z0 + .02 + rij * .42
        p.box(a, b, -2.3, -2.0, zz - .03, zz, "wood", "#e0b880", .008)
        for k in range(9):
            schaats(p, a + .2 + k * .37, -2.12, zz, ("#2f6fb0", "#f4f0e8", "#c8302f", "#3f9a5a", "#f4a8c0")[(k + rij) % 5])
    g.lamp(loket[0], -1.2, 2.05, 320), g.lamp(-2.6, 1.2, 2.4, 160)
    kapdak(p, -w / 2, w / 2, -d, 0, h0, h, "x", "wood", "#6b4630", "wood", tone(hout, .8), 1.0, .6, CREME, None, rng, False, tone(hout, .7)), dakvacht(p, -w / 2, w / 2, -d, 0, h0, h, rng, 1.05, .65, .44, "x")
    # the sign: a skate a metre long that turns up at its nose, on the ridge
    q = Part()
    q.sweep(curve([(-1.15, 0, .12), (.85, 0, .12), (1.15, 0, .22), (1.25, 0, .45)], 14), rect(-.02, .02, -.05, .05), "steel", "#cfd8de", up=(0, 1, 0))
    for x in (-.65, .45):
        q.box(x - .06, x + .06, -.05, .05, .14, .42, "steel", "#aab4ba", .01)
    o = np.array([(-.95, .42), (.62, .42), (.84, .54), (.80, .78), (.30, .96), (.02, 1.10), (0, 1.75), (-.92, 1.80), (-1.0, .9)])
    upright(q, o, (), .16, .32, "gloss", blauw)
    q.box(-.98, .08, -.19, .19, 1.70, 1.92, "fabric", "#fff3e0", .06)
    for k in range(4):
        q.box(.0, .30, -.17, .17, .98 + k * .18 - .025, .98 + k * .18 + .025, "paint", "#ffffff", .01) if k == 0 else q.box(-.02, .06, -.18, .18, .98 + k * .18 - .03, .98 + k * .18 + .03, "paint", "#ffffff", .01)
    p.put(q, [(-.2, -d / 2, h0 + h + .35)], 0, .95)
    bank(p, 1.6, 1.0, 0, 0, "#8a5a34", 2.6), vacht(p, 1.1, .98, .50, .3), vacht(p, 2.2, .98, .50, .3, "#c8a888")
    g.doos(.2, 3.0, .6, 1.35, .48)
    schaats(p, .7, 1.75, 0, "#c8302f", .4), schaats(p, .95, 1.80, 0, "#c8302f", .55)
    for k, c in enumerate(("#c8302f", "#2f7fb8", "#ffc52e", "#3f9a5a")):      # little chairs to push over the ice
        ijsstoel(p, -4.6 - (k % 2) * .8, .6 + (k // 2) * .95, 0, c, .2 * k)
    bordjehang(p, -1.65, .1, 2.2, "schaats", blauw), groenslinger(p, (-w / 2, 1.0, h0 - .55), (0, 1.0, h0 - .55), .2, rng), groenslinger(p, (0, 1.0, h0 - .55), (w / 2, 1.0, h0 - .55), .2, rng)
    g.doos(-w / 2, w / 2, -d, 0, h0 + 1.2), g.doos(a - .1, b + .1, 0, .42, z0)
    sneeuwrand(p, [(w / 2 + .1, 0), (w / 2 + .1, -d - .1), (-w / 2 - .1, -d - .1), (-w / 2 - .1, 0)], rng, .7, .38)
    schouw(g, 2.6, -d * .7, h0 + .4, h0 + h + .8)
    return g.klaar()


def schaats(p, x, y, z, col, yaw=0.):
    q = Part()
    q.box(-.012, .012, -.13, .15, 0, .025, "steel", "#cfd8de", 0), q.box(-.010, .010, -.10, -.07, .02, .06, "steel", "#aab4ba", 0), q.box(-.010, .010, .06, .09, .02, .06, "steel", "#aab4ba", 0)
    o = np.array([(-.12, .055), (.10, .055), (.135, .08), (.12, .12), (.04, .15), (.0, .28), (-.12, .29)])
    r = Part()
    upright(r, o, (), .04, .08, "gloss", col)
    q.put(r, [(0, 0, 0)], PI / 2), q.box(-.045, .045, -.125, .0, .27, .31, "fabric", "#fff6ea", .015)
    p.put(q, [(x, y, z)], yaw)


def ijsstoel(p, x, y, z, col, yaw=0.):
    """A chair on runners, to learn skating behind."""
    q = Part()
    for s in (-.24, .24):
        q.pipe(curve([(s, -.34, .03), (s, .30, .03), (s, .42, .10)], 8), .022, "steel", "#aab4ba", 6)
        for yy in (-.22, .20):
            q.cyl((s, yy, .03), (s, yy, .44), .022, "gloss", col, 7)
        q.cyl((s, -.22, .44), (s, -.27, .95), .022, "gloss", col, 7)
    q.box(-.28, .28, -.26, .26, .42, .46, "gloss", col, .015), q.pipe([(-.30, -.27, .95), (.30, -.27, .95)], .026, "gloss", tone(col, .8), 8), q.box(-.24, .24, -.26, -.23, .62, .78, "gloss", col, .01), hartje(q, 0, .71, -.21, .055, CREME)
    p.put(q, [(x, y, z)], yaw)


def chocomok():
    """The stall for hot chocolate: a mug as tall as a house, a hatch in its side, cream and a wafer on top; it steams."""
    g = Huis("Chocomok", 5.2, 5., 1214)
    p, rng = g.p, g.rng
    R, H, y0 = 2.1, 3.5, -2.1
    n = 48
    hatch = .62                                             # half the angle of the hatch, looking at +y
    prof = [(R * .92, 0), (R * .98, .12), (R, .3), (R, H - .12), (R * 1.03, H - .05), (R * 1.03, H), (R * .93, H), (R * .92, H - .3)]
    f = lambda t: (R * math.sin(t), y0 + R * math.cos(t))
    # the wall in three belts: under, beside and above the hatch
    for z_0, z_1, a0, a1 in ((0, 1.08, 0, 2 * PI), (2.45, H, 0, 2 * PI), (1.08, 2.45, hatch, 2 * PI - hatch)):
        t = np.linspace(a0, a1, n + 1)
        P = np.array([[(*f(v), z) for z in (z_0, z_1)] for v in t])
        p.sheet(P, "gloss", "#c8302f", None, two=True)
    for z in (.02, H - .1):
        p.pipe([(*(np.array(f(v)) - [0, 0]), z) for v in np.linspace(0, 2 * PI, 49)[:-1]], .09, "gloss", "#fff3e0", 9, loop=True)
    for k in range(9):                                     # hearts and flakes round the mug
        t = hatch + .45 + k * (2 * PI - 2 * hatch - .9) / 8
        q = Part()
        hartje(q, 0, 1.8 + .28 * (k % 2), .015, .34, "#fff3e0", "gloss")
        p.put(q, [(*f(t), 0)], -t)
    q = Part()                                              # the ear
    q.sweep(curve([(0, 0, 2.7), (1.0, 0, 2.75), (1.45, 0, 2.0), (1.25, 0, 1.1), (0, 0, .75)], 26), rrect(-.20, .20, -.16, .16, .1), "gloss", "#c8302f", up=(0, 1, 0))
    p.put(q, [(R * .97, y0, 0)])
    p.lathe([(R * .95, H - .22), (0, H - .22)], "gloss", "#4a2412", 40, (0, y0, 0))
    for k in range(7):                                     # cream
        t = 2 * PI * k / 7
        p.lathe([(.4, -.1), (.62, .05), (.58, .28), (.34, .52), (0, .62)], "sneeuw", "#fffaf0", 16, (.95 * math.cos(t), y0 + .95 * math.sin(t), H - .15), 80)
    p.lathe([(.7, 0), (.80, .25), (.62, .62), (.34, .95), (.10, 1.22), (0, 1.35)], "sneeuw", "#fffaf0", 22, (0, y0, H + .05), 80)
    p.sweep([(.75, y0 - .2, H - .1), (1.25, y0 - .35, H + 2.0)], rect(-.16, .16, -.16, .16), "wood", "#d8a060", up=(0, 1, 0))
    for k in range(16):
        t, r = rng.uniform(0, 6.28), rng.uniform(.3, 1.2)
        p.ball((r * math.cos(t), y0 + r * math.sin(t), H + .75 - r * .42), .05, "gloss", ("#ff8ac0", "#ffe08a", "#8fd0ff")[k % 3], 7, 5)
    # inside: light wood, a counter with mugs, a kettle
    t = np.linspace(hatch, 2 * PI - hatch, 30)
    P = np.array([[((R - .14) * math.sin(v), y0 + (R - .14) * math.cos(v), z) for z in (.9, 2.6)] for v in t])
    p.sheet(P, "wood", "#e8c48c", None, flip=True, two=True)
    p.lathe([(0, 2.6), (R - .1, 2.6)], "wood", "#d8a868", 30, (0, y0, 0)) if False else p.box(-1.5, 1.5, y0 - 1.3, y0 + 1.3, 2.58, 2.62, "wood", "#d8a868", 0)
    b = R * math.sin(hatch)
    p.box(-b - .15, b + .15, -.55, .30, 1.0, 1.08, "wood", "#c08a54", .02)
    for k in range(5):
        beker(p, -.85 + k * .36, .05 + .08 * (k % 2), 1.08, ("#2f7fb8", "#fff3e0", "#3f9a5a", "#ffc52e", "#c8302f")[k], 1.35)
    p.lathe([(.28, 0), (.32, .15), (.30, .42), (.26, .46), (.24, .4)], "gloss", "#c8863a", 20, (.72, -.75, 1.08)) if False else p.lathe([(.20, 0), (.23, .10), (.22, .30), (.18, .32)], "gloss", "#c8863a", 18, (1.0, -.12, 1.08))
    n = 9
    for k in range(n):
        a0, a1 = -hatch - .10 + (2 * hatch + .20) * k / n, -hatch - .10 + (2 * hatch + .20) * (k + 1) / n
        c = "#fff6e6" if k % 2 else "#8a4a2a"
        P = np.array([[((R + .02 + u * .85) * math.sin(v), y0 + (R + .02 + u * .85) * math.cos(v), 2.85 - .45 * u) for u in (0, .5, 1)] for v in (a0, a1)])
        p.sheet(P, "fabric", c, None, two=True)
    P = np.array([[((R + .02 + u * .8) * math.sin(v), y0 + (R + .02 + u * .8) * math.cos(v), 2.90 - .42 * u + .13 * math.sin(u * PI) ** .6) for u in np.linspace(0, 1, 6)] for v in np.linspace(-hatch - .08, hatch + .08, 14)])
    p.sheet(P, "sneeuw", SNEEUW, None, flip=False, two=True)
    g.lamp(0, -.7, 2.3, 300), g.lamp(0, .9, 2.4, 160)
    g.plek["Damp0"], g.plek["Loket"] = (0, y0, H + 1.4), (0, .45, 1.08)
    for k in range(12):
        t = 2 * PI * (k + .5) / 12
        x, y = (R - .15) * math.cos(t), (R - .15) * math.sin(t)
        if k % 3 == 0:
            r = R * .72
    g.doos(-R * .72, R * .72, y0 - R * .72, y0 + R * .72, H), g.doos(-R, R, y0 - R * .4, y0 + R * .4, H), g.doos(-R * .42, R * .42, y0 - R, y0 + R, H), g.doos(-b, b, -.3, .30, 1.08), g.doos(R, R + 1.5, y0 - .25, y0 + .25, 2.9, .5)
    tt = np.linspace(.95, 2 * PI - .95, 24)
    sneeuwrand(p, [((R + .05) * math.sin(v), y0 + (R + .05) * math.cos(v)) for v in tt], rng, .6, .34)
    return g.klaar()


# ------------------------------------------------------------------ up and down the mountain
def tandwiel(p, x, y, z, r, yaw=0., col="#c8302f"):
    """The big wheel of the cable, flat, with spokes."""
    for a, b in ((r, .11), (r - .18, .07)):
        p.pipe([(x + a * math.cos(t), y + a * math.sin(t), z) for t in np.linspace(0, 2 * PI, 49)[:-1]], b, "gloss", col, 9, loop=True)
    for k in range(8):
        t = 2 * PI * k / 8
        p.sweep([(x + .2 * math.cos(t), y + .2 * math.sin(t), z), (x + r * math.cos(t), y + r * math.sin(t), z)], rect(-.08, .08, -.06, .06), "gloss", tone(col, .9), up=(0, 0, 1))
    p.cyl((x, y, z - .35), (x, y, z + .35), .32, "steel", "#7a848c", 20)


def liftstation(top):
    """A station of the cable car. The cables leave at y = -(depth) side? No: they leave towards +y, over his head when he comes in from the back."""
    naam = "Kabeltop" if top else "Kabeldal"
    w, d, H = 13.6, 13.0, 8.2
    g = Huis(naam, w + 2, d + 3, 1220 + top)
    p, rng = g.p, g.rng
    hout, rood = HOUTEN[0], ROOD
    zf = 3.2 if not top else 1.6                            # the platform; steps go up to it from the back
    # platform of stone, with a slot in the middle for each cabin
    p.box(-w / 2, w / 2, -d, -4.2, -1.5, zf - .08, "blok", "#a8a094", 0), g.doos(-w / 2, w / 2, -d, -4.2, zf, 0, True)
    for x0, x1 in ((-w / 2, -5.0), (-1.4, 1.4), (5.0, w / 2)):
        p.box(x0, x1, -4.2, 0, -1.5, zf - .08, "blok", "#a8a094", 0), g.doos(x0, x1, -4.2, 0, zf, 0, True)
        planken(p, x0, x1, -4.2, 0, zf, rng, "x", .24, "#b08458")
    planken(p, -w / 2, w / 2, -d, -4.2, zf, rng, "x", .24, "#b08458")
    for x0, x1 in ((-5.0, -1.4), (1.4, 5.0)):              # yellow edges, that he sees where it stops
        for a, b, c, e in ((x0 - .16, x0, -4.2, 0), (x1, x1 + .16, -4.2, 0), (x0 - .16, x1 + .16, -4.36, -4.2)):
            p.box(a, b, c, e, zf - .01, zf + .025, "gloss", "#ffc52e", .006)
    # steps at the back, broad
    n = int(round(zf / .2))
    for k in range(n):
        p.box(-2.6, 2.6, -d - .36 * (n - k), -d + .02, zf * k / n - (1.0 if k == 0 else 0), zf * (k + 1) / n, "stone", tone(STEEN_G, .96 + .05 * (k % 2)), .015)
        g.doos(-2.6, 2.6, -d - .36 * (n - k), -d, zf * (k + 1) / n, 0, True)
    for s in (-1, 1):
        leuning(p, [(s * 2.7, -d - .36 * n), (s * 2.7, -d)], 0, .01) if False else p.pipe([(s * 2.7, -d - .36 * n, .95), (s * 2.7, -d, zf + .95)], .045, "gloss", rood, 8)
        for k in range(0, n + 1, 3):
            u = k / n
            p.cyl((s * 2.7, -d - .36 * n * (1 - u), zf * u - .2), (s * 2.7, -d - .36 * n * (1 - u), zf * u + .95), .035, "gloss", rood, 7)
        for k in range(0, n, 2):                            # the rail holds him: a wall that climbs along with the steps
            g.doos(s * 2.7 - .06, s * 2.7 + .06, -d - .36 * (n - k), -d - .36 * max(0, n - k - 2), zf * min(n, k + 2) / n + .95)
        a, b = sorted((s * 2.7, s * (w / 2 - .3)))          # and beside the steps a rail along the edge of the platform
        for zz, dz in ((.98, .08), (.5, .05)):
            p.box(a, b, -d + .06, -d + .14, zf + zz, zf + zz + dz, "gloss", rood, .02)
        for u in np.linspace(a + .06, b - .06, 5):
            p.cyl((u, -d + .10, zf), (u, -d + .10, zf + 1.0), .03, "gloss", rood, 7)
        g.doos(a, b, -d, -d + .2, zf + 1.05)
    # frame: glued beams in arches over it all, a roof of planks with snow
    zd = zf + 5.6
    for y in (-d + .5, -d / 2, -.8):
        for s in (-1, 1):
            p.sweep(curve([(s * (w / 2 - .25), y, zf - .1), (s * (w / 2 - .22), y, zf + 3.0), (s * (w / 2 - 1.3), y, zf + 4.7), (0, y, zd + .35)], 22), rect(-.16, .16, -.24, .24), "wood", hout, up=(0, 1, 0))
            g.doos(*sorted((s * (w / 2 - .05), s * (w / 2 - .5))), y - .2, y + .2, zf + 4)
    P = lambda u: np.array([u * (w / 2 + 1.0), zd + .75 - 1.55 * abs(u) ** 1.7])
    us = np.linspace(-1, 1, 41)
    for a, b in zip(us[:-1], us[1:]):
        A, B = P(a), P(b)
        p.sweep([((A[0] + B[0]) / 2, -d - .8, (A[1] + B[1]) / 2), ((A[0] + B[0]) / 2, 1.6, (A[1] + B[1]) / 2)], rect(-np.linalg.norm(B - A) / 2, np.linalg.norm(B - A) / 2, -.05, .05), "wood", tone(hout, rng.uniform(.7, .85)), up=tuple(unit(np.array([-(B - A)[1], 0, (B - A)[0]]))))
    S = np.zeros((44, 26, 3))
    for i, u in enumerate(np.linspace(-1.03, 1.03, 44)):
        for j, v in enumerate(np.linspace(0, 1, 26)):
            q = P(np.clip(u, -1, 1))
            r = min(1., (1.03 - abs(u)) / .07, min(v, 1 - v) / .05)
            S[i, j] = (u * (w / 2 + 1.0), -d - .9 + v * (d + 2.6), q[1] + .06 + .46 * math.sqrt(max(0, 1 - (1 - r) ** 2)) * (1 + .16 * math.sin(u * 6 + v * 5)) - (.12 if r == 0 else 0))
    p.sheet(S, "sneeuw", SNEEUW, None)
    for s in (-1, 1):
        pegels(p, (s * (w / 2 + 1.02), -d - .6), (s * (w / 2 + 1.02), 1.4), P(1)[1] + .02, rng)
    # the front edge in red with a cabin as a picture; the wheel and the ropes under the roof
    for y in (1.62, -d - .84):
        p.sweep([(P(u)[0], y, P(u)[1]) for u in np.linspace(-1, 1, 25)], rect(-.05, .05, -.16, .16), "gloss", rood, up=(0, 1, 0))
    tandwiel(p, 0, -4.6, zf + 4.05, 3.2)
    p.cyl((0, -4.6, zf + 4.2), (0, -4.6, zd + .3), .16, "steel", "#7a848c", 12), p.box(-.45, .45, -5.1, -4.1, zd - .25, zd + .15, "steel", "#5a646c", .04)
    for s in (-1, 1):
        for zz in (4.05, 4.25):
            p.cyl((s * 3.2, -4.6, zf + zz), (s * 3.2, 1.7, zf + zz), .035, "steel", "#6a747c", 7)
        for k in range(3):                                 # rubber wheels that carry the rope out
            p.cyl((s * 3.2 - .09, 1.2 - k * .55, zf + 3.90), (s * 3.2 + .09, 1.2 - k * .55, zf + 3.90), .16, "rubber", "#2a2f33", 14)
        p.box(s * 3.2 - .16, s * 3.2 + .16, -.2, 1.5, zf + 3.60, zf + 3.76, "steel", "#8a949c", .02), p.box(s * 3.2 - .10, s * 3.2 + .10, -.9, -.7, zf + 3.6, zf + 5.2, "steel", "#8a949c", .02)
    # side walls: glass above, boards below; a rail where one could fall
    for s in (-1, 1):
        q = Part()
        plank(q, -d / 2, d / 2 - 4.2, 0, 1.0, 0, rng, .2, tone(hout, 1.05)), q.box(-d / 2, d / 2 - 4.2, -.05, .07, 1.0, 1.08, "wood", tone(hout, .8), .012), q.box(-d / 2, d / 2 - 4.2, -.05, .07, 2.88, 2.98, "wood", tone(hout, .8), .012)
        for u in np.linspace(-d / 2, d / 2 - 4.2, 6):
            q.box(u - .05, u + .05, -.05, .07, 0, 2.95, "wood", tone(hout, .8), .012)
        p.put(q, [(s * (w / 2 - .12), -d / 2 if s < 0 else -d / 2 - 0, zf)] if s > 0 else [(-(w / 2 - .12), -d / 2, zf)], -s * PI / 2) if s > 0 else p.put(q, [(-(w / 2 - .12), -d / 2 - 4.2, zf)], PI / 2)
        g.doos(*sorted((s * (w / 2 - .25), s * w / 2)), -d, 0, zf + 2.95)
        for x0, x1 in ((s * 5.1, s * (w / 2 - .3)), (-1.3, 1.3)):
            if s > 0 or x0 != -1.3:
                a, b = sorted((x0, x1))
                p.box(a, b, -.14, -.06, zf + .98, zf + 1.06, "gloss", rood, .02), p.box(a, b, -.12, -.08, zf + .5, zf + .55, "gloss", rood, .01), g.doos(a, b, -.2, 0, zf + 1.05)
                for u in np.linspace(a + .06, b - .06, 3):
                    p.cyl((u, -.10, zf), (u, -.10, zf + 1.0), .03, "gloss", rood, 7)
    # the booth of the driver with a round clock and a lever; a bench, skis, a map of the mountain in relief
    p.box(-1.1, 1.1, -7.7, -6.3, zf, zf + 1.05, "wood", tone(hout, 1.1), .02), p.box(-1.05, 1.05, -7.65, -6.35, zf + 1.05, zf + 2.35, "darkglass", rgb("#cfe6ee"), 0), p.box(-1.25, 1.25, -7.85, -6.15, zf + 2.35, zf + 2.5, "gloss", rood, .03), g.doos(-1.1, 1.1, -7.7, -6.3, zf + 2.5)
    for sx in (-1.06, 1.06):
        for sy in (-7.66, -6.34):
            p.box(sx - .05, sx + .05, sy - .05, sy + .05, zf + 1.05, zf + 2.35, "wood", tone(hout, .8), .01)
    q = Part()
    klokplaat(q, 0, 0, .42, .0), p.put(q, [(0, -6.12, zf + 2.95)], 0), p.put(q, [(0, -7.88, zf + 2.95)], PI), p.box(-.06, .06, -7.86, -6.14, zf + 2.48, zf + 3.0, "gloss", rood, .01)
    g.plek["Bak0"], g.plek["Bak1"], g.plek["Hefboom"], g.plek["Touw"] = (-3.2, -2.1, zf), (3.2, -2.1, zf), (0, -6.0, zf), (3.2, 1.7, zf + 4.05)
    q = Part()                                              # the map: a panel with the mountain, its red line and little lights
    q.box(-1.3, 1.3, 0, .06, 0, 1.6, "paint", "#bfe0f0", .02)
    for o, c in (([(-1.2, .1), (1.2, .1), (.75, .62), (.35, .95), (.05, 1.35), (-.35, 1.0), (-.8, .55)], "#8fa8b8"), ([(-.22, 1.10), (.05, 1.35), (.25, 1.07), (.12, .98), (.02, 1.06), (-.1, .98)], "#ffffff"), ([(-1.2, .1), (1.2, .1), (1.2, .28), (.3, .22), (-.5, .34), (-1.2, .26)], "#f7fbff")):
        o = np.array(o)
        upright(q, o if np.cross(o[1] - o[0], o[2] - o[1]) > 0 else o[::-1], (), .075, .015, "paint", c)
    lijn(q, [(.72, .22), (.10, 1.22)], .03, .012, .10, "gloss", rood), lijn(q, [(.08, 1.2), (.5, .95), (.2, .72), (-.35, .62), (.0, .42), (-.4, .24)], .045, .012, .095, "gloss", "#2f7fd0")
    q.ball((.72, .22, .10) if False else (.72, .11, .22), .04, "lamp", rgb("#ffe08a"), 7, 5), q.ball((.10, .11, 1.22), .04, "lamp", rgb("#ffe08a"), 7, 5)
    q.box(-1.36, 1.36, -.02, .05, -.06, 0, "wood", hout, .01), q.box(-1.36, 1.36, -.02, .05, 1.6, 1.68, "wood", hout, .01)
    p.put(q, [(w / 2 - .34, -8.6, zf + .9)], PI / 2 + 0)
    bank(p, -w / 2 + .75, -9.2, zf, -PI / 2, rood, 2.0), g.doos(-w / 2 + .35, -w / 2 + 1.15, -10.2, -8.2, zf + .48)
    for k, c in enumerate(("#2f7fd0", "#ffb52e", "#3f9a5a")):
        r = Part()
        ski(r, 0, 0, 0, c), p.put(r, [(w / 2 - .36, -11.0 - k * .45, zf)], PI / 2)
    for x in (-3.2, 3.2):
        g.lamp(x, -2.0, zf + 3.2, 420), p.lathe([(.05, .25), (.20, .05), (.22, 0)][::-1], "steel", IRON, 12, (x, -6.0, zf + 3.5)), p.ball((x, -6.0, zf + 3.5), .10, "lamp", rgb("#ffe2a8"), 8, 6), p.cyl((x, -6.0, zf + 3.7), (x, -6.0, zd - .1), .012, "steel", IRON, 5)
    g.lamp(0, -d - 1.2, zf + 2.6, 260), g.lamp(0, -9.5, zf + 3.2, 260)
    looplicht(p, [(P(u)[0], 1.70, P(u)[1] - .02) for u in np.linspace(-.96, .96, 30)], .05, ("#ffd97a",), 6), looplicht(p, [(P(u)[0], -d - .92, P(u)[1] - .02) for u in np.linspace(-.96, .96, 30)], .05, ("#ffd97a",), 6)
    if not top:
        sneeuwrand(p, [(w / 2 + .1, 0), (w / 2 + .1, -d), (2.9, -d - .02)], rng, 1.1, .6), sneeuwrand(p, [(-2.9, -d - .02), (-w / 2 - .1, -d), (-w / 2 - .1, 0)], rng, 1.1, .6)
    else:
        sneeuwrand(p, [(w / 2 + .1, 0), (w / 2 + .1, -d), (2.9, -d - .02)], rng, 1.4, .9), sneeuwrand(p, [(-2.9, -d - .02), (-w / 2 - .1, -d), (-w / 2 - .1, 0)], rng, 1.4, .9)
    return g.klaar()


def kabeldal():
    return liftstation(0)


def kabeltop():
    return liftstation(1)


def cabine():
    """The cabin: hangs from the rope in the origin, its floor 4.3 below. Large windows, a door that slides on both sides, benches, skis on the back."""
    p = Part()
    rood, b, l = ROOD, 1.35, 1.55
    zf, zt = -4.25, -1.95
    for s in (-1, 1):                                      # the trolley: four wheels on the rope
        for yy in (-.7, -.25, .25, .7):
            p.cyl((s * .05, yy, .13), (s * .11, yy, .13), .14, "steel", "#6a747c", 14)
        p.box(*sorted((s * .11, s * .14)), -.85, .85, .02, .24, "gloss", rood, .02)
    p.sweep(curve([(0, 0, .05), (.34, 0, -.35), (.34, 0, -1.2), (0, 0, zt + .10)], 16), rect(-.09, .09, -.07, .07), "steel", "#8a949c", up=(0, 1, 0))
    hoek = rrect(-b, b, -l, l, .42, 7)
    p.plate(hoek, (), zf + .06, .14, "wood", "#a8703c"), p.plate(rrect(-b - .02, b + .02, -l - .02, l + .02, .44, 7), (), zf - .06, .10, "steel", "#5a646c")
    ring = lambda k, z: [(x * k, y * k, z) for x, y in hoek]
    for z, r, c in ((zf + .02, .07, CREME), (zf + .95, .05, CREME), (zt - .05, .07, CREME)):
        p.pipe(ring(1.0, z), r, "gloss", c, 7, loop=True)
    P = np.array([[(x * k, y * k, z) for k, z in ((.985, zf), (1.03, zf + .35), (1.03, zf + .7), (1.0, zf + .95))] for x, y in np.vstack([hoek, hoek[:1]])])
    p.sheet(P, "gloss", rood, None, two=True)
    for x, y in ((-b, -l * .45), (-b, l * .45), (b, -l * .45), (b, l * .45), (-b * .40, -l), (b * .40, -l), (-b * .40, l), (b * .40, l)):
        p.cyl((x, y, zf + .9), (x, y, zt - .05), .032, "gloss", CREME, 7)
    dak = np.array([[(x * k, y * k, z) for k, z in ((1.0, zt - .05), (1.05, zt + .03), (.95, zt + .16), (.6, zt + .27), (.01, zt + .30))] for x, y in np.vstack([hoek, hoek[:1]])])
    p.sheet(dak, "gloss", rood, None, two=True)
    S = np.array([[(x * k, y * k, z) for k, z in ((1.0, zt + .12), (.96, zt + .28), (.75, zt + .40), (.3, zt + .46), (.01, zt + .47))] for x, y in np.vstack([hoek, hoek[:1]])])
    p.sheet(S, "sneeuw", SNEEUW, None)
    for s in (-1, 1):                                      # benches with red cushions, a heart on both sides, a lamp
        p.box(-b + .25, b - .25, *sorted((s * (l - .14), s * (l - .55))), zf + .42, zf + .50, "wood", "#c08a54", .02), p.box(-b + .30, b - .30, *sorted((s * (l - .18), s * (l - .52))), zf + .50, zf + .56, "fabric", "#2f6fb0", .03)
        q = Part()
        hartje(q, 0, zf + .50, .02, .26, "#fff3e0", "gloss"), p.put(q, [(0, s * l * 1.03, 0)], 0 if s > 0 else PI)
        for e in (-1, 1):                                  # a rack with skis at the ends
            p.pipe([(s * (b + .07), e * .5, zf + .25), (s * (b + .22), e * .5, zf + .25)], .015, "steel", "#8a949c", 5)
    p.ball((0, 0, zt - .10), .10, "lamp", rgb("#ffe2a8"), 9, 6), p.pipe([(-.5, 0, zt - .22), (.5, 0, zt - .22)], .02, "gloss", GOLD, 7)
    for x in (-.35, .35):
        p.pipe([(x + .06 * math.sin(t), 0, zt - .33 + .07 * math.cos(t)) for t in np.linspace(0, 2 * PI, 11)[:-1]], .012, "gloss", CREME, 5, loop=True)
    return {"Kabelbak": p}


def kabelmast():
    """A mast of steel laths, 12 m; its cross arm holds two ropes at x -3.2 and 3.2, at height 0 (the origin). The game puts as much under it as needed."""
    p = Part()
    c = "#c9d0d4"
    p.box(-3.9, 3.9, -.22, .22, -1.05, -.65, "gloss", ROOD, .04)
    for s in (-1, 1):
        p.sweep([(s * 3.2, 0, -.85), (s * 3.2, 0, -.30)], rect(-.10, .10, -.14, .14), "steel", c, up=(0, 1, 0))
        p.sweep(curve([(s * 3.2, -1.5, -.42), (s * 3.2, 0, -.22), (s * 3.2, 1.5, -.42)], 10), rect(-.16, .16, -.05, .05), "steel", c, up=(1, 0, 0) if False else (0, 0, 1))
        for k in range(7):
            y = -1.38 + k * .46
            p.cyl((s * 3.2 - .07, y, -.17 - .10 * (y / 1.5) ** 2), (s * 3.2 + .07, y, -.17 - .10 * (y / 1.5) ** 2), .13, "rubber", "#2a2f33", 12)
        p.box(s * 3.2 - .5, s * 3.2 + .5, -.18, .18, -.68, -.52, "sneeuw", SNEEUW, .05)
        p.sweep([(s * .55, 0, -2.6), (s * 2.6, 0, -1.0)], rect(-.08, .08, -.08, .08), "gloss", ROOD, up=(0, 1, 0))
    H = 12.
    f = lambda z: .42 + 1.0 * (-z - .7) / (H - .7)
    zs = np.linspace(-.7, -H, 7)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.sweep([(sx * f(-.7), sy * f(-.7), -.7), (sx * f(-H), sy * f(-H), -H)], rect(-.085, .085, -.085, .085), "steel", c, up=(0, 1, 0))
    for z0, z1 in zip(zs[:-1], zs[1:]):
        for s in (-1, 1):
            for a in (-1, 1):
                p.cyl((a * f(z0), s * f(z0), z0), (-a * f(z1), s * f(z1), z1), .035, "steel", c, 6), p.cyl((s * f(z0), a * f(z0), z0), (s * f(z1), -a * f(z1), z1), .035, "steel", c, 6)
            p.cyl((-f(z1), s * f(z1), z1), (f(z1), s * f(z1), z1), .035, "steel", c, 6), p.cyl((s * f(z1), -f(z1), z1), (s * f(z1), f(z1), z1), .035, "steel", c, 6)
    p.box(-.8, .8, -.8, .8, -.70, -.64, "steel", "#8a949c", .01), p.ball((0, 0, -.45), .12, "lamp", rgb("#ff5a4a"), 8, 6), p.cyl((0, 0, -.65), (0, 0, -.5), .05, "steel", IRON, 8)
    q = Part()                                              # what goes under it: four metres of the same width as the foot
    r = f(-H)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q.box(sx * r - .085, sx * r + .085, sy * r - .085, sy * r + .085, -4, 0, "steel", c, .01)
    for s in (-1, 1):
        for z0, z1 in ((0, -2), (-2, -4)):
            for a in (-1, 1):
                q.cyl((a * r, s * r, z0), (-a * r, s * r, z1), .035, "steel", c, 6), q.cyl((s * r, a * r, z0), (s * r, -a * r, z1), .035, "steel", c, 6)
            q.cyl((-r, s * r, z1), (r, s * r, z1), .035, "steel", c, 6), q.cyl((s * r, -r, z1), (s * r, r, z1), .035, "steel", c, 6)
    v = Part()
    v.box(-r - .6, r + .6, -r - .6, r + .6, -3, .35, "blok", "#9a948a", .05), v.box(-r - .55, r + .55, -r - .55, r + .55, .33, .50, "sneeuw", SNEEUW, .08)
    return {"Kabelmast": p, "Kabelpoot": q, "Kabelvoet": v}


def bergslee():
    """The sledge for two: horns like a deer's, a cushion, a brake, a bell and a lantern. Looks along +y; its runners stand on z 0."""
    p = Part()
    c, h = ROOD, "#d8a868"
    for s in (-1, 1):
        l = curve([(s * .42, -1.05, .05), (s * .42, .75, .05), (s * .42, 1.10, .14), (s * .40, 1.32, .42), (s * .34, 1.28, .72), (s * .26, 1.08, .80)], 30)
        p.sweep(l, rrect(-.035, .035, -.03, .03, .012, 3), "wood", h, up=(1, 0, 0)), p.sweep([(x, y, z - .035) for x, y, z in l[:20]], rect(-.03, .03, -.008, .008), "steel", "#cfd8de", up=(1, 0, 0))
        for y in (-.85, -.25, .40):
            p.sweep(curve([(s * .42, y, .06), (s * .36, y, .20), (s * .30, y, .34)], 6), rect(-.03, .03, -.03, .03), "wood", h, up=(0, 1, 0))
        p.sweep(curve([(s * .40, -1.05, .38), (s * .44, -.3, .44), (s * .42, .55, .44), (s * .30, 1.05, .70)], 16), rrect(-.028, .028, -.028, .028, .012, 3), "gloss", c, up=(0, 0, 1))
        for y in (-.8, -.1, .5):
            p.cyl((s * .36, y, .34), (s * .43, y, .43), .018, "gloss", c, 6)
    for y in (-.85, -.25, .40):
        p.box(-.38, .38, y - .04, y + .04, .31, .37, "wood", h, .012)
    for k in range(6):
        x = -.33 + k * .132
        p.box(x - .058, x + .058, -1.0, .78, .37, .40, "wood", tone(h, 1.05 if k % 2 else .95), .008)
    for y0, y1, k in ((-.92, -.30, "#2f6fb0"), (-.22, .42, "#c8302f")):
        p.box(-.34, .34, y0, y1, .40, .49, "fabric", k, .045)
        for x in (-.17, .17):
            p.ball((x, (y0 + y1) / 2, .492), .02, "gloss", GOLD, 6, 4)
    p.sweep(curve([(-.34, -.98, .42), (-.34, -1.08, .85), (0, -1.12, .98), (.34, -1.08, .85), (.34, -.98, .42)], 20), rrect(-.025, .025, -.025, .025, .01, 3), "gloss", c, up=(0, 1, 0))
    for x in (-.17, 0, .17):
        p.pipe([(x, -1.0, .42), (x, -1.10, .92 if x else .97)], .014, "wood", h, 6)
    p.pipe(curve([(-.30, 1.02, .78), (0, 1.16, .84), (.30, 1.02, .78)], 9), .03, "gloss", c, 8)
    p.lathe([(.07, 0), (.10, .02), (.09, .16), (.05, .20), (0, .22)], "glow", rgb("#ffe08a", .85), 10, (0, 1.16, .86)), p.lathe([(.11, .17), (.05, .24), (0, .26)], "steel", IRON, 10, (0, 1.16, .86))
    p.lathe([(.05, .06), (.055, .02), (.075, 0), (.06, 0), (0, .05)][::-1], "gloss", GOLD, 12, (.24, 1.0, .72))
    q = Part()
    for s in (-1, 1):
        r = Part()
        hartje(r, 0, 0, 0, .10, CREME, "gloss", .015), p.put(r, [(s * .452, -.1, .44)], -s * PI / 2) if False else None
    return {"Bergslee": p}


GEBOUWEN = (kerk, herberg, bakker, schaatshut, chocomok, kabeldal, kabeltop)
DINGEN = (kerkklok, cabine, kabelmast, bergslee)
