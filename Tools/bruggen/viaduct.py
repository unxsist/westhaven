"""The mountain viaducts: stone arches with snow on them, each with somebody who lives there. Owls and a squirrel in the giant forest, a snowman as high
as the gorge, ice that sings, a gallery against avalanches, shields along the fjord, giants of stone who carry the road, a wooden trestle with a mine cart.
Road axes: x along the road, y to its right, z = 0 the deck. Measures as in IslandBruggenViaduct.inl."""
from basis import *

BREED, SMAL = 7.9, 6.4                                          # half the deck of the pass roads, and of the fjord and gold roads
SNEEUW, GRANIET, WARM, GRIJS = "#f3f7fb", "#b4b6b8", "#b7a68c", "#a3a69f"
HOUT, HOUT2, DONKER, ROOD, WIT, GOUD_ = "#a8683a", "#8a5634", "#54331f", "#c23a2c", "#f4f3ee", "#ffffff"
IJS = "#dff3fb"


def sneeuwrol(p, x0, x1, y, z, r, h, seed, n=14):
    """A roll of snow along the road, swelling and shrinking."""
    rng = np.random.default_rng(seed)
    x = np.linspace(x0, x1, n + 1)
    w = 1 + .28 * np.sin((x - x0) / (x1 - x0) * 2 * PI + 1.) * np.sin((x - x0) / (x1 - x0) * PI) + np.r_[0, rng.uniform(-.12, .12, n - 1), 0]
    a = np.linspace(0, PI, 9)
    P = np.stack([np.stack([np.full(9, x[i]), y + np.cos(a) * r * w[i], z + np.sin(a) * h * w[i]], 1) for i in range(n + 1)])
    p.sheet(P, "sneeuw", SNEEUW, None, True, flip=True)
    return p


def dekstaal(rand, kleur="#3f7fb5"):
    """Three metres of a thin deck where a train passes close under it: a steel plate between two riveted girders that stand up beside the road.
    .48 deep; the girders carry snow. Painted: the front of a train on every second field, so that he knows what goes by down there."""
    p = Part()
    X = 1.5
    p.box(-X, X, -rand + .1, rand - .1, -.40, -.02, "staal", "#59636b", 0)
    for s in (-1, 1):
        y = s * (rand - .16)
        p.box(-X, X, y - .04, y + .04, -.44, 1.14, "verf", kleur, 0)
        for z0, z1 in ((-.48, -.40), (1.10, 1.19)):
            p.box(-X, X, y - .21, y + .21, z0, z1, "verf", kleur, .02)
        for x in (-X + .02, 0.):
            for t in (-1, 1):
                p.box(x - .035 + .02, x + .035 + .02, min(y, y + t * .18), max(y, y + t * .18), -.40, 1.10, "verf", kleur, .01)
        n = np.arange(12) * .25 - X + .125
        for z in (-.30, 1.02):
            for t in (-1, 1):
                for x in n:
                    p.ball((x, y + t * .045, z), (.032, .018, .032), "verf", "#6ea6d2", 7, 5)
        for t in (-1, 1):                                       # the little train, white and red
            u = y + t * .062
            p.box(.42, 1.12, min(y, u), max(y, u), .30, .78, "verf", ROOD, .04)
            p.box(.50, 1.04, min(y, u + t * .02), max(y, u + t * .02), .50, .70, "verf", WIT, .02)
            for x in (.56, .98):
                p.ball((x, u, .38), (.055, .03, .055), "goud", GOUD_, 9, 6)
        sneeuwrol(p, -X, X, y, 1.17, .21, .13, 12 + s)
    return p


def ijspegels(p, pts, seed, lo=.35, hi=1.5, r=.075):
    """Icicles hanging from these places."""
    rng = np.random.default_rng(seed)
    pts = np.asarray(pts, float)
    l = lo + (hi - lo) * rng.random(len(pts)) ** 2.2
    for q, h in zip(pts, l):
        d = r * (.6 + .5 * h / hi) * rng.uniform(.8, 1.2)
        p.lathe([(.001, -h), (d * .42, -h * .72), (d * .8, -h * .3), (d, .04)], "ijs", IJS, 7, tuple(q))
    return p


def dek(rand, steen, soort):
    """Three metres of deck, from its middle. soort: snow, ice, wood, shield, moss."""
    p = Part()
    rng = np.random.default_rng(len(soort) + int(rand * 10))
    X = 1.5
    p.box(-X, X, -rand + .1, rand - .1, -.95, -.02, "steenblok", steen, 0)
    for s in (-1, 1):
        p.box(-X, X, s * (rand - .45) if s > 0 else -rand - .22, rand + .22 if s > 0 else -(rand - .45), -.34, .06, "steenrond", steen, .03)       # cornice
        for i in range(4):
            x = -X + .375 + i * .75
            p.boxes([[x - .16, x + .16, min(s * (rand - .1), s * (rand + .16)), max(s * (rand - .1), s * (rand + .16)), -.72, -.34]], "steenrond", steen, .03)
        y = s * (rand - .16)
        if soort in ("sneeuw", "ijs", "schild", "mos"):
            p.box(-X, X, y - .20, y + .20, .05, .52, "steenblok", steen, .02)
            p.box(-X, X, y - .26, y + .26, .50, .62, "steenrond", steen, .02)
        if soort == "sneeuw":
            p.box(-.24, .24, y - .24, y + .24, .5, 1.22, "steenrond", steen, .05)
            for z in (.86, 1.10):
                p.cyl((-X, y, z), (X, y, z), .042, "verf", ROOD, 10, caps=False)
            sneeuwrol(p, -X, X, y - s * .02, .60, .24, .13, 3 + s)
            p.ball((0, y, 1.2), (.34, .34, .20), "sneeuw", SNEEUW, 14, 8)
            sneeuwrol(p, -X, X, y - s * .42, .03, .40, .30, 8 + s)
            ijspegels(p, [(x, s * (rand + .2), -.34) for x in rng.uniform(-X, X, 8)], 5 + s, .15, .9, .05)
        elif soort == "ijs":
            for i in range(3):                              # blocks of ice with light in them
                x = -X + .5 + i * 1.
                p.box(x - .46, x + .46, y - .19, y + .19, .60, 1.12 + .10 * ((i + (s > 0)) % 2), "ijs", IJS, .05)
            p.box(-X + .05, X - .05, y - .05, y + .05, .64, .70, "straal", rgb("#8fdcff", .8), 0)
            sneeuwrol(p, -X, X, y - s * .42, .03, .38, .26, 18 + s)
            ijspegels(p, [(x, s * (rand + .2), -.34) for x in rng.uniform(-X, X, 14)], 25 + s, .3, 2.2, .07)
        elif soort == "schild":
            p.box(-X, X, y - .09, y + .09, .98, 1.14, "plankdonker", HOUT2, .03)
            p.box(-.13, .13, y - .13, y + .13, .55, 1.24, "plankdonker", DONKER, .03)
        elif soort == "mos":
            p.box(-.3, .3, y - .28, y + .28, .5, 1.1, "steenrond", steen, .06)
            p.cyl((-X, y, .98), (X, y, .98), .05, "touw", WHITE, 8, caps=False)
            for x in rng.uniform(-1.3, 1.3, 5):
                p.ball((x, y + rng.uniform(-.1, .1), .62), (rng.uniform(.15, .3), .16, .05), "mos", WHITE, 10, 6)
        elif soort == "hout":
            p.box(-.17, .17, y - .17, y + .17, .0, 1.28, "plankdonker", HOUT2, .03)
            for z, d in ((.52, .10), (1.02, .12)):
                p.cyl((-X, y, z), (X, y, z), d, "plankdonker", HOUT, 10, caps=False)
            p.lathe([(.24, 0), (.21, .08), (.001, .22)], "plankdonker", DONKER, 4, (0, y, 1.26), turn=(PI / 4, PI / 4 + 2 * PI))
    return p


def boog(S, rand, steen, ijs, seed):
    """One bay of S metres, from its middle: the wall with a round opening, the stones round it, the ledge on which it rests. Below the ledge stands the pier."""
    p = Part()
    dikte = 1.3 if S < 15 else 1.7
    half, diep = S / 2 - dikte, rand - 1.05
    hoog = half                                             # a round arch
    aanzet = -1.75 - hoog
    n = 28
    a = np.linspace(PI, 0, n + 1)
    boogje = np.stack([np.cos(a) * half, aanzet + np.sin(a) * hoog], 1)
    H = S / 2 + .05
    buiten = np.vstack([[(-H, -.9), (-H, aanzet - .8), (-half, aanzet - .8)], boogje, [(half, aanzet - .8), (H, aanzet - .8), (H, -.9)]])
    upright(p, buiten[::-1], (), diep, 2 * diep, "steenblok", steen)
    m = 17 if S < 15 else 25                                # the stones of the arch, on both faces
    for f in (-1, 1):
        for i in range(m):
            t = PI * (i + .5) / m
            d = PI / m * .47
            r0, r1 = half - .06, half + (.78 if i != m // 2 else 1.05)
            q = np.array([(math.cos(t - d) * r0, math.sin(t - d) * r0), (math.cos(t - d) * r1, math.sin(t - d) * r1), (math.cos(t + d) * r1, math.sin(t + d) * r1), (math.cos(t + d) * r0, math.sin(t + d) * r0)])
            q[:, 1] += aanzet
            upright(p, q, (), f * (diep + .10) if f > 0 else -diep + .02, .12, "steenrond", tone(steen, .92 + .16 * ((i * 7) % 3) / 2))
        if ijs:
            t = np.linspace(.35, PI - .35, 22 if S > 15 else 13)
            ijspegels(p, np.stack([np.cos(t) * half, np.full(len(t), f * (diep + .04)), aanzet + np.sin(t) * hoog + .02], 1), seed + f, .3, 2.1 if ijs > 1 else 1.3, .08)
    for s in (-1, 1):
        x0, x1 = sorted((s * (half - .14), s * H))
        p.box(x0, x1, -diep - .16, diep + .16, aanzet - .80, aanzet - .38, "steenrond", steen, .03)
        if ijs:
            for f in (-1, 1):
                p.ball(((x0 + x1) / 2, f * (diep + .10), aanzet - .38), (dikte * .55, .22, .12), "sneeuw", SNEEUW, 14, 6)
    return p


def pijler(S, rand, steen):
    """The pier below the ledge, one metre long: 1.5 times as wide at the ground."""
    p = Part()
    dikte = 1.3 if S < 15 else 1.7
    diep = rand - 1.05
    loft(p, [vierkant(0, 0, -1., dikte * 1.65, diep * 1.18), vierkant(0, 0, 0, dikte - .06, diep - .04)], "steenblok", steen)
    return p


def bruggenhoofd(rand, steen, sneeuw):
    """The post at both ends of the railing: a square tower with a lantern on top."""
    p = Part()
    p.box(-.9, .9, -.9, .9, -8., 2.1, "steenblok", steen, .06)
    p.box(-1.05, 1.05, -1.05, 1.05, 2.05, 2.35, "steenrond", steen, .05)
    p.box(-.60, .60, -.60, .60, 2.35, 2.55, "steenrond", steen, .04)
    for s in (-1, 1):
        for t in (-1, 1):
            p.box(s * .42 - .05, s * .42 + .05, t * .42 - .05, t * .42 + .05, 2.55, 3.5, "staal", "#3c3f42", .01)
    p.box(-.36, .36, -.36, .36, 2.6, 3.4, "straal", rgb("#ffc979", .75), .04)
    schilddak(p, (0, 0, 3.5), .5, .5, .55, .16, .1, .06, "leien")
    if sneeuw:
        p.ball((0, 0, 4.0), (.55, .55, .28), "sneeuw", SNEEUW, 16, 8)
        p.ball((.1, .85, 2.35), (.9, .25, .16), "sneeuw", SNEEUW, 14, 6).ball((-.85, 0, 2.35), (.25, .9, .15), "sneeuw", SNEEUW, 14, 6)
    return p


# ---------------------------------------------------------------- the giant forest
def uil():
    """The body of a great owl carved from a trunk, on its stump; the head (UilKop) sits on it. It looks along +x."""
    p = Part()
    p.lathe([(1.35, -2.), (1.25, .3), (1.05, .9), (1.12, 1.1), (.001, 1.12)], "plankdonker", HOUT2, 20)
    k = Klei(.22)
    B, L = "#8b5e38", "#d9b27a"
    k.bol((0, 0, 2.55), (.98, 1.05, 1.5), B)
    k.bol((.42, 0, 2.45), (.66, .74, 1.15), L, .12)
    for s in (-1, 1):
        k.bol((-.12, s * .98, 2.5), (.62, .30, 1.25), "#6d4526", .10, R=draai(0, 8, s * 9))
        k.bol((.55, s * .42, 1.18), (.38, .22, .16), "#e0a63a", .08)
    xs = np.arange(1.8, .2, -.01)
    veren = []
    for r in range(6):                                      # rows of feathers cut into its breast, like tiles on a roof
        for j in range(-3, 4):
            z = 1.62 + r * .28
            y = (j + (.5 if r % 2 else 0)) * .25
            if abs(y) < .66 - .10 * abs(r - 2.5):
                d = k.veld(np.stack([xs, np.full(len(xs), y), np.full(len(xs), z)], 1))
                i = np.nonzero(d < 0)[0]
                if len(i):
                    veren.append((xs[i[0]] - .02, y, z))
    for x, y, z in veren:
        k.bol((x, y, z), (.055, .115, .15), "#a9743f", .025)
    k.af(p, .055, ruw=.006, grof=.4)
    return p


def uilkop():
    """Its head: two great eyes that shine at night, tufts and a beak. The neck at the origin."""
    p = Part()
    k = Klei(.18)
    B, L = "#8b5e38", "#d9b27a"
    k.bol((0, 0, .55), (.92, 1.12, .82), B)
    for s in (-1, 1):
        k.bol((.55, s * .46, .62), (.42, .50, .50), L, .10)
        k.buis([(.25, s * .62, 1.15), (.05, s * .92, 1.62)], [.24, .06], "#6d4526", .12)
    k.af(p, .055, ruw=.006, grof=.4)
    for s in (-1, 1):
        q = Part()
        q.lathe([(.36, 0), (.36, .10), (.28, .15), (.001, .16)], "straal", rgb("#ffb52e", .55), 28)
        q.lathe([(.19, .15), (.17, .20), (.001, .23)], "gloss", "#17120d", 24)
        q.ball((.06, .07, .22), .05, "straal", rgb("#ffffff", .5), 10, 6)
        p.put(q, [(.86, s * .46, .64)], R=np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float))
    p.lathe([(.16, 0), (.12, .14), (.001, .34)], "gloss", "#e0a63a", 10, (1.02, 0, .48))
    return p


def eekhoorn():
    """A red squirrel in full stretch, nose towards +x, 0.9 m with its tail: it runs along the railing."""
    p = Part()
    k = Klei(.05)
    R, L = "#b9502a", "#f3dfc2"
    k.bol((0, 0, .20), (.24, .12, .13), R)
    k.bol((.24, 0, .27), (.13, .10, .11), R)
    k.bol((.34, 0, .25), (.07, .05, .05), R)
    k.bol((.05, 0, .12), (.20, .08, .07), L, .03)
    for s in (-1, 1):
        k.buis([(.18, s * .07, .16), (.33, s * .08, .04)], [.045, .03], R)
        k.buis([(-.16, s * .08, .18), (-.32, s * .09, .05)], [.07, .035], R)
        k.buis([(.22, s * .06, .36), (.20, s * .08, .47)], [.035, .010], "#8f3a1c")
    k.buis([(-.20, 0, .22), (-.42, 0, .34), (-.62, 0, .42), (-.78, 0, .36)], [.06, .12, .14, .05], "#c9622f")
    k.af(p, .018, ruw=.004, grof=.1)
    for s in (-1, 1):
        p.ball((.32, s * .075, .30), .022, "gloss", "#14100c", 10, 6)
    p.ball((.405, 0, .255), .018, "gloss", "#14100c", 8, 6)
    return p


# ---------------------------------------------------------------- the snow
def sneeuwreus():
    """The body of the snowman that stands in the gorge: his neck at the origin, looking along +x, 86 metres down to his feet. Buttons as big as cars."""
    p = Part()
    k = Klei(3.)
    k.bol((0, 0, -15.5), (17., 18., 16.), SNEEUW)
    k.bol((0, 0, -56.), (28., 30., 30.), SNEEUW)
    k.bol((0, 0, -88.), (31., 33., 14.), SNEEUW, 8.)
    k.af(p, 1.25, mat="sneeuw", ruw=.35, grof=6., kleur=.03)
    for z in (-9., -16.5, -24.):
        x = 17. * math.sqrt(max(0., 1 - ((z + 15.5) / 16.) ** 2)) + .3
        q = Part()
        q.lathe([(1.55, -.5), (1.6, .3), (1.3, .62), (.9, .5), (.001, .5)], "gloss", "#2b2f36", 28)
        p.put(q, [(x, 0, z)], R=np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float))
    # the scarf: two turns of wool and an end that hangs down
    a = np.arange(48) / 48 * 2 * PI
    for i, c in enumerate(("#d8322b", "#f6f2e8", "#d8322b")):
        p.pipe(np.stack([np.cos(a) * (9.6 + .3 * i), np.sin(a) * (10.2 + .3 * i), -1.3 - i * 1.25 + .4 * np.sin(a * 2)], 1), .92, "verf", c, 12, True)
    for i in range(9):
        z = -4.4 - i * 1.5
        d = 17. * math.sqrt(max(.02, 1 - ((z + 15.5) / 16.) ** 2))
        p.box(max(9.4, d * .93) - .2, max(9.4, d * .93) + 1.0, 4.2, 7.4, z - .78, z + .78, "verf", ("#d8322b", "#f6f2e8")[i % 2], .2)
    return p


def sneeuwreuskop():
    """His head, the neck at the origin: a carrot of six metres, a smile of coal, cheeks. The eyes are the game's own."""
    p = Part()
    k = Klei(1.2)
    k.bol((0, 0, 8.6), (10.2, 10.6, 9.8), SNEEUW)
    k.af(p, .62, mat="sneeuw", ruw=.16, grof=3., kleur=.03)
    for s in (-1, 1):
        n = unit(np.array([8.1, s * 5.4, -2.2]) / np.array([10.2, 10.6, 9.8]) ** 2 * 100)
        g = Part()
        g.lathe([(1.75, -.30), (1.55, .10), (1.0, .24), (.001, .28)], "klei", "#ffc4bf", 26)
        t = unit(np.cross(n, [0, 0, 1.]))
        p.put(g, [(10.2 * .765, s * 10.6 * .505, 8.6 - 9.8 * .40)], R=np.stack([t, np.cross(n, t), n], 1))
    q = Part()
    q.lathe([(1.35, -1.), (1.25, .4), (.98, 2.4), (.62, 4.4), (.2, 6.0), (.001, 6.3)], "klei", "#f0852a", 26)
    p.put(q, [(9.7, 0, 8.8)], R=np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float))
    for i in range(7):
        t = (i - 3) / 3.
        y, z = t * 4.6, 4.3 + 1.7 * t * t
        x = 10.2 * math.sqrt(max(.05, 1 - (y / 10.6) ** 2 - ((z - 8.6) / 9.8) ** 2))
        p.ball((x, y, z), .62, "gloss", "#2b2f36", 14, 8)
    for s in (-1, 1):                                       # eyebrows of branches
        lat(p, (7.75, s * 2.2, 14.6), (6.6, s * 5.4, 14.2), .5, .5, "plankdonker", DONKER, (1, 0, 0), .1)
    return p


def sneeuwreusarm():
    """An arm of two tree trunks holding a high hat; its shoulder at the origin, the arm along +z. He lifts it when he greets."""
    p = Part()
    p.pipe([(0, 0, 0), (.6, 1.2, 9.), (.2, .8, 19.)], .85, "plankdonker", HOUT2, 12)
    for a, b in (((.4, 1., 14.), (1.8, 4.2, 18.4)), ((.3, .9, 17.), (-1.2, -2.0, 21.)), ((.2, .8, 19.), (.8, 2.4, 22.8)), ((.2, .8, 19.), (.2, -.8, 23.2))):
        p.pipe([a, b], .42, "plankdonker", HOUT2, 10)
    return p


def hoed():
    """The hat, on his head or in the air: its rim at the origin."""
    p = Part()
    p.lathe([(.001, -.2), (9.2, -.2), (9.6, .1), (9.4, .5), (6.5, .55), (6.3, 1.2), (6.1, 7.6), (6.4, 8.2), (6.0, 8.6), (.001, 8.7)], "verf", "#2c3138", 48)
    p.lathe([(6.36, .8), (6.42, 1.0), (6.36, 2.7), (6.26, 2.8)], "verf", "#d8322b", 48)
    p.ball((0, 0, 8.6), (5.9, 5.9, .9), "sneeuw", SNEEUW, 26, 8)
    p.lathe([(9.3, .48), (8.8, .78), (7.0, .9), (6.4, .62)], "sneeuw", SNEEUW, 44)
    return p


# ---------------------------------------------------------------- the ice
def mammoet():
    """A small mammoth asleep in a block of clear ice, standing beside the deck: he is smiling. Looks along +x."""
    p = Part()
    k = Klei(.28)
    B, D = "#8a5a37", "#5f3b22"
    k.bol((-.5, 0, 2.55), (2.0, 1.25, 1.35), B)
    k.bol((1.35, 0, 3.45), (1.0, .95, 1.05), B)
    k.bol((1.25, 0, 4.35), (.55, .55, .5), D)
    for s in (-1, 1):
        k.buis([(.55, s * .72, 2.1), (.65, s * .78, .35)], [.50, .44], B)
        k.buis([(-1.6, s * .70, 2.1), (-1.65, s * .74, .35)], [.52, .45], B)
        k.bol((1.05, s * 1.02, 3.35), (.42, .14, .60), D, .1)
    k.buis([(2.1, 0, 3.2), (2.75, 0, 2.3), (2.95, 0, 1.3), (3.35, 0, .85), (3.7, 0, 1.15)], [.42, .32, .24, .19, .15], B)
    for i in range(7):
        k.buis([(-2.0 + i * .5, (-1) ** i * 1.05, 1.9), (-2.05 + i * .5, (-1) ** i * 1.12, 1.15)], [.26, .06], D, .12)
    k.af(p, .09, ruw=.03, grof=.35)
    for s in (-1, 1):
        a = np.linspace(0, 1, 9)
        p.pipe(np.stack([2.05 + 1.35 * np.sin(a * 2.0), s * (.45 + .45 * np.sin(a * PI)), 2.75 - 1.15 * a + 1.35 * a ** 3], 1), .12, "gloss", "#f7efdc", 10)
        p.pipe([(2.16, s * .42, 3.62), (2.24, s * .52, 3.55), (2.20, s * .64, 3.62)], .035, "gloss", "#2a1a10", 6)
    def punt(x, y, h, w, sx, sy):                           # a crystal of ice that leans
        k6 = np.arange(6) / 6 * 2 * PI + x
        ring = lambda z, f: np.stack([x + sx * z + np.cos(k6) * w * f, y + sy * z + np.sin(k6) * w * f, np.full(6, z)], 1)
        loft(p, [ring(-.6, .9), ring(h * .74, 1.), ring(h, .04)], "ijs", IJS)
    # he lies free in front, where the sun has melted the block; behind him and beside him it still stands
    for q in ((-1.8, -2.3, 5.6, 1.15, .02, .05), (.2, -2.6, 6.6, 1.25, .01, .06), (2.2, -2.4, 5.0, 1.05, .04, .05), (-3.4, -1.0, 4.4, 1.0, .06, .03), (-3.7, .9, 3.0, .8, .05, -.04), (3.9, -1.6, 3.4, .85, -.03, .06),
              (-2.9, 2.0, 1.6, .55, .03, -.10), (4.6, .2, 1.5, .5, -.08, .02), (.9, 1.9, .7, .42, .05, -.12), (-1.1, 2.1, .95, .45, -.06, -.12)):
        punt(*q)
    sneeuwrol(p, -3.9, 5., -2.1, -.3, .8, .7, 7)
    p.box(-2.4, 2.4, -1.2, 1.2, .0, .06, "straal", rgb("#8fdcff", .7), 0)
    return p


def kristal():
    """A bunch of ice crystals with light in them, for the ends and here and there along the deck."""
    p = Part()
    rng = np.random.default_rng(9)
    for i in range(9):
        a, r = i * 2.4, .25 + .16 * i
        x, y, h = math.cos(a) * r, math.sin(a) * r, (4.6 - .42 * i) * rng.uniform(.85, 1.1)
        t = np.array([math.cos(a) * .22 * i * .25, math.sin(a) * .22 * i * .25, 1.])
        w = .46 - .025 * i
        k = np.arange(6) / 6 * 2 * PI
        ring = lambda z, f: np.stack([x + np.cos(k) * w * f, y + np.sin(k) * w * f, np.zeros(6)], 1) + t * z
        loft(p, [ring(-.8, .8), ring(h * .72, 1.), ring(h, .03)], "ijs", IJS)
    p.lathe([(.30, .1), (.22, 1.6), (.001, 2.4)], "straal", rgb("#7fd6ff", .8), 10)
    return p


# ---------------------------------------------------------------- the gallery
def galerij():
    """Six metres of roof against avalanches: columns of stone on the side of the valley (y+), a wall with round windows on the other, snow on top."""
    p = Part()
    X, R = 3., BREED
    H = 6.3
    # the roof: a slab that slopes down to the valley
    q = np.array([(-R - 1.2, H + 1.7), (-R - 1.2, H + .4), (R + .9, H + .02), (R + .9, H + .72)])
    o = Part()
    upright(o, q[::-1], (), X, 2 * X, "steenblok", GRANIET)
    p.put(o, yaw=PI / 2)
    s = np.linspace(-R - 1.2, R + 1.0, 12)
    P = np.stack([np.stack([np.full(12, x), s, H + 1.7 - .98 * (s + R + 1.2) / (2 * R + 2.1) + .55 * np.sin(np.linspace(0, PI, 12)) ** .5 + .02], 1) for x in np.linspace(-X, X, 9)])
    p.sheet(P, "sneeuw", SNEEUW, None, True)
    ijspegels(p, [(x, R + .92, H + .1) for x in np.linspace(-2.9, 2.9, 15)], 12, .3, 1.9, .08)
    # the valley side: a round column with a wide head every six metres
    p.lathe([(.62, -.1), (.62, .5), (.46, .7), (.42, 4.9), (.62, 5.6), (.95, 6.05), (.95, H + .3)], "steenrond", GRANIET, 26, (0, R + .16, 0))
    p.box(-X, X, R - .2, R + .7, H - .42, H + .1, "steenblok", GRANIET, .03)
    # the mountain side: a wall with a round window
    n = 30
    a = np.arange(n) / n * 2 * PI
    gat = np.stack([np.cos(a) * 1.5, 2.9 + np.sin(a) * 1.5], 1)
    upright(p, rect(-X, X, -.2, H + .5), (gat,), -R - .1, .55, "steenblok", GRANIET)
    p.pipe(np.stack([np.cos(a) * 1.56, np.full(n, -R - .02), 2.9 + np.sin(a) * 1.56], 1), .13, "steenrond", GRANIET, 8, True)
    # beams under the roof, and one lamp
    for x in (-X, 0.):
        p.boxes([[x + .02, x + .42, -R, R + .4, H - .30, H + .55]], "plankdonker", HOUT2, .03)
    p.box(.9, 2.1, -.22, .22, H - .06, H + .06, "straal", rgb("#ffd79a", .8), .02)
    return p


def murmeldier():
    """A marmot that stands upright and looks about. Looks along +x."""
    p = Part()
    k = Klei(.05)
    B, L = "#a8763f", "#e6c48d"
    k.bol((0, 0, .30), (.17, .18, .30), B).bol((.05, 0, .28), (.14, .13, .24), L, .03)
    k.bol((.04, 0, .68), (.15, .13, .13), B)
    k.bol((.15, 0, .65), (.08, .08, .06), L)
    for s in (-1, 1):
        k.buis([(.10, s * .13, .46), (.20, s * .06, .40)], [.045, .035], B)
        k.bol((.12, s * .10, .03), (.12, .05, .04), "#7a4f28")
        k.bol((-.03, s * .11, .77), (.03, .04, .04), "#7a4f28")
    k.buis([(-.14, 0, .10), (-.34, 0, .05)], [.06, .03], "#7a4f28")
    k.af(p, .018, ruw=.004, grof=.1)
    for s in (-1, 1):
        p.ball((.15, s * .075, .71), .022, "gloss", "#14100c", 10, 6)
        p.box(.205, .22, s * .012 - .011, s * .012 + .011, .575, .615, "gloss", "#fbf6ea", 0)
    p.ball((.23, 0, .67), .022, "gloss", "#14100c", 8, 6)
    return p


# ---------------------------------------------------------------- the giants
STEEN, STEEN2, MOS = "#8f918c", "#a7a89f", "#6f8a3f"


def reus(seed, baard):
    """A giant of rock up to his waist in the valley; he carries the road on both hands. He stands beside it (the road lies towards +x of him, its near edge
    2.6 m away and 20 m above his waist); shoulders and arms, the head (ReusKop) comes on the neck at (−1.2, 0, 17.4)."""
    p = Part()
    k = Klei(1.1)
    k.bol((0, 0, 1.5), (5.2, 7.4, 6.5), STEEN)
    k.bol((-.6, 0, 9.), (4.6, 7.8, 6.4), STEEN)
    k.bol((1.6, 0, 10.4), (2.9, 5.2, 3.2), STEEN2)
    for s in (-1, 1):
        k.bol((-.8, s * 7.4, 13.), (3.0, 3.1, 2.9), STEEN)
        k.buis([(-.6, s * 8.0, 13.), (1.6, s * 11.2, 10.4), (4.2, s * 10.4, 14.4)], [2.35, 2.0, 1.75], STEEN)
        k.buis([(4.2, s * 10.4, 14.4), (5.6, s * 9.6, 17.4)], [1.7, 1.45], STEEN2)
        k.blok((6.6, s * 9.2, 18.3), (3.1, 2.1, .62), STEEN2, .5, .7)
        for i in range(4):
            k.buis([(8.4, s * 9.2 + (i - 1.5) * 1.05, 18.2), (10.3, s * 9.2 + (i - 1.5) * 1.12, 18.35)], [.52, .40], STEEN2, .3)
        k.bol((-1.6, s * 7.2, 15.5), (2.2, 2.4, .9), MOS, .5, only=True)
    k.buis([(-.9, 0, 13.6), (-1.2, 0, 17.6)], [2.6, 2.2], STEEN, 1.)
    k.af(p, .36, ruw=.16, grof=1.7, kleur=.10, seed=seed)
    rng = np.random.default_rng(seed)
    for s in (-1, 1):                                       # moss and little firs on his shoulders
        for i in range(3):
            x, y, h = -1.4 + rng.uniform(-1, 1), s * (6.6 + rng.uniform(-.9, 1.4)), rng.uniform(1.2, 2.4)
            for j in range(3):
                p.lathe([(h * (.34 - .09 * j), h * .25 * j + .2), (.001, h * (.25 * j + .55))], "mos", "#5f8a4a", 9, (x, y, 15.4))
    return p


def reuskop(baard):
    """The head of a giant: brows, a great nose, a mouth that hums, and moss for hair. Looks along +x; the neck at the origin. The eyes are the game's own."""
    p = Part()
    k = Klei(.5)
    k.bol((0, 0, 3.1), (2.9, 2.8, 3.2), STEEN)
    k.bol((.9, 0, 1.3), (2.2, 2.3, 1.5), STEEN)                                    # jaw
    k.buis([(2.35, -1.9, 4.5), (2.9, 0, 4.25), (2.35, 1.9, 4.5)], [.55, .62, .55], STEEN2, .35)
    k.buis([(2.7, 0, 3.8), (3.7, 0, 2.7)], [.55, .95], STEEN2, .35)                    # nose
    k.buis([(2.35, -1.25, 1.35), (3.0, 0, 1.02), (2.35, 1.25, 1.35)], [.30, .36, .30], "#5b5a55", .2, cut=True)
    for s in (-1, 1):
        k.bol((0, s * 2.85, 3.0), (.55, .5, .95), STEEN2, .3)
        k.bol((2.1, s * 1.75, 2.35), (.8, .75, .6), "#b79a8a", .4)
        k.bol((2.35, s * 1.15, 3.55), (.75, .62, .62), "#5b5a55", .25, cut=True)
    k.bol((-.5, 0, 5.4), (2.9, 2.9, 1.5), MOS, .5)
    for i in range(9):
        a = -2.2 + i * .55
        k.buis([(-1. + math.cos(a) * 1.6 * .4, math.sin(a) * 2.5, 5.3), (-1.4 + math.cos(a) * .6, math.sin(a) * 3.1, 3.4 + .5 * (i % 2))], [.55, .22], "#7d9a48", .4)
    if baard:
        for i in range(7):
            y = (i - 3) * .62
            k.buis([(2.2 - abs(y) * .35, y, .7), (2.5 - abs(y) * .35, y * .9, -1.0 - (1.2 - .3 * abs(y)))], [.52, .16], "#7d9a48", .4)
    k.af(p, .16, ruw=.07, grof=.9, kleur=.09, seed=4 + baard)
    return p


# ---------------------------------------------------------------- the gold mine
def bok(rand):
    """One trestle under the wooden bridge, three metres high (made as high as it has to be): five legs, two crosses."""
    p = Part()
    for y, u in ((-5.2, -1.1), (-2.6, -.5), (0, 0), (2.6, .5), (5.2, 1.1)):
        lat(p, (0, y + u, -3.), (0, y, 0), .34, .34, "plankdonker", tone(HOUT, .94 + .05 * (abs(y) % 2)), (1, 0, 0), .03)
    p.box(-.24, .24, -rand + .3, rand - .3, -.02, .40, "plankdonker", HOUT2, .03)
    for x in (-.24, .24):
        lat(p, (x, -5.9, -2.6), (x, 5.2, -.2), .10, .26, "plankdonker", HOUT, (1, 0, 0), .02)
        lat(p, (x, 5.9, -2.6), (x, -5.2, -.2), .10, .26, "plankdonker", HOUT, (1, 0, 0), .02)
    return p


def dekhout(rand):
    """Six metres of the trestle bridge: beams, planks, a railing of round poles, and on the right the narrow track of the mine cart."""
    p = Part()
    rng = np.random.default_rng(31)
    X = 3.
    for y in np.linspace(-rand + .8, rand - .8, 6):
        p.box(-X, X, y - .17, y + .17, -.72, -.26, "plankdonker", HOUT2, .02)
    n = 15
    for i in range(n):
        x = -X + (i + .5) * 2 * X / n
        e = rng.uniform(-.10, .10, 2)
        p.box(x - .19, x + .19, -rand - .06 + e[0], rand + .06 + e[1], -.26, -.02, "plank", tone("#c08a55", float(rng.uniform(.86, 1.1))), .015)
    for s in (-1, 1):
        y = s * (rand - .2)
        for x in (-X + .02, 0):
            p.cyl((x, y, -.7), (x, y, 1.22), .13, "plankdonker", HOUT2, 10)
            lat(p, (x, y + s * .75, -.5), (x, y + s * .1, .85), .12, .12, "plankdonker", HOUT, (1, 0, 0), .02)
        for z in (.55, 1.05):
            p.cyl((-X, y + .02 * s, z), (X, y - .02 * s, z + rng.uniform(-.03, .03)), .085, "plankdonker", HOUT, 9, caps=False)
    return p


def karspoor():
    """Three metres of narrow track on brackets outside the railing, for the cart."""
    p = Part()
    for x in (-1.1, 0., 1.1):
        p.box(x - .13, x + .13, -.72, .72, -.14, -.02, "plankdonker", HOUT2, .02)
    for s in (-1, 1):
        p.box(-1.51, 1.51, s * .42 - .035, s * .42 + .035, -.02, .09, "staal", "#8c8f92", .01)
    lat(p, (0, -1.0, -1.15), (0, .6, -.14), .16, .18, "plankdonker", HOUT, (1, 0, 0), .02)
    p.box(-.10, .10, -1.1, .72, -.34, -.14, "plankdonker", HOUT2, .02)
    return p


def mijnkar():
    """A mine cart full of gold with a lantern in front: it races him. Forward +x, its wheels on z = 0.09."""
    p = Part()
    o = [vierkant(0, 0, .42, .62, .40, .06), vierkant(0, 0, 1.10, .86, .56, .08)]
    loft(p, o, "staal", "#6d6f70")
    p.pipe(np.vstack([o[1][:, :2].T, np.full(8, 1.10)]).T, .045, "staal", "#4b4d4f", 8, True)
    for z in (.60, .92):
        f = (z - .42) / .68
        p.pipe(vierkant(0, 0, z, .62 + .24 * f + .015, .40 + .16 * f + .015, .07), .022, "staal", "#4b4d4f", 6, True)
    p.box(-.70, .70, -.26, .26, .26, .42, "plankdonker", HOUT2, .03)
    for s in (-1, 1):
        for x in (-.40, .40):
            q = Part()
            q.lathe([(.20, -.05), (.20, .0), (.165, .02), (.165, .07), (.06, .09), (.001, .09)], "staal", "#3f4244", 18)
            p.put(q, [(x, s * .42, .28)], R=(STAND if s < 0 else rotz(PI) @ STAND))
    rng = np.random.default_rng(12)
    for i in range(46):
        x, y = rng.uniform(-.68, .68), rng.uniform(-.42, .42)
        r = rng.uniform(.10, .19)
        p.ball((x, y, 1.06 + .26 * (1 - (x / .8) ** 2) * (1 - (y / .55) ** 2)), (r, r * .8, r * .75), "goud", WHITE, 7, 5)
    p.lathe([(.08, 0), (.10, .04), (.10, .20), (.05, .26), (.001, .27)], "straal", rgb("#ffcf7a", .9), 12, (.92, 0, .72))
    return p


def goudpoort():
    """The gate of the gold road: a mine frame of logs over the road with a pan full of gold and two lanterns. Gate axes turned to those of the road."""
    q = Part()
    B, H = 7.6, 7.2
    for s in (-1, 1):
        lat(q, (s * (B + .7), 0, -1.6), (s * B, 0, H), .62, .62, "plankdonker", HOUT2, (0, 1, 0), .06)
        lat(q, (s * (B + .4), 0, 3.6), (s * (B - 3.4), 0, H - .1), .36, .40, "plankdonker", HOUT, (0, 1, 0), .04)
        for z in (.4, H - .5):
            q.pipe([(s * (B + .55 - z * .08) + a, b, z) for a, b in ((-.40, -.36), (.40, -.36), (.40, .36), (-.40, .36))], .05, "staal", "#4b4d4f", 6, True)
        q.pipe([(s * 5.2, 0, H - .2), (s * 5.2, 0, H - 1.1)], .025, "staal", "#4b4d4f", 6)
        # a lantern: a cap, a foot, the glass between them and four bars round it
        for v in ([(.001, -.16), (.18, -.16), (.23, -.12), (.20, -.06), (.05, 0)], [(.001, -.62), (.23, -.62), (.23, -.56), (.18, -.52), (.001, -.52)]):
            q.lathe(v, "staal", "#4b4d4f", 14, (s * 5.2, 0, H - 1.05))
        q.lathe([(.15, -.52), (.17, -.48), (.17, -.20), (.15, -.16)], "straal", rgb("#ffc36a", .9), 14, (s * 5.2, 0, H - 1.05))
        for a in (PI / 4 + PI / 2 * np.arange(4)):
            q.cyl((s * 5.2 + .185 * math.cos(a), .185 * math.sin(a), H - 1.59), (s * 5.2 + .185 * math.cos(a), .185 * math.sin(a), H - 1.19), .012, "staal", "#4b4d4f", 6)
    lat(q, (-B - 1.4, 0, H + .25), (B + 1.4, 0, H + .25), .60, .62, "plankdonker", HOUT2, (0, 0, 1), .06)
    # a pan of gold with two crossed picks behind it
    k = Klei(.06)
    for s in (-1, 1):                                       # a pickaxe and a shovel, crossed behind it
        w = unit(np.array([s * 1., 0, .92]))
        v = np.array([w[2], 0, -w[0]])
        c = np.array([0, -.42 - .10 * s, H + 1.55])
        lat(q, tuple(c - w * 2.75), tuple(c + w * 2.95), .20, .22, "plankdonker", HOUT, (0, 1, 0), .04)
        t = c + w * 2.95
        if s < 0:
            k.buis([t + v * u * 1.5 - w * .62 * u * u for u in (-1, -.55, 0, .55, 1)], [.04, .17, .24, .17, .04], "#7d858c", .05)
        else:
            for u, b in ((.15, .50), (.55, .62), (.95, .60), (1.35, .42), (1.62, .12)):
                k.bol(t + w * u, (b, .10, .34), "#7d858c", .22, R=np.stack([v, np.array([0, 1., 0]), w], 1))
    k.af(q, .06, mat="staal", kleur=.03, shine=.6)
    for f in (-1, 1):
        g = Part()
        g.lathe([(1.45, .30), (1.52, .34), (1.50, .24), (1.05, .02), (.001, .0)], "staal", "#5b6064", 36)
        rng = np.random.default_rng(5)
        for i in range(34):
            r, t = 1.12 * math.sqrt(rng.random()), rng.uniform(0, 2 * PI)
            d = rng.uniform(.13, .26)
            g.ball((r * math.cos(t), r * math.sin(t), .22 + .16 * (1 - r)), (d, d * .85, d * .7), "goud", WHITE, 8, 5)
        q.put(g, [(0, f * .34, H + 1.6)], R=STAND if f > 0 else rotz(PI) @ STAND)
    return Part().put(q, yaw=PI / 2)


# ---------------------------------------------------------------- the fjord road
def schildrij():
    """Three metres of shields along the outside of the railing: painted, each other colours. Outside is +y."""
    import fjord
    p = Part()
    for i in range(3):
        fjord.schild(p, -1. + i, .16, .62, .46, i * 2 + 1)
    return p


def runensteen():
    """A stone with a picture cut in it and filled with light: a boat, a sun, a whale."""
    p = Part()
    k = Klei(.3)
    k.blok((0, 0, 1.6), (.42, 1.15, 2.6), "#8d9196", .32)
    k.bol((0, .1, 4.1), (.36, .95, .75), "#8d9196", .4)
    k.af(p, .08, ruw=.05, grof=.7, kleur=.08)
    for s in (-1, 1):
        x = s * .49
        lijnen = [[(x, -.7, 1.5), (x, -.45, 1.22), (x, .45, 1.22), (x, .7, 1.5)], [(x, 0, 1.25), (x, 0, 2.35)], [(x, 0, 2.3), (x, .5, 1.6), (x, 0, 1.6)],
                  [(x, .24 * math.cos(t), 3.15 + .24 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]]]
        for i, l in enumerate(lijnen):
            p.pipe(l, .030, "straal", rgb("#7fd6ff", .7), 6, i == 3)
        for t in np.arange(8) / 8 * 2 * PI:
            p.pipe([(x, .32 * math.cos(t), 3.15 + .32 * math.sin(t)), (x, .46 * math.cos(t), 3.15 + .46 * math.sin(t))], .026, "straal", rgb("#7fd6ff", .7), 6)
    return p


DELEN = dict(
    DekDen=lambda: dek(BREED, WARM, "hout"), DekSneeuw=lambda: dek(BREED, GRANIET, "sneeuw"), DekIjs=lambda: dek(BREED, "#a9bccb", "ijs"),
    DekFjordV=lambda: dek(SMAL, GRIJS, "schild"), DekReus=lambda: dek(SMAL, GRIJS, "mos"),
    BoogDen=lambda: boog(12, BREED, WARM, 0, 1), BoogBerg=lambda: boog(12, BREED, GRANIET, 1, 2), BoogSneeuw=lambda: boog(20, BREED, GRANIET, 1, 3), BoogIjs=lambda: boog(20, BREED, "#a9bccb", 2, 4),
    BoogSmal=lambda: boog(12, SMAL, GRIJS, 0, 5),
    PijlDen=lambda: pijler(12, BREED, WARM), PijlBerg=lambda: pijler(12, BREED, GRANIET), PijlSneeuw=lambda: pijler(20, BREED, GRANIET), PijlIjs=lambda: pijler(20, BREED, "#a9bccb"), PijlSmal=lambda: pijler(12, SMAL, GRIJS),
    HoofdDen=lambda: bruggenhoofd(BREED, WARM, False), HoofdSneeuw=lambda: bruggenhoofd(BREED, GRANIET, True), HoofdSmal=lambda: bruggenhoofd(SMAL, GRIJS, False),
    Uil=uil, UilKop=uilkop, Eekhoorn=eekhoorn, SneeuwReus=sneeuwreus, SneeuwReusKop=sneeuwreuskop, SneeuwReusArm=sneeuwreusarm, ReuzenHoed=hoed,
    DekStaal=lambda: dekstaal(BREED), Mammoet=mammoet, IjsKristal=kristal, Galerij=galerij, Murmeldier=murmeldier,
    ReusA=lambda: reus(3, False), ReusB=lambda: reus(8, True), ReusKopA=lambda: reuskop(False), ReusKopB=lambda: reuskop(True),
    Bok=lambda: bok(SMAL), DekGoud=lambda: dekhout(SMAL), KarSpoor=karspoor, Mijnkar=mijnkar, GoudPoort=goudpoort, SchildRij=schildrij, Runensteen=runensteen)
LOOSE = ("DekSneeuw", "DekIjs", "Galerij", "Mammoet", "DekDen", "DekFjordV", "DekReus")


def erker(R, soort):
    """A half round place to stand beside the deck: its flat side along x at the origin, bulging towards +y. A cone of stone carries it."""
    p = Part()
    n = 24
    a = np.linspace(0, PI, n + 1)
    st = "#a9bccb" if soort == "ijs" else GRIJS
    boog_ = lambda r, z: np.column_stack([np.cos(a) * r, np.sin(a) * r, np.full(n + 1, z)])
    for r0, z0, r1, z1 in ((R + .2, .06, R + .2, -.40), (R + .2, -.40, R - .15, -.62), (R - .15, -.62, R * .52, -2.4), (R * .52, -2.4, .3, -4.4)):
        p.sheet(np.stack([boog_(r0, z0), boog_(r1, z1)], 1), "steenblok", st, None, True, flip=True)
    p.plate(np.vstack([boog_(R + .2, 0)[:, :2]]), (), .06, .02, "steenrond", st)
    for i in range(n):
        m = (a[i] + a[i + 1]) / 2
        q = np.array([math.cos(m), math.sin(m), 0]) * (R - .14)
        h = .62 if soort != "ijs" else .60
        g = Part()
        w = R * (a[1] - a[0]) / 2 + .02
        g.box(-w, w, -.20, .20, .02, h, "steenblok", st, .02)
        if soort == "ijs":
            g.box(-w + .03, w - .03, -.17, .17, h, 1.12 + .1 * (i % 2), "ijs", IJS, .05)
            g.box(-w, w, -.04, .04, h + .03, h + .09, "straal", rgb("#8fdcff", .8), 0)
        else:
            g.box(-w, w, -.26, .26, h, h + .12, "steenrond", st, .02)
            g.cyl((-w, 0, 1.0), (w, 0, 1.0), .05, "touw", WHITE, 8, caps=False)
        p.put(g, [tuple(q)], yaw=m - PI / 2)
    if soort == "ijs":
        ijspegels(p, np.stack([np.cos(a) * (R + .15), np.sin(a) * (R + .15), np.full(n + 1, -.38)], 1), 7, .5, 2.4, .09)
    return p


DELEN.update(ErkerIjs=lambda: erker(6.2, "ijs"), ErkerSteen=lambda: erker(5.2, "steen"))
LOOSE += ("ErkerIjs", "ErkerSteen")
