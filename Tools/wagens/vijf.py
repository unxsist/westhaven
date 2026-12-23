"""The fifth set: an airboat, a tug, a dragon ship, a surfboard and two that hang on the wind. Boats float with the water at z = -.13."""
from basis import *
from een import aerofoil, wing
from twee import GOLD
from drie import BULBS, rounded_path, cushion
from vier import RAINBOW, sail_


def blades(p, c, axis, n, r0, r1, wide, col, tip=None, mat="gloss", twist=1.15, thick=.10):
    """A propeller round `axis` at c."""
    q = Part()
    for k in range(n):
        a = 2 * PI * k / n
        rows = []
        for t in np.linspace(r0, r1, 12):
            u = (t - r0) / (r1 - r0)
            w = wide * (.55 + .75 * math.sin(PI * min(1, .12 + .80 * u)))
            tw = twist * (1 - .72 * u)
            e = oval(w / 2, w * thick * (1 - .6 * u), 2.2, 14)
            P = np.column_stack([e[:, 0] * math.cos(tw) - e[:, 1] * math.sin(tw), np.full(14, t), e[:, 0] * math.sin(tw) + e[:, 1] * math.cos(tw)])
            rows.append(np.column_stack([P[:, 0] * math.cos(a) - P[:, 1] * math.sin(a), P[:, 0] * math.sin(a) + P[:, 1] * math.cos(a), P[:, 2]]))
        skin(q, rows, mat, col, True, (lambda m, r1=r1: tip if math.hypot(m[0], m[1]) > r1 * .84 else None) if tip else None)
    p.put(q, (c,), R=aim(axis))


def eye(p, c, way, k=1., iris="#ffd23f", slit=False):
    q = Part()
    q.lathe([(.100 * k, -.02 * k), (.105 * k, .02 * k), (.085 * k, .055 * k), (.050 * k, .078 * k), (.002, .086 * k)], "gloss", WHITE_, 28)
    q.lathe([(.060 * k, .068 * k), (.050 * k, .083 * k), (.002, .092 * k)], "gloss", iris, 24)
    if slit:
        q.box(-.012 * k, .012 * k, -.045 * k, .045 * k, .080 * k, .097 * k, "rubber", INK, .006 * k)
    else:
        q.lathe([(.034 * k, .082 * k), (.028 * k, .094 * k), (.002, .098 * k)], "rubber", INK, 18)
    q.ball((.022 * k, .026 * k, .095 * k), .011 * k, "gloss", WHITE_, 8, 6)
    p.put(q, (c,), R=aim(way))


def ringbuoy(p, c, way, r=.26, w=.065):
    q = Part()
    for k in range(8):
        a = np.linspace(0, PI / 4, 7) + k * PI / 4
        q.pipe([(r * math.cos(t), r * math.sin(t), 0) for t in a], w, "gloss", RED if k % 2 else WHITE_, 12, caps=False)
    p.put(q, (c,), R=aim(way))


def Moerasboot(r):
    """An airboat: it slides over water, reed and mud, blown along by a propeller as high as a man. Its nose is a crocodile."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    ALU, W = "#c3cad0", 1.02
    low = [(-2.28, -.16), (-2.34, .10), (-2.34, .16), (1.62, .16), (2.34, .40), (2.36, .32), (1.95, .04), (1.45, -.14), (.9, -.20), (-1.9, -.20)]
    solid(coat, low, -W, W, .04)
    trim.box(-2.26, 1.55, -W + .05, W - .05, .158, .172, "rubber", "#3a3f45", .003)
    for s in (-1, 1):
        solid(coat, [(-2.34, .08), (-2.36, .46), (1.30, .50), (2.20, .66), (2.42, .58), (2.34, .34), (1.62, .10)], *sorted((s * W, s * (W + .07))), .03)
        trim.pipe(cr([(-2.36, s * (W + .035), .47), (0, s * (W + .035), .50), (1.30, s * (W + .035), .515), (2.20, s * (W + .035), .675), (2.42, s * (W + .02), .60)], 26), .035, "steel", ALU, 10)
        # Teeth along the jaw, and an eye on top.
        for k in range(7):
            x = 1.10 + .19 * k
            z = .40 + .16 * max(0, x - 1.3) * .62
            solid(trim, [(x - .070, z + .02), (x, z - .15), (x + .070, z + .02)], *sorted((s * (W + .068), s * (W + .10))), .010, "gloss", WHITE_)
        dome(coat, (1.62, s * .66, .56), (.21, .17, .19), "gloss", WHITE, seg=26, rows=16)
        eye(trim, (1.70, s * .74, .66), (.72, s * .55, .40), 1.35, "#ffd23f", True)
        dome(trim, (2.16, s * .24, .56), (.055, .045, .04), "rubber", INK, seg=14, rows=8)
        for k in range(5):
            solid(coat, [(-.055, 0), (0, .12), (.055, 0)], -.02, .02, .008, shape=lambda P, k=k, s=s: P + [.95 - .42 * k, s * (W + .02), .49])
        glowdot(trim, (-2.365, s * .80, .33), (-1, 0, 0), .045, "#ff2a1c")
        lamp(trim, (2.20, s * .62, .78), (1, 0, -.05), .085, "#fff6d8", CHROME, shell=INK)
        trim.pipe([(2.20, s * .62, .62), (2.18, s * .62, .72)], .016, "steel", CHROME, 8)
    solid(coat, [(1.50, .16), (1.58, .44), (2.30, .62), (2.36, .34), (1.9, .10)], -W, W, .04)
    # The cage: two hoops, rings and spokes of wire.
    c = np.array([-1.62, 0, 1.36])
    R1 = 1.04
    hoop = lambda x, rr, n=65: [(x, rr * math.cos(t), c[2] + rr * math.sin(t)) for t in np.linspace(0, 2 * PI, n)[:-1]]
    for x, th in ((-1.34, .026), (-1.92, .032)):
        trim.pipe(hoop(x, R1), th, "gloss", "#ffd23f", 10, loop=True)
    for rr in (.28, .52, .78):
        trim.pipe(hoop(-1.34 + .10 * (1 - rr / R1) + .02, rr, 41), .007, "steel", CHROME, 6, loop=True)
        trim.pipe(hoop(-1.94, rr, 41), .007, "steel", CHROME, 6, loop=True)
    for k in range(24):
        a = 2 * PI * k / 24
        y, z = math.cos(a), math.sin(a)
        trim.pipe([(-1.34, R1 * y, c[2] + R1 * z), (-1.92, R1 * y, c[2] + R1 * z)], .009, "steel", CHROME, 6)
        trim.pipe([(-1.23, .12 * y, c[2] + .12 * z), (-1.32, .78 * y, c[2] + .78 * z), (-1.34, R1 * y, c[2] + R1 * z)], .006, "steel", CHROME, 5)
        trim.pipe([(-1.95, .12 * y, c[2] + .12 * z), (-1.92, R1 * y, c[2] + R1 * z)], .006, "steel", CHROME, 5)
    v = r.part("Schroef", at=tuple(c), move="spin", axis=(1, 0, 0), amount=5., rate=34.)
    blades(v, c, (1, 0, 0), 4, .08, .96, .20, "#d8262c", "#ffffff")
    q = Part()
    q.lathe([(.12, -.08), (.12, .06), (.09, .12), (.002, .16)], "steel", CHROME, 26)
    v.put(q, (c,), R=FW)
    for s in (-1, 1):
        trim.pipe([(-1.34, s * .62, .54), (-1.34, s * .74, .17)], .03, "gloss", "#ffd23f", 10)
        trim.pipe([(-1.92, s * .62, .54), (-1.92, s * .74, .17)], .03, "gloss", "#ffd23f", 10)
    # The engine in front of it.
    solid(trim, [(-1.18, .92), (-1.18, 1.56), (-.66, 1.56), (-.66, .92)], -.20, .20, .04, "steel", "#8b9299")
    for s in (-1, 1):
        d = np.array([0, s * .72, .70])
        for x in (-1.08, -.92, -.76):
            fins(trim, np.array([x, s * .16, 1.42]), d, .075, .24, 6, "#aeb4ba", "#4a4f55")
        solid(trim, [(-1.16, 0), (-1.16, .07), (-.68, .07), (-.68, 0)], -.075, .075, .02, "gloss", RED, shape=lambda P, s=s: np.column_stack([P[:, 0], s * (.36 + .70 * P[:, 2] + .70 * P[:, 1]), 1.62 + .70 * P[:, 2] - .70 * P[:, 1]]))
        for x in (-1.08, -.92, -.76):
            trim.pipe(cr([(x, s * .34, 1.44), (x, s * .52, 1.42), (x - .04, s * .56, 1.24), (-1.12, s * .56, .98)], 12), .028, "steel", GOLD, 10)
        trim.pipe([(-.70, s * .56, .98), (-1.22, s * .56, .98), (-1.30, s * .62, .95)], .045, "steel", CHROME, 14)
    trim.lathe([(.17, 0), (.18, .02), (.18, .10), (.15, .12), (.002, .12)], "steel", CHROME, 28, at=(-.92, 0, 1.62))
    trim.pipe([(-.92, 0, .92), (-.92, 0, .20)], .10, "steel", STEEL, 14)
    # Two rudders behind it.
    for s in (-1, 1):
        q = r.part("Roer" + "LR"[s > 0], at=(-2.06, s * .44, 1.36), move="steer", axis=(0, 0, 1), amount=-.9, coat=True)
        solid(q, [(-2.02, .52), (-2.02, 2.22), (-2.10, 2.30), (-2.46, 2.18), (-2.50, 2.08), (-2.50, .72), (-2.44, .60)], s * .44 - .018, s * .44 + .018, .012)
        t = r.part("RoerSter" + "LR"[s > 0], at=(-2.06, s * .44, 1.36), move="steer", axis=(0, 0, 1), amount=-.9)
        for d in (-1, 1):
            badge(t, star(.17), (-2.26, s * .44 + d * .019, 1.62), (0, d, 0), .005, "gloss", SUN)
        t.pipe([(-2.05, s * .44, .46), (-2.05, s * .44, 2.34)], .016, "steel", CHROME, 8)
    for z in (.46, 2.33):
        trim.pipe([(-1.92, -.44, z if z < 1 else 2.28), (-2.05, -.44, z), (-2.05, .44, z), (-1.92, .44, z if z < 1 else 2.28)], .016, "steel", CHROME, 8)
    # He sits high, so that he can look over the reed; a bench in front of him.
    for s in (-1, 1):
        trim.pipe([(-.62, s * .27, .17), (-.42, s * .24, 1.02)], .022, "gloss", "#ffd23f", 10)
        trim.pipe([(.30, s * .30, .17), (-.02, s * .24, 1.02)], .022, "gloss", "#ffd23f", 10)
        trim.pipe([(-.52, s * .25, .60), (.14, s * .27, .60)], .016, "gloss", "#ffd23f", 8)
        trim.pipe(cr([(-.36, s * .27, 1.14), (-.30, s * .30, 1.34), (.02, s * .30, 1.34), (.06, s * .27, 1.18)], 12), .014, "steel", CHROME, 8)
    trim.box(.18, .50, -.30, .30, .54, .565, "steel", ALU, .006)
    seatchair(trim, -.22, 0, 1.12, .50, .46, .54, 8, INK, SUN, head=False)
    for s in (-1, 1):
        q = r.part("Hendel" + "LR"[s > 0], at=(.34, s * .24, .60), move="steer", axis=(0, 1, 0), amount=.35 * s)
        q.pipe([(.34, s * .24, .60), (.26, s * .22, 1.36)], .014, "steel", CHROME, 8)
        q.ball((.255, s * .22, 1.38), .032, "gloss", RED, 14, 10)
    pad(trim, .62, 1.06, -.80, .80, .52, .60, .035, "fabric", INK)
    pad(trim, .56, .64, -.80, .80, .60, 1.0, .03, "fabric", INK, shape=lambda P: np.column_stack([P[:, 0] - .12 * (P[:, 2] - .6), P[:, 1], P[:, 2]]))
    solid(trim, [(.62, .17), (.62, .53), (1.04, .53), (1.04, .17)], -.76, .76, .02, "gloss", "#ffd23f")
    # Reed that it took along, and a frog that rides with him.
    for k in range(9):
        a = .5 + .12 * k
        trim.pipe(cr([(-2.0 + .05 * k, .86, .18), (-2.02 + .04 * k, .88 + .02 * math.sin(k), .50 + .03 * k), (-2.1 + .03 * k, .92, .76 + .05 * k)], 7), .007, "gloss", "#6cae3c", 5)
        if k % 3 == 0:
            trim.cyl((-2.1 + .03 * k, .92, .74 + .05 * k), (-2.12 + .03 * k, .925, .88 + .05 * k), .020, "fabric", "#7a4a22", 8)
    dome(trim, (1.94, 0, .60), (.12, .11, .075), "gloss", "#7ed957", seg=22, rows=12)
    for s in (-1, 1):
        dome(trim, (1.99, s * .055, .675), (.035, .032, .035), "gloss", "#7ed957", seg=14, rows=8)
        dome(trim, (2.015, s * .060, .685), (.017, .016, .020), "rubber", INK, seg=10, rows=6)
        limb(trim, [(1.88, s * .08, .57), (1.84, s * .15, .60), (1.95, s * .15, .555)], [.035, .030, .012], "gloss", "#7ed957", 10, 8)
    trim.pipe(cr([(2.045, -.06, .605), (2.06, 0, .590), (2.045, .06, .605)], 7), .005, "rubber", INK, 5)
    r.wheels(Part(), [(1.3, -.85, .25), (1.3, .85, .25), (-1.3, -.85, .25), (-1.3, .85, .25)], "Geen")
    r.seat(-.20, 0, 1.12, 8, True)
    r.grasp("Levers", .255, 0, 1.38, .22, 0, .44, .10, .58, .5)
    r.guest(.84, -.38, .60, 6)
    r.guest(.84, .38, .60, 6)
    r.dog(1.34, .0, .18)


def Sleepboot(r):
    """A fat little tug with tyres round its belly, a red funnel and two water cannons on the roof."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    WH, OK_ = "#f7f3e8", "#d98a2b"
    T = [(-4.05, 1.05, -.20, 1.02, 7, 2.6), (-3.7, 1.42, -.70, 1.02, 7, 2.6), (-2.2, 1.70, -1.05, 1.02, 7, 2.4), (0, 1.76, -1.15, 1.10, 7, 2.3), (1.8, 1.60, -1.05, 1.28, 6, 2.1), (3.0, 1.15, -.80, 1.52, 5, 1.9), (3.75, .58, -.35, 1.74, 4, 1.8), (4.02, .12, .30, 1.84, 3, 1.7)]
    at_ = lambda x: lerp([x], T)[0]
    hull(coat, np.linspace(-4.05, 4.02, 60), T, n=56)
    # The deck of planks, a raised edge all round it, a belt of black rubber.
    deck = np.array([[(x, u * at_(x)[0] * .93, at_(x)[2] + .006) for u in np.linspace(-1, 1, 9)] for x in np.linspace(-3.98, 3.86, 40)])
    trim.sheet(deck, "teak", "#c98f4e")
    for s in (-1, 1):
        L = np.array([(x, s * at_(x)[0] * .985, at_(x)[2]) for x in np.linspace(-4.0, 3.98, 46)])
        G = np.array([[(x, y * k, z + h) for k, h in ((1.0, -.10), (1.012, .30), (1.0, .34), (.965, .33), (.955, .0))] for x, y, z in L])
        coat.sheet(G, "gloss", WHITE, two=True)
        trim.pipe(L + [0, 0, .345], .045, "wood", OK_, 10)
        for z0, th in ((.72, .10),):
            M = np.array([(x, s * (at_(x)[0] + .02), .72 + .42 * max(0, (x - .5) / 3.5) ** 1.8) for x in np.linspace(-3.95, 3.9, 46)])
            trim.pipe(M, th, "rubber", INK, 12)
        B2 = np.array([[(x, s * (at_(x)[0] * (1 - (abs((z - (at_(x)[1] + at_(x)[2]) / 2) / ((at_(x)[2] - at_(x)[1]) / 2)) ** at_(x)[4]) * .5) + .012), z) for z in (-.16, -.02)] for x in np.linspace(-3.9, 3.7, 44)])
        trim.sheet(B2, "gloss", WHITE_, two=True)
        for k, x in enumerate((-3.0, -1.8, -.6, .6, 1.8, 2.75)):
            w = at_(x)[0]
            nrm = np.array([-(at_(x + .1)[0] - at_(x - .1)[0]) / .2, 1.])
            q = Part()
            tyre(q, .34, .20, .19, "slick", SOOT)
            y = s * (w + .16)
            yaw = -math.atan2(nrm[0], 1.) * s
            q2 = Part()
            q2.put(q, ((0, 0, 0),))
            trim.put(q2, ((x, y, .52 + .16 * max(0, x) / 2),), R=rotz(yaw))
            trim.pipe([(x, y, .80 + .16 * max(0, x) / 2), (x, s * w * .985, at_(x)[2] + .30)], .014, "fabric", "#e8d9b0", 6)
        ringbuoy(trim, (.70, s * 1.115, 1.78), (0, s, 0), .24, .055)
        glowdot(trim, (-4.06, s * .72, .66), (-1, 0, 0), .07, "#ff2a1c")
        lamp(trim, (2.24, s * .72, 4.12), (1, 0, -.12), .11, "#fff6d8", CHROME, shell=INK)
    # Its moustache of rope.
    for z, th in ((1.40, .15), (1.10, .12)):
        L = cr([(3.30, -1.02, z - .06), (3.86, -.62, z), (4.14, 0, z + .03), (3.86, .62, z), (3.30, 1.02, z - .06)], 26)
        trim.pipe(L, th, "fabric", "#c9b27a", 14)
        for k in range(2, 24, 2):
            d = L[k + 1] - L[k - 1]
            d /= np.linalg.norm(d)
            a, b = np.cross(d, [0, 0, 1.]), np.array([0, 0, 1.])
            trim.pipe([L[k] + (a * math.cos(t) + b * math.sin(t)) * (th + .008) for t in np.linspace(0, 2 * PI, 15)[:-1]], .012, "fabric", "#8a743e", 5, loop=True)
    # The deck house, with round windows, a door and two smiling lines.
    z0 = 1.02
    house = [(z0, 2.05, -1.55, 1.08, .55, .20), (2.20, 2.0, -1.55, 1.08, .55, .20)]
    cabin(trim, trim, glass, house, (z0 + .2, z0 + .3), col=WH, inner=WH)
    lid(trim, (2.20, 2.06, -1.62, 1.14, .55, .22), over=.05, k=(1., 1., .985), dz=(0., .05, .07), col=OK_)
    for s in (-1, 1):
        for x in (1.05, -.05, -.85):
            q = Part()
            q.lathe([(.17, .0), (.20, .01), (.20, .035), (.165, .045), (.15, .02)], "steel", GOLD, 30)
            q.lathe([(.155, .012), (.002, .014)][::-1], "glow", "#ffe9a8", 30)
            if x != -.05 or s < 0:
                trim.put(q, ((x if x != 1.05 else 1.18, s * 1.082, 1.62 if x < 1 else 1.86),), R=AX * np.array([[1, 1, 1], [s, s, s], [1, 1, 1]])) if x < 1 else None
        solid(trim, [(-.32, z0 + .02), (-.32, 2.02), (.22, 2.02), (.22, z0 + .02)], *sorted((s * 1.075, s * 1.10)), .02, "wood", OK_)
        trim.ball((.14, s * 1.12, 1.50), .025, "steel", GOLD, 10, 6)
        # Rails up to the wheelhouse.
        trim.pipe(rounded_path([(-1.50, s * 1.06, 2.28), (-1.50, s * 1.06, 2.78), (.10, s * 1.06, 2.78)], .08), .018, "steel", WHITE_, 8)
        for x in (-.95, -.40):
            trim.cyl((x, s * 1.06, 2.28), (x, s * 1.06, 2.78), .013, "steel", WHITE_, 8)
    # The wheelhouse: glass all round, he looks over the bow.
    LV = [(2.26, 1.94, .02, .90, .34, .14), (2.86, 1.98, .02, .92, .34, .14), (2.92, 1.99, .02, .92, .34, .14), (3.80, 2.11, .0, .92, .34, .14), (3.88, 2.11, .0, .92, .34, .14)]
    cabin(coat, trim, glass, LV, (2.92, 3.78), side=((.26, .82), (.94, 1.54)), front=((-.70, -.235), (-.195, .195), (.235, .70)), back=((-.55, .55),), thick=.05, inner=OK_, sealr=.016)
    lid(trim, (3.88, 2.17, -.06, .96, .36, .16), over=.08, k=(1., 1., .95, .84), dz=(0., .06, .11, .14), col=WH)
    trim.box(.06, 1.90, -.85, .85, 2.285, 2.31, "wood", "#a9713a", .004)
    solid(trim, [(1.62, 2.30), (1.54, 2.78), (1.64, 2.88), (1.92, 2.87), (1.93, 2.30)], -.78, .78, .03, "wood", "#7a3f1c")
    for y, rr, a in ((-.42, .07, .5), (.42, .07, -.4), (-.24, .045, .9), (.24, .045, .1)):
        gauge(trim, (1.556, y, 2.62), (-.985, 0, -.16), rr, a, col=GOLD)
    for s in (-1, 1):
        # A brass telegraph on either side.
        trim.cyl((1.42, s * .60, 2.30), (1.42, s * .60, 2.92), .035, "steel", GOLD, 14)
        q = Part()
        q.lathe([(.11, -.05), (.12, 0), (.11, .05), (.002, .055)], "steel", GOLD, 26)
        q.lathe([(.09, .056), (.002, .058)][::-1], "glow", "#fff3d6", 26)
        trim.put(q, ((1.42, s * .60, 2.98),), R=aim((-1, 0, .3)))
    w = r.part("Stuur", at=(1.40, 0, 2.86), move="steer", axis=(-1, 0, .12), amount=2.6)
    steering(w, .30, .020, "#7a3f1c", 8, GOLD, .12, "wood", (1.40, 0, 2.86))
    for k in range(8):
        a = 2 * PI * k / 8
        d = np.array([.12 * math.cos(a) * 0, math.sin(a), math.cos(a)])
        w.cyl(np.array([1.40, 0, 2.86]) + d * .30, np.array([1.40, 0, 2.86]) + d * .39, .016, "wood", "#7a3f1c", 8, r2=.022)
    trim.pipe([(1.44, 0, 2.86), (1.60, 0, 2.84)], .035, "steel", GOLD, 12)
    trim.lathe([(.18, 0), (.18, .03), (.05, .06), (.05, .40), (.15, .46)], "steel", GOLD, 22, at=(.86, 0, 2.24))
    seatchair(trim, .86, 0, 2.72, .50, .46, .54, 6, "#7a1f1f", GOLD, head=False)
    # The cannons: a red barrel on a turntable, one on each side of the roof.
    for s in (-1, 1):
        b = np.array([.95, s * .62, 4.02])
        trim.lathe([(.14, 0), (.14, .04), (.07, .08), (.07, .16)], "steel", STEEL, 20, at=tuple(b))
        d = np.array([.62, s * .52, .45])
        d /= np.linalg.norm(d)
        e = b + [0, 0, .20]
        trim.cyl(e - d * .22, e + d * .50, .055, "gloss", RED, 18)
        trim.cyl(e + d * .48, e + d * .62, .050, "steel", GOLD, 18, r2=.032)
        trim.cyl(e - d * .26, e - d * .20, .075, "steel", CHROME, 18)
        q = Part()
        q.pipe([(.13 * math.cos(t), .13 * math.sin(t), 0) for t in np.linspace(0, 2 * PI, 19)[:-1]], .012, "gloss", SUN, 6, loop=True)
        q.pipe([(-.13, 0, 0), (.13, 0, 0)], .010, "gloss", SUN, 6)
        trim.put(q, (e - d * .30,), R=aim(d))
    # The funnel leans back a little, with a golden band and a star.
    skin(coat, [np.column_stack([-.62 - .12 * (z - 2.2) + o[:, 0], o[:, 1], np.full(36, z)]) for z, k in ((2.22, 1.06), (2.5, 1.), (4.72, .96)) for o in [oval(.42 * k, .33 * k, 2.2, 36)]], hard=50)
    for z0_, z1_, c, k in ((3.70, 4.10, SUN, 1.0), (4.60, 4.86, INK, 1.0)):
        skin(trim, [np.column_stack([-.62 - .12 * (z - 2.2) + o[:, 0], o[:, 1], np.full(36, z)]) for z, kk in ((z0_, 1.), (z0_ + .02, 1.03), (z1_ - .02, 1.03), (z1_, 1.)) for o in [oval(.42 * kk, .33 * kk, 2.2, 36)]], "gloss", c, hard=50)
    for s in (-1, 1):
        badge(trim, star(.14), (-.62 - .12 * 1.7, s * .345, 3.90), (0, s, 0), .010, "gloss", RED)
    # Mast, flag, winch with a hook, a coil of rope, bollards.
    trim.cyl((.30, 0, 4.00), (.30, 0, 5.55), .035, "wood", OK_, 12)
    trim.pipe([(.30, -.55, 4.95), (.30, .55, 4.95)], .02, "wood", OK_, 8)
    for y, c in ((-.5, "#ff2a1c"), (.5, "#3adf6a"), (0, "#ffffff")):
        glowdot(trim, (.33, y, 4.97 if y else 5.30), (1, 0, 0), .05, c, mat="glow")
    flag(trim, (.30, 0, 5.52), .75, .45, pattern=lambda u, v: (RED, "#ffffff", "#1f4fb0")[min(2, int(v * 3))])
    solid(trim, [(-2.75, 1.03), (-2.70, 1.46), (-2.25, 1.46), (-2.15, 1.03)], -.50, .50, .03, "gloss", SUN)
    trim.cyl((-2.48, -.42, 1.62), (-2.48, .42, 1.62), .20, "fabric", "#c9b27a", 26)
    for s in (-1, 1):
        trim.cyl((-2.48, s * .42, 1.62), (-2.48, s * .47, 1.62), .30, "gloss", RED, 28)
        for x in (-3.4, 2.9):
            z = at_(x)[2]
            trim.cyl((x, s * .62, z), (x, s * .62, z + .24), .06, "gloss", INK, 14)
            trim.cyl((x, s * .62, z + .24), (x, s * .62, z + .28), .09, "gloss", INK, 14)
    trim.pipe(cr([(-2.70, 0, 1.66), (-3.3, 0, 1.50), (-3.9, 0, 1.44), (-4.12, 0, 1.30)], 14), .03, "fabric", "#e8d9b0", 8)
    trim.pipe(cr([(-4.12, 0, 1.30), (-4.20, 0, 1.12), (-4.34, 0, 1.10), (-4.36, 0, 1.26)], 10), .03, "steel", CHROME, 10)
    for k in range(5):
        trim.pipe([(2.72 + (.30 - .03 * k) * math.cos(t), (.30 - .03 * k) * math.sin(t), 1.46 + .05 * k + .03) for t in np.linspace(0, 2 * PI, 25)[:-1]], .03, "fabric", "#c9b27a", 8, loop=True)
    r.seat(.88, 0, 2.72, 6, True)
    r.grasp("Wheel", 1.40, 0, 2.86, .30, 7, .48, .14, 2.31)
    r.guest(-1.05, .55, 2.28, 0, "Stands")
    r.dog(-1.95, -.6, 1.04)


def Vikingschip(r):
    """A dragon ship with shields, twelve oars and a sail in stripes. Its dragon laughs."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    OAK, DARK_ = "#a8683a", "#5c3418"
    T = [(-6.2, .02, .30, 1.62, 2, 1.6), (-5.6, .46, -.10, 1.32, 5, 1.8), (-4.4, 1.05, -.50, 1.00, 7, 2), (-2.4, 1.52, -.72, .84, 8, 2.1), (0, 1.66, -.80, .80, 8, 2.2), (2.4, 1.52, -.72, .84, 8, 2.1), (4.4, 1.05, -.50, 1.00, 7, 2), (5.6, .46, -.10, 1.34, 5, 1.8), (6.2, .02, .30, 1.66, 2, 1.6)]
    at_ = lambda x: lerp([x], T)[0]
    half = lambda x: max(.05, at_(x)[0] - .17)
    edge = carve(trim, trim, np.linspace(-6.2, 6.2, 84), T, -5.0, 5.0, half, .10, col=OAK, inner="#8a5230", inmat="wood", mat="wood", n=48, power=7)
    # Planks that lie over each other, with nails; the top strake wears the paint.
    for s in (-1, 1):
        def side(x, z):
            w, lo, hi, p1, p2 = at_(x)
            u = min(.999, abs((z - (lo + hi) / 2) / ((hi - lo) / 2)))
            return w * (1 - u ** (p2 if z < (lo + hi) / 2 else p1)) ** (1 / (p2 if z < (lo + hi) / 2 else p1))
        for k in range(6):
            L = []
            for x in np.linspace(-5.9, 5.9, 60):
                w, lo, hi, p1, p2 = at_(x)
                z = lo + (hi - lo) * (.18 + .135 * k)
                L.append((x, s * (side(x, z) + .012), z))
            trim.pipe(L, .020, "wood", DARK_, 6)
        G = np.array([[(x, s * (side(x, z) + .016), z) for z in np.linspace(at_(x)[1] + (at_(x)[2] - at_(x)[1]) * .86, at_(x)[2] - .02, 3)] for x in np.linspace(-5.9, 5.9, 60)])
        coat.sheet(G, "gloss", WHITE, two=True)
        L = np.array([(x, s * (at_(x)[0] - .04), at_(x)[2] + .02) for x in np.linspace(-6.0, 6.0, 60)])
        trim.pipe(L, .055, "wood", DARK_, 10)
        # Round shields, each with its own colours.
        for k in range(9):
            x = -3.5 + .875 * k
            a, b = (("#d8262c", "#ffd23f"), ("#1f6fd0", "#ffffff"), ("#36b24a", "#ffd23f"), ("#ffd23f", "#d8262c"), ("#ffffff", "#1f6fd0"))[k % 5]
            q = Part()
            for i in range(8):
                t = np.linspace(0, PI / 4, 5) + i * PI / 4
                q.sheet(np.array([[(rr * math.cos(u), rr * math.sin(u), .03 + .05 * (1 - (rr / .36) ** 2)) for u in t] for rr in (.002, .18, .34)]), "gloss", a if i % 2 else b, two=True)
            q.lathe([(.34, .0), (.37, .02), (.37, .05), (.33, .05)], "steel", GOLD, 32)
            q.lathe([(.12, .07), (.11, .11), (.06, .15), (.002, .165)], "steel", GOLD, 22)
            trim.put(q, ((x, s * (at_(x)[0] + .03), at_(x)[2] - .12),), R=aim((0, s, .12)))
    # The oars: one long stroke, all together, in the time of the drum.
    for s in (-1, 1):
        more = [(1.35 * k, 0, 0, 0.) for k in range(1, 5)]
        o = r.part("Riem" + "LR"[s > 0], at=(-2.75, s * 1.50, .92), move="sway", axis=(-.28 * s, 0, 1), amount=.42 * s, rate=6.61, more=more)
        A, B = np.array([-2.75, s * .72, 1.16]), np.array([-2.75, s * 3.35, .05])
        o.pipe([A, B], .032, "wood", "#d9a566", 10)
        d = (B - A) / np.linalg.norm(B - A)
        rows = [np.column_stack([B[0] + e[:, 0], np.full(14, 0.) + B[1] + d[1] * t + e[:, 1] * d[2] * 0, B[2] + d[2] * t + e[:, 1]]) for t, w in ((-.10, .035), (.10, .09), (.55, .10), (.62, .07)) for e in [oval(w, .014, 2.6, 14)]]
        skin(o, rows, "gloss", RED)
    # Benches, chests, a drum.
    for x in np.linspace(-2.6, 2.9, 5):
        w = half(x)
        solid(trim, [(x - .14, .46), (x - .14, .52), (x + .14, .52), (x + .14, .46)], -w, w, .012, "wood", OAK)
    trim.lathe([(.36, 0), (.42, .10), (.42, .46), (.36, .56)], "gloss", RED, 36, at=(-3.45, .0, .10))
    trim.lathe([(.375, .55), (.002, .56)][::-1], "fabric", "#fff3d6", 36, at=(-3.45, 0, .10))
    for z in (.10, .53):
        trim.pipe([(-3.45 + .40 * math.cos(t), .40 * math.sin(t), .10 + z) for t in np.linspace(0, 2 * PI, 33)[:-1]], .022, "steel", GOLD, 8, loop=True)
    for k in range(12):
        a, b = 2 * PI * k / 12, 2 * PI * (k + .5) / 12
        trim.pipe([(-3.45 + .41 * math.cos(a), .41 * math.sin(a), .20), (-3.45 + .41 * math.cos(b), .41 * math.sin(b), .62)], .010, "fabric", "#fff3d6", 5)
    # The dragon in front: neck, head with a wide laugh, golden curls. And its tail behind.
    neck = cr([(5.75, 0, 1.0), (6.25, 0, 1.55), (6.50, 0, 2.15), (6.36, 0, 2.70), (6.30, 0, 3.05)], 34)
    rad = lerp(np.linspace(0, 1, 34), [(0, .30), (.3, .24), (.7, .20), (1, .23)])[:, 0]
    limb(coat, neck, rad, seg=24, up=(0, 1, 0))
    top_ = [(6.05, .12, 3.00, 3.30, 2.2, 2.4), (6.20, .23, 2.92, 3.40, 2.3, 2.6), (6.42, .25, 2.96, 3.40, 2.4, 3), (6.70, .20, 3.02, 3.26, 2.6, 3.4), (6.98, .19, 3.06, 3.28, 2.4, 3.2), (7.12, .12, 3.10, 3.24, 2, 2.4), (7.16, .02, 3.15, 3.19, 2, 2)]
    hull(coat, np.linspace(6.05, 7.16, 26), top_, n=32)
    jaw = [(6.22, .10, 2.80, 2.96, 2.4, 2.2), (6.42, .19, 2.70, 2.86, 3, 2.2), (6.72, .17, 2.68, 2.80, 3, 2.2), (6.95, .13, 2.74, 2.85, 2.6, 2.2), (7.03, .03, 2.80, 2.85, 2, 2)]
    hull(coat, np.linspace(6.22, 7.03, 16), jaw, n=26)
    hull(trim, np.linspace(6.25, 6.92, 12), [(6.25, .10, 2.82, 3.02, 2, 2), (6.5, .165, 2.80, 3.02, 3, 3), (6.92, .10, 2.84, 2.90, 2, 2)], "gloss", "#7a1414", 20)
    limb(trim, [(6.45, 0, 2.86), (6.80, 0, 2.89), (7.10, 0, 2.86), (7.22, 0, 2.74)], [.06, .085, .06, .02], "gloss", "#ff6f86", 14, 14, squash=.4)
    for s in (-1, 1):
        eye(trim, (6.50, s * .20, 3.40), (.55, s * .72, .28), 1.15, "#ffd23f")
        limb(trim, [(6.36, s * .18, 3.50), (6.52, s * .27, 3.55), (6.66, s * .22, 3.49)], [.012, .032, .010], "steel", GOLD, 10, 8)
        dome(trim, (7.06, s * .09, 3.25), (.05, .04, .035), "steel", GOLD, seg=14, rows=8)
        for k in range(5):
            x = 6.55 + .11 * k
            w = float(lerp([x], top_)[0][0])
            trim.cyl((x, s * w * .92, 3.08), (x + .01, s * w * .90, 2.97), .024, "gloss", WHITE_, 7, r2=.003)
        # Ears, horns, curls down its neck.
        limb(trim, [(6.22, s * .15, 3.36), (6.05, s * .24, 3.58), (5.98, s * .22, 3.80)], [.05, .04, .008], "steel", GOLD, 12, 12)
        for k in range(5):
            t = .22 + .15 * k
            c = neck[int(t * 33)]
            rr = rad[int(t * 33)]
            trim.pipe([c + np.array([-.02 * j * math.cos(.42 * j) - .06, s * (rr + .012 - .004 * j * 0), .02 * j * math.sin(.42 * j)]) for j in np.linspace(1, 11, 24)], .016, "steel", GOLD, 6)
    for k in range(8):
        c = neck[4 + 4 * k if 4 + 4 * k < 34 else 33]
        d = np.array([-.92, 0, .30 - .05 * k])
        rr = rad[min(33, 4 + 4 * k)]
        solid(trim, [(-.02, -.09), (.17, .0), (-.02, .09)], -.022, .022, .008, "steel", GOLD, shape=lambda P, c=c, d=d, rr=rr: c + (P[:, :1] + rr) * d + P[:, 2:] * np.array([-d[2], 0, d[0]]) + P[:, 1:2] * np.array([0, 1., 0]))
    tail = cr([(-5.75, 0, 1.0), (-6.20, 0, 1.55), (-6.42, 0, 2.20), (-6.25, 0, 2.80), (-5.90, 0, 2.95), (-5.70, 0, 2.70), (-5.86, 0, 2.50)], 50)
    limb(coat, tail, lerp(np.linspace(0, 1, 50), [(0, .28), (.4, .18), (.8, .11), (1, .06)])[:, 0], seg=20, up=(0, 1, 0))
    dome(trim, (-5.88, 0, 2.50), (.09, .11, .09), "steel", GOLD, seg=16, rows=10)
    # Mast and yard; the sail bellies forward.
    trim.cyl((.30, 0, .10), (.30, 0, 6.35), .095, "wood", OAK, 18, r2=.06)
    dome(trim, (.30, 0, 6.42), (.10, .10, .10), "steel", GOLD, seg=16, rows=10)
    flag(trim, (.30, 0, 6.85), .95, .40, cols=(RED, SUN))
    trim.cyl((.30, 0, 6.35), (.30, 0, 6.90), .018, "steel", GOLD, 8)
    trim.cyl((.42, -2.55, 5.85), (.42, 2.55, 5.85), .06, "wood", OAK, 14)
    m = r.part("Zeil", at=(.42, 0, 5.85), move="boom", axis=(0, 0, 1), amount=-.35)
    ny, nz = 24, 18
    P = lambda u, v: (.46 + .95 * math.sin(PI * (.12 + .76 * v)) * (1 - .35 * u * u), u * (2.40 - .10 * math.sin(PI * v)), 5.80 - 2.75 * v + .22 * u * u * v)
    G = np.array([[P(u, v) for u in np.linspace(-1, 1, ny + 1)] for v in np.linspace(0, 1, nz + 1)])
    C = np.array([[np.append(rgb(RED if (i // 3) % 2 else "#fff6e6")[:3], 1 - .35 * (j / nz) ** 2) for i in range(ny)] for j in range(nz)])
    m.sheet(G, "cloth", C, two=True)
    # A golden sun with a face on it, front and back.
    for d in (1, -1):
        for out_, c_, e_ in (([(.62 if k % 2 else .46) * np.array([math.cos(PI * k / 12), math.sin(PI * k / 12)]) for k in range(24)], SUN, .012), ([.37 * np.array([math.cos(t), math.sin(t)]) for t in np.linspace(0, 2 * PI, 33)[:-1]], "#ff9a1c", .018)):
            O = np.array(out_)
            m.sheet(np.array([[np.array(P(k_ * y / 2.4, .50 - k_ * z / 2.75)) + [d * e_, 0, 0] for y, z in O] for k_ in np.linspace(.02, 1, 5)]), "cloth", np.append(rgb(c_)[:3], .82), closed_v=True, two=True)
    for s in (-1, 1):
        trim.pipe(cr([np.array(P(s, 1.)), (-.9, s * 1.55, 1.6), (-1.5, s * 1.50, .86)], 10), .012, "fabric", "#e8d9b0", 6)
        trim.pipe([(.30, 0, 6.1), (-.6, s * 1.55, .85)], .012, "fabric", "#e8d9b0", 5)
        trim.pipe([(.30, 0, 6.1), (1.2, s * 1.55, .85)], .012, "fabric", "#e8d9b0", 5)
        # Lanterns.
        q = Part()
        q.lathe([(.07, 0), (.08, .02), (.08, .16), (.05, .20), (.002, .24)], "glow", "#ffd98a", 16)
        q.lathe([(.085, -.01), (.09, .02), (.075, .02)], "steel", GOLD, 16)
        q.lathe([(.088, .155), (.05, .215), (.012, .26)], "steel", GOLD, 16)
        trim.put(q, ((-5.05, s * .66, 1.42), (4.9, s * .72, 1.36)))
        for x, y in ((-5.05, .66), (4.9, .72)):
            trim.cyl((x, s * y, 1.10), (x, s * y, 1.43), .018, "steel", GOLD, 8)
    trim.pipe([(.30, 0, 6.1), (5.8, 0, 1.4)], .012, "fabric", "#e8d9b0", 5)
    # He steers with the long rudder over his right shoulder: a tiller across.
    for k in range(9):
        x = -5.18 + .135 * k
        solid(trim, [(x, .84), (x, .90), (x + .125, .90), (x + .125, .84)], -half(x + .06) - .02, half(x + .06) + .02, .010, "wood", OAK)
    solid(trim, [(-4.02, .12), (-4.02, .90), (-3.97, .90), (-3.97, .12)], -half(-4.0), half(-4.0), .012, "wood", OAK)
    solid(trim, [(-5.02, .90), (-5.02, 1.36), (-4.50, 1.36), (-4.50, .90)], -.34, .34, .02, "wood", OAK)
    pad(trim, -5.04, -4.48, -.36, .36, 1.36, 1.45, .03, "fabric", RED)
    solid(trim, [(-5.06, 1.36), (-5.14, 2.02), (-5.06, 2.02), (-4.98, 1.36)], -.34, .34, .02, "wood", OAK)
    for s in (-1, 1):
        dome(trim, (-5.10, s * .31, 2.05), (.05, .05, .06), "steel", GOLD, seg=14, rows=8)
    k_ = r.part("Helm", at=(-4.60, .95, 1.86), move="steer", axis=(0, 0, 1), amount=-.6)
    k_.pipe([(-4.62, 1.04, 1.86), (-4.22, .10, 1.80), (-4.20, -.20, 1.80)], .024, "wood", DARK_, 10)
    v = r.part("Roer", at=(-4.75, 1.12, .9), move="steer", axis=(0, 0, 1), amount=-.7)
    v.pipe([(-4.60, 1.05, 1.98), (-4.85, 1.22, -.10)], .040, "wood", OAK, 10)
    solid(v, [(-4.62, -.10), (-4.66, -.95), (-5.12, -1.0), (-5.08, -.10)], 1.20, 1.25, .015, "wood", OAK)
    r.seat(-4.70, 0, 1.45, 6, True)
    r.grasp("Bars", -4.21, 0, 1.81, .20, 0, .42, .12, .91, .5)
    r.guest(-2.6, -.45, .52, 0)
    r.guest(-2.6, .45, .52, 0)
    r.dog(3.9, 0, .11)


def Surfplank(r):
    """A surfboard, and a wave of his own."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-1.20, .10, -.150, -.085), (-1.12, .20, -.158, -.078), (-.6, .285, -.172, -.070), (0, .305, -.176, -.068), (.5, .275, -.168, -.062), (.9, .17, -.135, -.050), (1.12, .07, -.085, -.030), (1.20, .008, -.050, -.026)]
    xs = np.linspace(-1.20, 1.20, 50)
    rows = []
    for x, (w, lo, hi) in zip(xs, lerp(xs, T)):
        o = oval(max(.004, w), (hi - lo) / 2, 3.2, 32, 2.2)
        rows.append(np.column_stack([np.full(32, x), o[:, 0], o[:, 1] + (hi + lo) / 2]))
    # Rays from the tail, white and yellow, with sharp edges.
    split(coat, trim, rows, lambda c: min(abs(math.atan2(c[1], c[0] + 1.5)) - .085, .20 - abs(math.atan2(c[1], c[0] + 1.5))) if c[2] > -.12 else -1.)
    top = lambda x: float(lerp([x], T)[0][2])
    trim.pipe([(x, 0, top(x) + .002) for x in np.linspace(-1.1, 1.12, 40)], .006, "wood", "#7a4a22", 6)
    # Three hibiscus flowers.
    for x, y, k, c in ((.52, .02, 1.25, "#ff5f8f"), (-.18, .13, .85, "#ffd23f"), (-.62, -.10, 1.05, "#ffffff")):
        z = top(x) + .001
        for j in range(5):
            a = 2 * PI * j / 5 + x
            O = np.array([(.075 * k * math.cos(a) + .058 * k * math.cos(t), .075 * k * math.sin(a) + .046 * k * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]])
            badge(trim, O, (x, y, z), (0, 0, 1), .004 + .0006 * j, "gloss", c, up=(1, 0, 0))
        badge(trim, circle(0, 0, .024 * k, 14), (x, y, z), (0, 0, 1), .010, "gloss", "#ff8a1f", up=(1, 0, 0))
    # A soft pad for his back foot, fins, a leash.
    pad(trim, -1.02, -.80, -.16, .16, top(-.9) - .002, top(-.9) + .012, .008, "fabric", INK)
    pad(trim, -1.09, -1.02, -.14, .14, top(-1.0) - .004, top(-1.0) + .040, .015, "fabric", INK)
    for y, x, h in ((0, -1.02, .20), (-.18, -.78, .15), (.18, -.78, .15)):
        solid(trim, [(x + .09, -.165), (x - .03, -.165), (x - .10, -.165 - h), (x - .06, -.165 - h * 1.02), (x + .03, -.165 - h * .5)], y - .006, y + .006, .004, "gloss", SUN)
    trim.pipe(cr([(-1.10, .02, top(-1.1) + .01), (-1.22, .14, -.09), (-1.05, .26, -.08), (-.92, .16, -.035), (-.86, .09, -.03)], 30), .007, "rubber", SUN, 6)
    for s in (-1, 1):
        glowdot(trim, (-1.18, s * .07, -.105), (-1, 0, .2), .014, "#ff2a1c", ring=INK)
        trim.pipe([(x, s * float(lerp([x], T)[0][0]) * 1.004, -.122 + .04 * max(0, x) ** 2) for x in np.linspace(-1.05, 1.0, 40)], .0055, "glow", "#5fffe0", 5)
    r.seat(-.10, 0, -.062, 0, False, True, 62.)
    r.guest(.55, 0, -.055, 0, "Stands", 62.)
    r.dog(.78, 0, -.045, 0, "Seat")


def Zweefvliegtuig(r):
    """A glider: fifteen metres of wing, and no sound but the wind."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Kap", clear=True)
    z = .80
    T = [(-3.40, .045, z + .06, z + .20, 2, 2), (-2.6, .075, z + .02, z + .22, 2, 2), (-1.4, .13, z - .05, z + .25, 2, 2), (-.6, .23, z - .22, z + .32, 2.1, 2.1), (.1, .32, z - .38, z + .34, 2.2, 2.2), (.9, .345, z - .44, z + .28, 2.3, 2.2), (1.9, .31, z - .42, z + .18, 2.3, 2.2), (2.7, .20, z - .32, z + .04, 2.1, 2), (3.2, .09, z - .22, z - .06, 2, 2), (3.42, .012, z - .15, z - .13, 2, 2)]
    edge = carve(coat, trim, np.linspace(-3.40, 3.42, 80), T, .02, 2.55, .245, z - .34, inner="#3a4048", n=48)
    trim.pipe(edge + [0, 0, .004], .014, "rubber", INK, 8, loop=True)
    # The canopy, one long drop of glass.
    cx = (.02 + 2.55) / 2
    G = []
    for u in np.linspace(0, 1, 12):
        k = math.cos(u * PI / 2)
        G.append([(cx + (e[0] - cx) * (.10 + .90 * k ** .8), e[1] * k ** .8, e[2] * k ** .8 + (1 - k ** .8) * (z + .18 + .02 * e[0]) + .50 * math.sin(u * PI / 2) * (1 - .52 * ((e[0] - 1.0) / 1.55) ** 2 * k)) for e in edge])
    glass.sheet(np.array(G), "glass", "#bfe3f2", closed_v=True, two=True)
    # Long thin wings with red tips turned up.
    half = 7.3
    ys = np.concatenate([np.linspace(-1, -.93, 7), np.linspace(-.90, .90, 111), np.linspace(.93, 1, 7)])
    st = []
    for v in ys:
        e = abs(v)
        c = .92 - .36 * e if e < .9 else (.596 - (e - .9) * 3.2)
        st.append((v * half, .52 - .10 * e - (.16 * ((e - .9) / .1) if e > .9 else 0), z + .24 + .34 * e * e + (.42 * ((e - .9) / .1) ** 2 if e > .9 else 0), max(.18, c), .13 if e < .9 else .10, .035, 0.))
    rows = wing(st, 28)
    # Red tips, and a red arrow of three bands on either wing: he sees it from far below.
    def tips(c):
        y = abs(c[1]) + .55 * (c[0] - .1)
        return -min(5.7 - y, *(abs(y - m) - .16 for m in (2.2, 2.75, 3.3)))
    split(coat, trim, rows, tips, col=RED)
    for s in (-1, 1):
        for y in (5.72, 5.95):
            q = Part()
            i = np.interp(s * y, [r_[0][1] for r_ in rows], np.arange(len(rows)))
            a = rows[int(i)] * (1 - i % 1) + rows[min(len(rows) - 1, int(i) + 1)] * (i % 1)
            m_ = a.mean(0)
            skin(trim, [m_ + (a - m_) * 1.012 + [0, s * d, 0] for d in (-.05, .05)], "gloss", SUN)
        glowdot(trim, (rows[0 if s < 0 else -1][0][0] - .02, s * half, rows[0][0][2]), (.8, s, 0), .025, "#ff2a1c" if s < 0 else "#3adf6a", mat="glow")
        # Lines of the flaps.
        trim.pipe([(.52 - .10 * e - (.92 - .36 * e) * .78, s * e * half, z + .262 + .34 * e * e) for e in np.linspace(.12, .86, 20)], .004, "rubber", "#6f767d", 4)
        number(trim, "15", (-.72, s * .222, z + .06), (0, s, 0), .17)
        # A red swallow line from the nose to the tail.
        L = []
        for x in np.linspace(3.30, -3.30, 60):
            w, lo, hi, p1, p2 = lerp([x], T)[0]
            h, m = (hi - lo) / 2, (hi + lo) / 2
            row = []
            for u in np.linspace(-.42 + .10 * (3.3 - x) / 6.6, -.10 + .30 * (3.3 - x) / 6.6, 5):
                y = max(.004, w) * (1 - abs(u) ** 2.2) ** (1 / 2.2)
                n_ = np.array([0, y / max(.02, w) ** 2, u / max(.02, h)])
                n_ /= np.linalg.norm(n_)
                row.append((x, s * (y + n_[1] * .005), m + u * h + n_[2] * .005))
            L.append(row)
        trim.sheet(np.array(L), "gloss", RED, two=True)
    # The tail: high, with the small wing on top.
    fin = lambda t: (-3.02 - .20 * t, z + .16 + 1.10 * t, .62 - .20 * t)
    skin(coat, [np.column_stack([fin(t)[0] + .30 + aerofoil(fin(t)[2], .10, 0., 20)[:, 0], aerofoil(fin(t)[2], .10, 0., 20)[:, 1], np.full(20, fin(t)[1])]) for t in np.linspace(0, 1, 8)])
    skin(trim, wing([(v * 1.30, -2.88 - .06 * abs(v), z + 1.27, .44 - .14 * abs(v), .09, 0., 0.) for v in np.linspace(-1, 1, 15)], 20), "gloss", "#ffffff")
    for s in (-1, 1):
        badge(trim, star(.15), (-3.08, s * .030, z + .75), (0, s, 0), .004, "gloss", SUN)
    # One wheel under his seat, a small one behind.
    q = Part()
    tyre(q, .17, .10, .08, "slick")
    rim(q, .08, .07, "disc", WHITE_)
    trim.put(q, ((.62, 0, .17),))
    q = Part()
    tyre(q, .07, .05, .03, "slick")
    trim.put(q, ((-3.05, 0, .72),))
    trim.pipe([(-3.05, 0, .72), (-3.05, 0, .86)], .015, "steel", CHROME, 8)
    # A thread of red wool on the glass: that shows him the wind. Dials, stick, seats.
    w = r.part("Draadje", at=(2.20, 0, z + .345), move="sway", axis=(0, 0, 1), amount=.25, rate=9.)
    w.pipe([(2.20, 0, z + .345), (2.05, 0, z + .40), (1.90, 0, z + .445)], .006, "fabric", RED, 5)
    solid(trim, [(1.86, z - .30), (1.80, z + .02), (1.88, z + .09), (2.02, z + .06), (2.06, z - .30)], -.17, .17, .025, "gloss", "#22252b")
    for y, rr, a, h in ((-.085, .062, .6, -.05), (.085, .062, -.4, -.05), (0, .050, 1., -.17)):
        gauge(trim, (1.802 + (.022 if h < -.1 else 0), y, z + h), (-.985, 0, -.18), rr, a)
    s_ = r.part("Knuppel", at=(1.34, 0, z - .30), move="steer", axis=(1, 0, 0), amount=-.5)
    s_.pipe([(1.34, 0, z - .32), (1.26, 0, z - .06)], .013, "steel", CHROME, 8)
    s_.cyl((1.265, 0, z - .09), (1.24, 0, z + .02), .022, "rubber", RED, 12)
    for x in (.94, .30):
        pad(trim, x - .20, x + .24, -.20, .20, z - .36, z - .28, .03, "fabric", "#b3202a")
        pad(trim, x - .30, x - .20, -.20, .20, z - .30, z + .24, .03, "fabric", "#b3202a", shape=lambda P: np.column_stack([P[:, 0] - .35 * (P[:, 2] - z + .3), P[:, 1], P[:, 2]]))
    r.seat(.98, 0, z - .28, 26, False)
    r.grasp("Stick", 1.25, 0, z - .02, .03, 0, .72, .10, -.02, .4)
    r.guest(.34, 0, z - .28, 26)
    r.dog(-.05, 0, z + .10, 0, "Seat")


def Deltavlieger(r):
    """A kite with a motor under it. He hangs in the open air and moves the whole wing with his hands."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    # The pod: a nose like a drop, open on top.
    T = [(-.95, .05, .42, .62, 2, 2), (-.70, .21, .32, .72, 2.4, 3), (-.1, .28, .26, .74, 2.6, 3.2), (.6, .29, .24, .70, 2.6, 3.2), (1.15, .22, .28, .68, 2.2, 2.6), (1.55, .10, .36, .60, 2, 2), (1.70, .012, .45, .50, 2, 2)]
    edge = carve(coat, trim, np.linspace(-.95, 1.70, 46), T, -.62, 1.05, .215, .34, inner="#2b2e32", n=40)
    trim.pipe(edge + [0, 0, .004], .018, "rubber", INK, 8, loop=True)
    G = np.array([[(1.36 - .34 * v - .10 * abs(u) ** 2, u * (.20 - .03 * v), .66 + .36 * v - .02 * u * u) for u in np.linspace(-1, 1, 13)] for v in np.linspace(0, 1, 6)])
    r.part("Ruit", clear=True).sheet(G, "glass", "#bfe3f2", two=True)
    trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[:, -1][::-1]]), .008, "rubber", INK, 6)
    # Three wheels with spats.
    q = Part()
    tyre(q, .17, .10, .085, "road")
    rim(q, .085, .07, "moon", WHITE_, SILVER)
    f = r.part("Neuswiel", at=(1.42, 0, .42), move="steer", axis=(0, 0, 1), amount=.8)
    f.put(q, ((1.46, 0, .17),))
    for s in (-1, 1):
        f.pipe([(1.38, s * .03, .42), (1.46, s * .075, .17)], .013, "steel", CHROME, 8)
        trim.put(q, ((-.55, s * .82, .17),), R=np.eye(3) if s > 0 else np.diag([-1., -1., 1.]))
        rows = [np.column_stack([-.55 + .10 + aerofoil(.20, .22, 0., 16)[:, 0], np.full(16, s * y), .46 - .27 * (y - .15) / .62 + aerofoil(.20, .22, 0., 16)[:, 1]]) for y in np.linspace(.15, .77, 5)]
        skin(coat, rows)
        hull(coat, np.linspace(-.86, -.28, 14), [(-.86, .01, .14, .20, 2, 2), (-.62, .075, .12, .33, 2.4, 2.2), (-.42, .085, .13, .36, 2.4, 2.2), (-.28, .02, .19, .27, 2, 2)], n=22, lift=lambda x, s=s: (s * .82, 0))
        glowdot(trim, (-.86, s * .82, .20), (-1, 0, 0), .020, "#ff2a1c")
        glowdot(trim, (1.30, s * .15, .60), (1, s * .5, .1), .028, "#fff6d8")
    lamp(trim, (1.60, 0, .56), (1, 0, .05), .045, "#fff6d8", CHROME)
    # Motor and propeller behind.
    solid(trim, [(-1.18, .74), (-1.18, 1.14), (-.82, 1.14), (-.78, .74)], -.15, .15, .03, "steel", "#8b9299")
    for s in (-1, 1):
        fins(trim, np.array([-1.0, s * .13, .96]), np.array([0, s, .25]), .075, .20, 6, "#aeb4ba", "#4a4f55")
        trim.pipe(cr([(-1.0, s * .26, .90), (-1.02, s * .30, .72), (-1.20, s * .22, .62), (-1.42, s * .16, .60)], 12), .026, "steel", CHROME, 10)
    v = r.part("Schroef", at=(-1.35, 0, 1.02), move="spin", axis=(1, 0, 0), amount=6., rate=40.)
    blades(v, np.array([-1.35, 0, 1.02]), (1, 0, 0), 3, .05, .74, .12, "#ffffff", RED)
    q2 = Part()
    q2.lathe([(.07, -.05), (.07, .04), (.04, .09), (.002, .10)], "gloss", RED, 20)
    v.put(q2, ((-1.35, 0, 1.02),), R=aim((-1, 0, 0)))
    trim.cyl((-1.34, 0, 1.02), (-1.16, 0, 1.02), .035, "steel", STEEL, 12)
    # The mast up to the wing, a strut in front.
    hang = np.array([-.10, 0, 2.62])
    trim.pipe([(-.66, 0, .56), (-.52, 0, 1.40), hang], .034, "steel", "#e8edf0", 14)
    for s in (-1, 1):
        trim.pipe(cr([(.86, s * .24, .66), (.62, s * .44, 1.45), (.28, s * .30, 2.20), (.02, s * .03, 2.60)], 14), .019, "steel", "#e8edf0", 12)
    # The wing swings on that point as he steers: everything of it hangs together.
    w = r.part("Vleugel", at=tuple(hang), move="steer", axis=(1, 0, 0), amount=-.22)
    nose, tip, back = np.array([1.55, 0, 2.86]), np.array([-1.35, 4.62, 2.72]), np.array([-1.55, 0, 2.70])
    nu, nv = 26, 10
    def P(u, t, s):
        a = nose + (tip * [1, s, 1] - nose) * u
        rear = back + (tip * [1, s, 1] - back) * u ** 1.05
        rear = rear + [.42 * math.sin(PI * u), 0, 0]
        c = a + (rear - a) * t
        return c + [0, 0, .20 * math.sin(PI * min(1, t * 1.15) ** .7) * (1 - .55 * u) - .02]
    for s in (-1, 1):
        G = np.array([[P(u, t, s) for t in np.linspace(0, 1, nv + 1)] for u in np.linspace(0, 1, nu + 1)])
        C = np.array([[np.append(rgb(RAINBOW[min(6, int(7 * i / nu))] if j > 1 else "#ffffff")[:3], 1 - .30 * ((j + .5) / nv) ** 3) for j in range(nv)] for i in range(nu)])
        w.sheet(G, "cloth", C, two=True)
        w.pipe([P(u, 0, s) for u in np.linspace(0, 1, 16)], .034, "gloss", "#ffffff", 12)
        w.pipe([P(.44, 0, s) - [0, 0, .06], np.array([-.10, 0, 2.70])], .022, "steel", "#e8edf0", 10)
        for u in (.25, .5, .75):
            w.pipe([P(u, t, s) + [0, 0, .008] for t in np.linspace(.12, 1, 9)], .009, "gloss", "#ffffff", 5)
        # The triangle he holds, and its wires.
        w.pipe([hang + [.04, 0, .04], (.55, s * .62, 1.36)], .018, "steel", CHROME, 10)
        w.pipe([(.55, s * .62, 1.36), P(.44, 0, s)], .004, "steel", SILVER, 4)
        w.pipe([(.55, s * .62, 1.36), nose], .004, "steel", SILVER, 4)
        w.pipe([(.55, s * .62, 1.36), back], .004, "steel", SILVER, 4)
        w.cyl((.55, s * .34, 1.36), (.55, s * .16, 1.36), .020, "rubber", RED, 12)
        flag(w, P(1., .5, s), .5, .10, cols=(RED, SUN))
    w.pipe([(.55, -.62, 1.36), (.55, .62, 1.36)], .016, "steel", CHROME, 10)
    w.pipe([nose, back], .030, "steel", "#e8edf0", 12)
    trim.pipe([(.70, -.08, .55), (.66, -.08, .82)], .010, "steel", CHROME, 6)
    gauge(trim, (.985, -.06, .74), (-.8, 0, .6), .045, .4)
    gauge(trim, (.985, .06, .74), (-.8, 0, .6), .045, -.6)
    pad(trim, .02, .42, -.19, .19, .40, .54, .04, "fabric", "#22252b")
    pad(trim, -.10, .02, -.18, .18, .50, .86, .035, "fabric", "#22252b", shape=lambda P_: np.column_stack([P_[:, 0] - .15 * (P_[:, 2] - .5), P_[:, 1], P_[:, 2]]))
    pad(trim, -.52, -.12, -.19, .19, .58, .70, .04, "fabric", "#22252b")
    r.seat(.24, 0, .54, 10, False)
    r.grasp("Bars", .55, 0, 1.36, .25, 0, .66, .12, -.05, .6)
    r.guest(-.32, 0, .70, 8, "Behind")
    r.dog(.92, 0, .66, 0, "Seat")


ALL = [("Moerasboot", 0x4f772d), ("Sleepboot", 0xd62828), ("Vikingschip", 0x9b2226), ("Surfplank", 0x00c2a8), ("Zweefvliegtuig", 0xffffff), ("Deltavlieger", 0xff8c00)]
