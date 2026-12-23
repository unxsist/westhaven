"""Three rides that are better with two: a motorbike with a side car, an old fire engine with a place at the hose, and a long bus that is an accordion."""
from basis import *
from een import fork
from twee import saddle

BRASS = "#e0a93a"


class Loose:
    """Catches what a helper would have hung on a ride, so that it can be put somewhere else."""
    def __init__(s):
        s.p = Part()

    def part(s, *a, **k):
        return s.p


def sliced(M, f):
    """The same surface, with edges along f(V) = 0."""
    a, b = cut(*M, f(np.asarray(M[0], float)))
    if not len(a[0]) or not len(b[0]):
        return a if len(a[0]) else b
    return np.concatenate([a[0], b[0]]), np.concatenate([a[1], b[1] + len(a[0])]), np.concatenate([a[2], b[2]])


def bite(p, f, planes=(), boxes=()):
    """Takes away everything of a part where f(V) < 0, with a clean edge. planes: fields to cut along first, so that a large flat triangle can follow a curve.
    boxes: (low, high) corners; what lies outside all of them stays exactly as it is."""
    for mat in list(p.mats):
        new = []
        for V, T, N, U, C in p.mats[mat]:
            V, T, N = np.asarray(V, float), np.asarray(T), np.asarray(N, float)
            C2 = None if C is None else np.asarray(C)
            groups = [(slice(None), C)]
            if C2 is not None and C2.ndim == 2 and len(C2) == len(T):
                u, w = np.unique(np.round(C2, 5), axis=0, return_inverse=True)
                groups = [(np.flatnonzero(w.ravel() == k), u[k]) for k in range(len(u))]
            for sel, c in groups:
                M = (V, T[sel], N[sel])
                if boxes:
                    lo, hi = V[M[1]].min(1), V[M[1]].max(1)
                    near = np.any([(lo < np.array(b)).all(1) & (hi > np.array(a)).all(1) for a, b in boxes], 0)
                    if not near.all():
                        new.append((V, M[1][~near], M[2][~near], None, c))
                        M = (V, M[1][near], M[2][near])
                    if not near.any():
                        continue
                if not (f(V[M[1]].reshape(-1, 3)) < .30).any():
                    q = V[M[1]].reshape(-1, 3)
                    new.append((q, np.arange(len(q)).reshape(-1, 3), M[2], None, c))
                    continue
                for g in planes:
                    M = sliced(M, g)
                on, _ = cut(*M, f(M[0]))
                if len(on[0]):
                    new.append((*on, None, c))
        p.mats[mat] = []
        for V, T, N, U, C in new:
            p.add(mat, V, T, N, None, C)


def wheel_arches(parts, places, R, y0, half, lip="#23262b", deep=.42, trim=None):
    """Round holes for the wheels in the sides of a bus, with a dark tunnel behind and a rubber lip. places: (x, z). half(z): how wide the body is."""
    def f(V):
        d = np.min([np.hypot(V[:, 0] - x, V[:, 2] - z) for x, z in places], 0) - R
        return np.where(np.abs(V[:, 1]) > y0, d, 9.)
    planes = []
    for x, z in places:
        planes += [lambda V, c=x + R * 1.08 * math.cos(t): V[:, 0] - c for t in np.linspace(0, PI, 15)]
    z = places[0][1]
    planes += [lambda V, c=z + R * 1.08 * math.sin(t): V[:, 2] - c for t in np.linspace(0, PI / 2, 8)[1:]]
    for p in parts:
        bite(p, f, planes, [((x - R * 1.1, a, -1.), (x + R * 1.1, b, z + R * 1.1)) for x, z in places for a, b in ((y0, 9.), (-9., -y0))])
    for x, z in places:
        for s in (-1, 1):
            t = np.linspace(-.24, PI + .24, 25)
            edge = np.array([(x + R * math.cos(a), s * (half(z + R * math.sin(a)) + .004), z + R * math.sin(a)) for a in t])
            G = np.stack([edge, edge * [1, 0, 1] + [0, s * (edge[0][1] * s - deep), 0]])
            trim.sheet(G, "rubber", "#1a1c1f", two=True)
            trim.sheet(np.stack([G[1], np.tile([x, G[1][0][1], z], (len(t), 1))]), "rubber", "#141618", two=True)
            trim.pipe(edge, .022, "rubber", lip, 8)


# ------------------------------------------------------------------ the motorbike with the side car
def Zijspan(r):
    """A tourer of long ago, and beside it a little silver boat on one wheel: with a hole for a friend, and one for the dog."""
    F, B, R0, BY, SY, WX, WY = .76, -.76, .34, -.46, .35, -.25, .76
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    q, t = Part(), Part()                                                # the bike round y = 0
    # Tank like a drop, with a cream panel and a brass star.
    tank = [(-.18, .030, .800, .840, 2.2, 2.2), (-.10, .085, .755, .880, 2.3, 2.6), (.06, .132, .710, .930, 2.4, 3.0), (.22, .152, .700, .960, 2.4, 3.2), (.36, .130, .730, .960, 2.3, 3.0), (.45, .070, .790, .925, 2.2, 2.4), (.485, .015, .845, .875, 2, 2)]
    xs = np.linspace(-.18, .485, 34)
    rows = []
    for x, (w, lo, hi, a, b) in zip(xs, lerp(xs, tank)):
        o = oval(w, (hi - lo) / 2, a, 44, b)
        rows.append(np.stack([np.full(44, x), o[:, 0], o[:, 1] + (hi + lo) / 2], 1))
    def panel(p):
        return 1. - ((p[0] - .16) / .235) ** 2 - ((p[2] - .845) / .070) ** 2 if abs(p[1]) > .05 else -1.
    split(q, t, rows, panel, col=CREAM)
    for s in (-1, 1):
        L = []
        for a in np.linspace(0, 2 * PI, 41)[:-1]:
            x, z = .16 + .235 * math.cos(a), .845 + .070 * math.sin(a)
            w, lo, hi, p1, p2 = lerp([x], tank)[0]
            u = (z - (hi + lo) / 2) / ((hi - lo) / 2)
            pw = p1 if u > 0 else p2
            L.append((x, s * (w * max(0., 1 - abs(u) ** pw) ** (1 / pw) + .002), z))
        t.pipe(L, .0045, "steel", BRASS, 6, loop=True)
        badge(t, star(.040), (.17, s * .1490, .850), (0, s, .06), .005, "gloss", RED)
        # Rubber where his knees are.
        dome(t, (-.075, s * .098, .815), (.060, .014, .045), "rubber", INK, seg=18, rows=8)
    t.lathe([(.040, 0), (.043, .008), (.034, .016), (.012, .020), (.002, .030)], "steel", CHROME, 24, at=(.20, 0, .957))
    # Saddle on springs, and a rack with a picnic basket and a rolled blanket.
    saddle(t, -.29, .800, .145, .31, "#8a4a26", True)
    mudguard(q, (B, 0, R0), .410, .185, -4, 176, "gloss", WHITE, .008, 30, .55)
    t.pipe([(B + .414 * math.cos(a), 0, R0 + .414 * math.sin(a)) for a in np.linspace(.1, 2.9, 26)], .008, "steel", CHROME, 8)
    for s in (-1, 1):
        t.pipe(cr([(-.52, s * .10, .795), (-.86, s * .11, .805), (-1.08, s * .10, .800)], 12), .010, "steel", CHROME, 8)
        t.pipe([(B, s * .115, R0), (-.80, s * .11, .800)], .009, "steel", CHROME, 8)
        t.pipe([(B, s * .115, R0), (-1.06, s * .10, .800)], .009, "steel", CHROME, 8)
    for x in np.linspace(-.56, -1.06, 5):
        t.pipe([(x, -.105, .806), (x, .105, .806)], .008, "steel", CHROME, 8)
    wicker = [(.115, 0), (.135, .02)]
    for k in range(5):
        wicker += [(.142, .030 + .030 * k), (.134, .045 + .030 * k)]
    basket = Part()
    rows = [oval(.165 * w, .125 * w, 5, 40) for _, w in [(0, .90), (.02, .97)]]
    lv = [(0., .90), (.012, .96)] + [(.03 + .026 * k + d, 1.0 if d == 0 else .965) for k in range(6) for d in (0., .013)] + [(.19, 1.0)]
    skin(basket, [np.column_stack([oval(.165 * w, .125 * w, 5, 40), np.full(40, z)]) for z, w in lv], "wood", "#c98f4e", True, hard=30)
    skin(basket, [np.column_stack([oval(.172 * w, .132 * w, 5, 40), np.full(40, z)]) for z, w in ((.188, 1.), (.215, 1.), (.232, .93), (.238, .6))], "wood", "#b87a3c", True, hard=30)
    for s in (-1, 1):
        basket.pipe([(s * .07, .137, .11), (s * .07, .139, .225), (s * .07, .08, .243), (s * .07, -.139, .225), (s * .07, -.137, .11)], .009, "fabric", "#7a4a2a", 6)
    basket.pipe(cr([(-.05, 0, .240), (-.03, 0, .275), (.03, 0, .275), (.05, 0, .240)], 9), .010, "fabric", "#7a4a2a", 8)
    G = np.array([[(-.172 + .10 * u, y, .216 + .020 * math.sin(u * PI) - .10 * max(0, .25 - u)) for y in np.linspace(-.10, .10, 7)] for u in np.linspace(0, 1, 7)])
    basket.sheet(G, "fabric", np.array([[rgb(RED if (i + j) % 2 else WHITE_) for j in range(6)] for i in range(6)]), two=True)
    t.put(basket, ((-.90, 0, .815),))
    q2 = Part()
    q2.cyl((0, -.155, 0), (0, .155, 0), .062, "fabric", "#2f7fd6", 22)
    for y in (-.09, .09):
        q2.cyl((0, y - .012, 0), (0, y + .012, 0), .066, "fabric", "#7a4a2a", 22)
    for y in (-.156, .156):
        q2.pipe([(.05 * (1 - k / 40) * math.cos(k * .5), y, .05 * (1 - k / 40) * math.sin(k * .5)) for k in range(38)], .0035, "fabric", "#8fc3f0", 5)
    t.put(q2, ((-.645, 0, .872),))
    # Frame.
    blk = dict(mat="gloss", col=SOOT, seg=12)
    t.pipe(cr([(.49, 0, .90), (.30, 0, .74), (.02, 0, .70), (-.26, 0, .66), (-.40, 0, .56)], 20), .021, **blk)
    for s in (-1, 1):
        t.pipe(cr([(.47, s * .025, .82), (.40, s * .09, .50), (.32, s * .12, .235), (.10, s * .125, .195), (-.24, s * .125, .20), (-.50, s * .115, .27), (B, s * .110, R0)], 30), .017, **blk)
        t.pipe(cr([(-.24, s * .06, .67), (-.50, s * .10, .56), (B + .03, s * .110, .43)], 12), .015, **blk)
        # Rear springs standing up.
        coil(t, (B, s * .118, R0 + .035), (B, s * .118, R0 + .20), .026, .006, 6, "steel", CHROME)
        t.cyl((B, s * .118, R0 - .05), (B, s * .118, R0 + .215), .012, "steel", CHROME, 12)
        t.cyl((B, s * .10, R0), (B, s * .150, R0), .022, "steel", CHROME, 14)
        # Boards for his feet.
        solid(t, [(-.06, .255), (-.06, .275), (.20, .275), (.25, .300), (.26, .288), (.21, .255)], *sorted((s * .14, s * .285)), .007, "rubber", INK)
        for k in range(5):
            t.box(-.045 + .045 * k, -.025 + .045 * k, *sorted((s * .150, s * .275)), .275, .280, "steel", CHROME, .001)
    # A boxer: one cylinder looking to each side.
    solid(t, [(.27, .27), (.29, .36), (.25, .47), (.10, .53), (-.16, .52), (-.26, .43), (-.24, .28), (-.10, .23), (.20, .23)], -.110, .110, .030, "steel", "#9aa1a8")
    lathe_c = [(.105, 0), (.110, .012), (.095, .030), (.050, .038), (.002, .040)]
    c2 = Part()
    c2.lathe(lathe_c, "steel", CHROME, 32)
    c2.lathe([(.035, .038), (.030, .044), (.002, .045)], "gloss", RED, 20)
    t.put(c2, ((.20, 0, .375),), R=FW)
    for s in (-1, 1):
        fins(t, (.10, s * .100, .390), (0, s, .04), .083, .135, 8)
        dome(t, (.10, s * .262, .396), (.075, .036, .058), "steel", CHROME, seg=24, rows=12, power=2.6)
        t.cyl((.10, s * .28, .396), (.10, s * .302, .397), .012, "gloss", BRASS, 12)
        limb(t, [(.13, s * .20, .33), (.17, s * .20, .245), (.10, s * .185, .175), (-.15, s * .175, .165)], [.021] * 4, "steel", CHROME, 14, 22)
        limb(t, [(-.10, s * .175, .165), (-.22, s * .177, .172), (-.95, s * .185, .235), (-1.05, s * .185, .245)], [.022, .044, .050, .040], "steel", CHROME, 22, 16)
        # A fish tail.
        skin(t, [np.column_stack([np.full(20, -1.04 - .16 * u), s * .185 + oval(.040 - .022 * u, .040 + .045 * u, 2 + u, 20)[:, 0], .245 + .012 * u + oval(.040 - .022 * u, .040 + .045 * u, 2 + u, 20)[:, 1]]) for u in np.linspace(0, 1, 6)], "steel", CHROME, False, two=True)
    solid(t, [(.02, .53), (.02, .64), (-.13, .64), (-.15, .53)], -.055, .055, .02, "steel", STEEL)
    limb(t, [(-.13, 0, .59), (-.20, 0, .595)], [.030, .042], "steel", CHROME, 20)
    # Behind: lamp and plate.
    lamp_z = R0 + .36
    limb(t, [(-1.09, 0, lamp_z), (-1.15, 0, lamp_z + .01)], [.020, .042], "steel", CHROME, 20)
    glowdot(t, (-1.150, 0, lamp_z + .01), (-1, 0, 0), .038, "#ff2a1c")
    solid(t, [(-.085, .52), (-.085, .63), (.085, .63), (.085, .52)], -1.176, -1.166, .004, "gloss", "#f5c518", axis="x")
    write_on(t, "OPA 1", (-1.177, 0, .548), (0, 1, 0), (0, 0, 1), .060, .003, "gloss", INK)
    # What steers.
    H = (.500, .950)
    L = Loose()
    p = fork(L, "", H, (F, R0), .092, .125, .024, CHROME, "#23262b")
    bars(p, .452, 1.035, .345, .055, .250, .0135, CHROME, "#5b3a1f", .125)
    for s in (-1, 1):
        p.cyl((.468, s * .045, .97), (.455, s * .045, 1.04), .013, "steel", CHROME, 12)
        mirror(p, (.38, s * .25, 1.085), (.40, s * .345, 1.215), .055, .055, CHROME)
        p.pipe([(F, s * .110, R0 + .02), (F + .02, s * .092, R0 + .405)], .008, "steel", CHROME, 8)
    lamp(p, (.665, 0, .915), (1, 0, -.05), .115, "#fff6d8", CHROME, shell="#23262b")
    gauge(p, (.595, 0, 1.020), (-.62, 0, .78), .048, -.4)
    # A brass horn with a rubber ball on the bars.
    limb(p, [(.40, -.20, 1.085), (.48, -.205, 1.10), (.57, -.21, 1.10), (.60, -.21, 1.10)], [.010, .014, .034, .052], "steel", BRASS, 22, 14)
    dome(p, (.365, -.198, 1.082), (.045, .030, .030), "rubber", INK, seg=18, rows=10)
    ax = (-math.sin(.392), 0, math.cos(.392))
    st = r.part("Vork", at=(H[0], BY, H[1]), move="steer", axis=ax, amount=1.)
    st.put(p, ((0, BY, 0),))
    g = Part()
    mudguard(g, (F, 0, R0), .400, .170, -22, 168, "gloss", WHITE, .008, 30, .55)
    r.part("Spat", at=(H[0], BY, H[1]), coat=True, move="steer", axis=ax, amount=1.).put(g, ((0, BY, 0),))
    st.pipe([(F + .404 * math.cos(a), BY, R0 + .404 * math.sin(a)) for a in np.linspace(-.35, 2.9, 28)], .008, "steel", CHROME, 8)
    coat.put(q, ((0, BY, 0),))
    trim.put(t, ((0, BY, 0),))

    # The boat: a drop on its side, open for two.
    T = [(-1.13, .012, .560, .600, 2, 2), (-1.05, .085, .490, .690, 2.1, 2.1), (-.86, .175, .400, .795, 2.3, 2.3), (-.55, .245, .335, .850, 2.5, 2.5), (-.10, .275, .305, .845, 2.6, 2.7), (.35, .262, .310, .805, 2.5, 2.7), (.72, .208, .350, .725, 2.3, 2.5), (.98, .120, .430, .630, 2.1, 2.2), (1.10, .012, .515, .550, 2, 2)]
    b1, b2 = Part(), Part()
    edge = carve(b1, b2, np.linspace(-1.13, 1.10, 70), T, -.72, -.02, .205, .37, inner="#8a4a26", n=48, lift=lambda x: (SY, 0))
    # The hole of the dog, in the nose.
    DX, DL, DW = .40, .205, .150
    def top(x, y):
        w, lo, hi, a, b = lerp([x], T)[0]
        return (hi + lo) / 2 + (hi - lo) / 2 * max(0., 1 - abs((y - SY) / w) ** a) ** (1 / a)
    f = lambda V: np.where(V[:, 2] > .60, np.hypot((V[:, 0] - DX) / DL, (V[:, 1] - SY) / DW) - 1., 9.) * .15
    bite(b1, f, [lambda V, c=c: V[:, 0] - c for c in DX + DL * 1.02 * np.cos(np.linspace(0, PI, 14))] + [lambda V, c=c: V[:, 1] - c for c in SY + DW * 1.02 * np.cos(np.linspace(0, PI, 11))])
    ring = np.array([(DX + DL * math.cos(a), SY + DW * math.sin(a)) for a in np.linspace(0, 2 * PI, 45)[:-1]])
    rim_ = np.array([(x, y, top(x, y)) for x, y in ring])
    low = np.array([(DX + (x - DX) * .92, SY + (y - SY) * .92, .42) for x, y in ring])
    b2.sheet(np.stack([rim_, low]), "fabric", "#8a4a26", closed_v=True, two=True)
    b2.sheet(np.stack([low, np.tile([DX, SY, .42], (len(ring), 1))]), "fabric", RED, closed_v=True, two=True)
    trim.pipe(rim_ + [0, 0, .004], .017, "fabric", "#6b3820", 10, loop=True)
    coat.merge(b1)
    trim.merge(b2)
    trim.pipe(edge, .021, "fabric", "#6b3820", 10, loop=True)
    # Cream flash with a brass line from nose to tail, on both sides.
    for s in (-1, 1):
        def side(x, z):
            w, lo, hi, a, b = lerp([x], T)[0]
            u = (z - (hi + lo) / 2) / ((hi - lo) / 2)
            pw = a if u > 0 else b
            return SY + s * (w * max(0., 1 - abs(u) ** pw) ** (1 / pw))
        XS = np.linspace(-1.02, 1.03, 48)
        mid = lambda x: .560 + .035 * math.sin((x + 1.1) * 1.4)
        hgt = lambda x: .055 * math.sin(PI * (x + 1.06) / 2.13) ** .6
        G = np.array([[(x, side(x, mid(x) + hgt(x) * v) + s * .003, mid(x) + hgt(x) * v) for v in np.linspace(-1, 1, 5)] for x in XS])
        trim.sheet(G, "gloss", CREAM, two=True)
        for e in (0, 4):
            trim.pipe(G[:, e], .0055, "steel", BRASS, 6)
    number(trim, "7", (.33, SY + .2645, .560), (0, 1, 0), .15, RED, WHITE_)
    # A little screen for each.
    glass = r.part("Ruit", clear=True)
    for x, w, h, back in ((.035, .185, .200, .10), (DX + DL + .015, .115, .105, .05)):
        G = np.array([[(x + back - .10 * abs(u) ** 2.2 - back * v, SY + u * w * (1 - .10 * v), top(x + back - .10 * abs(u) ** 2.2, SY + u * w) - .004 + h * v * (1 - .22 * abs(u) ** 3)) for u in np.linspace(-1, 1, 13)] for v in np.linspace(0, 1, 6)])
        glass.sheet(G, "glass", "#9fc4d6", two=True)
        trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[::-1, -1]]), .0075, "steel", CHROME, 8)
        trim.pipe(G[0], .0075, "steel", CHROME, 8)
    # Seat inside, buttoned.
    pad(trim, -.60, -.22, SY - .18, SY + .18, .455, .530, .035, "fabric", "#a85a30")
    solid(trim, [(-.60, .50), (-.71, .84), (-.63, .87), (-.51, .53)], SY - .18, SY + .18, .035, "fabric", "#a85a30")
    for y in (-.10, 0, .10):
        for k in (.3, .65):
            trim.ball((-.51 - .115 * k, SY + y, .53 + .34 * k + .003), .009, "steel", BRASS, 8, 6)
    # Nose lamp, front bumper of pipe, tail with the spare wheel, a flag on a stick.
    lamp(trim, (1.075, SY, .575), (1, 0, 0), .062, "#fff6d8", CHROME, shell=CHROME)
    trim.pipe(cr([(.70, SY - .20, .30), (1.02, SY - .17, .33), (1.17, SY, .36), (1.02, SY + .17, .33), (.70, SY + .20, .30)], 26), .014, "steel", CHROME, 10)
    wheel_ = Part()
    tyre(wheel_, R0, .115, .235, "road", wall=CREAM)
    rim(wheel_, .235, .095, "wire", CREAM, CHROME)
    sp = Part()
    tyre(sp, .270, .105, .180, "road", wall=CREAM)
    rim(sp, .180, .085, "moon", CREAM, CREAM)
    a = math.radians(52)
    trim.put(sp, ((-.965, SY, .800),), R=np.array([[math.cos(a), -math.sin(a), 0], [0, 0, 1.], [math.sin(a), math.cos(a), 0]]) if False else np.array([[math.sin(a), -math.cos(a), 0], [0, 0, 1.], [math.cos(a), math.sin(a), 0]]))
    n_ = np.array([-math.cos(a), 0, math.sin(a)])
    trim.pipe([(-.965, SY - .275, .80) + n_ * .055, (-.965, SY + .275, .80) + n_ * .055], .010, "fabric", "#6b3820", 6)
    for s in (-1, 1):
        glowdot(trim, (-1.065, SY + s * .075, .555), (-1, s * .25, 0), .024, "#ff2a1c")
    trim.pipe([(-.74, SY - .235, .72), (-.79, SY - .240, 1.60)], .006, "steel", CHROME, 8)
    trim.ball((-.791, SY - .240, 1.612), .016, "gloss", BRASS, 12, 8)
    flag(trim, (-.790, SY - .240, 1.595), .34, .20, (RED, WHITE_, "#2f7fd6"))
    # Tubes that hold it to the bike; the wheel with its guard.
    for x, z0, z1 in ((.44, .52, .36), (.30, .25, .30), (-.34, .24, .30), (-.42, .60, .52)):
        trim.pipe([(x, BY + .05, z0), (x - .02, SY - .10, z1)], .017, "gloss", SOOT, 12)
        trim.ball((x, BY + .09, z0), .028, "steel", CHROME, 14, 8)
    trim.pipe(cr([(.80, SY - .10, .335), (.30, SY - .13, .285), (-.40, SY - .13, .285), (-.85, SY - .08, .36)], 20), .017, "gloss", SOOT, 12)
    trim.pipe(cr([(.80, SY + .10, .335), (.30, SY + .16, .285), (-.40, SY + .16, .285), (-.85, SY + .08, .36)], 20), .017, "gloss", SOOT, 12)
    trim.cyl((WX, SY, .30), (WX, WY + .075, R0), .018, "steel", CHROME, 14)
    mudguard(coat, (WX, WY, R0), .400, .185, 2, 178, "gloss", WHITE, .008, 30, .55)
    trim.pipe([(WX + .404 * math.cos(b), WY, R0 + .404 * math.sin(b)) for b in np.linspace(.06, 3.08, 28)], .008, "steel", CHROME, 8)
    for x in (-.14, .14):
        trim.pipe([(WX, WY - .098, R0), (WX + x, WY - .092, R0 + .36)], .008, "steel", CHROME, 8)
    trim.cyl((WX, WY - .11, R0 + .375), (WX, SY + .20, .62), .012, "steel", CHROME, 10)
    lamp(trim, (WX + .30, WY, .665), (1, 0, 0), .042, "#ffd98a", CHROME, shell=CHROME)
    r.wheels(wheel_, [(F, BY, R0), None, (B, BY, R0), (WX, WY, R0)], "Wiel")
    r.seat(-.30, BY, .830, 3, True)
    r.grasp("Bars", .225, BY, 1.090, .305, 18, .08, .20, .275, .9)
    r.guest(-.42, SY, .535, 14)
    r.dog(DX - .02, SY, .43, 0, "Seat")


# ------------------------------------------------------------------ the old fire engine
def helmet(p, at, s=1., yaw=0.):
    """A brass helmet with a comb."""
    q = Part()
    q.lathe([(.165, -.012), (.170, -.004), (.125, .012), (.118, .045), (.100, .092), (.060, .128), (.002, .142)], "steel", BRASS, 32)
    solid(q, [(-.115, .06), (-.085, .150), (0, .185), (.080, .150), (.105, .07), (.070, .115), (0, .140), (-.075, .115)], -.010, .010, .004, "steel", "#f2c14e")
    badge(q, star(.036), (.112, 0, .062), (1, 0, .35), .005, "gloss", RED)
    c, s_ = math.cos(yaw), math.sin(yaw)
    p.put(q, (at,), R=np.array([[c, -s_, 0], [s_, c, 0], [0, 0, 1.]]), scale=s)


def Spuitwagen(r):
    """A fire engine as his great-great-grandfather knew it: open, red and full of brass, with a place at the hose behind."""
    F, B, R0, Y, DECK = 1.80, -1.80, .46, .81, 1.12
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    BLK, OAK = "#1f2226", "#b9803f"
    # Two long beams, axles, springs of flat steel.
    for s in (-1, 1):
        solid(trim, [(-3.02, .56), (-3.02, .68), (2.72, .68), (2.86, .62), (2.86, .54), (2.70, .54)], *sorted((s * .36, s * .44)), .012, "gloss", BLK)
        for x in (F, B):
            for k in range(4):
                h = .56 - .125 * k
                P = [(x + u, .60 - .10 * (1 - (u / .56) ** 2) - .016 * k) for u in np.linspace(-h, h, 13)]
                solid(trim, P + [(a, b - .013) for a, b in P[::-1]], *sorted((s * .47, s * .55)), .002, "steel", STEEL)
            solid(trim, [(x - .05, .43), (x - .05, .515), (x + .05, .515), (x + .05, .43)], *sorted((s * .455, s * .565)), .008, "steel", SILVER)
    for x in (F, B):
        trim.cyl((x, -Y, R0), (x, Y, R0), .042, "gloss", BLK, 18)
    dome(trim, (B, 0, R0), (.17, .15, .17), "gloss", BLK)
    trim.pipe([(B, 0, R0), (.6, 0, .62)], .035, "steel", STEEL, 14)
    # The nose: brass radiator, long bonnet with slits, a strap over it.
    hull(coat, np.linspace(1.03, 2.56, 14), [(1.03, .400, .70, 1.440, 3.2, 6), (1.8, .365, .70, 1.415, 3.2, 6), (2.56, .330, .70, 1.385, 3.2, 6)], n=48)
    def face(k):
        o = oval(.355 * k, .375 * k, 3.4, 48, 7)
        return o + [0, 1.055]
    skin(trim, [np.column_stack([np.full(48, x), face(k)]) for x, k in ((2.545, .98), (2.56, 1.02), (2.70, 1.02), (2.725, .985), (2.725, .86), (2.700, .84))], "steel", BRASS, False, hard=40)
    trim.put(Part().prism(face(.85) - [0, 1.055], 0, .004, "rubber", "#2a2320"), ((2.698, 0, 1.055),), R=np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]]))
    for k in range(13):
        y = -.276 + .046 * k
        hh = .375 * .85 * max(0., 1 - abs(y / .300) ** 3.4) ** (1 / 3.4)
        trim.cyl((2.704, y, 1.055 - .375 * .83 * max(0., 1 - abs(y / .300) ** 7) ** (1 / 7)), (2.704, y, 1.055 + hh), .0055, "steel", BRASS, 6)
    for k in range(9):
        z = .78 + .066 * k
        w = .300 * max(0., 1 - abs((z - 1.055) / .32) ** 3.4) ** (1 / 3.4)
        trim.cyl((2.702, -w, z), (2.702, w, z), .0035, "steel", "#b98a2e", 6)
    trim.lathe([(.048, 0), (.050, .012), (.040, .022), (.030, .050), (.002, .055)], "steel", BRASS, 24, at=(2.635, 0, 1.432))
    helmet(trim, (2.635, 0, 1.495), .52)
    badge(trim, star(.075), (2.728, 0, 1.345), (1, 0, 0), .008, "gloss", RED)
    for s in (-1, 1):
        for k in range(12):
            x = 1.30 + .085 * k
            w = .400 - .046 * (x - 1.03)
            solid(trim, [(-.016, .92), (-.016, 1.20), (.016, 1.20), (.016, .92)], *sorted((s * (w - .010), s * (w + .008))), .006, "gloss", BLK, shape=lambda P, x=x: P + [x, 0, 0])
        trim.pipe([(1.05, s * .402, 1.24), (2.54, s * .335, 1.215)], .008, "steel", BRASS, 8)
        # A handle on the bonnet and gold lines round the slits.
        trim.pipe(cr([(1.75, s * .372, 1.265), (1.76, s * .405, 1.275), (1.95, s * .398, 1.275), (1.96, s * .362, 1.262)], 10), .009, "steel", BRASS, 8)
        # Guards that flow into the running board.
        mudguard(coat, (F, s * Y, R0), .600, .340, 12, 150, "gloss", WHITE, .014, 26, .35)
        x1, z1 = F + .60 * math.cos(math.radians(150)), R0 + .60 * math.sin(math.radians(150))
        for m, k in ((coat, 0),):
            L = cr([(x1 + .015, z1 + .01), (x1 - .14, z1 - .16), (x1 - .32, .565), (x1 - .50, .545)], 14)
            solid(m, [tuple(v) for v in L] + [(a - .010, b - .016) for a, b in L[::-1]], *sorted((s * (Y - .17), s * (Y + .17))), .004)
        trim.pipe([(F + .603 * math.cos(b), s * (Y + .170), R0 + .603 * math.sin(b) - .060) for b in np.radians(np.linspace(14, 150, 24))], .009, "steel", BRASS, 8)
        solid(trim, [(-.12, .525), (-.12, .560), (.80, .560), (.80, .525)], *sorted((s * .62, s * 1.00)), .008, "wood", OAK)
        trim.pipe([(-.12, s * 1.004, .543), (.80, s * 1.004, .543)], .012, "steel", BRASS, 8)
        for x in (.0, .68):
            trim.pipe([(x, s * .44, .60), (x, s * .70, .535)], .016, "gloss", BLK, 8)
        # Big lamps, small lanterns.
        lamp(trim, (2.69, s * .570, 1.000), (1, 0, -.02), .165, "#fff1c4", BRASS, shell=BRASS)
        trim.pipe([(2.60, s * .40, .66), (2.60, s * .570, .72), (2.60, s * .570, .86)], .020, "steel", BRASS, 10)
        solid(trim, [(.965, 1.50), (.965, 1.66), (1.085, 1.66), (1.085, 1.50)], *sorted((s * .565, s * .685)), .012, "glow", "#ffd98a")
        for a, b in ((.955, 1.485), (.955, 1.655)):
            solid(trim, [(a, b), (a, b + .022), (a + .14, b + .022), (a + .14, b)], *sorted((s * .555, s * .695)), .008, "steel", BRASS)
        for x in (.965, 1.085):
            for y in (.565, .685):
                trim.cyl((x, s * y, 1.50), (x, s * y, 1.66), .007, "steel", BRASS, 8)
        trim.lathe([(.075, 0), (.045, .040), (.030, .050), (.034, .075), (.002, .085)], "steel", BRASS, 20, at=(1.025, s * .625, 1.675))
        trim.pipe([(1.025, s * .50, 1.42), (1.025, s * .625, 1.43), (1.025, s * .625, 1.49)], .010, "steel", BRASS, 8)
        glowdot(trim, (-3.075, s * .86, .98), (-1, 0, 0), .055, "#ff2a1c", ring=BRASS)
        glowdot(trim, (2.40, s * .90, .98), (1, 0, 0), .035, "#ff9a1c", ring=BRASS)
        glowdot(trim, (-3.075, s * .72, .98), (-1, 0, 0), .035, "#ff9a1c", ring=BRASS)
    trim.pipe(cr([(2.80, -.84, .60), (3.10, -.66, .60), (3.16, 0, .60), (3.10, .66, .60), (2.80, .84, .60)], 26), .036, "steel", BRASS, 14)
    for s in (-1, 1):
        trim.pipe([(2.80, s * .40, .60), (3.13, s * .40, .60)], .026, "gloss", BLK, 10)
    solid(trim, [(-.17, .665), (-.17, .765), (.17, .765), (.17, .665)], 3.13, 3.145, .005, "gloss", "#1b4fa0", axis="x")
    write_on(trim, "V 1", (3.146, 0, .690), (0, -1, 0), (0, 0, 1), .068, .003, "gloss", WHITE_)
    # The starting handle.
    trim.pipe([(2.74, 0, .72), (2.98, 0, .72), (2.98, .14, .72), (3.07, .14, .72)], .013, "steel", STEEL, 10)

    # The dashboard, floor and the wide bench.
    solid(coat, [(-.56, .66), (-.60, 1.30), (-.50, 1.47), (.50, 1.47), (.60, 1.30), (.56, .66)], .985, 1.030, .015, axis="x")
    trim.pipe(cr([(1.008, -.605, 1.05), (1.008, -.605, 1.30), (1.008, -.505, 1.478), (1.008, .505, 1.478), (1.008, .605, 1.30), (1.008, .605, 1.05)], 40), .014, "steel", BRASS, 8)
    trim.box(.02, .99, -.60, .60, .785, .815, "wood", OAK, .004)
    for y in np.linspace(-.5, .5, 9):
        trim.box(.10, .97, y - .006, y + .006, .815, .820, "steel", BRASS, 0)
    solid(coat, [(.02, .68), (.02, 1.11), (.60, 1.11), (.66, .80), (.66, .68)], -.86, .86, .03)
    LE = "#23262b"
    pad(trim, .06, .66, -.86, .86, 1.09, 1.225, .055, "fabric", LE)
    solid(trim, [(-.02, 1.12), (-.12, 1.72), (-.02, 1.77), (.12, 1.20)], -.88, .88, .055, "fabric", LE)
    solid(coat, [(-.05, 1.05), (-.17, 1.70), (-.13, 1.74), (0, 1.12)], -.90, .90, .015)
    trim.pipe(cr([(-.02, -.92, 1.15), (-.13, -.92, 1.70), (-.13, -.80, 1.785), (-.13, .80, 1.785), (-.13, .92, 1.70), (-.02, .92, 1.15)], 44), .016, "steel", BRASS, 10)
    for y in np.linspace(-.72, .72, 9):
        for k in (.25, .6):
            trim.ball((.118 - .115 * k + .012, y + (.09 if k > .5 and y < .7 else 0), 1.22 + .53 * k), .013, "steel", BRASS, 10, 6)
    for s in (-1, 1):
        trim.pipe(cr([(.06, s * .90, 1.18), (.10, s * .92, 1.42), (.34, s * .92, 1.44), (.58, s * .92, 1.32), (.62, s * .90, 1.16)], 20), .015, "steel", BRASS, 10)
    # Dials, levers, wheel, pedals.
    solid(trim, [(.955, 1.12), (.955, 1.38), (.988, 1.38), (.988, 1.12)], -.52, .30, .012, "wood", "#8a5230")
    for y, rr, a in ((-.42, .070, .5), (-.22, .055, -.6), (-.06, .055, .9), (.12, .040, .1)):
        gauge(trim, (.952, y, 1.265), (-1, 0, .06), rr, a, col=BRASS)
    trim.pipe([(.98, -.42, 1.04), (.74, -.42, 1.475)], .022, "steel", BRASS, 12)
    w = r.part("Stuur", at=(.725, -.42, 1.50), move="steer", axis=(-.50, 0, .87), amount=2.4)
    steering(w, .225, .017, "#8a5230", 4, BRASS, .52 + .52, "wood", (.725, -.42, 1.50))
    lev = r.part("Hendel", at=(.70, -.72, .90), move="gas", axis=(0, 1, 0), amount=.45)
    lev.pipe([(.70, -.72, .90), (.60, -.735, 1.38)], .012, "steel", BRASS, 8)
    lev.ball((.597, -.736, 1.395), .028, "gloss", RED, 14, 8)
    for y in (-.52, -.42, -.32):
        solid(trim, [(.88, .90), (.90, .98), (.915, .975), (.895, .89)], y - .035, y + .035, .005, "rubber", INK)
        trim.pipe([(.90, y, .94), (.985, y, .92)], .008, "steel", STEEL, 6)

    # The bell, on its own arm beside whoever sits there.
    trim.pipe(cr([(1.01, .52, 1.46), (1.01, .56, 1.80), (.98, .56, 2.04), (.86, .56, 2.10), (.78, .56, 2.06)], 24), .015, "steel", BRASS, 10)
    trim.ball((.775, .56, 2.055), .024, "steel", BRASS, 12, 8)
    b = r.part("Bel", at=(.86, .56, 2.09), move="sway", axis=(0, 1, 0), amount=.55, rate=7.)
    b.lathe([(.002, 0), (.030, -.004), (.050, -.030), (.062, -.085), (.082, -.135), (.112, -.168), (.105, -.173), (.074, -.135), (.052, -.085), (.036, -.030), (.002, -.018)], "steel", BRASS, 36, at=(.86, .56, 2.09))
    b.pipe([(.86, .56, 2.07), (.86, .56, 1.925)], .006, "steel", STEEL, 6)
    b.ball((.86, .56, 1.918), .021, "steel", STEEL, 12, 8)
    b.pipe([(.86, .56, 1.90), (.80, .55, 1.76), (.79, .55, 1.66)], .006, "fabric", WHITE_, 6)
    b.ball((.79, .55, 1.645), .020, "fabric", RED, 10, 6)
    # A blue light on a pole behind him.
    trim.pipe([(-.20, -.80, 1.10), (-.20, -.80, 2.38)], .016, "steel", BRASS, 10)
    trim.lathe([(.075, 0), (.078, .012), (.066, .024), (.002, .026)], "steel", BRASS, 24, at=(-.20, -.80, 2.375))
    z_ = r.part("Zwaai", at=(-.20, -.80, 2.40), move="spin", axis=(0, 0, 1), amount=5., rate=.01)
    z_.lathe([(.002, .125), (.040, .118), (.060, .085), (.064, 0)][::-1], "glow", "#1f6bff", 20, at=(-.20, -.80, 2.40))
    z_.box(-.268, -.260, -.835, -.765, 2.42, 2.49, "glow", "#dff0ff", .002)

    # The body behind: lockers, guards over the wheels, the deck of planks.
    solid(coat, [(-3.02, .66), (-3.02, 1.075), (-.10, 1.075), (-.10, .66)], -.58, .58, .02)
    for s in (-1, 1):
        solid(coat, [(-1.13, .57), (-1.13, 1.075), (-.10, 1.075), (-.10, .57)], *sorted((s * .55, s * .985)), .022)
        solid(coat, [(-3.05, .72), (-3.05, 1.075), (-2.47, 1.075), (-2.47, .72)], *sorted((s * .55, s * .985)), .022)
        mudguard(coat, (B, s * Y, R0), .605, .345, 6, 174, "gloss", WHITE, .014, 28, .30)
        # Doors with gold lines and brass handles.
        for x0, x1 in ((-1.08, -.64), (-.59, -.15), (-3.00, -2.52)):
            q4 = np.array([(x0, s * .988, .625 if x0 > -2 else .775), (x1, s * .988, .625 if x0 > -2 else .775), (x1, s * .988, 1.03), (x0, s * .988, 1.03)])
            trim.pipe(rounded(q4, .05), .0045, "steel", "#f2c14e", 6, loop=True)
            xm = (x0 + x1) / 2
            trim.cyl((xm, s * .985, .86), (xm, s * 1.012, .86), .010, "steel", BRASS, 10)
            trim.pipe([(xm - .05, s * 1.012, .86), (xm + .05, s * 1.012, .86)], .010, "steel", BRASS, 8)
        # Side boards with letters.
        solid(coat, [(-2.02, DECK), (-2.02, DECK + .26), (-.24, DECK + .26), (-.24, DECK)], *sorted((s * .955, s * .985)), .012)
        trim.pipe([(-2.03, s * .970, DECK + .275), (-.23, s * .970, DECK + .275)], .016, "steel", BRASS, 8)
        write_on(trim, "BRANDWEER", (-1.13, s * .986, DECK + .065), (s, 0, 0), (0, 0, 1), .150, .005, "steel", "#f2c14e")
        # The rail that keeps whoever stands behind inside.
        L = cr([(-2.06, s * .965, DECK + .26), (-2.12, s * .965, DECK + .72), (-2.30, s * .965, DECK + .80), (-2.90, s * .965, DECK + .80)], 20)
        trim.pipe(L, .017, "steel", BRASS, 10)
        for x in (-2.45, -3.00):
            trim.cyl((x, s * .965, DECK), (x, s * .965, DECK + .80), .015, "steel", BRASS, 10)
        trim.pipe([(-2.15, s * .965, DECK + .42), (-3.00, s * .965, DECK + .42)], .011, "steel", BRASS, 8)
        trim.pipe(cr([(-2.88, s * .965, DECK + .80), (-3.00, s * .965, DECK + .80), (-3.02, s * .90, DECK + .80), (-3.02, s * .42, DECK + .80), (-3.02, s * .36, DECK + .74), (-3.02, s * .36, DECK)], 26), .017, "steel", BRASS, 10)
        trim.pipe([(-3.01, s * .95, DECK + .42), (-3.02, s * .36, DECK + .42)], .011, "steel", BRASS, 8)
        helmet(trim, (-2.70, s * .985, DECK + .845), .80, .3 * s)
    for k in range(9):
        y = -.888 + .222 * k
        trim.box(-3.06, -.12, y - .106, y + .106, 1.078, DECK, "wood", (OAK, "#c28a48", "#b07838")[k % 3], .005)
    solid(trim, [(-3.28, .50), (-3.28, .535), (-3.04, .535), (-3.04, .50)], -.80, .80, .008, "wood", OAK)
    trim.pipe([(-3.285, -.80, .518), (-3.285, .80, .518)], .012, "steel", BRASS, 8)
    for s in (-1, 1):
        trim.pipe([(-3.0, s * .40, .60), (-3.14, s * .55, .515)], .016, "gloss", BLK, 8)
        # Buckets that swing behind.
        e = r.part("Emmer" + "LR"[s > 0], at=(-3.13, s * .66, .955), move="sway", axis=(0, 1, 0), amount=.30, rate=5.2, phase=1.3 * (s > 0))
        e.lathe([(.070, -.300), (.100, -.090), (.106, -.085), (.100, -.080), (.094, -.090), (.066, -.292), (.002, -.292)], "gloss", RED, 28, at=(-3.13, s * .66, .955))
        e.lathe([(.002, -.302), (.070, -.300)], "gloss", RED, 28, at=(-3.13, s * .66, .955))
        e.lathe([(.0865, -.200), (.0905, -.170), (.0875, -.200)], "gloss", WHITE_, 28, at=(-3.13, s * .66, .955))
        e.pipe([(-3.13 + 0, s * .66 + .102 * math.cos(a), .955 - .088 + .088 * math.sin(a)) for a in np.linspace(0, PI, 15)], .005, "steel", STEEL, 6)
        trim.pipe([(-3.05, s * .66, .960), (-3.14, s * .66, .960), (-3.145, s * .66, .975)], .009, "steel", BRASS, 8)

    # The reel with the hose right behind the bench, turning when the ladder goes out.
    RX, RZ = -.58, DECK + .43
    for y in (-.60, .32):
        solid(trim, [(RX - .17, DECK), (RX - .035, RZ + .03), (RX + .035, RZ + .03), (RX + .17, DECK), (RX + .11, DECK), (RX, RZ - .10), (RX - .11, DECK)], y - .018, y + .018, .006, "gloss", BLK)
    h_ = r.part("Haspel", at=(RX, 0, RZ), move="act", axis=(0, 1, 0), amount=11.)
    prof = [(.10, -.40)]
    for k in range(8):
        y = -.35 + .10 * k - .0
        prof += [(.285 + .042 * math.sin(a), -.375 + .1 * k + .05 - .05 * math.cos(a)) for a in np.linspace(.15, PI - .15, 7)]
    prof += [(.10, .43)]
    q = Part()
    q.lathe(prof, "fabric", "#e9dcc0", 44)
    for y in (-.395, .445):
        q.lathe([(.385, y - .014), (.395, y), (.385, y + .014), (.355, y + .014), (.350, y), (.355, y - .014), (.385, y - .014)], "gloss", RED, 44)
        for k in range(6):
            a = 2 * PI * k / 6
            q.cyl((.05 * math.cos(a), .05 * math.sin(a), y), (.36 * math.cos(a), .36 * math.sin(a), y), .014, "gloss", RED, 8)
        q.cyl((0, 0, y - .05), (0, 0, y + .05), .055, "steel", BRASS, 20)
    q.cyl((0, 0, -.46), (0, 0, .50), .024, "steel", STEEL, 14)
    q.pipe([(0, 0, -.50), (.17, 0, -.50), (.17, 0, -.60)], .012, "steel", BRASS, 8)
    o = Part()
    o.put(q, ((0, 0, 0),), R=AX)
    h_.put(o, ((RX, -.14, RZ),))

    # The foot of the water cannon, with wheels to turn it, and a copper kettle that keeps the pressure.
    trim.lathe([(.21, 0), (.21, .020), (.13, .045), (.085, .10), (.070, .40), (.095, .44), (.095, .52), (.070, .56), (.062, .74), (.085, .76), (.085, .80), (.002, .80)], "steel", BRASS, 36, at=(-1.55, 0, DECK))
    for k in range(8):
        a = 2 * PI * k / 8
        trim.cyl((-1.55 + .175 * math.cos(a), .175 * math.sin(a), DECK + .015), (-1.55 + .175 * math.cos(a), .175 * math.sin(a), DECK + .034), .015, "steel", STEEL, 6)
    for s in (-1, 1):
        q = Part()
        q.pipe([(.085 * math.cos(a), .085 * math.sin(a), 0) for a in np.linspace(0, 2 * PI, 25)[:-1]], .010, "gloss", RED, 8, loop=True)
        for k in range(4):
            a = PI / 2 * k
            q.cyl((0, 0, 0), (.085 * math.cos(a), .085 * math.sin(a), 0), .007, "steel", BRASS, 6)
        q.cyl((0, 0, -.06), (0, 0, .015), .014, "steel", BRASS, 10)
        trim.put(q, ((-1.55, s * .155, DECK + .48),), R=AX if s > 0 else AX @ np.diag([1., -1., -1.]))
    limb(trim, [(-1.55, -.05, DECK + .30), (-1.55, -.20, DECK + .28), (-1.45, -.30, DECK + .18), (-1.20, -.32, DECK + .07), (-.95, -.30, DECK + .06), (-.75, -.20, DECK + .06)], [.036] * 6, "fabric", "#e9dcc0", 14, 26)
    copper = "#c8703a"
    trim.lathe([(.13, 0), (.13, .03), (.10, .05), (.10, .12), (.150, .16), (.172, .26), (.172, .38), (.145, .50), (.080, .575), (.030, .60), (.026, .66), (.002, .67)], "steel", copper, 36, at=(-2.72, -.66, DECK))
    for h in (.20, .44):
        trim.lathe([(.165, h - .014), (.178, h - .010), (.178, h + .010), (.165, h + .014)], "steel", BRASS, 36, at=(-2.72, -.66, DECK))
    gauge(trim, (-2.545, -.66, DECK + .32), (1, 0, .1), .058, -.7, col=BRASS)

    # The wooden ladder: on its rest behind the bench, until he presses the button. The upper half slides out of the lower one.
    LY, LZ, LX = .665, DECK + .60, -.24
    trim.cyl((LX, LY, DECK), (LX, LY, LZ - .10), .055, "gloss", BLK, 20)
    trim.lathe([(.13, 0), (.13, .03), (.07, .06)], "steel", BRASS, 28, at=(LX, LY, DECK))
    for s in (-1, 1):
        solid(trim, [(LX - .07, LZ - .14), (LX - .04, LZ + .035), (LX + .04, LZ + .035), (LX + .07, LZ - .14)], *sorted((LY + s * .215, LY + s * .240)), .008, "steel", BRASS)
    trim.box(LX - .07, LX + .07, LY - .24, LY + .24, LZ - .155, LZ - .125, "steel", BRASS, .006)
    trim.pipe([(-2.84, LY - .24, DECK + .70), (-2.84, LY - .22, LZ - .035), (-2.84, LY + .22, LZ - .035), (-2.84, LY + .24, DECK + .70)], .014, "steel", BRASS, 10)
    trim.cyl((-2.84, LY, DECK), (-2.84, LY, LZ - .035), .020, "steel", BRASS, 10)
    for n, half, x0, x1, dz, on in (("Ladder", .195, LX + .10, -3.10, 0., ""), ("Schuif", .150, -.42, -3.16, .062, "Ladder")):
        L = r.part(n, at=(LX, LY, LZ), move="act" if not on else "arm", axis=(0, 1, 0) if not on else (-1, 0, 0), amount=1.24 if not on else 2.45, on=on)
        for s in (-1, 1):
            solid(L, [(x1, LZ + dz - .020), (x1, LZ + dz + .030), (x0, LZ + dz + .034), (x0, LZ + dz - .034)], *sorted((LY + s * (half - .017), LY + s * (half + .017))), .008, "wood", "#d9a05a")
            for x in (x0 - .03, (x0 + x1) / 2, x1 + .03):
                solid(L, [(x - .035, LZ + dz - .037), (x - .035, LZ + dz + .037), (x + .035, LZ + dz + .037), (x + .035, LZ + dz - .037)], *sorted((LY + s * (half - .020), LY + s * (half + .020))), .003, "steel", BRASS)
        for k, x in enumerate(np.arange(x1 + .16, x0 - .05, .27)):
            L.cyl((x, LY - half, LZ + dz), (x, LY + half, LZ + dz), .014, "wood", "#e8bb7a", 10)
    # On its tip a lantern and a flag that comes along.
    L.pipe([(-3.16, LY - .15, LZ + .062), (-3.19, LY - .15, LZ + .066)], .02, "steel", BRASS, 10)
    glowdot(L, (-3.175, LY, LZ + .062), (-1, 0, 0), .050, "#ffe9a8", ring=BRASS)
    L.cyl((-3.165, LY - .15, LZ + .062), (-3.165, LY + .15, LZ + .062), .018, "steel", BRASS, 10)

    # Wheels: ten red spokes of wood, white rubber.
    q = Part()
    tyre(q, R0, .150, .355, "slick", "#e8e2d2")
    rim(q, .355, .120, "spoke", RED, RED, spokes=12)
    o = Part()
    o.lathe([(.095, .02), (.095, .085), (.070, .105), (.050, .130), (.002, .135)], "steel", BRASS, 28)
    for k in range(6):
        a = 2 * PI * k / 6
        o.cyl((.075 * math.cos(a), .075 * math.sin(a), .085), (.075 * math.cos(a), .075 * math.sin(a), .105), .010, "steel", BRASS, 6)
    q.put(o, ((0, 0, 0),), R=AX)
    r.wheels(q, [(F, -Y, R0), (F, Y, R0), (B, -Y, R0), (B, Y, R0)], "Wiel")
    r.seat(.36, -.42, 1.225, 6, True)
    r.grasp("Wheel", .725, -.42, 1.50, .225, 60, .50, .10, .85)
    r.guest(-2.18, 0, DECK, 0, "Stands")
    r.guest(.36, .40, 1.225, 6)
    r.dog(-1.42, -.62, DECK, 0, "Seat")


# ------------------------------------------------------------------ the bus that is an accordion
RINGS, GAP, NEAR, FAR = 12, .90, -3.70, 4.10                          # the bellows: how many folds, how far apart the halves stand, where they begin on either half
KEYS = (1, 1, 0, 1, 1, 1, 0)                                        # which white key has a black one on its right


def keys(p, half, s, x0, x1, z0, z1, wide=.150):
    """A piano along the side of the bus."""
    n = max(1, int(round((x1 - x0) / wide)))
    XS = np.linspace(x0, x1, n + 1)
    zz = np.linspace(z0, z1, 5)
    p.sheet(np.array([[(x, s * (half(z) + .005), z) for z in zz] for x in (x0, x1)]), "gloss", WHITE_, two=True)
    for x in XS:
        p.pipe([(x, s * (half(z) + .006), z) for z in zz], .0070, "rubber", INK, 6)
    for z in (z0, z1):
        p.pipe([(x0, s * (half(z) + .006), z), (x1, s * (half(z) + .006), z)], .010, "steel", BRASS, 6)
    for k, x in enumerate(XS[1:-1]):
        if KEYS[k % 7]:
            z2 = z0 + .40 * (z1 - z0)
            solid(p, [(x - .040, z2), (x - .040, z1 - .012), (x + .040, z1 - .012), (x + .040, z2)], *sorted((s * (half((z1 + z2) / 2) - .006), s * (half((z1 + z2) / 2) + .022))), .008, "gloss", INK)


def bus_door(p, half, s, x0, x1):
    """Two leaves of glass down to the step."""
    xm = (x0 + x1) / 2
    for a, b in ((x0, xm - .012), (xm + .012, x1)):
        zz = np.linspace(.50, 1.20, 5)
        p.sheet(np.array([[(x, s * (half(z) + .004), z) for z in zz] for x in (a + .035, b - .035)]), "darkglass", "#8fb6c4", two=True)
        q4 = np.array([(a + .03, 0, .46), (b - .03, 0, .46), (b - .03, 0, 1.225), (a + .03, 0, 1.225)])
        P = rounded(q4, .05)
        P[:, 1] = [s * (half(z) + .006) for z in P[:, 2]]
        p.pipe(P, .012, "rubber", INK, 7, loop=True)
    p.pipe([(xm, s * (half(z) + .006), z) for z in np.linspace(.44, 2.34, 9)], .012, "rubber", INK, 6)
    for x in (x0 - .012, x1 + .012):
        p.pipe([(x, s * (half(z) + .004), z) for z in np.linspace(.42, 2.36, 9)], .009, "rubber", INK, 6)
    for x in (xm - .055, xm + .055):
        p.pipe([(x, s * (half(1.0) + .035), .95), (x, s * (half(1.5) + .035), 1.55)], .012, "gloss", SUN, 8)
    p.box(x0, x1, *sorted((s * 1.02, s * 1.215)), .385, .420, "rubber", INK, .008)


def pearls(p, half, s, xs, zs, r_=.052):
    cols = (WHITE_, "#ff6b9d", "#ffd23f", "#5fd4ff", "#8fe36b")
    for i, x in enumerate(xs):
        for j, z in enumerate(zs):
            q = Part()
            q.lathe([(r_ * 1.25, 0), (r_ * 1.25, r_ * .20), (r_ * 1.0, r_ * .34)], "steel", BRASS, 20)
            q.lathe([(r_, r_ * .30), (r_ * .82, r_ * .66), (r_ * .45, r_ * .88), (.002, r_ * .95)], "gloss", cols[(i + 2 * j) % 5], 20)
            p.put(q, ((x + (.5 * (xs[1] - xs[0]) if j % 2 else 0.), s * half(z), z),), R=AX if s > 0 else AX @ np.diag([1., -1., -1.]))


def Harmonicabus(r):
    """A town bus of fifteen metres that is an accordion: a piano on the front half, buttons on the back half, and the bellows in between really play."""
    F, B, R0, Y = 2.35, -2.35, .48, 1.04
    coat, trim, glass = r.part("Hull", coat=True), r.part("Trim"), r.part("Ruiten", clear=True)
    IN, FL, POLE = "#f3ead6", "#5b6470", SUN
    R_ARCH = .600
    q = Part()
    tyre(q, R0, .270, .300, "road")
    rim(q, .300, .230, "moon", CHROME, RED, mat="steel")
    o = Part()
    o.lathe([(.225, .108), (.235, .122), (.205, .124)], "gloss", RED, 40)
    q.put(o, ((0, 0, 0),), R=AX)
    wheel_ = q

    def shell(c, t, g, LV, side, front, back, arches):
        a, b = Part(), Part()
        fx, bx, hw = cabin(a, b, g, LV, (1.24, 2.30), side=side, front=front, back=back, thick=.045, inner=IN, sealr=.018)
        wheel_arches((a, b), [(x, R0) for x in arches], R_ARCH, .7, hw, trim=t)
        c.merge(a)
        t.merge(b)
        return fx, bx, hw

    def bench(p, x, y, z, col):
        seatchair(p, x, y, z, .42, .42, .50, 9, col, None, head=False, thick=.075)

    # ---------------- the front half
    LV = [(.36, 4.16, NEAR, 1.130, .34, .05), (.62, 4.27, NEAR, 1.195, .38, .05), (1.10, 4.300, NEAR, 1.225, .40, .05), (1.20, 4.298, NEAR, 1.225, .40, .05), (2.34, 4.14, NEAR, 1.195, .40, .05), (2.64, 4.07, NEAR, 1.170, .40, .05)]
    W = [(3.05, 3.80), (1.80, 2.92), (.55, 1.67), (-.70, .42), (-1.95, -.83), (-3.20, -2.08)]
    fx, bx, hw = shell(coat, trim, glass, LV, W, ((-.84, .84),), ((-.58, .58),), (F, B))
    lid(trim, LV[-1], (1., .994, .980, .955), (0., .070, .120, .150), "gloss", WHITE_, IN, .015)
    trim.box(-3.62, 4.02, -1.12, 1.12, .395, .425, "rubber", FL, .004)
    trim.pipe([(4.02 * 1.0, 0, 2.66)] * 2 + [(4.02, 0, 2.661)], .001, "rubber", INK, 3) if False else None
    for s in (-1, 1):
        for x in (F, B):
            solid(trim, [(x - .66, .42), (x - .66, 1.00), (x - .46, 1.13), (x + .46, 1.13), (x + .66, 1.00), (x + .66, .42)], *sorted((s * .66, s * 1.155)), .03, "gloss", "#3a4048")
        # The piano: below the windows between the wheels, and all along the edge of the roof.
        door = [(3.05, 3.80), (-.70, .42)] if s > 0 else []
        for x0, x1 in (((.60, 1.68), (-1.68, -.86)) if s > 0 else ((-1.68, 1.68),)):
            keys(trim, hw, s, x0, x1, .72, 1.14)
        keys(trim, hw, s, -3.62, 3.55, 2.385, 2.615, .150)
        for x0, x1 in door:
            bus_door(trim, hw, s, x0, x1)
        for x0, x1 in ((3.10, 3.86), (-3.62, -3.05)):
            if s < 0 or x0 < 0:
                pearls(trim, hw, s, np.linspace(x0 + .12, x1 - .10, 4 if x0 > 0 else 3), (.82, 1.00), .045)
        # A dark skirt with a brass line.
        for x0, x1 in ((2.98, 3.70), (-1.72, 1.72), (-3.66, -2.98)):
            trim.pipe([(x0, s * (hw(.56) + .004), .56), (x1, s * (hw(.56) + .004), .56)], .012, "steel", BRASS, 6)
        # Ears: mirrors on long arms. A part of their own: they give way (omtrek.py).
        ears = r.part("Oren")
        ears.pipe(cr([(4.02, s * 1.10, 2.50), (4.34, s * 1.22, 2.52), (4.50, s * 1.36, 2.38), (4.50, s * 1.37, 2.20)], 14), .020, "gloss", SUN, 10)
        solid(ears, [(4.46, 1.72), (4.46, 2.24), (4.55, 2.24), (4.55, 1.72)], *sorted((s * 1.26, s * 1.48)), .035, "gloss", SUN)
        solid(ears, [(4.452, 1.76), (4.452, 2.20), (4.462, 2.20), (4.462, 1.76)], *sorted((s * 1.285, s * 1.455)), .003, "darkglass", "#b7d7ea")
    # Its face: round lamps with rings, a laughing bumper, the board with a note.
    for s in (-1, 1):
        lamp(trim, (4.262, s * .74, .86), (1, 0, 0), .145, "#fff6d8", CHROME)
        lamp(trim, (4.215, s * .98, .80), (1, s * .55, 0), .070, "#ffd98a", CHROME)
        glowdot(trim, (4.180, s * 1.02, 1.05), (1, s * .6, 0), .045, "#ff9a1c")
        wip = [(fx(z) + .018, s * (.04 + .70 * u), z) for u, z in ((0, 1.215), (.25, 1.250), (.6, 1.285), (1, 1.310))]
        trim.pipe(wip, .009, "rubber", INK, 6)
    trim.pipe(cr([(4.245, -.52, .80), (4.285, -.34, .665), (4.295, 0, .615), (4.285, .34, .665), (4.245, .52, .80)], 26), .030, "gloss", RED, 12)
    trim.pipe(cr([(3.86, -1.165, .45), (4.14, -1.02, .45), (4.26, -.72, .45), (4.28, 0, .45), (4.26, .72, .45), (4.14, 1.02, .45), (3.86, 1.165, .45)], 34), .050, "gloss", WHITE_, 12)
    solid(trim, [(-.27, .40), (-.27, .51), (.27, .51), (.27, .40)], 4.322, 4.336, .005, "gloss", "#f5c518", axis="x")
    write_on(trim, "DO RE MI", (4.337, 0, .425), (0, -1, 0), (0, 0, 1), .070, .003, "gloss", INK)
    zb = 2.495
    a = math.atan2(LV[-2][1] - LV[-1][1], .30)
    nb = np.array([math.cos(a), 0, math.sin(a)])
    P = lambda y, z, d=0.: np.array([fx(z), y, z]) + nb * d
    trim.sheet(np.array([[P(y, z, .006) for z in (2.375, 2.615)] for y in (-.84, .84)]), "rubber", "#15171a", two=True)
    q4 = np.array([P(-.84, 2.375, .008), P(.84, 2.375, .008), P(.84, 2.615, .008), P(-.84, 2.615, .008)])
    trim.pipe(rounded(q4, .04), .014, "steel", BRASS, 8, loop=True)
    write_on(trim, "6  MUZIEK", P(-.12, 2.425, .010), (0, -1, 0), (-math.sin(a), 0, math.cos(a)), .150, .004, "glow", "#ffb52e")
    for y in (.56, .70):
        c = P(-y, 2.445, .012)
        badge(trim, circle(0, 0, .030, 16), c, nb, .004, "glow", "#ffb52e", (0, 0, 1))
        trim.pipe([c + [0, -.026, 0], c + [-.012, -.026, .125]], .007, "glow", "#ffb52e", 6)
    trim.pipe([P(-.586, 2.570, .012), P(-.726, 2.570, .012)], .012, "glow", "#ffb52e", 6)
    # On the roof: two hatches and a string of lights, for whoever looks from above.
    top_ = 2.785
    for x in (2.2, -1.6):
        solid(trim, [(x - .36, top_ - .02), (x - .33, top_ + .055), (x + .33, top_ + .055), (x + .36, top_ - .02)], -.38, .38, .02, "gloss", "#dfe6ea")
    pearls_top = Part()
    for i, x in enumerate(np.linspace(-3.2, 3.2, 12)):
        for s in (-1, 1):
            q = Part()
            q.lathe([(.075, 0), (.075, .02), (.055, .03)], "steel", BRASS, 20)
            q.lathe([(.058, .02), (.050, .045), (.028, .060), (.002, .064)], "glow", ("#ffd98a", "#ffb0c8", "#b8ecff", "#d4ffb0")[(i + (s > 0)) % 4], 20)
            trim.put(q, ((x, s * .78, top_ - .010),))
    # Inside: his place behind a wide flat wheel, a seat for whoever helps, benches, yellow poles.
    solid(trim, [(4.05, .43), (3.96, 1.10), (4.02, 1.205), (4.22, 1.20), (4.20, .43)], -1.05, .52, .03, "gloss", "#3a4048")
    solid(trim, [(3.80, 1.03), (3.86, 1.16), (4.00, 1.205), (4.02, 1.03)], -1.00, -.24, .025, "rubber", INK)
    for y, rr, a_ in ((-.74, .062, .5), (-.58, .062, -.6), (-.44, .036, .2), (-.34, .036, -.9)):
        gauge(trim, (3.838, y, 1.115), (-.90, 0, .43), rr, a_)
    for k in range(5):
        glowdot(trim, (3.955, .04 + .085 * k, 1.150), (-.75, 0, .66), .022, (RED, SUN, "#42d95a", "#1f8fe0", "#ff6b9d")[k])
    solid(trim, [(2.93, .42), (2.93, .69), (4.06, .69), (4.06, .42)], -1.12, -.10, .015, "rubber", "#4a525d")
    seatchair(trim, 3.26, -.62, 1.045, .50, .46, .62, 8, "#2f5fae", SUN)
    trim.lathe([(.20, 0), (.20, .03), (.09, .06), (.08, .24), (.16, .29)], "gloss", INK, 22, at=(3.24, -.62, .69))
    trim.pipe([(3.94, -.62, .98), (3.735, -.62, 1.235)], .030, "rubber", INK, 12)
    w = r.part("Stuur", at=(3.72, -.62, 1.255), move="steer", axis=(-.40, 0, .917), amount=2.6)
    steering(w, .245, .017, INK, 4, RED, 1.16, "rubber", (3.72, -.62, 1.255))
    seatchair(trim, 3.10, .26, .96, .42, .42, .50, 9, RED, SUN, head=False)
    trim.lathe([(.18, 0), (.18, .03), (.07, .06), (.06, .40), (.14, .455)], "gloss", INK, 20, at=(3.10, .26, .425))
    cols = ("#2f5fae", RED, "#36a35a", "#f28c28")
    z2 = 2.63
    for k, x in enumerate((1.45, .62, -.20, -1.02)):
        for y in (-.90, -.47):
            bench(trim, x, y, .88, cols[k % 4])
        trim.box(x - .16, x + .16, -1.10, -.28, .42, .80, "gloss", "#3a4048", .02)
    for k, x in enumerate((1.45, -1.10)):
        for y in (.47, .90):
            bench(trim, x, y, .88, cols[(k + 1) % 4])
        trim.box(x - .16, x + .16, .28, 1.10, .42, .80, "gloss", "#3a4048", .02)
    for x in (F - .05, B + .05):
        for s in (-1, 1):
            if x > 0 and s > 0:
                continue
            for y in (.90,):
                bench(trim, x, s * y, 1.24, cols[2])
    for x, y in ((2.62, .50), (1.08, -.22), (.66, .42), (-.86, .42), (-.62, -.22), (-1.72, .30), (-1.72, -.30)):
        trim.cyl((x, y, .42), (x, y, z2), .018, "gloss", POLE, 10)
    for s in (-1, 1):
        trim.pipe([(2.70, s * .34, 2.30), (-3.40, s * .34, 2.30)], .016, "gloss", POLE, 8)
        for x in np.linspace(2.3, -3.1, 7):
            trim.pipe([(x, s * .34, 2.30), (x, s * .34, z2)], .010, "gloss", POLE, 6)
            trim.pipe([(x + .25, s * .34 + .055 * math.cos(b), 2.13 + .062 * math.sin(b)) for b in np.linspace(0, 2 * PI, 13)[:-1]], .009, "gloss", RED, 6, loop=True)
            trim.pipe([(x + .25, s * .34, 2.19), (x + .25, s * .34, 2.30)], .008, "fabric", INK, 5)
        trim.pipe([(3.0, s * .72, 2.615), (-3.45, s * .72, 2.615)], .022, "glow", "#fff1cf", 8)
    r.wheels(wheel_, [(F, -Y, R0), (F, Y, R0), (B, -Y, R0), (B, Y, R0)], "Wiel")

    # ---------------- the bellows: one fold, hung twelve times between the halves
    b_ = r.part("Balg", at=(NEAR, 0, 1.52), move="bellows", amount=FAR, rate=RINGS, phase=0, more=[(0, 0, 0, k) for k in range(1, RINGS)])
    d = .064
    def fold(k, x):
        o = oval(1.150 * k, 1.075 * k, 9, 56)
        return np.column_stack([np.full(56, NEAR + x), o[:, 0], o[:, 1] + 1.52])
    gold = lambda c: "#f2c14e" if abs(c[1]) > .86 and abs(c[2] - 1.52) > .80 else None
    skin(b_, [fold(.895, -d), fold(1., 0.)], "fabric", "#d8262c", False, gold, True)
    skin(b_, [fold(1., 0.), fold(.895, d)], "fabric", "#b81d24", False, gold, True)
    b_.pipe(fold(1.002, 0.)[::1], .0060, "fabric", "#8f1218", 5, loop=True)

    # ---------------- the back half, round its own axle
    n = "Achterbus"
    p = r.part(n, move="wagon", amount=1, phase=1., rate=8.7)
    pc = r.part("AchterKap", on=n, coat=True)
    pg = r.part("AchterRuit", on=n, clear=True)
    LV2 = [(.36, FAR, -2.34, 1.130, .05, .30), (.62, FAR, -2.42, 1.195, .05, .32), (1.10, FAR, -2.45, 1.225, .05, .32), (1.20, FAR, -2.45, 1.225, .05, .32), (2.34, FAR, -2.40, 1.195, .05, .32), (2.64, FAR, -2.36, 1.170, .05, .32)]
    W2 = [(2.93, 3.92), (1.68, 2.80), (.43, 1.55), (-.82, .30), (-1.98, -.95)]
    _, bx2, hw2 = shell(pc, p, pg, LV2, W2, ((-.58, .58),), ((-.76, .76),), (0.,))
    lid(p, LV2[-1], (1., .992, .974, .945), (0., .070, .120, .150), "gloss", WHITE_, IN, .015)
    p.box(-2.30, FAR - .06, -1.12, 1.12, .395, .425, "rubber", FL, .004)
    for s in (-1, 1):
        solid(p, [(-.66, .42), (-.66, 1.00), (-.46, 1.13), (.46, 1.13), (.66, 1.00), (.66, .42)], *sorted((s * .66, s * 1.155)), .03, "gloss", "#3a4048")
        for x0, x1 in (((.70, 1.58), (2.92, 4.02)) if s > 0 else ((.70, 4.02),)):
            m = max(3, int(round((x1 - x0) / .165)))
            pearls(p, hw2, s, np.linspace(x0 + .08, x1 - .14, m), (.76, .92, 1.08), .046)
        pearls(p, hw2, s, np.linspace(-1.95, -.80, 7), (.76, .92, 1.08), .046)
        pearls(p, hw2, s, np.linspace(-1.95, 3.92, 34), (2.50,), .044)
        if s > 0:
            bus_door(p, hw2, s, 1.68, 2.80)
        for x0, x1 in ((.63, 4.05), (-1.98, -.63)):
            p.pipe([(x0, s * (hw2(.56) + .004), .56), (x1, s * (hw2(.56) + .004), .56)], .012, "steel", BRASS, 6)
        glowdot(p, (-2.452, s * .92, .98), (-1, 0, 0), .070, "#ff2a1c")
        glowdot(p, (-2.452, s * .92, .80), (-1, 0, 0), .050, "#ff9a1c")
        glowdot(p, (-2.385, s * .80, 2.52), (-1, 0, 0), .045, "#ff2a1c")
        p.pipe([(3.90, s * .34, 2.30), (-2.05, s * .34, 2.30)], .016, "gloss", POLE, 8)
        p.pipe([(3.90, s * .72, 2.615), (-2.10, s * .72, 2.615)], .022, "glow", "#fff1cf", 8)
    # What one sees when driving behind it, which is what he sees: a big round sun of keys and a red bumper.
    disc = Part()
    for k in range(20):
        t0, t1 = 2 * PI * k / 20, 2 * PI * (k + 1) / 20
        o = [(.30 * math.sin(t), .30 * math.cos(t)) for t in np.linspace(t0 + .015, t1 - .015, 5)] + [(.12 * math.sin(t), .12 * math.cos(t)) for t in np.linspace(t1 - .03, t0 + .03, 4)]
        disc.prism(np.array(o), 0, .010, "gloss", INK if k % 2 else WHITE_)
    disc.lathe([(.32, 0), (.325, .014), (.300, .016)], "steel", BRASS, 48)
    disc.lathe([(.115, 0), (.100, .030), (.060, .046), (.002, .052)], "gloss", RED, 36)
    p.put(disc, ((-2.452, 0, .860),), R=BW)
    p.pipe(cr([(-2.10, -1.16, .45), (-2.36, -1.02, .45), (-2.47, -.70, .45), (-2.48, 0, .45), (-2.47, .70, .45), (-2.36, 1.02, .45), (-2.10, 1.16, .45)], 34), .050, "gloss", WHITE_, 12)
    for i, x in enumerate(np.linspace(-1.9, 3.6, 10)):
        for j, y in enumerate((-.78, -.26, .26, .78)):
            q = Part()
            q.lathe([(.115, 0), (.115, .025), (.090, .040)], "steel", BRASS, 24)
            q.lathe([(.092, .030), (.080, .062), (.045, .082), (.002, .088)], "gloss", (WHITE_, "#ff6b9d", "#ffd23f", "#5fd4ff", "#8fe36b")[(i + 2 * j) % 5], 24)
            p.put(q, ((x + (.14 if j % 2 else 0), y, top_ - .012 if abs(y) < .5 else top_ - .016),))
    for k, x in enumerate((3.55, 1.05, -1.25)):
        for y in (-.90, -.47):
            bench(p, x, y, .88, cols[(k + 1) % 4])
        p.box(x - .16, x + .16, -1.10, -.28, .42, .80, "gloss", "#3a4048", .02)
    for k, x in enumerate((3.55, 1.05, -1.25)):
        for y in (.47, .90):
            bench(p, x, y, .88, cols[(k + 2) % 4])
        p.box(x - .16, x + .16, .28, 1.10, .42, .80, "gloss", "#3a4048", .02)
    for y in (-.86, -.43, 0, .43, .86):
        bench(p, -1.93, y, .92, RED)
    p.box(-2.12, -1.78, -1.10, 1.10, .42, .84, "gloss", "#3a4048", .02)
    for x, y in ((2.98, .42), (1.50, .42), (3.0, -.22), (.60, -.22), (-.80, .22)):
        p.cyl((x, y, .42), (x, y, z2), .018, "gloss", POLE, 10)
    wq = r.part("AsA", at=(0, 0, R0), move="drive", axis=(0, 1, 0), amount=1 / R0, on=n)
    for s in (-1, 1):
        wq.put(wheel_, ((0, s * Y, R0),), R=np.eye(3) if s > 0 else np.diag([-1., -1., 1.]))
    r.seat(3.28, -.62, 1.045, 6, True)
    r.grasp("Wheel", 3.72, -.62, 1.255, .245, 24, .50, .10, .70)
    r.guest(3.10, .26, .96, 6)
    r.guest(1.45, -.47, .88, 6)
    r.guest(1.45, .47, .88, 6)
    r.dog(2.35, 0, .43, 0, "Seat")


ALL = [("Zijspan", 0x1f5c4a), ("Spuitwagen", 0xc8161d), ("Harmonicabus", 0xffb627)]
