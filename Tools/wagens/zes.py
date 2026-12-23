"""The sixth set: what flies. A gyrocopter, a red display jet, an airship, a jetpack, a drone he can sit in and a flying saucer. z = 0 is the ground under the wheels."""
from basis import *
from een import aerofoil, wing
from twee import GOLD
from drie import BULBS, cushion
from vier import RAINBOW
from vijf import blades, eye, ringbuoy


def spinner(p, c, way, r, long, col=RED):
    q = Part()
    q.lathe([(r, -.03), (r * .98, .04), (r * .80, long * .55), (r * .45, long * .85), (.002, long)], "gloss", col, 24)
    p.put(q, (c,), R=aim(way))


def smile(p, at, way, r, thick=.008, up=(0, 0, 1)):
    """A sun with a laughing face, flat on a wing or a fin."""
    badge(p, [((1.32 if k % 2 else 1.06) * r * math.cos(PI * k / 12), (1.32 if k % 2 else 1.06) * r * math.sin(PI * k / 12)) for k in range(24)], at, way, thick, "gloss", "#ff9a1c", up)
    badge(p, circle(0, 0, r, 40), at, way, thick * 1.6, "gloss", SUN, up)
    for s in (-1, 1):
        badge(p, circle(s * .33 * r, .26 * r, .13 * r, 16, .19 * r), at, way, thick * 2.1, "gloss", INK, up)
    a = np.linspace(PI * 1.12, PI * 1.88, 14)
    badge(p, [(.62 * r * math.cos(t), .62 * r * math.sin(t) + .06 * r) for t in a] + [(.62 * r * math.cos(t), .30 * r * math.sin(t) - .02 * r) for t in a[::-1]], at, way, thick * 2.1, "gloss", INK, up)


def legs_wheel(r_, w, inner, col=WHITE_):
    q = Part()
    tyre(q, r_, w, inner, "slick")
    rim(q, inner + .006, w * .82, "moon", col, SILVER)
    return q


def Gyrocopter(r):
    """An open little bee: the big rotor turns by itself in the wind, the small one pushes. It leaps up from a standstill."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    # The pod.
    T = [(-.62, .06, .52, .72, 2, 2), (-.45, .24, .38, .92, 2.4, 3), (0, .31, .28, .86, 2.6, 3.2), (.7, .33, .24, .78, 2.6, 3.2), (1.25, .27, .26, .80, 2.3, 2.6), (1.70, .15, .34, .72, 2, 2), (1.90, .012, .50, .55, 2, 2)]
    edge = carve(coat, trim, np.linspace(-.62, 1.90, 50), T, -.36, 1.12, .245, .36, inner="#2b2e32", n=44)
    trim.pipe(edge + [0, 0, .004], .020, "rubber", INK, 8, loop=True)
    # It is a bee: black bands, eyes in front, a smile.
    at_ = lambda x: lerp([x], T)[0]
    for x0 in (-.30, .02, .34):
        rows = []
        for x in (x0, x0 + .02, x0 + .12, x0 + .14):
            w, lo, hi, p1, p2 = at_(x)
            o = oval(w * (1.012 if x in (x0 + .02, x0 + .12) else .998), (hi - lo) / 2 * 1.012, p1, 44, p2)
            rows.append(np.column_stack([np.full(44, x), o[:, 0], o[:, 1] + (hi + lo) / 2]))
        G = np.stack(rows)
        keep = [i for i in range(44) if G[1][i][2] < at_(x0)[2] - .10]
        runs, cur = [], []
        for i in list(range(44)) * 2:
            if i in keep:
                cur.append(i)
            else:
                if len(cur) > len(runs):
                    runs = cur
                cur = []
        trim.sheet(G[:, runs], "gloss", INK, two=True)
    for s in (-1, 1):
        eye(trim, (1.55, s * .155, .66), (.80, s * .55, .30), 1.0, "#5fd0ff")
        trim.pipe(cr([(1.40, s * .10, .80), (1.52, s * .15, 1.02), (1.66, s * .20, 1.12)], 10), .008, "rubber", INK, 6)
        trim.ball((1.67, s * .205, 1.13), .028, "gloss", INK, 12, 8)
        glowdot(trim, (-.95, s * .98, .30), (-1, 0, 0), .020, "#ff2a1c")
    trim.pipe(cr([(1.70, -.13, .43), (1.86, 0, .40), (1.70, .13, .43)], 9), .011, "rubber", INK, 6)
    lamp(trim, (1.86, 0, .60), (1, 0, .05), .045, "#fff6d8", CHROME)
    # A small screen.
    G = np.array([[(1.30 - .30 * v - .10 * u * u, u * (.24 - .03 * v), .79 + .36 * v - .02 * u * u) for u in np.linspace(-1, 1, 13)] for v in np.linspace(0, 1, 6)])
    r.part("Ruit", clear=True).sheet(G, "glass", "#bfe3f2", two=True)
    trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[:, -1][::-1]]), .008, "rubber", INK, 6)
    # Wheels on springy legs.
    q = legs_wheel(.17, .10, .085)
    for s in (-1, 1):
        trim.put(q, ((-.55, s * .86, .17),), R=np.eye(3) if s > 0 else np.diag([-1., -1., 1.]))
        skin(coat, [np.column_stack([-.45 + aerofoil(.18, .24, 0., 16)[:, 0], np.full(16, s * y), .50 - .32 * ((y - .18) / .66) + aerofoil(.18, .24, 0., 16)[:, 1]]) for y in np.linspace(.18, .84, 6)])
    f = r.part("Neuswiel", at=(1.38, 0, .42), move="steer", axis=(0, 0, 1), amount=.8)
    f.put(q, ((1.42, 0, .17),))
    for s in (-1, 1):
        f.pipe([(1.36, s * .02, .42), (1.42, s * .075, .17)], .013, "steel", CHROME, 8)
    # Motor, propeller, tail on two booms.
    solid(trim, [(-.98, .78), (-.98, 1.22), (-.56, 1.24), (-.54, .74)], -.16, .16, .03, "steel", "#8b9299")
    for s in (-1, 1):
        fins(trim, np.array([-.76, s * .14, 1.02]), np.array([0, s, .15]), .085, .20, 6, "#aeb4ba", "#4a4f55")
        trim.pipe(cr([(-.76, s * .30, .96), (-.78, s * .34, .78), (-.96, s * .28, .66), (-1.18, s * .22, .62)], 12), .028, "steel", CHROME, 10)
        trim.pipe([(-.40, s * .16, .46), (-1.60, s * .36, .52), (-1.92, s * .38, .60)], .026, "steel", "#e8edf0", 10)
        rows = [np.column_stack([-1.56 - .10 * t + aerofoil(.42 - .10 * t, .10, 0., 18)[:, 0], s * .38 + aerofoil(.42 - .10 * t, .10, 0., 18)[:, 1], np.full(18, .50 + .74 * t)]) for t in np.linspace(0, 1, 7)]
        skin(coat, rows)
        for d in (-1, 1):
            badge(trim, star(.10), (-1.78, s * .38 + d * .024, .94), (0, d, 0), .004, "gloss", INK)
    skin(coat, wing([(y, -1.52, .52, .36, .10, 0., 0.) for y in np.linspace(-.62, .62, 9)], 20))
    u = r.part("Roer", at=(-1.74, 0, .55), move="steer", axis=(0, 0, 1), amount=-.8)
    skin(u, [np.column_stack([-1.62 + aerofoil(.42, .09, 0., 18)[:, 0], aerofoil(.42, .09, 0., 18)[:, 1], np.full(18, z)]) for z in (.54, .80, 1.10, 1.26)], "gloss", INK)
    v = r.part("Schroef", at=(-1.10, 0, 1.05), move="spin", axis=(1, 0, 0), amount=6., rate=40.)
    blades(v, np.array([-1.10, 0, 1.05]), (1, 0, 0), 3, .05, .62, .12, INK, SUN)
    spinner(v, (-1.10, 0, 1.05), (-1, 0, 0), .06, .10, SUN)
    trim.cyl((-1.09, 0, 1.05), (-.94, 0, 1.05), .035, "steel", STEEL, 12)
    # The mast and the rotor that the wind turns.
    solid(trim, [(-.56, .62), (-.62, 2.28), (-.46, 2.30), (-.36, .64)], -.035, .035, .015, "gloss", "#e8edf0")
    c = np.array([-.54, 0, 2.42])
    trim.lathe([(.05, -.14), (.07, -.08), (.07, .02), (.04, .06)], "steel", CHROME, 18, at=tuple(c))
    w = r.part("Rotor", at=tuple(c), move="spin", axis=(-.10, 0, 1), amount=5., rate=20.)
    ax = np.array([-.10, 0, 1.]) / math.hypot(.1, 1)
    for d in (-1, 1):
        rows = []
        for y in np.linspace(.10, 3.05, 14):
            a = aerofoil(.21 if y > .45 else .10 + .11 * (y - .10) / .35, .12, .02, 18)
            rows.append(c + np.column_stack([d * (a[:, 0] + .07), np.full(18, d * y), .05 + a[:, 1] - .030 * (y / 3) ** 2 * 2]))
        skin(w, rows, "gloss", WHITE_, True, lambda m: SUN if math.hypot(m[0] - c[0], m[1]) > 2.70 else None)
    w.box(-.07, .07, -.30, .30, .02, .08, "steel", CHROME, .01) if False else None
    w.pipe([c + [0, -.40, .05], c + [0, .40, .05]], .036, "steel", CHROME, 12)
    # Seat, stick, dials.
    for x, up in ((.46, 0.), (-.06, .06)):
        pad(trim, x - .20, x + .20, -.20, .20, .42 + up, .56 + up, .04, "fabric", INK)
        pad(trim, x - .29, x - .20, -.19, .19, .52 + up, .94 + up, .03, "fabric", INK, shape=lambda P_: np.column_stack([P_[:, 0] - .12 * (P_[:, 2] - .5), P_[:, 1], P_[:, 2]]))
    solid(trim, [(1.00, .70), (.94, .84), (1.02, .90), (1.16, .86), (1.18, .70)], -.19, .19, .02, "gloss", INK)
    for y, a in ((-.11, .5), (0, -.3), (.11, 1.)):
        gauge(trim, (.955, y, .80), (-.92, 0, .39), .045, a)
    k = r.part("Knuppel", at=(.86, 0, .40), move="steer", axis=(1, 0, 0), amount=-.5)
    k.pipe([(.86, 0, .38), (.84, 0, .72)], .013, "steel", CHROME, 8)
    k.cyl((.84, 0, .70), (.825, 0, .82), .022, "rubber", RED, 12)
    r.seat(.46, 0, .56, 8, False)
    r.grasp("Stick", .83, 0, .78, .03, 0, .58, .11, -.10, .4)
    r.guest(-.06, 0, .62, 8, "Behind")
    r.dog(1.24, 0, .80, 0, "Seat")


def Stuntjet(r):
    """Red, with white lightning, two seats and two smoke pipes: the jet of an air show."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Kap", clear=True)
    z = 1.62
    T = [(-4.2, .22, z - .18, z + .22, 2, 2), (-3.2, .42, z - .34, z + .36, 2.2, 2.2), (-1.8, .58, z - .46, z + .46, 2.4, 2.4), (-.4, .62, z - .50, z + .52, 2.4, 2.4), (.8, .56, z - .50, z + .46, 2.3, 2.3), (2.0, .50, z - .48, z + .36, 2.2, 2.2), (3.1, .39, z - .40, z + .22, 2.1, 2.1), (4.2, .22, z - .26, z + .04, 2, 2), (4.9, .07, z - .15, z - .05, 2, 2), (5.10, .008, z - .11, z - .09, 2, 2)]
    edge = carve(coat, trim, np.linspace(-4.2, 5.10, 96), T, -.05, 2.95, .33, z - .30, inner="#30363d", n=52)
    trim.pipe(edge + [0, 0, .006], .020, "rubber", INK, 8, loop=True)
    # A black nose tip and a white arrow along the side.
    at_ = lambda x: lerp([x], T)[0]
    def flank(x, s, u, out=.006):
        w, lo, hi, p1, p2 = at_(x)
        h, m = (hi - lo) / 2, (hi + lo) / 2
        y = max(.004, w) * max(0., 1 - abs(u) ** 2.2) ** (1 / 2.2)
        n = np.array([0, s * y / max(.02, w) ** 2, u * h / h ** 2])
        n /= np.linalg.norm(n) + 1e-9
        return np.array([x, s * y, m + u * h]) + n * out
    for s in (-1, 1):
        X = np.linspace(-3.9, 4.75, 70)
        G = np.array([[flank(x, s, u0 + .02 * 0) for u0 in np.linspace(-.34 + .22 * (x + 3.9) / 8.65, .30 - .30 * (x + 3.9) / 8.65, 7)] for x in X])
        trim.sheet(G, "gloss", "#ffffff", two=True)
        G = np.array([[flank(x, s, u0, .009) for u0 in np.linspace(-.18 + .12 * (x + 3.9) / 8.65, .10 - .14 * (x + 3.9) / 8.65, 5)] for x in np.linspace(-3.9, 3.9, 60)])
        trim.sheet(G, "gloss", SUN, two=True)
    hull(trim, np.linspace(4.55, 5.115, 10), [(4.55, .152, z - .205, z - .005, 2, 2), (4.9, .078, z - .156, z - .044, 2, 2), (5.115, .012, z - .112, z - .088, 2, 2)], "gloss", INK, 30)
    trim.pipe([(5.08, 0, z - .10), (5.42, 0, z - .10)], .012, "steel", CHROME, 8)
    # The two engines beside it, with a glow inside.
    for s in (-1, 1):
        c = np.array([0, s * 1.02, .98 + .30])
        E = [(-4.80, .27, 1.02, 1.56, 2, 2), (-4.3, .36, .94, 1.66, 2, 2), (-2.6, .44, .84, 1.74, 2.2, 2.2), (-.8, .43, .84, 1.72, 2.4, 2.4), (.45, .37, .92, 1.66, 2.8, 2.8)]
        ring = lambda x, k: (lambda t: np.column_stack([np.full(36, x), s * 1.02 + oval(t[0] * k, 1, 2.4, 36)[:, 0], (t[1] + t[2]) / 2 + (t[2] - t[1]) / 2 * k * oval(t[0], 1, 2.4, 36)[:, 1]]))(lerp([x], E)[0])
        skin(coat, [ring(x, 1.) for x in np.linspace(-4.8, .45, 30)], caps=False)
        skin(trim, [ring(.45, 1.), ring(.49, .975), ring(.47, .93), ring(.30, .90), ring(-.30, .86)], "steel", CHROME, caps=False, two=True)
        skin(trim, [ring(-.30, .86), ring(-.32, .02)], "rubber", "#16181b", caps=False, two=True)
        fan = Part()
        for k in range(14):
            a = 2 * PI * k / 14
            fan.sheet(np.array([[(rr * math.cos(a + .17 * j), rr * math.sin(a + .17 * j), .02 * j) for j in (0, 1)] for rr in (.06, .31)]), "steel", "#8d949b", two=True)
        fan.lathe([(.08, 0), (.05, .09), (.002, .13)], "steel", CHROME, 18)
        w = r.part("Fan" + "LR"[s > 0], at=(-.20, s * 1.02, 1.29), move="spin", axis=(1, 0, 0), amount=8., rate=40.)
        w.put(fan, ((-.24, s * 1.02, 1.29),), R=FW)
        q = Part()
        q.lathe([(.27, 0), (.285, .02), (.27, .30), (.25, .32), (.24, .28), (.20, .05)], "steel", "#4a5057", 32)
        q.lathe([(.205, .06), (.12, .02), (.002, .0)][::-1], "glow", "#ff9a3c", 28)
        trim.put(q, ((-4.72, s * 1.02, 1.29),), R=BW)
        # Smoke pipe.
        trim.pipe([(-3.9, s * 1.10, .82), (-4.90, s * 1.10, .90)], .035, "steel", CHROME, 12)
    # A flat back between them, wings swept back, tail, two fins.
    rows = wing([(y, 1.95 - 1.15 * max(0., abs(y) - .45) * (1 if abs(y) < 1.4 else 1) if abs(y) < 1.4 else .86 - .62 * (abs(y) - 1.4), z - .13 - .02 * abs(y), 5.2 - 2.05 * max(0, abs(y) - .45) if abs(y) < 1.4 else 3.25 - .80 * (abs(y) - 1.4), .045 if abs(y) < 1.4 else .055, .01, 0.) for y in np.concatenate([np.linspace(-4.1, -1.4, 34), np.linspace(-1.3, 1.3, 15), np.linspace(1.4, 4.1, 34)])], 46)
    # Sunbeams over the wings: white, with red between them.
    def beams(c):
        if abs(c[1]) < 1.45:
            return -1.
        a = math.atan2(abs(c[1]) - .9, c[0] - 1.9 + 1e-9) / .115
        return .26 - abs(a % 1. - .5)
    split(coat, trim, rows, beams, col="#ffffff")
    for s in (-1, 1):
        for d in (-1, 1):
            smile(trim, (-1.55, s * 2.55, z - .175 + d * .098), (0, 0, d), .46, .008, up=(1, 0, 0))
        glowdot(trim, (-1.35, s * 4.11, z - .21), (.3, s, 0), .05, "#ff2a1c" if s < 0 else "#3adf6a", mat="glow")
        rows = wing([(s * y, -3.35 - .75 * (y - 1.35), z - .22, 1.35 - .55 * (y - 1.35), .06, 0., 0.) for y in np.linspace(1.35, 2.75, 8)], 20)
        skin(coat, rows[::s])
        rows = [np.column_stack([-2.65 - 1.05 * t + aerofoil(1.75 - .95 * t, .07, 0., 22)[:, 0], s * (1.18 + .38 * t) + aerofoil(1.75 - .95 * t, .07, 0., 22)[:, 1], np.full(22, 1.58 + 1.72 * t)]) for t in np.linspace(0, 1, 9)]
        skin(coat, rows)
        for d in (-1, 1):
            t = .52
            smile(trim, (-2.65 - 1.05 * t - .58, s * (1.18 + .38 * t) + d * .050, 1.58 + 1.72 * t), (0, d, -d * s * .22), .25, .006)
        glowdot(trim, (-4.52, s * 1.56, 3.24), (-1, 0, 0), .04, "#ff2a1c")
        # Small wings by the nose that move with his stick.
        n = r.part("Voorvleugel" + "LR"[s > 0], at=(2.55, s * .42, z + .02), move="steer", axis=(0, 1, 0), amount=.5 * s, coat=True)
        rows = wing([(s * y, 2.95 - .75 * (y - .40), z + .02, .82 - .42 * (y - .40), .06, 0., 0.) for y in np.linspace(.40, 1.45, 7)], 20)
        skin(n, rows[::s])
        lamp(trim, (.62, s * 1.72, z - .16), (1, 0, -.05), .06, "#fff6d8", CHROME)
    # The canopy.
    cx = 1.45
    G = []
    for u in np.linspace(0, 1, 12):
        k = max(1e-3, math.cos(u * PI / 2)) ** .8
        G.append([(cx + (e[0] - cx) * (.08 + .92 * k), e[1] * k, e[2] * k + (1 - k) * (z + .30) + .60 * math.sin(u * PI / 2) * (1 - .50 * ((e[0] - 1.25) / 1.6) ** 2 * k)) for e in edge])
    glass.sheet(np.array(G), "glass", "#cfe6f0", closed_v=True, two=True)
    arch = [(1.08, .44 * math.cos(t), z + .36 + .56 * math.sin(t)) for t in np.linspace(.05, PI - .05, 17)]
    trim.pipe(arch, .020, "rubber", INK, 8)
    # Inside: two seats, dash with round dials and a map, stick, gas.
    solid(trim, [(2.36, z - .26), (2.24, z + .20), (2.34, z + .30), (2.60, z + .24), (2.66, z - .26)], -.27, .27, .03, "gloss", "#23272d")
    for y, rr, a, h in ((-.16, .062, .6, .10), (.16, .062, -.5, .10), (-.16, .045, 1.1, -.04), (.16, .045, .1, -.04)):
        gauge(trim, (2.262 + (.036 if h < 0 else 0), y, z + h), (-.968, 0, -.25), rr, a)
    solid(trim, [(2.262, z - .06), (2.232, z + .16), (2.25, z + .16), (2.28, z - .06)], -.085, .085, .008, "glow", "#36c9a5")
    for x in (1.55, .42):
        seatchair(trim, x, 0, z - .16, .46, .46, .66, 18, "#3c4248", SUN, head=False)
        pad(trim, x - .52, x - .36, -.13, .13, z + .42, z + .62, .04, "fabric", RED)
    k = r.part("Knuppel", at=(2.00, 0, z - .30), move="steer", axis=(1, 0, 0), amount=-.5)
    k.pipe([(2.00, 0, z - .32), (1.95, 0, z + .00)], .015, "steel", CHROME, 8)
    k.cyl((1.95, 0, z - .02), (1.925, 0, z + .10), .025, "rubber", RED, 12)
    g = r.part("Gas", at=(1.90, -.26, z - .06), move="gas", axis=(0, 1, 0), amount=.6)
    g.pipe([(1.90, -.26, z - .06), (1.84, -.26, z + .08)], .010, "steel", CHROME, 8)
    g.ball((1.835, -.26, z + .09), .025, "gloss", SUN, 12, 8)
    # Wheels that fold away in the air.
    q = legs_wheel(.22, .13, .11)
    f = r.part("Neuspoot", at=(3.05, 0, 1.24), move="fold", axis=(0, 1, 0), amount=1.55)
    f.pipe([(3.05, 0, 1.28), (3.05, 0, .52)], .042, "steel", CHROME, 12)
    for s in (-1, 1):
        f.pipe([(3.05, 0, .56), (3.05, s * .10, .50), (3.05, s * .10, .22)], .020, "steel", CHROME, 8)
    f.put(q, ((3.05, 0, .22),))
    solid(f, [(3.12, .84), (3.12, 1.20), (3.15, 1.20), (3.15, .84)], -.13, .13, .008, "gloss", RED)
    for s in (-1, 1):
        f = r.part("Poot" + "LR"[s > 0], at=(-1.35, s * 1.55, 1.38), move="fold", axis=(1, 0, 0), amount=s * 1.50)
        f.pipe([(-1.35, s * 1.55, 1.42), (-1.35, s * 1.62, .22)], .05, "steel", CHROME, 12)
        f.put(q, ((-1.35, s * 1.72, .22),), R=np.eye(3) if s > 0 else np.diag([-1., -1., 1.]))
        solid(f, [(-1.52, .50), (-1.52, 1.34), (-1.18, 1.34), (-1.18, .50)], *sorted((s * 1.66, s * 1.69)), .008, "gloss", RED)
    r.seat(1.60, 0, z - .16, 18, False)
    r.grasp("Stick", 1.94, 0, z + .05, .03, 0, .62, .12, .06, .4)
    r.guest(.47, 0, z - .16, 18)
    r.dog(-.02, 0, z + .46, 0, "Seat")


def Luchtschip(r):
    """Twenty-two metres of rainbow with a wooden cabin under it. It is a whale: eyes, a laugh, fins and a tail."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    C, R0 = 6.55, 3.02
    rad = lambda x: R0 * max(1e-3, 1 - (abs((x - .6) / (10.4 if x > .6 else 11.4)) ** (2.3 if x > .6 else 2.0))) ** (.52 if x > .6 else .72)
    xs = np.concatenate([.6 - 11.4 * np.sin(np.linspace(PI / 2, 0, 34)), .6 + 10.4 * np.sin(np.linspace(0, PI / 2, 30))[1:]])
    n = 72
    A = np.linspace(0, 2 * PI, n + 1)[:-1]
    bulge = lambda a: 1 + .012 * abs(math.sin(6 * a))
    rows = [np.column_stack([np.full(n, x), [rad(x) * bulge(a) * math.cos(a) for a in A], [C + rad(x) * bulge(a) * math.sin(a) for a in A]]) for x in xs]
    # A white belly; a rainbow in a wave along each side.
    bands = [(k, RAINBOW[k]) for k in range(7)]
    wave = lambda x: .34 * math.sin(x * .42) + .10
    B = [[], []]
    G = np.stack(rows)
    coat.sheet(G, "gloss", WHITE, closed_v=True)
    for s in (-1, 1):
        for k, c in bands:
            H = []
            for x in np.linspace(-9.6, 9.3, 90):
                a0 = wave(x) + (k - 3.5) * .115 * (1 - .55 * abs(x / 11) ** 3)
                a1 = a0 + .115 * (1 - .55 * abs(x / 11) ** 3)
                H.append([(x, s * (rad(x) * bulge(a) + .012) * math.cos(a), C + (rad(x) * bulge(a) + .012) * math.sin(a)) for a in np.linspace(a0, a1, 4)])
            trim.sheet(np.array(H), "gloss", c, two=True)
        # Its face.
        x = 8.4
        a = .52
        p = np.array([x, s * rad(x) * math.cos(a), C + rad(x) * math.sin(a)])
        d = np.array([.62, s * math.cos(a) * .9, math.sin(a) * .7])
        eye(trim, p + d * .04, d, 4.6, "#3fa7ff")
        L = [(xx, s * (rad(xx) + .03) * math.cos(aa), C + (rad(xx) + .03) * math.sin(aa)) for xx, aa in zip(np.linspace(10.72, 7.1, 22), [-.62 + .55 * (1 - u) ** 2 * 0 + .62 * u ** 2.2 for u in np.linspace(0, 1, 22)])]
        trim.pipe(L, .055, "rubber", INK, 8)
        dome(trim, np.array([7.3, s * (rad(7.3) - .02) * math.cos(-.10), C + rad(7.3) * math.sin(-.10)]), (.34, .10, .24), "gloss", "#ff9fb8", seg=20, rows=10)
        # Fins at its sides, that wave slowly; engines on arms.
        w = r.part("Vin" + "LR"[s > 0], at=(3.2, s * 2.62, C - 1.35), move="sway", axis=(1, 0, 0), amount=.22 * s, rate=1.6, coat=True)
        rows = wing([(s * y, 3.9 - .55 * max(0., y - 2.5) ** 1.3, C - 1.30 - .42 * (y - 2.5), 1.9 - .62 * (y - 2.5), .10, 0., 0.) for y in np.linspace(2.45, 4.35, 10)], 22)
        skin(w, rows[::s])
        c = np.array([-1.4, s * 2.05, 2.62])
        trim.pipe([(-1.4, s * .92, 2.35), c], .06, "steel", GOLD, 12)
        trim.pipe([(-1.4, s * 1.3, 2.92), c], .04, "steel", GOLD, 10)
        hull(trim, np.linspace(-2.0, -.70, 20), [(-2.0, .10, -.10, .10, 2, 2), (-1.7, .24, -.24, .24, 2, 2), (-1.1, .27, -.27, .27, 2, 2), (-.70, .20, -.20, .20, 2, 2)], "gloss", RED, 28, lift=lambda x, c=c: (c[1], c[2]))
        for x_ in (-1.15, -1.65):
            trim.pipe([(x_, c[1] + .285 * math.cos(t), c[2] + .285 * math.sin(t)) for t in np.linspace(0, 2 * PI, 29)[:-1]], .022, "steel", GOLD, 8, loop=True)
        v = r.part("Schroef" + "LR"[s > 0], at=(-2.06, c[1], c[2]), move="spin", axis=(1, 0, 0), amount=3., rate=26. * s)
        blades(v, np.array([-2.06, c[1], c[2]]), (1, 0, 0), 3, .06, .72, .17, "#c98f4e", GOLD, "wood")
        spinner(v, (-2.06, c[1], c[2]), (-1, 0, 0), .10, .18, GOLD)
    # The whale's tail: two flat flukes and a rudder.
    t_ = r.part("Staart", at=(-10.1, 0, C), move="sway", axis=(0, 1, 0), amount=.16, rate=1.6, coat=True)
    for s in (-1, 1):
        rows = wing([(s * y, -9.7 - .75 * y + .10 * y * y * 0, C + .10 * y * .5, 1.75 - .42 * y * (1 if y < 2.4 else 1.15), .11, 0., 0.) for y in np.linspace(.0, 2.95, 12)], 22)
        skin(t_, rows[::s])
    for d, h in ((1, 2.3), (-1, 1.5)):
        rows = [np.column_stack([-8.4 - .80 * u * h + aerofoil(2.0 - .95 * u, .09, 0., 20)[:, 0], aerofoil(2.0 - .95 * u, .09, 0., 20)[:, 1], np.full(20, C + d * (.9 + u * h))]) for u in np.linspace(0, 1, 9)]
        skin(coat, rows[::d])
    # Lamps in the water it blows; on its back a little hole.
    trim.pipe([(6.2 + .20 * math.cos(t), .20 * math.sin(t), C + rad(6.2) + .0) for t in np.linspace(0, 2 * PI, 21)[:-1]], .05, "rubber", INK, 8, loop=True)
    # The cabin hangs under it: wood, brass, windows all round, bunting.
    LV = [(1.80, 2.25, -2.55, .92, .55, .35), (2.52, 2.35, -2.60, 1.02, .55, .35), (2.56, 2.36, -2.60, 1.02, .55, .35)]
    glass = r.part("Ruiten", clear=True)
    TT = [(-2.75, .35, 1.55, 2.44, 3, 2), (-2.4, .80, 1.28, 2.44, 6, 2.4), (-1.0, 1.02, 1.10, 2.44, 9, 2.6), (1.0, 1.02, 1.10, 2.44, 9, 2.6), (2.2, .80, 1.24, 2.44, 6, 2.4), (2.75, .32, 1.62, 2.44, 3, 2)]
    HW = lambda x: max(.10, lerp([x], TT)[0][0] - .10)
    carve(trim, trim, np.linspace(-2.75, 2.75, 60), TT, -2.45, 2.50, HW, 1.62, col="#a8683a", inner="#c98f4e", inmat="wood", mat="wood", n=48, power=7)
    ring_ = lambda k, z: [(x, s * (lerp([x], TT)[0][0] * k), z) for s, X in ((1, np.linspace(-2.74, 2.74, 30)), (-1, np.linspace(2.74, -2.74, 30))) for x in X]
    trim.pipe(ring_(1.0, 2.46), .05, "steel", GOLD, 10, loop=True)
    for z_ in (1.50, 1.98):
        L = [(x, s * (lerp([x], TT)[0][0] * (1 - max(0, (1.77 - z_) / .70) ** 2.6) ** .4 + .012), z_) for s, X in ((1, np.linspace(-2.55, 2.55, 30)), (-1, np.linspace(2.55, -2.55, 30))) for x in X]
        trim.pipe(L, .018, "steel", GOLD, 6, loop=True)
    # Posts, a roof that follows the belly, a pane in front of him.
    for x in (-2.35, -1.2, 0, 1.2, 2.25):
        for s in (-1, 1):
            y = lerp([x], TT)[0][0] * .97
            trim.cyl((x, s * y, 2.46), (x, s * y * .98, 3.42), .034, "steel", GOLD, 12)
    hull(trim, np.linspace(-2.85, 2.95, 40), [(-2.85, .30, 3.28, 3.36, 3, 3), (-2.4, .92, 3.28, 3.44, 4, 4), (0, 1.12, 3.28, 3.48, 4, 4), (2.3, .94, 3.28, 3.44, 4, 4), (2.95, .30, 3.28, 3.36, 3, 3)], "wood", "#8a5230", 44)
    trim.pipe([(x, y * 1.0, 3.38) for x, y in [(x, s * lerp([x], [(-2.85, .32), (-2.4, .94), (0, 1.14), (2.3, .96), (2.95, .32)])[0][0]) for s, X in ((1, np.linspace(-2.84, 2.94, 26)), (-1, np.linspace(2.94, -2.84, 26))) for x in X]], .035, "steel", GOLD, 8, loop=True)
    G = np.array([[(2.62 - .55 * abs(u) ** 2.2, u * .86, 2.48 + .52 * v) for u in np.linspace(-1, 1, 17)] for v in (0, .5, 1)])
    glass.sheet(G, "glass", "#cfe8ee", two=True)
    trim.pipe(G[-1], .022, "steel", GOLD, 8)
    # What holds the cabin to the belly.
    for x in (-2.0, 0., 2.0):
        for s in (-1, 1):
            trim.pipe([(x, s * .85, 3.44), (x * 1.25, s * 1.6, C - math.sqrt(max(.05, rad(x * 1.25) ** 2 - 1.6 ** 2)) + .02)], .028, "steel", GOLD, 8)
    # Bunting and lamps along the edge.
    for s in (-1, 1):
        for k in range(12):
            x = -2.2 + .39 * k
            y = s * (lerp([x], TT)[0][0] + .07)
            solid(trim, [(x, 2.44), (x + .14, 2.16), (x + .28, 2.44)], *sorted((y, y + s * .012)), .004, "fabric", RAINBOW[k % 7])
        for k in range(9):
            x = -2.3 + .56 * k
            y = s * lerp([x], [(-2.85, .32), (-2.4, .94), (0, 1.14), (2.3, .96), (2.95, .32)])[0][0]
            trim.ball((x, y, 3.24), .045, "glow", BULBS[k % len(BULBS)], 12, 8)
        glowdot(trim, (-2.72, s * .28, 2.10), (-1, s * .3, 0), .05, "#ff2a1c")
        lamp(trim, (2.52, s * .42, 1.94), (1, s * .15, -.12), .12, "#fff6d8", GOLD, shell=GOLD)
        # Two runners to land on.
        trim.pipe(cr([(-2.0, s * .80, .10), (-1.6, s * .80, .035), (1.6, s * .80, .035), (2.05, s * .80, .16)], 14), .045, "wood", "#8a5230", 10)
        for x in (-1.3, 1.3):
            trim.pipe([(x, s * .80, .05), (x * .92, s * .74, 1.24)], .035, "steel", GOLD, 10)
    # The wheel, a compass, chairs of red velvet.
    solid(trim, [(2.02, 1.62), (1.94, 2.40), (2.02, 2.46), (2.22, 2.46), (2.24, 1.62)], -.50, .50, .03, "wood", "#7a3f1c")
    for y, a in ((-.30, .5), (.30, -.6)):
        gauge(trim, (1.952, y, 2.28), (-.995, 0, -.10), .085, a, col=GOLD)
    trim.lathe([(.13, 0), (.14, .03), (.12, .06), (.002, .08)], "steel", GOLD, 24, at=(2.12, -.25, 2.46))
    w = r.part("Stuur", at=(1.86, 0, 2.22), move="steer", axis=(-1, 0, .12), amount=2.2)
    steering(w, .26, .018, "#7a3f1c", 8, GOLD, .12, "wood", (1.86, 0, 2.22))
    for k in range(8):
        a = 2 * PI * k / 8
        d = np.array([0, math.sin(a), math.cos(a)])
        w.cyl(np.array([1.86, 0, 2.22]) + d * .26, np.array([1.86, 0, 2.22]) + d * .335, .014, "wood", "#7a3f1c", 8, r2=.019)
    trim.pipe([(1.88, 0, 2.22), (1.99, 0, 2.21)], .03, "steel", GOLD, 10)
    for x, y in ((1.28, 0), (.05, -.48), (.05, .48), (-1.15, -.48), (-1.15, .48)):
        trim.lathe([(.16, 0), (.16, .02), (.04, .04), (.04, .32)], "steel", GOLD, 18, at=(x, y, 1.62))
        seatchair(trim, x, y, 2.04, .48, .46, .50, 8, "#a3202c", GOLD, head=False)
    r.seat(1.30, 0, 2.04, 8, True)
    r.grasp("Wheel", 1.86, 0, 2.22, .26, 7, .50, .14, 1.64)
    r.guest(.07, .48, 2.04, 8)
    r.guest(.07, -.48, 2.04, 8)
    r.guest(-1.13, .48, 2.04, 8)
    r.dog(-1.95, 0, 1.64)


def Jetpack(r):
    """Two bottles on his back, a control bar on either side: he himself is the craft."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    D = .27                                                           # his shoulders are at 1.0
    for s in (-1, 1):
        y = s * .165
        coat.lathe([(.002, .70), (.09, .70), (.112, .74), (.115, .80), (.115, 1.18), (.106, 1.25), (.078, 1.33), (.037, 1.375), (.002, 1.385)], "gloss", WHITE, 32, at=(-.27, y, -D))
        for z0 in (.82, 1.13):
            trim.lathe([(.116, z0), (.122, z0 + .008), (.122, z0 + .034), (.116, z0 + .042)], "steel", CHROME, 32, at=(-.27, y, -D))
        for k in range(0, 8, 2):
            a0, a1 = 2 * PI * k / 8, 2 * PI * (k + 1) / 8
            trim.sheet(np.array([[(-.27 + .1175 * math.cos(a), y + .1175 * math.sin(a), z - D) for a in np.linspace(a0, a1, 5)] for z in (.91, 1.06)]), "gloss", "#ffffff", two=True)
        trim.lathe([(.054, .70), (.050, .64), (.076, .55), (.094, .48), (.088, .48), (.067, .55), (.040, .64)], "steel", "#565d65", 28, at=(-.27, y, -D))
        trim.lathe([(.070, .525), (.002, .535)][::-1], "glow", "#ff9a3c", 24, at=(-.27, y, -D))
        for k in range(3):
            a = PI / 2 * s + (k - 1) * 1.25
            d = np.array([math.cos(a), math.sin(a)])
            solid(trim, [(0, .74), (0, .98), (.09, .78), (.10, .64)], -.008, .008, .004, "gloss", SUN, shape=lambda P, d=d, y=y: np.column_stack([-.27 + d[0] * (.112 + P[:, 0]) - d[1] * P[:, 1], y + d[1] * (.112 + P[:, 0]) + d[0] * P[:, 1], P[:, 2] - D]))
        trim.ball((-.27, y, 1.40 - D), .020, "glow", "#ff2a1c", 12, 8)
        # Arms with grips.
        trim.pipe(cr([(-.22, s * .26, .70), (.0, s * .33, .70), (.22, s * .29, .73), (.40, s * .235, .77)], 14), .016, "steel", CHROME, 10)
        trim.cyl((.395, s * .238, .765), (.415, s * .233, .885), .019, "rubber", INK, 14)
        trim.ball((.417, s * .233, .897), .019, "gloss", RED, 12, 8)
        # Straps over his shoulders.
        trim.sheet(np.array([[p + np.array([0, w_, 0]) for w_ in (-.022, .022)] for p in cr([(-.155, s * .10, .93), (-.12, s * .10, 1.025), (-.02, s * .105, 1.05), (.085, s * .10, .985), (.125, s * .095, .82), (.10, s * .11, .67), (-.13, s * .13, .60)], 26)]), "fabric", INK, two=True)
        lamp(trim, (.02, s * .335, .755), (1, s * .1, 0), .026, "#fff6d8", CHROME)
    # The bridge between the bottles, with a dial and a star.
    solid(trim, [(-.38, .53), (-.38, .92), (-.175, .92), (-.175, .53)], -.095, .095, .02, "steel", "#8d949b")
    badge(trim, star(.075), (-.382, 0, .80), (-1, 0, 0), .010, "gloss", SUN)
    gauge(trim, (-.382, 0, .63), (-1, 0, 0), .042, .5)
    pad(trim, -.180, -.145, -.12, .12, .55, .95, .015, "fabric", "#3a3f45")
    trim.pipe([(-.14, -.14, .62), (.10, -.13, .60), (.135, 0, .59), (.10, .13, .60), (-.14, .14, .62)], .016, "fabric", INK, 8)
    badge(trim, circle(0, 0, .040, 20), (.140, 0, .59), (1, 0, 0), .014, "steel", GOLD)
    # Three legs to stand on while he is away; in the air they fold up behind him.
    f = r.part("Poten", at=(-.27, 0, .46), move="fold", axis=(0, 1, 0), amount=1.35)
    for s in (-1, 1):
        f.pipe(cr([(-.27, s * .165, .44), (-.30, s * .22, .22), (-.24, s * .25, .015)], 10), .012, "steel", CHROME, 8)
        dome(f, (-.24, s * .25, .012), (.03, .03, .012), "rubber", INK, seg=14, rows=6)
    f.pipe(cr([(-.33, 0, .54), (-.42, 0, .28), (-.50, 0, .015)], 10), .012, "steel", CHROME, 8)
    dome(f, (-.50, 0, .012), (.03, .03, .012), "rubber", INK, seg=14, rows=6)
    r.seat(.02, 0, .02, 0, False, True)
    r.grasp("Levers", .405, 0, .85, .235, 0, 0, .10, .02, .75)
    r.dog(-.27, .0, .95, 0, "Seat")


def Drone(r):
    """A drone big enough to sit in: four rings, four rotors, lights that say what is front."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-.98, .02, .52, .60, 2, 2), (-.80, .22, .40, .80, 2.4, 2.4), (-.35, .36, .28, .92, 2.6, 3), (.15, .38, .26, .86, 2.6, 3), (.65, .30, .30, .76, 2.4, 2.6), (1.05, .13, .42, .66, 2, 2), (1.20, .012, .52, .56, 2, 2)]
    edge = carve(coat, trim, np.linspace(-.98, 1.20, 46), T, -.50, .66, .275, .38, inner="#2a2e34", n=44)
    trim.pipe(edge + [0, 0, .004], .018, "glow", "#3fe0ff", 8, loop=True)
    for s in (-1, 1):
        for e in (-1, 1):
            c = np.array([e * 1.0, s * 1.0, .68])
            # An arm, a ring round the rotor, a motor.
            a = np.array([e * .34, s * .26, .58])
            rows = []
            d = c - a
            for t in np.linspace(0, 1, 7):
                o = oval(.085 - .035 * t, .055 - .018 * t, 2.4, 20)
                n_ = np.array([-d[1], d[0], 0]) / math.hypot(d[0], d[1])
                rows.append(a + d * t + o[:, :1] * n_ + o[:, 1:2] * np.array([0, 0, 1.]) - [0, 0, .06 * t])
            skin(coat, rows)
            trim.lathe([(.085, -.12), (.10, -.08), (.10, .0), (.07, .03)], "steel", "#565d65", 26, at=tuple(c))
            q = Part()
            q.lathe([(.60, -.05), (.625, -.06), (.645, -.03), (.645, .04), (.625, .06), (.60, .05), (.595, 0), (.60, -.05)], "gloss", WHITE, 48)
            coat.put(q, (tuple(c),))
            col = "#3adf6a" if e > 0 else "#ff2a1c"
            trim.pipe([c + np.array([.648 * math.cos(t), .648 * math.sin(t), 0]) for t in np.linspace(0, 2 * PI, 49)[:-1]], .012, "glow", col, 6, loop=True)
            for k in range(3):
                b = 2 * PI * k / 3 + (0. if e * s > 0 else .5)
                trim.pipe([c + [.09 * math.cos(b), .09 * math.sin(b), -.07], c + [.60 * math.cos(b), .60 * math.sin(b), -.04]], .012, "steel", "#565d65", 6)
            v = r.part("Rotor%s%s" % ("V" if e > 0 else "A", "LR"[s > 0]), at=tuple(c + [0, 0, .035]), move="spin", axis=(0, 0, 1), amount=9., rate=44. * e * s)
            blades(v, c + [0, 0, .035], (0, 0, 1), 3, .04, .57, .10, "#e8edf0", SUN)
            spinner(v, tuple(c + [0, 0, .035]), (0, 0, 1), .05, .06, SUN)
            # Feet.
            trim.pipe([c - [0, 0, .10], c + [e * .05, s * .05, -.60]], .022, "steel", CHROME, 10)
            dome(trim, tuple(c + [e * .05, s * .05, -.645]), (.06, .06, .036), "rubber", INK, seg=16, rows=8)
        eye(trim, (1.00, s * .115, .60), (.86, s * .45, .22), .82, "#3fe0ff")
        glowdot(trim, (-.90, s * .11, .60), (-1, s * .2, 0), .026, "#ff2a1c")
        lamp(trim, (1.02, s * .13, .43), (1, s * .15, -.15), .040, "#fff6d8", CHROME)
    G = np.array([[(.86 - .30 * v - .12 * u * u, u * (.24 - .03 * v), .74 + .32 * v - .02 * u * u) for u in np.linspace(-1, 1, 13)] for v in np.linspace(0, 1, 6)])
    r.part("Ruit", clear=True).sheet(G, "glass", "#9fe8ff", two=True)
    trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[:, -1][::-1]]), .008, "rubber", INK, 6)
    seatchair(trim, -.10, 0, .52, .46, .44, .56, 14, "#2f343b", "#3fe0ff", head=False)
    solid(trim, [(.52, .60), (.46, .76), (.52, .82), (.68, .78), (.70, .60)], -.19, .19, .02, "gloss", INK)
    solid(trim, [(.468, .66), (.445, .755), (.46, .765), (.485, .67)], -.14, .14, .006, "glow", "#3fe0ff")
    k = r.part("Knuppels", at=(.36, 0, .66), move="steer", axis=(1, 0, 0), amount=-.35)
    for s in (-1, 1):
        k.pipe([(.36, s * .20, .56), (.34, s * .20, .74)], .012, "steel", CHROME, 8)
        k.ball((.338, s * .20, .755), .028, "gloss", SUN, 14, 10)
    r.seat(-.08, 0, .52, 14, False)
    r.grasp("Levers", .338, 0, .755, .20, 0, .52, .10, -.12, .5)
    r.dog(-.62, 0, .86, 0, "Seat")


def Schotel(r):
    """A flying saucer: silver, a dome of glass, a ring of coloured lamps that turns, three springy legs."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    prof = [(.55, .42), (.95, .46), (1.45, .60), (1.82, .78), (1.90, .84), (1.86, .90), (1.50, 1.02), (1.05, 1.14), (.78, 1.20)]
    q = []
    P = cr([(a, b) for a, b in prof], 60)
    coat.lathe([tuple(p) for p in P], "gloss", WHITE, 72)
    # Plates and rivets on it.
    for k in range(12):
        a = 2 * PI * k / 12
        trim.pipe([((rr + .003) * math.cos(a), (rr + .003) * math.sin(a), z + .004) for rr, z in P[34:58:2]], .007, "steel", "#6d757d", 5)
        for rr, z in (P[37], P[52]):
            trim.ball((rr * math.cos(a + .10), rr * math.sin(a + .10), z + .004), .016, "steel", CHROME, 8, 6)
    trim.pipe([(1.905 * math.cos(t), 1.905 * math.sin(t), .84) for t in np.linspace(0, 2 * PI, 73)[:-1]], .038, "steel", CHROME, 12, loop=True)
    # The ring of lamps under the edge goes round.
    v = r.part("Lampen", at=(0, 0, .70), move="spin", axis=(0, 0, 1), amount=1.1, rate=7.)
    for k in range(16):
        a = 2 * PI * k / 16
        c = (1.62 * math.cos(a), 1.62 * math.sin(a), .655)
        d = (math.cos(a) * .5, math.sin(a) * .5, -.86)
        w = Part()
        w.lathe([(.095, -.02), (.105, .012), (.085, .022)], "steel", CHROME, 20)
        w.lathe([(.082, .018), (.06, .05), (.002, .065)], "glow", BULBS[k % len(BULBS)], 20)
        v.put(w, (c,), R=aim(d))
    # The bottom: a round lens where the ray comes from.
    trim.lathe([(.60, .43), (.58, .34), (.50, .30), (.46, .33)], "steel", "#8d949b", 44)
    trim.lathe([(.47, .335), (.30, .305), (.002, .295)], "glow", "#8dffcf", 40)
    # Three legs with round feet.
    for k in range(3):
        a = 2 * PI * k / 3 + PI
        u = np.array([math.cos(a), math.sin(a), 0])
        trim.pipe([u * .95 + [0, 0, .50], u * 1.32 + [0, 0, .08]], .035, "steel", CHROME, 12)
        coil(trim, u * 1.02 + [0, 0, .42], u * 1.27 + [0, 0, .14], .052, .010, 6, "gloss", RED)
        dome(trim, tuple(u * 1.35 + [0, 0, .038]), (.14, .14, .038), "rubber", INK, seg=24, rows=10)
    # The cockpit: a round tub, a dome over it.
    trim.lathe([(.80, 1.20), (.82, 1.235), (.79, 1.26), (.74, 1.25), (.72, 1.15), (.70, .74), (.002, .72)][::-1], "gloss", "#3b2a63", 52, two=True) if "two" in Part.lathe.__code__.co_varnames else trim.lathe([(.80, 1.20), (.82, 1.235), (.79, 1.26), (.74, 1.25), (.72, 1.15), (.70, .74), (.002, .72)], "gloss", "#3b2a63", 52)
    r.part("Koepel", clear=True).lathe([(.78, 1.245), (.79, 1.40), (.73, 1.64), (.58, 1.85), (.34, 2.00), (.002, 2.05)], "glass", "#b9ffe6", 44)
    trim.ball((0, 0, 2.10), .05, "glow", "#ff5f8f", 16, 10)
    trim.pipe([(0, 0, 2.04), (0, 0, 2.09)], .012, "steel", CHROME, 8)
    seatchair(trim, -.22, 0, 1.00, .50, .46, .58, 14, "#7bdc4b", "#ffffff", head=False)
    trim.lathe([(.16, 0), (.12, .06), (.10, .22)], "steel", CHROME, 20, at=(-.22, 0, .72))
    # A desk full of buttons that mean nothing and light up.
    G = np.array([[(rr * math.cos(a), rr * math.sin(a), h) for rr, h in ((.70, 1.16), (.68, 1.20), (.50, 1.12), (.49, 1.06), (.52, .80))] for a in np.linspace(-1.05, 1.05, 22)])
    trim.sheet(G, "gloss", "#23263a", two=True)
    for k in range(13):
        a = -.90 + .15 * k
        for j, rr in enumerate((.555, .625)):
            if abs(a) < .2 and j == 0:
                continue
            trim.ball((rr * math.cos(a), rr * math.sin(a), 1.148 + .031 * j), .020, "glow", BULBS[(k * 3 + j) % len(BULBS)], 10, 6)
    for s in (-1, 1):
        k_ = r.part("Hendel" + "LR"[s > 0], at=(.40, s * .30, 1.06), move="steer", axis=(1, 0, 0), amount=-.35)
        k_.pipe([(.44, s * .30, 1.06), (.37, s * .27, 1.22)], .012, "steel", CHROME, 8)
        k_.ball((.366, s * .268, 1.235), .034, "gloss", ("#ff5f8f", "#ffd23f")[s > 0], 16, 10)
        glowdot(trim, (-1.88, s * .30, .86), (-1, s * .15, 0), .03, "#ff2a1c")
        lamp(trim, (1.84, s * .40, .74), (1, s * .2, -.2), .05, "#fff6d8", CHROME)
        # A little green friend to look out on either side: antennae on the rim.
        trim.pipe(cr([(-.55, s * 1.05, 1.13), (-.62, s * 1.12, 1.38), (-.72, s * 1.20, 1.52)], 9), .010, "steel", CHROME, 6)
        trim.ball((-.725, s * 1.205, 1.54), .045, "glow", ("#5fffe0", "#ffd23f")[s > 0], 14, 8)
    # On the edge stands a visitor from space.
    c = np.array([-.95, .62, 1.12])
    limb(trim, [c, c + [0, 0, .14], c + [0, 0, .24]], [.075, .085, .05], "gloss", "#7bdc4b", 18, 10)
    dome(trim, tuple(c + [0, 0, .36]), (.13, .14, .12), "gloss", "#7bdc4b", seg=24, rows=14)
    for s in (-1, 1):
        dome(trim, tuple(c + [.105, s * .055, .375]), (.030, .038, .045), "rubber", INK, seg=14, rows=8)
        trim.ball(tuple(c + [.128, s * .055 + .010, .392]), .010, "gloss", WHITE_, 8, 6)
        trim.pipe(cr([c + [0, s * .05, .46], c + [.01, s * .08, .55], c + [.03, s * .11, .60]], 7), .008, "gloss", "#7bdc4b", 6)
        trim.ball(tuple(c + [.03, s * .11, .605]), .020, "glow", "#ff5f8f", 10, 6)
        limb(trim, [c + [0, s * .07, .20], c + [.04, s * .15, .20 + (.10 if s > 0 else -.04)], c + [.06, s * .19, .30 if s > 0 else .10]], [.024, .020, .024], "gloss", "#7bdc4b", 10, 8)
    trim.pipe(cr([c + [.122, -.04, .315], c + [.130, 0, .300], c + [.122, .04, .315]], 7), .006, "rubber", INK, 5)
    r.seat(-.20, 0, 1.00, 14, False)
    r.grasp("Levers", .366, 0, 1.235, .268, 0, .42, .10, .74, .5)
    r.guest(-1.25, 0, 1.08, 0, "Sits")
    r.dog(1.25, 0, 1.08, 0, "Seat")


ALL = [("Gyrocopter", 0xf9c80e), ("Stuntjet", 0xd00000), ("Luchtschip", 0xf4f1de), ("Jetpack", 0xff3b30), ("Drone", 0x15171a), ("Schotel", 0xb8c4d0)]
