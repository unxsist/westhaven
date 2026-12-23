"""Sixteen shops, 7.8 m wide and one storey high, and the body of a house behind them: the front lies in y 0, the street
is where y is positive. The window shows one of the painted interiors (slot ruit01-16) that StadArt.py gives depth."""
from gereed import *
from beelden import beeld

HALF, BACK, HIGH = 3.9, -8.6, 4.7
ROOM = (-3.42, 3.42, .15, 3.32)            # what the picture covers


def pane(p, i, x0, x1, z0, z1, y):
    """A piece of the shop window: all panes together look into one room."""
    a, b, c, d = ROOM
    p.quad((( x0 + x1) / 2, y, (z0 + z1) / 2), RIGHT, UP, x1 - x0, z1 - z0, "ruit%02d" % (i + 1),
           ((x0 - a) / (b - a), (z0 - c) / (d - c), (x1 - a) / (b - a), (z1 - c) / (d - c)))


def body(p, col):
    """What stands behind the front: side walls, back wall and a flat roof."""
    p.box(-HALF, HALF, BACK, -.62, 0, HIGH, "gevel", col, 0)          # up to the storey above: at HIGH - .15 one looked through the house from behind
    for s in (-1, 1):
        p.box(s * HALF, s * (HALF - .30), -.64, -.30, 0, HIGH, "gevel", col, 0)


def awning(p, x0, x1, z, out, drop, c0, c1, n, round_=False):
    """Striped cloth with scallops along its edge."""
    e = np.linspace(x0, x1, n + 1)
    for k in range(n):
        c = c0 if k % 2 == 0 else c1
        prof = [(0.06, z), (out * .5, z - drop * (.38 if round_ else .5)), (out, z - drop)]
        if round_:
            prof = [(.06, z), (out * .35, z - drop * .12), (out * .72, z - drop * .42), (out, z - drop)]
        rows = [[(e[k], y, h), (e[k + 1], y, h)] for y, h in prof]
        p.sheet(rows, "fabric", c, None, False, two=True)
        a = np.linspace(0, PI, 9)
        m, r = (e[k] + e[k + 1]) / 2, (e[k + 1] - e[k]) / 2
        y, h = prof[-1]
        P = [(e[k], y, h), (e[k + 1], y, h)] + [(m + r * math.cos(b), y + .01, h - .13 - r * .55 * math.sin(b)) for b in a]
        T = [(0, 1, 2)] + [(0, i, i + 1) for i in range(2, 10)]
        p.add("fabric", P, T, None, None, rgb(c))
        p.add("fabric", P, [t[::-1] for t in T], None, None, rgb(c))
    for x, s in ((x0, -1), (x1, 1)):
        P = [(x, y, h) for y, h in prof] + [(x, .06, z - drop - .02)]
        T = [(len(P) - 1, i, i + 1) for i in range(len(P) - 2)]
        p.add("fabric", P, T, None, None, rgb(c0))
        p.add("fabric", P, [t[::-1] for t in T], None, None, rgb(c0))
        p.cyl((x, .05, z - drop - .55), (x, out - .02, z - drop + .0), .014, "steel", "#cfd6da", 6)
    p.cyl((x0, out, z - drop), (x1, out, z - drop), .022, "steel", "#cfd6da", 8)


def gooseneck(p, x, z, col="#22282d"):
    p.pipe(curve([(x, .08, z), (x, .38, z + .30), (x, .66, z + .16), (x, .68, z - .02)], 12), .018, "paint", col, 7)
    p.lathe([(.02, .10), (.05, .08), (.17, -.04), (.155, -.04), (.045, .05)], "paint", col, 16, (x, .68, z - .08), hard=60)
    p.lathe([(0, -.03), (.12, -.03), (.12, -.01)], "glow", rgb("#ffe7b8"), 14, (x, .68, z - .08), hard=20)


def hanging(p, i, x, col):
    """The same thing small, on an iron arm across the pavement."""
    z = 3.28
    p.cyl((x, 0, z), (x, 1.12, z), .022, "paint", "#22282d", 8)
    p.pipe(curve([(x, .03, z - .42), (x, .22, z - .36), (x, .52, z - .08), (x, .60, z)], 12), .014, "paint", "#22282d", 6)
    p.pipe(curve([(x, .10, z), (x, .18, z + .16), (x, .34, z + .14), (x, .38, z)], 12), .012, "paint", "#22282d", 6)
    p.ball((x, 1.14, z), .04, "gloss", GOLD, 8, 6)
    q = Part()
    q.lathe([(0, -.035), (.36, -.035), (.36, .035), (0, .035)], "gloss", col, 30)
    q.lathe([(.33, -.05), (.375, -.05), (.375, .05), (.33, .05), (.33, -.05)], "gloss", GOLD, 30)
    R = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])
    p.put(q, [(x, .62, z - .46)], R=R)
    b = beeld(i)
    for s in (-1, 1):                                    # flat against both sides of the disc
        M = rotz(-s * PI / 2) @ np.diag([1, .28, 1])
        n = Part()
        for m, l in b.mats.items():
            for P, T, N, U, C in l:
                n.add(m, (P * .29) @ M.T + [x + s * .045, .62, z - .46 - .28], T, unit(N @ np.linalg.inv(M)), U, C)
        p.merge(n)
    for y in (.40, .84):
        p.cyl((x, y, z), (x, .62 + (y - .62) * .9, z - .16), .008, "paint", "#22282d", 5)


def door(p, i, x, w, main, frame, z1=2.62, y=-.34, double=False):
    """A glass door in a frame, one step up, set back a little from the front."""
    h = w / 2
    p.box(x - h - .04, x + h + .04, y - .05, .34, 0, .15, "stone", "#d9d2c4", .02)
    for s in (-1, 1):
        p.box(x + s * h, x + s * (h + .09), y - .05, .06, .15, z1 + .10, "paint", frame, .012)
        p.box(x + s * (h + .005), x + s * (h - .012), y, -.01, .15, z1, "paint", main, 0)
    p.box(x - h, x + h, y - .05, .06, z1, z1 + .10, "paint", frame, .012)
    leaves = [(-h, 0), (0, h)] if double else [(-h, h)]
    for a, b in leaves:
        a, b = x + a + .02, x + b - .02
        for q in ((a, a + .11, .17, z1 - .02), (b - .11, b, .17, z1 - .02), (a + .11, b - .11, .17, .58), (a + .11, b - .11, z1 - .16, z1 - .02)):
            p.box(q[0], q[1], y - .02, y + .045, q[2], q[3], "paint", main, .01)
        p.box(a + .17, b - .17, y + .045, y + .06, .25, .50, "paint", tone(main, 1.25), .012)
        pane(p, i, a + .11, b - .11, .58, z1 - .16, y + .01)
        hx = b - .16 if not double or a < x else a + .16
        p.cyl((hx, y + .10, 1.05), (hx, y + .10, 1.45), .017, "gloss", GOLD, 8)
        for hz in (1.08, 1.42):
            p.cyl((hx, y + .03, hz), (hx, y + .10, hz), .012, "gloss", GOLD, 6)
    p.box(x - h + .02, x + h - .02, y - .05, .10, .15, .166, "rubber", "#33383d", 0)
    if z1 + .16 < 3.22:                                    # the light above the door
        pane(p, i, x - h, x + h, z1 + .10, 3.24, -.12)


def window(p, i, x0, x1, z0, z1, frame, bars=0, transom=None, y=-.12, w=.075):
    p.box(x0, x0 + w, y - .03, .035, z0, z1, "paint", frame, .012)
    p.box(x1 - w, x1, y - .03, .035, z0, z1, "paint", frame, .012)
    p.box(x0, x1, y - .03, .035, z0, z0 + w, "paint", frame, .012)
    p.box(x0, x1, y - .03, .035, z1 - w, z1, "paint", frame, .012)
    for k in range(1, bars + 1):
        x = x0 + (x1 - x0) * k / (bars + 1)
        p.box(x - w * .35, x + w * .35, y - .02, .02, z0, z1, "paint", frame, .008)
    if transom:
        p.box(x0, x1, y - .02, .025, transom - w * .4, transom + w * .4, "paint", frame, .008)
    pane(p, i, x0 + .02, x1 - .02, z0 + .02, z1 - .02, y)


def klassiek(i, text, main, dark, trim, c0, c1, letter=GOLD, side=0, flowers=("#ff5f8f", "#ffd23f", "#ffffff"), awn=True):
    """An old shop front of painted wood: pilasters, panels, a lettered board with little lamps, a striped awning."""
    p, rng = Part(), np.random.default_rng(40 + i)
    body(p, "#ffffff")
    p.box(-HALF, HALF, -.6, .02, 0, .14, "stone", "#a9a39a", .015)
    for s in (-1, 1):
        x = s * 3.66
        p.box(x - .24, x + .24, -.5, .10, .0, 3.42, "paint", main, .015)
        p.box(x - .27, x + .27, -.4, .15, .0, .46, "paint", dark, .02)
        p.box(x - .13, x + .13, .10, .125, .70, 2.95, "paint", tone(main, 1.22), .012)
        p.box(x - .28, x + .28, -.4, .17, 3.10, 3.24, "paint", trim, .02)
        p.box(x - .25, x + .25, -.4, .22, 3.34, 4.36, "paint", main, .02)          # console beside the board
        p.box(x - .16, x + .16, .22, .25, 3.50, 4.20, "paint", trim, .015)
        ell(p, (x, .25, 3.85), (.09, .04, .09), GOLD, "gloss", 12, 8)
    dx = side * 2.45
    dw = 1.16
    spans = [(-3.42, dx - dw / 2 - .13), (dx + dw / 2 + .13, 3.42)]
    door(p, i, dx, dw, main, trim)
    for a, b in spans:
        if b - a < .4:
            continue
        p.box(a, b, -.45, -.02, .14, .66, "paint", main, .01)
        n = max(1, int(round((b - a) / .95)))
        for k in range(n):
            u, v = a + (b - a) * k / n + .07, a + (b - a) * (k + 1) / n - .07
            p.box(u, v, -.02, .012, .22, .58, "paint", tone(main, 1.25), .015)
        p.box(a - .02, b + .02, -.3, .11, .66, .73, "paint", trim, .015)
        window(p, i, a, b, .73, 3.24, trim, max(0, int(round((b - a) / 1.35)) - 1), 2.62)
    p.box(-3.42, 3.42, -.5, .03, 3.24, 3.36, "paint", trim, .01)
    p.box(-3.42, 3.42, -.5, .10, 3.36, 4.32, "paint", dark, .01)                   # the board
    for z in (3.42, 4.22):
        p.box(-3.36, 3.36, .10, .145, z, z + .045, "gloss", GOLD, .01)
    words(p, text, 0, .10, 3.86, .90, letter, .06, wide=6.3)
    for x in (-2.3, 0, 2.3):
        gooseneck(p, x, 4.34)
    p.box(-HALF, HALF, -.5, .26, 4.32, 4.42, "paint", trim, .02)                    # cornice
    p.boxes([[x, x + .10, .10, .24, 4.22, 4.32] for x in np.arange(-3.35, 3.3, .24)], "paint", trim, .008)
    p.box(-HALF, HALF, -.5, .36, 4.42, 4.54, "paint", trim, .03)
    p.box(-HALF, HALF, -.5, .30, 4.54, HIGH, "paint", dark, .01)
    if awn:
        awning(p, -3.36, 3.36, 3.34, 1.22, .58, c0, c1, 13)
    for a, b in spans:
        if b - a > 1.4 and i % 2 == 0:
            bloembak(p, a + .15, b - .15, .10, .34, .42, .22, rng, dark, flowers)
    hanging(p, i, 3.72 if side <= 0 else -3.72, trim)
    return p


def modern(i, text, main, glow, letter="#ffffff", wood="#c08a55", fin=1):
    """Glass from floor to ceiling in a deep frame with a line of light, a slatted canopy and a tall sign."""
    p, rng = Part(), np.random.default_rng(60 + i)
    body(p, "#ffffff")
    p.box(-HALF, HALF, -.6, .02, 0, .14, "stone", "#8d9298", .015)
    for s in (-1, 1):
        p.box(s * HALF, s * 3.45, -.5, .42, 0, HIGH, "gloss", main, .03)
        p.box(s * 3.45, s * 3.42, .10, .14, .15, 3.40, "glow", rgb(glow), 0)
    p.box(-HALF, HALF, -.5, .42, 3.42, HIGH, "gloss", main, .03)
    p.box(-3.42, 3.42, .10, .14, 3.38, 3.42, "glow", rgb(glow), 0)
    p.box(-3.45, 3.45, .42, .455, 3.50, 3.54, "lamp", rgb(glow), 0)
    door(p, i, .0, 1.9, "#2c3238", "#2c3238", 2.72, -.20, True)
    for a, b in ((-3.42, -1.08), (1.08, 3.42)):
        p.box(a, b, -.4, .06, .14, .24, "steel", "#8f979d", .01)
        window(p, i, a, b, .24, 3.38, "#2c3238", 1, None, -.10, .06)
    words(p, text, .0, .42, 4.06, 1.0, letter, .09, "glowpaint", .95, 6.3)
    p.boxes([[x, x + .09, .40, 1.45, 3.26, 3.34] for x in np.arange(-3.40, 3.32, .19)], "wood", wood, .01)
    p.box(-3.45, 3.45, 1.42, 1.50, 3.22, 3.38, "gloss", main, .02)
    for x in np.linspace(-2.8, 2.8, 5):
        p.cyl((x, 1.0, 3.245), (x, 1.0, 3.262), .07, "glow", rgb("#fff0d0"), 12)
    for s in (-1, 1):
        t = tub(.74, .72, True, "#e9ecee", wood)
        p.put(t, [(s * 3.0, .78, 0)])
        groen(p, (s * 3.0 - .30, .48, .60), (s * 3.0 + .30, 1.08, 1.35), 150, rng, .16)
        bloesem(p, (s * 3.0 - .30, .60, .95), (s * 3.0 + .30, 1.1, 1.36), 16, rng, ("#ffffff", "#ffd23f"), 1.2)
    # the tall sign across the pavement, with the thing itself on both sides
    x = fin * 3.68
    p.box(x - .09, x + .09, .44, 1.36, 3.55, 5.75, "gloss", main, .03)
    p.boxes([[x - .10, x + .10, y, y + .04, 3.55, 5.75] for y in (.40, 1.36)], "lamp", rgb(glow), .01)
    b = beeld(i)
    for s in (-1, 1):
        M = rotz(-s * PI / 2) @ np.diag([1, .30, 1])
        n = Part()
        for m, l in b.mats.items():
            for P, T, N, U, C in l:
                n.add(m, (P * .42) @ M.T + [x + s * .10, .90, 4.55], T, unit(N @ np.linalg.inv(M)), U, C)
        p.merge(n)
    return p


def vrolijk(i, text, main, two, ring_, letter="#ffffff", c0=None, c1=None, bulb="#ffe2a0", pill=None):
    """Round and bright: one big round-cornered window full of lights, and a sign like a balloon on the roof edge."""
    p, rng = Part(), np.random.default_rng(80 + i)
    body(p, "#ffffff")
    p.box(-HALF, HALF, -.6, .04, 0, .14, "stone", "#b9b2a6", .015)
    win = rrect(-3.35, .95, .72, 3.18, .62, 8)
    drs = np.vstack([[(1.42, .14), (2.98, .14)], [(2.20 + .78 * math.cos(a), 2.42 + .78 * math.sin(a)) for a in np.linspace(0, PI, 18)]])
    upright(p, rect(-HALF, HALF, .14, HIGH), (win, drs), 0.0, .42, "gloss", main, tone(main, .75))
    upright(p, rect(-HALF, HALF, .14, .48), (), .035, .04, "gloss", two)
    p.boxes([[x, x + .32, .036, .05, .20, .42] for x in np.arange(-3.7, 3.6, .64)], "gloss", ring_, .012)
    for o, y in ((win, .03), (drs, .03)):
        q = np.column_stack([o[:, 0], np.full(len(o), y), o[:, 1]])
        p.pipe(q, .085, "gloss", ring_, 9, True)
        pts = line_points(o, .36)
        bulbs(p, np.column_stack([pts[:, 0], np.full(len(pts), y + .085), pts[:, 1]]), .042, bulb)
    pane(p, i, -3.36, .96, .71, 3.19, -.14)
    for x in (-1.92, -.48):
        p.box(x - .028, x + .028, -.16, -.08, .72, 3.18, "gloss", ring_, .008)
    # a round-topped door with a porthole
    y = -.26
    o = np.vstack([[(1.46, .16), (2.94, .16)], [(2.20 + .74 * math.cos(a), 2.42 + .74 * math.sin(a)) for a in np.linspace(0, PI, 18)]])
    hole = np.vstack([[(1.66, 1.02), (2.74, 1.02)], [(2.20 + .54 * math.cos(a), 2.36 + .54 * math.sin(a)) for a in np.linspace(0, PI, 16)]])
    upright(p, o, (hole,), y, .06, "gloss", two)
    pane(p, i, 1.62, 2.78, 1.0, 2.94, y - .03)
    p.cyl((1.62, y + .09, .95), (1.62, y + .09, 1.45), .02, "gloss", GOLD, 8)
    for hz in (1.0, 1.4):
        p.cyl((1.62, y, hz), (1.62, y + .09, hz), .013, "gloss", GOLD, 6)
    for k in range(3):
        ell(p, (1.90 + k * .30, y + .01, .58), (.09, .03, .09), (ring_, WHITE, main)[k], "gloss", 12, 6)
    p.box(1.36, 3.04, -.34, .40, 0, .15, "stone", "#d9d2c4", .02)
    # the sign
    pil = rrect(-3.1, 3.1, 3.50, 4.78, .62, 10)
    upright(p, pil, (), .30, .26, "gloss", pill or two)
    q = np.column_stack([pil[:, 0], np.full(len(pil), .30), pil[:, 1]])
    p.pipe(q, .07, "gloss", ring_, 9, True)
    pts = line_points(rrect(-2.98, 2.98, 3.62, 4.66, .52, 10), .30)
    bulbs(p, np.column_stack([pts[:, 0], np.full(len(pts), .33), pts[:, 1]]), .04, bulb)
    words(p, text, 0, .30, 4.14, .98, letter, .08, "glowpaint", .9, 5.3)
    p.box(-HALF, HALF, -.42, .10, HIGH - .10, HIGH, "gloss", ring_, .03)
    if c0:
        awning(p, -3.45, 1.05, 3.40, .95, .42, c0, c1, 9, True)
    hanging(p, i, 3.60 if i % 2 else -3.68, two)
    return p


def bekroond(p, i, z=HIGH, x=0.0, s=1.0):
    """With its sculpture on the roof edge."""
    p.box(x - .85, x + .85, -.78, .10, z - .02, z + .16, "paint", "#eee6d6", .03)
    p.put(beeld(i), [(x, -.32, z + .15)], 0, s)
    return p


SHOPS = [
    lambda: vrolijk(0, "SPEELGOED", "#e23a2e", "#1f6fd0", "#ffcf2e"),
    lambda: vrolijk(1, "IJSSALON", "#ff9cc2", "#fff6e6", "#5fd0bd", "#ffffff", "#ff7fb0", "#ffffff", pill="#d42a78"),
    lambda: klassiek(2, "BAKKERIJ", "#c9853f", "#7a4a22", "#fff3dc", "#e8a24a", "#fff6e6", flowers=("#ff7a3f", "#ffd23f", "#ffffff")),
    lambda: klassiek(3, "PIZZERIA", "#2f8f4e", "#1d5c33", "#fff6e2", "#d8342c", "#fff6ea", "#fff3d0", -1),
    lambda: modern(4, "DIEREN", "#0fa3a3", "#9ffcf0"),
    lambda: klassiek(5, "FIETSEN", "#f0852a", "#28466e", "#fffaf0", "#28466e", "#f6f8fa", "#ffffff", 1),
    lambda: klassiek(6, "BLOEMEN", "#7fb77a", "#3f7a4a", "#fff7f2", "#ff7fa8", "#fff4f7", "#fff0c0", flowers=("#ff4f8f", "#ff9ad0", "#ffffff", "#ffd23f", "#a56be8")),
    lambda: klassiek(7, "BOEKEN", "#2f5a9e", "#1c3a6c", "#f6ecd4", "#c8342c", "#f6ecd4", GOLD, -1),
    lambda: vrolijk(8, "SNOEP", "#a24fd0", "#ff5fa8", "#ffe14a", "#ffffff", "#ff5fa8", "#fff4fb"),
    lambda: modern(9, "AUTO'S", "#d8242b", "#ffffff"),
    lambda: vrolijk(10, "SPEELHAL", "#3a2a8c", "#e8368f", "#3fe0f0", "#ffffff", bulb="#7ff0ff", pill="#1f1650"),
    lambda: modern(11, "SPORT", "#2a9d46", "#e8ff9a"),
    lambda: klassiek(12, "KAPPER", "#d8342c", "#1f4f9e", "#ffffff", "#1f5fc8", "#ffffff", "#ffffff", 1),
    lambda: klassiek(13, "CAFÉ", "#1f6b4f", "#123f30", "#f6e6c0", "#1f6b4f", "#f8efd8", GOLD, 0, ("#e8362f", "#ffffff")),
    lambda: modern(14, "RUIMTE", "#232f6b", "#6fd0ff", "#dff4ff"),
    lambda: vrolijk(15, "KLEREN", "#ffc52e", "#2aa7c9", "#ff6f61", "#ffffff", "#2aa7c9", "#fffdf4"),
]


def alle(parts):
    for i, make in enumerate(SHOPS):
        p = make()
        parts["Winkel%02d" % (i + 1)] = p
        parts["Beeld%02d" % (i + 1)] = bekroond(Part(), i, 0.02)
