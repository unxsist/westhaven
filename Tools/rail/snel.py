"""The fast electric train "Zilvermeeuw": yellow and blue, a long nose, big windows, doors that slide and a cab with screens."""
from werk import *

YEL, BLU, BAND, GREY, WHT = "#f8c012", "#1c4fa3", "#11161c", "#3c4248", "#f4f6f7"
W, TOP, ZW0, ZW1, ZD = 1.46, 3.80, 1.86, 2.80, 3.02            # half width, roof, windows, top of the doors
DOOR = .68                                                      # half a doorway
WHEEL = .46


def roof_line(n=17, off=0.):
    """The roof from the top of the windows on the right, over, to the left (y, z)."""
    t = np.linspace(0, PI, n)
    e = 2.7
    c, s = np.cos(t), np.sin(t)
    r = (np.abs(c) ** e + np.abs(s) ** e) ** (-1 / e)
    return np.stack([(W + off) * r * c, ZD + (TOP - ZD + off) * r * s], 1)


def shell(p, g, x0, x1, doors, windows, blue, lining=True):
    """The straight part of a carriage: walls with real windows and doorways, roof, skirt, floor, ceiling."""
    zs = .95
    for s in (-1, 1):
        cut = sorted(doors)
        # the wall below the windows, broken by the doorways
        edges = [x0] + [v for d in cut for v in (d - DOOR, d + DOOR)] + [x1]
        for a, b in zip(edges[::2], edges[1::2]):
            if b - a < .02:
                continue
            plaat(p, rect(a, b, zs, 1.30), (), W, s, .05, "lak", blue)
            plaat(p, rect(a, b, 1.30, 1.36), (), W, s, .05, "lak", WHT)
            plaat(p, rect(a, b, 1.36, 1.78), (), W, s, .05, "lak", YEL)
            hs = [rrect(u, v, ZW0, ZW1, .13) for u, v in windows if a < (u + v) / 2 < b]
            plaat(p, rect(a, b, 1.78, 2.90), hs, W, s, .05, "gloss", BAND)
            plaat(p, rect(a, b, 2.90, ZD), (), W, s, .05, "lak", YEL)
            if lining:
                plaat(p, rect(a + .0, b - .0, FLOOR, ZD), hs, W - .06, s, .0, "lak", "#eceae4")if False else lining_(p, a, b, hs, s)
            for u, v in windows:
                if a < (u + v) / 2 < b:
                    plaat(p, rrect(u - .02, v + .02, ZW0 - .02, ZW1 + .02, .15), [rrect(u + .015, v - .015, ZW0 + .015, ZW1 - .015, .115)], W + .006, s, .10, "gloss", "#2a3138")
                    g.quad(((u + v) / 2, s * (W - .02), (ZW0 + ZW1) / 2), (s * 1.0, 0, 0), (0, 0, 1), v - u, ZW1 - ZW0, "glas", (0, 0, 1, 1), rgb("#cfe0e6"))
        for d in cut:                                            # the lintel and the frame of a doorway, a light over it, its step
            plaat(p, rect(d - DOOR, d + DOOR, ZD - .07, ZD), (), W, s, .05, "lak", YEL)
            plaat(p, rrect(d - DOOR - .05, d + DOOR + .05, FLOOR - .06, ZD - .02, .10), [rrect(d - DOOR, d + DOOR, FLOOR, ZD - .07, .06)], W + .012, s, .12, "lak", "#d7dadd")
            p.box(d - .3, d + .3, s * (W + .0), s * (W + .02), ZD - .005, ZD + .035, "schijn", "#ffb52e", .006)
            p.box(d - DOOR, d + DOOR, min(s * (W - .1), s * (W + .16)), max(s * (W - .1), s * (W + .16)), FLOOR - .05, FLOOR - .005, "ijzer", "#c9a227", .012)
            p.cyl((d + DOOR + .14, s * W, 1.62), (d + DOOR + .14, s * (W + .02), 1.62), .05, "chroom", WHITE, 16)              # the button
            p.cyl((d + DOOR + .14, s * W, 1.62), (d + DOOR + .14, s * (W + .028), 1.62), .034, "schijn", "#49e06a", 16)
        # skirt: comes in below, with hatches
        P = [np.array([(x, s * W, zs), (x, s * (W - .02), .78), (x, s * (W - .10), .52), (x, s * (W - .22), .36)]) for x in (x0, x1)]
        p.sheet(np.array(P), "lak", GREY, None, True, flip=s < 0, two=True)
    p.box(x0, x1, -W + .05, W - .05, .86, FLOOR, "ijzer", "#6a7076", 0)
    p.box(x0, x1, -W + .1, W - .1, FLOOR, FLOOR + .012, "stof", "#39536f", 0)
    r = roof_line()
    p.sheet(np.array([[(x, a, b) for a, b in r] for x in (x0, x1)]), "lak", "#eef1f3", None, True, flip=True)
    for s in (-1, 1):                                            # he sees the train from above: a blue band along both edges of the roof
        q = [a for a in roof_line(41, .004) if .55 < s * a[0] < 1.12]
        p.sheet(np.array([[(x, a, b) for a, b in q] for x in (x0, x1)]), "lak", BLU, None, True, flip=True)
    c = roof_line(13, -.09)
    p.sheet(np.array([[(x, a, b) for a, b in c] for x in (x0, x1)]), "lak", "#f4f1ea", None, True, flip=False)
    p.box(x0, x1, -.85, .85, TOP - .005, TOP + .05, "lak", "#c9ced2", .02)
    for s in (-1, 1):                                            # light along the ceiling
        p.box(x0 + .1, x1 - .1, s * .62 - .06, s * .62 + .06, TOP - .21, TOP - .16, "schijn", "#fff4dc", .01)
        p.box(x0 + .1, x1 - .1, s * 1.12 - .22, s * 1.12 + .22, ZD + .10, ZD + .13, "lak", "#d5d9dc", .01)               # luggage shelf
        p.box(x0 + .1, x1 - .1, s * .90 - .012, s * .90 + .012, ZD + .09, ZD + .16, "chroom", WHITE, .005)


def lining_(p, a, b, hs, s):
    q = Part()
    q.plate(rect(a, b, FLOOR, ZD + .02), [np.asarray(h) for h in hs], 0, .008, "lak", "#efece4")
    p.put(q, [(0, s * (W - .055), 0)], R=side(-s))


def furniture(p, x0, x1, doors, rng, seats, cloth=("#2456a8", "#f2b414")):
    """Fours round a table between the doorways, seats that look the same way elsewhere."""
    x = x0 + .25
    i = 0
    while x + 1.86 < x1:
        mid = x + .93
        if any(abs(mid - d) < DOOR + 1.0 for d in doors):
            x += .1
            continue
        for s in (-1, 1):
            for f in (-1, 1):
                for y in (.70, 1.19):
                    chair(p, mid - f * .33, s * y, f, cloth[(i + (f > 0)) % 2], arm=False)
                    seats.append((mid - f * .60, s * y, FLOOR + .45, 0. if f > 0 else 180.))
            p.box(mid - .22, mid + .22, min(s * .74, s * 1.38), max(s * .74, s * 1.38), FLOOR + .70, FLOOR + .73, "lak", WHT, .012)
            p.cyl((mid, s * 1.25, FLOOR), (mid, s * 1.25, FLOOR + .70), .03, "chroom", WHITE, 12)
            k = rng.integers(4)                                  # what lies on the table
            if k == 0:
                p.box(mid - .10, mid + .10, s * 1.0 - .14, s * 1.0 + .14, FLOOR + .73, FLOOR + .742, "gloss", "#e9483b", .003)
            elif k == 1:
                turned(p, [(.03, 0), (.036, .10), (.03, .10), (.028, .015)], (mid + .05, s * .95, FLOOR + .73), "z", "gloss", ("#ff7a59", "#54c1e8", "#7ccf5a")[rng.integers(3)], 14)
            elif k == 2:
                p.box(mid - .13, mid + .13, s * 1.1 - .10, s * 1.1 + .10, FLOOR + .73, FLOOR + .738, "schijn", "#8fd3ff", .002)
            if rng.random() < .7:
                case(p, mid + rng.uniform(-.4, .4), s * 1.06, ZD + .135, rng, .8)
        x += 2.0
        i += 1


def ends(p, x, k, open_=True):
    """The end wall of a carriage with its passage and the rubber bellows (half of it)."""
    r = roof_line(17)
    o = [(-W, .95), (W, .95)] + [tuple(q) for q in r]
    hole = [rrect(-.45, .45, FLOOR, 3.0, .08)] if open_ else []
    plaat(p, o, hole, 0, k, .06, "lak", GREY, None, x)
    plaat(p, [(-W + .06, FLOOR), (W - .06, FLOOR)] + [tuple(q) for q in roof_line(13, -.09)], hole, 0, -k, .02, "lak", "#efece4", None, x - k * .07)
    if open_:
        for i in range(5):
            d = x + k * (.03 + i * .10)
            for w, h, t in ((.62, 3.18, .05),):
                q = rrect(-w, w, FLOOR - .12, h, .12)
                n = rrect(-w + .14, w - .14, FLOOR - .0, h - .14, .08)
                plaat(p, q, [n], 0, 1, t, "ijzer", "#2a2d31", None, d + .025)
    p.box(min(x, x + k * .62), max(x, x + k * .62), -.10, .10, .62, .84, "ijzer", INK, .03)


def under(p, x0, x1):
    """Boxes between the bogies with louvres: transformers, compressors."""
    for a, b, c in ((x0, x0 + (x1 - x0) * .40, "#474d53"), (x0 + (x1 - x0) * .45, x0 + (x1 - x0) * .72, "#525960"), (x0 + (x1 - x0) * .77, x1, "#474d53")):
        p.box(a, b, -1.18, 1.18, .30, .84, "ijzer", c, .04)
        for s in (-1, 1):
            for x in np.arange(a + .2, b - .15, .13):
                p.box(x - .035, x + .035, s * 1.18 - .01, s * 1.18 + .012, .42, .72, "ijzer", "#2f3439", .004)


def leaf(p):
    """One leaf of a sliding door, .68 wide; its outside looks along +y, its middle at (0, 0, 0), its foot on the floor."""
    h = ZD - .08 - FLOOR
    o = rrect(-DOOR / 2 + .004, DOOR / 2 - .004, .01, h, .05)
    win = rrect(-.22, .22, .72, h - .22, .12)
    plaat(p, o, [win], .02, 1, .04, "lak", BLU)
    plaat(p, rrect(-.25, .25, .69, h - .19, .14), [rrect(-.21, .21, .73, h - .23, .11)], .026, 1, .052, "gloss", "#20262c")
    p.box(-DOOR / 2 + .004, DOOR / 2 - .004, .012, .028, .30, .36, "lak", WHT, .003)
    p.box(-DOOR / 2 + .0, -DOOR / 2 + .012, -.03, .03, .02, h - .01, "ijzer", INK, .004)
    p.quad((0, 0, (h + .5) / 2), (1, 0, 0), (0, 0, 1), .44, h - .94, "darkglass", (0, 0, 1, 1), rgb("#33434d"))
    p.quad((0, -.001, (h + .5) / 2), (-1, 0, 0), (0, 0, 1), .44, h - .94, "darkglass", (0, 0, 1, 1), rgb("#33434d"))


def engine(parts, seats):
    p, g = parts["Snel"], parts["SnelGlas"]
    x0, x1, xt = -11.0, 5.6, 11.0
    doors = [2.6]
    windows = [(x - .80, x + .80) for x in (-9.55, -7.70, -5.85, -4.0, -2.15, -.30)] + [(3.65, 4.55)]
    shell(p, g, x0, x1, doors, windows, BLU)
    ends(p, x0, -1)
    rng = np.random.default_rng(5)
    furniture(p, x0, 1.7, doors, rng, seats)
    plaat(p, [(-W + .05, FLOOR)] + [(W - .05, FLOOR)] + [tuple(q) for q in roof_line(13, -.09)], [rrect(-.40, .40, FLOOR, 2.98, .06)], 0, -1, .06, "lak", "#efece4", None, 4.75)
    n = Nose(x1, xt, W + .012, TOP + .012, .36, 4.4, tip=1.42, tipbot=.62)
    ws = (.690, PI / 2, .215, .92, 3.0)                           # the windscreen: from above his head to 20 degrees below the horizon
    paint = lambda u, v: np.where((np.sin(v) > -.30)[..., None], rgb(YEL), rgb(BLU))
    n.skin(p, "lak", YEL, [ws], nu=60, nv=132, two="both", paint=None, inner="#2c333a")
    u = 1 - (1 - np.linspace(0, 1, 40)) ** 1.8
    side_ = lambda s, v: v if s > 0 else PI - v                    # an angle on the right side, or its mirror image on the left
    def band(mat, col, u, lo, hi, off, k):
        for s in (-1, 1):
            a, b = side_(s, lo), side_(s, hi)
            n.ribbon(p, mat, col, u, a if s > 0 else b, b if s > 0 else a, off, k)
    low, mid = np.full(40, -.583) + .16 * u ** 4, -.43 + .42 * u ** 2.4
    band("lak", GREY, u, np.full(40, -PI / 2), low, .004, 13)       # the belly
    band("lak", BLU, u, low, mid, .005, 9)                         # a blue wave that climbs to the front
    band("lak", WHT, u, mid, mid + .035, .008, 3)
    q = np.linspace(0, .60, 30)                                     # the dark band of the windows runs on into the windscreen
    band("gloss", BAND, q, -.175 + .52 * (q / .6) ** 1.7, .44 + .30 * (q / .6) ** 1.3, .006, 8)
    for s in (-1, 1):                                            # lamps: a long eye
        n.patch(p, "gloss", "#0e1216", .905, side_(s, .30), .050, .26, 2.4, .010, 13)
        n.patch(p, "lamp", rgb("#ffffff"), .912, side_(s, .40), .024, .085, 2., .018, 11)
        n.patch(p, "lamp", rgb("#fff0c0"), .900, side_(s, .23), .020, .060, 2., .018, 11)
        n.patch(p, "lamp", rgb("#ff3524"), .888, side_(s, .10), .013, .030, 2., .018, 9)
    n.frame(p, "gloss", BAND, *ws[:4], ws[4], .012, .90, 1.13)
    n.rim(p, "gloss", BAND, *ws)
    n.patch(g, "glas", rgb("#b9cbd2"), *ws[:4], ws[4], .004, 21)
    n.patch(p, "gloss", BAND, .945, PI / 2, .032, .50, 2.4, .006, 11) if False else None          # the dark bonnet
    n.patch(p, "messing", WHITE, .962, PI / 2, .012, .15, 2., .012, 11)        # its badge
    wiper(p, n)
    p.box(9.4, 10.55, -.55, .55, .30, .62, "ijzer", INK, .06)                 # the coupling under the nose
    # the cab
    p.plate([(5.5, -1.38), (7.6, -1.32), (8.9, -1.08), (9.8, -.80), (9.8, .80), (8.9, 1.08), (7.6, 1.32), (5.5, 1.38)], (), FLOOR, .10, "stof", "#3a4148")
    desk(p, 8.70, .0, seats)
    for x in (-8.5, 8.5):
        bogie(p, x, WHEEL, 2.5)
    under(p, -6.2, 6.2)
    pantograph_foot(p, -7.6)
    for x, l in ((-2.5, 2.6), (1.8, 2.0)):                          # coolers on the roof
        p.box(x - l / 2, x + l / 2, -.62, .62, TOP + .03, TOP + .30, "lak", "#c3c9cd", .06)
        for k in np.arange(x - l / 2 + .2, x + l / 2 - .1, .16):
            p.box(k - .04, k + .04, -.5, .5, TOP + .295, TOP + .315, "ijzer", "#5a6168", .006)
    write_all(p, -4.9)


def wiper(p, n):
    """At rest it lies along the lower edge of the glass, out of his view."""
    v = np.linspace(.04, .60, 9)
    P = n.at(.890 - .30 * v ** 2.6, PI / 2 + v, np.full(9, .035))
    p.pipe(P, .012, "ijzer", INK, 6)
    Q = n.at(np.array([.925, .905, .875]), PI / 2 + np.array([.02, .16, .36]), np.array([.02, .04, .045]))
    p.pipe(Q, .015, "ijzer", INK, 6)


def write_all(p, x):
    for s in (-1, 1):
        write_on(p, "WESTHAVEN", (x, s * (W + .004), 1.47), (s, 0, 0), (0, 0, 1), .24, .008, "lak", rgb(BLU), FONT, spacing=1.15)


def desk(p, x, y, seats, top="#2f363d", edge="#f2b414", front="#dfe3e6", cloth="#1c4fa3"):
    """The driver's place: a curved desk, three screens, a big lever, coloured buttons, a phone, a soft chair."""
    t = np.linspace(-1.05, 1.05, 21)
    rim = lambda r, z: np.array([(x + .45 + r * math.cos(a) * .75 - .55, y + 1.16 * math.sin(a) * (r / 1.0) ** .4, z) for a in t])
    A, B, C, D = rim(.62, FLOOR + .78), rim(1.05, FLOOR + .86), rim(1.35, FLOOR + 1.02), rim(.62, FLOOR + .70)
    p.sheet(np.array([A, B, C]), "lak", top, None, True, flip=True, two=True)
    p.sheet(np.array([D, A]), "lak", edge, None, True, flip=True, two=True)
    p.sheet(np.array([[(v[0] + .12, v[1], FLOOR) for v in D], D]), "lak", front, None, True, flip=True, two=True)
    for a, w, col in ((-.55, .36, "#46b8ff"), (0., .42, "#59e07b"), (.55, .36, "#ffc24a")):           # screens lean to him
        c = np.array([x + .45 + 1.12 * math.cos(a) * .75 - .55, y + 1.16 * math.sin(a), FLOOR + 1.06])
        q = Part()
        q.box(-.02, .03, -w / 2 - .02, w / 2 + .02, -.15, .17, "lak", "#14181c", .015)
        q.box(-.026, -.018, -w / 2, w / 2, -.13, .15, "schijn", "#0c2338", 0)
        if a == 0:                                                 # a round speedometer
            for k in np.linspace(-2.2, 2.2, 12):
                q.box(-.030, -.026, .10 * math.sin(k) - .006, .10 * math.sin(k) + .006, .10 * math.cos(k) - .004, .10 * math.cos(k) + .016, "schijn", "#ffffff", 0)
            q.sweep([(-.031, 0, 0), (-.031, .07, .06)], [(-.006, -.002), (.006, -.002), (.006, .002), (-.006, .002)], "schijn", "#ff4b3a", True, up=(1, 0, 0))
        else:                                                      # a line with stations, bars
            for k in range(6):
                q.box(-.030, -.026, -w / 2 + .04 + k * .052, -w / 2 + .07 + k * .052, -.09, -.05 + .02 * ((k * 7) % 5), "schijn", col, 0)
            q.box(-.030, -.026, -w / 2 + .04, w / 2 - .04, .09, .10, "schijn", "#ffffff", 0)
            for k in np.linspace(-w / 2 + .06, w / 2 - .06, 5):
                q.box(-.031, -.026, k - .010, k + .010, .085, .105, "schijn", col, 0)
        p.put(q, [c], R=rotz(a * .8) @ roty(.42))
    rng = np.random.default_rng(3)
    for k, a in enumerate(np.linspace(-.86, .86, 15)):
        c = np.array([x + .45 + .84 * math.cos(a) * .75 - .55, y + 1.16 * math.sin(a) * .93, FLOOR + .825])
        p.cyl(c, c + [0, 0, .025], .021, "schijn", ("#ff4b3a", "#ffc62e", "#49e06a", "#46b8ff", "#ffffff")[rng.integers(5)], 12)
    for s, col in ((-1, "#e5352b"), (1, "#f2b414")):                 # two levers
        c = np.array([x + .33, y + s * .42, FLOOR + .80])
        p.box(c[0] - .10, c[0] + .10, c[1] - .035, c[1] + .035, c[2] - .01, c[2] + .02, "ijzer", INK, .01)
        p.cyl(c, c + [.03, 0, .15], .014, "chroom", WHITE, 10)
        p.ball(c + [.03, 0, .17], .042, "gloss", col, 14, 8)
    chair(p, x + .02, y, 1, cloth, "#2f363d", FLOOR + .06, .54, 1.18)
    p.cyl((x - .28, y, FLOOR), (x - .28, y, FLOOR + .36), .09, "ijzer", "#4a4f55", 16)
    # a cup, and a small toy on the desk
    turned(p, [(.035, 0), (.042, .09), (.035, .09), (.03, .015)], (x + .40, y - .72, FLOOR + .83), "z", "gloss", "#ffffff", 16)
    p.ball((x + .52, y + .74, FLOOR + .90), .05, "gloss", "#f8c012", 14, 8); p.ball((x + .50, y + .74, FLOOR + .97), .034, "gloss", "#f8c012", 12, 7)
    p.cyl((x + .47, y + .74, FLOOR + .97), (x + .44, y + .74, FLOOR + .965), .012, "gloss", "#ff7a1f", 8, .004)


def pantograph_foot(p, x):
    p.box(x - .9, x + .9, -.75, .75, TOP + .03, TOP + .10, "lak", "#c3c9cd", .02)
    for a in (-.7, .7):
        for y in (-.55, .55):
            turned(p, [(.06, 0), (.10, .03), (.06, .06), (.10, .09), (.06, .12), (.10, .15), (.05, .18)], (x + a, y, TOP + .09), "z", "gloss", "#7a3b22", 14)
    for y in (-.55, .55):
        p.cyl((x - .8, y, TOP + .29), (x + .8, y, TOP + .29), .032, "lak", "#c8312a", 10)
    for a in (-.75, .75):
        p.cyl((x + a, -.55, TOP + .29), (x + a, .55, TOP + .29), .032, "lak", "#c8312a", 10)


def pantograph(parts):
    """Raised, its foot at (0,0,0) = the roof frame, its shoe 1.55 above that; folded lies low."""
    for name, h in (("Stroom", 1.45), ("StroomDicht", .20)):
        p = parts[name]
        k = (.62, h * .42 + .06) if name == "Stroom" else (.72, .10)
        for s in (-1, 1):
            p.cyl((-.55, s * .42, .02), (-.55 + k[0] + .25, s * .16, k[1]), .028, "lak", "#c8312a", 10)
            p.cyl((-.55 + k[0] + .25, s * .16, k[1]), (-.15, s * .30, h), .020, "lak", "#c8312a", 10)
        p.cyl((-.55 + k[0] + .25, -.2, k[1]), (-.55 + k[0] + .25, .2, k[1]), .035, "lak", "#c8312a", 12)
        p.cyl((-.55, -.5, .02), (-.55, .5, .02), .04, "ijzer", "#4a4f55", 12)
        for d in (-.12, .12):
            p.pipe([(-.15 + d, -.92, h - .12), (-.15 + d, -.78, h + .0), (-.15 + d, -.5, h + .04), (-.15 + d, .5, h + .04), (-.15 + d, .78, h), (-.15 + d, .92, h - .12)], .020, "chroom", "#8b9197", 8)
        for y in (-.4, .4):
            p.cyl((-.27, y, h + .02), (-.03, y, h + .02), .014, "ijzer", INK, 6)


def carriage(parts, seats):
    p, g = parts["SnelRijtuig"], parts["SnelRijtuigGlas"]
    x0, x1 = -11.25, 11.25
    doors = [-6.35, 6.35]
    windows = [(x - .80, x + .80) for x in (-9.75, -8.0 + .0)] if False else []
    windows = [(x - .82, x + .82) for x in np.arange(-2, 3) * 2.0] + [(-10.75, -9.35), (-9.10, -7.70), (7.70, 9.10), (9.35, 10.75)]
    shell(p, g, x0, x1, doors, windows, BLU)
    for k in (-1, 1):
        ends(p, k * x1, k)
        write_on(p, "2", (k * 5.35, W + .004, 2.0), (1, 0, 0), (0, 0, 1), .55, .008, "lak", rgb(YEL), FONT)
        write_on(p, "2", (k * 5.35, -W - .004, 2.0), (-1, 0, 0), (0, 0, 1), .55, .008, "lak", rgb(YEL), FONT)
        # a screen over the passage: the line with its stations
        q = k * (x1 - .10)
        p.box(q - .02, q + .02, -.62, .62, 3.08, 3.36, "lak", "#14181c", .015)
        p.box(q - k * .03 - .004, q - k * .03 + .004, -.58, .58, 3.11, 3.33, "schijn", "#0c2338", 0)
        p.box(q - k * .036 - .002, q - k * .036 + .002, -.5, .5, 3.215, 3.23, "schijn", "#ffffff", 0)
        for i, y in enumerate(np.linspace(-.5, .5, 8)):
            p.box(q - k * .038 - .002, q - k * .038 + .002, y - .022, y + .022, 3.20, 3.245, "schijn", "#ffc62e" if i != 3 else "#ff4b3a", 0)
        bogie(p, k * 8.75, WHEEL, 2.5)
    for d in doors:                                               # poles to hold on to, a folding seat
        for s in (-1, 1):
            p.cyl((d + .85, s * .52, FLOOR), (d + .85, s * .52, TOP - .12), .02, "lak", YEL, 12)
            p.box(d - .90, d - .84, min(s * .55, s * 1.4), max(s * .55, s * 1.4), FLOOR, 2.3, "gloss", "#cfe3ea", .01)
    furniture(p, -11.0, 11.0, doors, np.random.default_rng(8), seats)
    under(p, -6.0, 6.0)
    for x, l in ((-4.6, 3.0), (4.6, 3.0)):
        p.box(x - l / 2, x + l / 2, -.70, .70, TOP + .03, TOP + .26, "lak", "#c3c9cd", .06)
        for k in np.arange(x - l / 2 + .2, x + l / 2 - .1, .16):
            p.box(k - .04, k + .04, -.55, .55, TOP + .255, TOP + .275, "ijzer", "#5a6168", .006)
    write_all(p, 0)


def make(parts, seats):
    a, b = [], []
    engine(parts, a)
    carriage(parts, b)
    leaf(parts["SnelDeur"])
    pantograph(parts)
    axle(parts["Wiel"], WHEEL, "disc", brake=True)
    seats["Express"] = b
    seats["ExpressEngine"] = a


def dressed(parts, name, bogies, doors, base=2.5, open_=0.):
    items = [(parts[name], (0, 0, 0)), (parts[name + "Glas"], (0, 0, 0))]
    for x in bogies:
        for d in (-base / 2, base / 2):
            items.append((parts["Wiel"], (x + d, 0, WHEEL)))
    for d in doors:
        for s in (-1, 1):
            for k in (-1, 1):
                items.append((parts["SnelDeur"], (d + k * (DOOR / 2 + DOOR * open_), s * (W + .02 + .05 * min(1, open_ * 4)), FLOOR), 0. if s > 0 else PI))
    return items


def views(parts, out):
    it = dressed(parts, "Snel", (-8.5, 8.5), (2.6,)) + [(parts["Stroom"], (-7.6, 0, TOP + .29))]
    look_at(scene(it), {"snel_a": ((20, 8.5, 2.6), (6.0, 0, 1.9), 48), "snel_b": ((4, 13, 3.0), (2.0, 0, 1.9), 72), "snel_c": ((8.35, 0.0, 2.95), (13.35, 0., 2.25), 88), "snel_d": ((18, -2.5, 3.4), (8, 0, 1.9), 40)}, out, ground=-.2)
    it = dressed(parts, "SnelRijtuig", (-8.75, 8.75), (-6.35, 6.35), open_=.95)
    look_at(scene(it), {"snelr_a": ((14, 9.0, 3.2), (2, 0, 2.0), 55), "snelr_b": ((-5.0, 0.0, 2.65), (6, 0, 2.1), 80), "snelr_c": ((6.0, 5.0, 2.7), (4.6, 0, 2.1), 62)}, out, ground=-.2)
