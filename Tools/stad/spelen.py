"""What he plays with in the towns: the playground, the fountain he walks into, the piano in the pavement, the car wash."""
from gereed import *
from beelden import beeld

RED, BLUE, YELLOW, GREEN, PINK, TEAL = "#e8362f", "#1f6fd0", "#ffc52e", "#2fa84f", "#ff6fa8", "#1fb5a8"


def trampoline():
    """3.4 m wide, its cloth at 0.80 m; padded ring in six colours."""
    p = Part()
    r = 2.05
    p.lathe([(0, .775), (r - .28, .775), (r - .28, .80), (0, .80)], "rubber", "#23282d", 40, hard=20)
    for k in range(8):
        a, b = k * PI / 4, (k + 1) * PI / 4
        p.lathe([(r - .34, .74), (r + .06, .74), (r + .10, .80), (r + .04, .86), (r - .30, .86), (r - .36, .80), (r - .34, .74)], "gloss", (RED, YELLOW, BLUE, GREEN)[k % 4], 6, turn=(a, b))
    for k in range(48):
        a = k * PI / 24
        p.cyl(((r - .34) * math.cos(a), (r - .34) * math.sin(a), .79), ((r - .24) * math.cos(a), (r - .24) * math.sin(a), .80), .012, "steel", "#cfd6da", 5)
    for k in range(8):
        a = k * PI / 4
        x, y = r * math.cos(a), r * math.sin(a)
        p.cyl((x, y, 0), (x, y, .76), .045, "gloss", BLUE, 10)
        p.box(x - .10, x + .10, y - .10, y + .10, 0, .03, "rubber", "#23282d", .01)
    p.lathe([(r - .03, .06), (r + .03, .06), (r + .03, .12), (r - .03, .12), (r - .03, .06)], "gloss", BLUE, 40)
    # a star in the middle
    a = np.linspace(0, 2 * PI, 11)[:-1] + PI / 2
    q = np.column_stack([np.where(np.arange(10) % 2, .34, .80) * np.cos(a), np.where(np.arange(10) % 2, .34, .80) * np.sin(a)])
    p.plate(q, (), .812, .008, "gloss", YELLOW)
    # two steps to climb on
    for n, (h, w) in enumerate(((.28, .62), (.54, .62))):
        p.box(-w, w, r + .42 - n * .24, r + .66 - n * .24, 0, h, "gloss", (RED, YELLOW)[n], .04)
    return p


def paal(p, x, y, z0, z1, col, r=.06):
    p.cyl((x, y, z0), (x, y, z1), r, "gloss", col, 12)
    p.ball((x, y, z1), r * 1.7, "gloss", YELLOW, 12, 8)


def toren():
    """A tower with a pointed roof, a ladder, a climbing net and a long red slide towards +y (deck at 2.1 m)."""
    p, rng = Part(), np.random.default_rng(5)
    for x in (-.95, .95):
        for y in (-.95, .95):
            paal(p, x, y, 0, 3.7, BLUE, .075)
    p.box(-1.0, 1.0, -1.0, 1.0, 2.0, 2.10, "wood", "#c8905a", .02)
    for x in (-.95, .95):                                       # panels with round windows
        q = Part()
        a = np.linspace(0, 2 * PI, 25)[:-1]
        q.plate(rect(-.85, .85, 0, .85), (np.column_stack([.24 * np.cos(a), .44 + .24 * np.sin(a)]),), .03, .06, "gloss", YELLOW if x < 0 else GREEN)
        p.put(q, [(x, 0, 2.15)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
    z = 3.55
    for k in range(4):                                          # the roof: a tent of four colours
        a = k * PI / 2 + PI / 4
        b = a + PI / 2
        P = [(1.65 * math.cos(a), 1.65 * math.sin(a), z), (1.65 * math.cos(b), 1.65 * math.sin(b), z), (0, 0, z + 1.35)]
        for t in ((0, 1, 2), (0, 2, 1)):
            p.add("gloss", P, [t], None, None, rgb((RED, YELLOW)[k % 2]))
    p.ball((0, 0, z + 1.42), .16, "gloss", YELLOW, 12, 8)
    p.cyl((0, 0, z + 1.5), (0, 0, z + 2.5), .025, "steel", "#cfd6da", 6)
    p.sheet([[(.03 + x * .9, .10 * math.sin(x * 6), z + 2.48 - h * .5 * (1 - x * .8)) for h in (0, 1)] for x in np.linspace(0, 1, 7)], "fabric", BLUE, None, True, two=True)
    # slide: from the deck to the ground, a trough of 0.75 m
    line = curve([(0, .95, 2.12), (0, 1.35, 2.08), (0, 2.2, 1.55), (0, 3.4, .78), (0, 4.4, .34), (0, 5.2, .30)], 30)
    u = np.linspace(-1, 1, 11)
    rows = [[(x * .40, q[1], q[2] + .30 * abs(x) ** 3) for x in u] for q in line]
    p.sheet(rows, "gloss", RED, None, True, two=True)
    for s in (-1, 1):
        p.pipe(np.array([(s * .41, q[1], q[2] + .31) for q in line]), .04, "gloss", YELLOW, 9)
    for y, h in ((3.0, .95), (5.0, .28)):
        for s in (-1, 1):
            p.cyl((s * .30, y, 0), (s * .30, y, h), .035, "steel", "#cfd6da", 8)
    # ladder at the back
    for s in (-1, 1):
        p.cyl((s * .34, -1.75, 0), (s * .34, -1.0, 2.95), .035, "gloss", GREEN, 8)
    for k in range(7):
        t = (k + 1) / 9.6
        p.cyl((-.34, -1.75 + .75 * t, 2.95 * t), (.34, -1.75 + .75 * t, 2.95 * t), .025, "gloss", YELLOW, 8)
    # climbing wall at one side
    q = Part().box(-.9, .9, 0, .08, 0, 2.05, "wood", "#d8a86a", .02)
    for k in range(16):
        ell(q, (rng.uniform(-.75, .75), .12, .2 + k * .115), (.085, .07, .06), (RED, BLUE, GREEN, PINK)[k % 4], "gloss", 8, 6)
    p.put(q, [(.98, 0, 0)], R=rotz(-PI / 2))
    return p


def schommel():
    """The frame for two swings, 2.35 m high; the seats hang there by themselves (Zitje)."""
    p = Part()
    for x in (-2.0, 2.0):
        for s in (-1, 1):
            p.cyl((x, s * .95, 0), (x, 0, 2.42), .055, "gloss", RED, 10)
        p.cyl((x, -.55, 1.0), (x, .55, 1.0), .035, "gloss", YELLOW, 8)
        p.ball((x, 0, 2.42), .11, "gloss", YELLOW, 12, 8)
    p.cyl((-2.0, 0, 2.42), (2.0, 0, 2.42), .06, "gloss", BLUE, 12)
    for x in (-1.25, -.75, .75, 1.25):
        p.cyl((x, 0, 2.34), (x, 0, 2.42), .03, "steel", "#cfd6da", 6)
    return p


def zitje():
    """One swing: the pivot is the middle of the bar, 2.36 m above the ground."""
    p = Part()
    for s in (-1, 1):
        p.cyl((s * .25, 0, 0), (s * .25, 0, -1.86), .012, "steel", "#e6ecef", 5)
    p.box(-.30, .30, -.13, .13, -1.90, -1.85, "gloss", YELLOW, .02)
    return p


def wip():
    """A spring rider: a yellow duck. The plate it stands on is put down apart (IslandStreets.inl), so that it stays flat."""
    p = Part()
    t = np.linspace(0, 9 * PI, 90)
    p.pipe(np.column_stack([.13 * np.cos(t), .13 * np.sin(t), .04 + t / (9 * PI) * .42]), .018, "steel", "#8c949a", 6)
    ell(p, (0, 0, .72), (.24, .42, .24), YELLOW, "gloss", 18, 12)
    ell(p, (0, .40, 1.08), (.17, .18, .17), YELLOW, "gloss", 16, 10)
    ell(p, (0, .60, 1.05), (.09, .11, .035), "#ff7a1f", "gloss", 12, 6)
    for s in (-1, 1):
        ell(p, (s * .14, .47, 1.14), (.025, .03, .035), "#101418", "gloss", 8, 6)
        ell(p, (s * .22, -.05, .78), (.05, .24, .13), "#ffb01f", "gloss", 12, 8)
    ell(p, (0, -.45, .86), (.10, .14, .08), YELLOW, "gloss", 10, 6)
    p.cyl((-.28, .22, .98), (.28, .22, .98), .02, "gloss", RED, 8)
    return p


def fontein():
    """A round floor of tiles that he walks over, 11 m wide: rings of blue with a sun and 13 spouts."""
    p = Part()
    rings = ((5.5, "#2f64a8"), (5.2, "#f4ead2"), (4.7, "#3f9fc8"), (3.9, "#8fd8e6"), (2.9, "#3f9fc8"), (2.1, "#f4ead2"), (1.8, "#ffc52e"))
    for k, (r, c) in enumerate(rings):
        z = .012 + k * .007
        p.lathe([(r + .02, 0), (r, z), (0, z)], "mosaic", c, 64, hard=10)      # from the bottom up, or it lies inside out and nobody sees it
    for k in range(16):
        a, w = k * PI / 8, .13
        q = np.array([(1.7 * math.cos(a - w), 1.7 * math.sin(a - w)), (2.75 * math.cos(a), 2.75 * math.sin(a)), (1.7 * math.cos(a + w), 1.7 * math.sin(a + w))])
        p.plate(q, (), .066, .008, "mosaic", "#ff9a2e")
    spots = [(0, 0)] + [(2.35 * math.cos(k * PI / 2.5), 2.35 * math.sin(k * PI / 2.5)) for k in range(5)] + [(4.3 * math.cos(k * PI / 3.5), 4.3 * math.sin(k * PI / 3.5)) for k in range(7)]
    for x, y in spots:
        p.lathe([(.19, .03), (.16, .082), (.05, .068), (.05, .075), (0, .075)], "steel", "#dfe5e8", 20, (x, y, 0))
        p.lathe([(.26, .070), (.20, .070)], "glow", rgb("#bfeaff"), 20, (x, y, 0))
    return p


def piano():
    """The edge of the piano in the pavement, 7.2 m long and 1.9 m deep, its keys lie loose inside (Toets)."""
    p = Part()
    for s in (-1, 1):
        p.box(-3.75, 3.75, s * .95, s * 1.12, 0, .055, "gloss", "#16181c", .01)
        p.box(s * 3.6, s * 3.75, -.95, .95, 0, .055, "gloss", "#16181c", .01)
    p.box(-3.6, 3.6, -.95, .95, 0, .012, "gloss", "#16181c", 0)
    return p


def toets():
    """One key, 0.86 m wide and 1.86 m long, white: the game lights it."""
    return Part().box(-.43, .43, -.93, .93, 0, .035, "gloss", WHITE, .012)


def was():
    """The car wash he drives through: 14 m long along y, an opening of 5.2 m wide and 4.1 m high."""
    p, rng = Part(), np.random.default_rng(9)
    L, w, h = 7.0, 2.6, 4.1
    for s in (-1, 1):
        for a, b in ((-L, -L + 1.0), (-2.4, -1.6), (1.6, 2.4), (L - 1.0, L)):
            p.box(s * (w - .04), s * (w + .60), a - .03, b + .03, 0, h - .01, "gloss", "#ffffff", .03)
        p.box(s * w, s * (w + .55), -L, L, 0, .75, "gloss", BLUE, .03)
        p.box(s * (w + .02), s * (w + .52), -L, L, 3.2, h - .02, "gloss", "#ffffff", .03)
        for a, b in ((-L + 1.0, -2.4), (-1.6, 1.6), (2.4, L - 1.0)):
            p.box(s * (w + .20), s * (w + .26), a, b, .75, 3.2, "gloss", "#a8e4ff", 0)
        for k in range(9):
            ell(p, (s * (w + .56), -L + 1.0 + k * 1.5, .38), (.03, .22, .22), ("#8fd8ff", WHITE)[k % 2], "gloss", 14, 8)
    p.box(-w - .75, w + .75, -L - .15, L + .15, h, h + .30, "gloss", BLUE, .05)
    p.box(-w - .55, w + .55, -L, L, h + .30, h + .42, "gloss", "#eef4f8", .02)
    for s in (-1, 1):                                          # both ends: an arch of foam balls with lights and the picture of a car in bubbles
        y = s * (L + .15)
        for k in range(17):
            a = PI * k / 16
            x, z = (w + .55) * math.cos(a) * 1.02, h + .15 + 1.55 * math.sin(a)
            ell(p, (x, y, z), (.42 + .08 * (k % 2), .30, .42 + .08 * (k % 2)), (WHITE, "#cdefff")[k % 2], "gloss", 14, 9)
        P = np.array([((w + .3) * math.cos(a), h + .15 + 1.35 * math.sin(a)) for a in np.linspace(0, PI, 24)])
        R = np.eye(3) if s > 0 else rotz(PI)
        q = Part()
        upright(q, P, (), .0, .2, "gloss", BLUE)
        r = Part()
        for m, l in beeld(9).mats.items():
            for a, T, N, U, C in l:
                r.add(m, a @ np.diag([1.45, .35, 1.0]) + [0, 0, 0], T, N, U, C)
        q.put(r, [(0, .08, h + .20)])
        for x, z, e in ((-1.9, .5, .16), (1.95, .65, .2), (-1.4, 1.0, .12), (1.35, 1.05, .13), (.2, 1.3, .1)):
            ell(q, (x, .10, h + .15 + z), (e, .09, e), "#bfeaff", "gloss", 14, 9)
        bulbs(q, [(x, .06, h - .18) for x in np.linspace(-2.5, 2.5, 15)], .06, "#fff0c0")
        p.put(q, [(0, y, 0)], R=R)
        # stripes that hang in the opening
        for k in range(12):
            x = -w + .25 + k * (2 * w - .5) / 11
            p.box(x - .13, x + .13, s * (L - .3) - .01, s * (L - .3) + .01, 3.15, h, "fabric", (BLUE, WHITE)[k % 2], 0)
    for y in (-4.4, 0, 4.4):                                    # pipes with spouts
        p.pipe([(-w + .06, y, .4), (-w + .06, y, h - .12), (w - .06, y, h - .12), (w - .06, y, .4)], .05, "steel", "#cfd6da", 8)
        for k in range(7):
            p.cyl((-w + .5 + k * (2 * w - 1) / 6, y, h - .12), (-w + .5 + k * (2 * w - 1) / 6, y, h - .28), .04, "gloss", YELLOW, 8)
    for y in np.linspace(-6, 6, 7):
        p.box(-1.9, 1.9, y - .22, y + .22, h - .04, h, "glow", rgb("#e8f6ff"), 0)
        for s in (-1, 1):
            p.box(s * (w - .05), s * (w + .02), y - .05, y + .05, .9, 3.1, "glow", rgb("#cfefff"), 0)
    p.box(-w, w, -L, L, 0, .02, "rubber", "#7f8c96", 0)
    for s in (-1, 1):
        p.box(s * 1.35, s * 1.42, -L, L, .02, .05, "gloss", YELLOW, 0)
    return p


def borstel():
    """A standing brush, 3 m high and 1.3 m wide: rings of soft strands in blue and white."""
    p, rng = Part(), np.random.default_rng(3)
    p.cyl((0, 0, 0), (0, 0, 3.4), .07, "steel", "#cfd6da", 10)
    # Skirts of soft lobes, one above the other; the colour climbs round it like on a barber's pole.
    lobes, tiers, high = 15, 11, .30
    A = np.arange(lobes * 4) * 2 * PI / (lobes * 4)
    for k in range(tiers):
        z = .14 + k * high * .98
        wave = np.array([1.0, .93, .80, .93])[np.arange(lobes * 4) % 4]
        turn = k * .09
        rings = [(z, .60), (z + .05, .615), (z + high * .55, .52), (z + high + .02, .40)]
        P = [np.stack([np.cos(A + turn) * r * wave, np.sin(A + turn) * r * wave, np.full(len(A), h)], 1) for h, r in rings]
        for q in range(lobes * 4):
            n = (q + 1) % (lobes * 4)
            tint = rgb((BLUE, "#3fc4ff", WHITE)[((q // 4) + k) % 3])
            for a in range(3):
                p.add("gloss", [P[a][q], P[a][n], P[a + 1][n], P[a + 1][q]], [(0, 1, 2), (0, 2, 3)], None, None, tint)
        p.add("gloss", np.concatenate([P[0], [[0, 0, z + .03]]]), [((q + 1) % (lobes * 4), q, lobes * 4) for q in range(lobes * 4)], None, None, rgb("#2a6fc0"))
    return p


def rol():
    """The brush that lies across, 4.6 m wide."""
    p = Part()
    q = borstel()
    for k in range(1):
        for m, l in q.mats.items():
            for P, T, N, U, C in l:
                R = np.array([[0, 0, 1.0], [0, 1.0, 0], [-1.0, 0, 0]])
                p.add(m, (P * [1, 1, 1.42]) @ R.T + [-2.3, 0, 0], T, N @ R.T, U, C)
    return p


def alle(parts):
    for n, f in (("Trampoline", trampoline), ("Speeltoren", toren), ("Schommel", schommel), ("Zitje", zitje), ("Wip", wip), ("Fontein", fontein),
                 ("Piano", piano), ("Toets", toets), ("Wasstraat", was), ("Borstel", borstel), ("Rol", rol)):
        parts[n] = f()
