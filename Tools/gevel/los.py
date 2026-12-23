"""What moves: doors that go up, the cage of the lift, hands of a clock, a cradle with a window cleaner, sliding glass, the head of the
tyrannosaur, the figures of the town hall and popcorn. Every part has the point it turns or slides from in its origin."""
from bouw import *
from groot import trexkop, waren


def branddeur():
    """7.4 wide and 5.7 high, foot in z 0: red panels with windows. It goes up into the wall."""
    p = Part()
    for k in range(5):
        z = .02 + k * 1.14
        p.box(-3.72, 3.72, -.05, .05, z, z + 1.12, "gloss", "#d9261c", .015)
        if k == 2:
            for x in np.linspace(-2.9, 2.9, 5):
                p.box(x - .48, x + .48, -.06, .06, z + .22, z + .90, "gloss", WHITE, .02)
                p.box(x - .41, x + .41, -.066, .066, z + .29, z + .83, "darkglass", rgb("#bfe2ea"), 0)
        else:
            for x in np.linspace(-2.75, 2.75, 4):
                p.box(x - .74, x + .74, -.066, .066, z + .18, z + .94, "gloss", tone("#d9261c", 1.18), .02)
    p.box(-3.72, 3.72, -.075, .075, 0, .16, "gloss", "#ffd23f", 0)
    for k in range(12):
        x = -3.6 + k * .6
        p.box(x, x + .3, -.08, .08, .02, .14, "gloss", "#24282d", 0)
    return p


def liftkooi():
    """A glass cage of 2.8 by 2.6 metres; its floor in z 0."""
    p = Part()
    p.box(-1.42, 1.42, -1.3, 1.3, -.18, .0, "gloss", "#ffd23f", .04)
    p.box(-1.36, 1.36, -1.24, 1.24, 0, .02, "rubber", "#5a6a72", 0)
    p.box(-1.42, 1.42, -1.3, 1.3, 2.75, 2.95, "gloss", "#ffd23f", .05)
    p.box(-1.1, 1.1, -.95, .95, 2.72, 2.75, "glow", rgb("#fff2d8"), 0)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.box(sx * 1.36 - .05, sx * 1.36 + .05, sy * 1.24 - .05, sy * 1.24 + .05, 0, 2.75, "gloss", WHITE, .02)
    for sx in (-1, 1):
        p.box(sx * 1.36 - .015, sx * 1.36 + .015, -1.2, 1.2, .05, .55, "gloss", "#e8362f", 0)
        p.pipe([(sx * 1.30, -1.15, 1.0), (sx * 1.30, 1.15, 1.0)], .03, "gloss", GOLD, 7)
    p.pipe([(-1.3, 1.18, 1.0), (1.3, 1.18, 1.0)], .03, "gloss", GOLD, 7)
    p.box(-1.32, 1.32, 1.225, 1.255, .05, .55, "gloss", "#e8362f", 0)
    p.cyl((0, 0, 2.95), (0, 0, 3.5), .08, "steel", "#9aa4aa", 8)
    looplicht(p, [(x, 1.32, 2.85) for x in np.linspace(-1.3, 1.3, 9)] + [(1.44, y, 2.85) for y in np.linspace(1.1, -1.1, 7)] + [(-1.44, y, 2.85) for y in np.linspace(1.1, -1.1, 7)], .06, ("#ffe08a", "#ff9ad0", "#a8ecff"), 6)
    return p


def wijzer(l, b, gat_=.18):
    """A hand of a clock, one metre long: points up, looks along y."""
    q = Part()
    o = np.array([(-b, -gat_), (b, -gat_), (b * 1.25, l * .45), (b * .55, l * .62), (0, l), (-b * .55, l * .62), (-b * 1.25, l * .45)])
    q.plate(o, (), .025, .05, "gloss", "#1f2a3a")
    q.lathe([(0, -.03), (.075, -.03), (.075, .04), (0, .05)], "gloss", GOLD, 16)
    return Part().put(q, [(0, 0, 0)], R=STAND)


def bak():
    """The cradle of the window cleaner, 3.4 metres; floor in z 0; it hangs before the wall at y 0 and he looks at the glass."""
    p, rng = Part(), np.random.default_rng(3)
    p.box(-1.7, 1.7, .35, 1.15, -.08, 0, "steel", "#aab4b8", .01)
    for y in (.37, 1.13):
        for z in (.5, 1.0):
            p.pipe([(-1.7, y, z), (1.7, y, z)], .028, "gloss", "#ffd23f", 7)
        for x in (-1.7, -.6, .6, 1.7):
            p.cyl((x, y, 0), (x, y, 1.0), .026, "gloss", "#ffd23f", 6)
    p.box(-1.7, 1.7, 1.12, 1.15, 0, .42, "gloss", "#2f8fd0", 0)
    words(p, "GLIM & GLANS", 0, 1.15, .21, .30, WHITE, .012, wide=3.0)
    for x in (-1.66, 1.66):
        p.pipe([(x, .37, 0), (x, .37, 2.0), (x, .75, 2.2), (x, 1.13, 2.0), (x, 1.13, 0)], .03, "gloss", "#ffd23f", 7)
        p.cyl((x, .75, 2.2), (x, .75, 3.0), .05, "steel", "#8c969c", 8)
        for r in (-.45, .75):                              # wheels against the glass
            p.cyl((x - .05, .16, .3 + r + .45), (x + .05, .16, .3 + r + .45), .12, "rubber", "#33383d", 12)
            p.cyl((x, .16, .75 + r), (x, .37, .75 + r), .02, "steel", "#8c969c", 6)
    # buckets with foam
    for x, c in ((-1.2, "#e8362f"), (1.25, "#4fb86a")):
        p.lathe([(0, 0), (.16, 0), (.21, .32), (.17, .32), (0, .28)], "gloss", c, 16, (x, .75, 0))
        for _ in range(9):
            p.ball((x + rng.uniform(-.12, .12), .75 + rng.uniform(-.12, .12), .32 + rng.uniform(0, .08)), rng.uniform(.05, .09), "gloss", WHITE, 8, 5)
    # the man: blue overall, yellow cap; his left arm rests on the rail, the right one is a part of its own
    b, h = "#2f6fd0", "#e0a878"
    for s in (-1, 1):
        p.pipe(curve([(s * .11, .75, .06), (s * .12, .74, .45), (s * .09, .75, .86)], 7), .095, "fabric", b, 9)
        ell(p, (s * .12, .80, .06), (.08, .16, .07), "#5a3a22", "gloss", 10, 6)
    ell(p, (0, .75, 1.18), (.25, .17, .40), b, "fabric", 18, 10)
    ell(p, (0, .75, 1.36), (.255, .165, .20), "#fff1d8", "fabric", 16, 8)
    for s in (-.10, .10):
        p.pipe(curve([(s, .92, 1.10), (s, .90, 1.35), (s, .78, 1.55)], 6), .028, "fabric", b, 6)
    p.cyl((0, .75, 1.5), (0, .75, 1.64), .07, "gloss", h, 9)
    ell(p, (0, .77, 1.79), (.155, .16, .185), h, "gloss", 18, 10)
    for s in (-1, 1):
        ell(p, (s * .06, .925, 1.82), (.02, .013, .028), "#1c1c20", "gloss", 8, 5)
        ell(p, (s * .155, .76, 1.79), (.03, .04, .05), h, "gloss", 8, 5)
        ell(p, (s * .10, .905, 1.745), (.035, .015, .025), "#f08a7a", "gloss", 8, 5)
    ell(p, (0, .94, 1.77), (.028, .03, .025), h, "gloss", 8, 5)
    p.pipe(curve([(-.075, .915, 1.715), (0, .935, 1.675), (.075, .915, 1.715)], 7), .012, "gloss", "#8a2f2a", 5)
    p.pipe(curve([(-.11, .90, 1.745), (0, .945, 1.735), (.11, .90, 1.745)], 7), .022, "fabric", "#6b3f1f", 6)     # moustache
    ell(p, (0, .76, 1.90), (.165, .17, .10), "#ffd23f", "gloss", 16, 8)
    ell(p, (0, .93, 1.885), (.12, .12, .022), "#ffd23f", "gloss", 14, 5)
    p.pipe(curve([(.25, .75, 1.45), (.42, .92, 1.25), (.36, 1.10, 1.03)], 8), .058, "fabric", "#fff1d8", 8)
    p.ball((.36, 1.12, 1.03), .065, "gloss", h, 9, 6)
    return p


def zwaaiarm():
    """His right arm with a wiper in the hand: the shoulder in the origin, the arm points up."""
    p = Part()
    p.pipe(curve([(0, 0, 0), (-.06, .02, .26), (-.02, .06, .52)], 8), .056, "fabric", "#fff1d8", 8)
    p.ball((-.02, .06, .57), .07, "gloss", "#e0a878", 10, 7)
    p.cyl((-.02, .06, .50), (-.02, .06, .92), .018, "gloss", "#e8362f", 7)
    p.box(-.22, .18, .045, .075, .92, .96, "gloss", "#24282d", 0)
    return p


def schuif():
    """A leaf of a glass sliding door, 1.9 by 2.62 metres; its foot in z 0, the middle in the origin."""
    p = Part()
    p.box(-.94, .94, -.012, .012, .10, 2.52, "darkglass", rgb("#cfe8f0"), 0)
    for a in ((-.95, -.88, 0, 2.62), (.88, .95, 0, 2.62), (-.95, .95, 0, .10), (-.95, .95, 2.52, 2.62)):
        p.box(a[0], a[1], -.035, .035, a[2], a[3], "gloss", WHITE, .008)
    for k in range(6):                                     # little fish at the height of his eyes
        q = Part()
        ell(q, (0, 0, 0), (.09, .02, .055), ("#ff9a2e", "#2f8fd0", "#e8362f")[k % 3], "gloss", 10, 6)
        q.cyl((-.08, 0, 0), (-.15, 0, 0), .008, "gloss", ("#ff9a2e", "#2f8fd0", "#e8362f")[k % 3], 6, .05)
        p.put(q, [(-.72 + k * .29, 0, 1.22 + .05 * (k % 2))])
    return p


def rexkop():
    k, j = trexkop()
    a = Part()
    a.put(k, [(0, 0, -.15)], 0., 1.62)
    return a


def rexkaak():
    k, j = trexkop()
    a = Part()
    a.put(j, [(0, 0, 0)], 0., 1.62)
    return a


def poppen():
    """Four figures on a round board that comes out of the town hall when the clock strikes: a baker with a cake, a girl with
    balloons, a drummer and a king. The middle of the board in the origin; the first looks along +y."""
    p = Part()
    p.lathe([(0, 0), (.86, 0), (.86, .10), (0, .10)], "gloss", "#c8342c", 32)
    p.lathe([(.80, .10), (.86, .10), (.86, .13), (.80, .13)], "gloss", GOLD, 32)
    p.cyl((0, 0, .1), (0, 0, 1.5), .05, "gloss", GOLD, 10)
    p.ball((0, 0, 1.55), .11, "gloss", GOLD, 12, 8)

    def pop(rok, trui, haar, huid="#f1c7a5"):
        q = Part()
        q.lathe([(0, 0), (.21, 0), (.19, .06), (.13, .42), (.14, .60), (.15, .72), (.07, .84), (0, .85)], "gloss", rok, 18, hard=60)
        ell(q, (0, 0, .66), (.155, .12, .17), trui, "gloss", 14, 8)
        ell(q, (0, .0, .98), (.135, .135, .15), huid, "gloss", 16, 9)
        ell(q, (0, -.035, 1.03), (.15, .14, .13), haar, "gloss", 14, 8)
        for s in (-1, 1):
            ell(q, (s * .05, .125, 1.0), (.016, .012, .022), "#1c1c20", "gloss", 7, 5)
            ell(q, (s * .085, .11, .955), (.028, .014, .02), "#ff9a8a", "gloss", 7, 5)
        q.pipe(curve([(-.045, .127, .935), (0, .137, .915), (.045, .127, .935)], 5), .008, "gloss", "#a8332a", 4)
        return q
    a = pop("#ffffff", "#ffffff", "#ffffff")               # the baker
    ell(a, (0, -.01, 1.17), (.16, .15, .10), WHITE, "gloss", 14, 7)
    for s in (-1, 1):
        a.pipe(curve([(s * .14, .02, .74), (s * .22, .14, .62), (s * .12, .26, .60)], 6), .042, "gloss", WHITE, 7)
    a.lathe([(0, 0), (.19, 0), (.19, .10), (.12, .10), (.12, .18), (0, .18)], "gloss", "#ff9ac0", 18, (0, .30, .60))
    a.ball((0, .30, .81), .035, "gloss", "#e8362f", 8, 6)
    b = pop("#e8362f", "#e8362f", "#d8a53a")               # the girl
    for s, c in ((-1, "#2f8fd0"), (0, "#ffd23f"), (1, "#4fb86a")):
        b.cyl((.20, .08, .78), (.24 + s * .13, .05, 1.38), .006, "gloss", WHITE, 4)
        ell(b, (.24 + s * .13, .05, 1.48), (.09, .09, .11), c, "gloss", 12, 8)
    b.pipe(curve([(.14, .02, .74), (.22, .08, .66), (.20, .10, .78)], 6), .04, "gloss", "#e8362f", 7)
    b.pipe(curve([(-.14, .02, .74), (-.25, .06, .84), (-.28, .08, .98)], 6), .04, "gloss", "#e8362f", 7)
    c = pop("#2f5fb0", "#2f5fb0", "#2b1a12", "#8d5a3a")    # the drummer
    c.lathe([(.15, 0), (.15, .18)], "gloss", "#ffd23f", 18, (0, .22, .42))
    for z in (.42, .60):
        c.lathe([(0, -.01), (.165, -.01), (.165, .015), (0, .015)], "gloss", WHITE, 18, (0, .22, z))
    for s in (-1, 1):
        c.pipe(curve([(s * .14, .02, .74), (s * .26, .10, .66), (s * .16, .20, .74)], 6), .04, "gloss", "#2f5fb0", 7)
        c.cyl((s * .17, .18, .76), (s * .04, .30, .62), .012, "gloss", "#e8d9b0", 6)
    c.lathe([(.14, 0), (.13, .16), (0, .16)], "gloss", "#c8342c", 14, (0, -.01, 1.06))
    d = pop("#8a3fb0", "#8a3fb0", "#c9c4bc")               # the king
    d.lathe([(.12, 0), (.15, .13)], "gloss", GOLD, 5, (0, -.01, 1.10))
    for t in np.arange(5) * 2 * PI / 5:
        d.ball((.15 * math.cos(t), -.01 + .15 * math.sin(t), 1.25), .028, "gloss", "#e8362f", 8, 5)
    ell(d, (0, .10, .88), (.10, .07, .11), "#f4f1e8", "gloss", 12, 7)
    d.lathe([(.18, 0), (.22, .05), (.18, .10), (.15, .05), (.18, 0)], "gloss", WHITE, 16, (0, 0, .02), 80)
    d.pipe(curve([(.14, .02, .74), (.28, .08, .76), (.30, .12, .92)], 6), .042, "gloss", "#8a3fb0", 7)
    d.cyl((.30, .12, .60), (.30, .12, 1.25), .018, "gloss", GOLD, 7)
    d.ball((.30, .12, 1.28), .045, "gloss", GOLD, 9, 6)
    for k, q in enumerate((a, b, c, d)):
        t = PI / 2 - k * PI / 2
        p.put(q, [(.55 * math.cos(t), .55 * math.sin(t), .10)], t - PI / 2)
    return p


def lijst():
    return [("Los" + n, (lambda n=n, f=f: [(n, f())])) for n, f in (
        ("Branddeur", branddeur), ("Liftkooi", liftkooi), ("WijzerUur", lambda: wijzer(.60, .055)), ("WijzerMin", lambda: wijzer(.88, .038)),
        ("Bak", bak), ("Zwaaiarm", zwaaiarm), ("Schuif", schuif), ("RexKop", rexkop), ("RexKaak", rexkaak), ("Poppen", poppen))]
