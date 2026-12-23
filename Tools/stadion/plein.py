"""What makes the square of the stadium alive: paintings on the blind walls, a cage for street football, bicycles, and the stars in the pavement."""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "plek")]
import basis
from basis import *

GOUD, ROOD, GRIJS, HUID, ORANJE, BLAUW = "#f2c21a", "#d8242b", "#2a2d31", "#e8b48c", "#f06a12", "#2f7fd8"


def streep(p, a, b, r, y, col, r2=None, mat="paint"):
    """A limb of a painted figure: a flat capsule from a to b (x, z), radius r at a and r2 at b."""
    a, b = np.array(a, float), np.array(b, float)
    r2 = r if r2 is None else r2
    d = math.atan2(b[1] - a[1], b[0] - a[0])
    k = np.linspace(PI / 2, PI * 1.5, 9)
    o = np.vstack([a + r * np.column_stack([np.cos(k + d), np.sin(k + d)]), b + r2 * np.column_stack([np.cos(k + PI + d), np.sin(k + PI + d)])])
    upright(p, o, (), y, .004, mat, col)


def schijf(p, c, r, y, col, n=28, mat="paint"):
    a = np.arange(n) * 2 * PI / n
    upright(p, np.column_stack([c[0] + r * np.cos(a), c[1] + r * np.sin(a)]), (), y, .004, mat, col)


def bal(p, c, r, y):
    """A painted football: white, a black five in the middle and five at the edge."""
    schijf(p, c, r * 1.08, y, BLACK)
    schijf(p, c, r, y + .004, SNOWY)
    v = lambda m, s, t: np.column_stack([m[0] + s * np.cos(t + np.arange(5) * 2 * PI / 5), m[1] + s * np.sin(t + np.arange(5) * 2 * PI / 5)])
    upright(p, v(c, r * .36, PI / 2), (), y + .008, .004, "paint", BLACK)
    for i in range(5):
        t = PI / 2 + i * 2 * PI / 5
        streep(p, (c[0] + r * .34 * math.cos(t), c[1] + r * .34 * math.sin(t)), (c[0] + r * .72 * math.cos(t), c[1] + r * .72 * math.sin(t)), r * .035, y + .008, BLACK)
        m = (c[0] + r * .80 * math.cos(t), c[1] + r * .80 * math.sin(t))
        q = np.array([m[0], m[1]]) + r * np.array([(.17 * math.cos(t + g), .17 * math.sin(t + g)) for g in (0., 1.0, 2.3, -2.3, -1.0)])
        upright(p, q, (), y + .008, .004, "paint", BLACK)


def kind(p, at, s, y, joints, shirt, broek, huid=HUID, haar="#3a2416", sok=SNOWY, streepjes=None, blij=True):
    """A painted child from its joints (metres, a child of about 1.3): head, neck, hips, elbows, hands, knees, feet."""
    J = {k: (at[0] + v[0] * s, at[1] + v[1] * s) for k, v in joints.items()}
    laag = [0]                                      # every piece lies a hair above the one before it, or they flicker through each other

    def op():
        laag[0] += 1
        return y + laag[0] * .0035
    L = lambda a, b, r, c, d, r2=None: streep(p, J[a], J[b], r * s, op(), c, None if r2 is None else r2 * s)
    L("heup", "knieL", .078, broek, 1, .066)
    L("knieL", "voetL", .058, sok, 1, .046)
    L("neus1", "voetL", .055, ROOD, 2, .055)
    L("nek", "elleL", .058, shirt, 1, .05)
    L("elleL", "handL", .042, huid, 1, .036)
    L("nek", "heup", .150, shirt, 3, .120)
    if streepjes:
        a, b = np.array(J["nek"]), np.array(J["heup"])
        n = np.array([-(b - a)[1], (b - a)[0]]) / np.linalg.norm(b - a)
        a_ = op()
        for k in (-.075, 0., .075):
            streep(p, a + n * k * s, b + n * k * s * .85, .019 * s, a_, streepjes)
    L("heup", "knieR", .080, broek, 5, .068)
    L("knieR", "voetR", .060, sok, 5, .048)
    L("neus2", "voetR", .057, ROOD, 6, .057)
    L("nek", "elleR", .060, shirt, 5, .052)
    L("elleR", "handR", .044, huid, 6, .040)
    h = J["hoofd"]
    a_ = op()
    schijf(p, (h[0] - .165 * s, h[1] - .01 * s), .035 * s, a_, huid)
    schijf(p, (h[0] + .165 * s, h[1] - .01 * s), .035 * s, a_, huid)
    schijf(p, h, .168 * s, op(), huid)
    a = np.linspace(-.05, PI + .05, 13)
    kap = [(h[0] + .180 * s * math.cos(t), h[1] + .02 * s + .180 * s * math.sin(t)) for t in a] + [(h[0] + x * s, h[1] + z * s) for x, z in ((-.14, .055), (-.09, .10), (-.03, .06), (.03, .10), (.09, .055), (.14, .09))]
    upright(p, np.array(kap), (), op(), .004, "paint", haar)
    a_ = op()
    for x in (-.058, .058):
        schijf(p, (h[0] + x * s, h[1] - .015 * s), .021 * s, a_, BLACK, 14)
    if blij:
        a = np.linspace(PI, 2 * PI, 11)
        upright(p, np.array([(h[0] + .068 * s * math.cos(t), h[1] - .062 * s + .058 * s * math.sin(t)) for t in a]), (), a_, .004, "paint", "#ffffff")


SCHOT = dict(hoofd=(.02, 1.16), nek=(.0, .93), heup=(-.06, .56), elleL=(.24, .92), handL=(.40, 1.10), elleR=(-.27, .86), handR=(-.44, .70),
             knieL=(-.14, .30), voetL=(-.26, .04), neus1=(-.12, .02), knieR=(.24, .52), voetR=(.50, .66), neus2=(.60, .76))
JUICH = dict(hoofd=(0, 1.22), nek=(0, .98), heup=(0, .60), elleL=(-.24, 1.10), handL=(-.30, 1.40), elleR=(.24, 1.10), handR=(.30, 1.40),
             knieL=(-.17, .36), voetL=(-.13, .10), neus1=(-.25, .06), knieR=(.17, .36), voetR=(.30, .16), neus2=(.41, .20))
DUIK = dict(hoofd=(.44, .92), nek=(.22, .84), heup=(-.16, .66), elleL=(.46, 1.08), handL=(.72, 1.16), elleR=(.50, .84), handR=(.78, .98),
            knieL=(-.42, .52), voetL=(-.70, .62), neus1=(-.80, .56), knieR=(-.44, .76), voetR=(-.76, .86), neus2=(-.87, .82))
KOP = dict(hoofd=(.04, 1.26), nek=(-.02, 1.03), heup=(-.04, .64), elleL=(.24, 1.0), handL=(.40, .84), elleR=(-.28, 1.06), handR=(-.42, 1.28),
           knieL=(.12, .36), voetL=(.02, .08), neus1=(.15, .03), knieR=(-.18, .38), voetR=(-.44, .30), neus2=(-.52, .19))


def stralen(p, c, x0, x1, z0, z1, y, n, a, b, turn=0.):
    """Rays from c to the edges of the wall, every other one in colour a."""
    p.box(x0, x1, min(0, y), y, z0, z1, "paint", b, 0)
    far = 40.
    for i in range(n):
        t0, t1 = turn + 2 * PI * i / n, turn + 2 * PI * (i + .5) / n
        o = [np.array(c), np.array(c) + far * np.array([math.cos(t0), math.sin(t0)]), np.array(c) + far * np.array([math.cos(t1), math.sin(t1)])]
        for ax, lim, sign in ((0, x0, 1), (0, x1, -1), (1, z0, 1), (1, z1, -1)):       # cut off at the four edges
            uit = []
            for j in range(len(o)):
                u, v = o[j], o[(j + 1) % len(o)]
                du, dv = sign * (u[ax] - lim), sign * (v[ax] - lim)
                if du >= 0:
                    uit.append(u)
                if du * dv < 0:
                    uit.append(u + (v - u) * du / (du - dv))
            o = uit
            if len(o) < 3:
                break
        if len(o) >= 3:
            upright(p, np.array(o), (), y + .004, .004, "paint", a)


def lijst(p, x0, x1, z0, z1, col=SNOWY, d=.10):
    for a, b, c, e in ((x0 - .05, x1 + .05, z0 - .05, z0 + .05), (x0 - .05, x1 + .05, z1 - .05, z1 + .05), (x0 - .05, x0 + .05, z0, z1), (x1 - .05, x1 + .05, z0, z1)):
        p.box(a, b, 0, d, c, e, "gloss", col, .012)


def sterren(p, y, plek):
    for x, z, r, t, c in plek:
        upright(p, ster(r, turn=PI / 2 + t) + [x, z], (), y, .004, "paint", c)


def beker(p, at, s, y):
    """A painted cup, its foot at `at`, s metres high."""
    f = lambda q: np.array(q) * s + at
    for k in (-1, 1):
        a = np.linspace(-1.35, 1.35, 12)
        ring = np.array([(k * (.30 + .17 * math.cos(t)), .70 + .17 * math.sin(t)) for t in a])
        binnen = np.array([(k * (.30 + .11 * math.cos(t)), .70 + .11 * math.sin(t)) for t in a])
        upright(p, f(np.vstack([ring, binnen[::-1]])), (), y, .004, "paint", "#d79a12")
    upright(p, f([(-.36, 1.0), (.36, 1.0), (.33, .70), (.20, .44), (.07, .34), (.06, .18), (-.06, .18), (-.07, .34), (-.20, .44), (-.33, .70)]), (), y + .006, .004, "paint", GOUD)
    upright(p, f([(-.20, .18), (.20, .18), (.24, 0), (-.24, 0)]), (), y + .010, .004, "paint", BLACK)
    upright(p, f([(-.29, .95), (-.16, .95), (-.13, .62), (-.20, .56), (-.26, .72)]), (), y + .012, .003, "paint", "#ffe98a")
    upright(p, ster(.15 * s) + f([(.06, .72)])[0], (), y + .014, .003, "paint", SNOWY)


def muur(n):
    """A painting on the back of a ticket booth: 4.9 by 2.5 m, its back at y=0, seen from +y."""
    p = Part()
    X, Z = 2.45, 2.5
    if n == 0:                                  # the shot
        c = (1.45, 1.55)
        stralen(p, c, -X, X, 0, Z, .02, 15, "#ee7d14", "#f79327")
        p.box(-X, X, .02, .034, 0, .26, "paint", "#2f9a3c", 0)
        kind(p, (-.35, .22), 1.62, .045, SCHOT, BLACK, SNOWY, streepjes=SNOWY)
        for k in range(3):
            streep(p, (.98 - k * .03, 1.33 + k * .17), (.70 - k * .02, 1.18 + k * .15), .03, .045, GOUD, .004)
        bal(p, c, .36, .05)
        sterren(p, .05, ((-1.95, 1.95, .26, .2, SNOWY), (-1.55, .85, .16, -.2, SNOWY), (2.12, .62, .18, .3, SNOWY), (.42, 2.22, .13, 0, SNOWY)))
    elif n == 1:                                # the keeper who has it
        p.box(-X, X, 0, .02, 0, Z, "paint", GOUD, 0)
        for i in range(8):                      # the net behind her
            x = -X + (i + .5) * 2 * X / 8
            p.box(x - .012, x + .012, .02, .026, 0, Z, "paint", SNOWY, 0)
        for i in range(4):
            p.box(-X, X, .02, .026, .30 + i * .62 - .012, .30 + i * .62 + .012, "paint", SNOWY, 0)
        p.box(-X, X, .02, .034, 0, .26, "paint", "#2f9a3c", 0)
        kind(p, (-.35, .34), 1.60, .045, DUIK, "#18a0a8", BLACK, huid="#a86f47", haar="#17110d", sok="#18a0a8")
        bal(p, (1.27, 2.02), .33, .10)
        sterren(p, .05, ((-1.95, .72, .20, .2, SNOWY), (-2.0, 1.95, .15, -.2, SNOWY)))
    elif n == 3:                                # the cup, high up
        stralen(p, (0., 2.02), -X, X, 0, Z, .02, 19, "#c9181e", "#e2343a", .08)
        p.box(-X, X, .02, .034, 0, .26, "paint", "#2f9a3c", 0)
        kind(p, (-1.32, .24), 1.18, .045, JUICH, BLACK, SNOWY, huid="#8d5a3a", haar="#120c09", streepjes=SNOWY)
        kind(p, (1.32, .24), 1.18, .045, JUICH, BLACK, SNOWY, huid="#f0c3a0", haar="#c8641e", streepjes=SNOWY)
        kind(p, (0., .22), 1.18, .10, JUICH, BLACK, SNOWY, streepjes=SNOWY)
        beker(p, (0., 1.80), .62, .165)
        rng = np.random.default_rng(5)
        for i in range(40):
            x, z = rng.uniform(-X + .1, X - .1), rng.uniform(.9, Z - .08)
            t = rng.uniform(0, PI)
            q = np.array([(-.045, -.02), (.045, -.02), (.045, .02), (-.045, .02)]) @ np.array([[math.cos(t), math.sin(t)], [-math.sin(t), math.cos(t)]])
            upright(p, q + [x, z], (), .040, .003, "paint", (GOUD, SNOWY)[i % 2])
    elif n == 4:                                # a header under the stars
        p.box(-X, X, 0, .02, 0, Z, "paint", "#16264f", 0)
        for i in range(3):                      # the light of the masts
            upright(p, np.array([(-2.3 + i * .16, Z), (-2.1 + i * .16, Z), (-.4 + i * .9, .2), (-1.4 + i * .9, .2)]), (), .024 + i * .002, .002, "paint", ("#22386c", "#27407a", "#2c4886")[i])
        p.box(-X, X, .03, .044, 0, .26, "paint", "#2f9a3c", 0)
        kind(p, (-.30, .42), 1.52, .05, KOP, SNOWY, BLACK, huid="#c08a5e", haar="#2a1a10", sok=BLACK, streepjes=BLACK)
        bal(p, (.62, 2.02), .30, .12)
        schijf(p, (1.85, 1.85), .34, .034, "#f7edc4")
        schijf(p, (1.72, 1.93), .29, .038, "#16264f")
        sterren(p, .04, ((-1.6, 2.1, .12, .2, GOUD), (-2.05, 1.3, .09, 0, GOUD), (1.25, 1.2, .10, .3, GOUD), (2.1, .95, .13, .1, GOUD), (-1.25, .85, .08, .1, GOUD), (1.35, 2.25, .07, 0, GOUD)))
    else:                                       # friends who jump
        stralen(p, (0., .9), -X, X, 0, Z, .02, 17, "#1f6fd0", "#2f8be8", .1)
        p.box(-X, X, .02, .034, 0, .26, "paint", "#2f9a3c", 0)
        kind(p, (-1.55, .26), 1.32, .045, JUICH, ORANJE, "#16306e", huid="#8d5a3a", haar="#120c09", sok=ORANJE)
        kind(p, (1.55, .24), 1.28, .045, JUICH, "#e23b8a", BLACK, huid="#f0c3a0", haar="#d8a03a", sok=SNOWY)
        kind(p, (0., .32), 1.38, .10, JUICH, BLACK, SNOWY, streepjes=SNOWY)
        rng = np.random.default_rng(3)
        for i in range(46):
            x, z = rng.uniform(-X + .1, X - .1), rng.uniform(1.0, Z - .08)
            t = rng.uniform(0, PI)
            q = np.array([(-.045, -.02), (.045, -.02), (.045, .02), (-.045, .02)]) @ np.array([[math.cos(t), math.sin(t)], [-math.sin(t), math.cos(t)]])
            upright(p, q + [x, z], (), .040, .003, "paint", [GOUD, SNOWY, ROOD, "#35a84a"][i % 4])
    lijst(p, -X, X, 0, Z)
    return p


def muurgroot(n):
    """The painting on the blind side of the front: 13 by 10 m, its back at y=0, seen from +y."""
    p = Part()
    X, Z = 6.5, 10.
    c = (2.9, 7.0) if n == 0 else (-2.6, 7.35)
    stralen(p, c, -X, X, 0, Z, .03, 21, "#e9e7e0", BLACK, .06)
    p.box(-X, X, .03, .05, 0, .8, "paint", "#2f9a3c", 0)
    for x0, x1 in ((-X, X),):
        p.box(x0, x1, .05, .06, .74, .86, "paint", SNOWY, 0)
    if n == 0:
        schijf(p, c, 2.35, .06, GOUD, 48)
        kind(p, (-1.5, .75), 5.4, .075, SCHOT, BLACK, SNOWY, streepjes=SNOWY)
        for k in range(3):
            streep(p, (1.85 - k * .12, 5.55 + k * .50), (.95 - k * .05, 4.95 + k * .46), .11, .075, ROOD, .02)
        bal(p, c, 1.45, .10)
    else:
        schijf(p, c, 2.35, .06, GOUD, 48)
        kind(p, (1.0, .9), 5.2, .075, KOP, SNOWY, BLACK, huid="#c08a5e", haar="#2a1a10", sok=BLACK, streepjes=BLACK)
        bal(p, c, 1.45, .10)
    sterren(p, .075, ((-5.2, 8.6, .75, .15, GOUD), (-4.6, 4.9, .42, -.2, GOUD), (5.5, 3.2, .60, .25, GOUD), (4.9, 1.9, .30, 0, GOUD), (.2, 9.1, .40, .1, GOUD)) if n == 0 else
            ((5.3, 8.7, .75, -.15, GOUD), (4.9, 4.6, .42, .2, GOUD), (-5.5, 3.4, .60, .25, GOUD), (-4.8, 2.0, .30, 0, GOUD), (.6, 9.2, .36, .1, GOUD)))
    lijst(p, -X, X, 0, Z, SNOWY, .16)
    for x in np.linspace(-X + .4, X - .4, 9):   # lamps on arms above it
        p.pipe(curve([(x, .05, Z + .18), (x, .35, Z + .34), (x, .62, Z + .24)], 4), .022, "gloss", BLACK, 6)
        p.ball((x, .66, Z + .17), .09, "lamp", "#ffe9bf", 10, 6)
    return p


# ------------------------------------------------- the cage: street football for four, 9 by 6 m, long along x, the way in at (0, 3)
KX, KY, KIN = 4.5, 3.0, .85


def kooi():
    p = Part()
    p.plate(np.array([(-KX, -KY), (KX, -KY), (KX, KY), (-KX, KY)]), (), .035, .035, "rubber", "#2c7d3a")
    for a, b, c, d in ((-KX + .15, KX - .15, -KY + .15, -KY + .21), (-KX + .15, KX - .15, KY - .21, KY - .15), (-KX + .15, -KX + .21, -KY + .15, KY - .15), (KX - .21, KX - .15, -KY + .15, KY - .15), (-.03, .03, -KY + .2, KY - .2)):
        p.box(a, b, c, d, .030, .040, "paint", SNOWY, 0)
    a = np.arange(40) * 2 * PI / 40
    ring = lambda r: np.column_stack([r * np.cos(a), r * np.sin(a)])
    p.plate(ring(1.05), (ring(.98)[::-1],), .041, .005, "paint", SNOWY)
    p.plate(ster(.62), (), .043, .006, "paint", GOUD)

    def hek(x0, y0, x1, y1, goal=False):
        """One side: boards in black and white below, round bars above."""
        A, B = np.array([x0, y0]), np.array([x1, y1])
        w = np.linalg.norm(B - A)
        q = Part()
        n = max(1, int(round(w / .75)))
        for i in range(n):
            u0, u1 = -w / 2 + w * i / n, -w / 2 + w * (i + 1) / n
            if goal and u0 < .74 and u1 > -.74:
                continue
            q.box(u0 + .006, u1 - .006, -.03, .03, .06, .98, "gloss", BLACK if i % 2 else SNOWY, .008)
        if goal:
            for s in (-1, 1):
                if w / 2 > .76:
                    q.box(min(s * .75, s * (w / 2 / n + .4)), max(s * .75, s * (w / 2 / n + .4)), -.03, .03, .06, .98, "gloss", SNOWY, .008)
        for z in (1.02, 1.62, 2.22):
            q.cyl((-w / 2, 0, z), (w / 2, 0, z), .024, "gloss", SNOWY, 8)
        m = max(2, int(w / .16))
        for i in range(1, m):
            q.cyl((-w / 2 + w * i / m, 0, 1.02), (-w / 2 + w * i / m, 0, 2.22), .008, "steel", "#c8cdd0", 5, None, False)
        d = (B - A) / w
        p.put(q, [((A + B)[0] / 2, (A + B)[1] / 2, 0)], R=np.array([[d[0], -d[1], 0], [d[1], d[0], 0], [0, 0, 1.0]]))

    hek(-KX, -KY, KX, -KY)
    hek(-KX, KY, -KIN, KY)
    hek(KIN, KY, KX, KY)
    for s in (-1, 1):
        hek(s * KX, -KY, s * KX, KY, True)
        # the little goal: a frame in the gap, a box of net behind it
        for y in (-.75, .75):
            p.cyl((s * (KX - .03), y, .03), (s * (KX - .03), y, 1.05), .045, "gloss", ROOD if s < 0 else BLAUW, 12)
        p.cyl((s * (KX - .03), -.75, 1.05), (s * (KX - .03), .75, 1.05), .045, "gloss", ROOD if s < 0 else BLAUW, 12)
        back = s * (KX + .62)
        for y in (-.75, .75):
            p.pipe(curve([(s * KX, y, 1.05), (s * (KX + .34), y, 1.0), (back, y, .45), (back, y, .02)], 5), .018, "gloss", SNOWY, 8)
        for z, x in ((1.02, s * (KX + .22)), (.78, s * (KX + .47)), (.45, back), (.12, back)):
            p.cyl((x, -.75, z), (x, .75, z), .008, "fabric", SNOWY, 5, None, False)
        for y in np.linspace(-.62, .62, 9):
            p.pipe([(s * KX, y, 1.05), (s * (KX + .34), y, .98), (back, y, .45), (back, y, .02)], .006, "fabric", SNOWY, 4)
    for x, y in ((-KX, -KY), (KX, -KY), (KX, KY), (-KX, KY), (-KIN, KY), (KIN, KY)):
        p.cyl((x, y, 0), (x, y, 2.32), .055, "gloss", BLACK, 14)
        voetbal(p, (x, y, 2.42), .13, 20, 10)
    # the arch above the way in
    p.pipe(curve([(-KIN, KY, 2.22), (-KIN * .7, KY, 2.62), (0, KY, 2.80), (KIN * .7, KY, 2.62), (KIN, KY, 2.22)], 8), .045, "gloss", GOUD, 10)
    upright(p, ster(.30) + [0, 2.86], (), KY + .03, .06, "goud", GOUD)
    bulbs(p, [(KIN * math.cos(t), KY + .06, 2.24 + .56 * math.sin(t)) for t in np.linspace(.2, PI - .2, 7)], .035)
    return p


# ------------------------------------------------- bicycles
def fiets(kleur, mand=False, klein=1.):
    """A Dutch bicycle, its wheels on the ground along x."""
    p = Part()
    R, B = .335, .525
    for x in (-B, B):
        ring = np.array([(x + R * math.cos(a), 0, R + .012 + R * math.sin(a)) for a in np.arange(20) * 2 * PI / 20])
        p.pipe(ring, .019, "rubber", "#1c1e20", 6, True)
        ring = np.array([(x + (R - .03) * math.cos(a), 0, R + .012 + (R - .03) * math.sin(a)) for a in np.arange(20) * 2 * PI / 20])
        p.pipe(ring, .009, "steel", "#d9dcdd", 5, True)
        for a in np.arange(6) * PI / 6:
            c, s = math.cos(a) * (R - .03), math.sin(a) * (R - .03)
            p.cyl((x - c, 0, R + .012 - s), (x + c, 0, R + .012 + s), .0022, "steel", "#c9cdcf", 4, None, False)
        p.cyl((x, -.045, R + .012), (x, .045, R + .012), .022, "steel", "#aeb3b6", 10)
        a = np.linspace(.35, 2.5, 8) if x < 0 else np.linspace(.75, 2.75, 8)
        p.sweep(np.column_stack([x + (R + .035) * np.cos(a), np.zeros(8), R + .012 + (R + .035) * np.sin(a)]), np.array([(-.028, -.003), (.028, -.003), (.028, .003), (-.028, .003)]), "gloss", kleur, up=(0, 1, 0))
    tr = (-.10, 0, .30)                            # the axle of the pedals
    za, st = (-.24, 0, .82), (.40, 0, .86)         # under the saddle, under the bars
    A, V = (-B, 0, R + .012), (B, 0, R + .012)
    for a, b, r in ((tr, za, .017), (tr, (.43, 0, .64), .019), ((-.20, 0, .66), (.40, 0, .80), .015), (st, V, .015), (za, A, .011), (tr, A, .013)):
        p.cyl(a, b, r, "gloss", kleur, 8)
    p.cyl(za, (-.265, 0, .92), .013, "steel", "#d9dcdd", 8)
    ell(p, (-.285, 0, .95), (.135, .085, .038), "#2a1c14", "rubber", 12, 6)
    p.cyl(st, (.375, 0, .99), .013, "steel", "#d9dcdd", 8)
    p.pipe(curve([(.16, -.27, .98), (.32, -.25, 1.01), (.385, 0, 1.0), (.32, .25, 1.01), (.16, .27, .98)], 5), .011, "steel", "#d9dcdd", 6)
    for s in (-1, 1):
        p.cyl((.10, s * .272, .975), (.20, s * .262, .99), .017, "rubber", "#2a1c14", 8)
    p.box(-.06, .0, -.11, -.05, .115, .14, "rubber", "#17191c", .004)
    p.box(-.20, -.14, .05, .11, .46, .485, "rubber", "#17191c", .004)
    p.cyl((-.10, -.05, .30), (-.03, -.05, .135), .010, "steel", "#aeb3b6", 6)
    p.cyl((-.10, .05, .30), (-.17, .05, .47), .010, "steel", "#aeb3b6", 6)
    p.box(-.50, -.02, .028, .044, .25, .40, "gloss", BLACK, .02)
    p.box(-.78, -.34, -.075, .075, .705, .72, "gloss", BLACK, .004)
    p.ball((.44, 0, .84), .038, "lamp", "#fff3d0", 10, 6)
    p.box(-.875, -.855, -.03, .03, .55, .60, "lamp", "#ff3a2a", .004)
    p.cyl((-.12, .03, .30), (-.02, .26, .012), .009, "steel", "#aeb3b6", 6)
    if mand:
        p.box(.46, .74, -.17, .17, .80, .82, "wood", "#b98a4e", 0)
        for a, b, c, d in ((.46, .74, -.17, -.155), (.46, .74, .155, .17), (.46, .475, -.17, .17), (.725, .74, -.17, .17)):
            p.box(a, b, c, d, .82, 1.02, "wood", "#b98a4e", 0)
        voetbal(p, (.60, 0, .97), .11, 14, 8)
    return p.moved(scale=klein) if klein != 1. else p


def fietsenrek():
    """Four metres of rack with seven bicycles that lean a little, some with a ball in the basket."""
    p = Part()
    for z, y in ((.06, -.38), (.42, -.50)):
        p.cyl((-2., y, z), (2., y, z), .024, "steel", "#c8cdd0", 8)
    for x in (-1.95, 0, 1.95):
        p.pipe([(x, .30, .04), (x, -.44, .04), (x, -.50, .42)], .024, "steel", "#c8cdd0", 8)
    rng = np.random.default_rng(8)
    for i, (k, m, s) in enumerate(((BLACK, True, 1.), (ROOD, False, .80), ("#2f7fd8", False, 1.), (SNOWY, True, 1.), (ORANJE, False, .76), ("#2d6b46", True, 1.), (GOUD, False, .86))):
        lean = rng.uniform(.05, .10)
        x = -1.74 + i * .58
        yaw = PI / 2 + rng.uniform(-.05, .05)                 # their front wheels in the rack, away from the square
        c, d = math.cos(yaw), math.sin(yaw)
        R = np.array([[c, -d, 0], [d, c, 0], [0, 0, 1.0]]) @ np.array([[1, 0, 0], [0, math.cos(lean), -math.sin(lean)], [0, math.sin(lean), math.cos(lean)]])
        p.put(fiets(k, m, s), [(x, .34 - (1. - s) * .5, .03)], R=R @ np.diag([-1.0, -1.0, 1.0]))
    return p


# ------------------------------------------------- the stars in the pavement: one for every cup he won
def tegel():
    p = Part()
    a = np.arange(40) * 2 * PI / 40
    ring = lambda r: np.column_stack([r * np.cos(a), r * np.sin(a)])
    p.plate(ring(.56), (), .012, .012, "gloss", BLACK)
    p.plate(ring(.56), (ring(.50)[::-1],), .016, .004, "stone", SNOWY)
    p.plate(ster(.36), (ster(.31)[::-1],), .015, .003, "stone", "#5b5e63")
    return p


def tegelster():
    p = Part()
    p.plate(ster(.38), (), .030, .018, "goud", GOUD)
    p.plate(ster(.20), (), .034, .004, "glow", "#ffe28a")
    return p


MAKE = dict(Muur0=lambda: muur(0), Muur1=lambda: muur(1), Muur2=lambda: muur(2), Muur3=lambda: muur(3), Muur4=lambda: muur(4), MuurGroot0=lambda: muurgroot(0), MuurGroot1=lambda: muurgroot(1),
            Kooi=kooi, Fietsen=fietsenrek, Tegel=tegel, TegelSter=tegelster)
