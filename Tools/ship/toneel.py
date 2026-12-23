"""The stage of the ship's theatre, behind the red curtain at the north end of the promenade, where he himself is the star (IslandToneel.cpp,
IslandToneelShow.cpp). The stage: x -6.2..6.2, y -43.5..-36, floor at Z + .5. What moves is modelled around its own origin and placed by
IslandThuis.inl: the two halves of the curtain, two rows of cardboard waves with a cardboard ship between them, a rabbit, doves and the
golden stars round the frame that light one by one while the hall gets warmer."""
import math
import numpy as np
import layout as L
from kit import *

Z = L.Z_PROM + .5
Y0, Y1 = -43.5, -36.0
HALF = 6.2
GOLD = "#f2cf7a"
UP = np.array([[-1.0, 0, 0], [0, 0, 1], [0, 1, 0]])            # a flat drawing stood up, its face to the hall (+y)
HAT = (3.3, -40.7, Z + .86)                                     # the table with the hat stands at the back


def card(outline, thick, col, edge="#c9a26a"):
    """A cut-out of painted board that stands with its face to the hall, x as drawn."""
    p = Part()
    o = np.array(outline, float) * [-1, 1]
    p.plate(o, (), 0, thick, "paint", col, sidecol=rgb(edge))
    return Part().put(p, [(0, 0, 0)], R=UP)


def star(r, r2, n=5, turn=PI / 2):
    a = turn + np.arange(2 * n) * PI / n
    q = np.where(np.arange(2 * n) % 2 == 0, r, r2)
    return np.column_stack([q * np.cos(a), q * np.sin(a)])


def room(t):
    rng = np.random.default_rng(77)
    # floor of boards, a little gloss, with a white star in the middle where he starts
    for k in range(18):
        a = -HALF + k * 2 * HALF / 18
        g = rng.uniform(.88, 1.06)
        t.box(a + .004, a + 2 * HALF / 18 - .004, Y0, Y1 + .001, Z - .14, Z, "wood", (.60 * g, .33 * g, .15 * g, 1), 0)
    s = Part()
    s.plate(star(.62, .27), (), Z + .004, 0, "paint", "#fff3c8")
    t.put(s, [(0, -38.4, 0)])
    # night behind it: from violet low down to deep blue, and dark sides
    zs = np.linspace(Z, Z + 6.4, 9)
    low, high = np.array(rgb("#b04a9e")), np.array(rgb("#101a5a"))
    for a, b, k in zip(zs, zs[1:], range(8)):
        f = ((k + .5) / 8) ** .7
        t.add("paint", np.array([(-HALF, Y0, a), (HALF, Y0, a), (HALF, Y0, b), (-HALF, Y0, b)]), np.array([(0, 2, 1), (0, 3, 2)]), None, None, low * (1 - f) + high * f)
    for s_ in (-1, 1):
        t.box(s_ * HALF, s_ * (HALF + .1), Y0, Y1, Z, Z + 6.4, "paint", "#241226", 0)
    t.box(-HALF, HALF, Y0, Y1, Z + 6.2, Z + 6.4, "paint", "#150c1c", 0)
    # stars that burn, a moon with a smile, clouds on strings
    for k in range(64):
        x, z = rng.uniform(-6, 6), Z + 6.2 - 4.4 * rng.random() ** 1.3
        if math.hypot(x + 3.1, z - Z - 4.4) > 1.1:
            t.ball((x, Y0 + .03, z), rng.uniform(.018, .045), "lamp", rgb(["#ffffff", "#ffe9a8", "#bfe0ff"][k % 3]), 6, 4)
    a = np.linspace(.32 * PI, 1.68 * PI, 26)
    out = np.column_stack([np.cos(a), np.sin(a)]) * .92
    inn = np.column_stack([np.cos(a[::-1]) * .74 + .36, np.sin(a[::-1]) * .80])
    moon = Part().put(card(np.concatenate([out, inn[1:-1]]), .05, "#ffe07a"), [(-3.1, Y0 + .5, Z + 4.4)])
    t.merge(moon)
    t.ball((-3.62, Y0 + .56, Z + 4.62), .055, "gloss", "#3a2a18", 10, 6)
    for x, y, z, s in ((1.2, Y0 + .8, Z + 4.7, 1.0), (4.1, Y0 + .65, Z + 3.9, .8), (-.9, Y0 + .7, Z + 3.7, .62)):
        c = []
        for v in np.linspace(0, PI, 25):
            r = 1 + .22 * abs(math.sin(v * 3))
            c.append((r * math.cos(v) * s, r * math.sin(v) * .52 * s))
        t.merge(Part().put(card(c, .05, "#eef4ff"), [(x, y, z)]))
        for d in (-.45, .45):
            t.cyl((x + d * s, y, z + .4 * s), (x + d * s, y, Z + 6.2), .006, "steel", "#8890a0", 4, caps=False)
    t.cyl((-3.1, Y0 + .5, Z + 5.2), (-3.1, Y0 + .5, Z + 6.2), .006, "steel", "#8890a0", 4, caps=False)
    # red side curtains, two behind each other, so that nobody looks into the corners
    for y, w in ((-37.2, .95), (-39.8, 1.15)):
        for s_ in (-1, 1):
            xs = np.linspace(HALF - w, HALF, 40)
            wav = y + .07 * np.sin((xs - HALF) * 19)
            t.sheet([np.column_stack([s_ * xs, wav, np.full(40, Z + .01)]), np.column_stack([s_ * xs, wav, np.full(40, Z + 6.2)])], "fabric", "#9c1626", two=True)
    # bars with lamps
    for y in (-37.0, -39.4):
        t.cyl((-HALF, y, Z + 5.75), (HALF, y, Z + 5.75), .035, "steel", "#5a6068", 8)
        for k in range(7):
            x = -4.2 + k * 1.4
            c = ["#ff4a3a", "#ffc21f", "#3fc24c", "#ffffff", "#2fa4ff", "#b45cff", "#ff7ac0"][k]
            t.cyl((x, y, Z + 5.72), (x, y, Z + 5.62), .02, "steel", "#5a6068", 6)
            t.lathe([(.05, .16), (.10, .12), (.12, -.10), (.135, -.12)][::-1], "paint", "#26282e", 14, (x, y, Z + 5.48))
            t.lathe([(.118, -.09), (.0001, -.075)], "lamp", rgb(c), 14, (x, y, Z + 5.48))
    # footlights along the edge: little shells
    for x in np.linspace(-5.1, 5.1, 13):
        t.lathe([(.0001, 0), (.09, 0), (.10, .03), (.085, .09), (.0001, .11)], "steel", GOLD, 12, (x, -35.16, Z))
        t.ball((x, -35.26, Z + .06), .052, "lamp", rgb("#ffe2a0"), 8, 5)
    # the table of the magician, a cloth with stars over it, and his hat
    x, y, z = HAT
    t.lathe([(.36, .0), (.37, -.02), (.40, -.40), (.44, -.84)][::-1], "fabric", "#2b2f8f", 28, (x, y, z))
    t.lathe([(.0001, .004), (.36, .004), (.365, -.02)][::-1], "fabric", "#343aa8", 28, (x, y, z))
    for k in range(7):
        a = k * 2 * PI / 7 + .2
        s = Part().put(card(star(.075, .034), .006, "#ffd54a"), [(0, 0, 0)])
        t.put(s, [(x + .405 * math.cos(a), y + .405 * math.sin(a), z - .45 - .12 * (k % 2))], yaw=a - PI / 2)
    t.lathe([(.25, 0), (.25, .015), (.155, .02), (.15, .05), (.158, .33), (.165, .335), (.15, .33), (.14, .06), (.0001, .06)], "fabric", "#15161c", 28, (x, y, z + .005))
    t.lathe([(.1535, .05), (.1545, .11)], "fabric", "#e2262c", 28, (x, y, z + .005))


def curtain(t):
    """Half of the front curtain, hung from its outer edge at x 0 to x -5.4 (the right half; the other one is turned by the scale)."""
    n = 150
    xs = np.linspace(0, -5.45, n)
    f = xs * 8.8
    top = np.column_stack([xs, .09 * np.sin(f) + .035 * np.sin(f * 1.9), np.full(n, 5.35)])
    low = np.column_stack([xs, .13 * np.sin(f) + .05 * np.sin(f * 1.9 + .4), np.full(n, .03)])
    mid = (top + low) / 2
    for a, b, c in ((low, mid, "#b81a2a"), (mid, top, "#c21f2e")):
        t.sheet([a, b], "fabric", c, two=True)
    hem = low + [0, .012, .02]
    t.sheet([hem, hem + [0, 0, .20]], "steel", GOLD, two=True)


def waves(t, seed, h, col, foam):
    """A row of waves, 15 m long, that the game slides to and fro."""
    x = np.linspace(-7.5, 7.5, 181)
    u = (x * .8 + seed) % 1.0
    top = h * (.62 + .38 * np.abs(np.sin((x * .8 + seed) * PI)) ** .8)
    o = np.concatenate([np.column_stack([x, top]), [(7.5, 0), (-7.5, 0)]])
    t.merge(card(o, .04, col))
    crest = np.concatenate([np.column_stack([x, top + .006]), np.column_stack([x, top - .055 - .05 * np.sin(u * PI)])[::-1]])
    t.merge(Part().put(card(crest, .008, foam), [(0, .012, 0)]))


def boat(t):
    """His own ship, sawn out of board, 3.1 m."""
    def on(o, y, col, th=.03):
        t.merge(Part().put(card(o, th, col), [(0, y, 0)]))
    on([(-1.45, .72), (-1.30, .12), (1.18, .12), (1.58, .78)], 0, "#ffffff")
    on([(-1.42, .60), (-1.40, .50), (1.36, .50), (1.43, .60)], .006, "#1f6fd0", .006)
    for k, (a, b, z) in enumerate(((-1.25, 1.15, .72), (-1.12, .92, .96), (-.98, .70, 1.20))):
        on([(a, z), (b, z), (b - .08, z + .23), (a, z + .23)], -.01 - .004 * k, ["#f4f7fa", "#ffffff", "#f4f7fa"][k])
        for x in np.arange(a + .16, b - .16, .23):
            t.lathe([(.0001, 0), (.052, 0)], "lamp", rgb("#ffe39a"), 10, (0, 0, 0)) if False else None
            q = Part()
            q.plate(star(.05, .05, 6), (), 0, 0, "lamp", rgb("#ffe39a"))
            t.merge(Part().put(q, [(x, .012, z + .12)], R=UP))
    for x in (-.55, -.08):
        on([(x - .13, 1.43), (x + .15, 1.43), (x + .09, 1.86), (x - .17, 1.86)], -.02, "#e2262c")
        on([(x - .16, 1.70), (x + .115, 1.70), (x + .09, 1.86), (x - .17, 1.86)], -.012, "#22262e", .006)
    # a smiling face at the bow
    for x, z, r, c in ((1.02, .42, .055, "#22262e"), (.80, .42, .055, "#22262e")):
        q = Part(); q.plate(star(r, r, 8), (), 0, 0, "paint", c); t.merge(Part().put(q, [(x, .010, z)], R=UP))
    a = np.linspace(PI * 1.12, PI * 1.88, 12)
    smile = np.concatenate([np.column_stack([np.cos(a) * .17, np.sin(a) * .13]), np.column_stack([np.cos(a) * .135, np.sin(a) * .095])[::-1]]) + [.91, .37]
    on(smile, .010, "#22262e", .004)


def rabbit(t):
    """White, with one ear that hangs; it sits on z 0 and looks at the hall (+y)."""
    W_ = "#fbfaf7"
    t.lathe([(.0001, 0), (.10, .01), (.125, .07), (.105, .16), (.06, .21), (.0001, .22)], "fabric", W_, 18)
    t.lathe([(.0001, -.085), (.06, -.07), (.092, -.015), (.088, .035), (.05, .08), (.0001, .09)], "fabric", W_, 18, (0, .02, .29))
    t.pipe([(-.035, .01, .35), (-.05, -.005, .45), (-.045, -.012, .56)], .026, "fabric", W_, 8)
    t.pipe([(.035, .01, .35), (.055, -.005, .46), (.085, .03, .52), (.115, .06, .47)], .025, "fabric", W_, 8)
    t.pipe([(-.036, .024, .39), (-.049, .012, .47), (-.046, .008, .54)], .013, "fabric", "#f7a8b8", 6)
    for s in (-1, 1):
        t.ball((s * .042, .098, .315), .0145, "gloss", "#1b1414", 10, 6)
        t.ball((s * .046, .109, .320), .005, "lamp", rgb("#ffffff"), 6, 4)
        t.ball((s * .022, .108, .268), .024, "fabric", W_, 8, 5)
        t.ball((s * .06, .10, .10), .030, "fabric", W_, 8, 5)
        for k in (-1, 0, 1):
            t.cyl((s * .035, .115, .272), (s * .13, .11, .272 + k * .018), .0012, "paint", "#cfcac0", 3, caps=False)
    t.ball((0, .120, .286), .014, "gloss", "#f0788c", 8, 5)
    t.box(-.012, .012, .108, .118, .236, .256, "paint", "#ffffff", 0)
    for s in (-1, 1):                                                        # a red bow tie
        t.lathe([(.0001, 0), (.034, .012), (.034, .03), (.0001, .042)], "gloss", "#e2262c", 8, (s * .035, .10, .195))


def dove(parts):
    b = parts["Duif"]
    b.sweep([(-.17, 0, -.01), (-.10, 0, 0), (0, 0, 0), (.09, 0, .02), (.13, 0, .035)], [(math.cos(a) * .05, math.sin(a) * .05) for a in np.arange(10) * PI / 5], "fabric", "#ffffff", scale=[.25, .8, 1.0, .75, .4])
    b.ball((.155, 0, .055), .036, "fabric", "#ffffff", 10, 6)
    b.cyl((.185, 0, .052), (.212, 0, .046), .010, "gloss", "#f2a03a", 6, r2=.002)
    for s in (-1, 1):
        b.ball((.170, s * .029, .064), .006, "gloss", "#1b1414", 6, 4)
    b.sheet([[(-.15, -.02, 0), (-.15, .02, 0)], [(-.29, -.085, .004), (-.29, .085, .004)]], "fabric", "#f2f4f8", two=True)
    w = parts["Duifvleugel"]                                                # both wings as a V: the game folds them up and down by their height
    for s in (-1, 1):
        w.sheet([[(.07, s * .03, 0), (.075, s * .16, .10), (.015, s * .31, .19)], [(-.09, s * .03, 0), (-.085, s * .17, .10), (-.06, s * .32, .195)]], "fabric", "#ffffff", two=True)


def scoops(parts):
    """Six tastes of ice: a ball with a ragged skirt where the spoon left it. The origin is the middle."""
    rng = np.random.default_rng(12)
    for k, (c, bits) in enumerate((("#f0728c", "#c22a48"), ("#fbe7b0", "#f0cf7a"), ("#5a3320", "#2c170d"), ("#a8dfae", "#5a3320"), ("#63b7f2", "#ffffff"), ("#ff9a3c", "#ffd25a"))):
        p = parts["Bol%d" % k]
        n, m = 22, 9
        rows = []
        for i in range(m + 1):
            t = -PI * .42 + (PI * .92) * i / m
            r, z = .068 * math.cos(t), .062 * math.sin(t)
            a = np.arange(n) * 2 * PI / n
            w = 1 + .025 * np.sin(a * 5 + k + i) + .02 * rng.uniform(-1, 1, n) + (.16 * (1 + .5 * np.sin(a * 7 + k)) if i == 1 else 0)
            rows.append(np.column_stack([r * w * np.cos(a), r * w * np.sin(a), np.full(n, z) - (.006 * np.sin(a * 7 + k) if i == 1 else 0)]))
        p.sheet(np.array(rows), "fabric", c, closed_v=True, flip=True)
        for j in range(16 if k != 1 else 5):
            t, a = rng.uniform(-.2, 1.35), rng.uniform(0, 2 * PI)
            q = np.array([math.cos(t) * math.cos(a) * .0675, math.cos(t) * math.sin(a) * .0675, math.sin(t) * .0615])
            d = unit(np.cross(q, rng.normal(size=3)))
            p.cyl(q - d * .007, q + d * .007, .0028, "gloss", bits if k != 4 else ["#ff5a7a", "#ffe04a", "#ffffff", "#5ad06a"][j % 4], 5)


def make(parts, origins):
    scoops(parts)
    room(parts["Toneel"])
    curtain(parts["Doek"])
    waves(parts["GolfA"], .0, 1.05, "#1d4fae", "#bfe0ff")
    waves(parts["GolfB"], .45, .78, "#2f86dc", "#eaf6ff")
    boat(parts["Bootje"])
    rabbit(parts["Konijn"])
    dove(parts)
    parts["Toneelnacht"].merge(card(star(.135, .062), .03, "#7a2a34"))             # the same star before it is lit
    s = parts["Toneelster"]
    s.merge(card(star(.135, .062), .03, "#f2cf7a"))
    g = Part()
    g.plate(star(.115, .052), (), 0, 0, "lamp", rgb("#ffd34a"))
    s.merge(Part().put(g, [(0, .004, 0)], R=UP))
