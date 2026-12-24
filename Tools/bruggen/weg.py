"""Along the country roads: guard rails that belong to the land (steel, logs, stone, logs under snow), posts that are little cats with eyes that
shine, arrows in the bends, and signposts with a figure on top: he cannot read, but he sees where the road goes.
x along the road, y to its right, z up from the ground. A signpost: the arrow points to +x, the figure faces +y and -y alike."""
from basis import *

WIT, ROOD, BLAUW, GEEL_, STAAL, HOUT = "#f6f6f3", "#d8322b", "#2c6fd1", "#ffc72e", "#c3c9ce", "#8a5a34"
GROEN, ZWART, ORANJE, ROZE = "#4f9a3c", "#1b1d21", "#ff8a1f", "#f29ab8"
X = 2.                                                     # half a piece of rail


# ------------------------------------------------------------------ guard rails: four metres from their middle, y = 0 is where they stand
def rail_staal():
    """A band of steel on posts, with a yellow eye in the middle of every piece."""
    p = Part()
    for x in (-1., 1.):
        p.box(x - .06, x + .06, -.05, .07, -.7, .80, "staal", "#7b8187", .01)
    q = [(-.03, -.17), (.05, -.12), (.05, -.05), (-.02, 0), (.05, .05), (.05, .12), (-.03, .17)]
    for s in (-1, 1):
        p.sheet([[(-X, s * (.09 + a), .66 + b) for a, b in q], [(X, s * (.09 + a), .66 + b) for a, b in q]], "staal", STAAL, None, False, two=True)
        p.box(-.10, .10, *sorted((s * .115, s * .165)), .60, .72, "gloei", rgb(GEEL_, .35), .02)
    return p


def rail_hout(sneeuw=False):
    """Two round logs on short thick posts; under snow each carries a cushion."""
    p = Part()
    rng = np.random.default_rng(5)
    for x in (-1., 1.):
        p.cyl((x, 0, -.8), (x, 0, .98), .13, "stam", "#7a5232", 12, .12)
        p.ball((x, 0, .97), (.125, .125, .05), "plank", "#c99a63", 12, 6)
    for z, r in ((.40, .095), (.76, .11)):
        p.pipe(np.stack([np.linspace(-X, X, 9), .02 * np.sin(np.linspace(0, 2 * PI, 9)), z + rng.normal(0, .004, 9)], 1), r, "stam", HOUT, 10)
    if sneeuw:
        k = Klei(.06)
        k.buis(np.stack([np.linspace(-X, X, 11), np.zeros(11), np.full(11, .90)], 1), .075 + .018 * np.sin(np.arange(11) * 1.7), "#f2f7fb")
        for x in (-1., 1.):
            k.bol((x, 0, 1.03), (.17, .17, .10), "#f2f7fb")
        k.af(p, .035, "sneeuw", ruw=.006, grof=.3)
    return p


def rail_muur():
    """A low wall of piled stones, higher than a wheel: along the mountain roads."""
    p = Part()
    rng = np.random.default_rng(11)
    z = -.5
    for laag, h in enumerate((.42, .28, .26, .24)):
        x = -X
        d = .27 - laag * .025
        while x < X - .05:
            w = min(X - x, rng.uniform(.38, .75))
            if X - x - w < .25:
                w = X - x
            c = np.array(rgb("#a49d90")[:3]) * rng.uniform(.82, 1.12)
            p.box(x + .012, x + w - .012, -d - rng.uniform(0, .03), d + rng.uniform(0, .03), z, z + h - .012, "steenrond", (*np.clip(c, 0, 1), 1.), .05)
            x += w
        z += h
    for i in range(5):                                     # flat stones on top
        x0, x1 = -X + i * .8, -X + (i + 1) * .8
        p.box(x0 + .01, x1 - .01, -.25, .25, z, z + .10, "steenrond", "#b9b2a4", .04)
    return p


# ------------------------------------------------------------------ cat posts
def katpaal(jas, streep):
    """A post of eighty centimetres that is a sitting cat: its eyes shine in the lamps. Looks along -x (towards whoever comes) and has a tail behind."""
    p = Part()
    k = Klei(.05)
    k.buis([(0, 0, -.25), (0, 0, .30), (0, 0, .56)], [.115, .115, .095], jas)
    k.bol((-.01, 0, .72), (.125, .145, .12), jas)
    for s in (-1, 1):
        k.buis([(0, s * .085, .79), (.0, s * .115, .905)], [.045, .012], jas, .02)
        k.bol((-.10, s * .055, .05), (.075, .045, .045), WIT, .03)
    k.bol((-.10, 0, .685), (.05, .075, .05), WIT, .03)
    k.bol((-.09, 0, .40), (.045, .07, .16), WIT, .04)
    k.buis([(.10, 0, .02), (.21, .02, .14), (.20, .05, .34), (.27, .07, .46)], [.035, .035, .032, .026], jas, .03)
    for z in (.18, .30, .44):
        k.bol((.09, 0, z), (.06, .11, .022), streep, .02, only=True)
    k.af(p, .022)
    for s in (-1, 1):
        for d, c in ((.034, "gloei"), (.0, None)):
            if c:
                p.ball((-.118, s * .056, .742), (.022, d, d), c, rgb("#ffc23a", .8), 12, 8)
        p.box(-.147, -.136, s * .056 - .007, s * .056 + .007, .715, .769, "gloss", ZWART, 0)
    p.ball((-.150, 0, .700), (.012, .018, .012), "gloss", ROZE, 8, 6)
    return p


# ------------------------------------------------------------------ arrows for a bend
def pijlbord():
    """Two metres of arrows on two posts, red on white, the same from both sides: turned round it points the other way."""
    p = Part()
    for x in (-.75, .75):
        p.cyl((x, 0, -.7), (x, 0, 1.55), .05, "verf", WIT, 10)
    p.box(-1.05, 1.05, -.035, .035, .72, 1.52, "verf", WIT, .02)
    for s in (-1, 1):
        for i in range(3):
            x = -.72 + i * .66
            q = np.array([(x - .18, .80), (x + .06, .80), (x + .34, 1.12), (x + .06, 1.44), (x - .18, 1.44), (x + .10, 1.12)])
            upright(p, q if s > 0 else q[::-1], (), s * .045, .02, "gloei", rgb(ROOD, .12))
    return p


# ------------------------------------------------------------------ signposts
def paal(p, kleur):
    """The post with its plank in the shape of an arrow, both sides alike. The figure stands at z = 2.62."""
    p.cyl((0, 0, -.8), (0, 0, 2.55), .10, "stam", "#7a5232", 12, .09)
    p.cyl((0, 0, 2.50), (0, 0, 2.62), .34, "plankdonker", "#7a4a2a", 20)
    upright(p, np.array([(-.62, 1.62), (.72, 1.62), (1.12, 1.95), (.72, 2.28), (-.62, 2.28), (-.46, 1.95)]), (), 0, .13, "plank", "#e9c48d")
    for s in (-1, 1):
        q = np.array([(-.44, 1.74), (.66, 1.74), (.92, 1.95), (.66, 2.16), (-.44, 2.16), (-.32, 1.95)])
        upright(p, q, (), s * .075, .03, "verf", kleur)
        q = np.array([(-.16, 1.885), (.36, 1.885), (.36, 1.80), (.62, 1.95), (.36, 2.10), (.36, 2.015), (-.16, 2.015)])
        upright(p, q, (), s * .095, .02, "verf", WIT)
    for z in (1.70, 2.20):
        p.ball((0, .10, z), .025, "staal", STAAL, 8, 6)
    return p


def wijzer(kleur, maak, k=.05, cel=.026):
    def f():
        p = paal(Part(), kleur)
        q, r = Part(), Klei(k)
        maak(q, r)
        if r.lumps:
            r.af(q, cel, ruw=.003, grof=.12)
        return p.put(q, [(0, 0, 2.62)])
    return f


def ogen(q, x, y, z, r=.05):
    """Two eyes on both faces."""
    for f in (-1, 1):
        for s in (-1, 1):
            q.ball((x + s * r * 1.25, f * y, z), (r, r * .5, r * 1.15), "gloss", WIT, 12, 8)
            q.ball((x + s * r * 1.15, f * (y + r * .36), z), (r * .5, r * .3, r * .6), "gloss", ZWART, 10, 6)


def lach(q, x, y, z, b=.10):
    a = np.linspace(-1, 1, 9)
    for f in (-1, 1):
        q.pipe(np.stack([x + a * b, np.full(9, f * y), z + .5 * b * (a ** 2 - 1)], 1), .012, "gloss", ZWART, 6)


def koe(q, k):
    k.bol((0, 0, .46), (.42, .24, .26), WIT)
    k.bol((.46, 0, .66), (.19, .17, .19), WIT)
    k.bol((.62, 0, .58), (.11, .14, .10), ROZE, .03)
    for x in (-.26, .26):
        for s in (-1, 1):
            k.buis([(x, s * .13, .35), (x, s * .13, .05)], [.075, .07], WIT, .04)
    for at, r in (((-.18, .18, .58), .16), ((.12, -.2, .5), .14), ((-.1, -.2, .62), .11), ((.16, .22, .38), .11), ((.44, .12, .80), .09)):
        k.bol(at, r, ZWART, .02, only=True)
    for s in (-1, 1):
        k.buis([(.42, s * .15, .78), (.40, s * .29, .80)], [.05, .03], ZWART, .03)
        q.cyl((.46, s * .09, .82), (.48, s * .15, .95), .022, "verf", "#e9dcb8", 8, .006)
        q.ball((.585, s * .10, .72), .026, "gloss", ZWART, 8, 6)


def boot(q, k):
    k.buis([(-.48, 0, .20), (0, 0, .13), (.50, 0, .24)], [.12, .19, .07], ROOD)
    k.blok((0, 0, .42), (.60, .30, .12), None, .01, cut=True)
    q.cyl((0, 0, .15), (0, 0, 1.12), .02, "stam", HOUT, 8)
    q.sheet([[(.03, 0, .34), (.03, .0, 1.08)], [(.24, .07, .34), (.12, .05, .72)], [(.46, .03, .36), (.03, 0, 1.08)]], "vlagdoek", WIT, None, True, two=True)
    q.sheet([[(-.03, 0, .34), (-.03, 0, .98)], [(-.20, .05, .34), (-.10, .04, .66)], [(-.36, .02, .36), (-.03, 0, .98)]], "vlagdoek", GEEL_, None, True, two=True)
    a = np.linspace(-.62, .62, 25)
    q.pipe(np.stack([a, 0 * a, .07 + .035 * np.sin(a * 16)], 1), .055, "verf", BLAUW, 8)


def berg(q, k):
    for x, h, r in ((-.24, .74, .34), (.22, 1.02, .42)):
        q.lathe([(r, 0), (r * .62, h * .42), (r * .30, h * .74), (.001, h)], "verf", "#8c8f96", 9, (x, 0, 0))
        q.lathe([(r * .40, h * .66), (r * .20, h * .84), (.001, h + .02)], "sneeuw", WIT, 9, (x, 0, 0))
    ogen(q, .22, .24, .40, .05)
    lach(q, .22, .31, .25)


def vlok(q, k):
    for i in range(6):
        a = i * PI / 3
        c, s = math.cos(a), math.sin(a)
        q.cyl((0, 0, .55), (c * .52, 0, .55 + s * .52), .042, "verf", "#dff2ff", 8, .03)
        for t in (.26, .40):
            for w in (-.9, .9):
                b = a + w
                q.cyl((c * t, 0, .55 + s * t), (c * t + math.cos(b) * .16, 0, .55 + s * t + math.sin(b) * .16), .028, "verf", "#9fd4f5", 6, .018)
    q.ball((0, 0, .55), (.12, .08, .12), "verf", WIT, 14, 9)


def klomp(r, seed):
    """A nugget: three lumps grown together."""
    g, o = np.random.default_rng(seed), Klei(r * .25)
    for _ in range(3):
        o.bol(g.uniform(-.38, .38, 3) * r, r * g.uniform(.55, .75, 3), "#ffcf3f")
    p = Part()
    o.af(p, r * .16, "goud", ruw=r * .03, grof=r * 1.2)
    return p


def goud(q, k):
    rng = np.random.default_rng(3)
    for at, r in (((0, 0, .30), .33), ((-.28, .05, .18), .20), ((.29, -.04, .20), .22), ((.05, .0, .62), .20)):
        o = klomp(r, int(rng.integers(99)))
        q.put(o, [at])


def palm(q, k):
    k.bol((0, 0, .02), (.44, .30, .10), "#f0dca4")
    n = np.linspace(0, 1, 9)
    q.pipe(np.stack([.18 * n ** 2, 0 * n, .05 + .82 * n], 1), .055, "stam", "#a97c50", 10)
    for i in range(8):
        a = i * PI / 4 + .2
        t = np.linspace(0, 1, 8)
        c = np.stack([.18 + math.cos(a) * t * .52, math.sin(a) * t * .40, .88 + .16 * np.sin(t * PI * .8) - .26 * t ** 2], 1)
        w = np.array([-math.sin(a), math.cos(a), 0]) * .5
        b = (.11 * np.sin(np.clip(t * 1.05 + .08, 0, 1) * PI))[:, None]
        q.sheet(np.stack([c - w * b * 2 + (0, 0, -.03), c, c + w * b * 2 + (0, 0, -.03)], 1), "verf", GROEN if i % 2 else "#69b44a", None, True, two=True)
    for i in range(3):
        q.ball((.18 + .07 * math.cos(i * 2.1), .07 * math.sin(i * 2.1), .82), .055, "verf", "#6b4423", 10, 7)


def raket(q, k):
    q.lathe([(.001, 1.22), (.10, 1.02), (.17, .78), (.19, .50), (.15, .24), (.001, .24)][::-1], "gloss", WIT, 24)
    q.lathe([(.001, 1.225), (.105, 1.02), (.150, .87)][::-1], "gloss", ROOD, 24)
    for i in range(3):
        o = Part()
        upright(o, np.array([(.12, .46), (.36, .16), (.36, .02), (.13, .22)]), (), 0, .05, "gloss", ROOD)
        q.put(o, yaw=i * 2.0944 + .52)
    for f in (-1, 1):
        q.ball((0, f * .175, .68), (.085, .03, .085), "gloss", BLAUW, 14, 8)
    q.lathe([(.12, .24), (.15, .10), (.05, -.02), (.001, -.03)][::-1], "gloei", rgb(ORANJE, .5), 16)


def vlag(q, k):
    for s in (-1, 1):
        q.cyl((s * .10, 0, 0), (s * .42, 0, 1.12), .022, "verf", STAAL, 8)
        u, v = np.meshgrid(np.linspace(0, 1, 9), np.linspace(0, 1, 7), indexing="ij")
        a, b = np.meshgrid(np.arange(8) // 2, np.arange(6) // 2, indexing="ij")
        w = ((a + b) % 2)[..., None]
        C = np.ones((8, 6, 4))
        C[..., :3] = np.array(rgb(ZWART)[:3]) * (1 - w) + np.array(rgb(WIT)[:3]) * w
        q.sheet(np.stack([s * (.41 - v * .13 - u * .52), .04 * np.sin(u * 6 + s), 1.10 - v * .42 + u * .10], 2), "verf", C.astype(F), None, True, two=True)


def bal(q, k):
    n = 6
    for i in range(n):
        a = np.linspace(2 * PI * i / n, 2 * PI * (i + 1) / n, 6)
        b = np.linspace(-PI / 2, PI / 2, 13)
        A, B = np.meshgrid(a, b, indexing="ij")
        q.sheet(np.stack([np.cos(A) * np.cos(B) * .30 - .22, np.sin(A) * np.cos(B) * .30, .30 + np.sin(B) * .30], 2), "gloss", (ROOD, WIT, BLAUW, WIT, GEEL_, WIT)[i], None, True, two=True)
    q.cyl((.32, 0, 0), (.24, 0, 1.05), .022, "verf", WIT, 8)
    for i in range(8):
        a = np.linspace(2 * PI * i / 8, 2 * PI * (i + 1) / 8, 4)
        r = np.linspace(.0, .46, 6)
        A, R = np.meshgrid(a, r, indexing="ij")
        q.sheet(np.stack([.24 + np.cos(A) * R, np.sin(A) * R * .8, 1.08 - R ** 2 * .95], 2), "verf", (ORANJE, WIT)[i % 2], None, True, two=True)


def kart(q, k):
    k.blok((0, 0, .20), (.46, .16, .07), ROOD, .05)
    k.blok((.36, 0, .19), (.16, .26, .05), GEEL_, .04)
    k.blok((-.22, 0, .36), (.05, .15, .15), ZWART, .04)
    k.bol((-.05, 0, .52), (.13, .13, .16), BLAUW, .03)
    k.bol((-.03, 0, .78), .15, WIT, .03)
    k.bol((-.03, 0, .84), (.152, .152, .10), ROOD, .01, only=True)
    q.box(.08, .125, -.10, .10, .745, .83, "gloss", ZWART, .02)
    for x in (-.32, .30):
        for s in (-1, 1):
            q.cyl((x, s * .20, .13), (x, s * .34, .13), .13, "rubber", ZWART, 18)
            q.cyl((x, s * .335, .13), (x, s * .35, .13), .065, "verf", GEEL_, 12)
    q.pipe([(.12, 0, .30), (.05, 0, .46)], .02, "staal", STAAL, 6)


def drakar(q, k):
    k.buis([(-.52, 0, .52), (-.44, 0, .24), (0, 0, .14), (.44, 0, .24), (.56, 0, .62), (.68, 0, .74)], [.03, .10, .16, .10, .055, .07], HOUT)
    k.blok((0, 0, .46), (.40, .30, .12), None, .01, cut=True)
    for s in (-1, 1):
        q.ball((.70, s * .05, .79), .022, "gloss", ZWART, 8, 6)
        for i in range(4):
            q.put(Part().lathe([(.001, .03), (.09, 0), (.001, -.01)][::-1], "verf", (ROOD, GEEL_, BLAUW, WIT)[i], 14), [(-.30 + i * .20, s * .17, .26)], R=STAND if s > 0 else rotz(PI) @ STAND)
    q.cyl((0, 0, .15), (0, 0, 1.10), .022, "stam", HOUT, 8)
    for i in range(6):
        y0, y1 = -.36 + i * .12, -.36 + (i + 1) * .12
        t = np.linspace(0, 1, 7)
        q.sheet([[(.02 + .16 * math.sin(v * PI), y, 1.05 - v * .62) for v in t] for y in (y0, y1)], "verf", (ROOD, WIT)[i % 2], None, True, two=True)


def boom(q, k):
    k.buis([(0, 0, 0), (.02, 0, .30), (0, 0, .62)], [.20, .14, .15], "#8a5f3c")
    for a in (0, 2.1, 4.2):
        k.buis([(0, 0, .10), (math.cos(a) * .32, math.sin(a) * .26, .02)], [.10, .05], "#8a5f3c")
    for at, r in (((0, 0, .92), .30), ((-.28, 0, .78), .21), ((.28, 0, .80), .22), ((.04, 0, 1.12), .20)):
        k.bol(at, (r, r * .85, r * .85), GROEN, .06)
    ogen(q, 0, .145, .46, .045)
    lach(q, 0, .165, .32, .07)


def flamingo(q, k):
    k.bol((-.06, 0, .66), (.26, .16, .17), "#ff8fb0")
    k.buis([(.14, 0, .68), (.32, 0, .82), (.22, 0, 1.00), (.30, 0, 1.12)], [.06, .042, .038, .05], "#ff9fbc")
    k.bol((.33, 0, 1.12), (.09, .07, .07), "#ff9fbc", .02)
    k.buis([(.40, 0, 1.10), (.47, 0, 1.03)], [.035, .015], ZWART, .015)
    k.buis([(-.26, 0, .70), (-.42, 0, .66)], [.10, .03], "#f2648e")
    q.pipe([(-.02, 0, .55), (.0, 0, .28), (-.02, 0, .0)], .018, "verf", "#e8557f", 6)
    q.pipe([(-.10, .02, .55), (.06, .02, .34), (-.10, .02, .30)], .018, "verf", "#e8557f", 6)
    for s in (-1, 1):
        q.ball((.35, s * .062, 1.14), .016, "gloss", ZWART, 8, 6)


def toren(q, k):
    for i in range(5):
        r0, r1 = .24 - i * .025, .24 - (i + 1) * .025
        q.lathe([(r0, .06 + i * .16), (r1, .06 + (i + 1) * .16)], "verf", (ROOD, WIT)[i % 2], 22)
    k.bol((0, 0, 0), (.42, .32, .11), "#8b8a84")
    q.cyl((0, 0, .86), (0, 0, .90), .17, "verf", ZWART, 20)
    q.cyl((0, 0, .90), (0, 0, 1.05), .09, "gloei", rgb("#ffe07a", .9), 16)
    q.lathe([(.15, 1.05), (.001, 1.20)], "verf", ROOD, 20)


def vulkaan(q, k):
    k.vorm(lambda P: np.maximum(np.hypot(P[..., 0], P[..., 1] * 1.25) - (.50 - .46 * np.clip(P[..., 2], 0, .72)), np.maximum(P[..., 2] - .70, -P[..., 2])) * .8, (-.55, -.45, 0), (.55, .45, .75), "#6a5148")
    k.bol((0, 0, .74), (.13, .11, .08), None, .03, cut=True)
    q.ball((0, 0, .66), (.14, .11, .05), "gloei", rgb("#ff7a1f", .9), 16, 8)
    for a, l in ((.3, .44), (2.2, .36), (3.7, .50), (5.2, .34)):
        t = np.linspace(0, 1, 6)
        r = .19 + t * l * .60
        q.pipe(np.stack([np.cos(a) * r, np.sin(a) * r * .8, .69 - t * l * 1.30], 1), .032, "gloei", rgb("#ff6a18", .8), 8)
    for at, r in (((.02, 0, .92), .12), ((.13, 0, 1.06), .15), ((.02, 0, 1.20), .13)):
        q.ball(at, r, "verf", "#e6e3df", 14, 9)


def brug(q, k):
    a = np.linspace(-1, 1, 15)
    for s in (-1, 1):
        q.cyl((s * .52, -.12, 0), (s * .52, -.12, .74), .035, "stam", HOUT, 8)
        q.cyl((s * .52, .12, 0), (s * .52, .12, .74), .035, "stam", HOUT, 8)
        q.pipe(np.stack([a * .52, np.full(15, s * .12), .44 + .24 * a ** 2], 1), .018, "touw", "#d8b47a", 6)
    for i in range(11):
        x = -.47 + i * .094
        if i == 6:
            continue
        q.box(x - .036, x + .036, -.15, .15, .17 + .24 * (x / .52) ** 2, .20 + .24 * (x / .52) ** 2, "plank", "#c99a63", .008)
        q.cyl((x, .12, .19 + .24 * (x / .52) ** 2), (x, .12, .44 + .24 * (x / .52) ** 2), .008, "touw", "#d8b47a", 5)
        q.cyl((x, -.12, .19 + .24 * (x / .52) ** 2), (x, -.12, .44 + .24 * (x / .52) ** 2), .008, "touw", "#d8b47a", 5)


def schaap(q, k):
    for at, r in (((-.18, 0, .46), .22), ((.10, 0, .48), .23), ((-.04, .08, .56), .21), ((-.04, -.08, .56), .21), ((-.32, 0, .52), .12)):
        k.bol(at, r, "#f7f3ea", .05)
    k.bol((.36, 0, .62), (.13, .10, .12), "#3b3634", .03)
    k.bol((.30, 0, .74), (.10, .10, .07), "#f7f3ea", .03)
    for x in (-.18, .14):
        for s in (-1, 1):
            k.buis([(x, s * .10, .30), (x, s * .10, .03)], [.045, .04], "#3b3634", .02)
    for s in (-1, 1):
        k.buis([(.32, s * .10, .66), (.30, s * .20, .62)], [.035, .02], "#3b3634", .02)
        q.ball((.455, s * .055, .65), .022, "gloss", WIT, 8, 6)


def huis(q, k):
    """Home: the way back."""
    q.box(-.34, .34, -.24, .24, 0, .52, "verf", WIT, .02)
    for f in (-1, 1):
        upright(q, np.array([(-.34, .52), (.34, .52), (0, .92)]), (), f * .225, .03, "verf", WIT)
        q.box(-.09, .09, *sorted((f * .235, f * .265)), 0, .30, "verf", ROOD, .01)
        for s in (-1, 1):
            q.box(s * .21 - .07, s * .21 + .07, *sorted((f * .235, f * .262)), .20, .36, "gloei", rgb("#ffd98a", .5), .01)
    for s in (-1, 1):
        q.sheet([[(0, -.31, .98), (0, .31, .98)], [(s * .44, -.31, .46), (s * .44, .31, .46)]], "verf", ROOD, None, True, two=True)
        q.sheet([[(0, -.31, 1.03), (0, .31, 1.03)], [(s * .46, -.31, .49), (s * .46, .31, .49)]], "verf", ROOD, None, True, two=True)
    q.box(.14, .24, -.05, .05, .74, 1.08, "steenrond", "#a4573c", .01)
    k.bol((.19, 0, 1.18), (.07, .06, .06), WIT)
    k.bol((.25, 0, 1.29), (.09, .07, .07), WIT)


DELEN = dict(
    RailStaal=rail_staal, RailHout=rail_hout, RailSneeuw=lambda: rail_hout(True), RailMuur=rail_muur, KatRood=lambda: katpaal("#d9793a", "#a8521f"), KatGrijs=lambda: katpaal("#8d949c", "#5b626a"),
    KatZwart=lambda: katpaal("#34343a", "#1f1f24"), Pijlbord=pijlbord,
    WijsKoe=wijzer(GROEN, koe), WijsBoot=wijzer(BLAUW, boot), WijsBerg=wijzer("#7d8aa0", berg), WijsVlok=wijzer("#4aa3df", vlok), WijsGoud=wijzer("#c8871c", goud), WijsPalm=wijzer("#1fa39a", palm),
    WijsRaket=wijzer(ROOD, raket), WijsVlag=wijzer(ZWART, vlag), WijsBal=wijzer(ORANJE, bal), WijsKart=wijzer(ROOD, kart), WijsDrakar=wijzer("#3c5f8c", drakar), WijsBoom=wijzer("#3d7a34", boom),
    WijsFlamingo=wijzer("#e8557f", flamingo), WijsToren=wijzer(ROOD, toren), WijsVulkaan=wijzer("#c2411c", vulkaan), WijsBrug=wijzer(HOUT, brug), WijsSchaap=wijzer("#6aa84f", schaap), WijsHuis=wijzer(GROEN, huis))
LOOSE = tuple(DELEN)
