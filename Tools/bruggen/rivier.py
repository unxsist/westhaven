"""The five low bridges over the Eendenrivier: each is an animal that lies in the river, and the road goes over its back. Upstream its head with the mouth open
(whoever floats down on his ring goes in there), downstream its tail (there he comes out). On the road: its skin as a parapet, its legs under the deck, and little
swimmers in rings that race through it.
Heads and tails: made as whoever floats down sees them (x to the right, y towards him, z up from the water, the middle of the river at 0) and turned at the end."""
from basis import *
from fjord import dwars
from eilandjes import oog, ooglid

SMAL, BREED = (4.9, 4.7), (7.9, 5.6)          # half the opening at the water, and how high it is in the middle: for the river above and below the red hills
RAND = 7.9                                    # half the deck; a narrower road gets the same parts, pushed together
WIT, ZWART = "#fdfbf2", "#14181a"
MOND = "#d9485a"
EEND, EEND2, SNAVEL = "#ffd21f", "#ffb400", "#ff7a1c"
BEVER, BEVER2, BEVERBUIK = "#8a4f28", "#6b3a1c", "#d9a470"
OTTER, OTTER2, OTTERBUIK = "#6f5a4a", "#54433a", "#e9d8bf"
KROK, KROK2, KROKBUIK = "#4f9a3c", "#2f7030", "#e8dc8c"
KIKKER, KIKKER2, KIKKERBUIK = "#58c22f", "#3a9420", "#f4ef9a"


def gang(k, W, H, y0=-30., y1=30., rond=.35, col=None, uit=0.):
    """The way through: as wide as the water with a bit of bank, a flat arch above."""
    n = 2.6

    def f(P):
        x, z = np.abs(P[..., 0]) / (W + uit), np.maximum(P[..., 2], 0) / (H + uit)
        d = ((x ** n + z ** n) ** (1 / n) - 1) * min(W, H)
        return np.maximum(d, np.maximum(y0 - P[..., 1], P[..., 1] - y1))
    return k.vorm(f, [-W - uit, y0, -9.], [W + uit, y1, H + uit], col, rond, cut=True)


def lijst(k, W, H, y0, y1, dik, hoog, col, k_=.3, punt=0., smal=0., van=None, tot=None):
    """A shell round the way through, from y0 to y1: a lip, a bill. punt: towards y1 it bends up; smal: and becomes so much narrower (below zero: wider). van, tot: only what lies above, below that height."""
    n = 2.6

    def f(P):
        t = np.clip((P[..., 1] - y0) / (y1 - y0), 0, 1)
        x, z = np.abs(P[..., 0]) * (1 + smal * t * t), np.maximum(P[..., 2] - punt * t * t, 0)
        bi = (((x / W) ** n + (z / H) ** n) ** (1 / n) - 1) * min(W, H)
        bu = (((x / (W + dik)) ** n + (z / (H + hoog)) ** n) ** (1 / n) - 1) * min(W + dik, H + hoog)
        d = np.maximum(np.maximum(-bi, bu), np.maximum(y0 - P[..., 1], P[..., 1] - y1) + .25)
        if van is not None:
            d = np.maximum(d, van + punt * t * t - P[..., 2] + .25)
        if tot is not None:
            d = np.maximum(d, P[..., 2] - tot + .25)
        return d - .12
    return k.vorm(f, [-(W + dik) / min(1., 1 + smal) - .2, y0, -2.6], [(W + dik) / min(1., 1 + smal) + .2, y1, H + hoog + punt + .3], col, k_)


def voet(k, W, col, dik=2.6, diep=4.2, y=-2.2, hoog=5., k_=1.2):
    """The two sides of the neck that stand on the banks."""
    for s in (-1, 1):
        k.bol((s * (W + dik * .62), y, .6), (dik, diep, hoog), col, k_)
        k.bol((s * (W + dik * .62), y, -4.2), (dik * 1.05, diep * 1.02, 3.6), col, k_)


def tong(p, W, col="#e85a6a"):
    """The tongue hangs down over one bank as a slide: a red tip in the water, so that one sees that it is a mouth."""
    k = Klei(.4)
    k.buis([(0, -1.6, -.9), (0, 1.5, -.75), (0, 4.6, -.95)], [W * .52, W * .56, W * .40], col)
    q = Part()
    k.af(q, .2, kleur=.05, shine=.7)
    for l in q.mats.values():
        for c in l:
            c[0][:, 2] = -.9 + (c[0][:, 2] + .9) * .12
    p.put(q)


def klaar(k, cel=.15, ruw=0., grof=1.1, shine=.25, extra=None, **a):
    """ruw stays 0: bumps of a centimetre throw ragged dark spots over the whole animal as soon as the sun skims past it. Scales and fur are pressed in by M_BrugHuid."""
    p = Part()
    k.af(p, cel, ruw=ruw, grof=grof, kleur=.06, shine=shine, **a)
    if extra:
        extra(p)
    return dwars(p)


# ------------------------------------------------------------------ the duck: a bath duck as big as a house, with a sailor's hat
def eendkop():
    W, H = SMAL
    k = Klei(1.0)
    k.bol((0, -2.6, 8.0), (6.3, 5.4, 5.3), EEND)
    voet(k, W, EEND, 2.7, 4.4, -2.8, 6.2)
    k.bol((0, -6.2, 6.2), (6.4, 3.4, 4.4), EEND)
    for i, (x, z, r) in enumerate(((0, 13.3, .75), (-.7, 13.1, .55), (.8, 13.0, .5))):
        k.buis([(x * .5, -3.6, 12.6), (x, -4.3, 14.0), (x * 2.2, -5.6, 14.7)], [.8 * r + .2, .5 * r + .1, .08], EEND2, .3)
    gang(k, W, H, rond=.5, col=MOND)
    lijst(k, W - .12, H - .1, .6, 8.6, .75, 1.25, SNAVEL, .35, punt=2.3, smal=-.20, van=2.0)
    lijst(k, W + .1, H, .6, 8.0, .75, 1.0, "#ff6a10", .3, smal=-.16, tot=.95)
    for s in (-1, 1):
        k.bol((s * 1.15, 3.6, H + 1.75), (.26, .5, .3), "#a8430a", .1, cut=True)
        k.bol((s * 4.4, 2.0, 7.3), (1.1, .9, .8), "#ff9d3a", .5, only=True)
    print("MEET eend oog", [round(k.voor(s * 2.75, 9.9), 2) for s in (-1, 1)])

    def pet(p):                                            # the hat, a little askew
        q = Part()
        q.lathe([(2.55, 0), (2.62, .1), (2.62, 1.0), (2.5, 1.12), (2.3, 1.1)], "verf", "#2456a8", 44)
        q.lathe([(2.35, 1.0), (3.15, 1.75), (3.3, 2.1), (3.05, 2.45), (2.0, 2.62), (.001, 2.7)], "klei", WIT, 44)
        q.pipe([(math.cos(a) * 2.64, math.sin(a) * 2.64, .3) for a in np.linspace(0, 2 * PI, 40)[:-1]], .06, "goud", "#ffcf4a", 8, True)
        a = circle(0, 0, .62, 5, PI / 2)
        q.ball((0, 2.66, .62), (.42, .12, .42), "goud", "#ffcf4a", 18, 10)
        for t in (-1, 1):                                  # ribbons at the back
            q.box(t * .5 - .18, t * .5 + .18, -2.75, -2.62, -1.7, .3, "stof" if False else "lint", "#d8322b", .02)
        p.put(q, [(-.9, -2.7, 12.55)], R=rotx(-.10) @ roty(-.17))
    return klaar(k, shine=.8, ruw=0., extra=pet)


def eendstaart():
    W, H = SMAL
    k = Klei(1.1)
    k.bol((0, 0, 4.4), (7.6, 5.6, 5.0), EEND)
    voet(k, W, EEND, 2.5, 4.6, 0, 4.6)
    k.buis([(0, -2.4, 7.0), (0, -5.6, 9.6), (0, -7.6, 13.0)], [3.9, 2.7, .7], EEND)
    for s in (-1, 1):
        k.buis([(s * 2.4, -2.6, 6.8), (s * 3.4, -5.6, 8.8), (s * 3.7, -7.2, 11.2)], [2.4, 1.6, .4], EEND2, .5)
        k.bol((s * 7.2, .4, 5.9), (1.25, 4.4, 2.7), "#ffc415", .5)                       # the wings lie folded on its sides, three feathers at the end
        for i in range(3):
            k.buis([(s * 7.7, -1.2 + .3 * i, 7.0 - 1.35 * i), (s * 8.0, -4.2 + .5 * i, 7.5 - 1.45 * i), (s * 7.7, -7.0 + .9 * i, 8.6 - 1.6 * i)], [1.05, .95, .28], EEND2, .25)
    gang(k, W, H, rond=.6)
    return klaar(k, shine=.8, ruw=0.)


# ------------------------------------------------------------------ the beaver: two teeth hang over the river, his tail stands up as a slab
def beverkop():
    W, H = SMAL
    k = Klei(1.0)
    k.bol((0, -2.8, 7.6), (6.6, 5.2, 5.0), BEVER)
    voet(k, W, BEVER, 2.8, 4.4, -2.8, 6.0)
    k.bol((0, -6.0, 6.0), (6.6, 3.4, 4.6), BEVER2)
    for s in (-1, 1):
        k.bol((s * 2.3, 2.3, 6.9), (2.9, 2.2, 1.9), BEVERBUIK, .5)                       # the cheeks round his nose
        k.bol((s * 5.6, -3.6, 11.6), (1.5, .9, 1.5), BEVER2, .5).bol((s * 5.7, -2.75, 11.6), (.95, .5, .95), "#e8a58c", .2)
        for x, z in ((2.6, 7.2), (3.3, 6.6), (2.2, 6.4), (3.6, 7.4)):
            k.bol((s * x, k.voor(s * x, z), z), .13, BEVER2, .04, only=True)
    gang(k, W, H, rond=.45, col=MOND)
    k.bol((0, 4.3, 8.5), (1.45, .95, 1.0), ZWART, .15)
    k.bol((-.45, 5.05, 8.95), (.35, .15, .2), "#8b8f95", .05, only=True)
    print("MEET bever oog", [round(k.voor(s * 2.7, 10.1), 2) for s in (-1, 1)])

    def rest(p):
        for s in (-1, 1):                                  # his teeth: high enough for whoever floats under them
            q = Part().box(-.92, .92, -.32, .32, -1.5, 1.4, "gloss", "#fff6d8", .22)
            p.put(q, [(s * .98, 2.35, H + .15)])
            for i in range(3):
                a = [(s * 3.6, 3.5, 7.2 - .5 * i), (s * 6.6, 4.4, 7.7 - .8 * i), (s * 8.6, 3.9, 7.5 - 1.2 * i)]
                p.pipe(a, .06, "verf", "#3a2415", 8)
        # a yellow helmet: he is a builder
        q = Part()
        q.lathe([(3.05, 0), (3.3, .05), (3.3, .22), (2.75, .3), (2.6, 1.0), (2.0, 1.9), (1.0, 2.4), (.001, 2.5)], "gloss", "#ffc21a", 44)
        q.pipe([(0, -2.6, .9), (0, -1.9, 2.05), (0, 0, 2.62), (0, 1.9, 2.05), (0, 2.6, .9)], .24, "gloss", "#ffd75a", 10)
        q.box(-1.5, 1.5, 2.4, 4.0, .02, .2, "gloss", "#ffc21a", .08)
        p.put(q, [(.5, -2.6, 12.0)], R=rotx(-.12) @ roty(.12))
    return klaar(k, mat="vacht", ruw=0., shine=.1, extra=rest)


def beverstaart():
    W, H = SMAL
    k = Klei(1.1)
    k.bol((0, 0, 4.4), (7.6, 5.4, 4.9), BEVER)
    voet(k, W, BEVER, 2.5, 4.6, 0, 4.6)
    k.buis([(0, -2.0, 7.4), (0, -4.0, 9.2), (0, -4.6, 10.6)], [3.0, 2.0, 1.5], BEVER2)
    gang(k, W, H, rond=.6)

    def staart(p):                                         # the slab, with its pattern of squares
        n, m = 40, 60
        q = Klei(.3)
        q.bol((0, 0, 5.2), (3.7, .75, 5.6), "#5a4438")
        q.bol((0, 0, .6), (1.6, .9, 2.0), "#5a4438", .8)
        for i in range(-8, 9):
            for s in (-1, 1):
                a, b = np.array([i * 1.25 - s * 7., 0, 5.2 - 7.]), np.array([i * 1.25 + s * 7., 0, 5.2 + 7.])
                pad = [a + (b - a) * t for t in np.linspace(0, 1, 30)]
                pad = [u for u in pad if (u[0] / 3.6) ** 2 + ((u[2] - 5.2) / 5.5) ** 2 < .93]
                for kant in (-1, 1):
                    if len(pad) > 1:
                        q.buis([(u[0], kant * .74 * math.sqrt(max(0., 1 - (u[0] / 3.7) ** 2 - ((u[2] - 5.2) / 5.6) ** 2)), u[2]) for u in (pad[0], pad[len(pad) // 2], pad[-1])], [.11] * 3, "#32241c", .05, cut=True)
        w = Part()
        q.af(w, .11, ruw=.03, grof=.6, kleur=.06, shine=.4)
        p.put(w, [(0, -4.6, 10.2)], R=rotx(.30))
    return klaar(k, mat="vacht", ruw=0., shine=.1, extra=staart)


# ------------------------------------------------------------------ the otter: a round face with whiskers, a snorkel mask on its forehead
def otterkop():
    W, H = SMAL
    k = Klei(1.0)
    k.bol((0, -2.8, 7.3), (6.6, 5.2, 4.6), OTTER)
    voet(k, W, OTTER, 2.8, 4.4, -2.8, 6.0)
    k.bol((0, -6.0, 5.8), (6.5, 3.4, 4.4), OTTER2)
    for s in (-1, 1):
        k.bol((s * 2.2, 2.2, 6.7), (2.8, 2.2, 1.8), OTTERBUIK, .5)
        k.bol((s * 5.6, 1.0, 3.4), (1.5, 1.6, 2.7), OTTERBUIK, .9, only=True)
        k.bol((s * 6.2, -2.8, 9.6), (1.1, .8, 1.0), OTTER2, .4).bol((s * 6.4, -2.15, 9.6), (.65, .4, .6), "#e8a58c", .2)
    gang(k, W, H, rond=.45, col=MOND)
    k.bol((0, 4.1, 8.0), (1.2, .8, .8), ZWART, .15)
    k.bol((-.4, 4.72, 8.35), (.3, .12, .16), "#8b8f95", .05, only=True)
    print("MEET otter oog", [round(k.voor(s * 2.6, 9.2), 2) for s in (-1, 1)])

    def rest(p):
        for s in (-1, 1):
            for i in range(4):
                p.pipe([(s * 3.4, 3.6, 7.1 - .4 * i), (s * 6.4, 5.0, 7.9 - .75 * i), (s * 9.2, 4.6, 7.9 - 1.15 * i)], .05, "verf", WIT, 8)
        q = Part()                                         # diving goggles, pushed up
        for s in (-1, 1):
            q.pipe([(s * 1.45 + math.cos(a) * 1.25, 0, math.sin(a) * .95) for a in np.linspace(0, 2 * PI, 30)[:-1]], .24, "gloss", "#ff5a36", 10, True)
            q.ball((s * 1.45, 0, 0), (1.15, .3, .88), "gloss", "#7fd0ea", 24, 14)
        p.put(q, [(0, 1.0, 11.15)], R=rotx(.55))
        a = np.linspace(-.05, 1.05, 24) * PI
        p.pipe(np.column_stack([np.cos(a) * 6.0, .75 - 3.4 * np.sin(a) * 0 - 2.6 * np.abs(np.cos(a)) ** 2, 8.8 + 2.35 * np.sin(a)]), .20, "gloss", "#ff5a36", 8)
        p.pipe([(6.7, -1.0, 7.6), (7.2, -.8, 10.4), (7.1, -.9, 13.6)], .28, "gloss", "#ffd21f", 12)       # and the snorkel
        p.pipe([(7.1, -.9, 13.2), (7.1, -.9, 13.9)], .34, "gloss", "#ff5a36", 12)
    return klaar(k, mat="vacht", ruw=0., shine=.35, extra=rest)


def otterstaart():
    W, H = SMAL
    k = Klei(1.1)
    k.bol((0, 0, 4.3), (7.5, 5.4, 4.7), OTTER)
    voet(k, W, OTTER, 2.5, 4.6, 0, 4.6)
    k.buis([(0, -1.0, 7.0), (0, -4.6, 9.0), (1.0, -7.4, 11.8), (3.4, -8.0, 14.2), (6.2, -7.4, 14.0), (7.0, -7.0, 12.2)], [3.2, 2.3, 1.75, 1.3, .9, .3], OTTER2, .9)
    gang(k, W, H, rond=.6)
    return klaar(k, mat="vacht", ruw=0., shine=.35)


# ------------------------------------------------------------------ the crocodile of the red hills: a cowboy hat, and teeth that are quite blunt
def krokkop():
    W, H = BREED
    k = Klei(1.0)
    k.bol((0, -4.0, 7.4), (9.6, 5.6, 4.6), KROK)
    voet(k, W, KROK, 2.9, 5.2, -4.0, 6.0)
    lijst(k, W - .1, H - .1, -1.5, 13.5, 1.5, 1.9, KROK, .7, smal=.16)
    lijst(k, W + .15, H, -1.5, 12.8, .95, 1.0, KROKBUIK, .3, smal=.13, tot=1.0)                # the lower jaw: two rims on the water
    for s in (-1, 1):
        k.bol((s * 3.6, -.8, 10.9), (2.3, 2.2, 2.2), KROK, .6)                           # brows
        k.bol((s * 1.75, 11.9, H + 2.0), (1.15, 1.2, .95), KROK, .4)
        k.bol((s * 1.85, 12.9, H + 2.35), (.42, .5, .36), ZWART, .1, cut=True)
        k.bol((s * 8.6, 0, 5.4), (1.6, 1.8, 1.2), "#8fcf5a", .6, only=True)
    rng = np.random.default_rng(4)
    for y in np.arange(1.2, 11., 1.35):
        for x in (-4.2, -2.1, 0, 2.1, 4.2):
            x_ = x * (1 - .012 * y) + rng.uniform(-.15, .15)
            k.bol((x_, y, H + 1.85 - .055 * x_ * x_), (.55, .5, .36), KROK2, .2)
    gang(k, W, H, y1=30., rond=.4, col=MOND)
    print("MEET krok oog", [round(k.voor(s * 3.6, 11.3), 2) for s in (-1, 1)])

    def rest(p):
        n = 2.6
        for s in (-1, 1):                                  # rounded teeth along the edge, all of them well above the water
            for j, y in enumerate(np.linspace(2.0, 11.6, 7)):
                t = ((y + 1.5) / 15.) ** 2 * .16
                for z in (H - .15,):
                    a = .80
                    x = s * (W * a) / (1 + t)
                    top = H * (1 - a ** n) ** (1 / n)
                    p.lathe([(.001, -1.05), (.2, -.98), (.36, -.7), (.46, -.2), (.5, .4)], "gloss", "#fffbe8", 16, (x, y, top + .15))
        for x in (-4.3, -1.5, 1.5, 4.3):
            p.lathe([(.001, -1.0), (.2, -.93), (.38, -.6), (.48, -.1), (.52, .5)], "gloss", "#fffbe8", 16, (x / 1.15, 12.6, H - .1 - .012 * x * x))
        q = Part()                                         # the hat of a cowboy
        a = np.linspace(0, 2 * PI, 61)
        r = np.linspace(0, 1, 9)
        A, R_ = np.meshgrid(a, r, indexing="ij")
        rr = 3.2 + 2.7 * R_
        z = 1.15 * R_ ** 2 * np.cos(A) ** 2 - .35 * R_ ** 1.5 * np.sin(A) ** 2
        S = np.stack([rr * np.cos(A), rr * np.sin(A) * np.where(np.sin(A) > 0, .92, 1.0), z], 2)          # in front it ends before the eyes
        q.sheet(S + [0, 0, .1], "klei", rgb("#b87a3e"), None, True, flip=True)
        q.sheet(S - [0, 0, .1], "klei", rgb("#8f5a2a"), None, True, flip=False)
        q.pipe(S[:-1, -1], .14, "klei", rgb("#a56a32"), 8, True)
        b = Klei(.5)
        b.buis([(0, 0, -.2), (0, 0, 1.6), (0, 0, 3.2)], [3.25, 3.0, 2.2], "#b87a3e")
        b.buis([(0, -2.6, 5.5), (0, 0, 5.0), (0, 2.6, 5.5)], [1.0, .95, 1.0], None, .5, cut=True)
        b.af(q, .13, ruw=.02, kleur=.05)
        q.lathe([(3.34, .15), (3.42, .2), (3.36, .95), (3.28, 1.0)], "lint", "#d8322b", 44)
        q.ball((0, 3.45, .6), (.55, .14, .55), "goud", "#ffcf4a", 5 * 4, 10)
        p.put(q, [(.4, -5.2, 11.55)], R=rotx(-.05) @ roty(.10))
    return klaar(k, mat="schub", cel=.17, ruw=0., shine=.35, extra=rest)


def krokstaart():
    W, H = BREED
    k = Klei(1.1)
    k.bol((0, 0, 4.8), (10.6, 5.6, 4.8), KROK)
    voet(k, W, KROK, 2.7, 4.8, 0, 5.2)
    pad = [(0, -.5, 7.4), (-1.0, -6.0, 9.4), (-4.4, -10.4, 10.6), (-9.2, -12.0, 9.2), (-13.2, -10.2, 5.4), (-14.8, -7.4, 1.0)]
    k.buis(pad, [3.6, 2.9, 2.3, 1.75, 1.2, .4], KROK, .9)
    q = np.array(pad)
    for i in range(22):                                    # a comb of plates over its back and its tail
        t = i / 21 * 4.7
        j = min(4, int(t))
        a = q[j] + (q[j + 1] - q[j]) * (t - j)
        r = np.interp(t, range(6), [3.6, 2.9, 2.3, 1.75, 1.2, .4])
        h = 1.3 - .75 * i / 21
        k.buis([a + [0, 0, r * .85], a + [0, -.2, r + h]], [.62 * h, .10], KROK2, .2)
    for x in (-6, -3, 3, 6):
        for y in (-2.4, 0, 2.4):
            k.bol((x, y, 4.8 + 4.8 * math.sqrt(max(0, 1 - (x / 10.6) ** 2 - (y / 5.6) ** 2))), (.8, .75, .4), KROK2, .25)
    gang(k, W, H, rond=.6)
    return klaar(k, mat="schub", cel=.17, ruw=0., shine=.35)


# ------------------------------------------------------------------ the frog of the racers: a mouth from ear to ear, a helmet with goggles
def kikkerkop():
    W, H = BREED
    k = Klei(1.1)
    k.bol((0, -3.6, 6.4), (11.0, 5.8, 4.9), KIKKER)
    voet(k, W, KIKKER, 3.0, 5.0, -3.4, 5.6)
    lijst(k, W - .1, H - .1, 0., 3.4, 1.0, .8, KIKKERBUIK, .4)                             # its lips
    for s in (-1, 1):
        k.bol((s * 5.2, -1.6, 10.9), (2.75, 2.6, 2.75), KIKKER, .8)                       # the balls of its eyes
        k.bol((s * 1.0, 2.0, 8.6), (.22, .4, .28), "#2c6b18", .1, cut=True)
        k.bol((s * 9.2, 1.2, 5.0), (1.5, 1.5, 1.2), "#ff9d7a", .7, only=True)
    for x, y, z, r in ((-2.6, -4.6, 11.2, 1.0), (.4, -6.0, 10.9, 1.3), (2.6, -4.0, 11.2, .8), (8.8, -4.6, 8.4, 1.1), (-8.8, -4.4, 8.6, 1.2), (-10.2, -2.6, 5.4, .8), (10.2, -3.0, 5.2, .9)):
        k.bol((x, y, z), (r, r, r), KIKKER2, .25, only=True)
    gang(k, W, H, rond=.45, col=MOND)
    print("MEET kikker oog", [round(k.voor(s * 5.2, 11.2), 2) for s in (-1, 1)])

    def rest(p):
        q = Part()                                         # a white helmet with a red stripe, between its eyes
        b = np.linspace(0, PI / 2, 14)
        q.lathe([(2.9 * math.cos(t), 2.9 * math.sin(t) * .95) for t in b[:-1]] + [(.001, 2.9 * .95)], "gloss", WIT, 48)
        q.pipe([(0, 2.93 * math.cos(t), 2.93 * math.sin(t) * .95) for t in np.linspace(.02, PI - .02, 30)], .34, "gloss", "#e2251f", 10)
        q.pipe([(2.92 * math.cos(t), 2.92 * math.sin(t), .12) for t in np.linspace(0, 2 * PI, 44)[:-1]], .17, "gloss", ZWART, 10, True)
        for s in (-1, 1):
            q.ball((s * 1.12, 2.55, 1.15), (.95, .45, .7), "gloss", "#8fd8f0", 20, 12)
            q.pipe([(s * 1.12 + 1.0 * math.cos(t), 2.72 - .1 * abs(math.cos(t)), 1.15 + .76 * math.sin(t)) for t in np.linspace(0, 2 * PI, 26)[:-1]], .13, "gloss", "#e2251f", 8, True)
        p.put(q, [(0, -2.9, 10.55)], R=rotx(-.12))
    return klaar(k, cel=.17, ruw=0., shine=.75, extra=rest)


def kikkerstaart():
    """Its back and its long legs, folded, ready to jump."""
    W, H = BREED
    k = Klei(1.1)
    k.bol((0, 1.0, 4.9), (10.4, 6.0, 5.0), KIKKER)
    voet(k, W, KIKKER, 2.7, 4.8, .5, 5.2)
    for s in (-1, 1):
        k.buis([(s * 9.6, -2.0, 1.6), (s * 13.6, 3.0, 6.6), (s * 13.8, 3.6, 7.2)], [2.6, 2.2, 1.9], KIKKER, .7)
        k.buis([(s * 13.8, 3.6, 7.0), (s * 13.4, -1.0, 3.6), (s * 12.8, -5.4, .7)], [1.8, 1.5, 1.0], KIKKER2, .5)
        for a in (-.6, 0., .6):
            k.buis([(s * 12.8, -5.2, .5), (s * (12.8 + 3.4 * math.sin(a)), -5.2 - 3.6 * math.cos(a), -.3)], [.8, .42], KIKKERBUIK, .3)
            k.bol((s * (12.8 + 3.5 * math.sin(a)), -5.2 - 3.7 * math.cos(a), -.2), .62, KIKKERBUIK, .2)
    for x, y, z, r in ((-3.2, 0, 9.4, 1.3), (2.6, -1.8, 9.2, 1.1), (.2, 3.4, 9.0, 1.0), (6.6, 0, 8.2, 1.1), (-7.0, -1.4, 7.9, 1.0), (5.4, 3.6, 7.9, .8)):
        k.bol((x, y, z), r, KIKKER2, .25, only=True)
    gang(k, W, H, rond=.6)

    def nummer(p):                                         # it rides along in the race: number 1
        for s, yaw in ((-1, 0.),):
            q = Part()
            q.plate(circle(0, 0, 1.75, 40), (), .0, .10, "gloss", WIT)
            q.pipe([(1.75 * math.cos(t), 1.75 * math.sin(t), .08) for t in np.linspace(0, 2 * PI, 40)[:-1]], .10, "gloss", "#e2251f", 8, True)
            p.put(q, [(0, -4.35, 7.6)], R=rotx(PI / 2 - .62) @ rotz(PI))
            w = Part()
            words(w, "1", 0, .0, 0, 2.3, "#14181a", .1, "gloss", .3)
            p.put(w, [(0, -4.5, 7.7)], R=rotz(PI) @ rotx(-.0))
    return klaar(k, cel=.17, ruw=0., shine=.75, extra=nummer)


# ------------------------------------------------------------------ on the road: three metres of deck with the skin of the animal as its parapet
def dek(soort):
    p = Part()
    rng = np.random.default_rng(len(soort) * 7)
    X = 1.5
    huid_, donker, buik = dict(eend=(EEND, EEND2, SNAVEL), bever=(BEVER, BEVER2, BEVERBUIK), otter=(OTTER, OTTER2, OTTERBUIK), krok=(KROK, KROK2, KROKBUIK), kikker=(KIKKER, KIKKER2, KIKKERBUIK))[soort]
    p.box(-X, X, -RAND + .1, RAND - .1, -.36, -.02, "klei", rgb(buik, .2), 0)          # thin: he has to float under it with his camera
    for x in (-1.0, 0., 1.0):                              # ribs under it, for whoever floats by and looks up
        p.pipe([(x, y, -.33 - .05 * math.cos(y / RAND * PI / 2)) for y in np.linspace(-RAND + .3, RAND - .3, 14)], .10, "klei", rgb(tone(buik, .88), .2), 8)
    for s in (-1, 1):
        y = s * (RAND - .20)
        def rug(h, r, c, golf=0.):                         # the round top
            p.pipe([(x, y, h + golf * math.sin((x + X) / 3 * 2 * PI)) for x in np.linspace(-X, X, 13)], r, "klei", rgb(c, .4), 12, caps=False)
        if soort == "eend":                                # rows of feathers
            p.box(-X, X, y - .13, y + .13, -.55, 1.0, "klei", rgb(donker, .4), 0)
            for t in (-1, 1):
                for r, z in enumerate((-.24, .06, .36, .66, .94)):
                    for i in range(4):
                        x = -X + (i + (.5 if r % 2 else 0.)) * .75 + .1875
                        p.ball((x, y + t * (.13 + .012 * r), z), (.41, .075, .33), "klei", rgb((EEND, "#ffdb4a", "#ffc81a")[(i + r) % 3], .6), 16, 10)
            rug(1.05, .20, EEND)
        elif soort == "bever":                             # gnawed logs, one on another
            p.box(-X, X, y - .10, y + .10, -.50, .9, "klei", rgb(BEVER2, .1), 0)
            for r, z in enumerate((-.34, -.01, .32, .65, .97)):
                for t in (-1, 1):
                    k = r * .37 % 1.5
                    c = ("#a8713f", "#8f5c32", "#b98350")[(r + (t > 0)) % 3]
                    q = y + t * .10
                    p.cyl((-X, q, z), (X, q, z), .19, "stam", tone(c, 1.), 12, caps=False)
                    x = -1.1 + (r * 1.13 + (t > 0) * .8) % 2.4                                   # where he has gnawed
                    p.lathe([(.23, -.34), (.15, -.10), (.15, .10), (.23, .34)], "klei", rgb("#e9c48c", .1), 14, (0, 0, 0)) if False else None
                    p.ball((x, q + t * .10, z), (.26, .14, .16), "klei", rgb("#ecca94", .15), 12, 8)
        elif soort == "otter":                             # wet fur, a fish on every field
            p.box(-X, X, y - .14, y + .14, -.55, 1.0, "klei", rgb(OTTER, .4), 0)
            for t in (-1, 1):
                for i in range(15):
                    x = -X + .1 + i * .2
                    p.pipe([(x + .05 * math.sin(z * 5 + i), y + t * .14, z) for z in np.linspace(-.52, .95, 6)], .055, "klei", rgb(OTTER2 if i % 3 else OTTER, .5), 6)
                f = y + t * .22
                p.ball((-.08, f, .34), (.56, .10, .27), "gloss", "#6fc3dc", 22, 12)
                p.ball((-.16, f + t * .015, .26), (.44, .10, .17), "gloss", "#eaf7fb", 18, 10)
                for z, a in ((.56, .5), (.14, -.5)):
                    p.ball((.62, f, z), (.24, .05, .13), "gloss", "#4aa6c6", 12, 8)
                p.ball((-.40, f + t * .085, .42), (.07, .05, .07), "gloss", ZWART, 10, 7)
            rug(1.02, .21, OTTER2, .05)
        elif soort == "krok":                              # scales, and a comb on top
            p.box(-X, X, y - .13, y + .13, -.55, 1.0, "klei", rgb(KROK, .4), 0)
            for t in (-1, 1):
                for r, z in enumerate((-.36, .0, .36, .72)):
                    for i in range(5):
                        x = -X + .3 + i * .6
                        p.ball((x, y + t * .13, z), (.27, .09, .175), "klei", rgb((KROK, KROK2, "#66b04a")[(i * 2 + r) % 3], .5), 12, 8)
            rug(1.0, .18, KROK)
            for i in range(3):
                x = -1. + i
                p.lathe([(.26, 0), (.20, .16), (.10, .30), (.001, .36)], "klei", rgb(KROK2, .4), 10, (x, y, 1.08))
        else:                                              # smooth and green with spots
            p.box(-X, X, y - .14, y + .14, -.55, 1.0, "klei", rgb(KIKKER, .75), 0)
            for t in (-1, 1):
                for x, z, r in ((-1.05, .55, .30), (-.25, .1, .22), (.55, .62, .34), (1.1, -.1, .26), (-.7, -.28, .24), (.4, -.36, .18)):
                    p.ball((x, y + t * .13, z), (r, .055, r * .9), "klei", rgb(KIKKER2 if r < .3 else "#e8e04a", .8), 16, 8)
            rug(1.0, .24, KIKKERBUIK)
        p.box(-X, X, s * (RAND - .62) if s > 0 else -RAND + .34, RAND - .34 if s > 0 else -(RAND - .62), -.02, .07, "steenrond", "#cfc6b4", .02)       # a kerb
    return p


def poot(soort):
    """A leg under the deck: one metre of it, made longer in the game; its top at 0, down to -1."""
    c = dict(eend=SNAVEL, bever=BEVER2, otter=OTTER2, krok=KROK, kikker=KIKKER)[soort]
    p = Part()
    p.lathe([(.72, -1.02), (.66, -.8), (.64, -.5), (.68, -.2), (.80, .05)], "klei", rgb(c, .4), 26)
    return p


def voetje(soort):
    """Its foot on the ground, the toes upstream (-x). The sole at 0."""
    c, c2 = dict(eend=(SNAVEL, "#e8620c"), bever=(BEVER2, "#4a2a16"), otter=(OTTER2, "#3f322b"), krok=(KROK, WIT), kikker=(KIKKER, KIKKERBUIK))[soort]
    k = Klei(.35)
    k.buis([(0, 0, 2.2), (0, 0, 1.0), (-.2, 0, .3)], [.70, .74, .9], c)
    k.bol((0, 0, -.9), (1.1, 1.0, 1.1), c)
    for a in (-.62, 0., .62):
        e = (-.3 - 2.2 * math.cos(a), 2.2 * math.sin(a), .16)
        k.buis([(-.2, 0, .34), e], [.62, .34], c, .3)
        if soort in ("krok", "kikker"):
            k.bol((e[0] - .2, e[1] * 1.08, .2), (.34, .34, .3) if soort == "kikker" else (.42, .2, .2), c2, .12)
    if soort in ("eend", "kikker", "otter", "bever"):       # webs
        def f(P):
            r = np.hypot(P[..., 0] + .3, P[..., 1])
            h = np.abs(np.arctan2(P[..., 1], -(P[..., 0] + .3)))
            return np.maximum(np.maximum(r - 1.95 + .25 * np.cos(h * 10.), np.abs(P[..., 2] - .10) - .10), (h - .66) * r)
        k.vorm(f, [-2.4, -1.5, -.05], [0., 1.5, .25], c2, .12)
    p = Part()
    k.af(p, .07, ruw=.015, grof=.5, kleur=.06, shine=.4)
    return p


# ------------------------------------------------------------------ the five swimmers in their rings (they also sit on the posts of the bridges)
def zwemmer(soort):
    """A little animal in a swimming ring, 1.2 m high; it looks along +x. The water at z = 0."""
    p = Part()
    ring = dict(eend="#2f7fe0", bever="#e2251f", otter="#ff8a1f", krok="#f26bb0", kikker="#8a4fe0")[soort]
    a = np.linspace(0, 2 * PI, 41)
    b = np.linspace(0, 2 * PI, 15)
    A, B_ = np.meshgrid(a, b, indexing="ij")
    S = np.stack([(.56 + .22 * np.cos(B_)) * np.cos(A), (.56 + .22 * np.cos(B_)) * np.sin(A), .08 + .22 * np.sin(B_)], 2)
    C = np.ones((40, 14, 4))
    streep = (np.arange(40) // 5) % 2 == 0
    C[streep, :, :3], C[~streep, :, :3] = rgb(ring)[:3], rgb(WIT)[:3]
    p.sheet(S, "gloss", C.astype(F), None, True)
    c, c2, buik = dict(eend=(EEND, SNAVEL, "#ffe88a"), bever=(BEVER, BEVER2, BEVERBUIK), otter=(OTTER, OTTER2, OTTERBUIK), krok=(KROK, KROK2, KROKBUIK), kikker=(KIKKER, KIKKER2, KIKKERBUIK))[soort]
    k = Klei(.10)
    k.bol((0, 0, .22), (.40, .38, .46), c).bol((.17, 0, .26), (.27, .27, .34), buik, .1)
    k.bol((.05, 0, .88), (.36, .36, .33), c)
    for s in (-1, 1):
        if soort == "eend":
            k.buis([(.08, s * .33, .50), (-.10, s * .50, .52), (-.30, s * .58, .68)], [.15, .14, .04], EEND2, .08)
        else:
            k.buis([(.05, s * .34, .46), (.16, s * .60, .42), (.30, s * .66, .33)], [.11, .09, .08], c, .08)       # paws on the ring
        if soort in ("bever", "otter"):
            k.bol((-.04, s * .27, 1.14), (.08, .11, .11), c2, .05).bol((.34, s * .10, .80), (.13, .14, .11), buik, .06)
        if soort in ("krok", "kikker"):
            k.bol((.10, s * .19, 1.15), (.15, .14, .15), c, .06)
    if soort == "eend":
        k.bol((.45, 0, .82), (.24, .19, .055), c2, .03).bol((.42, 0, .75), (.18, .15, .045), "#e8620c", .02)
        k.buis([(0, 0, 1.15), (-.08, 0, 1.30), (-.02, 0, 1.38)], [.08, .05, .02], EEND2, .04)
    elif soort == "krok":
        k.bol((.48, 0, .80), (.34, .20, .12), c, .08)
        for i in range(3):
            k.bol((-.22 - .06 * i, 0, 1.08 - .20 * i), (.09, .05, .10), c2, .03)
        for s in (-1, 1):
            k.bol((.72, s * .08, .90), .045, c2, .02)
    elif soort == "kikker":
        k.buis([(.28, -.26, .84), (.40, 0, .76), (.28, .26, .84)], [.022, .03, .022], "#2c6b18", .02, cut=True)
    else:
        k.bol((.46, 0, .86), (.065, .085, .06), ZWART, .02)
    k.af(p, .032, ruw=.003, grof=.3, kleur=.04, shine=.5)
    oogz, oogx, oogy = (1.17, .225, .19) if soort in ("krok", "kikker") else (.96, .315, .15)
    for s in (-1, 1):
        p.ball((oogx, s * oogy, oogz), (.055, .085, .095), "gloss", "#fffdf6", 14, 9)
        p.ball((oogx + .038, s * oogy * .96, oogz), (.03, .05, .058), "gloss", ZWART, 12, 8)
        p.ball((oogx + .064, s * oogy * .96 + .018, oogz + .022), (.01, .016, .018), "gloss", "#ffffff", 8, 6)
    if soort == "bever":
        p.box(.42, .46, -.055, .055, .64, .74, "gloss", "#fff6d8", .01)
    return p


def zuil(soort):
    """The post at the head of a bridge on which its little one sits in its ring; top at 2.0, foot well into the ground."""
    c, c2 = dict(eend=(SNAVEL, EEND), bever=("#8f5c32", "#e9c48c"), otter=("#4aa6c6", WIT), krok=("#c7683a", KROK), kikker=("#e2251f", WIT))[soort]
    p = Part()
    p.lathe([(.78, -5.0), (.78, .2), (.66, .34), (.56, .6), (.54, 1.45), (.66, 1.66), (.90, 1.78), (.94, 1.92), (.88, 2.0), (.001, 2.0)], "verf", c, 32)
    p.lathe([(.565, .85), (.60, .88), (.60, 1.18), (.565, 1.21)], "verf", c2, 32)
    return p


def vlaggenlijn():
    """Flags along a line, 10 m from its middle: hangs over the way out as the finish."""
    p = Part()
    x = np.linspace(-5, 5, 21)
    z = -.9 + .036 * x * x
    p.pipe(np.column_stack([x, 0 * x, z]), .03, "touw", WHITE, 6)
    for i in range(20):
        u, h = (x[i] + x[i + 1]) / 2, (z[i] + z[i + 1]) / 2
        p.sheet(np.array([[[u - .21, 0, h], [u + .21, 0, h]], [[u - .02, .03, h - .55], [u + .02, .03, h - .55]]]), "vlagdoek", rgb(("#e2251f", "#ffd21f", "#2f7fe0", "#58c22f", "#ffffff")[i % 5]),
                np.array([[[0, 0], [0, 1]], [[.4, 0], [.4, 1]]], float), False, two=True)           # the wind takes hold with U: none at the line, a little at the tip
    return dwars(p)


DIEREN = ("eend", "bever", "otter", "krok", "kikker")
def vlagpaal():
    """One of the two poles of the finish, on the bank; the line hangs at 5.4."""
    p = Part()
    for i in range(10):
        z = -.2 + i * .58
        p.lathe([(.11, z), (.11, z + .58)], "gloss", "#e2251f" if i % 2 else WIT, 16)
    p.lathe([(.13, -4.2), (.13, .1)], "gloss", ZWART, 12)
    p.lathe([(.38, -.1), (.38, .12), (.16, .3)], "gloss", "#e2251f", 20)
    p.ball((0, 0, 5.75), .24, "goud", "#ffcf4a", 18, 12)
    return p


DELEN = dict(RivEendKop=eendkop, RivEendStaart=eendstaart, RivBeverKop=beverkop, RivBeverStaart=beverstaart, RivOtterKop=otterkop, RivOtterStaart=otterstaart, RivKrokKop=krokkop, RivKrokStaart=krokstaart,
             RivKikkerKop=kikkerkop, RivKikkerStaart=kikkerstaart, RivVlaggen=vlaggenlijn, RivVlagPaal=vlagpaal,
             OoglidGeel=lambda: ooglid("#ffbe14"), OoglidBruin=lambda: ooglid(BEVER2), OoglidGrijs=lambda: ooglid(OTTER2), OoglidKrok=lambda: ooglid(KROK2), OoglidKikker=lambda: ooglid(KIKKER2))
for d in DIEREN:
    D = d.capitalize()
    DELEN.update({"DekRiv" + D: lambda d=d: dek(d), "RivPoot" + D: lambda d=d: poot(d), "RivVoet" + D: lambda d=d: voetje(d), "RivZwem" + D: lambda d=d: zwemmer(d), "RivZuil" + D: lambda d=d: zuil(d)})
LOOSE = ("RivVlaggen", "OoglidGeel", "OoglidBruin", "OoglidGrijs", "OoglidKrok", "OoglidKikker")


# ------------------------------------------------------------------ only for photographs: the head with its eyes, as the game puts them there (IslandBruggenRivier.inl)
OGEN = dict(eend=((2.75, 9.9), 1.05), bever=((2.7, 10.1), .95), otter=((2.6, 9.2), .95), krok=((3.6, 11.3), 1.35), kikker=((5.2, 11.2), 1.9))


def toon(soort):
    p = globals()[soort + "kop"]()
    (x, z), r = OGEN[soort]
    P = np.concatenate([c[0][np.unique(c[1])] for c in p.mats["klei"]])
    for s in (-1, 1):                                      # road axes: he comes from x-, y to his right
        near = P[(P[:, 0] < 0) & (np.abs(P[:, 1] - s * x) < .35) & (np.abs(P[:, 2] - z) < .35)]
        print("MEET oog %s %.2f" % (soort, near[:, 0].min() + r * .45), flush=True)
        p.put(oog(), [(near[:, 0].min() + r * .45, s * x, z)], yaw=PI, scale=[[r, r, r]])
    return p


SCHETS = tuple("RivToon" + d.capitalize() for d in DIEREN)
DELEN.update({"RivToon" + d.capitalize(): lambda d=d: toon(d) for d in DIEREN})
