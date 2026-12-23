"""Everything on the pavement: trees in grates, seats, terraces, stalls, shelters, posters, screens. Each stands in the
origin with its front towards +y."""
from gereed import *
from beelden import fiets, beeld, ring
from winkels import awning

IRON = "#262c31"


def rooster(rng):
    """The iron grate round the foot of a street tree, and a guard round its trunk."""
    p = Part()
    p.box(-.82, .82, -.82, .82, -.04, .012, "bark", "#4a3a2c", 0)
    for s in (-1, 1):
        p.box(s * .82, s * .74, -.82, .82, -.04, .03, "steel", "#5d666d", .006)
        p.box(-.82, .82, s * .82, s * .74, -.04, .03, "steel", "#5d666d", .006)
    q = [[x, x + .045, -.75, .75, -.02, .024] for x in np.arange(-.72, .72, .10) if abs(x + .02) > .26]
    p.boxes(q, "steel", "#5d666d", 0)
    for s in (-1, 1):
        p.boxes([[x, x + .045, min(s * .75, s * .28), max(s * .75, s * .28), -.02, .024] for x in np.arange(-.22, .24, .10)], "steel", "#5d666d", 0)
    for z in (.25, 1.25):
        ring(p, (0, 0, z), .27, .012, IRON, "z", 18, "paint")
    a = np.arange(8) / 8 * 2 * PI
    c = np.column_stack([np.cos(a) * .27, np.sin(a) * .27])
    p.cyls(np.column_stack([c, np.zeros(8)]), np.column_stack([c * 1.12, np.full(8, 1.42)]), .010, "paint", IRON, 5)
    bloesem(p, (-.6, -.6, .02), (.6, .6, .10), 26, rng, ("#ffffff", "#ffd23f", "#ff8ab0"), 1.0)
    groen(p, (-.62, -.62, -.02), (.62, .62, .12), 110, rng, .10)
    return p


def bank(rng):
    return bench(2.2).moved((0, 0, 0), PI / 2)


def rek(rng):
    """Bicycles in a rack."""
    p = Part()
    p.box(-1.6, 1.6, .20, .26, .02, .08, "steel", "#aeb7bd", .01)
    for k, c in enumerate(("#e8392c", "#2f7fd8", "#ffc52e", "#35a84a", "#e8468f")):
        x = -1.3 + k * .65
        p.put(fiets(c, 1.0, k % 2 == 0), [(x, .55 - .06 * (k % 2), 0)], PI / 2 + rng.uniform(-.06, .06), rng.uniform(.82, 1.0))
        p.pipe([(x - .09, .24, .05), (x - .09, .24, .48), (x + .09, .24, .48), (x + .09, .24, .05)], .013, "steel", "#cfd6da", 6)
    return p


def brievenbus(rng):
    p = Part()
    p.box(-.42, .42, -.26, .26, .0, .10, "stone", "#8d9298", .02)
    p.box(-.05, .05, -.05, .05, .1, .5, "paint", IRON, .01)
    p.sweep([(0, -.27, .5), (0, .27, .5)], rrect(-.42, .42, 0, .92, .16, 5), "gloss", "#ff7a1a", up=(0, 0, 1))
    for x in (-.20, .20):
        p.box(x - .15, x + .15, .265, .285, 1.02, 1.07, "paint", "#1c2126", .004)
        p.box(x - .16, x + .16, .265, .30, 1.08, 1.11, "gloss", "#ffa04d", .006)
    # an envelope that everybody knows
    p.box(-.20, .20, .27, .28, .62, .88, "paint", WHITE, .004)
    for s in (-1, 1):
        p.cyl((s * .19, .283, .87), (0, .283, .73), .008, "paint", "#8d9298", 5)
    return p


def peperbus(rng):
    """A round advertising column."""
    p = Part()
    p.lathe([(0, 0), (.78, 0), (.80, .10), (.72, .32), (.68, .38), (0, .38)], "stone", "#6f7a80", 28)
    n = 27
    a = np.arange(n + 1) / n * 2 * PI
    for k in range(3):
        i = slice(k * 9, k * 9 + 10)
        rows = [[(.665 * math.cos(b), .665 * math.sin(b), z) for b in a[i]] for z in (.42, 2.62)]
        uv = [[(1 - q, v) for q in np.linspace(0.02, .98, 10)] for v in (0, 1)]
        p.sheet(rows, "affiche", WHITE, uv, True, flip=True)
    for z in (.38, 2.62):
        p.lathe([(.60, z), (.71, z), (.71, z + .07), (.60, z + .07)], "gloss", "#1f5c46", 28)
    p.lathe([(.0, 2.69), (.70, 2.69), (.88, 2.78), (.86, 2.86), (.62, 3.06), (.30, 3.28), (.12, 3.36), (.10, 3.50), (0, 3.62)], "gloss", "#1f5c46", 28)
    p.lathe([(.70, 2.695), (.80, 2.74), (.80, 2.75)], "glow", rgb("#ffe2ae"), 28)
    p.ball((0, 0, 3.68), .09, "gloss", GOLD, 10, 6)
    return p


def mupi(rng):
    """A lit poster on a foot."""
    p = Part()
    p.box(-.35, .35, -.14, .14, 0, .10, "steel", "#8c949a", .02)
    p.box(-.10, .10, -.07, .07, .1, .62, "gloss", "#2c3238", .02)
    p.sweep([(0, -.11, .6), (0, .11, .6)], rrect(-.70, .70, 0, 1.95, .09, 4), "gloss", "#2c3238", up=(0, 0, 1))
    for s in (-1, 1):
        p.quad((0, s * .115, 1.58), RIGHT * s, UP, 1.24, 1.78, "affiche", (0, 0, 1, 1))
    return p


def bushok(rng):
    """A shelter: glass back, a round roof with plants, a seat, a poster at one end and a big sign with a bus."""
    p = Part()
    for x in (-1.95, 1.95):
        for y in (-.62, .55):
            p.box(x - .04, x + .04, y - .04, y + .04, 0, 2.45, "gloss", "#2c3a4a", .01)
    for k in range(3):
        x = -1.9 + k * 1.28
        p.box(x + .03, x + 1.23, -.63, -.61, .35, 2.15, "darkglass", rgb("#8fc3cc"), 0)
        p.box(x + .03, x + 1.23, -.645, -.595, 1.18, 1.24, "paint", "#ffcf2e", 0)
    p.boxes([[-2.0, 2.0, -.65, -.59, z, z + .05] for z in (.30, 2.15)], "gloss", "#2c3a4a", .01)
    q = [(-.85, 2.45), (.80, 2.45), (.80, 2.52), (.35, 2.66), (-.35, 2.70), (-.85, 2.62)]
    p.sweep([(-2.2, 0, 0), (2.2, 0, 0)], np.array([(y, z) for y, z in q])[::-1] * [-1, 1], "gloss", "#2c3a4a", up=(0, 0, 1), hard=30)
    groen(p, (-2.1, -.7, 2.62), (2.1, .6, 2.80), 420, rng, .12)
    bloesem(p, (-2.0, -.6, 2.72), (2.0, .6, 2.84), 50, rng, ("#ffffff", "#ffd23f", "#ff8ab0"), 1.2)
    p.box(-1.7, .8, -.50, -.14, .46, .52, "wood", "#c89058", .015)
    for x in (-1.4, .5):
        p.box(x - .03, x + .03, -.45, -.2, 0, .46, "steel", "#cfd6da", .01)
    p.box(-1.9, 1.9, -.1, .02, 2.425, 2.45, "glow", rgb("#fff0cf"), 0)
    p.box(1.86, 2.04, -.58, .52, .22, 2.32, "gloss", "#2c3238", .02)
    for s in (-1, 1):
        p.quad((1.95 + s * .095, -.03, 1.27), np.array([0, -s, 0]), UP, 1.0, 1.95, "affiche", (0, 0, 1, 1))
    # the pole with a picture of a bus
    x = -2.55
    p.cyl((x, .45, 0), (x, .45, 3.1), .04, "gloss", "#2c3a4a", 10)
    p.box(x - .36, x + .36, .41, .49, 2.40, 3.12, "gloss", "#ffcf2e", .03)
    for s in (-1, 1):
        y = .45 + s * .05
        p.box(x - .27, x + .27, y - .006, y + .006, 2.60, 2.98, "paint", "#1c3a6c", .004)
        p.boxes([[x - .23 + k * .16, x - .10 + k * .16, y - .011, y + .011, 2.78, 2.93] for k in range(3)], "paint", "#ffffff", 0)
        for w in (-.15, .15):
            p.cyl((x + w, y - .012, 2.60), (x + w, y + .012, 2.60), .06, "paint", "#1c2126", 12)
    return p


def terras(rng, c0, c1, ch):
    """Two tables under parasols between tubs with flowers: 6.4 m wide, 2.4 deep."""
    p = Part()
    for x in (-1.6, 1.6):
        p.put(parasol(c0, c1, 1.45, 2.6), [(x, 0, 0)])
        p.put(table(.42), [(x, 0, 0)])
        for k, a in enumerate((.2, PI * .5 + .3, PI - .1, PI * 1.5 + .2)):
            p.put(chair(ch), [(x + .74 * math.cos(a), .74 * math.sin(a), 0)], a + PI + rng.uniform(-.2, .2))
        for k in range(2):
            a = rng.uniform(0, 6)
            props.glass_drink(p, x + .2 * math.cos(a), .2 * math.sin(a), .74, ("#ff9a2e", "#e8468f", "#7fd84a")[int(rng.integers(0, 3))], 1.3)
        a = rng.uniform(0, 6)
        q = Part()
        cone(q, (0, 0, 0), .26)
        p.lathe([(0, 0), (.10, 0), (.12, .015), (0, .012)], "gloss", WHITE, 14, (x - .12, .10, .745))
        p.ball((x - .12, .10, .80), .05, "gloss", "#ff8fb8", 10, 6)
    for x in (-3.05, 3.05):
        bloembak(p, x - .16, x + .16, -.95, .95, 0, .62, rng, "#6b4a30", (c0, "#ffffff", "#ffd23f"), 1.0, "wood")
    return p


def bloemkuip(rng):
    p = Part()
    p.lathe([(0, 0), (.52, 0), (.56, .06), (.72, .60), (.76, .66), (.72, .72), (.64, .72), (.60, .60), (0, .60)], "stone", "#d9d2c4", 28)
    p.lathe([(.60, .30), (.655, .32), (.67, .40), (.63, .42)], "gloss", "#3f86c8", 28, hard=80)
    groen(p, (-.75, -.75, .55), (.75, .75, 1.25), 420, rng, .18)
    bloesem(p, (-.68, -.68, .75), (.68, .68, 1.28), 90, rng, ("#ff4f8f", "#ffffff", "#ffd23f", "#8a5be0", "#ff7a3f"), 1.5)
    for k in range(9):
        a = k / 9 * 2 * PI
        groen(p, (.66 * math.cos(a) - .12, .66 * math.sin(a) - .12, .18), (.66 * math.cos(a) + .12, .66 * math.sin(a) + .12, .72), 22, rng, .11, droop=1.2)
    return p


def perk(rng):
    """A raised bed with a wooden seat round it: 5 m long."""
    p = Part()
    o = rrect(-2.5, 2.5, -.75, .75, .70, 8)
    i = rrect(-2.12, 2.12, -.40, .40, .38, 8)
    p.plate(o, (i,), .52, .52, "stone", "#d9d2c4")
    q = rrect(-2.46, 2.46, -.71, .71, .66, 8)
    j = rrect(-2.18, 2.18, -.45, .45, .42, 8)
    p.plate(q, (j,), .58, .06, "wood", "#c89058")
    p.plate(i, (), .40, 0, "bark", "#4a3a2c")
    groen(p, (-2.1, -.40, .35), (2.1, .40, 1.05), 900, rng, .20)
    bloesem(p, (-2.0, -.45, .7), (2.0, .50, 1.10), 150, rng, ("#ff4f8f", "#ffffff", "#ffd23f", "#8a5be0", "#ff7a3f"), 1.5)
    for s in (-1, 1):
        p.box(-1.9, 1.9, s * .76, s * .74, .06, .10, "glow", rgb("#ffdca0"), 0)
    return p


def kiosk(rng):
    """A little round house that sells ice cream and lemonade."""
    p, n = Part(), 8
    a = np.arange(n) / n * 2 * PI + PI / 8
    o = np.column_stack([1.35 * np.cos(a), 1.35 * np.sin(a)])
    p.plate(np.column_stack([1.5 * np.cos(a), 1.5 * np.sin(a)]), (), .12, .12, "stone", "#b9b2a6")
    p.plate(o, (), 1.02, .90, "gloss", "#2aa7c9", "gloss", "#2aa7c9")
    p.plate(np.column_stack([1.52 * np.cos(a), 1.52 * np.sin(a)]), (), 1.10, .08, "wood", "#c89058")
    p.plate(o * .72, (), 2.40, 1.35, "paint", "#fff3dc")
    for x, y in o * .97:
        p.cyl((x, y, 1.1), (x, y, 2.45), .045, "gloss", WHITE, 8)
    for k in range(n):
        q0, q1 = o[k], o[(k + 1) % n]
        for t, c in ((.2, "#ff8fb8"), (.5, "#fff0c4"), (.8, "#7fd8b0")):
            x, y = (q0 + (q1 - q0) * t) * 1.02
            p.lathe([(0, 0), (.07, 0), (.10, .16), (0, .16)], "gloss", "#e8a94e", 10, (x, y, 1.10))
            p.ball((x, y, 1.33), .10, "gloss", c, 10, 6)
    m = 16
    b = np.arange(m + 1) / m * 2 * PI
    rows = [[(r * math.cos(t), r * math.sin(t), z) for t in b] for r, z in ((1.95, 2.40), (1.45, 2.78), (.75, 3.15), (.10, 3.62))]
    cols = np.array([[rgb("#ff5f8f" if j % 2 else "#fff6ea") for j in range(m)] for _ in range(3)])
    p.sheet(rows, "fabric", cols, smooth=False, two=True)
    v = [[(1.95 * math.cos(t), 1.95 * math.sin(t), z) for t in b] for z in (2.40, 2.16)]
    p.sheet(v, "fabric", np.array([[rgb("#fff6ea" if j % 2 else "#ff5f8f") for j in range(m)]]), smooth=False, two=True)
    c = np.arange(24) / 24 * 2 * PI
    bulbs(p, np.column_stack([1.98 * np.cos(c), 1.98 * np.sin(c), np.full(24, 2.40)]), .045)
    q = Part()
    q.merge(beeld(1).moved((0, 0, 0), 0, 1.0))
    p.put(q, [(0, 0, 3.55)], 0, .62)
    return p


def kraam(rng, kind):
    """A market stall under striped cloth."""
    p = Part()
    c = (("#d8342c", "#fff6ea"), ("#2f8f4e", "#fff6ea"), ("#2f7fd8", "#fff6ea"), ("#f0922c", "#fff6ea"))[kind]
    for x in (-1.75, 1.75):
        for y in (-.9, .9):
            p.cyl((x, y, 0), (x, y, 2.5 if y < 0 else 2.2), .035, "wood", "#a87848", 8)
    rows = lambda x: [(x, -1.05, 2.42), (x, 0, 2.72), (x, 1.05, 2.30)]
    e = np.linspace(-1.95, 1.95, 12)
    for k in range(11):
        P = [[a, b] for a, b in zip(rows(e[k]), rows(e[k + 1]))]
        p.sheet(P, "fabric", c[k % 2], None, False, two=True)
        z0 = 2.30
        p.sheet([[(e[k], 1.05, z0), (e[k + 1], 1.05, z0)], [(e[k], 1.09, z0 - .24), (e[k + 1], 1.09, z0 - .24)]], "fabric", c[k % 2], None, False, two=True)
    p.box(-1.8, 1.8, -.55, .85, .72, .78, "wood", "#b98a55", .012)
    p.box(-1.8, 1.8, .83, .87, .10, .74, "fabric", c[0], .01)
    p.box(-1.8, 1.8, -.55, -.51, .10, .74, "fabric", c[0], .01)
    goods = {0: (("#e2262c", .055), ("#7fc83a", .055), ("#ff9a1c", .06), ("#ffd92e", .055), ("#8a2f6a", .035)),
             1: (("#ffcf4a", .11), ("#f0b43a", .12), ("#ffe08a", .10)), 2: (("#e8a25a", .07), ("#c97f3a", .08), ("#f0c890", .06)), 3: ()}[kind]
    if kind == 3:                                       # flowers in buckets
        for x in np.linspace(-1.5, 1.5, 6):
            for y, z in ((.55, .78), (.05, .95)):
                p.lathe([(0, 0), (.13, 0), (.17, .28), (.15, .28), (0, .22)], "steel", "#cfd6da", 14, (x, y, z))
                col = ("#ff4f8f", "#ffd23f", "#ffffff", "#e8362f", "#a56be8", "#ff9a3f")[int(rng.integers(0, 6))]
                groen(p, (x - .20, y - .2, z + .2), (x + .20, y + .2, z + .50), 60, rng, .12)
                bloesem(p, (x - .20, y - .2, z + .40), (x + .20, y + .22, z + .62), 26, rng, (col,), 1.7)
        p.box(-1.7, 1.7, -.25, .28, .78, .95, "wood", "#a87848", .01)
    else:
        n = len(goods)
        for k in range(n * 2):
            col, r = goods[k % n]
            x0 = -1.7 + k * 3.4 / (2 * n)
            w = 3.4 / (2 * n) - .06
            p.box(x0, x0 + w, -.45, .80, .78, .86, "wood", "#a87848", .008)
            m = int(w * 1.2 / (r * r * 3.2))
            at = np.column_stack([rng.uniform(x0 + r, x0 + w - r, m), rng.uniform(-.42 + r, .78 - r, m), .86 + r * .8 + rng.uniform(0, r * .9, m)])
            q = Part()
            if kind == 1:
                q.lathe([(0, -r * .45), (r * 1.2, -r * .45), (r * 1.3, 0), (r * 1.2, r * .45), (0, r * .45)], "gloss", col, 14)
            else:
                q.ball((0, 0, 0), r, "gloss", col, 9, 6)
            sh = rng.uniform(.85, 1.12, m)
            p.put(q, at, rng.uniform(0, 6, m), sh)
    for x in (-1.1, 0, 1.1):
        p.cyl((x, .1, 2.58), (x, .1, 2.18), .008, "paint", IRON, 4)
        p.ball((x, .1, 2.12), .08, "glow", rgb("#ffe2ae"), 10, 6)
    return p


def lantaarn(rng):
    """An iron street lamp with two hanging baskets of flowers."""
    p = Part()
    p.lathe([(0, 0), (.24, 0), (.24, .12), (.17, .20), (.15, .62), (.09, .74), (.07, 1.0), (.055, 4.2), (.10, 4.3), (.05, 4.36), (.045, 4.62)], "paint", "#1f4a3c", 16)
    for s in (-1, 1):
        p.pipe(curve([(0, 0, 3.2), (s * .30, 0, 3.42), (s * .62, 0, 3.30)], 10), .018, "paint", "#1f4a3c", 6)
        p.cyl((s * .62, 0, 3.30), (s * .62, 0, 3.02), .006, "paint", IRON, 4)
        p.lathe([(0, 2.70), (.16, 2.76), (.24, 2.96), (.0, 2.94)], "bark", "#6b4a30", 14, (s * .62, 0, 0))
        groen(p, (s * .62 - .32, -.32, 2.72), (s * .62 + .32, .32, 3.14), 170, rng, .13, droop=.7)
        bloesem(p, (s * .62 - .30, -.30, 2.80), (s * .62 + .30, .32, 3.16), 46, rng, ("#ff4f8f", "#ffffff", "#e8362f", "#a56be8"), 1.3)
    p.lathe([(0, 4.62), (.13, 4.62), (.23, 5.02), (.0, 5.02)], "lamp", rgb("#ffe9bd"), 6, hard=20)
    p.lathe([(.0, 5.02), (.27, 5.02), (.20, 5.12), (.06, 5.26), (.0, 5.40)], "paint", "#1f4a3c", 6, hard=20)
    for k in range(6):
        a = k / 6 * 2 * PI
        p.cyl((.13 * math.cos(a), .13 * math.sin(a), 4.62), (.235 * math.cos(a), .235 * math.sin(a), 5.02), .010, "paint", "#1f4a3c", 5)
    return p


def klok(rng):
    """A clock on a post."""
    p = Part()
    p.lathe([(0, 0), (.34, 0), (.34, .15), (.20, .30), (.12, .9), (.08, 1.1), (.07, 3.3), (.16, 3.42), (0, 3.45)], "gloss", "#1c3a6c", 18)
    q = Part()
    q.lathe([(0, -.20), (.58, -.20), (.66, -.14), (.66, .14), (.58, .20), (0, .20)], "gloss", "#1c3a6c", 32)
    q.lathe([(0, .202), (.55, .202)], "lamp", rgb("#fff6df"), 32)
    for k in range(12):
        a = k / 12 * 2 * PI
        R = rotz(a)
        q.put(Part().box(.42, .52, -.02 if k % 3 else -.035, .02 if k % 3 else .035, .203, .215, "paint", "#1c2126", 0), [(0, 0, 0)], R=R)
    q.put(Part().box(-.06, .30, -.03, .03, .216, .228, "paint", "#1c2126", 0), [(0, 0, 0)], R=rotz(PI * .85))
    q.put(Part().box(-.08, .46, -.02, .02, .229, .24, "paint", "#1c2126", 0), [(0, 0, 0)], R=rotz(PI * .5))
    for s in (1, -1):
        p.put(q, [(0, 0, 4.05)], R=np.array([[float(s), 0, 0], [0, 0, float(s)], [0, 1.0, 0]]))
    p.lathe([(0, 4.68), (.16, 4.70), (.10, 4.82), (.04, 5.05), (0, 5.10)], "gloss", GOLD, 14)
    return p


def bak(rng):
    p = Part()
    p.lathe([(0, 0), (.24, 0), (.27, .06), (.27, .82), (.20, .82), (.20, .5), (0, .5)], "gloss", "#2a9d6a", 18)
    p.lathe([(.27, .60), (.285, .60), (.285, .68), (.27, .68)], "gloss", "#ffcf2e", 18)
    p.lathe([(0, 1.12), (.30, 1.06), (.32, 1.0), (.0, 1.0)][::-1], "gloss", "#2a9d6a", 18)
    for k in range(3):
        a = k * 2 * PI / 3
        p.cyl((.24 * math.cos(a), .24 * math.sin(a), .80), (.24 * math.cos(a), .24 * math.sin(a), 1.02), .014, "steel", "#cfd6da", 6)
    return p


def paaltje(rng):
    p = Part()
    p.lathe([(0, 0), (.10, 0), (.10, .10), (.065, .14), (.06, .78), (.09, .82), (.10, .92), (.05, 1.0), (0, 1.02)], "paint", IRON, 14)
    p.lathe([(.062, .60), (.068, .60), (.068, .72), (.062, .72)], "glowpaint", rgb("#ffffff", .5), 14)
    return p


def reclame(rng):
    """A billboard for a roof: 12 by 6 m on a steel frame, both sides, with lamps along the bottom."""
    p = Part()
    p.box(-6.2, 6.2, -.35, .35, 2.2, 8.7, "gloss", "#2c3238", .05)
    for s in (-1, 1):
        p.quad((0, s * .37, 5.45), RIGHT * s, UP, 11.9, 6.0, "bord", (0, 0, 1, 1))
        for x in np.linspace(-5, 5, 5):
            p.cyl((x, s * .35, 2.35), (x, s * 1.2, 2.15), .03, "steel", "#aeb7bd", 6)
            p.box(x - .25, x + .25, s * 1.12, s * 1.32, 2.12, 2.22, "glow", rgb("#fff0cf"), .02)
    for x in (-5, -1.7, 1.7, 5):
        p.cyl((x, 0, 0), (x, 0, 2.3), .14, "paint", "#5d666d", 8)
        for s in (-1, 1):
            p.cyl((x, s * 1.6, 0), (x, 0, 2.4), .07, "paint", "#5d666d", 7)
    return p


def scherm(rng):
    """The wall of lights: 16 by 8 m with a glowing edge, to hang on a tower."""
    p = Part()
    p.box(-8.4, 8.4, -.55, 0, -.4, 8.4, "gloss", "#1c2126", .06)
    p.quad((0, .02, 4.0), RIGHT, UP, 16.0, 8.0, "scherm", (0, 0, 1, 1))
    for a in ([-8.42, 8.42, -.02, .10, -.44, -.30], [-8.42, 8.42, -.02, .10, 8.30, 8.44], [-8.42, -8.28, -.02, .10, -.44, 8.44], [8.28, 8.42, -.02, .10, -.44, 8.44]):
        p.boxes([a], "lamp", rgb("#7fe0ff"), .02)
    return p


def schildering(rng):
    """A painting on a blind wall: 8 by 12 m."""
    p = Part()
    p.box(-4.15, 4.15, -.10, .10, -.15, 12.15, "stone", "#efe8d8", .03)
    p.quad((0, .105, 6.0), RIGHT, UP, 8.0, 12.0, "muurplaat", (0, 0, 1, 1))
    for x in (-2.6, 0, 2.6):
        p.pipe(curve([(x, .1, 12.2), (x, .7, 12.5), (x, 1.0, 12.2)], 8), .03, "paint", IRON, 6)
        p.lathe([(0, -.05), (.18, -.05), (.10, .10), (0, .12)], "glow", rgb("#ffe7b8"), 12, (x, 1.0, 12.15))
    return p


def slinger(rng):
    """Eleven metres of coloured bulbs over a street; it hangs through in the middle. Along x."""
    p = Part()
    garland(p, (-11, 0, 0), (11, 0, 0), 1.5, .62, ("#ff5f5f", "#ffd23f", "#5fe08a", "#5fb8ff", "#ff8fd8"), .085)
    return p


def poort(rng):
    """The way into a courtyard, 7.8 m wide: two posts with lamps and an iron arch full of flowers."""
    p = Part()
    for s in (-1, 1):
        x = s * 3.55
        p.box(x - .36, x + .36, -.36, .36, 0, .45, "stone", "#a9a39a", .03)
        p.box(x - .29, x + .29, -.29, .29, .45, 3.9, "gevel", WHITE, 0)
        p.box(x - .38, x + .38, -.38, .38, 3.9, 4.12, "stone", "#fffaf0", .03)
        p.ball((x, 0, 4.42), .32, "glow", rgb("#ffe6b0"), 16, 10)
        for z in (1.4, 2.6):
            p.box(x - .32, x + .32, -.32, .32, z, z + .10, "stone", "#efe8d8", .015)
    t = np.linspace(0, PI, 25)
    for r, dy in ((0, -.22), (0, .22), (.42, -.22), (.42, .22)):
        p.pipe(np.column_stack([3.3 * np.cos(t), np.full(25, dy), 3.75 + r + 1.25 * np.sin(t)]), .03, "paint", "#1f4a3c", 7)
    for k in range(1, 24, 2):
        a = t[k]
        for dy in (-.22, .22):
            p.cyl((3.3 * math.cos(a), dy, 3.75 + 1.25 * math.sin(a)), (3.3 * math.cos(a), dy, 4.17 + 1.25 * math.sin(a)), .016, "paint", "#1f4a3c", 5)
    for k in range(24):
        a = t[k] + .06
        c = np.array([3.3 * math.cos(a), 0, 3.98 + 1.25 * math.sin(a)])
        groen(p, c - [.34, .38, .26], c + [.34, .38, .34], 46, rng, .19)
        bloesem(p, c - [.34, .40, .22], c + [.34, .42, .36], 9, rng, ("#ff4f8f", "#ffffff", "#ff9ad0"), 1.6)
    bulbs(p, np.column_stack([3.3 * np.cos(t[1:-1]), np.full(23, .30), 3.70 + 1.25 * np.sin(t[1:-1])]), .06, "#ffe2a0")
    return p


def alle(parts):
    mk = lambda n: np.random.default_rng(n)
    for k, (n, f) in enumerate(dict(Rooster=rooster, Bank=bank, Rek=rek, Brievenbus=brievenbus, Peperbus=peperbus, Mupi=mupi, Bushok=bushok, Bloemkuip=bloemkuip, Perk=perk, Kiosk=kiosk,
                                    Lantaarn=lantaarn, Klok=klok, Bak=bak, Paaltje=paaltje, Reclame=reclame, Scherm=scherm, Schildering=schildering, Slinger=slinger, Poort=poort).items()):
        parts[n] = f(mk(300 + k))
    for k, (a, b, c) in enumerate((("#e8452e", "#fff6e2", "#36a6c8"), ("#2f8f6a", "#fff6e2", "#ffcf2e"), ("#ff8fb8", "#ffffff", "#7fd8b0"))):
        parts["Terras%d" % (k + 1)] = terras(mk(340 + k), a, b, c)
    for k in range(4):
        parts["Kraam%d" % (k + 1)] = kraam(mk(350 + k), k)
