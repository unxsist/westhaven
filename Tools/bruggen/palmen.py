"""De Palmenbrug: a gate of palms and bamboo with a great parrot on it that answers his horn, and a drawbridge for a tall ship.
The gate is made in gate axes (x to the right across the road, y towards who comes, z up from the deck) and turned; parrot and ship look along +x."""
from basis import *
from fjord import dwars, HOUT, HOUT2, WIT
from eilandjes import STIJL, m_bamboe, m_golf, RAND, SMAL

BAMBOE, BAMBOE2, STRO, GROEN = "#d9b45c", "#b98f3c", "#c9a65a", "#3f9a4a"
KLAP = 7.5                    # one leaf, from its hinge to the middle of the gap


def blad(p, at, richting, lang, val, rng, kleur=GROEN):
    """One frond of a palm: a bent rib with a comb of leaflets. richting: radians from above; val: how far the tip hangs."""
    c, s = math.cos(richting), math.sin(richting)
    n = 22
    t = np.linspace(0, 1, n + 1)
    r = lang * (t - .10 * t ** 3)
    z = lang * (.42 * t - (.42 + val) * t ** 2.1)
    rib = np.stack([at[0] + c * r, at[1] + s * r, at[2] + z], 1)
    p.pipe(rib, .05, "verf", rgb("#a9b04a"), 6)
    zij = np.array([-s, c, 0])
    for i in range(2, n):
        L = lang * .30 * math.sin(PI * min(1., .16 + .86 * t[i])) ** .8 * rng.uniform(.88, 1.08)
        d = unit(rib[i] - rib[i - 1])
        w = lang * .021
        for k in (-1, 1):
            uit = unit(zij * k * .85 + d * .62 + np.array([0, 0, -.22 - .30 * t[i]]))
            pts = np.array([rib[i], rib[i] + uit * L * .55 + [0, 0, -.03 * L], rib[i] + uit * L + [0, 0, -.24 * L]])
            br = np.array([w * .5, w, .01])
            S = np.stack([pts - d * br[:, None], pts + d * br[:, None]], 1)
            col = tone(kleur, float(rng.uniform(.78, 1.22)))
            p.sheet(S, "verf", rgb(col) if isinstance(col, str) else col, None, True, two=True)


def palm(p, pad, dik, kruin, lang, seed, noten=5):
    """A palm along a path of points: rings round the trunk, a crown, coconuts."""
    rng = np.random.default_rng(seed)
    pad = np.asarray(pad, float)
    k = Klei(.12)
    k.buis(pad, np.linspace(dik * 1.35, dik * .72, len(pad)), "#a88a62")
    u = np.linspace(0, 1, len(pad))
    for i in range(30):
        t = (i + .5) / 30
        q = np.array([np.interp(t, u, pad[:, a]) for a in range(3)])
        k.bol(q, (dik * (1.42 - .66 * t),) * 2 + (.10,), "#8d7048" if i % 2 else "#bb9c70", .10)
    k.af(p, .10, mat="klei", ruw=.03, grof=.5, kleur=.10)
    top = pad[-1]
    for i in range(kruin):
        a = i * 2.39996 + rng.uniform(-.15, .15)
        blad(p, top + [0, 0, .15], a, lang * rng.uniform(.88, 1.1), .30 + .55 * (i / kruin) + rng.uniform(-.08, .08), rng, ("#3f9a4a", "#58b04e", "#2f8644")[i % 3])
    k = Klei(.03)
    for i in range(noten):
        a = i * 2 * PI / noten + .4
        k.bol(top + [.42 * math.cos(a), .42 * math.sin(a), -.30], (.27, .27, .31), "#6d4626" if i % 2 else "#8a5c30")
    k.af(p, .05, ruw=.012, grof=.15, kleur=.12)


def strodak(p, at, r, h, seed=1):
    """A round roof of reed: three shaggy layers."""
    rng = np.random.default_rng(seed)
    for lag, (f0, f1) in enumerate(((1.0, .52), (.72, .26), (.42, .02))):
        n = 44
        a = np.arange(n) / n * 2 * PI + lag
        for i in range(n):
            w = 2 * PI / n * .62
            z1, z0 = h * (1 - f1) ** .9, h * (1 - f0) - .12 - rng.uniform(0, .16)
            R0, R1 = r * f0 * rng.uniform(.98, 1.06), max(.03, r * f1)
            Q = np.array([[(R1 * math.cos(a[i] - w), R1 * math.sin(a[i] - w), z1), (R1 * math.cos(a[i] + w), R1 * math.sin(a[i] + w), z1)],
                          [(R0 * math.cos(a[i] - w), R0 * math.sin(a[i] - w), z0), (R0 * math.cos(a[i] + w), R0 * math.sin(a[i] + w), z0)]]) + at
            col = tone(STRO, float(rng.uniform(.75, 1.15)))
            p.sheet(Q, "verf", rgb(col) if isinstance(col, str) else col, None, False, two=True)
    p.lathe([(r * .97, .02), (r * .5, h * .5), (.02, h * .98)], "verf", "#a5823c", 28, at).ball(np.asarray(at) + [0, 0, h + .05], .16, "verf", "#d8322a", 12, 8)


def stok(p, a, b, r, seed=0):
    """A bamboo pole with its knots."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    p.cyl(a, b, r, "verf", tone(BAMBOE, 1. - .07 * (seed % 3)), 12)
    L = np.linalg.norm(b - a)
    m = max(1, int(L / 1.15))
    d = (b - a) / L
    for i in range(1, m + 1):
        q = a + d * (L * (i - .4) / m)
        p.cyl(q - d * .03, q + d * .03, r * 1.14, "verf", BAMBOE2, 12)


def poort():
    p = Part()
    for s in (-1, 1):
        # the tower: four poles that lean a little inwards, cross pieces, a floor and a hat of reed
        voet, kop = [], []
        for i, (x, y) in enumerate(((-.95, -.95), (.95, -.95), (.95, .95), (-.95, .95))):
            a, b = (s * 8.0 + x * 1.12, y * 1.25, -1.6), (s * 8.0 + x * .82, y * .82, 10.6)
            stok(p, a, b, .19, i)
            voet.append(a), kop.append(b)
        voet, kop = np.array(voet), np.array(kop)
        for t in (.16, .42, .68, .93):
            for i in range(4):
                a, b = voet[i] + (kop[i] - voet[i]) * t, voet[(i + 1) % 4] + (kop[(i + 1) % 4] - voet[(i + 1) % 4]) * t
                d = unit(b - a) * .3
                stok(p, a - d, b + d, .10, i)
                p.ball(a, .27, "touw", WHITE, 10, 8)
        for t0, t1 in ((.16, .42), (.42, .68), (.68, .93)):
            for i in range(4):
                a, b = voet[i] + (kop[i] - voet[i]) * t0, voet[(i + 1) % 4] + (kop[(i + 1) % 4] - voet[(i + 1) % 4]) * t1
                stok(p, a, b, .07, i + 1)
        strodak(p, (s * 8.0, 0, 10.3), 2.5, 2.3, 3 + s)
        # palms on both sides, leaning away from the road
        palm(p, [(s * 10.6, .6, -6), (s * 10.8, .6, 0), (s * 11.7, .5, 6), (s * 13.6, .3, 11.4), (s * 15.4, .1, 14.6)], .52, 15, 6.2, 11 + s)
        palm(p, [(s * 10.4, -1.8, -6), (s * 10.6, -2.0, 0), (s * 10.9, -2.6, 4.2), (s * 11.6, -3.5, 7.6), (s * 12.6, -4.6, 9.6)], .40, 12, 4.8, 21 + s)
    # the perch: five poles tied together, bent up in the middle
    x = np.linspace(-9.0, 9.0, 13)
    def z(u): return 7.55 + 1.25 * (1 - (u / 9.0) ** 2)
    for i, (dy, dz) in enumerate(((-.27, 0), (.27, 0), (0, .24), (0, -.24), (0, 0))):
        p.pipe(np.column_stack([x, np.full(13, dy), [z(u) + dz for u in x]]), .17, "verf", tone(BAMBOE, 1. - .06 * (i % 3)), 10)
    for u in (-7.9, -5.2, -2.7, 2.7, 5.2, 7.9):
        p.ball((u, 0, z(u)), (.24, .50, .50), "touw", WHITE, 12, 10)
    # lanterns of coconut and a garland of leaves under it; the lowest thing hangs at 6.2 m
    for u in (-6.2, -3.9, 3.9, 6.2):
        p.cyl((u, 0, z(u) - .4), (u, 0, z(u) - .95), .02, "touw", WHITE, 5)
        k = Klei(.02)
        k.bol((u, 0, z(u) - 1.2), (.30, .30, .30), "#6d4626").bol((u, .24, z(u) - 1.2), (.16, .16, .16), None, cut=True).bol((u, -.24, z(u) - 1.2), (.16, .16, .16), None, cut=True)
        k.af(p, .03, ruw=.01, grof=.1, kleur=.1)
        p.ball((u, 0, z(u) - 1.2), .15, "lamp", rgb("#ffcf7a", .9), 12, 8)
    rng = np.random.default_rng(6)
    for i in range(54):
        u = -7.4 + 14.8 * (i + .5) / 54
        if abs(abs(u) - 8) < .4:
            continue
        a = rng.uniform(-.5, .5)
        L = .55 + .22 * math.sin(i * 1.9)
        q = np.array([(u, .33 * (1 if i % 2 else -1), z(u) - .1), (u + a * .3, .40 * (1 if i % 2 else -1), z(u) - .1 - L * .6), (u + a * .5, .36 * (1 if i % 2 else -1), z(u) - .1 - L)])
        S = np.stack([q - [.09, 0, 0], q + [.09, 0, 0]], 1)
        S[2] = q[2]
        p.sheet(S, "verf", rgb(("#3f9a4a", "#58b04e", "#7cc04a")[i % 3]), None, True, two=True)
    # hibiscus on the lashings
    for j, u in enumerate((-7.9, -2.7, 2.7, 7.9)):
        for f in (-1, 1):
            c = np.array([u, f * .55, z(u) + .1])
            for i in range(5):
                w = i * 2 * PI / 5 + j
                p.ball(c + [.23 * math.cos(w), f * .03, .23 * math.sin(w)], (.17, .06, .17), "verf", "#ff4f79" if j % 2 else "#ffb02e", 10, 8)
            p.ball(c + [0, f * .08, 0], .08, "verf", "#fff0a0", 8, 6)
    return dwars(p)


# ------------------------------------------------------------------ the parrot: 5 m high, looks along +x, its feet at z = 0
ROODP, GEELP, BLAUWP = "#e02f28", "#ffc52e", "#2468d8"


def papegaai():
    k = Klei(.55)
    k.buis([(-.35, 0, .85), (.05, 0, 2.0), (.15, 0, 3.3)], [1.05, 1.42, 1.05], ROODP)
    k.bol((.72, 0, 2.0), (.85, 1.02, 1.35), "#ff5a3c", .5)
    for s in (-1, 1):
        k.bol((.15, s * .62, .55), (.55, .42, .55), ROODP, .3)
        for i in (-1, 0, 1):                               # toes round the perch
            k.buis([(.35, s * .62 + i * .17, .22), (.68, s * .62 + i * .23, .10), (.76, s * .62 + i * .24, -.22)], [.13, .12, .06], "#6d6a70", .06)
    # the tail: long feathers of three colours down behind the perch
    for i, (y, L, c) in enumerate(((-.42, 3.3, BLAUWP), (.42, 3.3, BLAUWP), (-.20, 4.2, GEELP), (.20, 4.2, GEELP), (0, 5.0, ROODP))):
        k.buis([(-.9, y * .7, 1.0), (-1.55, y, -.6), (-1.75 - .04 * i, y * 1.25, -L + 1.2), (-1.65, y * 1.3, -L + .4)], [.42, .34, .27, .10], c, .12)
    p = Part()
    k.af(p, .075, ruw=.035, grof=.35, kleur=.10, shine=.12)
    return p


def papegaaikop():
    """The head on its neck: turns about its origin."""
    k = Klei(.35)
    k.bol((.05, 0, .55), (1.16, 1.10, 1.18), ROODP)
    k.buis([(0, 0, -.35), (0, 0, .4)], [1.02, 1.0], ROODP)
    for s in (-1, 1):
        k.bol((.66, s * .66, .62), (.52, .46, .60), "#fff3e2", .16)
        for i in range(3):                                 # the fine red lines on its cheek
            k.bol((.78 + .05 * i, s * (.98 - .07 * i), .32 + .0 * i - .16 * i), (.30, .10, .035), ROODP, .03, only=True)
    # the beak: a great hook, and the lower half
    k.buis([(.95, 0, .82), (1.55, 0, .74), (1.88, 0, .30), (1.80, 0, -.18)], [.50, .44, .27, .05], "#f4e4c4", .10)
    k.buis([(.95, 0, .18), (1.32, 0, .02), (1.50, 0, .02)], [.34, .26, .12], "#2a2628", .08)
    k.bol((1.18, .22, 1.06), .07, "#5a4030", .03, only=True).bol((1.18, -.22, 1.06), .07, "#5a4030", .03, only=True)
    for i, (y, h, c) in enumerate(((0, 1.05, GEELP), (.22, .85, "#ff8a2a"), (-.22, .85, "#ff8a2a"), (.40, .60, ROODP), (-.40, .60, ROODP))):
        k.buis([(-.10, y * .7, 1.35), (-.42, y, 1.75 + h * .35), (-.98, y * 1.25, 1.75 + h * .62)], [.24, .17, .05], c, .10)
    p = Part()
    k.af(p, .065, ruw=.03, grof=.3, kleur=.09, shine=.12)
    return p


def papegaaivleugel(s):
    """A wing, folded against its side; its shoulder at the origin, the feathers hang down and back. It opens with roll."""
    p = Part()
    k = Klei(.22)
    k.bol((-.12, s * .10, -.45), (.62, .24, .78), ROODP)
    k.buis([(.10, s * .05, -.05), (-.10, s * .14, -.7)], [.38, .40], ROODP)
    rijen = ((9, 1.15, 1.35, GEELP, .30), (9, 1.75, 2.35, "#33a852", .24), (9, 2.35, 3.25, BLAUWP, .20))
    for r, (n, l0, l1, c, d) in enumerate(rijen):
        for i in range(n):
            t = i / (n - 1)
            L = l0 + (l1 - l0) * t
            x0, x1 = .42 - .95 * t, .30 - 1.45 * t
            y = s * (.26 - .07 * r)
            k.buis([(x0, y, -.55 - .15 * r), (x1, y + s * .06, -.4 - L)], [d, d * .55], c, .05)
    k.af(p, .055, ruw=.02, grof=.3, kleur=.10, shine=.12)
    return p


# ------------------------------------------------------------------ the drawbridge
def klap(RAND=RAND, stijl="Palm", motief=m_bamboe):
    """A leaf: from its hinge at x = 0 to x = 7.5, its top at z = 0 like the deck. Planks, a carriageway, the bamboo railing, red and white below."""
    p = Part()
    L = KLAP - .02
    rng = np.random.default_rng(3)
    p.box(0, L, -RAND, RAND, -.42, .02, "paint", "#ece6da", 0)
    p.box(.02, L, -RAND + .9, RAND - .9, .02, .085, "concrete", "#5a5c60", 0)
    n = 11
    for i in range(n):                                     # steel strips across, so that it sings under the wheels
        x = .35 + (L - .7) * i / (n - 1)
        p.box(x - .05, x + .05, -RAND + 1., RAND - 1., .085, .098, "staal", "#8d949a", 0)
    for f in (-1, 1):
        p.box(.02, .18, f * .05, f * (RAND - .95), .085, .10, "paint", "#ffd23f", 0)
    p.box(.9, L - .5, -.08, .08, .086, .102, "paint", "#f0f0ea", 0)
    p.box(L - .16, L, -RAND + .95, RAND - .95, .086, .10, "paint", "#ffd23f", 0)
    for s in (-1, 1):
        p.box(0, L, s * (RAND - .78), s * RAND, .02, .16, "steenrond", "#fbf6ea", .03)
        m = 10                                             # the side: red and white blocks, to be seen from the water
        for i in range(m):
            p.box(L * i / m, L * (i + 1) / m, s * RAND, s * (RAND + .16), -.60, .24, "paint", "#e2382c" if i % 2 else "#fbf6ea", .02)
        y = s * (RAND - .26)
        for x in (.12, 2.55, 4.98, 7.36):
            p.lathe([(.13, .1), (.13, .2), (.085, .3), (.075, .7), (.085, 1.02), (.14, 1.08), (.15, 1.2), (.08, 1.3), (.001, 1.33)], "paint", STIJL[stijl][2], 14, (x, y, 0))
        for x in (1.33, 3.76, 6.17):
            q = Part()
            motief(q, 0, 0, s)
            p.put(q, [(x, y, 0)], scale=np.array([[.80, 1., 1.]]))
        p.cyl((0, y, 1.06), (L, y, 1.06), .062, "paint", STIJL[stijl][3], 10).cyl((0, y, .24), (L, y, .24), .035, "paint", STIJL[stijl][3], 8)
        for q in (s * 2.0, s * 5.8):                       # the beams below, thinner towards the tip
            upright(r_ := Part(), [(0, -1.35), (L, -.70), (L, -.40), (0, -.40)], (), .11, .22, "paint", "#e2382c")
            p.put(r_, [(0, q, 0)])
    for i in range(4):
        x = 1.0 + 1.8 * i
        p.box(x - .1, x + .1, -RAND + .4, RAND - .4, -.72, -.42, "paint", "#fbf6ea", .02)
    return p


def klaphuis(RAND=RAND, stijl="Palm"):
    """The pier with the hinge and its machinery: in the water on both sides, a wheel with teeth to be seen turning (the wheel is a part of its own).
    x = 0 the hinge, the gap towards +x."""
    p = Part()
    p.box(-1.7, -.05, -RAND - .1, RAND + .1, -1.6, -.50, "paint", "#efe8da", .06)
    for s in (-1, 1):
        paal(p, [(-.95, s * (RAND + .95), -9., 1.15, .95, .15), (-.95, s * (RAND + .95), -.4, 1.05, .85, .15)], "steenrond", WHITE)
        paal(p, [(-.95, s * (RAND + .95), -.4, 1.2, .98, .15), (-.95, s * (RAND + .95), -.1, 1.2, .98, .15)], "paint", STIJL[stijl][1])
        for x in (-1.75, -.15):
            for y in (RAND + .35, RAND + 1.55):
                stok(p, (x, s * y, -.1), (x * .96 - .04, s * (RAND + .95 + (y - RAND - .95) * .9), 3.4), .10, int(x * 10))
        for z in (1.0, 3.1):
            for y in (RAND + .35, RAND + 1.55):
                stok(p, (-1.95, s * y, z), (.05, s * y, z), .055, 1)
            for x in (-1.75, -.15):
                stok(p, (x, s * (RAND + .2), z), (x, s * (RAND + 1.7), z), .055, 2)
        strodak(p, (-.95, s * (RAND + .95), 3.25), 1.55, 1.35, 9 + s)
        p.ball((-.95, s * (RAND + .95), 2.85), .20, "lamp", rgb("#ffcf7a", .9), 12, 8)
        p.cyl((-.10, s * (RAND + .5), -.75), (-.10, s * (RAND + 1.5), -.75), .16, "staal", "#5a6066", 14)
    return p


def slagboompaal():
    """The post of a barrier with a bell and two lights. The arm turns about (0, 0, 1.02)."""
    p = Part()
    paal(p, [(0, 0, -.1, .34, .30, .05), (0, 0, .8, .30, .26, .05), (0, 0, 1.25, .28, .24, .05)], "paint", "#4fae5a")
    p.cyl((0, 0, 1.2), (0, 0, 2.75), .075, "paint", "#fbf6ea", 12)
    p.box(-.16, .16, -.52, .52, 2.30, 2.62, "paint", "#1f2226", .05)
    p.lathe([(.30, 2.85), (.27, 2.9), (.17, 3.02), (.12, 3.2), (.001, 3.24)], "goud", WHITE, 20).ball((0, 0, 2.84), .07, "staal", "#5a6066", 10, 6)
    for s in (-1, 1):
        for f in (-1, 1):
            p.cyl((f * .16, s * .29, 2.46), (f * .30, s * .29, 2.46), .16, "paint", "#1f2226", 16)
    return p


def slaglicht():
    """The two red lights of a post: a part of its own, so that it can flash."""
    p = Part()
    for s in (-1, 1):
        for f in (-1, 1):
            p.ball((f * .20, s * .29, 2.46), (.07, .125, .125), "gloei", rgb("#ff3a26"), 14, 8)
    return p


def slagboom(lang=7.42):
    """The arm: from its hinge at the origin along +y over half the road."""
    p = Part()
    m = 8
    for i in range(m):
        a, b = .35 + (lang - .37) * i / m, .35 + (lang - .37) * (i + 1) / m
        p.cyl((0, a, 0), (0, b, 0), .085 - .003 * i, "paint", "#e2382c" if i % 2 == 0 else "#fbf6ea", 12)
    p.box(-.10, .10, -.85, .35, -.10, .10, "paint", "#fbf6ea", .03).box(-.22, .22, -1.15, -.75, -.24, .24, "paint", "#4a5056", .05)
    for i in range(4):
        y = 1.2 + (lang - 1.6) / 3.4 * i
        p.cyl((0, y, -.05), (0, y, -.52), .02, "paint", "#fbf6ea", 6).ball((0, y, -.55), .06, "paint", "#e2382c", 8, 6)
    p.ball((0, lang, 0), .11, "gloei", rgb("#ff3a26"), 12, 8)
    return p


def hendel():
    """The stand of a lever: a box as high as his chest with a slot, a picture of the opening bridge on it. The lever turns about (0, 0, .82). He stands at y+."""
    p = Part()
    paal(p, [(0, 0, 0, .62, .42, .08), (0, 0, .12, .62, .42, .08)], "paint", "#fbf6ea")
    paal(p, [(0, 0, .12, .50, .32, .07), (0, 0, .78, .44, .27, .07)], "paint", "#4fae5a")
    p.box(-.46, .46, -.30, .30, .78, .84, "paint", "#ffd23f", .03).box(-.36, .36, -.06, .06, .838, .846, "paint", "#1f2226", 0)
    for s in (-1, 1):                                      # two leaves that go up, a ship in between
        q = Part()
        upright(q, [(s * .34, .22), (s * .15, .60), (s * .09, .57), (s * .28, .19)][::s], (), .012, .03, "paint", "#e2382c")
        p.put(q, [(0, .325, 0)], R=np.array([[1, 0, 0], [0, 1, .09], [0, 0, 1]]))
    q = Part()
    upright(q, [(-.10, .26), (.10, .26), (.07, .20), (-.07, .20)], (), .012, .03, "paint", "#fbf6ea")
    upright(q, [(-.015, .27), (.075, .30), (-.015, .47)], (), .012, .03, "paint", "#fbf6ea")
    p.put(q, [(0, .325, 0)], R=np.array([[1, 0, 0], [0, 1, .09], [0, 0, 1]]))
    return p


def hendelarm():
    p = Part()
    p.cyl((0, 0, -.1), (0, 0, .92), .04, "staal", "#aeb6bc", 12).ball((0, 0, 1.0), .15, "gloei", rgb("#ff3a26"), 20, 14)
    p.cyl((0, 0, .30), (0, 0, .55), .055, "rubber", "#1f2226", 12)
    return p


# ------------------------------------------------------------------ the tall ship: bow towards +x, water at z = 0, 17 m long, its mast tops at 17 m
def zeilschip():
    p = Part()
    n, m = 60, 16
    t = np.linspace(-1, 1, n + 1)
    v = np.linspace(0, 1, m + 1)
    half = 2.35 * np.where(t > 0, np.maximum(0, 1 - np.abs(t) ** 2.5) ** .62, .72 + .28 * np.maximum(0, 1 - np.abs(t) ** 3) ** .5)
    top = 1.75 + .95 * np.maximum(0, t) ** 2.2 + 1.55 * np.clip((-t - .42) / .22, 0, 1) ** 1.2 * 1.
    top = top + .25 * np.maximum(0, -t) ** 2
    kiel = -1.15 + 1.5 * np.maximum(0, t) ** 5 + .5 * np.maximum(0, -t) ** 6
    X = 7.6 * t
    rand_ = []
    c = np.array([rgb("#2f8f86")[:3]] * 5 + [rgb("#fbf0d8")[:3]] * 2 + [rgb("#8a4f2a")[:3]] * 6 + [rgb("#e2382c")[:3]] * 1 + [rgb("#ffc93a")[:3]] * 2)
    for s in (-1, 1):
        vorm = np.minimum(1, v[None] * 1.75) ** .55
        y = s * half[:, None] * vorm * (1 - .10 * np.maximum(0, v[None] - .7))
        z = kiel[:, None] + (top - kiel)[:, None] * v[None] ** 1.12
        x = X[:, None] + .9 * np.maximum(0, t[:, None]) ** 3 * v[None]
        P = np.stack([np.broadcast_to(x, y.shape), y, z], 2)
        C = np.ones((n, m, 4))
        rng = np.random.default_rng(4)
        C[..., :3] = np.clip(c[None] * (1 + .10 * rng.uniform(-1, 1, (1, m, 1))), 0, 1)
        C[..., 3] = .6
        p.sheet(P, "verf", C.astype(F), None, True, flip=s > 0, two=True)
        rand_.append(P[:, -1])
        p.pipe(P[:, -1], .09, "verf", "#ffc93a", 8)
        p.pipe(P[:, 11] * [1, 1.012, 1], .06, "verf", "#ffc93a", 8)
        for i in range(5):                                 # round windows with a gold rim
            j = 14 + i * 7
            q = P[j, 9]
            p.cyl(q + [0, s * -.05, 0], q + [0, s * .06, 0], .27, "goud", WHITE, 18).cyl(q + [0, s * .04, 0], q + [0, s * .075, 0], .19, "darkglass", "#5fb0c8", 18)
    achter = np.stack([rand_[0], rand_[1]], 1)
    p.sheet(np.stack([achter[0, 0], achter[0, 1]])[None].repeat(2, 0) * np.array([1, 1, 1]) + np.array([[[0, 0, 0]], [[0, 0, -3.4]]]), "verf", rgb("#8a4f2a"), None, False, two=True)
    for y in (-1.0, 0, 1.0):
        p.box(-7.68, -7.6, y - .32, y + .32, 1.35, 2.25, "darkglass", "#ffd27a", .02).box(-7.72, -7.6, y - .40, y + .40, 1.27, 1.35, "goud", WHITE, .02).box(-7.72, -7.6, y - .40, y + .40, 2.25, 2.33, "goud", WHITE, .02)
    mid = slice(17, n - 2)                                 # the main deck and the raised one at the stern
    p.sheet(np.stack([rand_[0][mid], rand_[1][mid]], 1) * [1, .97, 0] + np.stack([np.full((n - 19, 2), 0.), np.full((n - 19, 2), 0.), np.full((n - 19, 2), 1.25)], 2), "plank", EIK_, None, False, flip=True, two=True)
    p.sheet(np.stack([rand_[0][:18], rand_[1][:18]], 1) * [1, .97, 0] + np.stack([np.zeros((18, 2)), np.zeros((18, 2)), np.full((18, 2), 2.55)], 2), "plank", EIK_, None, False, flip=True, two=True)
    p.box(-3.42, -3.34, -2.2, 2.2, 1.2, 2.56, "plankdonker", HOUT, 0).box(-3.36, -3.28, -.42, .42, 1.25, 2.45, "verf", "#2f8f86", .03)
    # masts, yards, sails that are full of wind
    zeilen = []
    for x, h, b, zs in ((2.6, 15.2, 3.6, ((3.4, 8.6, 1.), (9.1, 13.0, .74))), (-2.0, 16.8, 4.0, ((3.9, 9.7, 1.), (10.2, 14.6, .74)))):
        p.cyl((x, 0, .6), (x - .25, 0, h), .19, "plankdonker", HOUT, 14, .08).ball((x - .25, 0, h + .05), .14, "goud", WHITE, 12, 8)
        p.lathe([(.25, 0), (.62, .1), (.62, .55), (.55, .6)], "verf", "#8a4f2a", 16, (x - .2, 0, zs[0][1] + .1))
        for z0, z1, f in zs:
            for z, g in ((z0, 1.), (z1, .88)):
                p.cyl((x + .12, -b * f * g - .25, z), (x + .12, b * f * g + .25, z), .075, "plankdonker", HOUT2, 10)
            nx, nz = 22, 14
            U, V_ = np.meshgrid(np.linspace(-1, 1, nx + 1), np.linspace(0, 1, nz + 1), indexing="ij")
            bol_ = 1.35 * f * (1 - U ** 2) ** .7 * np.sin(PI * (.12 + .80 * V_)) ** .8
            P = np.stack([x + .2 + bol_, U * b * f * (1 - .12 * V_), z0 + (z1 - z0) * V_ + .12 * (1 - V_) * (1 - U ** 2)], 2)
            C = np.ones((nx, nz, 4))
            streep = (np.arange(nx) // 2) % 2
            C[..., :3] = np.where(streep[:, None, None] == 0, rgb("#fff4dc")[:3], rgb("#ff8a3a" if x > 0 else "#33b0b8")[:3])
            C[..., 3] = .9
            p.sheet(P, "verf", C.astype(F), None, True, two=True)
        for s in (-1, 1):
            for dx in (-.9, -.3, .3):
                p.cyl((x + dx, s * 2.1, 1.8), (x - .2, s * .1, zs[0][1] + .2), .02, "touw", WHITE, 5)
    # the jib, the bowsprit, a figure of a dolphin under it
    p.cyl((6.2, 0, 2.6), (11.0, 0, 4.4), .12, "plankdonker", HOUT, 12, .05)
    a, b_, c_ = np.array((10.6, 0, 4.45)), np.array((2.55, 0, 12.6)), np.array((4.1, 0, 3.4))
    U = np.linspace(0, 1, 15)
    S = np.stack([a + (b_ - a) * U[:, None], c_ + (b_ - c_) * U[:, None]], 1)
    M_ = S.mean(1) + np.array([0, .75, 0]) * (np.sin(PI * U) * (1 - U) ** .5)[:, None]
    p.sheet(np.stack([S[:, 0], M_, S[:, 1]], 1), "verf", rgb("#ffd23f"), None, True, two=True)
    p.cyl(a, b_, .025, "touw", WHITE, 5)
    k = Klei(.14)
    k.buis([(7.7, 0, 1.5), (8.6, 0, 2.3), (9.6, 0, 2.7)], [.22, .36, .20], "#5fc0e8").buis([(9.5, 0, 2.72), (10.05, 0, 2.66)], [.13, .05], "#5fc0e8", .08)
    k.buis([(8.6, 0, 2.6), (8.35, 0, 3.05)], [.16, .04], "#5fc0e8", .08)
    # the captain at the wheel: a monkey in a blue cap, he waves
    q = Klei(.12)
    q.bol((0, 0, .75), (.36, .40, .50), "#2f5fb8").bol((0, 0, 1.52), (.40, .42, .40), "#8a5a34").bol((.24, 0, 1.45), (.22, .30, .28), "#f0cfa0", .08)
    for s in (-1, 1):
        q.bol((0, s * .46, 1.58), (.10, .18, .19), "#e0b080", .05).bol((.40, s * .13, 1.60), (.06, .06, .08), "#14181c", .01)
        q.buis([(0, s * .15, .4), (.08, s * .20, 0)], [.17, .14], "#fbf6ea", .05)
    q.buis([(.0, .36, 1.05), (.35, .52, .95), (.62, .36, 1.02)], [.13, .11, .12], "#2f5fb8", .06).buis([(.0, -.36, 1.05), (.05, -.72, 1.35), (.05, -.78, 1.85)], [.13, .11, .12], "#2f5fb8", .06).bol((.05, -.78, 2.0), .14, "#8a5a34", .05)
    q.buis([(.44, -.14, 1.33), (.47, 0, 1.28), (.44, .14, 1.33)], [.03, .04, .03], "#7a2a1e", .01, cut=True)
    q.bol((-.04, 0, 1.88), (.42, .44, .13), "#f8f8f4", .04).bol((-.02, 0, 1.98), (.34, .36, .12), "#f8f8f4", .05).bol((.33, 0, 1.83), (.20, .30, .05), "#14284a", .03)
    kap = Part()
    q.af(kap, .035, ruw=.01, grof=.2, kleur=.06, shine=.1)
    p.put(kap, [(-5.4, 0, 2.55)], scale=1.15)
    k.af(p, .06, kleur=.05, shine=.3)
    p.pipe([(-4.55, .55 * math.cos(w), 3.65 + .55 * math.sin(w)) for w in np.linspace(0, 2 * PI, 21)[:-1]], .05, "plankdonker", HOUT, 8, True)
    for i in range(4):
        w = i * PI / 4
        p.cyl((-4.55, .74 * math.cos(w), 3.65 + .74 * math.sin(w)), (-4.55, -.74 * math.cos(w), 3.65 - .74 * math.sin(w)), .03, "plankdonker", HOUT2, 8)
    p.box(-4.52, -4.38, -.12, .12, 2.55, 3.65, "plankdonker", HOUT, .03)
    for s in (-1, 1):
        p.cyl((-7.5, s * 1.4, 3.2), (-7.6, s * 1.4, 4.2), .035, "goud", WHITE, 8).box(-7.74, -7.46, s * 1.4 - .14, s * 1.4 + .14, 4.2, 4.58, "lamp", rgb("#ffcf7a", .9), .03).lathe([(.20, 4.58), (.02, 4.8)], "goud", WHITE, 10, (-7.6, s * 1.4, 0))
    # flags between the tops
    rng = np.random.default_rng(8)
    A, B = np.array((2.35, 0, 15.1)), np.array((-2.25, 0, 16.7))
    for (A, B, n_) in ((np.array((11.0, 0, 4.4)), np.array((2.35, 0, 15.2)), 13), (np.array((2.35, 0, 15.2)), np.array((-2.25, 0, 16.8)), 6), (np.array((-2.25, 0, 16.8)), np.array((-7.7, 0, 4.2)), 13)):
        U = np.linspace(0, 1, 2 * n_ + 1)
        L_ = A + (B - A) * U[:, None] - np.array([0, 0, .5]) * (4 * U * (1 - U))[:, None]
        p.pipe(L_, .018, "touw", WHITE, 5)
        for i in range(n_):
            a, b = L_[2 * i], L_[2 * i + 1]
            top_ = (a + b) / 2 - [0, 0, .62]
            p.sheet(np.array([[a, b], [top_, top_]]), "verf", rgb(("#e2382c", "#ffd23f", "#3f9ad8", "#4fae5a", "#ff8fc0")[i % 5]), None, False, two=True)
    return p


EIK_ = "#c9a070"


def wimpelvlag():
    """A long pennant for the mast top, waves along +x from the origin."""
    p = Part()
    n = 24
    u = np.linspace(0, 1, n + 1)
    S = np.stack([np.column_stack([3.4 * u, 0 * u, .38 * (1 - .85 * u)]), np.column_stack([3.4 * u, 0 * u, -.38 * (1 - .85 * u)])], 1)
    p.sheet(S, "lint", rgb("#e2382c"), np.stack([np.stack([u, 0 * u], 1), np.stack([u, 0 * u + 1], 1)], 1), True, two=True)
    return p


DELEN = dict(Palmpoort=poort, Papegaai=papegaai, PapegaaiKop=papegaaikop, PapegaaiVleugelL=lambda: papegaaivleugel(-1), PapegaaiVleugelR=lambda: papegaaivleugel(1),
             Klap=lambda: klap(SMAL, "Dolf", m_golf), KlapHuis=lambda: klaphuis(SMAL, "Dolf"), SlagboomPaal=slagboompaal, SlagLicht=slaglicht, Slagboom=lambda: slagboom(6.15), Hendel=hendel, HendelArm=hendelarm, Zeilschip=zeilschip)
LOOSE = ("Palmpoort", "Zeilschip")
