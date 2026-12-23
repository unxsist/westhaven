"""The third ten rides of round six."""
from basis import *
from een import fork, duckling, bear, aim_x
from twee import GOLD, saddle

BULBS = ("#ffd23f", "#ff6b9d", "#5fd4ff", "#8fe36b")


def big_wheel(R0, w, inner, rimcol, tread="knob", hubcol=CHROME, bolts=10, dish=.55, seg=48, col=SOOT):
    """A lorry's wheel: a deep rim with a ring of nuts and a hub that sticks out."""
    q = Part()
    tyre(q, R0, w, inner, tread, col, seg)
    h, r_ = w / 2, inner
    o = Part()
    o.lathe([(r_ * 1.01, -h * .85), (r_ * 1.01, h * .85), (r_ * .93, h * .86), (r_ * .90, h * dish), (r_ * .72, h * (dish - .12)), (r_ * .55, h * (dish - .10)), (r_ * .40, h * (dish + .12)), (r_ * .36, h * (dish + .30)), (r_ * .20, h * (dish + .36)), (.002, h * (dish + .37))], "gloss", rimcol, seg, hard=30)
    o.lathe([(.002, -h * .5), (r_ * 1.0, -h * .6)], "gloss", rimcol, seg)
    for k in range(bolts):
        a = 2 * PI * k / bolts
        o.cyl((r_ * .63 * math.cos(a), r_ * .63 * math.sin(a), h * (dish - .14)), (r_ * .63 * math.cos(a), r_ * .63 * math.sin(a), h * (dish + .02)), r_ * .055, "steel", hubcol, 6)
    q.put(o, ((0, 0, 0),), R=AX)
    return q


def stripes_band(p, pts, nrm, w, a=INK, b=SUN, n=None, thick=.004):
    """Warning stripes along a straight line from pts[0] to pts[1], lying on a wall that looks nrm, w high."""
    A, B, N_ = (np.asarray(v, float) for v in (*pts, nrm))
    d = B - A
    L = np.linalg.norm(d)
    d /= L
    u = np.cross(N_, d)
    n = n or max(2, int(L / w / .9))
    s = L / n
    for k in range(n):
        q = [A + d * (k * s), A + d * ((k + 1) * s), A + d * min(L, (k + 1.6) * s) + u * w, A + d * min(L, (k + .6) * s) + u * w]
        q = np.array(q) + N_ * thick
        p.sheet(np.array([[q[0], q[1]], [q[3], q[2]]]), "gloss", a if k % 2 else b, two=True)


def giraffe(p, at, s, yaw=0.):
    """Head and neck of a giraffe that looks over the edge."""
    q = Part()
    TAN, SPOT = "#f0b04a", "#a5601f"
    spots = lambda c: SPOT if math.sin(c[2] * 21 + 2 * math.sin(c[0] * 17)) * math.sin(c[1] * 34 + c[2] * 9 + 1.) > .22 else None
    limb(q, [(-.22, 0, 0), (-.10, 0, .55), (.04, 0, 1.12), (.10, 0, 1.42)], [.17, .125, .095, .085], "gloss", TAN, 26, 44, paint=spots)
    limb(q, [(-.02, 0, 1.46), (.12, 0, 1.52), (.32, 0, 1.44), (.48, 0, 1.37), (.54, 0, 1.36)], [.075, .118, .088, .080, .045], "gloss", TAN, 20, 20)
    dome(q, (.49, 0, 1.365), (.085, .085, .070), "gloss", "#f8dcae", seg=16, rows=10)
    for u in (-1, 1):
        limb(q, [(.04, u * .05, 1.58), (.02, u * .055, 1.72)], [.016, .014], "gloss", TAN, 8)
        q.ball((.02, u * .055, 1.74), .028, "gloss", SPOT, 12, 8)
        limb(q, [(-.01, u * .09, 1.54), (-.04, u * .20, 1.58), (-.06, u * .27, 1.55)], [.020, .045, .008], "gloss", TAN, 10, 8, squash=.5)
        dome(q, (.15, u * .098, 1.545), (.032, .022, .040), "gloss", WHITE_, seg=12, rows=8)
        dome(q, (.166, u * .110, 1.545), (.020, .014, .026), "rubber", INK, seg=10, rows=6)
        dome(q, (.555, u * .030, 1.385), (.010, .010, .012), "rubber", "#6b3a1c", seg=8, rows=6)
    for k in range(9):
        z = .35 + .12 * k
        x = -.17 + .135 * (z / .55) if z < .6 else -.06 + .22 * (z - .6)
        dome(q, (x - .13 + .02 * k * .3, 0, z), (.05, .018, .07), "gloss", SPOT, seg=8, rows=6)
    p.put(q, (at,), yaw=yaw, scale=s)


def Roadtrain(r):
    """An Australian giant: a long bonnet, two chimneys, a bumper for kangaroos and three trailers behind it."""
    F, B, C3, R0, Y = 2.20, -2.20, -1.10, .52, 1.02
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    # Two beams, tanks, steps.
    for s in (-1, 1):
        solid(trim, [(-3.0, .74), (-3.0, .96), (3.10, .96), (3.10, .74)], *sorted((s * .36, s * .48)), .015, "gloss", "#2b2e32")
        q = Part()
        q.cyl((-.62, s * .98, .66), (.62, s * .98, .66), .30, "steel", CHROME, 36)
        for x in (-.60, -.20, .20, .60):
            q.cyl((x - .02, s * .98, .66), (x + .02, s * .98, .66), .307, "gloss", "#2b2e32", 36)
        q.cyl((-.30, s * .98, .95), (-.30, s * .98, 1.0), .055, "steel", STEEL, 16)
        trim.merge(q)
        solid(trim, [(.72, .42), (.72, .90), (1.22, .90), (1.22, .42)], *sorted((s * .78, s * 1.22)), .02, "steel", SILVER)
        for z in (.50, .80):
            solid(trim, [(.74, z), (.74, z + .04), (1.20, z + .04), (1.20, z)], *sorted((s * 1.18, s * 1.32)), .008, "steel", CHROME)
        # Wings over the front wheels, one flowing line.
        mudguard(coat, (F, s * 1.0, R0), .66, .50, -4, 176, crown=.30, thick=.02, n=30)
        for x, a0, a1 in ((B, 25, 168), (C3, 60, 100)):
            pass
        L = cr([(-2.92, s * 1.0, .80), (-2.62, s * 1.0, 1.13), (-2.2, s * 1.0, 1.20), (-1.1, s * 1.0, 1.20), (-.72, s * 1.0, 1.12), (-.52, s * 1.0, .84)], 30)
        trim.sweep(L, np.array([(-.29, -.010), (.29, -.010), (.27, .012), (-.27, .012)]), "steel", CHROME)
        solid(trim, [(-2.98, .28), (-2.96, .84), (-2.94, .84), (-2.93, .28)], *sorted((s * .72, s * 1.28)), .004, "rubber", INK)
        badge(trim, star(.15), (-2.985, s * 1.0, .58), (-1, 0, 0), .004, "gloss", WHITE_)
    # The bonnet: square shoulders, a chrome grille, a figure on top.
    nose = [(1.10, .66, .92, 1.86, 5, 5), (1.60, .63, .92, 1.84, 5, 5), (2.40, .58, .94, 1.76, 5, 5), (3.00, .54, .96, 1.68, 5, 5), (3.12, .53, .97, 1.665, 5, 5)]
    hull(coat, np.linspace(1.10, 3.12, 18), nose, n=48)
    trim.pipe([(x, 0, z + .004) for x, z in ((1.12, 1.86), (1.6, 1.84), (2.4, 1.76), (3.1, 1.668))], .014, "steel", CHROME, 8)
    solid(trim, [(-.55, .94), (-.55, 1.62), (-.48, 1.70), (.48, 1.70), (.55, 1.62), (.55, .94)], 3.10, 3.17, .02, "steel", CHROME, axis="x")
    solid(trim, [(-.48, 1.0), (-.48, 1.60), (.48, 1.60), (.48, 1.0)], 3.16, 3.175, .004, "rubber", INK, axis="x")
    for y in np.linspace(-.42, .42, 9):
        trim.box(3.17, 3.195, y - .018, y + .018, 1.0, 1.60, "steel", CHROME, .006)
    limb(trim, [(3.06, 0, 1.70), (3.10, 0, 1.78), (3.02, 0, 1.86)], [.03, .026, .012], "steel", CHROME, 12, 8)
    for u in (-1, 1):
        limb(trim, [(3.06, u * .01, 1.80), (2.94, u * .10, 1.87), (2.80, u * .20, 1.92)], [.012, .022, .004], "steel", CHROME, 8, 8, squash=.4)
    # The bull bar.
    for z in (.62, .88, 1.14, 1.40):
        k = 1.12 if z < 1.2 else .86
        trim.pipe(cr([(3.05, -k, z), (3.34, -k * .72, z), (3.42, 0, z), (3.34, k * .72, z), (3.05, k, z)], 18), .038, "steel", CHROME, 12)
    for y in (-.62, -.22, .22, .62):
        trim.pipe([(3.41 - .10 * abs(y) ** 2, y, .56), (3.41 - .10 * abs(y) ** 2, y, 1.46)], .034, "steel", CHROME, 12)
    solid(coat, [(3.10, .46), (3.12, .74), (3.34, .74), (3.36, .50)], -1.18, 1.18, .04)
    for s in (-1, 1):
        lamp(trim, (3.02, s * .80, 1.22), (1, 0, -.03), .125, "#fff6d8", CHROME, shell=CHROME)
        trim.cyl((2.92, s * .80, .98), (2.92, s * .80, 1.12), .03, "steel", CHROME, 10)
        lamp(trim, (3.45, s * .42, 1.27), (1, 0, 0), .085, "#ffe9a0", CHROME, shell=INK)
        glowdot(trim, (3.35, s * 1.0, .60), (1, 0, 0), .05, "#ff9a1c")
    # The cab with a bed behind it.
    LV = [(.92, 1.24, -.82, 1.10, .16, .14), (1.50, 1.22, -.82, 1.13, .16, .14), (1.92, 1.18, -.82, 1.12, .16, .14), (2.62, .98, -.82, 1.06, .16, .14), (2.72, .94, -.82, 1.04, .16, .14)]
    fx, bx, hw = cabin(coat, trim, glass, LV, (1.96, 2.60), side=((.16, .86), (-.52, -.12)), front=((-.88, -.04), (.04, .88)), back=(), thick=.05, inner="#3b4a63", doors=((.98, 1.0, 1.9), (.04, 1.0, 2.62)))
    # A high roof over the bed, with lamps on it.
    roof = [(-.86, .98, 2.60, 2.95, 4, 6), (-.70, 1.02, 2.60, 3.16, 4, 6), (-.20, 1.02, 2.62, 3.18, 4, 6), (.40, .98, 2.66, 3.04, 4, 6), (.86, .92, 2.68, 2.84, 4, 6), (.99, .86, 2.70, 2.76, 3, 6)]
    hull(coat, np.linspace(-.86, .99, 22), roof, n=48)
    trim.box(-.80, .92, -1.0, 1.0, 2.655, 2.675, "fabric", "#3b4a63", .005)
    for y in (-.72, -.36, 0, .36, .72):
        glowdot(trim, (.62 - .10 * y * y, y, 2.975 - .02 * abs(y)), (1, 0, .55), .055, "#ffb02e")
    # A visor, wipers, mirrors on long arms, chimneys, horns.
    solid(trim, [(.96, 2.66), (.98, 2.70), (1.28, 2.60), (1.27, 2.565)], -.98, .98, .010, "steel", CHROME)
    for s in (-1, 1):
        trim.pipe([(1.22, s * .30, 1.95), (1.13, s * .52, 2.30)], .010, "rubber", INK, 6)
        trim.pipe(cr([(1.02, s * 1.09, 2.56), (1.12, s * 1.38, 2.54), (1.12, s * 1.40, 2.0), (1.08, s * 1.12, 1.86)], 18), .018, "steel", CHROME, 8)
        solid(trim, [(1.07, 2.04), (1.07, 2.50), (1.13, 2.50), (1.13, 2.04)], *sorted((s * 1.31, s * 1.49)), .020, "steel", CHROME)
        solid(trim, [(1.062, 2.07), (1.062, 2.47), (1.07, 2.47), (1.07, 2.07)], *sorted((s * 1.325, s * 1.475)), .002, "darkglass", "#b7d7ea")
        trim.cyl((-.98, s * .98, .95), (-.98, s * .98, 3.30), .095, "steel", CHROME, 26)
        trim.cyl((-.98, s * .98, 1.30), (-.98, s * .98, 2.35), .125, "steel", SILVER, 26)
        for k in range(12):
            z = 1.36 + .08 * k
            trim.box(-.98 + .115, -.98 + .130, s * .98 - .03, s * .98 + .03, z, z + .03, "rubber", INK, 0)
        limb(trim, [(-.98, s * .98, 3.28), (-1.02, s * .98, 3.40), (-1.14, s * .98, 3.48)], [.095, .095, .100], "steel", CHROME, 22, 8)
        limb(trim, [(.05, s * .62, 3.18), (.40, s * .62, 3.16), (.62, s * .62, 3.15)], [.022, .030, .085], "steel", CHROME, 18, 8)
        trim.box(.10, .14, s * .62 - .02, s * .62 + .02, 3.05, 3.17, "steel", CHROME, .004)
        trim.pipe([(-.20, s * 1.155, 1.2), (-.20, s * 1.155, 1.85)], .016, "steel", CHROME, 8)
        trim.pipe([(.14, s * 1.145, 1.60), (.30, s * 1.145, 1.60)], .014, "steel", CHROME, 8)
        # Stripes in white and yellow, swept along the side.
        for dz, c in ((0, WHITE_), (.075, SUN)):
            L = cr([(1.14, 0, 1.28 + dz), (.5, 0, 1.26 + dz), (-.2, 0, 1.36 + dz), (-.80, 0, 1.62 + dz)], 20)
            rowsS = np.array([[(x, s * (hw(z) + .003), z - .022), (x, s * (hw(z) + .003), z + .022)] for x, _, z in L])
            trim.sheet(rowsS, "gloss", c, two=True)
            L2 = cr([(3.0, 0, 1.36 + dz), (2.2, 0, 1.34 + dz), (1.24, 0, 1.28 + dz)], 14)
            wn = lambda x: float(lerp([x], [(v[0], v[1]) for v in nose])[0][0])
            trim.sheet(np.array([[(x, s * (wn(x) + .003), z - .022), (x, s * (wn(x) + .003), z + .022)] for x, _, z in L2]), "gloss", c, two=True)
    # Inside.
    trim.box(-.78, 1.16, -1.06, 1.06, .96, 1.0, "rubber", "#2b2e32", .004)
    solid(trim, [(.94, 1.0), (.86, 1.78), (.98, 1.93), (1.16, 1.92), (1.20, 1.0)], -1.05, 1.05, .03, "gloss", "#6b3a1c")
    for y, rr, a in ((-.62, .075, .4), (-.44, .075, -.5), (-.28, .045, .9), (-.76, .045, -.2), (-.28, .045, .1)):
        gauge(trim, (.872, y, 1.84 if rr > .05 else 1.80), (-.92, 0, .30), rr, a)
    for k in range(6):
        trim.cyl((.88, .05 + .09 * k, 1.78), (.855, .05 + .09 * k, 1.785), .016, "gloss", BULBS[k % 4], 10)
    for y in (-.52, .52):
        seatchair(trim, .10, y, 1.55, .54, .50, .66, 8, "#7a1f1f", "#ffd23f")
        trim.lathe([(.20, 0), (.20, .03), (.12, .06), (.10, .34), (.16, .40)], "gloss", "#2b2e32", 22, at=(.10, y, 1.0))
    pad(trim, -.78, -.30, -1.02, 1.02, 1.40, 1.58, .05, "fabric", "#4ecdc4")
    trim.pipe([(.92, -.52, 1.62), (.66, -.52, 1.88)], .026, "rubber", INK, 10)
    w = r.part("Stuur", at=(.64, -.52, 1.89), move="steer", axis=(-.70, 0, .714), amount=2.4)
    steering(w, .235, .016, "#8a5428", 4, CHROME, .79, "wood", (.64, -.52, 1.89))
    trim.pipe(cr([(.50, -.10, 1.0), (.48, -.10, 1.5), (.42, -.10, 1.72)], 8), .014, "steel", CHROME, 8)
    trim.ball((.42, -.10, 1.74), .036, "gloss", RED, 14, 8)
    # The plate the first trailer lies on, back lamps.
    trim.cyl((-2.7, 0, .98), (-2.7, 0, 1.06), .42, "steel", STEEL, 32)
    for s in (-1, 1):
        for y, c in ((.42, "#ff2a1c"), (.56, "#ff9a1c")):
            glowdot(trim, (-3.01, s * y, .85), (-1, 0, 0), .05, c)
    # ---- Three trailers, each with something else.
    def frame(p, n, first):
        for s in (-1, 1):
            solid(p, [(-1.9, .92), (-1.9, 1.10), (6.6, 1.10), (6.6, .98), (5.0, .92)], *sorted((s * .42, s * .54)), .015, "gloss", "#2b2e32")
            solid(p, [(-1.75, .30), (-1.72, .92), (-1.70, .92), (-1.70, .30)], *sorted((s * .72, s * 1.28)), .004, "rubber", INK)
            for x in (-1.60, .4, 2.4, 4.4, 6.2):
                glowdot(p, (x, s * 1.262, 1.16), (0, s, 0), .035, "#ff9a1c")
            for y, c in ((.95, "#ff2a1c"), (1.10, "#ff9a1c")):
                glowdot(p, (-1.92, s * y, 1.0), (-1, 0, 0), .05, c)
            p.pipe([(3.2, s * .6, 1.0), (3.2, s * .75, .30), (3.2, s * .6, .30)], .035, "steel", STEEL, 8) if False else None
        solid(p, [(-1.92, .88), (-1.92, 1.12), (-1.84, 1.12), (-1.84, .88)], -1.2, 1.2, .015, "gloss", RED)
        stripes_band(p, ((-1.925, -1.18, .90), (-1.925, 1.18, .90)), (-1, 0, 0), .08)
        write_on(p, "LANG!", (-1.925, 0, 1.02), (0, 1, 0), (0, 0, 1), .001, .003, "gloss", INK) if False else None
        # Two axles near its back.
        for k, x in enumerate((-.56, .56)):
            a = r.part("As%s%d" % (n[-1], k), at=(x, 0, R0), move="drive", axis=(0, 1, 0), amount=1 / R0, on=n)
            a.put(tw, ((x, Y - .10, R0),))
            a.put(tw, ((x, -Y + .10, R0),), R=np.diag([-1., -1., 1.]))
            a.cyl((x, -.9, R0), (x, .9, R0), .06, "steel", STEEL, 14)
        for s in (-1, 1):
            L = cr([(-1.22, s * 1.0, .85), (-1.02, s * 1.0, 1.08), (0, s * 1.0, 1.10), (1.02, s * 1.0, 1.08), (1.22, s * 1.0, .85)], 24)
            p.sweep(L, np.array([(-.27, -.008), (.27, -.008), (.27, .008), (-.27, .008)]), "steel", CHROME)
        if not first:
            # The little cart that carries its nose, behind the hook of the one before.
            a = r.part("Kar%s" % n[-1], at=(5.6, 0, R0), move="drive", axis=(0, 1, 0), amount=1 / R0, on=n)
            a.put(tw, ((5.6, Y - .10, R0),))
            a.put(tw, ((5.6, -Y + .10, R0),), R=np.diag([-1., -1., 1.]))
            a.cyl((5.6, -.9, R0), (5.6, .9, R0), .06, "steel", STEEL, 14)
            solid(p, [(5.0, .80), (5.0, .94), (6.2, .94), (6.2, .80)], -.5, .5, .02, "gloss", RED)
            p.pipe([(6.1, 0, .85), (6.55, 0, .85)], .05, "steel", STEEL, 10)
    tw = big_wheel(R0, .40, .30, CHROME, "road", RED, seg=36)
    A = r.part("OpleggerA", move="wagon", amount=3, phase=1., rate=8.5)
    frame(A, "OpleggerA", True)
    # First: a mirror-bright tank of lemonade.
    q = Part()
    t = [(-1.70, .20, 1.50, 2.70, 2, 2), (-1.66, .85, 1.28, 2.92, 2.2, 2.2), (-1.45, 1.16, 1.14, 3.06, 2.3, 2.3), (2.4, 1.18, 1.14, 3.06, 2.3, 2.3), (6.2, 1.16, 1.14, 3.06, 2.3, 2.3), (6.42, .85, 1.28, 2.92, 2.2, 2.2), (6.46, .20, 1.50, 2.70, 2, 2)]
    hull(A, np.concatenate([np.linspace(-1.70, -1.45, 6), np.linspace(-1.2, 6.0, 20), np.linspace(6.2, 6.46, 6)]), t, "steel", CHROME, 52)
    for x in (-1.0, .9, 2.8, 4.7, 5.9):
        A.pipe([(x, 1.185 * math.copysign(abs(math.cos(a)) ** (2 / 2.3), math.cos(a)), 2.10 + .965 * math.copysign(abs(math.sin(a)) ** (2 / 2.3), math.sin(a))) for a in np.linspace(0, 2 * PI, 61)[:-1]], .022, "steel", SILVER, 8, loop=True)
    for s in (-1, 1):
        # Bubbles and a straw: lemonade.
        for x, z, rr, c in ((-.4, 2.2, .30, "#ff8a1f"), (.25, 2.38, .18, SUN), (.55, 1.95, .24, "#ff5f8f"), (1.05, 2.30, .14, "#8fe36b"), (4.3, 2.2, .32, "#ff8a1f"), (3.7, 1.95, .20, SUN), (3.35, 2.40, .15, "#5fd4ff")):
            y = 1.18 * (1 - (abs(z - 2.1) / .96) ** 2.3) ** (1 / 2.3)
            badge(A, circle(0, 0, rr, 28), (x, s * (y + .004), z), (0, s, .55 * (z - 2.1) ** 1), .008, "gloss", c)
        write_on(A, "PRIK", (2.35, s * 1.190, 1.92), (s * 1., 0, 0), (0, 0, 1), .62, .012, "gloss", "#1746a2")
        A.pipe([(-1.3, s * .42, 3.02), (6.1, s * .42, 3.02)], .02, "steel", CHROME, 8)
    for x in (.2, 2.4, 4.6):
        A.lathe([(.26, 0), (.26, .10), (.22, .13), (.002, .13)], "steel", CHROME, 28, at=(x, 0, 3.03))
    B_ = r.part("OpleggerB", move="wagon", amount=3, phase=2., rate=8.5)
    frame(B_, "OpleggerB", False)
    # Second: a zoo with a giraffe that looks over the roof.
    B_.box(-1.88, 6.5, -1.24, 1.24, 1.10, 1.18, "wood", "#c08a4a", .01)
    for s in (-1, 1):
        for z in (1.36, 1.68, 2.00, 2.32):
            solid(B_, [(-1.86, z - .10), (-1.86, z + .10), (6.48, z + .10), (6.48, z - .10)], *sorted((s * 1.19, s * 1.24)), .010, "gloss", "#36b24a" if z in (1.36, 2.00) else "#ffffff")
        for x in np.linspace(-1.80, 6.42, 8):
            solid(B_, [(x - .05, 1.16), (x - .05, 2.50), (x + .05, 2.50), (x + .05, 1.16)], *sorted((s * 1.235, s * 1.29)), .010, "gloss", "#23762f")
        for k, x in enumerate((.0, 2.35, 4.70)):
            badge(B_, circle(0, 0, .34, 32), (x, s * 1.242, 1.84), (0, s, 0), .010, "gloss", SUN)
            # A paw on it.
            badge(B_, circle(0, -.07, .13, 20), (x, s * 1.254, 1.84), (0, s, 0), .008, "gloss", "#7a3a08")
            for a in (-.75, -.25, .25, .75):
                badge(B_, circle(.21 * math.sin(a * 1.25), .02 + .15 * math.cos(a * 1.1), .052, 14), (x, s * 1.254, 1.84), (0, s, 0), .008, "gloss", "#7a3a08")
    for x in (-1.84, 6.46):
        for z in (1.36, 1.68, 2.00, 2.32):
            B_.box(x - .025, x + .025, -1.19, 1.19, z - .10, z + .10, "gloss", "#36b24a" if z in (1.36, 2.00) else "#ffffff", .010)
    giraffe(B_, (4.7, .45, 1.9), 1.35, .5)
    giraffe(B_, (3.4, -.45, 1.75), 1.05, -.7)
    # An elephant's back and head, a monkey on the rail, straw.
    hull(B_, np.linspace(-1.2, 1.4, 20), [(-1.2, .10, 1.8, 2.2, 2, 2), (-1.0, .55, 1.3, 2.75, 2.2, 2.2), (-.2, .78, 1.18, 3.02, 2.3, 2.3), (.7, .72, 1.2, 2.92, 2.3, 2.3), (1.2, .50, 1.4, 2.75, 2.2, 2.2), (1.4, .20, 1.7, 2.4, 2, 2)], "gloss", "#8d97a3", 32)
    dome(B_, (1.55, 0, 2.72), (.46, .44, .50), "gloss", "#8d97a3", seg=26, rows=16)
    limb(B_, [(1.92, 0, 2.60), (2.22, 0, 2.38), (2.34, 0, 2.70), (2.30, 0, 3.12), (2.42, 0, 3.32)], [.18, .14, .11, .085, .075], "gloss", "#8d97a3", 18, 30)
    for u in (-1, 1):
        dome(B_, (1.36, u * .62, 2.74), (.10, .40, .46), "gloss", "#a9b3bf", R=np.array([[math.cos(.5), u * math.sin(.5), 0], [-u * math.sin(.5), math.cos(.5), 0], [0, 0, 1.]]), seg=20, rows=10)
        dome(B_, (1.90, u * .25, 2.84), (.05, .05, .07), "gloss", WHITE_, seg=12, rows=8)
        dome(B_, (1.935, u * .26, 2.84), (.028, .032, .045), "rubber", INK, seg=10, rows=6)
        limb(B_, [(1.86, u * .20, 2.46), (2.02, u * .23, 2.30), (2.16, u * .22, 2.32)], [.045, .035, .008], "gloss", CREAM, 10, 8)
    rng = np.random.default_rng(6)
    for k in range(90):
        x, y = rng.uniform(-1.7, 6.3), rng.uniform(-1.05, 1.05)
        a = rng.uniform(0, PI)
        B_.cyl((x, y, 1.19), (x + .3 * math.cos(a), y + .3 * math.sin(a), 1.20 + rng.uniform(0, .12)), .012, "gloss", "#f0cf6a", 4)
    C = r.part("OpleggerC", move="wagon", amount=3, phase=3., rate=8.5)
    frame(C, "OpleggerC", False)
    # Third: ice cream, in a cold white box, with a cone as tall as he is on the roof.
    solid(C, [(-1.86, 1.12), (-1.86, 3.35), (6.46, 3.35), (6.46, 1.12)], -1.24, 1.24, .06, "gloss", "#bfeaf7")
    for s in (-1, 1):
        L = np.linspace(-1.80, 6.40, 120)
        drip = np.array([[(x, s * 1.246, 3.33), (x, s * 1.246, 2.92 - .20 * max(0, math.sin(x * 2.1)) ** 2 - .22 * max(0, math.sin(x * 3.7 + 1)) ** 4)] for x in L])
        C.sheet(drip, "gloss", "#ff9ec4", two=True)
        for x, c in ((.0, "#fff3d6"), (2.3, "#ff9ec4"), (4.6, "#8a5a34")):
            badge(C, [(-.26, 0), (.26, 0), (0, -.72)], (x, s * 1.244, 2.05), (0, s, 0), .010, "gloss", "#e0a04a")
            badge(C, circle(0, .14, .31, 32), (x, s * 1.250, 2.05), (0, s, 0), .012, "gloss", c)
            badge(C, circle(.05, .46, .075, 18), (x, s * 1.262, 2.05), (0, s, 0), .010, "gloss", RED)
    C.lathe([(.002, 0), (.05, .02), (.36, 1.05), (.40, 1.12), (.36, 1.14)], "gloss", "#e0a04a", 36, at=(2.3, 0, 3.30), squash=1.)
    for k in range(7):
        a = 2 * PI * k / 7
        C.pipe([(2.3 + (.05 + .32 * u) * math.cos(a + 1.1 * u), (.05 + .32 * u) * math.sin(a + 1.1 * u), 3.34 + 1.02 * u) for u in np.linspace(0, 1, 9)], .012, "gloss", "#b97a2c", 5)
        C.pipe([(2.3 + (.05 + .32 * u) * math.cos(a - 1.1 * u), (.05 + .32 * u) * math.sin(a - 1.1 * u), 3.34 + 1.02 * u) for u in np.linspace(0, 1, 9)], .012, "gloss", "#b97a2c", 5)
    for z, rr, c in ((4.58, .42, "#ff9ec4"), (4.98, .36, "#fff3d6"), (5.34, .30, "#8a5a34")):
        dome(C, (2.3, 0, z), (rr, rr, rr * .92), "gloss", c, seg=32, rows=16)
        C.pipe([(2.3 + rr * (1 + .05 * math.sin(9 * a)) * math.cos(a), rr * (1 + .05 * math.sin(9 * a)) * math.sin(a), z - rr * .35 + .02 * math.sin(9 * a)) for a in np.linspace(0, 2 * PI, 73)[:-1]], .035, "gloss", c, 8, loop=True)
    C.ball((2.3, 0, 5.68), .10, "gloss", RED, 18, 12)
    fw = big_wheel(R0, .30, .30, CHROME, "road", RED)
    bw = big_wheel(R0, .56, .30, CHROME, "road", RED, dish=.20)
    r.wheels(fw, [(F, -Y, R0), (F, Y, R0), None, None], "Voorwiel")
    r.wheels(bw, [None, None, (B, -Y, R0), (B, Y, R0), (C3, -Y, R0), (C3, Y, R0)], "Achterwiel")
    r.seat(.12, -.52, 1.55, 8, True)
    r.grasp("Wheel", .64, -.52, 1.89, .235, 45, .55, .10, 1.01)
    r.guest(.12, .52, 1.55, 8)
    r.dog(-.52, 0, 1.585, 0, "Seat")


def Mijntruck(r):
    """As high as a house: a ladder up to the cab, wheels taller than his father, and a body full of glittering rock."""
    X, Y, R0 = 2.30, 1.95, 1.15
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    DK = "#2b2e32"
    # The frame.
    for s in (-1, 1):
        solid(trim, [(-3.9, 1.30), (-3.9, 1.75), (-1.0, 1.95), (3.6, 1.95), (3.6, 1.25), (-1.0, 1.25)], *sorted((s * .55, s * .85)), .04, "gloss", DK)
        # Yellow cylinders by the wheels, shiny rods.
        trim.cyl((X, s * 1.10, 1.25), (X + .05, s * 1.10, 2.30), .16, "gloss", SUN, 24)
        trim.cyl((X + .05, s * 1.10, 2.30), (X + .07, s * 1.10, 2.62), .10, "steel", CHROME, 20)
    trim.cyl((-X, -1.6, R0), (-X, 1.6, R0), .34, "gloss", DK, 28)
    trim.cyl((X, -1.5, R0), (X, 1.5, R0), .20, "gloss", DK, 24)
    # The front: a grille like a gate, the deck on top.
    solid(coat, [(3.30, 1.10), (3.30, 2.90), (4.05, 2.90), (4.15, 1.45), (3.95, 1.10)], -1.35, 1.35, .06)
    solid(trim, [(-1.10, 1.45), (-1.10, 2.62), (1.10, 2.62), (1.10, 1.45)], 4.07, 4.15, .03, "rubber", INK, axis="x")
    for z in np.linspace(1.55, 2.50, 9):
        trim.box(4.13, 4.18, -1.05, 1.05, z - .025, z + .025, "steel", STEEL, .01)
    write_on(trim, "REUS", (4.19, 0, 1.86), (0, -1, 0), (0, 0, 1), .46, .03, "gloss", WHITE_)
    solid(coat, [(1.30, 2.92), (1.30, 3.08), (4.20, 3.08), (4.20, 2.92)], -2.78, 2.78, .03)
    trim.box(1.36, 4.14, -2.72, 2.72, 3.08, 3.10, "rubber", "#3a3f45", .004)
    for s in (-1, 1):
        # Wide wings over the wheels.
        solid(coat, [(1.16, 2.60), (1.16, 2.92), (3.50, 2.92), (3.62, 2.60), (3.60, 2.20), (3.50, 2.20), (3.46, 2.56), (1.28, 2.56)], *sorted((s * 1.36, s * 2.78)), .03)
        stripes_band(trim, ((4.202, s * 1.40, 2.94), (4.202, s * 2.76, 2.94)), (1, 0, 0), .13)
        for y in (1.62, 2.02):
            lamp(trim, (4.10, s * y, 2.70), (1, 0, -.08), .155, "#fff6d8", CHROME, shell=DK)
        for y in (1.62, 2.02):
            trim.cyl((4.02, s * y, 2.84), (4.02, s * y, 2.95), .03, "steel", STEEL, 8)
        lamp(trim, (3.93, s * .75, 1.24), (1, 0, 0), .11, "#ffe9a0", CHROME, shell=DK)
        # A railing round the deck.
        L = [(1.40, s * 2.70, 3.08), (1.40, s * 2.70, 4.0), (4.12, s * 2.70, 4.0), (4.12, s * 2.70, 3.08)]
        trim.pipe(rounded_path(L, .12), .030, "gloss", SUN, 10)
        trim.pipe([(1.40, s * 2.70, 3.55), (4.12, s * 2.70, 3.55)], .022, "gloss", SUN, 8)
        for x in (2.3, 3.2):
            trim.pipe([(x, s * 2.70, 3.08), (x, s * 2.70, 4.0)], .024, "gloss", SUN, 8)
    trim.pipe(rounded_path([(4.12, .40, 3.08), (4.12, .40, 4.0), (4.12, 2.70, 4.0)], .12), .030, "gloss", SUN, 10)
    trim.pipe([(4.12, .40, 3.55), (4.12, 2.70, 3.55)], .022, "gloss", SUN, 8)
    # The stairs across the front, up to his door: this is how he gets in.
    a, b = np.array([4.46, 1.25, .55]), np.array([4.46, -.55, 3.08])
    for dx in (-.20, .20):
        trim.pipe([a + [dx, 0, 0], b + [dx, 0, 0]], .035, "gloss", SUN, 10)
        trim.pipe([a + [dx, .0, .85], b + [dx, 0, .85]], .024, "gloss", SUN, 8)
        for t in (0, .33, .66, 1):
            c = a + (b - a) * t + [dx, 0, 0]
            trim.pipe([c, c + [0, 0, .85]], .020, "gloss", SUN, 8)
    for t in np.linspace(.03, .97, 11):
        c = a + (b - a) * t
        trim.box(c[0] - .20, c[0] + .20, c[1] - .12, c[1] + .12, c[2] - .018, c[2] + .018, "steel", STEEL, .006)
    solid(trim, [(4.18, 3.0), (4.18, 3.08), (4.70, 3.08), (4.70, 3.0)], -1.15, -.35, .012, "steel", STEEL)
    # The cab, on his left.
    c0 = np.array([2.62, -1.55, 3.10])
    k1, k2, g2 = Part(), Part(), Part()
    LV = [(0., .95, -.95, .92, .16, .12), (.80, .95, -.95, .94, .16, .12), (.86, .94, -.95, .94, .16, .12), (1.72, .78, -.95, .88, .16, .12), (1.80, .76, -.95, .87, .16, .12)]
    cabin(k1, k2, g2, LV, (.84, 1.70), side=((-.72, -.08), (.04, .60)), front=((-.74, .74),), back=((-.70, .70),), thick=.05, inner="#4a5563", doors=((-.02, .06, 1.70),))
    lid(k1, (1.80, .80, -.95, .87, .18, .14), over=.10)
    coat.put(k1, (c0,)); trim.put(k2, (c0,)); glass.put(g2, (c0,))
    IN = lambda x, y, z: (c0[0] + x, c0[1] + y, c0[2] + z)
    trim.box(c0[0] - .92, c0[0] + .92, c0[1] - .88, c0[1] + .88, 3.10, 3.13, "rubber", DK, .004)
    solid(trim, [(c0[0] + .62, 3.12), (c0[0] + .56, 3.80), (c0[0] + .66, 3.92), (c0[0] + .90, 3.90), (c0[0] + .91, 3.12)], c0[1] - .86, c0[1] + .86, .03, "gloss", "#4a5563")
    for y, rr, a_ in ((-.40, .07, .3), (-.22, .07, -.6), (.0, .05, .8), (.14, .05, 0.)):
        gauge(trim, IN(.575, y, .765), (-.93, 0, .30), rr, a_)
    for k in range(5):
        trim.cyl(IN(.585, .30 + .10 * k, .74), IN(.555, .30 + .10 * k, .75), .020, "gloss", BULBS[k % 4], 10)
    seatchair(trim, *IN(-.22, -.30, .62), .52, .50, .66, 8, "#22252b", SUN)
    trim.lathe([(.22, 0), (.22, .03), (.13, .06), (.11, .40), (.17, .50)], "gloss", DK, 22, at=IN(-.22, -.30, .03))
    seatchair(trim, *IN(-.22, .42, .56), .44, .46, .56, 8, "#22252b", None, head=False)
    trim.lathe([(.18, 0), (.18, .03), (.10, .06), (.09, .40), (.14, .44)], "gloss", DK, 20, at=IN(-.22, .42, .03))
    trim.pipe([IN(.62, -.30, .56), IN(.34, -.30, .86)], .026, "rubber", INK, 10)
    w = r.part("Stuur", at=IN(.32, -.30, .87), move="steer", axis=(-.72, 0, .69), amount=2.6)
    steering(w, .22, .017, INK, 3, SUN, .76, "rubber", IN(.32, -.30, .87))
    # A turning lamp on the roof, an orange one; mirrors on arms; a chimney; a tank and filters on the other side.
    q = r.part("Zwaai", at=IN(0, .3, 1.94), move="spin", axis=(0, 0, 1), amount=5., rate=.01)
    q.lathe([(.002, .20), (.08, .19), (.11, .12), (.115, 0)][::-1], "glow", "#ff8a1f", 20, at=IN(0, .3, 1.94))
    q.box(c0[0] + .06, c0[0] + .125, c0[1] + .24, c0[1] + .36, 3.10 + 1.96, 3.10 + 2.10, "lamp", "#fff2c0", .01)
    for s, y in ((-1, -2.72), (1, 2.60)):
        trim.pipe([(4.1, s * 2.55, 3.9), (4.35, s * 2.80, 4.45)], .022, "steel", CHROME, 8)
        solid(trim, [(4.32, 4.10), (4.32, 4.75), (4.38, 4.75), (4.38, 4.10)], *sorted((s * 2.66, s * 2.98)), .03, "gloss", SUN)
        solid(trim, [(4.312, 4.14), (4.312, 4.71), (4.32, 4.71), (4.32, 4.14)], *sorted((s * 2.69, s * 2.95)), .002, "darkglass", "#b7d7ea")
    for x in (2.0, 2.6):
        trim.lathe([(.25, 0), (.25, .70), (.30, .74), (.30, .92), (.24, 1.0), (.002, 1.02)], "gloss", SUN if x > 2.3 else "#f7f5ef", 28, at=(x, 1.7, 3.10))
        for z in np.linspace(.12, .60, 5):
            trim.lathe([(.252, z), (.262, z + .02), (.252, z + .04)], "steel", STEEL, 28, at=(x, 1.7, 3.10))
    trim.cyl((1.55, .55, 3.0), (1.55, .55, 4.55), .13, "steel", CHROME, 24)
    limb(trim, [(1.55, .55, 4.50), (1.50, .55, 4.68), (1.36, .55, 4.80)], [.13, .13, .14], "steel", CHROME, 22, 8)
    # The body that tips, with a roof over the cab, and what lies in it.
    hinge = (-3.35, 0., 2.05)
    bk = r.part("Bak", at=hinge, move="act", axis=(0, 1, 0), amount=-.92, coat=True)
    bt = r.part("BakIn", at=hinge, move="act", axis=(0, 1, 0), amount=-.92)
    W, t = 2.72, .10
    # Floor, sides, front with its canopy.
    solid(bk, [(-4.55, 2.62), (-4.50, 2.76), (-3.3, 2.42), (1.02, 2.62), (1.10, 2.48), (-3.3, 2.26)], -W, W, .02)
    for s in (-1, 1):
        solid(bk, [(-4.50, 2.70), (-4.10, 4.05), (1.30, 4.62), (1.02, 2.56), (-3.3, 2.36)], *sorted((s * (W - t), s * W)), .025)
        for x in np.linspace(-3.7, .8, 6):
            z1 = 4.05 + (x + 4.1) * .1055
            z0 = 2.36 + max(0, x + 3.3) * .046 if x > -3.3 else 2.40 + (-3.3 - x) * .25
            solid(bk, [(x - .10, z0), (x - .10, z1), (x + .10, z1), (x + .10, z0)], *sorted((s * W, s * (W + .10))), .02)
        trim_ = bt
        trim_.pipe([(-4.12, s * (W - .05), 4.07), (1.30, s * (W - .05), 4.64)], .06, "gloss", DK, 10)
        stripes_band(trim_, ((-4.05, s * (W + .102), 2.95) if s < 0 else (-4.05, s * (W + .102), 2.95), (.95, s * (W + .102), 3.05)), (0, s, 0), .16, n=22) if False else None
    solid(bk, [(1.00, 2.52), (1.26, 4.62), (1.36, 4.70), (1.42, 4.60), (1.14, 2.52)], -W, W, .02)
    solid(bk, [(1.20, 4.56), (1.24, 5.30), (4.35, 5.62), (4.35, 5.50), (1.38, 5.16), (1.34, 4.56)], -W, W, .025)
    bt.sheet(np.array([[(4.352, y, 5.505), (4.352, y, 5.612)] for y in np.linspace(-W + .02, W - .02, 2)]), "gloss", SUN, two=True)
    stripes_band(bt, ((4.352, -W + .03, 5.505), (4.352, W - .03, 5.505)), (1, 0, 0), .105)
    for y in (-1.6, 0, 1.6):
        solid(bk, [(1.26, 4.70), (1.27, 5.28), (4.2, 5.58), (4.2, 5.66), (1.18, 5.36), (1.14, 4.70)], y - .08, y + .08, .02) if False else None
    bt.box(1.0, 1.02, -W + .1, W - .1, 2.6, 4.5, "gloss", "#8a7a3a", 0)
    # Rock with veins of gold and crystals.
    rng = np.random.default_rng(12)
    def ground_(x, y):
        u = (x + 1.6) / 2.6
        return 3.0 + 1.55 * max(0, 1 - u * u) ** .8 * max(0, 1 - (y / 2.75) ** 4) + .4 * (x + 3) * .1
    for k in range(150):
        x, y = rng.uniform(-3.9, .75), rng.uniform(-2.3, 2.3)
        s_ = rng.uniform(.22, .52)
        z = ground_(x, y) - .12 + rng.uniform(-.06, .10)
        P, T = rock(rng, s_)
        col = ("#7a6a58", "#8b7a64", "#6a5c4e", "#94836d")[k % 4]
        bt.add("rock", P + [x, y, z], T, None, None, rgb(col))
        if k % 5 == 0:
            P, T = rock(rng, s_ * .42)
            bt.add("steel", P + [x + .1, y, z + s_ * .55], T, None, None, rgb("#ffd23f"))
    for k in range(16):
        x, y = rng.uniform(-3.2, .3), rng.uniform(-1.8, 1.8)
        d = np.array([rng.uniform(-.5, .5), rng.uniform(-.5, .5), 1.])
        d /= np.linalg.norm(d)
        c = np.array([x, y, ground_(x, y) + .02])
        L = rng.uniform(.35, .7)
        col = ("#5fd4ff", "#b388eb", "#ff5fd0", "#7dffb0")[k % 4]
        bt.cyl(c - d * .2, c + d * L * .7, .085, "glow" if k % 2 else "gloss", col, 6)
        bt.cyl(c + d * L * .7, c + d * L, .085, "glow" if k % 2 else "gloss", col, 6, r2=.004)
    # Rams that push it up: the outside stays, the shiny rod comes along.
    for s in (-1, 1):
        trim.cyl((-.9, s * .98, 1.55), (-.72, s * .98, 2.40), .14, "gloss", SUN, 20)
        glowdot(trim, (-3.92, s * .70, 1.60), (-1, 0, 0), .10, "#ff2a1c")
        glowdot(trim, (-3.92, s * .70, 1.38), (-1, 0, 0), .06, "#ff9a1c")
        solid(trim, [(-3.95, 1.32), (-3.95, 1.70), (-3.86, 1.70), (-3.86, 1.32)], *sorted((s * .52, s * .90)), .02, "gloss", DK)
    fw, bw = big_wheel(R0, .78, .62, SUN, "knob", CHROME, 16, seg=56), Part()
    for y in (.40, -.40):
        bw.put(big_wheel(R0, .72, .62, SUN, "knob", CHROME, 16, dish=.25, seg=56), ((0, y, 0),))
    r.wheels(fw, [(X, -Y - .15, R0), (X, Y + .15, R0), None, None], "Voorwiel")
    r.wheels(bw, [None, None, (-X, -Y + .05, R0), (-X, Y - .05, R0)], "Achterwiel")
    r.seat(*IN(-.20, -.30, .62), 8, True)
    r.grasp("Wheel", *IN(.32, -.30, .87), .22, 44, .52, .10, .04)
    r.guest(*IN(-.20, .42, .56), 8)
    r.dog(3.4, 1.2, 3.10)


def rounded_path(P, rad, n=6):
    P = np.asarray(P, float)
    out = [P[0]]
    for a, b, c in zip(P[:-2], P[1:-1], P[2:]):
        u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b)
        for t in np.linspace(0, 1, n):
            out.append(b + u * rad * (1 - t) ** 2 + v * rad * t ** 2)
    return np.array(out + [P[-1]])


def rock(rng, s):
    """An angular stone, s wide: points and triangles, turned outward."""
    bm = bmesh.new()
    for k in range(13):
        d = rng.normal(size=3)
        d /= np.linalg.norm(d)
        bm.verts.new(d * s * .5 * rng.uniform(.8, 1.1) * [1, 1, .8])
    bmesh.ops.convex_hull(bm, input=bm.verts)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    bm.verts.ensure_lookup_table()
    bm.verts.index_update()
    P = np.array([v.co[:] for v in bm.verts], float)
    T = np.array([[v.index for v in f.verts] for f in bm.faces])
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    inward = np.einsum("ij,ij->i", n, P[T].mean(1) - P.mean(0)) < 0
    T[inward] = T[inward][:, ::-1]
    bm.free()
    if not _out_(P, T):
        T = T[:, ::-1]
    return P, T


def _out_(P, T):
    import basis
    return basis._out(P, T)


def Maaidorser(r):
    """A combine: the reel turns in front, the corn goes in, and straw comes out behind."""
    X, B, R0, RB = 1.60, -1.60, .72, .46
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    YEL, DK = "#ffd21a", "#2b2e32"
    # The body: high shoulders, a grain tank on top, a round tail where the straw falls out.
    side = [(1.05, 1.15), (1.05, 2.50), (.95, 2.62), (-1.90, 2.62), (-2.55, 2.40), (-3.20, 1.75), (-3.28, 1.30), (-2.60, 1.02), (-1.0, .92), (.6, .92)]
    solid(coat, side, -1.05, 1.05, .09)
    for s in (-1, 1):
        # Doors with louvres, a yellow sweep along them.
        solid(coat, [(.72, 1.22), (.72, 2.42), (-1.70, 2.42), (-2.30, 2.22), (-2.60, 1.60), (-1.6, 1.22)], *sorted((s * 1.03, s * 1.16)), .05)
        L = cr([(.70, 0, 1.45), (-.4, 0, 1.50), (-1.4, 0, 1.70), (-2.35, 0, 2.10)], 24)
        w_ = np.linspace(.13, .02, 24)
        trim.sheet(np.array([[(x, s * 1.164, z - w), (x, s * 1.164, z + w)] for (x, _, z), w in zip(L, w_)]), "gloss", YEL, two=True)
        for k in range(8):
            x = -1.50 + .11 * k
            solid(trim, [(x, 1.95), (x + .03, 2.28), (x + .08, 2.28), (x + .05, 1.95)], *sorted((s * 1.155, s * 1.175)), .006, "rubber", INK)
        write_on(trim, "OOGST", (.0, s * 1.166, 1.92), (s * 1., 0, 0), (0, 0, 1), .30, .010, "gloss", YEL)
        glowdot(trim, (-3.10, s * .80, 2.02), (-1, 0, .6), .07, "#ff2a1c")
        glowdot(trim, (-2.92, s * .80, 2.22), (-1, 0, .7), .05, "#ff9a1c")
        # Steps up to the cab, with rails (on his left) and on the other side a toolbox.
    for k in range(5):
        z = .55 + .27 * k
        trim.box(.62, 1.02, -1.62 + .04 * k, -1.26 + .04 * k, z - .015, z + .015, "steel", STEEL, .006)
    for dx in (.60, 1.04):
        trim.pipe([(dx, -1.62, .50), (dx, -1.42, 1.70), (dx, -1.42, 2.55)], .022, "gloss", YEL, 8)
    # The tank with corn in it.
    tank = [(-1.75, 2.60), (-1.98, 3.12), (.62, 3.12), (.40, 2.60)]
    for s in (-1, 1):
        solid(coat, tank, *sorted((s * .92, s * 1.0)), .02, shape=lambda P, s=s: np.column_stack([P[:, 0], P[:, 1] + s * .28 * (P[:, 2] - 2.6) / .52, P[:, 2]]))
    for x0, x1 in ((-1.75, -1.98), (.40, .62)):
        solid(coat, [(-.96, 2.60), (-1.24, 3.12), (1.24, 3.12), (.96, 2.60)], min(x0, x1) + .06, min(x0, x1) + .14, .02, axis="x", shape=lambda P, x0=x0, x1=x1: np.column_stack([P[:, 0] - min(x0, x1) - .1 + x0 + (x1 - x0) * (P[:, 2] - 2.6) / .52, P[:, 1], P[:, 2]]))
    rng = np.random.default_rng(2)
    G = np.array([[(-1.85 + 2.35 * u, -1.14 + 2.28 * v, 2.96 + .38 * math.sin(PI * u) ** .7 * math.sin(PI * v) ** .7 + rng.uniform(-.012, .012)) for v in np.linspace(0, 1, 25)] for u in np.linspace(0, 1, 27)])
    trim.sheet(G, "gloss", "#f5b81c", two=True)
    for k in range(260):
        u, v = rng.uniform(.03, .97, 2)
        z = 2.96 + .38 * math.sin(PI * u) ** .7 * math.sin(PI * v) ** .7
        dome(trim, (-1.85 + 2.35 * u, -1.14 + 2.28 * v, z + .012), (.035, .028, .022), "gloss", ("#ffd23f", "#f5a81c", "#ffe27a")[k % 3], seg=7, rows=4)
    # The pipe that swings out to pour the corn into a wagon: this is what the button does.
    pip = r.part("Pijp", at=(-.95, 1.10, 2.85), move="act", axis=(0, 0, 1), amount=1.45)
    limb(pip, [(-.95, 1.10, 2.30), (-.95, 1.12, 2.95), (-1.10, 1.14, 3.12), (-3.55, 1.20, 3.22), (-3.80, 1.21, 3.18), (-3.92, 1.21, 2.95)], [.15, .15, .15, .13, .14, .15], "gloss", YEL, 22, 50)
    limb(pip, [(-3.90, 1.21, 2.98), (-3.95, 1.21, 2.72)], [.155, .13], "rubber", INK, 20)
    # The cab: all glass in front.
    LV = [(1.55, 2.20, .98, .86, .22, .08), (1.72, 2.30, .96, .90, .22, .08), (1.80, 2.32, .96, .90, .22, .08), (2.95, 2.16, .96, .84, .22, .08), (3.02, 2.14, .96, .83, .22, .08)]
    cabin(coat, trim, glass, LV, (1.78, 2.93), side=((1.06, 1.92),), front=((-.68, .68),), thick=.045, inner="#4a5563", sealr=.018)
    lid(coat, (3.02, 2.34, .92, .90, .30, .14), over=.04, k=(1., .99, .96, .88), dz=(0., .06, .12, .16))
    for y in (-.62, -.30, .30, .62):
        lamp(trim, (2.36, y, 3.08), (1, 0, -.12), .075, "#fff6d8", CHROME, shell=DK)
    trim.box(1.0, 2.24, -.82, .82, 1.55, 1.58, "rubber", DK, .004)
    solid(trim, [(1.98, 1.58), (1.92, 1.86), (2.05, 1.98), (2.14, 1.94), (2.14, 1.58)], -.32, .32, .03, "gloss", "#4a5563")
    seatchair(trim, 1.36, 0, 2.05, .54, .50, .66, 8, "#22252b", YEL)
    trim.lathe([(.20, 0), (.20, .03), (.12, .06), (.10, .34), (.16, .40)], "gloss", DK, 22, at=(1.36, 0, 1.56))
    pad(trim, 1.10, 1.42, .40, .72, 1.98, 2.06, .03, "fabric", "#22252b")
    solid(trim, [(1.10, 1.58), (1.10, 1.98), (1.44, 1.98), (1.44, 1.58)], .38, .74, .02, "gloss", "#4a5563")
    trim.pipe([(2.02, 0, 1.92), (1.78, 0, 2.30)], .026, "rubber", INK, 10)
    w = r.part("Stuur", at=(1.77, 0, 2.31), move="steer", axis=(-.60, 0, .80), amount=2.6)
    steering(w, .20, .016, INK, 3, YEL, .92, "rubber", (1.77, 0, 2.31))
    solid(trim, [(1.80, 2.06), (1.77, 2.36), (1.80, 2.36), (1.84, 2.06)], .44, .74, .010, "rubber", INK)
    solid(trim, [(1.785, 2.10), (1.765, 2.33), (1.770, 2.33), (1.79, 2.10)], .465, .715, .001, "glow", "#8fe36b")
    for s in (-1, 1):
        trim.pipe(cr([(2.22, s * .84, 2.95), (2.50, s * 1.15, 2.98), (2.52, s * 1.22, 2.80)], 10), .018, "rubber", INK, 8)
        solid(trim, [(2.49, 2.35), (2.49, 2.84), (2.55, 2.84), (2.55, 2.35)], *sorted((s * 1.10, s * 1.32)), .025, "rubber", INK)
        solid(trim, [(2.482, 2.39), (2.482, 2.80), (2.49, 2.80), (2.49, 2.39)], *sorted((s * 1.125, s * 1.295)), .002, "darkglass", "#b7d7ea")
    q = r.part("Zwaai", at=(1.55, .55, 3.19), move="spin", axis=(0, 0, 1), amount=5., rate=.01)
    q.lathe([(.002, .17), (.06, .16), (.085, .10), (.09, 0)][::-1], "glow", "#ff8a1f", 18, at=(1.55, .55, 3.19))
    trim.cyl((-2.0, -.55, 2.5), (-2.0, -.55, 3.25), .07, "steel", CHROME, 18)
    limb(trim, [(-2.0, -.55, 3.22), (-2.03, -.55, 3.34), (-2.14, -.55, 3.42)], [.07, .07, .075], "steel", CHROME, 18, 8)
    # The throat and the header with its knives, its worm and its reel.
    solid(coat, [(1.0, 1.05), (1.05, 1.60), (2.25, 1.05), (2.45, .40), (2.10, .35)], -.62, .62, .05)
    H, Wd = 2.30, 2.26
    solid(coat, [(2.42, .22), (2.42, 1.02), (2.52, 1.10), (2.60, 1.02), (2.60, .34), (3.55, .16), (3.60, .10), (2.50, .12)], -Wd, Wd, .02)
    for s in (-1, 1):
        solid(coat, [(2.42, .12), (2.42, 1.10), (2.95, 1.12), (3.60, .52), (4.05, .10), (3.60, .06)], *sorted((s * Wd, s * (Wd + .07))), .02)
        dome(trim, (3.98, s * (Wd + .035), .12), (.22, .055, .06), "gloss", YEL, seg=16, rows=8)
        solid(trim, [(2.52, 1.02), (2.52, 1.10), (3.28, 1.20), (3.28, 1.10)], *sorted((s * 2.16, s * 2.22)), .015, "gloss", YEL)
        lamp(trim, (2.60, s * 2.05, 1.16), (1, 0, -.1), .07, "#fff6d8", CHROME, shell=DK)
    for y in np.linspace(-Wd + .05, Wd - .05, 46):
        trim.cyl((3.56, y, .115), (3.72, y, .105), .022, "steel", SILVER, 5, r2=.004)
    wo = r.part("Worm", at=(2.86, 0, .46), move="spin", axis=(0, 1, 0), amount=1.5, rate=5.)
    wo.cyl((2.86, -Wd + .02, .46), (2.86, Wd - .02, .46), .10, "gloss", DK, 20)
    for s in (-1, 1):
        a = np.linspace(0, 2 * PI * 5, 140)
        y = s * (Wd - .05 - 1.72 * a / a[-1])
        wo.sheet(np.array([[(2.86 + rr * math.cos(s * t), yy, .46 + rr * math.sin(s * t)) for rr in (.10, .21)] for t, yy in zip(a, y)]), "steel", SILVER, two=True)
    re = r.part("Haspel", at=(3.28, 0, 1.14), move="spin", axis=(0, 1, 0), amount=.9, rate=3.4)
    re.cyl((3.28, -2.18, 1.14), (3.28, 2.18, 1.14), .055, "gloss", YEL, 14)
    for k in range(6):
        a = 2 * PI * k / 6
        cx, cz = 3.28 + .56 * math.cos(a), 1.14 + .56 * math.sin(a)
        re.cyl((cx, -2.16, cz), (cx, 2.16, cz), .026, "gloss", RED if k % 2 else YEL, 8)
        for y in (-2.1, -.72, .72, 2.1):
            re.cyl((3.28, y, 1.14), (cx, y, cz), .020, "gloss", YEL, 6)
        for y in np.linspace(-2.05, 2.05, 24):
            re.cyl((cx, y, cz), (cx + .16 * math.cos(a + .9), y, cz + .16 * math.sin(a + .9)), .008, "steel", SILVER, 4)
    # Stalks of corn that stand in front of the knives? No: they grow in the field. A bird on the tail.
    trim.cyl((B, -1.05, RB), (B, 1.05, RB), .08, "gloss", DK, 16)
    trim.cyl((X, -1.0, R0), (X, 1.0, R0), .14, "gloss", DK, 20)
    solid(trim, [(-3.30, 1.05), (-3.42, .86), (-3.28, .84), (-3.10, 1.05)], -.85, .85, .02, "gloss", DK)
    q = Part()
    tyre(q, R0, .56, .40, "knob", SOOT, 48)
    f2 = big_wheel(R0, .56, .40, YEL, "slick", CHROME, 10, dish=.35)
    q = big_wheel(R0, .56, .40, YEL, "knob", CHROME, 10, dish=.35)
    b2 = big_wheel(RB, .34, .24, YEL, "knob", CHROME, 8, dish=.40, seg=36)
    r.wheels(q, [(X, -1.36, R0), (X, 1.36, R0), None, None], "Voorwiel")
    r.wheels(b2, [None, None, (B, -1.24, RB), (B, 1.24, RB)], "Achterwiel")
    r.seat(1.38, 0, 2.05, 8, True)
    r.grasp("Wheel", 1.77, 0, 2.31, .20, 37, .50, .10, 1.59)
    r.guest(1.26, .56, 2.06, 4)
    r.dog(-2.35, 0, 2.62)


def corn(p, at, s, rng, col=None, warm=False):
    """One popped corn: a few soft knobs."""
    c = col or ("#fffdf4", "#fff3cf", "#ffe9a8")[int(rng.integers(3))]
    at = np.asarray(at, float)
    for k in range(4):
        d = rng.normal(size=3)
        d /= np.linalg.norm(d)
        dome(p, at + d * s * .32, (s * .42,) * 3, "gloss", c, seg=8, rows=5)
    dome(p, at - [0, 0, s * .2], (s * .20,) * 3, "gloss", "#e8a53a", seg=7, rows=5)


def Popcornwagen(r):
    """A little van with the biggest bucket of popcorn on its back, warm under a glass bell."""
    X, B, R0, Y = 1.05, -1.05, .33, .74
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    # The front: round as a loaf, an open doorway on both sides.
    LV = [(.32, 1.62, .02, .80, .42, .10), (.48, 1.74, .02, .84, .44, .10), (.80, 1.74, .02, .85, .40, .10), (1.05, 1.62, .02, .84, .30, .10), (1.10, 1.58, .02, .84, .28, .10), (1.66, 1.30, .02, .78, .26, .10), (1.74, 1.25, .02, .77, .28, .10)]
    cabin(coat, trim, glass, LV, (1.09, 1.64), side=((.14, .82),), front=((-.57, .57),), back=(), thick=.04, inner="#fff3d6", sealr=.016, two=1.05)
    lid(trim, (1.74, 1.28, .0, .78, .30, .12), over=.05, mat="gloss", col=WHITE_)
    trim.box(.04, 1.55, -.78, .78, .34, .37, "rubber", "#8a4a26", .004)
    for z in (1.05,):
        f = lambda z_: [float(v) for v in lerp([z_], LV)[0]]
    # A smile: grille, lamps like eyes.
    G = cr([(1.700, -.42, .74), (1.775, -.22, .63), (1.785, 0, .60), (1.775, .22, .63), (1.700, .42, .74)], 22)
    trim.pipe(G, .020, "steel", CHROME, 10)
    trim.pipe(G + [.004, 0, -.07] * np.array([1, 1, 1]), .016, "steel", CHROME, 10)
    for s in (-1, 1):
        lamp(trim, (1.655, s * .46, .90), (1, s * .20, 0), .115, "#fff6d8", CHROME)
        glowdot(trim, (1.60, s * .62, .62), (1, s * .5, 0), .038, "#ff9a1c")
        mirror(trim, (1.25, s * .82, 1.12), (1.36, s * 1.0, 1.24), .075, .06, CHROME)
        for x in (X, B):
            mudguard(coat, (x, s * .80, R0), .43, .26, -2, 182, crown=.35, thick=.012)
    trim.sweep(cr([(1.45, -.86, .42), (1.76, -.55, .40), (1.84, 0, .40), (1.76, .55, .40), (1.45, .86, .42)], 30), np.array([(-.01, -.05), (.02, -.04), (.03, 0), (.02, .04), (-.01, .05)]), "steel", CHROME)
    # The floor behind and a skirt of lamps.
    solid(coat, [(.06, .32), (.06, .62), (-1.74, .62), (-1.80, .56), (-1.80, .36), (-1.70, .32)], -.84, .84, .03)
    for s in (-1, 1):
        trim.pipe([(.02, s * .848, .56), (-1.72, s * .848, .56)], .012, "steel", CHROME, 8)
        for k, x in enumerate(np.linspace(-.42, -.02, 4)):
            trim.ball((x, s * .85, .47), .030, "glow", "#ffe08a", 12, 8)
        for k, x in enumerate(np.linspace(-1.70, -1.52, 2)):
            trim.ball((x, s * .85, .47), .030, "glow", "#ffe08a", 12, 8)
        glowdot(trim, (-1.80, s * .66, .48), (-1, 0, 0), .055, "#ff2a1c")
    # The bucket: stripes as they should be, wider at the top, a zigzag rim.
    c0, n = np.array([-.86, 0, .62]), 48
    def bucket(k, z, zz=0):
        a = np.arange(n) / n * 2 * PI
        o = oval(k, k * .96, 3.2, n)
        return np.column_stack([c0[0] + o[:, 0], o[:, 1], np.full(n, c0[2] + z) + zz * (np.arange(n) % 4 < 2)])
    rows = [bucket(.60, 0), bucket(.64, .30), bucket(.70, .70), bucket(.76, 1.05), bucket(.775, 1.14, .05)]
    for V, T, N, U, C in [(None,) * 5][:0]:
        pass
    skin(trim, rows, "gloss", RED, False, lambda c: RED if int(((math.atan2(c[1], c[0] - c0[0]) / 2 / PI + 1) * n - .5) / 4) % 2 else "#ffffff", two=True, hard=60)
    for s in (-1, 1):
        badge(trim, circle(0, 0, .25, 40), (-.86, s * .690, 1.14), (0, s, -.10), .016, "gloss", SUN)
        write_on(trim, "POP!", (-.86, s * .712, 1.065), (s * 1., 0, 0), (0, 0, 1), .19, .012, "gloss", RED)
    # The heap.
    rng = np.random.default_rng(21)
    heap = lambda x, y: 1.76 + .50 * max(0, 1 - ((x - c0[0]) / .76) ** 2 - (y / .73) ** 2) ** .7
    dome(trim, (-.86, 0, 1.72), (.71, .68, .48), "gloss", "#f3cf7a", seg=30, rows=16)
    for k in range(125):
        a, q = rng.uniform(0, 2 * PI), math.sqrt(rng.uniform(0, 1)) * .97
        x, y = c0[0] + .76 * q * math.cos(a), .73 * q * math.sin(a)
        corn(trim, (x, y, heap(x, y) + .02), rng.uniform(.10, .16), rng)
    # The lid of the pan pops up and down with the button, corn flies along.
    pan = r.part("Deksel", at=(-.86, 0, 2.28), move="arm", axis=(0, 0, 1), amount=.34, rate=9.)
    pan.lathe([(.002, .30), (.05, .29), (.08, .25), (.05, .21), (.05, .19), (.30, .15), (.46, .06), (.50, 0), (.47, .0), (.28, .11), (.002, .15)], "steel", CHROME, 36, at=(-.86, 0, 2.30))
    pan.ball((-.86, 0, 2.63), .055, "gloss", RED, 16, 10)
    # A sign with bulbs that says what it smells like.
    for s in (-1, 1):
        trim.pipe([(-.02, s * .62, 1.76), (-.02, s * .62, 2.34)], .018, "steel", CHROME, 8)
    solid(trim, [(-.72, 1.90), (-.72, 2.26), (-.62, 2.36), (.62, 2.36), (.72, 2.26), (.72, 1.90)], -.06, .02, .02, "gloss", RED, axis="x")
    write_on(trim, "POPCORN", (.024, 0, 2.05), (0, -1, 0), (0, 0, 1), .185, .012, "glow", "#ffe08a")
    P_ = rounded_path([(.02, -.68, 1.94), (.02, -.68, 2.24), (.02, -.60, 2.32), (.02, .60, 2.32), (.02, .68, 2.24), (.02, .68, 1.94), (.02, -.66, 1.935)], .02)
    seglen = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P_, axis=0), axis=1))]
    for k, d in enumerate(np.linspace(0, seglen[-1], 27)[:-1]):
        c = [np.interp(d, seglen, P_[:, i]) for i in range(3)]
        trim.ball((.028, c[1], c[2]), .020, "glow", "#fff2c0" if k % 2 else "#ffb02e", 10, 6)
    # Inside.
    solid(trim, [(1.20, .37), (1.14, .96), (1.24, 1.08), (1.52, 1.05), (1.60, .37)], -.72, .72, .03, "gloss", "#d8262c")
    gauge(trim, (1.135, -.34, .86), (-.995, 0, .10), .07, .4)
    gauge(trim, (1.135, .10, .86), (-.995, 0, .10), .045, -.4)
    for y in (-.34, .34):
        seatchair(trim, .50, y, .74, .48, .46, .50, 10, "#fff3d6", RED, head=False)
        solid(trim, [(.28, .37), (.28, .66), (.70, .66), (.70, .37)], y - .20, y + .20, .02, "gloss", RED)
    trim.pipe([(1.24, -.34, .82), (.98, -.34, 1.03)], .022, "steel", CHROME, 10)
    w = r.part("Stuur", at=(.96, -.34, 1.045), move="steer", axis=(-.72, 0, .69), amount=2.2)
    steering(w, .18, .014, "#fff3d6", 3, RED, .76, "gloss", (.96, -.34, 1.045))
    q = Part()
    tyre(q, R0, .16, .20, "road", wall="#ffffff")
    rim(q, .20, .13, "moon", RED, CHROME)
    r.wheels(q, [(X, -Y - .06, R0), (X, Y + .06, R0), (B, -Y - .06, R0), (B, Y + .06, R0)], "Wiel")
    r.seat(.52, -.34, .74, 8, True)
    r.grasp("Wheel", .96, -.34, 1.045, .18, 44, .50, .10, .38)
    r.guest(.52, .34, .74, 8)
    r.dog(-.10, 0, .63)


def Hotdogwagen(r):
    """A sausage in a bun, six metres long, with mustard. It wobbles."""
    X, B, R0, Y = 1.60, -1.60, .36, .81
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    glass = r.part("Ruiten", clear=True)
    SAUS, BUN = "#c8452a", "#f0c07a"
    # The bun, in two halves: the lacquer of the garage. He may have it blue.
    half = [(-2.42, .10, .56, .80, 2, 2.4), (-2.30, .52, .40, 1.16, 2.4, 3), (-1.80, .88, .30, 1.42, 2.6, 3.4), (-.6, .97, .28, 1.52, 2.7, 3.6), (.6, .97, .28, 1.50, 2.7, 3.6), (1.80, .88, .30, 1.36, 2.6, 3.4), (2.30, .52, .40, 1.10, 2.4, 3), (2.42, .10, .56, .80, 2, 2.4)]
    edge = carve(coat, trim, np.linspace(-2.42, 2.42, 60), half, .12, 1.62, .60, .62, inner="#fff0d0", n=52)
    trim.pipe(edge + [0, 0, .005], .030, "gloss", "#fff6e2", 10, loop=True)
    # Sesame.
    rng = np.random.default_rng(5)
    for k in range(120):
        x = rng.uniform(-2.0, 2.0)
        w, lo, hi, a, b = lerp([x], half)[0]
        t = rng.uniform(.25, 1.05) * (1 if k % 2 else -1)
        y, z = w * math.copysign(abs(math.sin(t)) ** (2 / a), t), (lo + hi) / 2 + (hi - lo) / 2 * abs(math.cos(t)) ** (2 / a)
        if .05 < x < 1.70 and abs(y) < .68:
            continue
        dome(trim, (x, y, z + .006), (.034, .020, .012), "gloss", "#fff3d6", R=rotz(rng.uniform(0, 3)), seg=8, rows=5)
    # The sausage bends upward at both ends; behind him it lies on top, in front it comes out under the screen.
    saus = cr([(-2.95, 0, 1.52), (-2.62, 0, 1.40), (-2.0, 0, 1.36), (-1.0, 0, 1.44), (-.25, 0, 1.50), (.0, 0, 1.50)], 40)
    limb(trim, saus, [.02] + [.30 * math.sin(min(1, .25 + k / 5.) * PI / 2) for k in range(5)] + [.38] * 32 + [.36, .30], "gloss", SAUS, 34, up=(0, 0, 1))
    nose = cr([(1.66, 0, 1.12), (2.0, 0, 1.08), (2.62, 0, 1.08), (3.0, 0, 1.24)], 26)
    limb(trim, nose, [.20, .30, .34, .35, .355] + [.36] * 14 + [.355, .34, .31, .26, .19, .10, .015], "gloss", SAUS, 34, up=(0, 0, 1))
    for path, rad in ((saus, .38), (nose, .36)):
        for t in (np.linspace(.15, .85, 6) if len(path) > 30 else (.35, .6)):
            c = path[int(t * (len(path) - 1))]
            for s in (-1, 1):
                trim.pipe([(c[0] - .12 + .24 * u, s * rad * math.sin(.75 + .35 * u), c[2] + rad * math.cos(.75 + .35 * u) + .002) for u in np.linspace(0, 1, 6)], .012, "gloss", "#8a2a18", 6)
    # Mustard: a zigzag.
    def zig(path, rad, n, w=.17):
        L = []
        for k in range(n * 8 + 1):
            u = k / (n * 8)
            c = cr(path, 200)[int(u * 199)]
            y = w * math.sin(u * n * PI) * 1.
            L.append((c[0], y, c[2] + math.sqrt(max(0, rad * rad - y * y)) + .018))
        return np.array(L)
    trim.pipe(zig(saus[8:], .38, 10), .040, "gloss", "#ffcf1a", 12)
    trim.pipe(zig(nose[2:20], .36, 5), .040, "gloss", "#ffcf1a", 12)
    # Lettuce between bun and sausage.
    for x0, x1 in ((-2.25, .02),):
        for s in (-1, 1):
            G = np.array([[(x, s * (.36 + .20 * v), 1.40 + .10 * v + .055 * math.sin(x * 19 + s) * v + (.02 * math.sin(x * 41) * v)) for v in np.linspace(0, 1, 5)] for x in np.linspace(x0, x1, 90)])
            trim.sheet(G, "gloss", "#6cc24a", two=True)
    # Screen and hoop.
    G = np.array([[(1.62 - .42 * v - .34 * abs(u) ** 2.2, u * (.66 - .06 * v), 1.36 + .52 * v - .03 * abs(u) ** 2) for u in np.linspace(-1, 1, 19)] for v in np.linspace(0, 1, 8)])
    glass.sheet(G, "glass", "#bfe0e8", two=True)
    trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[:, -1][::-1]]), .018, "steel", CHROME, 10)
    # Two bottles: ketchup and mustard, that squirt with the button.
    for s, c, cap, nm in ((-1, "#d8262c", "#ffffff", "FlesR"), (1, "#ffcf1a", "#d8262c", "FlesG")):
        f = r.part(nm, at=(-1.55, s * .78, 1.40), move="act", axis=(1, 0, 0), amount=s * .35, rate=5.)
        f.lathe([(.002, 0), (.13, 0), (.145, .02), (.145, .12), (.128, .16), (.128, .34), (.145, .38), (.140, .50), (.075, .58), (.070, .62)], "gloss", c, 28, at=(-1.55, s * .78, 1.30))
        f.lathe([(.075, .60), (.075, .66), (.030, .72), (.016, .84), (.002, .845)], "gloss", cap, 22, at=(-1.55, s * .78, 1.30))
        badge(f, circle(0, 0, .075, 24), (-1.55, s * .912, 1.56), (0, s, 0), .006, "gloss", WHITE_)
        limb(f, [(-1.55, s * .92, 1.53), (-1.55, s * .924, 1.585)], [.028, .006], "gloss", c, 10)
    # Lamps, bumpers, plate.
    for f, b in ((2.52, 1), (-2.52, -1)):
        trim.sweep(cr([(f - b * .62, -.80, .46), (f - b * .16, -.52, .44), (f, 0, .44), (f - b * .16, .52, .44), (f - b * .62, .80, .46)], 28), np.array([(-.01, -.05), (.02, -.04), (.03, 0), (.02, .04), (-.01, .05)]), "steel", CHROME)
    for s in (-1, 1):
        lamp(trim, (2.24, s * .56, .82), (1, s * .35, 0), .12, "#fff6d8", CHROME)
        glowdot(trim, (-2.30, s * .54, .80), (-1, s * .4, 0), .065, "#ff2a1c")
        glowdot(trim, (-2.22, s * .64, .98), (-1, s * .5, 0), .045, "#ff9a1c")
        mirror(trim, (1.36, s * .72, 1.42), (1.42, s * .92, 1.56), .075, .055, CHROME)
        for x in (X, B):
            a_ = np.linspace(-.05, PI + .05, 25)
            G = np.array([[(x + rr * math.cos(t), s * (lerp([x], half)[0][0] + .004 + (.02 if rr > .3 else 0)), max(.30, R0 + rr * math.sin(t))) for t in a_] for rr in (.46, .40, .01)])
            trim.sheet(G, "rubber", "#17110c", two=True)
            trim.pipe([(x + .46 * math.cos(t), s * (lerp([x], half)[0][0] + .016), R0 + .46 * math.sin(t)) for t in a_], .022, "gloss", "#fff6e2", 8)
    # Inside: a bench in ketchup red.
    pad(trim, .22, .74, -.52, .52, .76, .94, .05, "fabric", RED)
    pad(trim, .12, .24, -.52, .52, .86, 1.44, .05, "fabric", RED, shape=lambda P: np.column_stack([P[:, 0] - .10 * (P[:, 2] - .86), P[:, 1], P[:, 2]]))
    solid(trim, [(1.30, .66), (1.24, 1.16), (1.34, 1.26), (1.52, 1.24), (1.56, .66)], -.52, .52, .03, "gloss", RED)
    gauge(trim, (1.236, -.24, 1.05), (-.99, 0, .12), .070, .5)
    gauge(trim, (1.236, .06, 1.05), (-.99, 0, .12), .050, -.5)
    gauge(trim, (1.236, .24, 1.05), (-.99, 0, .12), .050, 0.)
    trim.pipe([(1.34, -.24, 1.02), (1.08, -.24, 1.20)], .022, "steel", CHROME, 10)
    w = r.part("Stuur", at=(1.06, -.24, 1.215), move="steer", axis=(-.78, 0, .62), amount=2.2)
    steering(w, .18, .015, "#ffcf1a", 3, RED, .67, "gloss", (1.06, -.24, 1.215))
    q = Part()
    tyre(q, R0, .18, .22, "road", wall="#ffffff")
    rim(q, .22, .15, "moon", CHROME, SILVER, mat="steel")
    r.wheels(q, [(X, -Y - .05, R0), (X, Y + .05, R0), (B, -Y - .05, R0), (B, Y + .05, R0)], "Wiel")
    r.seat(.48, -.24, .94, 6, True)
    r.grasp("Wheel", 1.06, -.24, 1.215, .18, 38, .55, .10, .64)
    r.guest(.48, .26, .94, 6)
    r.dog(-2.15, 0, 1.75, 0, "Seat")


def Bank(r):
    """The sofa from the living room, with the lamp, the plant and the remote control. He steers with that."""
    X, B, R0, Y = .39, -.39, .11, .86
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    # A frame with fat arms and a round back, all in the cloth of the garage.
    solid(coat, [(-.50, .20), (-.50, .40), (.46, .40), (.46, .20)], -1.0, 1.0, .05)
    pad(coat, -.58, -.36, -1.0, 1.0, .30, .98, .09, "gloss", WHITE, 6, shape=lambda P: np.column_stack([P[:, 0] - .12 * (P[:, 2] - .3), P[:, 1], P[:, 2] + .03 * np.cos(P[:, 1] * 1.5)]))
    for s in (-1, 1):
        pad(coat, -.54, .50, *sorted((s * .84, s * 1.06)), .22, .60, .08, "gloss", WHITE, 6)
        limb(coat, [(-.50, s * .95, .60), (.0, s * .95, .615), (.44, s * .95, .60), (.52, s * .95, .58)], [.10, .115, .115, .09], "gloss", WHITE, 22, 16)
        q = Part()
        q.lathe([(.108, 0), (.100, .014), (.060, .020), (.002, .022)], "gloss", WHITE, 28)
        coat.put(q, ((.515, s * .95, .585),), R=FW)
        dome(trim, (.542, s * .95, .585), (.012, .022, .022), "steel", GOLD, seg=14, rows=8)
        # Lamps in the front of the arms.
        lamp(trim, (.505, s * .95, .36), (1, 0, 0), .075, "#fff1b8", GOLD)
        glowdot(trim, (-.60, s * .80, .42), (-1, 0, 0), .045, "#ff2a1c", ring=GOLD)
    # Three seat cushions with piping, three behind his back, two loose ones.
    for y in (-.56, 0, .56):
        def plump(P, y=y):
            Q = P.copy()
            k = np.clip(1 - np.abs((P[:, 1] - y) / .28) ** 3, 0, 1) * np.clip(1 - np.abs((P[:, 0] - .06) / .43) ** 3, 0, 1)
            Q[:, 2] += .035 * k * (P[:, 2] > .46)
            return Q
        cushion(coat, (.06, y, .47), (.42, .272, .085))
        cushion(coat, (-.36, y, .76), (.085, .270, .215), lean=.14)
        for dx in (-.0,):
            trim.pipe([(.475, y - .26 + .52 * u, .47 + .002) for u in np.linspace(0, 1, 5)], .008, "gloss", "#fff3d6", 6)
        dome(trim, (-.268, y, .78), (.010, .022, .022), "gloss", "#fff3d6", seg=12, rows=6)
    cushion(trim, (-.16, .74, .70), (.055, .17, .17), "#ffd23f", lean=.5, yaw=-.5)
    cushion(trim, (-.17, -.76, .70), (.055, .16, .16), "#ff5f8f", lean=.5, yaw=.5)
    # A standing lamp behind the arm that goes on, a rubber plant behind the other.
    trim.lathe([(.002, .03), (.10, .02), (.12, 0)], "steel", GOLD, 24, at=(-.66, .82, .30))
    trim.pipe(cr([(-.66, .82, .30), (-.66, .82, 1.2), (-.62, .82, 1.62), (-.45, .80, 1.76), (-.34, .79, 1.70)], 24), .014, "steel", GOLD, 10)
    trim.lathe([(.075, .20), (.17, 0)], "fabric", "#fff0c0", 30, at=(-.32, .79, 1.48))
    trim.lathe([(.168, .004), (.073, .20)], "glow", "#ffe9a8", 30, at=(-.32, .79, 1.48))
    trim.ball((-.32, .79, 1.55), .045, "lamp", "#fff2c0", 14, 8)
    trim.lathe([(.002, 0), (.085, 0), (.11, .17), (.12, .18), (.12, .20), (.10, .20), (.002, .18)], "gloss", "#ff8a1f", 26, at=(-.68, -.80, .30))
    solid(trim, [(-.80, .26), (-.80, .30), (-.50, .30), (-.50, .26)], -.98, .98, .008, "wood", "#8a5428")
    rng = np.random.default_rng(9)
    for k in range(11):
        a = 2.4 * k
        h = .35 + .055 * k
        c = np.array([-.68, -.80, .50])
        d = np.array([math.cos(a), math.sin(a), 0])
        top_ = c + [0, 0, h] + d * .06
        e = top_ + d * .20 + [0, 0, .10]
        trim.pipe([c + d * .02, top_], .008, "gloss", "#5a7a34", 6)
        G = []
        side_ = np.array([-d[1], d[0], 0])
        for u in np.linspace(0, 1, 7):
            m = top_ + (e - top_) * u - np.array([0, 0, .09 * u * u])
            G.append([m - side_ * .060 * math.sin(PI * min(1, u * .95 + .04)) + [0, 0, .015], m, m + side_ * .060 * math.sin(PI * min(1, u * .95 + .04)) + [0, 0, .015]])
        trim.sheet(np.array(G), "gloss", ("#3f8f3f", "#4fa54a", "#357a38")[k % 3], two=True)
    # The foot rest that comes out when he leans back.
    f = r.part("Voetsteun", at=(.44, 0, .36), move="act", axis=(0, 1, 0), amount=-1.25, coat=True)
    pad(f, .44, .54, -.80, .80, -.02 + .15, .37, .035, "gloss", WHITE, 5)
    # A little table with a drink and popcorn on his right, a rug hanging over the back.
    tb = r.part("Tafel", at=(.05, 1.06, .52), move="grow", axis=(0, 0, 1))
    tb.lathe([(.19, 0), (.20, .012), (.19, .024), (.002, .024)], "wood", "#c08a4a", 30, at=(.05, 1.26, .60))
    tb.pipe([(.05, 1.26, .60), (.05, 1.10, .46)], .014, "steel", GOLD, 8)
    tb.lathe([(.002, 0), (.030, 0), (.038, .11), (.032, .11), (.027, .015)], "gloss", "#5fd4ff", 18, at=(-.03, 1.22, .624))
    tb.pipe([(-.03, 1.22, .65), (-.01, 1.25, .80)], .005, "gloss", RED, 6)
    tb.lathe([(.002, 0), (.050, 0), (.070, .11), (.066, .11)], "gloss", RED, 20, at=(.11, 1.29, .624))
    for k in range(16):
        corn(tb, (.11 + rng.uniform(-.045, .045), 1.29 + rng.uniform(-.045, .045), .74 + rng.uniform(0, .03)), .038, rng)
    # What he steers with: a remote control on a bendy arm, buttons lit.
    p = r.part("Stuur", at=(.36, -.14, .66), move="steer", axis=(0, 0, 1), amount=1.0)
    trim.pipe(cr([(.44, -.14, .42), (.50, -.14, .58), (.40, -.14, .66)], 10), .013, "rubber", INK, 8)
    solid(p, [(.22, .655), (.22, .690), (.44, .715), (.44, .680)], -.205, -.075, .012, "rubber", INK)
    for i in range(4):
        for j in range(3):
            x = .26 + .045 * i
            dome(p, (x, -.17 + .030 * j, .696 + (x - .22) * .114), (.012, .011, .006), "glow", (RED, SUN, "#5fd4ff", "#8fe36b")[(i + j) % 4] if i < 3 else "#ffffff", seg=10, rows=6)
    # Castors, and a fan in the back that drives it.
    q = Part()
    tyre(q, R0, .07, .062, "slick")
    rim(q, .062, .055, "moon", GOLD, STEEL, mat="steel")
    for x in (X, B):
        for s in (-1, 1):
            solid(trim, [(x - .03, .11), (x - .04, .23), (x + .04, .23), (x + .03, .11)], *sorted((s * (Y - .055), s * (Y - .045))), .002, "steel", GOLD)
            solid(trim, [(x - .05, .20), (x - .05, .23), (x + .05, .23), (x + .05, .20)], *sorted((s * (Y - .06), s * (Y + .06))), .008, "steel", GOLD)
    limb(trim, [(-.52, .0, .24), (-.66, .0, .20), (-.78, .0, .22)], [.035, .040, .048], "steel", CHROME, 18, 8)
    r.wheels(q, [(X, -Y, R0), (X, Y, R0), (B, -Y, R0), (B, Y, R0)], "Wiel")
    r.seat(.02, -.14, .575, 14, True)
    r.grasp("Bars", .30, -.14, .70, .07, 4, .36, .10, -.12, .7)
    r.guest(.02, .42, .575, 14)
    r.dog(.06, -.60, .575, 0, "Seat")


def cushion(p, at, size, col=WHITE, lean=0., yaw=0., power=4.5, mat=None):
    """A soft pillow: size = half (ahead, right, up), fat in the middle and thin at the edges."""
    sx, sy, sz = size
    k = int(np.argmin(size))
    rows, m = [], 40
    others = [i for i in range(3) if i != k]
    for t in np.linspace(-PI / 2, PI / 2, 15):
        c, s_ = max(.01, math.cos(t) ** .42), math.sin(t)
        o = oval(size[others[0]] * c, size[others[1]] * c, power, m)
        P = np.zeros((m, 3))
        P[:, others[0]], P[:, others[1]] = o[:, 0], o[:, 1]
        P[:, k] = size[k] * s_ * (1 + .25 * c ** 4 * 0)
        rows.append(P)
    c, s_ = math.cos(lean), math.sin(lean)
    R = np.array([[c, 0, -s_], [0, 1., 0], [s_, 0, c]])
    cy, sy_ = math.cos(yaw), math.sin(yaw)
    R = np.array([[cy, -sy_, 0], [sy_, cy, 0], [0, 0, 1.]]) @ R
    skin(p, [q @ R.T + np.asarray(at, float) for q in rows], mat or ("gloss" if col == WHITE else "fabric"), col, False)


def Winkelwagen(r):
    """A shopping trolley with him in the basket and four bottles of cola as rockets."""
    X, B, R0, Y = .38, -.38, .07, .26
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    # The basket of wire: wider and higher towards the handle.
    def edge(z):
        u = (z - .46) / .50
        return (-.40 - .16 * u, .52 + .10 * u, .20 + .09 * u, .25 + .10 * u)        # back, front, half width in front, behind
    wire = dict(mat="steel", col=CHROME, seg=6)
    for z in np.linspace(.46, .96, 8):
        b, f, wf, wb = edge(z)
        L = rounded_path([(b, 0, z), (b, -wb, z), (f, -wf, z), (f, wf, z), (b, wb, z), (b, 0, z)], .06, 4)
        trim.pipe(L, .0045 if .47 < z < .95 else .0095, **wire)
    B0, B1 = edge(.46), edge(.96)
    for u in np.linspace(0, 1, 17):
        for s in (-1, 1):
            a = (B0[0] + (B0[1] - B0[0]) * u, s * (B0[3] + (B0[2] - B0[3]) * u), .46)
            c = (B1[0] + (B1[1] - B1[0]) * u, s * (B1[3] + (B1[2] - B1[3]) * u), .96)
            trim.pipe([a, c], .0032, **wire)
        trim.pipe([(B0[0] + (B0[1] - B0[0]) * u, -(B0[3] + (B0[2] - B0[3]) * u), .46), (B0[0] + (B0[1] - B0[0]) * u, B0[3] + (B0[2] - B0[3]) * u, .46)], .0032, **wire)
    for v in np.linspace(-1, 1, 9):
        trim.pipe([(B0[1], v * B0[2], .46), (B1[1], v * B1[2], .96)], .0032, **wire)
        trim.pipe([(B0[0], v * B0[3], .46), (B1[0], v * B1[3], .96)], .0032, **wire)
        trim.pipe([(B0[0], v * B0[3], .461), (B0[1], v * B0[2], .461)], .0032, **wire)
    # The frame, a coloured handle, a nose with a number: these wear his paint.
    for s in (-1, 1):
        coat.pipe(cr([(-.72, s * .30, 1.02), (-.62, s * .30, .92), (-.50, s * .27, .50), (-.42, s * .27, .20), (-.30, s * .27, .15), (.36, s * .22, .15), (.44, s * .20, .20)], 34), .015, "gloss", WHITE, 12)
        coat.pipe(cr([(-.44, s * .265, .30), (-.10, s * .255, .40), (.46, s * .215, .45)], 12), .013, "gloss", WHITE, 10)
        coat.pipe([(.36, s * .22, .16), (.42, s * .21, .45)], .011, "gloss", WHITE, 10)
    coat.cyl((-.725, -.325, 1.03), (-.725, .325, 1.03), .022, "gloss", WHITE, 18)
    for s in (-1, 1):
        trim.cyl((-.725, s * .325, 1.03), (-.725, s * .345, 1.03), .027, "rubber", INK, 16)
    for z in (.17,):
        for x in np.linspace(-.30, .34, 9):
            trim.pipe([(x, -.24, z), (x, .24, z)], .005, **wire)
    solid(coat, [(-.17, .60), (-.19, .82), (.19, .82), (.17, .60)], .575, .592, .006, axis="x", shape=lambda P: np.column_stack([P[:, 0] + .20 * (P[:, 2] - .60), P[:, 1], P[:, 2]]))
    number(trim, "1", (.618, 0, .71), (1, 0, -.20), .13)
    for s in (-1, 1):
        lamp(trim, (.585, s * .145, .52), (1, 0, 0), .045, "#fff6d8", CHROME, shell=RED)
        glowdot(trim, (-.53, s * .24, .40), (-1, 0, 0), .026, "#ff2a1c")
    # Groceries round him: a melon, bananas, milk, a loaf, a pineapple, crisps.
    dome(trim, (.42, -.06, .575), (.115, .105, .105), "gloss", "#2f8f3a", seg=24, rows=14)
    for k in range(9):
        a = 2 * PI * k / 9
        trim.pipe([(.42 + .117 * math.cos(t), -.06 + .107 * math.sin(t) * math.cos(a), .575 + .107 * math.sin(t) * math.sin(a)) for t in np.linspace(.35, PI - .35, 9)], .006, "gloss", "#8fd45a", 5)
    for k in range(3):
        limb(trim, [(.24, .15 + .028 * k, .52), (.33, .17 + .030 * k, .50), (.43, .15 + .028 * k, .56)], [.012, .022, .009], "gloss", SUN, 10, 12)
    solid(trim, [(.12, .47), (.12, .62), (.155, .69), (.19, .62), (.19, .47)], -.24, -.17, .004, "gloss", WHITE_)
    trim.box(.118, .192, -.242, -.168, .50, .58, "gloss", "#1f8fe0", .003)
    hull(trim, np.linspace(-.02, .24, 10), [(-.02, .01, .50, .52, 2, 2), (.02, .035, .475, .555, 2.4, 3), (.11, .040, .47, .57, 2.4, 3), (.20, .035, .475, .555, 2.4, 3), (.24, .01, .50, .52, 2, 2)], "gloss", "#d99a4a", 18, lift=lambda x: (.20, 0))
    dome(trim, (.47, .12, .66), (.050, .050, .075), "gloss", "#e0a02a", seg=14, rows=12)
    for k in range(9):
        a = 2.4 * k
        trim.pipe([(.47, .12, .73), (.47 + .03 * math.cos(a), .12 + .03 * math.sin(a), .79), (.47 + .06 * math.cos(a), .12 + .06 * math.sin(a), .82 - .01 * k * .3)], .006, "gloss", "#4c9a3f", 5)
    # A cushion to sit on.
    cushion(trim, (-.22, 0, .505), (.20, .20, .040), "#5fd4ff")
    # Cola rockets: four bottles upside down behind the basket.
    for k, (y, z) in enumerate(((-.20, .62), (.20, .62), (-.20, .80), (.20, .80))):
        q = Part()
        q.lathe([(.002, .30), (.040, .29), (.052, .26), (.052, .10), (.046, .07), (.050, .04), (.040, -.01), (.018, -.06), (.018, -.085), (.002, -.085)][::-1], "gloss", "#3a1206", 24)
        q.lathe([(.053, .20), (.053, .11)][::-1], "gloss", RED, 24)
        q.lathe([(.0535, .165), (.0535, .145)][::-1], "gloss", WHITE_, 24)
        q.lathe([(.021, -.062), (.021, -.088), (.002, -.09)], "gloss", RED, 16)
        trim.put(q, ((-.70, y, z),), R=np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]) @ np.eye(3))
        trim.pipe([(-.52, y - .055, z), (-.60, y, z + .056), (-.52, y + .055, z)], .006, "steel", STEEL, 6)
    # A coin lock with a coin on a chain, a flag from a chip bag.
    trim.box(-.75, -.70, -.05, .05, 1.045, 1.085, "gloss", SUN, .008)
    trim.pipe(cr([(-.72, .04, 1.05), (-.70, .10, .98), (-.70, .16, 1.02)], 8), .004, "steel", CHROME, 5)
    # Wheels in their swivels.
    for x in (X, B):
        for s in (-1, 1):
            for d in (-.022, .022):
                solid(trim, [(x - .012, .07), (x - .025, .145), (x + .025, .145), (x + .012, .07)], s * Y + d - .002, s * Y + d + .002, .001, "steel", CHROME)
            trim.cyl((x, s * Y, .14), (x, s * Y, .165), .020, "steel", CHROME, 12)
    q = Part()
    o = Part()
    o.lathe([(.010, -.016), (.058, -.017), (.070, -.010), (.070, .010), (.058, .017), (.010, .016)], "rubber", "#3a3f45", 28)
    o.lathe([(.002, .018), (.030, .018), (.040, .0175)][::-1], "gloss", RED, 24)
    o.lathe([(.040, -.0175), (.030, -.018), (.002, -.018)][::-1], "gloss", RED, 24)
    q.put(o, ((0, 0, 0),), R=AX)
    r.wheels(q, [(X, -Y, R0), (X, Y, R0), (B, -Y, R0), (B, Y, R0)], "Wiel")
    # He holds the front edge, and steers by leaning: a rope from it to his hands.
    p = r.part("Touw", at=(.60, 0, .90), move="steer", axis=(0, 0, 1), amount=.45)
    p.pipe(cr([(.60, -.20, .93), (.32, -.15, .98), (.14, -.13, 1.0), (.10, 0, 1.0), (.14, .13, 1.0), (.32, .15, .98), (.60, .20, .93)], 30), .010, "fabric", RED, 8)
    r.seat(-.26, 0, .545, 14, True)
    r.grasp("Bars", .13, 0, 1.0, .13, 0, .50, .09, -.02, .6)
    r.dog(.30, .0, .47)


def Schoen(r):
    """A giant sneaker with laces like ropes. It walks: stamp, stamp, stamp."""
    X, B, R0 = .75, -.75, .20
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-1.18, .10, .34, 1.02, 2.2, 3), (-1.10, .28, .26, 1.18, 2.4, 3.4), (-.90, .40, .24, 1.26, 2.6, 3.6), (-.60, .435, .24, 1.20, 2.6, 3.6), (-.25, .43, .24, 1.10, 2.5, 3.6), (.05, .43, .24, 1.03, 2.4, 3.6), (.40, .45, .24, .86, 2.3, 3.6), (.75, .47, .24, .70, 2.2, 3.4), (1.00, .42, .24, .62, 2.2, 3.2), (1.15, .28, .26, .54, 2.2, 3), (1.22, .10, .30, .44, 2, 2.4)]
    edge = carve(coat, trim, np.linspace(-1.18, 1.22, 66), T, -.98, -.02, .30, .52, inner="#ffd23f", n=48)
    # A padded collar, a tongue that sticks out.
    trim.pipe(edge + [0, 0, .008], .050, "fabric", "#ffffff", 14, loop=True)
    tong = cr([(.36, 0, .90), (.16, 0, 1.05), (.02, 0, 1.15), (-.045, 0, 1.235)], 18)
    G = [np.stack([np.full(24, 0) + c[0] + o[:, 1] * .8, o[:, 0], np.full(24, c[2]) + o[:, 1] * .5], 1) for c, k in zip(tong, np.linspace(0, 1, 18)) for o in [oval(.21 + .04 * math.sin(k * PI) - .05 * max(0, k - .85) * 6 * .5, .045, 3, 24)]]
    skin(trim, G, "fabric", "#ffffff")
    badge(trim, star(.062), (-.072, 0, 1.165), (-1, 0, -.55), .010, "gloss", SUN)
    badge(trim, star(.085), (.075, 0, 1.165), (.62, 0, .80), .010, "gloss", SUN)
    top = lambda x: lerp([x], T)[0]
    # The sole: thick, white, with a red line and bumps in front.
    a = np.linspace(0, 1, 60)
    def sole(k, z0, z1, mat, col, bev=.02):
        up = [(x, (top(x)[0] + .035) * k) for x in np.concatenate([np.linspace(-1.17, -.9, 8), np.linspace(-.8, .9, 16), np.linspace(.98, 1.21, 9)])]
        out = [(1.27, 0)] + [(x + (.03 if x > .9 else -.03 if x < -.9 else 0), y) for x, y in up[::-1]] + [(-1.24, 0)] + [(x + (.03 if x > .9 else -.03 if x < -.9 else 0), -y) for x, y in up]
        solid(trim, out, z0, z1, bev, mat, col, axis="z")
    sole(1.0, .13, .33, "gloss", "#ffffff", .035)
    sole(1.012, .215, .245, "gloss", RED, .006)
    sole(.97, .09, .135, "rubber", "#e8a53a", .01)
    for k in range(9):
        t = (k - 4) / 4 * 1.15
        dome(trim, (1.03 + .22 * math.cos(t) ** 1.0, .40 * math.sin(t), .37), (.03, .035, .035), "gloss", "#ffffff", seg=12, rows=8)
    # The toe cap.
    hull(trim, np.linspace(.86, 1.245, 16), [(x, w + .012, lo, hi + .012, p1, p2) for x, w, lo, hi, p1, p2 in [(v, *top(v)) for v in (.86, .95, 1.05, 1.13, 1.19, 1.215)]] + [(1.245, .02, .34, .40, 2, 2)], "gloss", "#ffffff", 40)
    # Laces: eyes on both sides, crossed ropes, and a bow.
    def on(x, t):
        w, lo, hi, p1, p2 = top(x)
        return np.array([x, w * math.copysign(abs(math.sin(t)) ** (2 / p1), t), (lo + hi) / 2 + (hi - lo) / 2 * abs(math.cos(t)) ** (2 / p1)])
    for s in (-1, 1):
        rowsS = np.array([[on(x, s * t) + [0, 0, .012] for t in (.36, .62)] for x in np.linspace(.06, .66, 14)])
        trim.sheet(rowsS, "gloss", "#ffffff", two=True)
    xs = np.linspace(.12, .60, 5)
    for k, x in enumerate(xs):
        for s in (-1, 1):
            c = on(x, s * .50)
            q = Part()
            q.lathe([(.018, 0), (.032, 0), (.032, .010), (.020, .014), (.018, .0)], "steel", CHROME, 18)
            trim.put(q, (c + [0, 0, .012],), R=aim((.3, s * .6, 1)))
        if k < 4:
            for s in (-1, 1):
                a0, b0 = on(x, s * .50), on(xs[k + 1], -s * .50)
                m = (a0 + b0) / 2
                m[2] = on(m[0], 0)[2] + .045 + (.012 if s > 0 else 0)
                trim.pipe(cr([a0 + [0, 0, .02], (a0 + m) / 2 + [0, 0, .030], m, (b0 + m) / 2 + [0, 0, .030], b0 + [0, 0, .02]], 13), .020, "fabric", SUN, 9)
    kn = np.array([.14, 0, 1.12])
    dome(trim, kn, (.045, .05, .04), "fabric", SUN, seg=14, rows=8)
    for s in (-1, 1):
        trim.pipe(cr([kn, kn + [.05, s * .14, .10], kn + [.12, s * .28, .04], kn + [.12, s * .24, -.05], kn + [.03, s * .06, -.01]], 24), .020, "fabric", SUN, 9)
        L = cr([kn, kn + [.10, s * .10, -.02], kn + [.22, s * .26, -.18], kn + [.26, s * .34, -.36]], 16)
        trim.pipe(L, .019, "fabric", SUN, 9)
        trim.cyl(L[-1], L[-1] + [.02, s * .02, -.09], .021, "gloss", RED, 10)
        # Three stripes on the side, and wings behind on the heel.
        for k in range(3):
            x0 = -.42 + .17 * k
            G = np.array([[(x + dx, s * (top(x + dx)[0] * (1 - .55 * max(0, (z - .75)) ** 1.6) + .006), z) for dx in (0, .085)] for x, z in zip(np.linspace(x0, x0 + .26, 9), np.linspace(.36, .86, 9))])
            trim.sheet(G, "gloss", "#ffffff", two=True)
        for k in range(4):
            limb(trim, [(-1.02, s * .34, .86 - .05 * k), (-1.20 - .03 * k, s * .50, .98 - .07 * k), (-1.42 + .05 * k, s * (.62 - .02 * k), 1.12 - .11 * k)], [.045, .055, .008], "gloss", "#ffffff", 12, 12, squash=.45)
        lamp(trim, (1.20, s * .20, .46), (1, s * .30, .05), .062, "#fff6d8", CHROME)
        glowdot(trim, (-1.215, s * .16, .50), (-1, 0, 0), .045, "#ff2a1c")
    trim.pipe(cr([(-1.13, 0, 1.12), (-1.30, 0, 1.30), (-1.18, 0, 1.42), (-1.06, 0, 1.30)], 16), .024, "fabric", RED, 8)
    # Inside: he sits in it as in a boat, with a wheel on the tongue.
    pad(trim, -.86, -.36, -.27, .27, .52, .70, .05, "fabric", "#ff8a1f")
    pad(trim, -.94, -.84, -.27, .27, .66, 1.16, .045, "fabric", "#ff8a1f", shape=lambda P: np.column_stack([P[:, 0] - .10 * (P[:, 2] - .66), P[:, 1], P[:, 2]]))
    trim.pipe([(-.04, 0, 1.06), (-.20, 0, 1.13)], .020, "steel", CHROME, 10)
    w = r.part("Stuur", at=(-.21, 0, 1.135), move="steer", axis=(-.85, 0, .53), amount=1.8)
    steering(w, .155, .014, RED, 3, SUN, .56, "gloss", (-.21, 0, 1.135))
    q = Part()
    tyre(q, R0, .16, .11, "slick", "#ffd23f")
    rim(q, .11, .12, "moon", RED, WHITE_)
    r.wheels(q, [(X, -.40, R0), (X, .40, R0), (B, -.36, R0), (B, .36, R0)], "Wiel")
    r.seat(-.60, 0, .70, 8, True)
    r.grasp("Wheel", -.21, 0, 1.135, .155, 58, .46, .10, -.16)
    r.guest(-1.02, 0, 1.24, 0, "Behind")
    r.dog(.78, 0, .72)


def Skippybal(r):
    """A bouncing ball with ears to hold and a face that enjoys it."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    R1, z0 = .50, .47
    n = 64
    a = np.arange(n) / n * 2 * PI
    rows = []
    for t in np.linspace(-PI / 2 + .01, PI / 2 - .01, 34):
        # Flat where it stands, a dent where he sits.
        z = z0 + R1 * math.sin(t) * (.94 if t < 0 else .97)
        q = R1 * math.cos(t)
        dent = .055 * max(0, math.sin(t)) ** 8
        rows.append(np.column_stack([q * np.cos(a), q * np.sin(a), z - dent * np.exp(-((q * np.cos(a) + .06) ** 2 + (q * np.sin(a)) ** 2) / .05)]))
    skin(coat, rows, caps=False)
    for k in range(3):
        t = -.55 - .25 * k
        rr = R1 * math.cos(t) + .004
        coat.pipe([(rr * math.cos(b), rr * math.sin(b), z0 + R1 * .94 * math.sin(t)) for b in a], .010, "gloss", WHITE, 6, loop=True)
    # Ears that are the handles, soft at the tips: they turn with the steering.
    p = r.part("Oren", at=(.24, 0, .92), move="steer", axis=(-.25, 0, .97), amount=.7, coat=True)
    for s in (-1, 1):
        limb(p, [(.24, s * .10, .84), (.27, s * .15, 1.00), (.285, s * .20, 1.13), (.27, s * .225, 1.22)], [.055, .036, .046, .022], "gloss", WHITE, 18, 18)
        q = r.part("OorIn", at=(.24, 0, .92), move="steer", axis=(-.25, 0, .97), amount=.7)
        for k in range(4):
            c = np.array([.268 + .004 * k, s * (.146 + .013 * k), .985 + .033 * k])
            q.pipe([c + [.040 * math.cos(b), .040 * math.sin(b), .010 * math.sin(b) * s] for b in np.linspace(0, 2 * PI, 17)[:-1]], .007, "gloss", "#ffffff", 6, loop=True)
    # The face, in front: two eyes, a wide laugh with a tongue, cheeks.
    def on(y, z, d=0.):
        u = (z - z0) / (R1 * (.94 if z < z0 else .97))
        q = math.sqrt(max(0, 1 - u * u)) * R1
        x = math.sqrt(max(0, q * q - y * y))
        P = np.array([x, y, z])
        N = P - [0, 0, z0]
        return P + N / np.linalg.norm(N) * d
    for s in (-1, 1):
        c = on(s * .150, .62)
        N = c - [0, 0, z0]
        R = aim_x(N)
        dome(trim, c, (.022, .072, .095), "gloss", "#ffffff", R=R, seg=26, rows=12)
        dome(trim, c + N * .030 + [0, -s * .010, -.008], (.018, .040, .058), "gloss", "#16181c", R=R, seg=20, rows=10)
        dome(trim, c + N * .064 + [0, -s * .020, .018], (.008, .014, .018), "gloss", "#ffffff", R=R, seg=12, rows=6)
        limb(trim, [on(s * .085, .735, .006), on(s * .150, .760, .010), on(s * .215, .728, .006)], [.008, .013, .006], "gloss", "#16181c", 8, 10)
        c = on(s * .285, .50)
        dome(trim, c, (.010, .055, .040), "gloss", "#ffb199", R=aim_x(c - [0, 0, z0]), seg=18, rows=8)
    M = []
    for u in np.linspace(-1, 1, 17):
        lo, hi = .455 + .10 * abs(u) ** 2 - .115 * (1 - u * u) ** .8, .455 + .10 * abs(u) ** 2
        M.append([on(u * .20, lo + (hi - lo) * v, .005) for v in np.linspace(0, 1, 6)])
    trim.sheet(np.array(M), "gloss", "#7a1420", two=True)
    To = []
    for u in np.linspace(-1, 1, 11):
        lo, hi = .350 + .020 * u * u, .350 + .055 * (1 - u * u) ** .6 + .020 * u * u
        To.append([on(u * .10, lo + (hi - lo) * v, .010) for v in np.linspace(0, 1, 5)])
    trim.sheet(np.array(To), "gloss", "#ff7f8f", two=True)
    trim.pipe([on(u * .20, .455 + .10 * abs(u) ** 2, .006) for u in np.linspace(-1, 1, 21)], .010, "gloss", "#16181c", 8)
    trim.pipe([on(u * .20, .455 + .10 * abs(u) ** 2 - .115 * (1 - u * u) ** .8, .006) for u in np.linspace(-1, 1, 21)], .008, "gloss", "#16181c", 8)
    # Stars all over the back, the valve underneath, two lamps as freckles in front, a red one behind.
    for t, b, k in ((.2, 2.2, .07), (-.1, 2.75, .055), (.35, 3.14, .08), (.1, 3.6, .06), (-.15, 4.1, .07), (.45, 2.6, .045), (.5, 3.7, .05), (-.35, 3.2, .06)):
        q = R1 * math.cos(t)
        c = np.array([q * math.cos(b), q * math.sin(b), z0 + R1 * (.94 if t < 0 else .97) * math.sin(t)])
        badge(trim, star(k), c, c - [0, 0, z0], .006, "gloss", SUN)
    for s in (-1, 1):
        c = on(s * .33, .64)
        lamp(trim, c, c - [0, 0, z0], .034, "#fff6d8", CHROME)
        c = on(s * .16, .60) * [-1, 1, 1]
        glowdot(trim, c, c - [0, 0, z0], .026, "#ff2a1c")
    r.wheels(Part(), [(.25, -.25, .30), (.25, .25, .30), (-.25, -.25, .30), (-.25, .25, .30)], "Geen")
    r.seat(-.06, 0, .905, -2, True)
    r.grasp("Bars", .283, 0, 1.10, .185, 0, .28, .22, .20, .8)
    r.guest(-.33, 0, .86, 4, "Behind")
    r.dog(-.05, .61, .0)                                # beside it, and it runs


def Monowiel(r):
    """One wheel, two metres high, and he sits inside it."""
    R0, z0 = .98, .98
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    # The wheel that rolls round everything.
    b = r.part("Band", at=(0, 0, z0), move="drive", axis=(0, 1, 0), amount=1 / R0)
    q = Part()
    o = Part()
    slim = .60                                   # narrow: from behind his shoulders stick out on both sides of it
    prof = [(.800, -.10), (.850, -.135), (.930, -.140), (.970, -.10), (.980, -.045), (.980, .045), (.970, .10), (.930, .140), (.850, .135), (.800, .10), (.800, -.10)]
    prof = [(a, b_ * slim) for a, b_ in prof]
    o.lathe(prof, "rubber", SOOT, 96, hard=50)
    for k in range(48):
        t = 2 * PI * k / 48
        for s in (-1, 1):
            q2 = Part()
            q2.box(-.030, .030, *sorted((s * .020 * slim, s * .120 * slim)), .970, .992, "rubber", "#24272b", .005)
            u = t + (.065 if s > 0 else 0)
            c, d = math.cos(u), math.sin(u)
            o.put(q2, ((0, 0, 0),), R=np.array([[-d, 0, c], [c, 0, d], [0, 1., 0]]))
    # A rim of glowing segments: at night it draws a circle.
    o.lathe([(a, b_ * slim) for a, b_ in ((.800, -.09), (.800, .09), (.770, .085), (.765, .06), (.765, -.06), (.770, -.085), (.800, -.09))], "steel", CHROME, 96, hard=40)
    for k in range(24):
        t = np.linspace(2 * PI * k / 24 + .03, 2 * PI * (k + 1) / 24 - .03, 5)
        for s in (-1, 1):
            G = np.array([[(rr * math.cos(u), rr * math.sin(u), s * .1385 * slim) for rr in (.862, .905)] for u in t])
            o.sheet(G, "glow", ("#5fe3ff", "#ffffff", "#ff5fd0")[k % 3], two=True)
    q.put(o, ((0, 0, 0),), R=AX)
    b.put(q, ((0, 0, z0),))
    # The inner ring on three rollers, which stays upright.
    ring_ = lambda rr, y: [(rr * math.cos(t), y, z0 + rr * math.sin(t)) for t in np.linspace(0, 2 * PI, 73)[:-1]]
    for s in (-1, 1):
        coat.pipe(ring_(.715, s * .085), .020, "gloss", WHITE, 12, loop=True)
    for k in range(3):
        t = PI / 2 + 2 * PI * k / 3 + (.0 if k else .0)
        c = np.array([.735 * math.cos(t), 0, z0 + .735 * math.sin(t)])
        trim.cyl(c - [0, .075, 0], c + [0, .075, 0], .034, "rubber", INK, 20)
        trim.cyl(c - [0, .10, 0], c + [0, .10, 0], .014, "steel", CHROME, 12)
    for k in range(12):
        t = 2 * PI * k / 12 + .2
        c = np.array([.715 * math.cos(t), 0, z0 + .715 * math.sin(t)])
        trim.cyl(c - [0, .085, 0], c + [0, .085, 0], .010, "steel", CHROME, 8)
    # Bodywork inside: a tail behind him, a nose with a lamp before him, the motor under him.
    hull(coat, np.linspace(-.66, -.12, 20), [(-.66, .02, 1.02, 1.10, 2, 2), (-.62, .10, .82, 1.16, 2.4, 2.4), (-.48, .16, .66, 1.02, 2.8, 2.8), (-.30, .16, .58, .82, 3, 3), (-.12, .12, .58, .74, 3, 3)], n=32)
    hull(coat, np.linspace(.18, .66, 18), [(.18, .08, .62, .78, 2.6, 2.6), (.32, .125, .62, 1.02, 2.8, 2.8), (.48, .12, .70, 1.14, 2.6, 2.8), (.60, .09, .84, 1.12, 2.3, 2.4), (.66, .02, .94, 1.02, 2, 2)], n=30)
    pad(trim, -.42, .10, -.135, .135, .735, .82, .035, "fabric", "#8a4a26")
    pad(trim, -.54, -.44, -.135, .135, .84, 1.14, .035, "fabric", "#8a4a26", shape=lambda P: np.column_stack([P[:, 0] - .20 * (P[:, 2] - .84), P[:, 1], P[:, 2]]))
    solid(trim, [(-.24, .30), (-.28, .44), (-.20, .56), (.20, .56), (.28, .44), (.24, .30)], -.105, .105, .03, "steel", SILVER)
    fins(trim, (.02, 0, .50), (.55, 0, .35), .075, .20)
    for s in (-1, 1):
        q = Part()
        q.lathe([(.085, 0), (.090, .012), (.078, .026), (.002, .030)], "steel", CHROME, 28)
        trim.put(q, ((-.08, s * .104, .43),), R=AX * np.array([[1, 1, 1], [s, s, s], [1, 1, 1]]))
        limb(trim, [(.16, s * .10, .50), (.10, s * .165, .34), (-.10, s * .185, .30), (-.36, s * .19, .40)], [.022, .024, .026, .036], "steel", CHROME, 14, 18)
        limb(trim, [(-.355, s * .19, .398), (-.375, s * .19, .408)], [.028, .026], "rubber", INK, 12)
        # Foot rests out to both sides, with little wheels for when it stands still.
        trim.pipe([(.24, s * .08, .42), (.26, s * .28, .40)], .013, "steel", CHROME, 8)
        trim.cyl((.255, s * .19, .405), (.262, s * .30, .40), .019, "rubber", INK, 12)
        trim.pipe(cr([(-.10, s * .10, .36), (-.12, s * .28, .20), (-.12, s * .33, .10)], 10), .012, "steel", CHROME, 8)
        q = Part()
        q.lathe([(.004, -.016), (.050, -.016), (.060, -.008), (.060, .008), (.050, .016), (.004, .016)], "rubber", INK, 24)
        trim.put(q, ((-.12, s * .345, .062),), R=AX)
        glowdot(trim, (-.645, s * .055, 1.06), (-1, 0, .1), .024, "#ff2a1c")
        glowdot(trim, (.60, s * .085, .90), (1, s * .5, 0), .020, "#ff9a1c")
    lamp(trim, (.625, 0, 1.03), (1, 0, 0), .070, "#fff6d8", CHROME)
    gauge(trim, (.345, 0, 1.10), (-.75, 0, .66), .042, .4)
    p = r.part("Stang", at=(.36, 0, 1.02), move="steer", axis=(-.42, 0, .907), amount=.8)
    p.cyl((.38, 0, .98), (.33, 0, 1.13), .016, "steel", CHROME, 12)
    bars(p, .325, 1.14, .25, .035, .125, .012, CHROME, "#8a4a26", .10)
    r.wheels(Part(), [(.40, -.21, .98), (.40, .21, .98), (-.40, -.21, .98), (-.40, .21, .98)], "Geen")
    r.seat(-.20, 0, .82, 4, True)
    r.grasp("Bars", .215, 0, 1.175, .225, 25, .45, .22, -.40, .8)
    r.dog(-.95, 0, 0)


ALL = [("Roadtrain", 0x1746a2), ("Mijntruck", 0xf5b800), ("Maaidorser", 0x2f9e3a), ("Popcornwagen", 0xe53935), ("Hotdogwagen", 0xe8a552), ("Bank", 0x2a9d8f), ("Winkelwagen", 0xe63946), ("Schoen", 0x1e88e5), ("Skippybal", 0xff6d1f), ("Monowiel", 0x00b4d8)]
