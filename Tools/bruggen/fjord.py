"""De Fjordbrug: two gates of granite and tarred wood with the heads of dragons, a hanging bridge between them.
Made as one sees them from the road (x to the right across it, y towards whoever comes, z up from the deck) and turned at the end.
The measures below are those of IslandBruggen.cpp."""
from basis import *

RAND, KABEL, TOP = 6.4, 7.45, 35.4
HOUT, HOUT2, DONKER, ROOD, WIT, GOUD_ = "#a8683a", "#8f5530", "#5b3420", "#a5301f", "#efe6d2", "#ffffff"
SCHILD = ("#c8322b", "#f2b92f", "#2f6fb5", "#3f8f4f", "#f0ead8", "#e0752a")


def dwars(q):
    """From the axes of a gate to those of the road."""
    return Part().put(q, yaw=PI / 2)


def been(z):
    """Middle, half width and half depth of a leg at height z: both lean inwards."""
    t = np.clip(z / TOP, 0, 1)
    return 8.95 - 1.5 * t, 1.75 - .55 * t, 2.0 - .6 * t


def band(p, z, s, h=.34, uit=.12, mat="goud", col=WHITE):
    m, a, b = been(z)
    p.box(s * m - a - uit, s * m + a + uit, -b - uit, b + uit, z - h / 2, z + h / 2, mat, col, .05)


def schild(p, x, y, z, r, i, face=1):
    """A round shield: painted quarters, a rim and a boss of iron."""
    c = SCHILD[i % 6]
    d = SCHILD[(i + 4) % 6] if i % 2 else SCHILD[(i + 3) % 6]
    q = Part()
    n = 32
    a = np.arange(n + 1) / n * 2 * PI
    for k in range(4):
        w = np.linspace(k * PI / 2, (k + 1) * PI / 2, 9)
        out = np.vstack([[(0, 0)], np.stack([np.cos(w), np.sin(w)], 1) * r])
        q.plate(out, (), .10, .10, "verf", c if k % 2 else d)
    ring = np.stack([np.cos(a[:-1]) * r, np.sin(a[:-1]) * r, np.full(n, .09)], 1)
    q.pipe(ring, .055, "staal", "#c9ced2", 6, True)
    q.lathe([(r * .30, .08), (r * .30, .13), (r * .24, .22), (r * .12, .30), (.001, .33)], "goud", WHITE, 16)
    p.put(q, [(x, y, z)], R=STAND if face > 0 else rotz(PI) @ STAND)
    return p


def neus(z, hx, hy):
    """The outline of a pier: round noses against the current."""
    a = np.linspace(-PI / 2, PI / 2, 9)
    r = np.stack([hx - hy + np.cos(a) * hy, np.sin(a) * hy], 1)
    return np.column_stack([np.vstack([r, -r]), np.full(18, z)])


def pijler():
    """The pier below it, one metre long: made as long as it has to be (its stone does not stretch, that lies in the world)."""
    p = Part()
    z = np.array([-1, -.80, -.79, -.45, -.44, 0])
    loft(p, [neus(*r) for r in zip(z, (15.6, 14.6, 14.0, 13.0, 12.6, 12.2), (6.6, 5.8, 5.2, 4.7, 4.4, 4.0))], "steenblok", "#ffffff", True, True)
    return dwars(p)


def toren():
    q = Part()
    rng = np.random.default_rng(4)
    # ---- the head of the pier: the pier itself is a part of its own, as long as the water is deep
    loft(q, [neus(*r) for r in zip((-3.2, -3.2, -2.3, -2.3, -1.1), (12.2, 12.9, 13.1, 12.6, 12.4), (4.0, 4.6, 4.8, 4.3, 4.1))], "steenblok", "#ffffff", True, True)
    for s in (-1, 1):
        # granite feet, a step narrower than the pier
        m0, a0, b0 = been(0)
        paal(q, [(s * (m0 + .1), 0, -1.2, a0 + .75, b0 + .95, .3), (s * (m0 + .1), 0, .9, a0 + .65, b0 + .85, .3), (s * (m0 + .1), 0, 1.0, a0 + .35, b0 + .5, .25),
                 (s * been(6.)[0], 0, 6.0, a0 + .10, b0 + .22, .25)], "steenblok", "#ffffff")
        paal(q, [(s * been(6.)[0], 0, 5.9, a0 + .4, b0 + .5, .2), (s * been(6.)[0], 0, 6.5, a0 + .4, b0 + .5, .2), (s * been(6.)[0], 0, 6.75, a0 + .1, b0 + .2, .2)], "steenrond", "#ffffff")
        # the wooden leg: a core, standing boards with seams, round posts on the corners
        paal(q, [(s * been(z)[0], 0, z, been(z)[1] - .1, been(z)[2] - .1, .02) for z in (6.4, 20., TOP)], "plankdonker", DONKER)
        for z0, z1 in ((6.75, 12.2), (12.6, 18.2), (18.6, 24.2), (24.6, 30.6)):
            for f in (-1, 1):
                for ax in (0, 1):
                    k = 7 if ax == 0 else 8
                    for i in range(k):
                        t = (i + .5) / k * 2 - 1
                        (m, a, b), (n, c, d) = been(z0), been(z1)
                        A = (s * m + t * (a - .22), f * b, z0) if ax == 0 else (s * m + f * a, t * (b - .22), z0)
                        B = (s * n + t * (c - .22), f * d, z1) if ax == 0 else (s * n + f * c, t * (d - .22), z1)
                        w = 2 * ((a if ax == 0 else b) - .22) / k - .035
                        col = tone(HOUT if (i + int(z0)) % 3 else HOUT2, float(rng.uniform(.88, 1.12)))
                        lat(q, A, B, w if ax == 0 else .16, .16 if ax == 0 else w, "plankdonker", col, (0, 1, 0), .02)
        for ex in (-1, 1):
            for ey in (-1, 1):
                P = np.array([(s * been(z)[0] + ex * been(z)[1], ey * been(z)[2], z) for z in np.linspace(6.6, TOP, 7)])
                q.pipe(P, .27, "plankdonker", HOUT2, 10)
        for z in (6.95, 12.4, 18.4, 24.4):
            band(q, z, s)
            band(q, z - .36, s, .16, .05, "plankdonker", DONKER)
            band(q, z + .36, s, .16, .05, "plankdonker", DONKER)
        # the fire bowl on the granite, on the side of whoever comes
        for f in (-1, 1):
            q.lathe([(.12, -1.), (.18, -.5), (.62, -.1), (.86, .30), (.80, .34), (.5, .1), (.001, .05)], "staal", "#3a3d40", 18, (s * 8.9, f * 3.35, 7.4))
            lat(q, (s * 8.9, f * 2.0, 6.5), (s * 8.9, f * 3.4, 6.6), .3, .3, "staal", "#3a3d40")
            for i in range(5):
                a = i * 2 * PI / 5
                c = (s * 8.9 + .3 * math.cos(a) * (i > 0), f * 3.35 + .3 * math.sin(a) * (i > 0), 7.5)
                q.cyl(c, (c[0], c[1], c[2] + (1.25 if i == 0 else .75)), .34 if i == 0 else .24, "vlam", "#ffb040", 8, .02)
    # ---- the gate: three arches one before the other, a wall of boards above them, shields in a row
    for f in (-1, 1):
        for k, (w, d, c) in enumerate(((.42, 1.75, HOUT2), (.36, 1.95, HOUT), (.22, 2.12, GOUD_))):
            boogplaat(q, 6.72 + (0, .42, .30)[k] - .02, 5.4, 3.7 + (0, .42, .30)[k], w, d if f > 0 else -d + .5, .5, "goud" if k == 2 else "plankdonker", c, 30, 2.3)
        a = boogpunten(7.05, 4.0, 30, 2.3) + [0, 5.4]
        wall = np.vstack([[(-8.2, 5.4)], a, [(8.2, 5.4), (8.0, 13.6), (-8.0, 13.6)]])
        upright(q, wall, (), 1.7 if f > 0 else -1.7 + .2, .2, "plankdonker", DONKER)
        n = 26
        for i in range(n):                                # standing boards that follow the arch
            x = -7.5 + 15. * (i + .5) / n
            lo = 5.4 + 4.0 * max(0., 1 - abs(x / 7.05) ** 2.3) ** (1 / 2.3) + .30 if abs(x) < 7.05 else 5.5
            q.box(x - .27, x + .27, f * 1.70, f * 1.80, lo, 13.4, "plankdonker", tone(HOUT if i % 3 else HOUT2, float(rng.uniform(.88, 1.12))), .02)
        for i in range(7):
            x = (i - 3) * 2.0
            schild(q, x, f * 1.84, 11.55, .88, i + (3 if f < 0 else 0), f)
        q.box(-8.3, 8.3, f * 1.66, f * 2.12, 12.75, 13.15, "plankdonker", HOUT, .04)
        q.box(-8.3, 8.3, f * 1.66, f * 2.05, 13.15, 13.3, "goud", WHITE, .03)
    q.box(-7.6, 7.6, -1.7, 1.7, 9.75, 13.5, "plankdonker", DONKER, 0)
    for i in range(9):                                    # beams under the ceiling of the gate
        x = -6.4 + i * 1.6
        q.box(x - .12, x + .12, -1.75, 1.75, 9.45, 9.8, "plankdonker", HOUT2, .02)
    # ---- the gallery: a row of little columns with round arches, a roof of slate over it
    for f in (-1, 1):
        q.box(-8.4, 8.4, f * 1.55 - .1, f * 1.55 + .1, 13.5, 14.1, "plankdonker", HOUT, .03)
        for i in range(12):
            x = -6.05 + i * 1.1
            q.cyl((x, f * 1.55, 14.1), (x, f * 1.55, 15.5), .10, "plankdonker", HOUT, 10, .085)
            q.lathe([(.17, 0), (.17, .1), (.11, .18)], "goud", WHITE, 10, (x, f * 1.55, 14.08))
            if i < 11:
                g = Part()
                boogplaat(g, .45, 0, .45, .14, .07, .14, "plankdonker", HOUT2, 10)
                q.put(g, [(x + .55, f * 1.55, 15.4)])
        q.box(-8.4, 8.4, f * 1.55 - .14, f * 1.55 + .14, 15.95, 16.3, "plankdonker", HOUT2, .03)
    zadeldak(q, (0, 0, 16.3), 6.2, 1.55, 2.3, 1.15, col="#ffffff", randkleur=HOUT2)
    # ---- open crosses between the legs, then the top: a house on every leg and a hall between them
    for y in (-1., 1.):
        (m, a, _), (n, c, _) = been(19.5), been(27.5)
        lat(q, (-m + a, y, 19.4), (n - c, y, 27.6), .42, .5, "plankdonker", HOUT, (0, 1, 0), .04)
        lat(q, (m - a, y, 19.4), (-n + c, y, 27.6), .40, .48, "plankdonker", HOUT, (0, 1, 0), .04)
        q.box(-7, 7, y - .22, y + .22, 18.9, 19.45, "plankdonker", HOUT2, .04)
    for f in (-1, 1):                                     # a great golden sun where they cross
        g = Part()
        g.plate(ster(2.0, .72, 16), (), .1, .2, "goud", WHITE)
        g.lathe([(1.25, .1), (1.2, .28), (.9, .36), (.001, .4)], "verf", ROOD, 28)
        g.lathe([(.55, .36), (.5, .5), (.001, .62)], "goud", WHITE, 20)
        q.put(g, [(0, f * 1.2, 23.5)], R=STAND if f > 0 else rotz(PI) @ STAND)
    q.box(-6.6, 6.6, -1.5, 1.5, 27.6, 28.2, "plankdonker", HOUT2, .05)
    q.box(-6.2, 6.2, -1.25, 1.25, 28.2, 32.6, "plankdonker", DONKER, 0)
    for f in (-1, 1):
        for i in range(16):
            x = -5.8 + 11.6 * (i + .5) / 16
            if i % 4 in (1, 2):
                q.box(x - .34, x + .34, f * 1.26, f * 1.33, 28.3, 29.3, "plankdonker", HOUT2, .02)
            else:
                q.box(x - .34, x + .34, f * 1.26, f * 1.36, 28.3, 32.5, "plankdonker", tone(HOUT, float(rng.uniform(.88, 1.1))), .02)
        for i in range(4):                                # windows with light behind them
            x = -5.8 + 11.6 * (i * 4 + 2) / 16
            upright(q, np.vstack([boogpunten(.62, .75, 12) + [x, 31.2], [(x + .62, 29.4), (x - .62, 29.4)]]), (), f * 1.29 if f > 0 else -1.21, .08, "glowpaint", rgb("#ffcf7a", .9))
            g = Part()
            boogplaat(g, .6, 1.8, .72, .16, .1, .2, "plankdonker", HOUT2, 12)
            g.box(-.05, .05, -.06, .06, 0, 2.5, "plankdonker", HOUT2, .01).box(-.62, .62, -.06, .06, 1.1, 1.2, "plankdonker", HOUT2, .01).box(-.8, .8, -.1, .14, -.14, .02, "plankdonker", HOUT2, .02)
            q.put(g, [(x, f * 1.38, 29.4)])
        q.box(-6.6, 6.6, f * 1.2, f * 1.62, 32.5, 32.85, "plankdonker", HOUT2, .03)
    zadeldak(q, (0, 0, 32.8), 5.4, 1.4, 4.4, .95, randkleur=HOUT2)
    for s in (-1, 1):
        m, a, b = been(31.)
        q.box(s * m - a - .5, s * m + a + .5, -b - .5, b + .5, 30.5, 31.0, "plankdonker", HOUT2, .05)
        q.box(s * m - a - .35, s * m + a + .35, -b - .35, b + .35, 31.0, 31.16, "goud", WHITE, .03)
        for ex in (-1, 1):                                # the cable runs in at the front and out at the back
            q.box(s * m + ex * (a + .1) - .18, s * m + ex * (a + .1) + .18, -b, b, 31.1, TOP + .6, "plankdonker", HOUT, .04)
            for ey in (-1, 1):
                q.box(s * m + ex * (a - .2) - .32, s * m + ex * (a - .2) + .32, ey * b - .18, ey * b + .18, 31.1, TOP + .6, "plankdonker", HOUT2, .04)
        q.box(s * m - a - .3, s * m + a + .3, -b - .3, b + .3, TOP + .6, TOP + .95, "plankdonker", HOUT2, .04)
        q.box(s * m - .7, s * m + .7, -b + .1, b - .1, 31.1, TOP - .45, "steenrond", WHITE, .1)
        schilddak(q, (s * m, 0, TOP + .95), a + .2, b + .2, 2.6, .85, .42)
        z = TOP + 3.55
        q.box(s * m - .62, s * m + .62, -.72, .72, z - .2, z + 1.2, "plankdonker", HOUT, .04)
        q.box(s * m - .72, s * m + .72, -.82, .82, z + 1.15, z + 1.32, "goud", WHITE, .03)
        schilddak(q, (s * m, 0, z + 1.3), .7, .8, 3.4, .42, .02)
        q.cyl((s * m, 0, z + 4.4), (s * m, 0, z + 6.4), .09, "goud", WHITE, 10, .03)
        q.ball((s * m, 0, z + 5.0), .27, "goud", WHITE, 16, 10)
    # the ship that turns with the wind stands on the middle
    q.box(-.75, .75, -.75, .75, 36.6, 38.4, "plankdonker", HOUT, .04)
    q.box(-.86, .86, -.86, .86, 38.3, 38.5, "goud", WHITE, .03)
    schilddak(q, (0, 0, 38.45), .8, .8, 4.6, .5, .02)
    q.cyl((0, 0, 42.6), (0, 0, 45.2), .1, "goud", WHITE, 10, .05)
    return dwars(q)


def windschip():
    """A golden longship, turning on the needle of the middle roof: bow towards +x."""
    p = Part()
    n = 40
    t = np.linspace(-1, 1, n + 1)
    top = .30 + .95 * np.abs(t) ** 3.2
    low = -.15 + .75 * np.abs(t) ** 4
    out = np.vstack([np.column_stack([t * 1.9, low]), np.column_stack([t * 1.9 + .12 * t, top])[::-1]])
    upright(p, out, (), .06, .12, "goud", WHITE)
    p.cyl((0, 0, -.6), (0, 0, 2.5), .05, "goud", WHITE, 8)
    s = np.vstack([[(-.95, 1.0), (.95, 1.0)], np.column_stack([.95 + .22 * np.sin(np.linspace(0, PI, 8)), np.linspace(1.0, 2.3, 8)]), [(-.95, 2.3)]])
    upright(p, s, (), .04, .08, "verf", ROOD)
    for i in range(5):
        p.ball((-1.1 + i * .55, .08, .34), .14, "verf", SCHILD[i], 10, 6)
        p.ball((-1.1 + i * .55, -.08, .34), .14, "verf", SCHILD[i], 10, 6)
    return p


def draak():
    """The head of a dragon on its neck, looking along +x; the neck comes out of the ridge at the origin. Tar brown with gold."""
    k = Klei(.10)
    H, L = "#8a4f2a", "#c98a45"
    k.buis([(-1.2, 0, -.55), (-.3, 0, -.1), (.55, 0, .75), (.95, 0, 1.9), (1.35, 0, 2.75)], [.46, .5, .47, .40, .40], H)
    k.bol((1.75, 0, 3.05), (.72, .46, .46), H, .18)                                     # skull
    k.buis([(2.0, 0, 3.12), (2.75, 0, 3.0), (3.35, 0, 3.02)], [.40, .32, .27], H, .15)       # upper jaw
    k.bol((3.42, 0, 3.12), (.27, .30, .22), H, .10)
    k.buis([(1.75, 0, 2.75), (2.45, 0, 2.42), (3.0, 0, 2.38), (3.25, 0, 2.55)], [.28, .22, .17, .10], H, .10)  # lower jaw
    k.buis([(2.0, 0, 2.72), (2.7, 0, 2.62), (3.2, 0, 2.72), (3.55, 0, 2.58)], [.12, .11, .08, .03], "#c8322b", .04)    # tongue
    for s in (-1, 1):
        k.bol((2.16, s * .30, 3.40), (.25, .17, .15), L, .10)                               # brow
        k.bol((2.24, s * .36, 3.24), (.17, .12, .15), "#fff0b0", .02)                       # eye
        k.bol((2.33, s * .455, 3.25), (.055, .035, .085), "#171310", .01)
        k.bol((3.56, s * .13, 3.27), (.06, .05, .045), "#2a1408", .03, cut=True)               # nostril
        k.buis([(1.65, s * .3, 3.38), (1.2, s * .48, 3.75), (.65, s * .55, 3.92), (.2, s * .46, 3.86)], [.17, .13, .09, .02], "#f2dfb2", .05)  # horn
        k.buis([(1.55, s * .4, 2.95), (1.15, s * .72, 2.9), (.78, s * .86, 3.06)], [.14, .10, .02], L, .06)        # ear
        for x, z, l in ((2.55, 2.80, .20), (2.85, 2.79, .17), (3.12, 2.80, .19), (3.35, 2.84, .23)):
            k.buis([(x, s * .20, z + .06), (x + .03, s * .20, z - l)], [.055, .008], "#fff6e0", .015)
    for i in range(9):                                                                   # a crest down the neck
        t = i / 8
        q = np.array([(1.45, 3.45), (1.0, 3.05), (.62, 2.55), (.40, 2.0), (.22, 1.5), (-.02, 1.0), (-.35, .62), (-.75, .28), (-1.1, .05)][i])
        k.buis([(q[0] + .1, 0, q[1] - .15), (q[0] - .22, 0, q[1] + .10), (q[0] - .48, 0, q[1] + .26)], [.15, .10, .02], "#f0b93a", .04)
    for i in range(7):                                                                   # rings of carving round it
        t = .12 + i * .115
        P = np.array([(-1.2, -.55), (-.3, -.1), (.55, .75), (.95, 1.9), (1.35, 2.75)])
        s = t * 4
        j = int(s)
        c = P[j] + (P[j + 1] - P[j]) * (s - j)
        d = unit(P[j + 1] - P[j])
        k.vorm(lambda X, c=c, d=d: np.hypot(np.hypot((X[..., 0] - c[0]) * -d[1] + (X[..., 2] - c[1]) * d[0], X[..., 1]) - .47, (X[..., 0] - c[0]) * d[0] + (X[..., 2] - c[1]) * d[1]) - .05,
               (c[0] - .65, -.65, c[1] - .65), (c[0] + .65, .65, c[1] + .65), "#f0b93a", .03)
    p = Part()
    k.af(p, .0362, ruw=.006, grof=.5, kleur=.07)
    return p


def dek():
    """Six metres of the hanging deck. x: from its middle."""
    p = Part()
    H = 3.0
    p.box(-H, H, -RAND, RAND, -.42, .02, "staal", "#7c5a44", 0)
    for s in (-1, 1):
        p.box(-H, H, s * 5.62, s * RAND, 0, .16, "steenrond", "#e8e2d6", .03)
        # the side: a painted board with a wave of gold, a truss under it
        p.box(-H, H, s * RAND, s * (RAND + .10), -.62, .2, "verf", ROOD, .02)
        w = np.linspace(-H, H, 49)
        path = np.column_stack([w, np.full(49, s * (RAND + .13)), -.22 + .13 * np.sin(w / H * 2 * PI)])
        p.pipe(path, .055, "goud", WHITE, 6)
        p.cyls([(-H, s * 6.0, -2.3)], [(H, s * 6.0, -2.3)], .16, "staal", "#8a4a34", 10)
        p.cyls([(-H, s * 6.0, -.45), (0, s * 6.0, -2.3), (-H, s * 6., -.45)], [(0, s * 6.0, -2.3), (H, s * 6.0, -.45), (-H, s * 6., -2.3)], [.11, .11, .09], "staal", "#8a4a34", 8)
        # the railing: wooden posts with a golden cap, three steel ropes, a round hand rail
        for x in (-H, 0):
            p.box(x + .02, x + .26, s * 6.02, s * 6.26, .1, 1.24, "plankdonker", HOUT2, .03)
            p.lathe([(.18, 0), (.18, .05), (.10, .12), (.12, .2), (.001, .3)], "goud", WHITE, 10, (x + .14, s * 6.14, 1.22))
        p.cyls([(-H, s * 6.14, z) for z in (.38, .62, .86)], [(H, s * 6.14, z) for z in (.38, .62, .86)], .022, "staal", "#d5d9dc", 6)
        p.cyl((-H, s * 6.14, 1.1), (H, s * 6.14, 1.1), .075, "plankdonker", HOUT, 10)
    for x in (-H, 0):
        p.box(x, x + .3, -6.9, 6.9, -.95, -.4, "staal", "#8a4a34", .02)
        p.cyls([(x + .15, -6.0, -2.3), (x + .15, -6., -2.3), (x + .15, 6., -2.3)], [(x + .15, 6.0, -2.3), (x + .15, 0, -.8), (x + .15, 0, -.8)], [.1, .08, .08], "staal", "#8a4a34", 8)
    return p


def kabel():
    """One metre of the great cable, along x."""
    p = Part()
    a = np.linspace(0, 2 * PI, 13)[:-1]
    ring = lambda x, r: np.column_stack([np.full(12, x), np.cos(a) * r, np.sin(a) * r])
    loft(p, [ring(-.5, .27), ring(.5, .27)], "staal", "#e9e4d8", True, True)
    return p


def klem():
    """The clamp from which a hanger hangs, and the lamp on top of it."""
    p = Part()
    p.cyl((-.3, 0, 0), (.3, 0, 0), .36, "staal", "#b8bdc0", 14)
    p.box(-.12, .12, -.1, .1, -.62, -.2, "staal", "#b8bdc0", .03)
    p.cyl((0, 0, .3), (0, 0, .5), .09, "staal", "#b8bdc0", 8)
    return p


def lampje():
    return Part().ball((0, 0, 0), .24, "bol", rgb("#ffdf9a", .9), 14, 9)


def hanger():
    """One metre of a hanger, downwards from its origin."""
    p = Part()
    p.cyl((0, 0, -1), (0, 0, 0), .05, "staal", "#d5d9dc", 8)
    return p


def anker():
    """Where a cable goes into the rock: a house of granite with grass on its roof, a door and a lit window. x: the way the cable comes from
    (the bridge), origin at the edge of the road's deck height, its middle where the cable goes in."""
    p = Part()
    paal(p, [(0, 0, -9., 5.4, 3.1, .3), (0, 0, 2.6, 4.9, 2.6, .3)], "steenblok", WHITE)
    paal(p, [(0, 0, 2.5, 5.2, 2.9, .2), (0, 0, 2.9, 5.2, 2.9, .2)], "steenrond", WHITE)
    # the roof: planks, turf on it, tall grass
    zadeldak(p, (0, 0, 2.95), 4.8, 2.6, 2.1, .7, .3, "mos", "#ffffff", randkleur=HOUT2, bocht=.02)
    for f in (-1, 1):
        upright_x = np.array([(-2.6, 2.9), (2.6, 2.9), (0, 4.9)])
        g = Part()
        upright(g, upright_x, (), .1, .2, "plankdonker", HOUT)
        p.put(g, [(f * 4.7, 0, 0)], yaw=f * -PI / 2)
    rng = np.random.default_rng(8)
    for s in (-1, 1):
        n = 420
        t = rng.uniform(0.02, .98, n)
        x = rng.uniform(-5.2, 5.2, n)
        y = s * (3.3 * (1 - t))
        z = 2.95 - .38 + 2.48 * t
        c = np.array([rgb(c)[:3] for c in ("#5f8f35", "#7fae48", "#97b95a", "#4d7a30")])[rng.integers(0, 4, n)]
        up = unit(np.column_stack([rng.normal(0, .25, n), rng.normal(0, .25, n) + s * .15, np.ones(n)]))
        sd = unit(np.cross(up, rng.normal(size=(n, 3))))
        R = np.stack([up, sd, np.cross(up, sd)], 2)
        p.put(blaadje(), np.column_stack([x, y, z]), R=R, scale=rng.uniform(.25, .55, n), tint={"leaf": c})
    # the door and a window on the side of the road
    for s in (-1, 1):
        g = Part()
        upright(g, np.vstack([boogpunten(.62, .5, 12) + [0, 1.6], [(.62, 0), (-.62, 0)]]), (), .08, .3, "plankdonker", ROOD)
        boogplaat(g, .62, 1.6, .5, .2, .14, .3, "steenrond", WHITE, 12)
        g.box(-.82, -.62, -.16, .14, 0, 1.6, "steenrond", WHITE, .02).box(.62, .82, -.16, .14, 0, 1.6, "steenrond", WHITE, .02)
        g.ball((.4, .1, .95), .06, "goud", WHITE, 8, 6)
        for x in (-2.6, 2.6):
            g.box(x - .5, x + .5, -.16, .02, .95, 1.85, "glowpaint", rgb("#ffcf7a", .9), 0)
            for a, b in ((-.6, -.48), (.48, .6), (-.04, .04)):
                g.box(x + a, x + b, -.16, .1, .85, 1.95, "plankdonker", WIT, .01)
            for a, b in ((.85, .97), (1.83, 1.95), (1.37, 1.43)):
                g.box(x - .6, x + .6, -.16, .09, a, b, "plankdonker", WIT, .01)
        p.put(g, [(0, s * 2.76, 0)], yaw=0 if s > 0 else PI)
    # the stone the cable goes into
    paal(p, [(4.2, 0, 2.7, 1.2, .9, .2), (4.0, 0, 5.1, .8, .8, .2)], "steenblok", WHITE)
    p.cyl((4.2, 0, 4.4), (5.2, 0, 4.75), .5, "staal", "#b8bdc0", 16)
    return p


def balkon():
    """The glass floor half-way: half a circle beside the deck. x along the road, y outwards from the edge of the deck at 0."""
    p = Part()
    R_ = 6.4
    a = np.linspace(0, PI, 33)
    rim = np.stack([np.cos(a) * R_, np.sin(a) * R_], 1)
    glas = np.stack([np.cos(a) * (R_ - .42), np.sin(a) * (R_ - .42)], 1)
    glas = np.vstack([[(R_ - .42, .35)], glas[1:-1], [(-R_ + .42, .35)]])
    p.plate(np.vstack([rim]), [glas[::-1]], .16, .3, "plankdonker", HOUT)
    p.plate(glas, (), .13, .10, "glasvloer", WHITE)
    for x in np.linspace(-4.5, 4.5, 4):                    # the beams that carry the glass
        y = math.sqrt((R_ - .3) ** 2 - x * x)
        p.box(x - .07, x + .07, 0, y, -.12, .02, "staal", "#c9ced2", .01)
    for y in (2.1, 4.2):
        x = math.sqrt((R_ - .3) ** 2 - y * y)
        p.box(-x, x, y - .07, y + .07, -.12, .02, "staal", "#c9ced2", .01)
    b = np.linspace(0, PI, 25)
    path = np.column_stack([np.cos(b) * (R_ - .14), np.sin(b) * (R_ - .14), np.zeros(25)])
    p.pipe(path + [0, 0, 1.12], .08, "plankdonker", HOUT, 10)
    p.pipe(path + [0, 0, -.35], .2, "staal", "#8a4a34", 10)
    for i in range(0, 25, 3):
        q = path[i]
        p.cyl((q[0], q[1], -.2), (q[0], q[1], 1.12), .07, "plankdonker", HOUT2, 10)
        p.lathe([(.12, 0), (.12, .05), (.08, .1), (.001, .22)], "goud", WHITE, 10, (q[0], q[1], 1.16))
    g = np.stack([path[:, None] * [.996, .996, 1] + [0, 0, .24], path[:, None] * [.996, .996, 1] + [0, 0, 1.0]], 1)[:, :, 0]
    p.sheet(g, "glas", "#d8f0f6", None, True, two=True)
    for x in (-5.0, -1.7, 1.7, 5.0):                       # brackets down to the truss of the bridge
        y = math.sqrt(R_ ** 2 - x * x)
        lat(p, (x, y * .85, -.3), (x, -.5, -2.3), .16, .22, "staal", "#8a4a34")
    return p


def kijker():
    """A brass telescope on a foot, looking along +x."""
    p = Part()
    p.lathe([(.26, 0), (.26, .05), (.07, .14), (.05, .5), (.05, 1.0), (.09, 1.06), (.001, 1.1)], "staal", "#3a5a78", 16)
    d = unit(np.array([1, 0, -.18]))
    A = np.array([-.45, 0, 1.28])
    p.cyl(A, A + d * .5, .075, "goud", WHITE, 16).cyl(A + d * .45, A + d * 1.0, .10, "staal", "#3a5a78", 16).cyl(A + d * .98, A + d * 1.12, .13, "goud", WHITE, 16)
    p.cyl(A - d * .08, A + d * .02, .10, "rubber", "#202326", 14)
    p.box(-.06, .06, -.13, .13, 1.02, 1.24, "goud", WHITE, .02)
    return p


def mand():
    """A round basket that hangs from a rope: one can stand in it. The floor at 0, the rope from 3.1 up."""
    p = Part()
    n = 28
    a = np.arange(n) / n * 2 * PI
    p.lathe([(1.0, -.12), (1.12, -.06), (1.12, .06), (1.0, .08), (.001, .08)], "plank", HOUT, 28)
    for i in range(n):                                    # staves, leaning out
        c, s = math.cos(a[i]), math.sin(a[i])
        if c > 0 or abs(s * 1.24) > .32:                   # an opening at the back to step in
            lat(p, (c * 1.08, s * 1.08, -.05), (c * 1.24, s * 1.24, 1.05), .25, .07, "plankdonker", tone(HOUT if i % 4 else ROOD, 1. - .1 * (i % 3)), (c, s, 0), .02)
    for r, z in ((1.15, .22), (1.21, .62), (1.27, 1.06)):
        ring = np.stack([np.cos(a) * r, np.sin(a) * r, np.full(n, z)], 1)
        keep = ~((np.abs(ring[:, 1]) < .36) & (ring[:, 0] < 0))
        k = np.array([j for j in np.roll(np.arange(n), -(n // 2 + 2)) if keep[j]])
        p.pipe(ring[k], .055 if z < 1 else .08, "goud" if z < 1 else "touw", WHITE, 8)
    for i in range(4):
        w = PI / 4 + i * PI / 2
        c, s = math.cos(w), math.sin(w)
        p.pipe([(c * 1.27, s * 1.27, 1.0), (c * 1.0, s * 1.0, 1.9), (c * .4, s * .4, 2.75), (0, 0, 3.1)], .035, "touw", WHITE, 6)
    p.ball((0, 0, 3.12), .15, "goud", WHITE, 12, 8)
    return p


def kraan():
    """The little gate at the start of the gangway, with an arm that reaches out over the basket: the rope hangs at y = 3.4."""
    p = Part()
    for k in (-1, 1):
        p.box(k * 1.28 - .15, k * 1.28 + .15, -.15, .15, -.5, 4.5, "plankdonker", HOUT2, .04)
        p.box(k * 1.28 - .19, k * 1.28 + .19, -.19, .19, .0, .22, "goud", WHITE, .02)
        lat(p, (k * 1.28, 0, 3.6), (k * .5, 0, 4.4), .16, .18, "plankdonker", HOUT)
    p.box(-1.75, 1.75, -.18, .18, 4.4, 4.72, "plankdonker", HOUT, .05)
    p.box(-.17, .17, -.5, 4.1, 4.72, 5.08, "plankdonker", HOUT2, .04)
    lat(p, (0, .05, 5.9), (0, 3.5, 5.05), .09, .09, "staal", "#c9ced2")
    p.box(-.13, .13, -.13, .13, 5.0, 6.0, "plankdonker", HOUT2, .03)
    g = Part()
    g.lathe([(.44, -.09), (.50, -.09), (.42, -.04), (.42, .04), (.50, .09), (.44, .09)], "goud", WHITE, 24)
    for i in range(6):
        w = i * PI / 3
        g.cyl((0, 0, 0), (math.cos(w) * .44, math.sin(w) * .44, 0), .035, "goud", WHITE, 6)
    g.cyl((0, 0, -.2), (0, 0, .2), .08, "staal", "#3a3d40", 10)
    p.put(g, [(.0, 3.4 - .42, 4.55)], R=roty(PI / 2))
    schilddak(p, (0, .0, 5.95), .5, .5, 1.1, .3, .02)
    schild(p, 0, .2, 4.56, .42, 2, 1)
    schild(p, 0, -.2, 4.56, .42, 1, -1)
    return p


def steiger():
    """The gangway between the deck and the basket: 1.6 wide, 2.2 long along +y."""
    p = Part()
    for i in range(11):
        p.box(-.92, .92, i * .2 + .01, i * .2 + .19, .02, .10, "plank", tone(HOUT, 1.05 - .09 * (i % 3)), .01)
    for k in (-1, 1):
        p.box(k * .85 - .07, k * .85 + .07, -.3, 2.2, -.16, .02, "plankdonker", HOUT2, .02)
        lat(p, (k * .85, 1.9, -.1), (k * .85, -.5, -1.9), .12, .14, "plankdonker", HOUT2)
        for y in (.15, 2.1):
            p.cyl((k * .88, y, 0), (k * .88, y, 1.12), .05, "plankdonker", HOUT, 10)
        p.pipe([(k * .88, .1, 1.1), (k * .88, 1.1, 1.02), (k * .88, 2.15, 1.1)], .045, "touw", WHITE, 8)
        p.pipe([(k * .88, .1, .6), (k * .88, 1.1, .53), (k * .88, 2.15, .6)], .03, "touw", WHITE, 8)
    return p


def koord():
    """One metre of rope, downwards from its origin."""
    p = Part()
    p.cyl((0, 0, -1), (0, 0, 0), .035, "touw", WHITE, 8)
    return p


def kabeltje():
    """One metre of thin rope along x."""
    p = Part()
    p.cyl((-.5, 0, 0), (.5, 0, 0), .03, "touw", WHITE, 6)
    return p


def paaltje():
    """A post that keeps the cars out: tarred wood with a golden dragon's head, small."""
    p = Part()
    p.cyl((0, 0, -.1), (0, 0, .95), .115, "plankdonker", HOUT2, 14)
    p.lathe([(.15, .70), (.15, .78), (.12, .80)], "goud", WHITE, 14).lathe([(.15, .92), (.17, .97), (.12, 1.04), (.06, 1.10), (.001, 1.12)], "goud", WHITE, 14)
    return p


def vlot():
    """The raft at the foot: 22 by 8 metres of planks on logs, a red boat house, barrels, a rowing boat, two landings for the baskets. The deck at 0."""
    p = Part()
    rng = np.random.default_rng(3)
    for y in np.arange(-3.6, 3.7, .8):
        p.cyl((-11.2, y, -.62), (11.2, y, -.62), .42, "bark", "#8a6a4a", 12)
    n = 74
    x = np.linspace(-11, 11, n + 1)
    p.boxes(np.column_stack([x[:-1] + .012, x[1:] - .012, np.full(n, -4) + rng.uniform(-.08, .08, n), np.full(n, 4) + rng.uniform(-.08, .08, n), np.full(n, -.2), np.full(n, 0.)]),
            "plank", np.array([tone(HOUT, float(v)) for v in rng.uniform(.85, 1.15, n)]), .015)
    # the house for the boats
    g = Part()
    g.box(-2.6, 2.6, -1.7, 1.7, 0, 2.5, "plankdonker", DONKER, 0)
    for f in (-1, 1):
        for i in range(18):
            u = -2.6 + 5.2 * (i + .5) / 18
            if f > 0 and abs(u) < 1.05:
                continue
            g.box(u - .135, u + .135, f * 1.7, f * 1.78, .05, 2.5, "verf", tone(ROOD, float(rng.uniform(.9, 1.1))), .015)
        for i in range(12):
            v = -1.7 + 3.4 * (i + .5) / 12
            g.box(f * 2.6, f * 2.68, v - .13, v + .13, .05, 2.5 + 1.3 * (1 - abs(v) / 1.7), "verf", tone(ROOD, float(rng.uniform(.9, 1.1))), .015)
        for e in (-1, 1):
            g.box(e * 2.56, e * 2.74, f * 1.66, f * 1.84, 0, 2.6, "verf", WIT, .02)
        h = Part()
        upright(h, [(-1.7, 2.45), (1.7, 2.45), (0, 3.85)], (), 0, .1, "plankdonker", DONKER)
        g.put(h, [(f * 2.55, 0, 0)], yaw=f * -PI / 2)
    for i in range(6):
        u = -.9 + 1.8 * (i + .5) / 6
        g.box(u - .14, u + .14, 1.7, 1.77, .05, 2.2, "verf", WIT, .015)
    lat(g, (-.85, 1.8, .2), (.85, 1.8, 2.0), .16, .06, "verf", ROOD, (0, 1, 0))
    g.box(-1.08, 1.08, 1.7, 1.84, 2.2, 2.36, "verf", WIT, .02)
    zadeldak(g, (0, 0, 2.5), 2.6, 1.7, 1.5, .5, .2, "mos", WHITE, randkleur=WIT, rand="verf", bocht=.02)
    c = rng.uniform(-3, 3, 260)
    t = rng.uniform(0, 1, 260)
    s = rng.choice([-1, 1], 260)
    up = unit(np.column_stack([rng.normal(0, .25, (260, 2)), np.ones(260)]))
    sd = unit(np.cross(up, rng.normal(size=(260, 3))))
    g.put(blaadje(), np.column_stack([c, s * 2.2 * (1 - t), 2.5 - .27 + 1.77 * t]), R=np.stack([up, sd, np.cross(up, sd)], 2), scale=rng.uniform(.2, .45, 260),
          tint={"leaf": np.array([rgb(k)[:3] for k in ("#5f8f35", "#7fae48", "#97b95a")])[rng.integers(0, 3, 260)]})
    p.put(g, [(0, -2.0, 0)])
    for x_, y_, r in ((-4.2, -3.0, .42), (-4.9, -2.3, .42), (-4.4, -2.3, .0), (4.3, -3.1, .42)):
        if r:
            p.lathe([(r * .82, 0), (r * .97, .28), (r, .5), (r * .97, .72), (r * .82, 1.), (r * .72, 1.), (r * .72, .95), (.001, .95)], "plankdonker", HOUT, 18, (x_, y_, 0))
            for z in (.2, .8):
                p.lathe([(r * .95, z - .04), (r * 1.0, z - .04), (r * 1.0, z + .04), (r * .95, z + .04)], "staal", "#4a4d50", 18, (x_, y_, 0))
    p.lathe([(.5, 0), (.62, .06), (.62, .14), (.5, .2)], "touw", WHITE, 20, (3.4, 1.8, 0)).lathe([(.42, .16), (.55, .22), (.55, .28), (.42, .34)], "touw", WHITE, 20, (3.4, 1.8, 0))
    for x_ in (-10.6, -3.6, 3.6, 10.6):                    # bollards
        for y_ in (-3.6, 3.6):
            p.lathe([(.16, -.2), (.16, .55), (.22, .6), (.22, .72), (.001, .8)], "plankdonker", HOUT2, 12, (x_, y_, 0))
    for x_ in (-8.4, 8.4):                                   # where the baskets come down: a round mat with a star
        p.lathe([(1.7, 0), (1.7, .04), (1.45, .05)], "goud", WHITE, 36, (x_, 0, 0))
        p.plate(circle(x_, 0, 1.45, 36), (), .045, 0, "verf", ROOD)
        p.plate(ster(1.15) + [x_, 0], (), .06, .02, "goud", WHITE)
    # the ladder out of the water
    for x_ in (-.35, .35):
        p.cyl((6.6 + x_, 4.12, -2.6), (6.6 + x_, 4.12, .9), .05, "staal", "#d5d9dc", 8)
    for z in np.arange(-2.4, .2, .36):
        p.cyl((6.25, 4.12, z), (6.95, 4.12, z), .035, "staal", "#d5d9dc", 8)
    # a lantern on a pole
    p.cyl((-10.6, 0, 0), (-10.6, 0, 3.0), .09, "plankdonker", HOUT2, 10)
    lat(p, (-10.6, 0, 2.9), (-9.9, 0, 2.9), .08, .08, "plankdonker", HOUT2)
    p.box(-10.08, -9.72, -.18, .18, 2.2, 2.7, "lamp", rgb("#ffd890", .9), .02).box(-10.14, -9.66, -.24, .24, 2.7, 2.78, "staal", "#3a3d40", .01)
    return p


def geit():
    """The goat that lives on the grass roof, eating. Looks along +x, feet at 0."""
    k = Klei(.05)
    W, D = "#efe8dc", "#5a4636"
    k.buis([(-.38, 0, .66), (0, 0, .64), (.34, 0, .70)], [.22, .235, .215], W)
    k.buis([(.34, 0, .78), (.52, 0, .74), (.62, 0, .56)], [.15, .12, .10], W)
    k.buis([(.60, 0, .58), (.70, 0, .44), (.79, 0, .31)], [.105, .085, .055], W, .04)
    k.bol((.74, 0, .38), (.10, .062, .06), D, .03, draai(0, -52))
    for s in (-1, 1):
        k.buis([(.60, s * .05, .66), (.50, s * .09, .82), (.36, s * .12, .88), (.26, s * .13, .84)], [.034, .028, .02, .006], "#6e6254", .01)
        k.buis([(.60, s * .08, .60), (.55, s * .20, .57), (.53, s * .27, .51)], [.03, .035, .012], D, .02)
        k.bol((.685, s * .072, .515), .019, "#14100c", .004)
        for x in (-.36, .30):
            k.buis([(x, s * .13, .56), (x + .01, s * .135, .30), (x, s * .135, .05)], [.085, .045, .036], W, .05)
            k.bol((x + .012, s * .135, .03), (.05, .042, .035), D, .015)
    k.buis([(.76, 0, .30), (.72, 0, .18), (.70, 0, .13)], [.028, .02, .004], "#d8cfbd", .02)
    k.buis([(-.56, 0, .78), (-.66, 0, .88), (-.71, 0, .86)], [.05, .035, .01], W, .03)
    k.bol((-.2, .16, .74), (.2, .12, .13), "#8a6a4c", .05, only=True).bol((.1, -.2, .6), (.17, .1, .14), "#8a6a4c", .05, only=True)
    p = Part()
    k.af(p, .014, ruw=.006, grof=.09, kleur=.06)
    return p


LOOSE = ("Balkon", "Anker", "Vlot", "Toren")
DELEN = dict(Toren=toren, Pijler=pijler, Windschip=windschip, Draak=draak, FjordDek=dek, Kabel=kabel, Klem=klem, Lampje=lampje, Hanger=hanger, Anker=anker, Balkon=balkon,
             Kijker=kijker, Paaltje=paaltje, Steiger=steiger, Koord=koord, Kabeltje=kabeltje, Mand=mand, Kraan=kraan, Vlot=vlot, Geit=geit)
