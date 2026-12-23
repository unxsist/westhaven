"""The fourth ten rides of round six: a ball, sails, snow, tracks, and the first boats. Boats float with the water at z = -.13."""
from basis import *
from een import fork, duckling, bear, aim_x, aerofoil, wing
from twee import GOLD, saddle
from drie import BULBS, big_wheel, stripes_band, rounded_path, cushion


def belt(r, name, pads, x0, x1, R0, z0, Y, w, step, col=SOOT, bar="#8d949b", high=.05, on="", wheels=5, wheelcol="#d8262c", sag=0., ends=None):
    """A track on both sides between the axles x0 (behind) and x1 (ahead): pads that run along below and above, wheels that turn. R0: outer radius at the ends, z0: height of those axles."""
    n = int(round((x1 - x0) / step))
    step = (x1 - x0) / n
    lo = r.part(name + "Onder", at=(0, 0, 0), move="slide", axis=(-1, 0, 0), amount=step, on=on)
    up = r.part(name + "Boven", at=(0, 0, 0), move="slide", axis=(1, 0, 0), amount=step, on=on)
    fix = r.part(name + "Vast", on=on)
    def pad_(p, x, z, d, y):
        p.box(x - step * .42, x + step * .42, y - w / 2, y + w / 2, *sorted((z, z - d * .035)), "rubber", col, .008)
        p.box(x - step * .13, x + step * .13, y - w / 2 - .015, y + w / 2 + .015, *sorted((z - d * .030, z + d * high)), "steel", bar, .008)
    zb, zt = z0 - R0 + high, z0 + R0 - high
    for s in (-1, 1):
        for k in range(n):
            pad_(lo, x0 + step * (k + .5), zb, -1, s * Y)
            pad_(up, x0 + step * (k + .5) - step, zt - sag * math.sin(PI * (k + .5) / n), 1, s * Y)
        # Round the ends: the same pads, standing on a curve.
        for x, d in ((x0, -1), (x1, 1)):
            q = r.part(name + ("Achter" if d < 0 else "Voor"), at=(x, 0, z0), move="drive", axis=(0, 1, 0), amount=1 / R0, on=on)
            m = max(8, int(2 * PI * R0 / step + .5))
            for k in range(m):
                a = 2 * PI * k / m
                o = Part()
                rr = R0 - high
                o.box(-step * .40, step * .40, -w / 2, w / 2, rr - .035, rr, "rubber", col, .008)
                o.box(-step * .13, step * .13, -w / 2 - .015, w / 2 + .015, rr - .005, rr + high, "steel", bar, .008)
                c, e = math.cos(a), math.sin(a)
                q.put(o, ((x, s * Y, z0),), R=np.array([[c, 0, e], [0, 1., 0], [-e, 0, c]]))
            o = Part()
            rr = (R0 - high - .035)
            o.lathe([(.002, -w * .36), (rr * .9, -w * .36), (rr, -w * .30), (rr, w * .30), (rr * .9, w * .36), (rr * .62, w * .28), (rr * .34, w * .30), (rr * .30, w * .46), (.002, w * .47)], "gloss", wheelcol, 36)
            for k in range(6):
                a = 2 * PI * k / 6
                o.cyl((rr * .66 * math.cos(a), rr * .66 * math.sin(a), w * .24), (rr * .66 * math.cos(a), rr * .66 * math.sin(a), w * .33), rr * .13, "rubber", INK, 14)
            q.put(o, ((x, s * Y, z0),), R=AX if s > 0 else AX * np.array([[1, 1, 1], [-1, -1, -1], [1, 1, 1]]))
        for k in range(wheels):
            x = x0 + (x1 - x0) * (k + 1) / (wheels + 1)
            rr = (R0 - high) * .62
            o = Part()
            o.lathe([(.002, -w * .34), (rr, -w * .34), (rr, w * .34), (rr * .72, w * .36), (rr * .66, w * .24), (rr * .30, w * .26), (rr * .26, w * .44), (.002, w * .45)], "gloss", wheelcol, 30)
            o.lathe([(rr * .74, w * .355), (rr * 1.01, w * .345), (rr * 1.01, -w * .345), (rr * .9, -w * .35)][::-1], "rubber", INK, 30)
            fix.put(o, ((x, s * Y, zb + rr + .0),), R=AX if s > 0 else AX * np.array([[1, 1, 1], [-1, -1, -1], [1, 1, 1]]))
        solid(fix, [(x0, z0 - .06), (x0, z0 + .06), (x1, z0 + .06), (x1, z0 - .06)], *sorted((s * (Y - w * .30), s * (Y - w * .44))), .02, "gloss", INK)
    return step


def Hamsterbal(r):
    """A clear ball two metres high; he runs in it like a hamster and it rolls."""
    R0, z0 = 1.05, 1.05
    ball_ = r.part("Bal", at=(0, 0, z0), move="drive", axis=(0, 1, 0), amount=1 / R0)
    ribs = r.part("Ribben", at=(0, 0, z0), move="drive", axis=(0, 1, 0), amount=1 / R0, coat=True)
    shell = r.part("Schil", at=(0, 0, z0), move="drive", axis=(0, 1, 0), amount=1 / R0, clear=True)
    n = 64
    a = np.arange(n) / n * 2 * PI
    S = np.array([np.column_stack([(R0 - .015) * math.sin(t) * np.cos(a), np.full(n, (R0 - .015) * math.cos(t)), z0 + (R0 - .015) * math.sin(t) * np.sin(a)]) for t in np.linspace(.30, PI - .30, 30)])
    shell.sheet(S, "glass", "#d5f0fb", closed_v=True, two=True)
    # Rings over it like a beach ball, two caps with a star at the axle, dots, lights that draw circles at night.
    for t in (PI / 2, PI / 2 - .62, PI / 2 + .62):
        rr, y = R0 * math.sin(t), R0 * math.cos(t)
        ribs.pipe([(rr * math.cos(b), y, z0 + rr * math.sin(b)) for b in np.linspace(0, 2 * PI, 97)[:-1]], .026, "gloss", WHITE, 12, loop=True)
    for k in range(6):
        b = 2 * PI * k / 6
        ribs.pipe([(R0 * math.sin(t) * math.cos(b), R0 * math.cos(t), z0 + R0 * math.sin(t) * math.sin(b)) for t in np.linspace(.28, PI - .28, 40)], .022, "gloss", WHITE, 10)
        for t in (PI / 2, PI / 2 - .62, PI / 2 + .62):
            c = np.array([R0 * math.sin(t) * math.cos(b), R0 * math.cos(t), R0 * math.sin(t) * math.sin(b)])
            ball_.put(knob("#ffd23f"), (c + [0, 0, z0],), R=aim(c))
        b2 = b + PI / 6
        for t, col in ((PI / 2 - .31, "#ff5f8f"), (PI / 2 + .31, "#ffd23f")):
            c = np.array([R0 * math.sin(t) * math.cos(b2), R0 * math.cos(t), R0 * math.sin(t) * math.sin(b2)])
            # A paw print on every other window.
            q = Part()
            q.prism(circle(0, -.03, .070, 18), -.004, .006, "gloss", col)
            for u in (-.8, -.27, .27, .8):
                q.prism(circle(.115 * math.sin(u), .045 + .055 * math.cos(u * 1.2), .028, 12), -.004, .006, "gloss", col)
            ball_.put(q, (c * .995 + [0, 0, z0],), R=aim(c))
            q = Part()
            q.prism(circle(0, -.03, .070, 18), -.004, .006, "gloss", col)
            for u in (-.8, -.27, .27, .8):
                q.prism(circle(.115 * math.sin(u), .045 + .055 * math.cos(u * 1.2), .028, 12), -.004, .006, "gloss", col)
            ball_.put(q, (c * .978 + [0, 0, z0],), R=aim(-c))
        for t in (PI / 2 - .62, PI / 2 + .62):
            for d in (.17, .35, .52, .70, .87):
                e = b + d * PI / 3
                c = np.array([R0 * math.sin(t) * math.cos(e), R0 * math.cos(t), R0 * math.sin(t) * math.sin(e)])
                ball_.ball(c * 1.020 + [0, 0, z0], .017, "glow", BULBS[(k + int(d * 10)) % 4], 8, 5)
    for s in (-1, 1):
        q = Part()
        q.lathe([(.335, -.055), (.345, -.030), (.33, -.012), (.24, .016), (.10, .030), (.002, .032)], "gloss", WHITE, 48)
        ribs.put(q, ((0, s * (R0 * math.cos(.30) + .030), z0),), R=AX * np.array([[1, 1, 1], [s, s, s], [1, 1, 1]]))
        q = Part()
        q.prism(star(.17), .020, .042, "gloss", SUN)
        for k in range(8):
            e = 2 * PI * k / 8
            q.cyl((.27 * math.cos(e), .27 * math.sin(e), -.01), (.27 * math.cos(e), .27 * math.sin(e), .014), .024, "rubber", INK, 12)
        q.lathe([(.335, -.058), (.002, -.058)], "gloss", "#ffffff", 40)
        ball_.put(q, ((0, s * (R0 * math.cos(.30) + .030), z0),), R=AX * np.array([[1, 1, 1], [s, s, s], [1, 1, 1]]))
    r.wheels(Part(), [(.5, -.5, 1.05), (.5, .5, 1.05), (-.5, -.5, 1.05), (-.5, .5, 1.05)], "Geen")
    r.seat(0, 0, .045, 0, False, True, 0.)
    r.guest(-.36, .0, .10, 0, "Stands")
    r.dog(.42, 0, .13)


def knob(col):
    q = Part()
    q.lathe([(.055, -.02), (.055, .018), (.040, .034), (.002, .038)], "gloss", col, 18)
    return q


def Zeilwagen(r):
    """A sand yacht: three wheels, a sail, and the wind."""
    F, B, R0, Y = 1.10, -1.10, .24, .95
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-1.18, .05, .28, .46, 2, 2), (-1.05, .20, .20, .60, 2.4, 3), (-.70, .29, .15, .66, 2.6, 3.4), (-.20, .30, .14, .60, 2.6, 3.4), (.30, .25, .15, .56, 2.4, 3.2), (.80, .16, .20, .50, 2.2, 2.6), (1.20, .07, .26, .42, 2, 2), (1.36, .015, .31, .36, 2, 2)]
    edge = carve(coat, trim, np.linspace(-1.18, 1.36, 50), T, -.92, .36, .215, .23, inner="#22252b", n=40)
    trim.pipe(edge + [0, 0, .004], .018, "rubber", INK, 8, loop=True)
    for s in (-1, 1):
        # A white shark's grin and an eye on both sides of the nose, for speed.
        c = lerp([.86], T)[0]
        dome(trim, (.80, s * .150, .405), (.045, .012, .030), "gloss", WHITE_, seg=16, rows=8)
        dome(trim, (.815, s * .160, .405), (.018, .008, .018), "rubber", INK, seg=12, rows=6)
        L = cr([(1.18, s * .078, .300), (.98, s * .130, .285), (.70, s * .190, .300), (.55, s * .215, .335)], 14)
        trim.pipe(L, .010, "gloss", WHITE_, 8)
        for k in range(1, 13):
            a = L[k]
            trim.cyl(a, a + [0, s * .003, .026 if k % 2 else -.020], .010, "gloss", WHITE_, 5, r2=.001)
        # Wide axle like a wing.
        rows = [np.column_stack([B + .06 + aerofoil(.26, .16, 0., 18)[:, 0] + .13, np.full(18, y), .30 - .06 * (abs(y) / Y) + aerofoil(.26, .16, 0., 18)[:, 1]]) for y in np.linspace(s * .12, s * (Y - .10), 9)]
        skin(coat, rows)
        trim.cyl((B, s * (Y - .16), R0), (B, s * (Y + .02), R0), .018, "steel", CHROME, 12)
        glowdot(trim, (-1.15, s * .09, .44), (-1, s * .3, .1), .026, "#ff2a1c")
        trim.pipe([(-.20, s * .30, .50), (.0, s * .44, .95)], .0, "steel", CHROME, 6) if False else None
    seatchair(trim, -.55, 0, .30, .38, .44, .50, 34, "#22252b", "#ff4d6d", head=True, thick=.06)
    lamp(trim, (1.25, 0, .435), (1, 0, .05), .038, "#fff6d8", CHROME, shell=INK)
    # Front fork with a small mudguard.
    f = r.part("Voor", at=(1.02, 0, .40), move="steer", axis=(-.30, 0, .954), amount=1.)
    for s in (-1, 1):
        f.pipe(cr([(1.05, s * .03, .50), (1.09, s * .075, .47), (F, s * .080, R0)], 10), .013, "steel", CHROME, 10)
    mudguard(f, (F, 0, R0), .275, .11, 30, 160, "gloss", WHITE_, .005)
    # The mast stands before his feet and carries the sail; both swing.
    mast = (.62, 0., .52)
    trim.lathe([(.055, -.06), (.060, .0), (.045, .05), (.038, .06)], "steel", CHROME, 24, at=mast)
    m = r.part("Mast", at=mast, move="boom", axis=(0, 0, 1), amount=-1.)
    top = 3.85
    m.pipe(cr([(.62, 0, .50), (.62, 0, 1.6), (.60, 0, 2.8), (.52, 0, top)], 18), .030, "gloss", WHITE_, 14)
    # The boom like a fish bone on both sides of the sail, above his head.
    for s in (-1, 1):
        m.pipe(cr([(.66, s * .02, 1.62), (.35, s * .14, 1.63), (-.30, s * .15, 1.62), (-.98, s * .05, 1.60), (-1.08, 0, 1.60)], 22), .018, "steel", CHROME, 10)
    nx, nz = 14, 35
    pal = ("#ff4d6d", "#ffffff", "#ffd23f", "#ffffff", "#1f8fe0", "#ffffff", "#36b24a")
    def P(u, v):
        z = 1.36 + (top - .06 - 1.36) * v
        lead = .62 - .10 * max(0, v - .3) ** 1.4
        tail = -1.08 + .10 * v + .95 * v ** 2.2 - .28 * math.sin(PI * min(1, v * 1.05)) * .6
        foot = .18 * u * (1 - v) ** 3
        return (lead + (tail - lead) * u, .0, z + foot)
    G = np.array([[P(u, v) for u in np.linspace(0, 1, nx + 1)] for v in np.linspace(0, 1, nz + 1)])
    C = np.array([[np.append(rgb(pal[min(6, v * 7 // nz)])[:3], 1. - .30 * (u / nx) ** 2) for u in range(nx)] for v in range(nz)])
    m.sheet(G, "cloth", C, two=True)
    for v in (.14, .30, .46, .62, .78):
        q = np.array([P(u, v) for u in np.linspace(0, 1, 9)])
        for s in (-1, 1):
            m.pipe(q + [0, s * .010, 0], .006, "gloss", "#dfe6ea", 5)
    for s in (-1, 1):
        badge(m, star(.24), (.02, s * .014, 2.52), (0, s, 0), .006, "gloss", "#16181c")
        badge(m, star(.18), (.02, s * .021, 2.52), (0, s, 0), .006, "gloss", SUN)
    # The sheet in his hand, and bars to steer with.
    trim.pipe(cr([(-.16, .235, .56), (-.10, .20, .95), (-.12, .13, 1.61)], 10), .007, "fabric", RED, 6)
    p = r.part("Stang", at=(.10, 0, .44), move="steer", axis=(-.35, 0, .937), amount=.9)
    p.cyl((.12, 0, .40), (.02, 0, .60), .016, "steel", CHROME, 12)
    bars(p, .02, .61, .165, .030, .06, .012, CHROME, "#ff4d6d", .08, lever=False)
    q = Part()
    tyre(q, R0, .11, .125, "balloon", "#2b2e32")
    rim(q, .130, .085, "moon", "#ffffff", SILVER)
    r.wheels(q, [(F, 0, R0), None, None, None], "Voorwiel")
    r.wheels(q, [None, None, (B, -Y, R0), (B, Y, R0)], "Achterwiel")
    r.seat(-.46, 0, .30, 30, True)
    r.grasp("Bars", -.035, 0, .640, .145, 22, .62, .08, .0, .7)
    r.dog(-1.05, 0, .60, 0, "Seat")


def Bobslee(r):
    """A bobsleigh for two: a smooth nose, steel runners and a push at the start."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-1.45, .26, .16, .56, 3, 4), (-1.30, .31, .12, .64, 3, 4), (-.8, .34, .11, .66, 3, 4), (0, .345, .11, .64, 3, 4), (.55, .335, .11, .66, 2.8, 3.8), (.95, .29, .12, .62, 2.6, 3.4), (1.30, .20, .15, .50, 2.3, 2.8), (1.52, .10, .19, .38, 2, 2.2), (1.60, .015, .25, .30, 2, 2)]
    edge = carve(coat, trim, np.linspace(-1.45, 1.60, 60), T, -1.40, .62, .285, .16, inner="#2b2e32", n=44, power=5)
    trim.pipe(edge + [0, 0, .004], .020, "gloss", WHITE_, 10, loop=True)
    at_ = lambda x: lerp([x], T)[0]
    def on(x, t, d=.003):
        w, lo, hi, p1, p2 = at_(x)
        return np.array([x, (w + d) * math.copysign(abs(math.sin(t)) ** (2 / p1), t), (lo + hi) / 2 + ((hi - lo) / 2 + d) * abs(math.cos(t)) ** (2 / p1)])
    # Tricolour ribbons from the nose along the side.
    for s in (-1, 1):
        for k, c in enumerate(("#ffffff", "#1f4fb0", "#ffd23f")):
            t0 = .52 + .16 * k
            G = np.array([[on(x, s * (t0 + dt)) for dt in np.linspace(0, .13, 4)] for x in np.linspace(.66 - .05 * k, 1.50, 26)])
            trim.sheet(G, "gloss", c, two=True)
        G = np.array([[(x, s * (at_(x)[0] + .004), z) for z in (.36 - .035 * u, .36 + .035 * u)] for x, u in zip(np.linspace(-1.42, .50, 20), np.linspace(1, .2, 20))])
        trim.sheet(G, "gloss", "#ffffff", two=True)
        number(trim, "3", (-.40, s * .3475, .385), (0, s, 0), .15)
        # Runners on their legs, rounded in front.
        for x0, x1 in ((.52, 1.32), (-1.32, -.42)):
            solid(trim, [(x0, .0), (x0 + .06, .045), (x1 - .12, .045), (x1 + .02, .11), (x1 + .035, .10), (x1 - .02, .02), (x1 - .10, .0)], *sorted((s * .30, s * .318)), .003, "steel", CHROME)
            for x in (x0 + .20, x1 - .22):
                solid(trim, [(x - .05, .04), (x - .03, .15), (x + .03, .15), (x + .05, .04)], s * .309 - .014, s * .309 + .014, .006, "gloss", INK)
        # Handles to push with, and a second pair for whoever jumps in last.
        trim.pipe(cr([(-1.36, s * .30, .60), (-1.40, s * .33, .82), (-1.52, s * .33, .86)], 10), .014, "steel", CHROME, 10)
        trim.cyl((-1.52, s * .33, .86), (-1.40, s * .33, .835), .020, "rubber", RED, 12)
        trim.pipe(cr([(.30, s * .335, .60), (.34, s * .42, .74), (.18, s * .46, .78), (.02, s * .42, .74), (.06, s * .335, .60)], 16), .013, "steel", CHROME, 10)
        glowdot(trim, (-1.462, s * .18, .42), (-1, 0, 0), .036, "#ff2a1c")
        lamp(trim, on(1.42, s * .55, 0), (1, s * .35, .10), .036, "#fff6d8", CHROME)
    # Cushions on the floor, rings on ropes to steer with.
    pad(trim, -.42, .02, -.24, .24, .16, .24, .03, "fabric", "#1f4fb0")
    pad(trim, -.50, -.41, -.24, .24, .22, .52, .03, "fabric", "#1f4fb0", shape=lambda P: np.column_stack([P[:, 0] - .30 * (P[:, 2] - .22), P[:, 1], P[:, 2]]))
    pad(trim, -1.12, -.66, -.24, .24, .16, .24, .03, "fabric", "#1f4fb0")
    pad(trim, -1.22, -1.13, -.24, .24, .22, .52, .03, "fabric", "#1f4fb0", shape=lambda P: np.column_stack([P[:, 0] - .30 * (P[:, 2] - .22), P[:, 1], P[:, 2]]))
    p = r.part("Ringen", at=(.60, 0, .52), move="steer", axis=(0, 0, 1), amount=.5)
    for s in (-1, 1):
        p.pipe([(.60, s * .10, .50), (.36, s * .12, .55)], .007, "fabric", SUN, 6)
        p.pipe([(.31 + .048 * math.cos(t), s * .125 + .0 * t, .555 + .048 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]], .012, "gloss", SUN, 8, loop=True)
    r.wheels(Part(), [(1.10, -.31, .03), (1.10, .31, .03), (-1.10, -.31, .03), (-1.10, .31, .03)], "Geen")
    r.seat(-.18, 0, .24, 18, False)
    r.grasp("Levers", .30, 0, .56, .125, 0, .70, .14, .03, .5)
    r.guest(-.88, 0, .24, 18)
    r.dog(.88, 0, .63, 0, "Seat")


def husky(q, back, mask, at=(0, 0, 0)):
    """A sledge dog without its legs, tail and head: those move."""
    A = np.asarray(at, float)
    two = lambda c: back if (c[2] - A[2]) > .475 + .02 * math.sin(c[0] * 40) else mask
    limb(q, [A + v for v in ((-.40, 0, .50), (-.28, 0, .52), (-.05, 0, .50), (.18, 0, .51), (.32, 0, .54), (.42, 0, .62))], [.045, .125, .135, .150, .130, .085], "gloss", mask, 26, 34, paint=two)
    # The harness.
    for x, rr in ((.24, .148), (-.02, .139)):
        q.pipe([A + [x, rr * math.sin(t), .515 + rr * math.cos(t)] for t in np.linspace(0, 2 * PI, 25)[:-1]], .012, "fabric", RED, 6, loop=True)
    q.pipe([A + [.24, 0, .665], A + [-.02, 0, .652], A + [-.36, 0, .56]], .011, "fabric", RED, 6)


def husky_head(q, back, mask, at):
    A = np.asarray(at, float)
    dome(q, A + [.03, 0, .03], (.115, .100, .105), "gloss", mask, seg=26, rows=18, paint=lambda c: back if (c[2] - A[2]) > .055 + .55 * max(0, .055 - abs(abs(c[1]) - .0)) * (1 if c[0] > A[0] + .04 else 0) or c[0] < A[0] - .03 else None)
    limb(q, [A + v for v in ((.09, 0, .005), (.17, 0, -.012), (.235, 0, -.018))], [.066, .050, .034], "gloss", mask, 18, 10)
    dome(q, A + [.262, 0, -.004], (.018, .020, .015), "rubber", INK, seg=12, rows=8)
    G = np.array([[A + [.17 + .035 * u + .02 * v, .018 * w, -.050 - .055 * u ** 1.3 + .004] for w in np.linspace(-1, 1, 5)] for u, v in zip(np.linspace(0, 1, 6), np.linspace(0, 1, 6))])
    q.sheet(G, "gloss", "#ff6f86", two=True)
    for s in (-1, 1):
        dome(q, A + [.112, s * .050, .048], (.014, .016, .018), "gloss", "#6fc6f2", seg=12, rows=8)
        dome(q, A + [.121, s * .052, .048], (.008, .009, .011), "rubber", INK, seg=10, rows=6)
        dome(q, A + [.112, s * .036, .085], (.020, .016, .010), "gloss", "#ffffff", seg=10, rows=6)
        solid(q, [(s * .022, .0), (s * .055, .115), (s * .092, .0)], -.018, .018, .008, "gloss", back, axis="x", shape=lambda P: P + A + [-.015, 0, .105])
        solid(q, [(s * .036, .012), (s * .056, .085), (s * .080, .012)], .017, .021, .002, "gloss", "#ffb5bf", axis="x", shape=lambda P: P + A + [-.015, 0, .105])


def Hondenslee(r):
    """Four huskies pull him through the snow. He stands behind on the runners."""
    trim, coat = r.part("Trim"), r.part("Hull", coat=True)
    ASH, IRON = "#e2b679", "#6f767d"
    x0 = -1.55                                             # the middle of the sledge
    for s in (-1, 1):
        y = s * .29
        L = cr([(x0 - 1.18, y, .045), (x0 - .6, y, .030), (x0 + .5, y, .030), (x0 + .88, y, .08), (x0 + 1.05, y, .24), (x0 + .98, y, .40)], 40)
        trim.sweep(L, rrect(-.020, .020, -.014, .014, .005, 3), "wood", ASH, True)
        trim.sweep(L[:30] + [0, 0, -.017], rrect(-.017, .017, -.003, .003, .002, 2), "steel", IRON, True)
        for x in (x0 - .62, x0 - .12, x0 + .38):
            trim.pipe([(x - .02, y, .04), (x + .02, s * .25, .30)], .015, "wood", ASH, 10)
        trim.pipe(cr([(x0 - .74, s * .25, .30), (x0 + .5, s * .25, .30), (x0 + .98, s * .29, .39)], 12), .016, "wood", ASH, 10)
        # The side of the basket: a rail that climbs to his handlebar.
        trim.pipe(cr([(x0 + .98, s * .29, .41), (x0 + .5, s * .285, .50), (x0 - .2, s * .285, .62), (x0 - .66, s * .27, .86), (x0 - .84, s * .22, .985)], 26), .016, "wood", ASH, 10)
        for x in np.linspace(x0 - .5, x0 + .7, 6):
            z = float(lerp([x], [(x0 - .84, .985), (x0 - .66, .86), (x0 - .2, .62), (x0 + .5, .50), (x0 + .98, .41)])[0][0])
            trim.pipe([(x, s * .25, .30), (x - .02, s * .284, z)], .010, "wood", ASH, 8)
            trim.pipe([(x, s * .25, .30), (x + .22, s * .284, max(.44, z - .05))], .004, "fabric", RED, 5)
        solid(trim, [(x0 - 1.02, .045), (x0 - 1.02, .062), (x0 - .74, .062), (x0 - .74, .045)], y - .045, y + .045, .005, "rubber", INK)
        lamp(trim, (x0 + 1.00, s * .29, .44), (1, 0, -.05), .042, "#ffd98a", GOLD, shell=GOLD)
        glowdot(trim, (x0 - .86, s * .24, .90), (-1, 0, 0), .024, "#ff2a1c")
    trim.pipe(cr([(x0 - .84, -.22, .985), (x0 - .90, -.12, 1.02), (x0 - .91, 0, 1.03), (x0 - .90, .12, 1.02), (x0 - .84, .22, .985)], 16), .018, "wood", ASH, 12)
    trim.pipe(cr([(x0 + .98, -.29, .40), (x0 + 1.18, -.16, .38), (x0 + 1.24, 0, .37), (x0 + 1.18, .16, .38), (x0 + .98, .29, .40)], 18), .018, "wood", ASH, 10)
    for y in np.linspace(-.20, .20, 5):
        solid(trim, [(x0 - .72, .305), (x0 - .72, .320), (x0 + .92, .320), (x0 + .92, .305)], y - .035, y + .035, .004, "wood", ASH)
    # In the basket: a cushion for the second one, a red blanket with stars, a chest, a rope.
    limbs = np.linspace(x0 - .62, x0 + .72, 20)
    hull(coat, limbs, [(x0 - .62, .10, .32, .46, 3, 4), (x0 - .50, .235, .32, .55, 3.4, 4), (x0 - .1, .245, .32, .50, 3.4, 4), (x0 + .45, .235, .32, .46, 3.4, 4), (x0 + .66, .19, .32, .42, 3, 4), (x0 + .72, .06, .33, .38, 2.4, 3)], n=34)
    for x, y, k in ((x0 + .10, .13, .05), (x0 + .30, -.10, .06), (x0 + .52, .06, .05), (x0 - .10, -.15, .045)):
        z = float(lerp([x], [(x0 - .62, .46), (x0 - .50, .55), (x0 - .1, .50), (x0 + .45, .46), (x0 + .66, .42)])[0][0])
        badge(trim, star(k), (x, y, z - .004), (0, y * .4, 1), .006, "gloss", SUN, up=(1, 0, 0))
    solid(trim, [(x0 + .74, .32), (x0 + .74, .46), (x0 + .92, .46), (x0 + .92, .32)], -.17, .17, .012, "wood", "#8a5428")
    # The brake of claws, that hangs behind.
    solid(trim, [(x0 - .92, .10), (x0 - .94, .115), (x0 - .72, .14), (x0 - .72, .125)], -.16, .16, .003, "steel", IRON)
    # The line, and the dogs.
    trim.pipe(cr([(x0 + 1.24, 0, .38), (-.1, 0, .40), (.9, 0, .45), (2.2, 0, .47)], 14), .011, "fabric", "#1f8fe0", 8)
    spots = ((.62, -.34, "#3b4048", "#f7f7f5"), (.62, .34, "#7a4a2a", "#fff6ea"), (1.86, -.32, "#8b929b", "#ffffff"), (1.86, .32, "#23262b", "#f7f7f5"))
    for k, (x, y, back, mask) in enumerate(spots):
        n = "ABCD"[k]
        b = r.part("Hond" + n, at=(x, y, 0), move="bob", axis=(0, 0, 1), amount=.022, rate=13., phase=1.4 * k)
        husky(b, back, mask, (x, y, 0))
        b.pipe([(x - .36, y, .56), (x - .62, y * .35, .47)], .008, "fabric", "#1f8fe0", 6)
        h = r.part("Kop" + n, at=(x + .40, y, .62), move="sway", axis=(0, 1, 0), amount=.14, rate=6.5, phase=1.1 * k, on="Hond" + n)
        limb(h, [(x + .34, y, .60), (x + .44, y, .74)], [.090, .075], "gloss", back, 18, 8)
        husky_head(h, back, mask, (x + .47, y, .79))
        t = r.part("Staart" + n, at=(x - .38, y, .56), move="sway", axis=(1, 0, 0), amount=.55, rate=11., phase=.8 * k, on="Hond" + n)
        limb(t, [(x - .37, y, .54), (x - .50, y, .62), (x - .52, y, .78), (x - .40, y, .86), (x - .29, y, .80)], [.035, .055, .060, .050, .012], "gloss", back, 16, 24, paint=lambda c, x=x: "#ffffff" if c[0] > x - .42 and c[2] > .74 else None)
        # Legs: in front and behind, left and right in turn.
        for i, (dx, s, front) in enumerate(((.26, -1, True), (.26, 1, True), (-.27, -1, False), (-.27, 1, False))):
            l = r.part("Poot%s%d" % (n, i), at=(x + dx, y + s * .075, .46), move="sway", axis=(0, 1, 0), amount=.62, rate=13., phase=1.4 * k + (0 if (s > 0) == front else PI), on="Hond" + n)
            if front:
                limb(l, [(x + dx, y + s * .080, .48), (x + dx + .01, y + s * .085, .26), (x + dx, y + s * .085, .06)], [.055, .036, .030], "gloss", mask, 12, 10)
            else:
                limb(l, [(x + dx, y + s * .075, .50), (x + dx + .05, y + s * .090, .32), (x + dx - .06, y + s * .090, .20), (x + dx - .02, y + s * .090, .06)], [.080, .055, .032, .030], "gloss", mask, 12, 14)
            dome(l, (x + dx + .025, y + s * .087, .035), (.055, .036, .035), "gloss", "#ffffff", seg=12, rows=8)
    r.wheels(Part(), [(-.60, -.29, .03), (-.60, .29, .03), (-2.5, -.29, .03), (-2.5, .29, .03)], "Geen")
    r.seat(x0 - .88, 0, .062, 0, False, True, 0.)
    r.grasp("Bars", x0 - .905, 0, 1.03, .14, 0, .0, .29, .062, .8)
    r.guest(x0 - .20, 0, .50, 14)
    r.dog(x0 + .55, 0, .46, 0, "Seat")


def Pistenbully(r):
    """The machine that makes the slopes smooth: broad tracks, a cab full of glass, and a snow cannon behind."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    DK, YEL = "#2b2e32", "#ffd21a"
    belt(r, "Rups", None, -1.65, 1.65, .42, .42, 1.30, 1.02, .22, bar="#c9ced3", high=.075, wheels=4, wheelcol=YEL)
    # The body between the tracks and the wings over them.
    solid(coat, [(-2.05, .55), (-2.05, 1.10), (1.75, 1.10), (2.05, .90), (2.05, .55), (1.80, .40), (-1.85, .40)], -.74, .74, .05)
    for s in (-1, 1):
        solid(coat, [(-2.05, .98), (-2.10, 1.08), (1.70, 1.08), (2.12, .92), (2.10, .84), (1.66, .99)], *sorted((s * .70, s * 1.84)), .025)
        stripes_band(trim, ((-2.0, s * 1.843, 1.0), (1.62, s * 1.843, 1.0)), (0, s, 0), .065)
        lamp(trim, (2.03, s * .52, .74), (1, 0, 0), .085, "#fff6d8", CHROME)
        glowdot(trim, (-2.07, s * .60, .92), (-1, 0, 0), .055, "#ff2a1c")
        # Step and grab rail.
        trim.pipe(rounded_path([(.10, s * 1.20, 1.10), (.10, s * 1.20, 1.95), (.25, s * 1.02, 2.0)], .06), .016, "gloss", YEL, 8)
    # The cab: he sits in the middle, the glass runs down to his feet.
    LV = [(1.10, 1.70, -.52, .92, .30, .12), (1.30, 1.74, -.52, .98, .30, .12), (1.36, 1.74, -.52, .98, .30, .12), (2.52, 1.42, -.50, .90, .30, .12), (2.62, 1.38, -.50, .88, .30, .12)]
    cabin(coat, trim, glass, LV, (1.34, 2.50), side=((-.38, .30), (.42, 1.18)), front=((-.66, .66),), back=((-.60, .60),), thick=.05, inner="#4a5563", sealr=.018, doors=((.36, 1.12, 2.58),))
    lid(coat, (2.62, 1.48, -.56, .92, .34, .16), over=.03, k=(1., .99, .95, .86), dz=(0., .06, .11, .14))
    # A bar with lamps all over the roof: at night this is the brightest thing on the mountain.
    trim.pipe([(1.20, -.86, 2.84), (1.20, .86, 2.84)], .028, "steel", CHROME, 10)
    for y in np.linspace(-.78, .78, 6):
        lamp(trim, (1.22, y, 2.92), (1, 0, -.18), .085, "#fff6d8", CHROME, shell=DK)
    for s in (-1, 1):
        trim.cyl((1.20, s * .74, 2.70), (1.20, s * .74, 2.85), .02, "steel", CHROME, 8)
        lamp(trim, (-.42, s * .70, 2.86), (-1, 0, -.35), .070, "#fff6d8", CHROME, shell=DK)
        q = r.part("Zwaai" + "LR"[s > 0], at=(.30, s * .62, 2.74), move="spin", axis=(0, 0, 1), amount=5., rate=.01)
        q.lathe([(.002, .17), (.06, .16), (.085, .10), (.09, 0)][::-1], "glow", "#ff8a1f", 18, at=(.30, s * .62, 2.74))
        trim.pipe(cr([(1.44, s * .92, 2.30), (1.72, s * 1.22, 2.26), (1.74, s * 1.28, 2.0)], 10), .016, "rubber", INK, 8)
        solid(trim, [(1.71, 1.62), (1.71, 2.06), (1.77, 2.06), (1.77, 1.62)], *sorted((s * 1.17, s * 1.38)), .025, "rubber", INK)
        solid(trim, [(1.702, 1.66), (1.702, 2.02), (1.71, 2.02), (1.71, 1.66)], *sorted((s * 1.195, s * 1.355)), .002, "darkglass", "#b7d7ea")
    # Inside.
    trim.box(-.46, 1.66, -.92, .92, 1.10, 1.13, "rubber", DK, .004)
    solid(trim, [(1.42, 1.13), (1.36, 1.44), (1.44, 1.54), (1.60, 1.52), (1.62, 1.13)], -.46, .46, .03, "gloss", "#4a5563")
    for y, rr, a in ((-.26, .06, .4), (-.10, .06, -.5), (.08, .04, .8), (.20, .04, 0.)):
        gauge(trim, (1.366, y, 1.33), (-.98, 0, -.19), rr, a)
    for y, w_ in ((-.0, .52),):
        seatchair(trim, .62, y, 1.60, w_, .48, .62, 8, "#22252b", YEL)
        trim.lathe([(.20, 0), (.20, .03), (.12, .06), (.10, .34), (.16, .40)], "gloss", DK, 22, at=(.62, y, 1.12))
    for s in (-1, 1):
        seatchair(trim, .02, s * .55, 1.56, .44, .44, .56, 8, "#22252b", None, head=False)
        solid(trim, [(-.18, 1.13), (-.18, 1.48), (.20, 1.48), (.20, 1.13)], s * .55 - .18, s * .55 + .18, .02, "gloss", DK)
        # Joysticks on the arm rests, one of them glowing.
        pad(trim, .44, .86, *sorted((s * .29, s * .37)), 1.78, 1.83, .02, "fabric", DK)
    l = r.part("Stuur", at=(1.12, 0, 1.78), move="steer", axis=(-.66, 0, .75), amount=1.6)
    steering(l, .185, .015, INK, 3, YEL, .84, "rubber", (1.12, 0, 1.78))
    trim.pipe([(1.44, 0, 1.44), (1.13, 0, 1.77)], .024, "rubber", INK, 10)
    # The blade in front: curved, with wings, and it lifts with the button.
    b = r.part("Schuif", at=(2.10, 0, .60), move="arm", axis=(0, 0, 1), amount=.42, coat=True)
    prof = lambda y, k: [(2.62 + .10 * math.cos(t) * 0 - .22 * math.sin(t * 1.0) * k + .02, .10 + .86 * (t / PI)) for t in np.linspace(0, PI, 15)]
    G = []
    for y in np.linspace(-1.95, 1.95, 21):
        e = max(0, abs(y) - 1.45) / .5
        G.append([(2.72 + .34 * e - .24 * math.sin(t) ** 1.0, y, .10 + .82 * t / PI) for t in np.linspace(0, PI, 15)])
    G = np.array(G)
    rows = [np.concatenate([g, (g - [.05, 0, 0])[::-1]]) for g in G]
    skin(b, rows, hard=50)
    bt = r.part("SchuifIn", at=(2.10, 0, .60), move="arm", axis=(0, 0, 1), amount=.42)
    bt.pipe(G[:, -1] + [-.025, 0, .015], .030, "gloss", YEL, 10)
    bt.pipe(G[:, 0] + [-.025, 0, 0], .028, "steel", SILVER, 10)
    for s in (-1, 1):
        bt.pipe([(2.02, s * .50, .62), (2.50, s * .62, .45)], .055, "gloss", YEL, 12)
        bt.pipe([(2.02, s * .40, .92), (2.48, s * .46, .74)], .035, "steel", CHROME, 12)
    # Behind: the roller that leaves ribs in the snow, and the cannon.
    f = r.part("Frees", at=(-2.55, 0, .34), move="drive", axis=(0, 1, 0), amount=3.)
    f.cyl((-2.55, -1.75, .34), (-2.55, 1.75, .34), .17, "steel", STEEL, 20)
    for k in range(44):
        a = 2.4 * k
        y = -1.70 + 3.40 * k / 43
        f.cyl((-2.55 + .16 * math.cos(a), y, .34 + .16 * math.sin(a)), (-2.55 + .27 * math.cos(a), y, .34 + .27 * math.sin(a)), .022, "gloss", YEL, 5, r2=.010)
    solid(coat, [(-2.95, .42), (-2.90, .64), (-2.62, .74), (-2.28, .68), (-2.20, .54), (-2.55, .62)], -1.85, 1.85, .02)
    G = np.array([[(-2.90 - .30 * u, y, .46 - .40 * u) for u in np.linspace(0, 1, 5)] for y in np.linspace(-1.84, 1.84, 26)])
    trim.sheet(G, "rubber", INK, two=True)
    for s in (-1, 1):
        trim.pipe([(-2.02, s * .45, .80), (-2.60, s * .60, .70)], .045, "gloss", YEL, 12)
    c = np.array([-1.40, 0, 1.78])
    trim.lathe([(.34, 0), (.34, .05), (.16, .10), (.14, .34)], "gloss", DK, 28, at=(-1.40, 0, 1.09))
    d = np.array([-.80, 0, .60])
    d /= np.linalg.norm(d)
    q = Part()
    q.lathe([(.36, -.34), (.40, -.32), (.42, -.10), (.40, .30), (.43, .36), (.40, .37), (.36, .30), (.375, -.10), (.36, -.34)], "gloss", YEL, 48)
    for k in range(18):
        a = 2 * PI * k / 18
        q.cyl((.405 * math.cos(a), .405 * math.sin(a), .33), (.375 * math.cos(a), .375 * math.sin(a), .43), .012, "steel", CHROME, 6)
    for k in range(5):
        a = 2 * PI * k / 5
        q.cyl((0, 0, -.20), (.37 * math.cos(a), .37 * math.sin(a), -.20), .015, "steel", STEEL, 8)
    q.lathe([(.002, -.30), (.10, -.26), (.12, -.05), (.10, .08), (.002, .12)][::-1], "gloss", RED, 24)
    trim.put(q, (c,), R=aim(d))
    v = r.part("Ventilator", at=tuple(c + d * .10), move="spin", axis=tuple(d), amount=3., rate=30.)
    o = Part()
    for k in range(7):
        a = 2 * PI * k / 7
        rows = []
        for t in np.linspace(.09, .35, 6):
            tw = .95 - 1.2 * t
            e = oval(.070, .008, 2, 12)
            P = np.column_stack([e[:, 0] * math.cos(tw) - e[:, 1] * math.sin(tw), np.full(12, t), e[:, 0] * math.sin(tw) + e[:, 1] * math.cos(tw)])
            rows.append(np.column_stack([P[:, 0] * math.cos(a) - P[:, 1] * math.sin(a), P[:, 0] * math.sin(a) + P[:, 1] * math.cos(a), P[:, 2]]))
        skin(o, rows, "gloss", WHITE_ if k % 2 else "#5fd4ff")
    v.put(o, (c + d * .10,), R=aim(d))
    for s in (-1, 1):
        solid(trim, [(-1.62, 1.12), (-1.50, 1.78), (-1.30, 1.78), (-1.18, 1.12)], *sorted((s * .43, s * .48)), .015, "gloss", DK)
    r.wheels(Part(), [(1.60, -1.30, .42), (1.60, 1.30, .42), (-1.60, -1.30, .42), (-1.60, 1.30, .42)], "Geen")
    r.seat(.64, 0, 1.60, 8, True)
    r.grasp("Wheel", 1.12, 0, 1.78, .185, 41, .50, .10, 1.14)
    r.guest(.04, -.55, 1.56, 8)
    r.guest(.04, .55, 1.56, 8)
    r.dog(-1.90, .45, 1.11)


def Rupsauto(r):
    """Two cabins on rubber tracks, one behind the other: through snow, swamp and water."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    DK, OR = "#2b2e32", "#ff8a1f"
    def box(c, t, g, x0, x1, front):
        # A tub like a boat below, windows above.
        LV = [(.46, x1 - .30, x0 + .10, .50, .10, .08), (.72, x1 - .04, x0 + .02, .86, .14, .12), (1.02, x1, x0, .90, .16, .12), (1.10, x1 - .02, x0, .90, .16, .12), (1.88, x1 - (.34 if front else .06), x0 + .04, .84, .16, .12), (1.98, x1 - (.34 if front else .08), x0 + .05, .82, .16, .12)]
        side = ((x0 + .22, x0 + .92), (x0 + 1.04, x1 - .52)) if front else ((x0 + .20, x0 + 1.0), (x0 + 1.14, x1 - .24))
        cabin(c, t, g, LV, (1.12, 1.86), side=side, front=((-.66, -.03), (.03, .66)) if front else (), back=((-.55, .55),), thick=.045, inner="#cfd8c4", sealr=.016, doors=((x0 + .98, .60, 1.92),) if front else ())
        lid(c, (1.98, x1 - (.34 if front else .08), x0 + .05, .82, .18, .14), over=.02, k=(1., .98, .93, .84), dz=(0., .045, .075, .09))
        t.box(x0 + .10, x1 - .10, -.84, .84, .70, .73, "rubber", DK, .004)
        z = 1.045
        L = [(x1 - .05, 0, z)]
        for s in (-1, 1):
            t.pipe([(x0 + .12, s * .915, z), (x1 - .16, s * .915, z)], .022, "rubber", INK, 8)
            # Orange floats along the side.
            limb(t, [(x0 + .20, s * .93, .84), (x0 + .32, s * .97, .84), (x1 - .34, s * .97, .84), (x1 - .22, s * .93, .84)], [.03, .085, .085, .03], "gloss", OR, 18, 14)
            for x in np.linspace(x0 + .5, x1 - .5, 3):
                t.pipe([(x, s * .97 + .090 * math.cos(b), .84 + .090 * math.sin(b)) for b in np.linspace(0, 2 * PI, 17)[:-1]], .008, "fabric", WHITE_, 5, loop=True)
    box(coat, trim, glass, -1.45, 1.75, True)
    belt(r, "Rups", None, -1.0, 1.05, .34, .34, .62, .46, .17, col="#202226", bar="#3a3f45", high=.045, wheels=4, wheelcol="#cfd8c4")
    # The nose: lamps, a winch, the spare anchor, a roof rack with a canoe... and a horn as big as his head.
    for s in (-1, 1):
        lamp(trim, (1.735, s * .60, .90), (1, 0, 0), .10, "#fff6d8", CHROME)
        glowdot(trim, (1.70, s * .78, .90), (1, s * .3, 0), .032, "#ff9a1c")
        glowdot(trim, (-1.462, s * .70, .92), (-1, 0, 0), .05, "#ff2a1c")
        trim.pipe(cr([(1.52, s * .86, 1.14), (1.70, s * 1.02, 1.18), (1.70, s * 1.05, 1.32)], 9), .012, "rubber", INK, 8)
        solid(trim, [(1.67, 1.24), (1.67, 1.52), (1.72, 1.52), (1.72, 1.24)], *sorted((s * .99, s * 1.13)), .02, "rubber", INK)
        solid(trim, [(1.663, 1.265), (1.663, 1.495), (1.67, 1.495), (1.67, 1.265)], *sorted((s * 1.005, s * 1.115)), .002, "darkglass", "#b7d7ea")
        trim.pipe([(-1.20, s * .62, 2.06), (-1.20, s * .62, 2.18), (.95, s * .62, 2.18), (.95, s * .62, 2.06)], .014, "steel", CHROME, 8)
    for x in np.linspace(-1.20, .95, 6):
        trim.pipe([(x, -.62, 2.18), (x, .62, 2.18)], .012, "steel", CHROME, 8)
    solid(trim, [(1.70, .60), (1.72, .78), (1.86, .78), (1.86, .62)], -.30, .30, .02, "gloss", DK)
    trim.cyl((1.80, -.20, .70), (1.80, .20, .70), .055, "fabric", "#d9b27a", 18)
    solid(trim, [(1.86, .64), (1.86, .74), (1.92, .74), (1.92, .64)], -.05, .05, .01, "gloss", RED)
    q = Part()
    q.lathe([(.035, -.40), (.040, -.10), (.065, .10), (.13, .25), (.20, .32), (.195, .325), (.11, .24), (.002, .05)], "steel", GOLD, 32)
    trim.put(q, ((.72, -.30, 2.30),), R=FW)
    trim.put(q, ((.60, .06, 2.28),), R=FW, scale=.8)
    for k, (x, y, c) in enumerate(((-.85, -.25, "#1f8fe0"), (-.40, .30, RED), (-.95, .32, "#36b24a"))):
        solid(trim, [(x - .22, 2.20), (x - .22, 2.36), (x + .22, 2.36), (x + .22, 2.20)], y - .17, y + .17, .03, "fabric", c)
        for d in (-.10, .10):
            trim.pipe([(x + d, y - .175, 2.21), (x + d, y - .175, 2.365), (x + d, y + .175, 2.365), (x + d, y + .175, 2.21)], .008, "fabric", "#7a4a2a", 5)
    # Exhaust upwards, for the water.
    trim.cyl((1.10, .84, 1.02), (1.10, .90, 1.02), .05, "steel", STEEL, 14)
    trim.pipe(cr([(1.10, .92, 1.02), (1.10, .96, 1.10), (1.10, .96, 2.30)], 10), .035, "steel", CHROME, 16)
    # Inside.
    solid(trim, [(1.36, .73), (1.30, 1.10), (1.38, 1.18), (1.62, 1.14), (1.66, .73)], -.82, .82, .03, "gloss", "#5b6b52")
    for y, rr, a in ((-.52, .06, .4), (-.36, .06, -.5), (-.20, .038, .8)):
        gauge(trim, (1.302, y, 1.00), (-.987, 0, -.16), rr, a)
    for y in (-.42, .42):
        seatchair(trim, .62, y, .98, .50, .46, .52, 8, "#5b3a1f", OR, head=False)
        solid(trim, [(.40, .73), (.40, .90), (.82, .90), (.82, .73)], y - .20, y + .20, .02, "gloss", DK)
    trim.pipe([(1.36, -.42, 1.04), (1.12, -.42, 1.24)], .022, "rubber", INK, 10)
    w = r.part("Stuur", at=(1.10, -.42, 1.255), move="steer", axis=(-.66, 0, .75), amount=2.2)
    steering(w, .19, .015, INK, 3, OR, .84, "rubber", (1.10, -.42, 1.255))
    for s in (-1, 1):
        solid(trim, [(-1.30, .73), (-1.30, .96), (.05, .96), (.05, .73)], *sorted((s * .42, s * .82)), .02, "gloss", DK)
        pad(trim, -1.30, .05, *sorted((s * .40, s * .82)), .96, 1.03, .03, "fabric", "#5b3a1f")
    # The joint between the two.
    trim.pipe([(-1.45, 0, .62), (-2.05, 0, .62)], .07, "steel", STEEL, 14)
    trim.ball((-2.05, 0, .62), .10, "gloss", OR, 18, 12)
    p = r.part("Aanhang", move="wagon", amount=1, phase=1., rate=3.9)
    g = r.part("AanhangRuit", on="Aanhang", clear=True)
    cc = r.part("AanhangKap", on="Aanhang", coat=True)
    box(cc, p, g, -1.45, 1.45, False)
    belt(r, "RupsB", None, -1.0, 1.0, .34, .34, .62, .46, .17, col="#202226", bar="#3a3f45", high=.045, wheels=4, wheelcol="#cfd8c4", on="Aanhang")
    p.pipe([(1.40, 0, .62), (1.85, 0, .62)], .06, "steel", STEEL, 14)
    for s in (-1, 1):
        glowdot(p, (-1.462, s * .70, .92), (-1, 0, 0), .05, "#ff2a1c")
        solid(p, [(-1.25, .73), (-1.25, .96), (1.20, .96), (1.20, .73)], *sorted((s * .42, s * .82)), .02, "gloss", DK)
        pad(p, -1.25, 1.20, *sorted((s * .40, s * .82)), .96, 1.03, .03, "fabric", "#5b3a1f")
        number(p, "12", (.0, s * .915, .60), (0, s, 0), .001, INK, WHITE_) if False else None
    # A propeller behind, for the water.
    v = r.part("Schroef", at=(-1.60, 0, .46), move="spin", axis=(1, 0, 0), amount=2., rate=18., on="Aanhang")
    for k in range(3):
        a = 2 * PI * k / 3
        dome(v, (-1.60, .10 * math.cos(a), .46 + .10 * math.sin(a)), (.025, .075, .045), "steel", GOLD, R=np.array([[1., 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]]), seg=14, rows=8)
    v.cyl((-1.64, 0, .46), (-1.45, 0, .46), .03, "steel", GOLD, 14)
    r.wheels(Part(), [(1.2, -.73, .34), (1.2, .73, .34), (-1.2, -.73, .34), (-1.2, .73, .34)], "Geen")
    r.seat(.64, -.42, .98, 8, True)
    r.grasp("Wheel", 1.10, -.42, 1.255, .19, 42, .50, .10, .74)
    r.guest(.64, .42, .98, 8)
    r.dog(-.60, 0, .735)


def Zwaan(r):
    """A pedal boat that is a swan, with a crown. Whoever sits beside him pedals along."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    WL = -.13
    T = [(-1.55, .03, .52, .62, 2, 2), (-1.45, .20, .30, .72, 2, 2.2), (-1.15, .52, -.10, .74, 2.2, 2.6), (-.70, .78, -.30, .66, 2.4, 3), (0, .86, -.34, .60, 2.6, 3), (.60, .74, -.30, .62, 2.4, 2.8), (1.05, .46, -.14, .66, 2.2, 2.4), (1.32, .20, .08, .62, 2, 2), (1.40, .03, .24, .48, 2, 2)]
    edge = carve(coat, trim, np.linspace(-1.55, 1.40, 60), T, -.86, .78, .66, .08, inner="#bfe3f2", inmat="gloss", n=48, power=3.6)
    trim.pipe(edge + [0, 0, .008], .035, "gloss", "#ffd98a", 12, loop=True)
    # Neck and head.
    neck = cr([(1.02, 0, .36), (1.22, 0, .66), (1.30, 0, 1.00), (1.20, 0, 1.36), (1.06, 0, 1.70), (1.10, 0, 2.02), (1.32, 0, 2.18), (1.52, 0, 2.10), (1.62, 0, 2.03)], 60)
    rad = lerp(np.linspace(0, 1, 60), [(0, .32), (.14, .20), (.30, .125), (.50, .098), (.66, .100), (.78, .135), (.88, .150), (.95, .115), (1., .060)])[:, 0]
    limb(coat, neck, rad, seg=28, up=(0, 1, 0))
    hull(trim, np.linspace(1.56, 1.96, 14), [(1.56, .072, 1.955, 2.085, 2, 2.4), (1.70, .070, 1.945, 2.045, 2.2, 2.6), (1.86, .062, 1.925, 1.985, 2.4, 2.6), (1.94, .035, 1.922, 1.955, 2, 2), (1.96, .006, 1.93, 1.945, 2, 2)], "gloss", "#ff8a1f", 24)
    dome(trim, (1.57, 0, 2.115), (.07, .055, .035), "rubber", INK, seg=16, rows=8)
    for s in (-1, 1):
        limb(trim, [(1.60, s * .058, 2.08), (1.50, s * .115, 2.12), (1.42, s * .135, 2.15)], [.022, .026, .010], "rubber", INK, 10, 8)
        dome(trim, (1.41, s * .128, 2.165), (.030, .016, .034), "rubber", INK, seg=14, rows=8)
        dome(trim, (1.422, s * .140, 2.178), (.009, .006, .010), "gloss", WHITE_, seg=8, rows=6)
        for k in range(3):
            limb(trim, [(1.40 - .01 * k, s * .132, 2.195), (1.395 - .02 * k, s * (.155 + .006 * k), 2.225 + .008 * k)], [.005, .002], "rubber", INK, 6)
        # Wings of three rows of feathers that lift when it goes.
        w = r.part("Vleugel" + "LR"[s > 0], at=(.45, s * .80, .42), move="act", axis=(1, 0, 0), amount=-s * .75, rate=3., coat=True)
        for row, (n, L, z, d) in enumerate(((9, .74, .30, .0), (8, .56, .44, .035), (6, .38, .56, .065))):
            for k in range(n):
                u = k / (n - 1)
                x = .52 - 1.02 * u
                a0 = np.array([x, s * (.80 + d), z + .10 * u])
                e = a0 + np.array([-L * (.6 + .4 * u), s * (.10 - .02 * row), .06 + .26 * u])
                limb(w, [a0 + [.05, 0, 0], (a0 + e) / 2 + [0, s * .05, .01], e], [.045, .085 - .012 * row, .016], "gloss", WHITE, 12, 10, squash=.32, up=(0, 0, 1))
    # The tail: a fan.
    for k in range(7):
        a = (k - 3) / 3 * .75
        limb(coat, [(-1.30, .18 * math.sin(a) * 2, .62), (-1.62, .42 * math.sin(a), .84 - .05 * abs(a)), (-1.86, .66 * math.sin(a), 1.02 - .16 * abs(a))], [.075, .080, .012], "gloss", WHITE, 12, 12, squash=.45)
    # The crown.
    q = Part()
    q.lathe([(.095, 0), (.100, .010), (.100, .045), (.092, .050), (.090, .005), (.095, 0)], "steel", GOLD, 28)
    for k in range(7):
        a = 2 * PI * k / 7
        c = np.array([.096 * math.cos(a), .096 * math.sin(a), .045])
        q.cyl(c, c + [.02 * math.cos(a), .02 * math.sin(a), .080], .022, "steel", GOLD, 8, r2=.004)
        q.ball(c + [.021 * math.cos(a), .021 * math.sin(a), .085], .013, "gloss", ("#ff5f8f", "#5fd4ff", "#ffffff")[k % 3], 10, 6)
        q.ball((.101 * math.cos(a + .45), .101 * math.sin(a + .45), .026), .011, "gloss", RED, 10, 6)
    trim.put(q, ((1.300, 0, 2.262),), R=aim((-.10, 0, 1)))
    # Seats side by side, pedals, a wheel, hearts on the side.
    for y in (-.31, .31):
        pad(trim, -.66, -.18, y - .25, y + .25, .28, .40, .05, "gloss", "#ff5f8f")
        pad(trim, -.78, -.66, y - .25, y + .25, .36, .88, .05, "gloss", "#ff5f8f", shape=lambda P: np.column_stack([P[:, 0] - .15 * (P[:, 2] - .36), P[:, 1], P[:, 2]]))
        c = r.part("Trappers" + "LR"[y > 0], at=(.36, y, .28), move="drive", axis=(0, 1, 0), amount=1.1)
        for s, ph in ((-1, 0), (1, PI)):
            c.pipe([(.36, y + s * .05, .28), (.36 + .12 * math.cos(ph), y + s * .06, .28 + .12 * math.sin(ph))], .012, "steel", CHROME, 8)
            c.box(.36 + .12 * math.cos(ph) - .04, .36 + .12 * math.cos(ph) + .04, *sorted((y + s * .06, y + s * .15)), .268, .292, "gloss", "#ffd98a", .005)
        c.cyl((.36, y - .06, .28), (.36, y + .06, .28), .022, "steel", CHROME, 14)
        for s in (-1, 1):
            solid(trim, [(.31, .08), (.34, .30), (.38, .30), (.41, .08)], y + s * .022 - .006, y + s * .022 + .006, .003, "steel", CHROME)
    H = np.array([(.16 * math.sin(t) ** 3, (.13 * math.cos(t) - .05 * math.cos(2 * t) - .02 * math.cos(3 * t) - .01 * math.cos(4 * t))) for t in np.linspace(0, 2 * PI, 41)[:-1]])
    solid(trim, [(.58, .55), (.56, .80), (.62, .86), (.74, .84), (.78, .55)], -.26, .26, .025, "gloss", "#ffffff")
    badge(trim, H * .8, (.556, 0, .74), (-1, 0, .05), .008, "gloss", "#ff5f8f")
    trim.pipe([(.60, 0, .80), (.42, 0, .92)], .018, "steel", CHROME, 10)
    w = r.part("Stuur", at=(.40, 0, .93), move="steer", axis=(-.80, 0, .60), amount=1.8)
    steering(w, .17, .014, "#ffd98a", 4, "#ff5f8f", .64, "gloss", (.40, 0, .93))
    for s in (-1, 1):
        lamp(trim, (1.27, s * .20, .52), (1, s * .3, 0), .055, "#fff6d8", GOLD, shell=GOLD)
        glowdot(trim, (-1.40, s * .20, .56), (-1, s * .3, 0), .032, "#ff2a1c", ring=GOLD)
    # The paddle wheel under its tail.
    p = r.part("Rad", at=(-1.02, 0, -.02), move="drive", axis=(0, 1, 0), amount=2.4)
    for k in range(8):
        a = 2 * PI * k / 8
        p.box(-.10, .10, -.22, .22, .24, .26, "gloss", "#ffd98a", .004, R=None) if False else None
        c, e = math.cos(a), math.sin(a)
        o = Part()
        o.box(.12, .30, -.20, .20, -.010, .010, "gloss", "#ffd98a", .004)
        p.put(o, ((-1.02, 0, -.02),), R=np.array([[c, 0, -e], [0, 1., 0], [e, 0, c]]))
    p.cyl((-1.02, -.24, -.02), (-1.02, .24, -.02), .05, "steel", CHROME, 14)
    r.seat(-.40, -.31, .40, 8, True)
    r.grasp("Wheel", .40, 0, .93, .17, 53, .70, .10, .30)
    r.guest(-.40, .31, .40, 8)
    r.dog(-1.02, 0, .74, 0, "Seat")


def Kajak(r):
    """Long and narrow. The paddle dips left and right, and he can roll right round."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-2.12, .012, .14, .30, 2, 2), (-1.95, .07, .00, .29, 2, 2.2), (-1.3, .21, -.15, .24, 2.2, 2.4), (-.5, .325, -.21, .235, 2.4, 2.8), (0, .345, -.22, .245, 2.4, 2.8), (.6, .315, -.21, .27, 2.2, 2.6), (1.4, .19, -.15, .26, 2, 2.2), (1.95, .065, .01, .30, 2, 2), (2.12, .012, .16, .33, 2, 2)]
    edge = carve(coat, trim, np.linspace(-2.12, 2.12, 74), T, -.52, .48, .225, -.07, inner="#22252b", n=44)
    trim.pipe(edge + [0, 0, .010], .022, "rubber", INK, 10, loop=True)
    at_ = lambda x: lerp([x], T)[0]
    def on(x, t, d=.003):
        w, lo, hi, p1, p2 = at_(x)
        return np.array([x, (w + d) * math.copysign(abs(math.sin(t)) ** (2 / p1), t), (lo + hi) / 2 + ((hi - lo) / 2 + d) * abs(math.cos(t)) ** (2 / p1)])
    # Rays over both ends, a seam all round.
    for s in (-1, 1):
        for sx in (-1, 1):
            for k, c in enumerate(("#ffffff", "#ffd23f", "#ffffff")):
                G = np.array([[on(sx * x, s * (.10 + .34 * k + dt * (1 - .5 * u))) for dt in np.linspace(0, .20, 5)] for x, u in zip(np.linspace(.78, 2.05, 30), np.linspace(1, 0, 30))])
                trim.sheet(G, "gloss", c, two=True)
        L = np.array([[x, s * (at_(x)[0] + .003), (at_(x)[1] + at_(x)[2]) / 2] for x in np.linspace(-2.08, 2.08, 50)])
        trim.pipe(L, .008, "gloss", "#ffffff", 6)
        # Rope through rings, handles.
        for sx in (-1, 1):
            L = [on(sx * x, s * 1.0, .012 + .012 * (k % 2)) for k, x in enumerate(np.linspace(.75, 1.95, 9))]
            trim.pipe(cr(L, 30), .005, "fabric", INK, 6)
    for sx in (-1, 1):
        a = on(sx * 1.98, 0)
        trim.pipe(cr([a, a + [sx * .06, 0, .06], a + [sx * .14, 0, .02]], 8), .006, "fabric", INK, 6)
        trim.cyl(a + [sx * .14, -.045, .02], a + [sx * .14, .045, .02], .011, "gloss", RED, 10)
        # A hatch with a net before it.
        q = Part()
        q.lathe([(.135, 0), (.140, .010), (.125, .020), (.002, .024)], "rubber", INK, 30)
        trim.put(q, (on(sx * 1.12, 0, -.004),), R=aim(on(sx * 1.12, 0) - [sx * 1.12 + sx * -.02, 0, 0]) if False else np.eye(3))
        for k in range(4):
            x = sx * (.66 + .06 * k)
            trim.pipe([on(x, t, .008) for t in np.linspace(-.75, .75, 9)], .0045, "fabric", RED if k % 2 else INK, 5)
    # The seat with a back, foot rests, a cloth that closes round him.
    pad(trim, -.36, .02, -.19, .19, -.07, .0, .03, "fabric", "#ff7f11")
    pad(trim, -.44, -.36, -.18, .18, -.04, .30, .03, "fabric", "#22252b", shape=lambda P: np.column_stack([P[:, 0] - .15 * (P[:, 2] + .04), P[:, 1], P[:, 2]]))
    lamp(trim, on(1.72, 0, .0) + [0, 0, .035], (1, 0, .02), .030, "#fff6d8", CHROME, shell=INK)
    glowdot(trim, on(-1.80, 0, .004), (-.3, 0, 1), .022, "#ff2a1c")
    # The paddle: it goes with his hands.
    c0 = np.array([.24, 0, .52])
    p = r.part("Peddel", at=tuple(c0), move="sway", axis=(1, 0, 0), amount=.62, rate=4.2)
    p.cyl(c0 - [0, .92, 0], c0 + [0, .92, 0], .0155, "gloss", INK, 14)
    for s in (-1, 1):
        for y in (.24, .31):
            pass
        p.cyl(c0 + [0, s * .24, 0], c0 + [0, s * .38, 0], .0195, "rubber", "#5fd4ff", 14)
        p.lathe([(.016, 0), (.034, .004), (.016, .010)], "rubber", INK, 16, at=(0, 0, 0)) if False else None
        rows = []
        for u in np.linspace(0, 1, 16):
            w = .092 * math.sin(PI * min(1, .10 + u * .84)) ** .62
            o = oval(w, .0065 + .012 * (1 - u) ** 2, 2.4, 18)
            rows.append(np.column_stack([c0[0] + o[:, 1] + .025 * (o[:, 0] / .1) ** 2, np.full(18, s * (.88 + .46 * u)), c0[2] + o[:, 0]]))
        skin(p, rows, "gloss", "#ffd23f", True, lambda c: "#ff4d6d" if abs(c[1]) > 1.22 else None)
    r.seat(-.18, 0, .0, 6, True)
    r.grasp("Levers", .24, 0, .52, .31, 0, .62, .10, -.10, .8)
    r.dog(.98, 0, .275, 0, "Seat")


def sail_(p, pts, cols, nu=12, nv=26, belly=0., flutter=.35, slant=.0):
    """A sail between a front edge and a back edge: pts(u, v) -> point, u from mast to end, v from foot to top. cols(v, u) -> colour."""
    G = np.array([[pts(u, v) for u in np.linspace(0, 1, nu + 1)] for v in np.linspace(0, 1, nv + 1)])
    C = np.array([[np.append(rgb(cols((j + .5) / nv, (i + .5) / nu))[:3], 1. - flutter * ((i + .5) / nu) ** 2) for i in range(nu)] for j in range(nv)])
    p.sheet(G, "cloth", C, two=True)
    return G


RAINBOW = ("#e8332c", "#ff8a1f", "#ffd23f", "#36b24a", "#1f8fe0", "#5a3fc0", "#d63fa8")


def Catamaran(r):
    """Two narrow hulls, a net between them to lie on, and a rainbow for a sail."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-2.55, .05, .10, .34, 2, 2), (-2.45, .12, -.06, .36, 2.2, 2.2), (-1.5, .185, -.24, .37, 2.4, 2.2), (0, .200, -.30, .36, 2.4, 2.1), (1.4, .165, -.24, .37, 2.2, 2), (2.3, .085, -.02, .40, 2, 2), (2.62, .015, .16, .42, 2, 2)]
    for s in (-1, 1):
        hull(coat, np.linspace(-2.55, 2.62, 44), T, n=36, lift=lambda x, s=s: (s * 1.18, 0))
        G = np.array([[(x, s * 1.18 + d * lerp([x], T)[0][0] * .80, lerp([x], T)[0][2] - .012) for d in np.linspace(-1, 1, 5)] for x in np.linspace(-2.40, 2.35, 24)])
        trim.sheet(G + [0, 0, .010], "rubber", "#f3efe4", two=True)
        # A wave along the side.
        for d in (-1, 1):
            G = np.array([[(x, s * 1.18 + d * (lerp([x], T)[0][0] * (1 - (abs(z - .05) / .32) ** 2.4 * .5) + .004), z) for z in (.12 + .05 * math.sin(x * 3.2), .20 + .05 * math.sin(x * 3.2))] for x in np.linspace(-2.3, 2.3, 50)])
            trim.sheet(G, "gloss", "#ffffff", two=True)
        # Rudder that turns.
        q = r.part("Roer" + "LR"[s > 0], at=(-2.56, s * 1.18, .2), move="steer", axis=(0, 0, 1), amount=-.8)
        solid(q, [(-2.60, -.62), (-2.72, -.10), (-2.72, .40), (-2.58, .40), (-2.54, -.10), (-2.50, -.58)], s * 1.18 - .014, s * 1.18 + .014, .010, "gloss", "#ffffff")
        trim.pipe([(-2.55, s * 1.18, .30), (-2.58, s * 1.18, .46)], .02, "steel", CHROME, 8)
        q.pipe([(-2.62, s * 1.18, .44), (-2.10, s * 1.05, .52)], .015, "steel", CHROME, 8)
        lamp(trim, (2.42, s * 1.18, .455), (1, 0, 0), .040, "#fff6d8", CHROME, shell="#ffffff")
        glowdot(trim, (-2.50, s * 1.18, .375), (-1, 0, .4), .028, "#ff2a1c")
        # Stays.
        trim.cyl((.95, s * 1.16, .38), (.62, 0, 5.4), .006, "steel", SILVER, 5)
    trim.pipe([(-2.12, -1.05, .52), (-2.12, 1.05, .52)], .014, "steel", CHROME, 8)
    for x in (-1.65, .85):
        trim.pipe(cr([(x, -1.18, .38), (x, -.8, .44), (x, 0, .47), (x, .8, .44), (x, 1.18, .38)], 16), .042, "steel", CHROME, 14)
    trim.pipe([(2.40, -1.18, .42), (2.40, 1.18, .42)], .026, "steel", CHROME, 10)
    # The trampoline, laced on, with a big sun on it.
    def bed(x, y):
        return .44 - .035 * (1 - ((x + .40) / 1.25) ** 2) * (1 - (y / 1.0) ** 2) + .03 * (1 - (abs(y)) ** 2)
    G = np.array([[(x, y, bed(x, y)) for y in np.linspace(-1.0, 1.0, 29)] for x in np.linspace(-1.60, .80, 33)])
    trim.sheet(G, "fabric", "#2b3a55", two=True)
    # The sun on it: cut out of cloth, so that its edges are sharp.
    def lay(outline, col, up):
        P = np.array(outline)
        c = P.mean(0)
        for d in (1, -1):
            trim.sheet(np.array([[(x, y, bed(x, y) + d * up) for x, y in c + (P - c) * k] for k in np.linspace(0, 1, 6)]), "fabric", col, closed_v=True, two=True)
    for k in range(12):
        a0 = 2 * PI * k / 12
        lay([(-.40 + q_ * math.cos(a0 + e), q_ * math.sin(a0 + e)) for q_, e in ((.40, -.17), (.55, -.10), (.76, 0), (.55, .10), (.40, .17))], "#ff8a1f", .006)
    lay([(-.40 + .34 * math.cos(t), .34 * math.sin(t)) for t in np.linspace(0, 2 * PI, 37)[:-1]], "#ffd23f", .007)
    for s in (-1, 1):
        for x in np.linspace(-1.55, .75, 16):
            trim.pipe([(x, s * .99, .43), (x + .05, s * 1.08, .385)], .005, "fabric", WHITE_, 5)
        trim.pipe([(-1.60, s * 1.0, .435), (.80, s * 1.0, .435)], .012, "fabric", WHITE_, 6)
    # Mast and sails.
    m0 = (.70, 0., .50)
    trim.lathe([(.07, -.04), (.07, .02), (.05, .06), (.045, .08)], "steel", CHROME, 20, at=m0)
    m = r.part("Mast", at=m0, move="boom", axis=(0, 0, 1), amount=-1.)
    top = 6.3
    trim.pipe(cr([(.70, 0, .50), (.70, 0, 3.0), (.62, 0, top)], 14), .042, "steel", "#e8edf0", 16)
    trim.pipe(cr([(.62, 0, 6.28), (.60, 0, 6.42)], 4), .008, "steel", CHROME, 6)
    flag(trim, (.60, 0, 6.42), .34, .16, pattern=lambda u, v: RAINBOW[int(u * 7) % 7])
    m.pipe([(.64, 0, 1.18), (-1.75, 0, 1.24)], .034, "steel", "#e8edf0", 14)
    def P(u, v):
        z = 1.26 + (top - .12 - 1.26) * v
        lead = .655 - .08 * max(0, v - .4)
        tail = -1.70 + .25 * v + 1.60 * v ** 2.6 - .10 * math.sin(PI * v)
        return (lead + (tail - lead) * u, 0., z + .05 * u * (1 - v))
    sail_(m, P, lambda v, u: RAINBOW[min(6, int(7 * v))], 12, 35)
    for v in (.15, .32, .48, .64, .80):
        q = np.array([P(u, v) for u in np.linspace(0, 1, 8)])
        for s in (-1, 1):
            m.pipe(q + [0, s * .010, 0], .007, "gloss", "#ffffff", 5)
    j = r.part("Fok", at=(2.36, 0, .50), move="boom", axis=(-.31, 0, .95), amount=-.55)
    def Q(u, v):
        a, b = np.array([2.34, 0, .62]), np.array([.74, 0, 5.1])
        f = a + (b - a) * v
        t = np.array([.72 - .02 * v, 0, .98 + 4.12 * v])
        t[0] = .80 + (.74 - .80) * v
        return f + (t - f) * u * (1 - v * .98)
    sail_(j, Q, lambda v, u: "#ffffff" if int(v * 6) % 2 else "#ff3d7f", 8, 24, flutter=.25)
    trim.cyl((2.38, 0, .45), (.66, 0, 5.3), .007, "steel", SILVER, 5)
    # The line he holds, a tiller he steers with, two cushions, a drink on a string.
    p = r.part("Helm", at=(-2.10, 0, .52), move="steer", axis=(0, 0, 1), amount=-.6)
    p.pipe(cr([(-2.10, 0, .53), (-1.60, -.10, .72), (-1.18, -.20, .84)], 10), .014, "gloss", "#ffffff", 10)
    p.cyl((-1.30, -.17, .80), (-1.16, -.205, .845), .020, "rubber", INK, 12)
    trim.pipe(cr([(-.55, 0, 1.22), (-.62, .12, .95), (-.72, .15, .82)], 8), .008, "fabric", RED, 6)
    for y, c in ((-.42, "#ff5f8f"), (.42, "#5fd4ff")):
        cushion(trim, (-.92, y, .47), (.24, .24, .045), c)
    r.seat(-.92, -.42, .51, 6, True)
    r.grasp("Levers", -.70, -.30, .80, .16, 0, .46, .12, -.06, .5)
    r.guest(-.92, .42, .51, 6)
    r.dog(.35, 0, .45)


def Vleugelboot(r):
    """It climbs out of the water onto its wings, and then it flies."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    GOLD_ = "#e0a93a"
    T = [(-4.10, 1.10, -.20, .92, 5, 3), (-3.6, 1.22, -.32, .95, 5, 3), (-1.5, 1.32, -.40, 1.00, 5, 2.6), (.6, 1.24, -.42, 1.08, 4.4, 2.2), (2.2, .88, -.32, 1.20, 3.4, 2), (3.4, .42, -.02, 1.32, 2.6, 1.8), (4.1, .13, .52, 1.40, 2.2, 1.7), (4.32, .02, .98, 1.42, 2, 2)]
    edge = carve(coat, trim, np.linspace(-4.10, 4.32, 80), T, -3.60, .95, 1.02, .30, inner="#f4ead2", inmat="gloss", n=52, power=5)
    at_ = lambda x: lerp([x], T)[0]
    trim.pipe(edge + [0, 0, .012], .035, "steel", CHROME, 10, loop=True)
    trim.box(-3.45, .70, -.92, .92, .30, .325, "teak", "#c98f4e", .004)
    for y in np.linspace(-.8, .8, 9):
        trim.box(-3.42, .66, y - .006, y + .006, .3245, .3275, "rubber", "#4a2f12", 0)
    # A white band along its side that runs up to the nose, and golden lines.
    for s in (-1, 1):
        for z0, z1, c, d in ((.62, .84, "#ffffff", .004), (.885, .905, GOLD_, .006), (.555, .575, GOLD_, .006)):
            G = []
            for x in np.linspace(-4.05, 4.05, 60):
                w, lo, hi, p1, p2 = at_(x)
                k = max(0, x - 1.2) ** 1.4 * .085
                row = []
                for z in np.linspace(z0 + k, z1 + k, 4):
                    u = min(.98, abs(z - (lo + hi) / 2) / ((hi - lo) / 2))
                    y = w * (1 - u ** (p1 if z > (lo + hi) / 2 else p2)) ** (1 / (p1 if z > (lo + hi) / 2 else p2))
                    row.append((x, s * (y + d), z))
                G.append(row)
            trim.sheet(np.array(G), "gloss", c, two=True)
        lamp(trim, (3.72, s * .33, 1.10), (1, s * .2, 0), .065, "#fff6d8", CHROME)
        glowdot(trim, (-4.105, s * .85, .70), (-1, 0, 0), .06, "#ff2a1c")
        # Rail on the foredeck.
        L = cr([(4.05, s * .10, 1.66), (3.2, s * .50, 1.58), (2.2, s * .86, 1.48), (1.4, s * 1.04, 1.38), (1.15, s * 1.08, 1.18)], 30)
        trim.pipe(L, .016, "steel", CHROME, 8)
        for x in (3.3, 2.4, 1.6):
            y = float(lerp([-x], [(-4.05, .10), (-3.2, .50), (-2.2, .86), (-1.4, 1.04)])[0][0])
            z = float(lerp([-x], [(-4.05, 1.66), (-3.2, 1.58), (-2.2, 1.48), (-1.4, 1.38)])[0][0])
            trim.cyl((x, s * y * .97, at_(x)[2] - .12), (x, s * y, z), .011, "steel", CHROME, 8)
    trim.pipe(cr([(4.05, -.10, 1.66), (4.12, 0, 1.665), (4.05, .10, 1.66)], 5), .016, "steel", CHROME, 8)
    # The wings under water: red struts, golden blades.
    def strut(x, y, top_, low, c=.34):
        rows = [np.column_stack([x + .10 - (.10 * (top_ - z)) + aerofoil(c, .14, 0., 18)[:, 0] + c / 2, y + aerofoil(c, .14, 0., 18)[:, 1], np.full(18, z)]) for z in np.linspace(low, top_, 5)]
        skin(trim, rows, "gloss", RED)
    LOW = -1.25
    for s in (-1, 1):
        strut(1.55, s * .82, .0, LOW)
        strut(-3.30, s * .80, .0, LOW)
        rows = wing([(s * .30 + s * 1.35 * u, 1.70 - .22 * u, LOW + .26 * u * u, .42 * (1 - .55 * u), .10, .04, 0.) for u in np.linspace(0, 1, 9)], 20)
        skin(trim, rows, "steel", GOLD_)
    skin(trim, wing([(y, 1.72, LOW, .42, .10, .04, 0.) for y in np.linspace(-.35, .35, 5)], 20), "steel", GOLD_)
    skin(trim, wing([(y, -3.12, LOW + .02 * abs(y), .40, .10, .04, 0.) for y in np.linspace(-1.25, 1.25, 13)], 20), "steel", GOLD_)
    v = r.part("Schroef", at=(-3.62, 0, LOW + .05), move="spin", axis=(1, 0, 0), amount=3., rate=40.)
    trim.pipe([(-3.20, 0, -.20), (-3.45, 0, LOW + .10)], .055, "gloss", RED, 14)
    limb(trim, [(-3.20, 0, LOW + .05), (-3.35, 0, LOW + .05), (-3.58, 0, LOW + .05)], [.02, .085, .065], "gloss", RED, 18, 10)
    for k in range(4):
        a = 2 * PI * k / 4
        dome(v, (-3.62, .13 * math.cos(a), LOW + .05 + .13 * math.sin(a)), (.030, .11, .060), "steel", GOLD_, R=np.array([[1., 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]]), seg=16, rows=8)
    limb(v, [(-3.56, 0, LOW + .05), (-3.66, 0, LOW + .05), (-3.76, 0, LOW + .05)], [.065, .055, .008], "steel", GOLD_, 14, 6)
    # The dash, wheel, seats, a sun lounger with cushions, an arch with radar.
    solid(trim, [(.70, .325), (.62, 1.02), (.74, 1.14), (1.05, 1.16), (1.10, .325)], -1.0, 1.0, .04, "wood", "#7a3f1c")
    for y, rr, a in ((-.66, .070, .5), (-.46, .070, -.4), (-.28, .045, .9), (-.80, .045, 0.), (.30, .055, -.8), (.45, .055, .3)):
        gauge(trim, (.622, y, .90), (-.994, 0, -.114), rr, a, "#eafff8")
    solid(trim, [(.625, .92), (.615, 1.10), (.635, 1.10), (.645, .92)], .58, .88, .008, "glow", "#5fd4ff")
    G = np.array([[(1.22 - .52 * v - .55 * abs(u) ** 2.4, u * (1.12 - .10 * v), 1.14 + .46 * v - .04 * abs(u) ** 2) for u in np.linspace(-1, 1, 21)] for v in np.linspace(0, 1, 8)])
    r.part("Ruit", clear=True).sheet(G, "glass", "#8fc6dc", two=True)
    trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[:, -1][::-1]]), .018, "steel", CHROME, 10)
    for y in (-.50, .50):
        trim.lathe([(.17, 0), (.17, .02), (.05, .05), (.05, .22), (.14, .28)], "steel", CHROME, 24, at=(-.10, y, .325))
        seatchair(trim, -.10, y, .72, .54, .50, .56, 10, "#ffffff", RED, head=False, thick=.10)
    trim.pipe([(.72, -.50, .92), (.42, -.50, 1.08)], .024, "steel", CHROME, 10)
    w = r.part("Stuur", at=(.40, -.50, 1.09), move="steer", axis=(-.84, 0, .54), amount=2.2)
    steering(w, .19, .016, "#7a3f1c", 3, RED, .57, "wood", (.40, -.50, 1.09))
    g = r.part("Gas", at=(.52, -.14, .96), move="gas", axis=(0, 1, 0), amount=.8)
    g.pipe([(.52, -.14, .96), (.42, -.14, 1.12)], .012, "steel", CHROME, 8)
    g.ball((.415, -.14, 1.13), .026, "gloss", RED, 14, 8)
    pad(trim, -3.40, -1.60, -.95, .95, .325, .62, .06, "fabric", "#ffffff")
    for y, c in ((-.55, RED), (0, "#0a2a5e"), (.55, RED)):
        cushion(trim, (-3.20, y, .80), (.08, .22, .20), c, lean=.35)
    for s in (-1, 1):
        trim.pipe(cr([(-1.75, s * 1.12, .98), (-2.05, s * 1.12, 1.75), (-2.25, s * .85, 2.05), (-2.30, 0, 2.12)], 22), .055, "gloss", "#ffffff", 16)
    d = r.part("Radar", at=(-2.30, 0, 2.30), move="spin", axis=(0, 0, 1), amount=2.2, rate=.01)
    trim.lathe([(.10, 0), (.09, .10), (.05, .14)], "gloss", "#ffffff", 20, at=(-2.30, 0, 2.15))
    solid(d, [(-2.36, 2.30), (-2.36, 2.40), (-2.24, 2.40), (-2.24, 2.30)], -.42, .42, .03, "gloss", RED)
    trim.pipe([(-4.05, 0, .92), (-4.25, 0, 1.75)], .014, "steel", CHROME, 8)
    flag(trim, (-4.25, 0, 1.75), .62, .38, pattern=lambda u, v: (RED, "#ffffff", "#1f4fb0")[min(2, int(v * 3))])
    r.seat(-.08, -.50, .72, 10, True)
    r.grasp("Wheel", .40, -.50, 1.09, .19, 57, .48, .10, .33)
    r.guest(-.08, .50, .72, 10)
    r.dog(-2.2, 0, .625, 0, "Seat")


ALL = [("Hamsterbal", 0x49c5f2), ("Zeilwagen", 0xff4d6d), ("Bobslee", 0xd90429), ("Hondenslee", 0x9c5a2c), ("Pistenbully", 0xd62828), ("Rupsauto", 0x3a7d44), ("Zwaan", 0xffffff), ("Kajak", 0xff7f11), ("Catamaran", 0xff3d7f), ("Vleugelboot", 0x0a2a5e)]
