"""De Racebrug: a start with five red lights, a dial over the road that shows how fast he goes, flags in black and white, and bears who cheer.
Gates in the axes of a gate (x to the right across the road, y towards whoever comes, z up) and turned at the end; the rest x along the road."""
from basis import *

RAND = 6.65
ZWART, WIT, ROOD, BLAUW, GEEL_, STAAL = "#1b1d21", "#f6f6f3", "#d8322b", "#2c6fd1", "#ffc72e", "#c9ced2"


def dwars(q):
    return Part().put(q, yaw=PI / 2)


def blokjes(p, x0, x1, z0, z1, y, d, cel, mat="verf"):
    """A chequered board."""
    n, m = max(2, int(round((x1 - x0) / cel))), max(2, int(round((z1 - z0) / cel)))
    for k, c in ((0, ZWART), (1, WIT)):
        p.boxes([[x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n, y - d / 2, y + d / 2, z0 + (z1 - z0) * j / m, z0 + (z1 - z0) * (j + 1) / m]
                 for i in range(n) for j in range(m) if (i + j) % 2 == k], mat, c, 0)
    return p


def dek():
    """Three metres of deck from its middle: kerbs in red and white, a rail of steel, boards in black and white outside."""
    p = Part()
    X = 1.5
    p.box(-X, X, -RAND + .1, RAND - .1, -.85, -.02, "verf", "#e4e6e8", 0)
    for s in (-1, 1):
        lo, hi = sorted((s * (RAND - .72), s * RAND))
        for i in range(2):
            p.box(-X + i * X, -X + (i + 1) * X, lo, hi, -.10, .10, "verf", (ROOD, WIT)[i], .02)
        y = s * (RAND - .20)
        for x in (-.75, .75):
            p.box(x - .07, x + .07, y - .09, y + .09, .05, 1.10, "staal", "#7b8187", .01)
        for z in (.42, .78):
            q = np.array([(-.02, -.15), (.05, -.10), (.05, -.04), (-.01, 0), (.05, .04), (.05, .10), (-.02, .15)])
            p.sheet([[(-X, y - s * (.10 + a), z + b) for a, b in q], [(X, y - s * (.10 + a), z + b) for a, b in q]], "staal", STAAL, None, False, two=True)
        p.box(-X, X, y - .05, y + .05, 1.05, 1.17, "verf", ROOD if s > 0 else BLAUW, .02)
        blokjes(p, -X, X, -.80, -.05, s * (RAND + .04), .08, .38)
        p.box(-X, X, s * (RAND + .05) - .06, s * (RAND + .05) + .06, -.05, .03, "verf", WIT, .01)
    return p


def frame(q, B, H, D=.42, h=1.5):
    """A gate of lattice steel: two legs at x = +-B, a beam of height h on top at H."""
    for s in (-1, 1):
        for x in (-D, D):
            for y in (-D, D):
                q.cyl((s * B + x, y, -2.), (s * B + x, y, H + h), .075, "verf", WIT, 8)
        n = 9
        for i in range(n):
            z0, z1 = (H + h) * i / n, (H + h) * (i + 1) / n
            for y in (-D, D):
                q.cyl((s * B - D, y, z0), (s * B + D, y, z1), .035, "verf", STAAL, 6)
                q.cyl((s * B + D, y, z0), (s * B - D, y, z1), .035, "verf", STAAL, 6)
        q.box(s * B - .8, s * B + .8, -.8, .8, -2.2, .25, "steenrond", "#c9c9c4", .05)
        q.lathe([(1.02, 0), (1.12, .10), (1.12, .30), (1.02, .40)], "verf", ROOD, 24, (s * B, 0, .25)).lathe([(1.02, 0), (1.12, .10), (1.12, .30), (1.02, .40)], "verf", WIT, 24, (s * B, 0, .67)).lathe([(1.02, 0), (1.12, .10), (1.12, .30), (1.02, .40)], "verf", ROOD, 24, (s * B, 0, 1.09))
    for y in (-D, D):
        for z in (H, H + h):
            q.cyl((-B - D, y, z), (B + D, y, z), .075, "verf", WIT, 8)
    return q


def vlaggen(q, xs, z):
    """Little flags in a row on top."""
    for i, x in enumerate(xs):
        q.cyl((x, 0, z), (x, 0, z + 1.5), .03, "verf", WIT, 6)
        u, v = np.meshgrid(np.linspace(0, 1, 9), np.linspace(0, 1, 5), indexing="ij")
        P = np.stack([x + u * 1.15, 0 * u, z + 1.48 - v * .72], 2)
        c = np.ones((8, 4, 4))
        a, b = np.meshgrid(np.arange(8) // 2, np.arange(4) // 1, indexing="ij")
        w = ((a + b) % 2)[..., None]
        c[..., :3] = np.array(rgb(ZWART)[:3]) * (1 - w) + np.array(rgb(WIT)[:3]) * w if i % 2 == 0 else np.array(rgb((ROOD, BLAUW, GEEL_)[i // 2 % 3])[:3])
        q.sheet(P, "vlagdoek", c.astype(F), np.stack([u, v], 2), True)
    return q


def startpoort():
    """The gate with the lights: five pairs of housings under a chequered beam."""
    q = Part()
    B, H = RAND + 1.15, 7.0
    frame(q, B, H)
    for f in (-1, 1):
        blokjes(q, -B - .4, B + .4, H - .02, H + 1.52, f * .50, .07, .52)
        q.box(-3.4, 3.4, f * .50, f * .72, H - 1.35, H + .15, "verf", ZWART, .05)
        for i in range(5):
            x = (i - 2) * 1.28
            for z in (H - .98, H - .25):
                r = Part()
                a = np.arange(23) / 22 * PI
                r.sheet(np.stack([np.stack([np.cos(a) * .34, np.sin(a) * .34, np.zeros(23)], 1), np.stack([np.cos(a) * .36, np.sin(a) * .36, np.full(23, .34)], 1)], 1), "gloss", "#33363b", None, True, two=True)
                q.put(r, [(x, f * .72, z)], R=STAND if f > 0 else rotz(PI) @ STAND)
    vlaggen(q, np.linspace(-B, B, 9), H + 1.5)
    return dwars(q)


def lamp(col):
    """One light, in the axes of the road: both faces of the gate at once."""
    p = Part()
    for f in (-1, 1):
        for z in (-.365, .365):
            r = Part()
            r.lathe([(.30, .0), (.27, .07), (.15, .12), (.001, .13)], "gloei", col, 22)
            p.put(r, [(0, f * .73, z)], R=STAND if f > 0 else rotz(PI) @ STAND)
    return dwars(p)


def meterpoort():
    """The gate with the dial: from the snail over green, yellow and orange to the rocket. The needle is a part of its own (its axle at z = 8.35)."""
    q = Part()
    B, H, Z, R = RAND + 1.15, 6.6, 8.35, 2.7
    frame(q, B, H)
    for f in (-1, 1):
        g = Part()
        g.lathe([(R + .26, -.30), (R + .30, .06), (R + .10, .14), (R, .06), (.001, .05)], "verf", WIT, 64)
        n = 60
        a = np.radians(np.linspace(215, -35, n + 1))
        kl = [np.array(rgb(c)) for c in ("#46b04a", "#a8cf3a", "#ffd02e", "#ff8a1f", "#e2322b")]
        ring = np.stack([np.stack([np.cos(a) * r, np.sin(a) * r, np.full(n + 1, .075)], 1) for r in (R * .97, R * .70)], 1)
        C = np.array([kl[min(4, i * 5 // n)] for i in range(n)], F)[:, None]
        g.sheet(ring, "verf", C, None, False, flip=False, two=True)
        for i in range(11):
            t = math.radians(215 - 25 * i)
            c, s = math.cos(t), math.sin(t)
            lat(g, (c * R * .66, s * R * .66, .09), (c * R * .97, s * R * .97, .09), .07 if i % 5 else .13, .03, "verf", ZWART, (0, 0, 1), 0)
        k = Klei(.05)                                      # a snail at the slow end
        k.bol((-1.52, -1.92, .16), (.36, .13, .10), "#e7b36a")
        k.buis([(-1.28, -1.92, .16), (-1.12, -1.72, .16)], [.09, .07], "#e7b36a")
        k.bol((-1.58, -1.70, .18), (.27, .27, .13), "#a4502c")
        k.af(g, .03)
        r = Part()                                         # a rocket at the fast end
        r.lathe([(.001, .62), (.11, .42), (.16, .16), (.16, -.12), (.11, -.30), (.001, -.30)][::-1], "gloss", ROOD, 18)
        r.lathe([(.10, -.30), (.13, -.40), (.05, -.62), (.001, -.70)][::-1], "straal", rgb("#ffb030", .9), 12)
        for w in (0, 2.09, 4.19):
            r.put(Part().box(.12, .32, -.02, .02, -.34, -.06, "gloss", BLAUW, .01), yaw=w)
        g.put(r, [(1.52, -1.82, .18)], R=np.array([[math.cos(-.6), 0, -math.sin(-.6)], [math.sin(-.6), 0, math.cos(-.6)], [0, -1, 0]], float))
        q.put(g, [(0, f * .50, Z)], R=STAND if f > 0 else rotz(PI) @ STAND)
    vlaggen(q, [-B, -B + 1.6, -B + 3.2, B - 3.2, B - 1.6, B], H + 1.5)
    return dwars(q)


def naald():
    """The needle on the face towards whoever comes, pointing straight up; it turns round the road's own direction. The other face gets one turned round."""
    p = Part()
    for f in (1,):
        upright(p, np.array([(-.10, -.55), (.10, -.55), (.045, 2.05), (0, 2.25), (-.045, 2.05)]), (), f * .72 if f > 0 else -.66, .06, "gloss", ROOD)
        r = Part()
        r.lathe([(.27, 0), (.27, .09), (.20, .14), (.001, .15)], "gloss", ZWART, 24)
        p.put(r, [(0, f * .66, 0)], R=STAND if f > 0 else rotz(PI) @ STAND)
    return dwars(p)


def mast():
    """A flag of six metres high at the side of the bridge."""
    p = Part()
    p.cyl((0, 0, -.8), (0, 0, 5.6), .055, "verf", WIT, 10, .035)
    p.ball((0, 0, 5.65), .10, "goud", WHITE, 12, 8)
    u, v = np.meshgrid(np.linspace(0, 1, 15), np.linspace(0, 1, 9), indexing="ij")
    P = np.stack([u * 2.1, 0 * u, 5.45 - v * 1.4], 2)
    a, b = np.meshgrid(np.arange(14) // 2, np.arange(8) // 2, indexing="ij")
    w = ((a + b) % 2)[..., None]
    C = np.ones((14, 8, 4))
    C[..., :3] = np.array(rgb(ZWART)[:3]) * (1 - w) + np.array(rgb(WIT)[:3]) * w
    p.sheet(P, "vlagdoek", C.astype(F), np.stack([u, v], 2), True)
    return p


def tribune():
    """A stand of ten metres with four benches and a striped roof. x along the road, the seats look towards -y. Its floor at z = 0."""
    p = Part()
    for i in range(4):
        z, y = .45 + i * .50, i * .95
        p.box(-5., 5., y, y + .95, z - .45 if i == 0 else z - .5, z, "plankdonker", "#9a6a42", .02)
        p.box(-5., 5., y + .48, y + .90, z + .34, z + .42, "plank", (ROOD, WIT, BLAUW, WIT)[i], .02)
        for x in np.linspace(-4.6, 4.6, 6):
            p.box(x - .05, x + .05, y + .55, y + .83, z, z + .34, "verf", WIT, .01)
    for s in (-1, 1):
        for y, h in ((.1, 4.3), (3.9, 4.9)):
            p.cyl((s * 5.05, y, -1.5), (s * 5.05, y, h), .09, "verf", WIT, 10)
        p.pipe([(s * 5.05, .1, 1.4), (s * 5.05, 3.9, 3.1)], .04, "verf", WIT, 8)
    n = 20
    for i in range(n):
        x0, x1 = -5.4 + 10.8 * i / n, -5.4 + 10.8 * (i + 1) / n
        t = np.linspace(0, 1, 9)
        P = np.stack([np.stack([np.full(9, x), -.6 + 5.1 * t, 4.35 + .75 * t + .35 * np.sin(t * PI)], 1) for x in (x0, x1)])
        p.sheet(P, "verf", (ROOD, WIT)[i % 2], None, True, two=True)
        q = np.array([(x0, 4.35), (x1, 4.35), (x1, 4.12), ((x0 + x1) / 2, 3.92), (x0, 4.12)])
        upright(p, q[::-1], (), -.58, .03, "verf", (ROOD, WIT)[i % 2])
    return p


def beer(trui, vacht, vlag):
    """A bear who came to watch, in a jumper, with one arm up and a flag in it. Looks along +x; feet at z = 0, 1.25 m high."""
    p = Part()
    k = Klei(.07)
    k.bol((0, 0, .50), (.27, .30, .34), trui)
    k.bol((.02, 0, .98), (.25, .26, .23), vacht)
    k.bol((.22, 0, .92), (.11, .13, .09), "#f0dcbc", .04)
    for s in (-1, 1):
        k.bol((-.02, s * .20, 1.18), (.07, .09, .09), vacht)
        k.bol((.09, s * .15, .12), (.19, .12, .13), vacht)
    k.buis([(0, .26, .66), (.12, .40, .42)], [.10, .09], vacht)
    k.buis([(0, -.26, .68), (.05, -.46, .98)], [.10, .09], vacht)
    k.af(p, .032, ruw=.004, grof=.15)
    for s in (-1, 1):
        p.ball((.245, s * .095, 1.035), .028, "gloss", ZWART, 10, 6)
    p.ball((.325, 0, .955), (.03, .045, .03), "gloss", ZWART, 10, 6)
    a = np.linspace(-1, 1, 7)
    p.pipe(np.stack([np.full(7, .30) - .03 * a ** 2, a * .06, .885 + .025 * a ** 2], 1), .010, "gloss", ZWART, 6)
    p.cyl((.05, -.47, .85), (.05, -.50, 1.62), .014, "verf", WIT, 6)
    u, v = np.meshgrid(np.linspace(0, 1, 7), np.linspace(0, 1, 4), indexing="ij")
    p.sheet(np.stack([.05 - .0 * u, -.50 - u * .44, 1.60 - v * .30], 2), "vlagdoek", vlag, np.stack([u, v], 2), True)
    return p


DELEN = dict(DekRace=dek, StartPoort=startpoort, StartRood=lambda: lamp("#ff2a1c"), StartGroen=lambda: lamp("#2cff58"), MeterPoort=meterpoort, MeterNaald=naald,
             RaceMast=mast, Tribune=tribune, BeerRood=lambda: beer(ROOD, "#9a6236", ROOD), BeerBlauw=lambda: beer(BLAUW, "#7a4a2a", BLAUW), BeerGeel=lambda: beer(GEEL_, "#c98f52", GEEL_))
LOOSE = ("DekRace", "StartPoort", "MeterPoort", "RaceMast", "Tribune", "BeerRood", "BeerBlauw", "BeerGeel")
