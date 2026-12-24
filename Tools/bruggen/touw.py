"""De Touwbrug: three metres at a time, so that it can sway; one piece misses a plank. Two carved posts at each end with the face of a frog and a parrot."""
from basis import *

HALF = 1.3
HOUT, HOUT2, DONKER = "#9b6a3e", "#7d5230", "#5a3a1e"


def vak(gat=False, seed=1):
    """Three metres from its middle: planks on two ropes, rails of rope, a net between them."""
    p = Part()
    rng = np.random.default_rng(seed)
    X, n = 1.5, 7
    for i in range(n):
        x = -X + (i + .5) * 3. / n
        if gat and i == 3:                                 # it hangs down on one side, tied to its last rope
            q = Part().box(-.17, .17, -2.3, 0, -.03, .03, "plank", tone(HOUT, .9), .012)
            p.put(q, [(x, HALF - .12, -.12)], R=np.array([[1, 0, 0], [0, .26, -.97], [0, .97, .26]], float))
            continue
        e = rng.uniform(-.05, .05, 2)
        q = Part().box(-.175, .175, -HALF + .02 + e[0], HALF - .02 + e[1], -.085, -.02, "plank", tone((HOUT, HOUT2, "#a87a4c")[(i * 5 + seed) % 3], float(rng.uniform(.9, 1.1))), .014)
        p.put(q, [(x, 0, rng.uniform(-.008, .008))], yaw=float(rng.uniform(-.03, .03)))
    for s in (-1, 1):
        y = s * HALF
        p.pipe([(-X, y - s * .12, -.12), (X, y - s * .12, -.12)], .045, "touw", WHITE, 8, caps=False)
        t = np.linspace(-X, X, 9)
        p.pipe(np.stack([t, np.full(9, y), 1.15 - .05 * np.cos(t / X * PI / 2)], 1), .040, "touw", WHITE, 8, caps=False)
        p.pipe(np.stack([t, np.full(9, y + s * .03), 1.60 - .05 * np.cos(t / X * PI / 2)], 1), .034, "touw", WHITE, 8, caps=False)
        p.pipe(np.stack([t, np.full(9, y + s * .02), .58 - .04 * np.cos(t / X * PI / 2)], 1), .024, "touw", WHITE, 6, caps=False)
        for i in range(4):
            x0, x1 = -X + i * .75, -X + (i + 1) * .75
            p.pipe([(x0, y - s * .06, -.1), (x0 + .02, y, 1.12)], .022, "touw", WHITE, 6)
            p.pipe([(x0, y - s * .06, -.1), (x1, y, 1.10)], .015, "touw", WHITE, 6)
            p.pipe([(x1, y - s * .06, -.1), (x0, y, 1.10)], .015, "touw", WHITE, 6)
            p.ball((x0, y, 1.13), .062, "touw", WHITE, 10, 6)
            p.pipe([(x0 + .02, y, 1.12), (x0 + .375, y + s * .03, 1.56)], .015, "touw", WHITE, 6)      # and the net goes on, up to a second rope: a car that jumps stays on the bridge
            p.pipe([(x1, y, 1.12), (x0 + .375, y + s * .03, 1.56)], .015, "touw", WHITE, 6)
    return p


def paal(vogel):
    """A post with a carved face that looks at whoever comes (towards -x), its foot at z = 0, a lantern on a hook beside it."""
    p = Part()
    p.lathe([(.36, -2.4), (.33, 1.2), (.34, 1.7)], "plankdonker", DONKER, 18)
    for z in (.55, 1.15):
        for i in range(3):
            a = np.arange(20) / 20 * 2 * PI
            p.pipe(np.stack([np.cos(a) * .36, np.sin(a) * .36, np.full(20, z + i * .075 - .07)], 1), .042, "touw", WHITE, 6, True)
    k = Klei(.08)
    if vogel:
        k.bol((0, 0, 2.25), (.46, .46, .56), "#d8392e")
        k.bol((-.22, 0, 2.30), (.30, .34, .32), "#fbf3df", .04)
        k.buis([(-.42, 0, 2.38), (-.72, 0, 2.30), (-.78, 0, 2.02)], [.17, .14, .04], "#f2b431", .04)
        for i, c in enumerate(("#ffd23f", "#3f9fd8", "#d8392e")):
            k.buis([(.05, 0, 2.7), (.28 + .14 * i, 0, 3.05 - .10 * i)], [.10, .04], c, .05)
    else:
        k.bol((0, 0, 2.15), (.48, .56, .44), "#5fae46")
        k.bol((-.20, 0, 2.02), (.36, .48, .22), "#d9e8a2", .05)
        for s in (-1, 1):
            k.bol((-.12, s * .30, 2.55), (.20, .20, .20), "#5fae46")
        k.buis([(-.44, -.34, 2.18), (-.58, 0, 2.10), (-.44, .34, 2.18)], [.035, .04, .035], "#8a2f28", .02)
    k.af(p, .035, ruw=.006, grof=.3)
    for s in (-1, 1):
        o = (-.42, s * .21, 2.50) if vogel else (-.27, s * .32, 2.60)
        p.ball(o, .105, "gloss", "#ffffff", 14, 8).ball((o[0] - .07, o[1], o[2]), .055, "gloss", "#17120d", 12, 8)
    p.pipe([(0, .3, 1.75), (0, .62, 1.82), (0, .66, 1.62)], .025, "staal", "#4b4d4f", 6)
    # a lantern: a cap, a foot, the glass between them and four bars round it
    for q in ([(.001, -.11), (.11, -.11), (.13, -.09), (.13, -.05), (.04, 0)], [(.001, -.36), (.13, -.34), (.11, -.31), (.001, -.31)]):
        p.lathe(q, "staal", "#4b4d4f", 12, (0, .66, 1.64))
    p.lathe([(.095, -.31), (.10, -.28), (.10, -.14), (.095, -.11)], "straal", rgb("#ffc36a", .9), 12, (0, .66, 1.64))
    for a in (PI / 4 + PI / 2 * np.arange(4)):
        p.cyl((.11 * math.cos(a), .66 + .11 * math.sin(a), 1.32), (.11 * math.cos(a), .66 + .11 * math.sin(a), 1.54), .008, "staal", "#4b4d4f", 6)
    return p


DELEN = dict(TouwVak=lambda: vak(False, 1), TouwVak2=lambda: vak(False, 4), TouwGat=lambda: vak(True, 2), TouwPaalA=lambda: paal(False), TouwPaalB=lambda: paal(True))
