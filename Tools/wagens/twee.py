"""The second ten rides of round six."""
from basis import *
from een import fork, duckling, bear, aim_x

GOLD = "#e3b04b"


def spin_frame(p, pts, r, mat="gloss", col=WHITE, n=14, seg=12):
    p.pipe(cr(pts, n) if len(pts) > 2 else pts, r, mat, col, seg)


def saddle(p, x, z, w=.105, long=.27, col=LEATHER, spring=True):
    """A bicycle saddle, its top at z."""
    xs = np.linspace(-long * .55, long * .55, 16)
    hull(p, x + xs, [(x - long * .55, w * .55, z - .035, z + .004, 2.4, 3), (x - long * .40, w, z - .045, z + .010, 2.6, 3), (x - long * .10, w * .72, z - .040, z, 2.6, 3), (x + long * .25, w * .32, z - .035, z - .002, 2.4, 3), (x + long * .55, w * .16, z - .035, z - .010, 2, 2)], "fabric", col, 22)
    if spring:
        for s in (-1, 1):
            coil(p, (x - long * .36, s * w * .55, z - .095), (x - long * .36, s * w * .55, z - .040), .018, .0045, 4, "steel", CHROME, 6)
    p.pipe([(x - long * .30, 0, z - .06), (x + long * .30, 0, z - .045)], .008, "steel", CHROME, 8)


def Scooter(r):
    """An Italian scooter with white walls, a leather saddle and a machine for soap bubbles."""
    F, B, R0 = .64, -.62, .22
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    # The shield in front of his knees, curved round them.
    def shield(P):
        Q = P.copy()
        k = np.clip((P[:, 2] - .20) / .62, 0, 1)
        Q[:, 0] += -.55 * P[:, 1] ** 2 / .22 - .12 * k + .10 * np.clip(.30 - k, 0, 1) ** 1.6
        return Q
    out = [(.12, .20), (.17, .26), (.215, .40), (.235, .58), (.215, .72), (.15, .80), (.07, .825)]
    out = out + [(-y, z) for y, z in out[::-1]]
    solid(coat, cr(out, 40, True), .455, .478, .010, shape=shield, axis="x", seg=2)
    rim_ = shield(np.array([(.4665, y, z) for y, z in cr(out, 60, True)]))
    trim.pipe(rim_, .010, "steel", CHROME, 8, loop=True)
    # The spine in front of the shield that hides the steering tube.
    hull(coat, np.linspace(.36, .60, 10), [(.36, .02, .30, .84, 2.4, 2.4), (.42, .05, .30, .86, 2.4, 2.4), (.50, .055, .36, .84, 2.4, 2.4), (.555, .035, .50, .78, 2, 2), (.60, .008, .60, .70, 2, 2)], n=24)
    badge(trim, star(.030), (.588, 0, .665), (1, 0, .12), .004, "steel", CHROME)
    # The floor he puts his feet on.
    solid(coat, [(.47, .205), (.50, .250), (.42, .262), (-.14, .262), (-.20, .30), (-.22, .205)], -.185, .185, .018)
    for y in np.linspace(-.145, .145, 6):
        trim.pipe([(.40, y, .264), (-.12, y, .264)], .006, "rubber", INK, 6)
    # The round behind: one smooth body and two cheeks.
    tail = [(-.98, .02, .44, .52, 2, 2), (-.95, .075, .38, .60, 2.2, 2.2), (-.80, .135, .32, .70, 2.6, 2.6), (-.55, .150, .30, .745, 3, 3), (-.30, .135, .28, .735, 3, 3), (-.16, .105, .25, .68, 3, 3), (-.10, .070, .25, .56, 2.6, 2.6), (-.085, .02, .28, .44, 2, 2)]
    hull(coat, np.linspace(-.98, -.085, 30), tail, n=36)
    for s in (-1, 1):
        xs = np.linspace(-.97, -.24, 24)
        hull(coat, xs, [(-.97, .02, .40, .46, 2, 2), (-.90, .062, .33, .53, 2.2, 2.4), (-.72, .098, .27, .60, 2.4, 2.8), (-.54, .108, .255, .62, 2.4, 2.8), (-.38, .088, .27, .59, 2.3, 2.6), (-.28, .050, .33, .52, 2, 2.2), (-.24, .012, .40, .45, 2, 2)], n=30, lift=lambda x, s=s: (s * .125, 0))
        trim.pipe(cr([(-.90, s * .205, .43), (-.70, s * .234, .455), (-.50, s * .236, .455), (-.33, s * .198, .435)], 16), .008, "steel", CHROME, 8)
        for k in range(4):
            solid(trim, [(-.80 + .045 * k, .335), (-.79 + .045 * k, .385), (-.775 + .045 * k, .385), (-.785 + .045 * k, .335)], *sorted((s * .218, s * .232)), .003, "rubber", INK)
        dome(trim, (.52, s * .165, .56), (.018, .024, .030), "glow", "#ff9a1c", seg=14, rows=8)
        dome(trim, (-.945, s * .115, .50), (.020, .024, .030), "glow", "#ff9a1c", seg=14, rows=8)
    solid(trim, [(-.045, .525), (-.045, .585), (.045, .585), (.045, .525)], -.985, -.955, .012, "glow", "#ff2a1c", axis="x")
    # The saddle, stitched, long enough for two.
    xs = np.linspace(-.80, -.06, 26)
    hull(trim, xs, [(-.80, .05, .765, .82, 2.4, 3), (-.74, .115, .735, .855, 2.8, 3), (-.52, .135, .730, .845, 3, 3), (-.44, .130, .730, .815, 3, 3), (-.30, .130, .725, .800, 3, 3), (-.14, .095, .715, .800, 3, 3), (-.06, .03, .73, .77, 2.2, 2.4)], "fabric", "#8a4a26", 30)
    for x in np.linspace(-.72, -.14, 10):
        w = lerp([x], [(-.80, .05, .82), (-.74, .115, .855), (-.52, .135, .845), (-.44, .130, .815), (-.30, .130, .80), (-.14, .095, .80), (-.06, .03, .77)])[0]
        trim.pipe([(x, y, w[1] + .002 - .025 * abs(y / w[0]) ** 3) for y in np.linspace(-w[0] * .82, w[0] * .82, 7)], .004, "gloss", CREAM, 6)
    # Engine, one arm to the back wheel, exhaust, stand.
    solid(trim, [(-.30, .20), (-.30, .32), (-.62, .28), (-.68, .20), (-.60, .15), (-.42, .14)], .055, .115, .018, "steel", STEEL)
    limb(trim, [(-.36, .10, .17), (-.50, .15, .12), (-.66, .17, .13)], [.018, .022, .030], "steel", CHROME, 14, 12)
    limb(trim, [(-.62, .17, .13), (-.90, .175, .19)], [.042, .046], "steel", CHROME, 20, 6)
    limb(trim, [(-.895, .175, .189), (-.925, .176, .196)], [.030, .026], "rubber", INK, 14)
    # A rack with the bubble machine: a wheel full of rings that dips in a trough.
    for s in (-1, 1):
        trim.pipe(cr([(-.78, s * .10, .74), (-.92, s * .12, .80), (-1.00, s * .11, .82)], 10), .008, "steel", CHROME, 8)
        trim.pipe([(-.98, s * .11, .82), (-.93, s * .08, .56)], .007, "steel", CHROME, 8)
    trim.pipe([(-1.00, -.11, .82), (-1.00, .11, .82)], .008, "steel", CHROME, 8)
    solid(trim, [(-.99, .83), (-1.00, .955), (-.80, .955), (-.81, .83)], -.115, .115, .022, "gloss", "#ff7fb0")
    solid(trim, [(-.965, .945), (-.965, .962), (-.835, .962), (-.835, .945)], -.09, .09, .005, "gloss", "#7fe3ff")
    q = r.part("Bellen", at=(-.90, 0, 1.045), move="spin", axis=(0, 1, 0), amount=1.2, rate=2.4)
    o = Part()
    for k in range(8):
        a = 2 * PI * k / 8
        c = np.array([.078 * math.cos(a), .078 * math.sin(a), 0])
        o.pipe([c + [.024 * math.cos(t), .024 * math.sin(t), 0] for t in np.linspace(0, 2 * PI, 17)[:-1]], .0050, "gloss", ("#ffd23f", "#ff5f8f", "#4ecdc4", "#7b6cf6")[k % 4], 7, loop=True)
        o.cyl((0, 0, 0), c * .70, .005, "gloss", WHITE_, 6)
    o.cyl((0, 0, -.016), (0, 0, .016), .020, "gloss", WHITE_, 14)
    q.put(o, ((-.90, 0, 1.045),), R=AX)
    for s in (-1, 1):
        solid(trim, [(-.915, .95), (-.908, 1.055), (-.892, 1.055), (-.885, .95)], *sorted((s * .022, s * .032)), .003, "gloss", WHITE_)
    # What steers: one leg, the wheel guard, the head with the lamp in it.
    H = (.455, .86)
    p = fork(r, "Vork", H, (F, R0), .001, .05, .020, SILVER, SILVER)
    limb(p, [(.565, .050, .52), (.60, .085, .40), (.635, .085, R0)], [.024, .026, .030], "gloss", SILVER, 16, 12)
    tilt = math.atan2(F - H[0], H[1] - R0)
    ax = (-math.sin(tilt), 0, math.cos(tilt))
    g = r.part("Spat", at=(H[0], 0, H[1]), coat=True, move="steer", axis=ax, amount=1.)
    mudguard(g, (F, 0, R0 + .012), .262, .185, 2, 172, crown=.55)
    hull(g, np.linspace(.335, .555, 14), [(.335, .035, .895, .935, 2, 2), (.37, .072, .875, .985, 2.4, 2.6), (.44, .095, .865, 1.02, 2.4, 2.8), (.51, .082, .875, 1.015, 2.2, 2.4), (.555, .060, .905, .995, 2, 2)], n=30)
    lamp(p, (.555, 0, .950), (1, 0, -.05), .062, "#fff6d8", CHROME)
    hands = bars(p, .425, .965, .335, .055, .170, .014, CHROME, "#8a4a26", .115)
    gauge(p, (.400, 0, 1.012), (-.72, 0, .70), .040, .2, "#eafff8")
    for s in (-1, 1):
        mirror(p, (.40, s * .20, 1.02), (.415, s * .305, 1.165), .055, .055, CHROME)
    p.box(F + .02, F + .16, -.008, .008, R0 + .262, R0 + .272, "steel", CHROME, .003)
    pane_ = r.part("Ruit", at=(H[0], 0, H[1]), move="steer", axis=ax, amount=1., clear=True)
    G = np.array([[(.520 - .10 * v - .06 * abs(u) ** 2, u * (.135 + .02 * math.sin(v * PI) - .045 * v ** 3), 1.005 + .20 * v - .035 * v * u * u) for u in np.linspace(-1, 1, 11)] for v in np.linspace(0, 1, 8)])
    pane_.sheet(G, "glass", "#bfe6f2", two=True)
    q = Part()
    tyre(q, R0, .095, .125, "road", wall="#ffffff")
    rim(q, .125, .075, "moon", CREAM, SILVER)
    r.wheels(q, [(F, 0, R0), None, (B, 0, R0), None], "Wiel")
    r.seat(-.27, 0, .795, 2, True)
    r.grasp("Bars", .260, 0, 1.020, .300, 20, .26, .10, .262, .8)
    r.guest(-.60, 0, .84, 2, "Behind")
    r.dog(.18, 0, .265)


def Bakfiets(r):
    """A cargo bike: a wooden box in front with a bench for whoever comes along, and the biggest bell in town."""
    F, B, R0 = .92, -.80, .28
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    PLY = "#d9a866"
    t = .018
    # The box: four sloping boards with a round-cut top, open above.
    def side(s):
        pts = [(-.12, .26), (-.20, .70), (-.05, .735), (.30, .70), (.62, .60), (.74, .54), (.66, .26)]
        return pts
    for s in (-1, 1):
        def flare(P, s=s):
            Q = P.copy()
            Q[:, 1] += s * .10 * np.clip((P[:, 2] - .26) / .45, 0, 1.2)
            return Q
        solid(coat, side(s), *sorted((s * .235, s * (.235 + t))), .006, shape=flare)
        solid(trim, [(x * .985 + .004, z * .985 + .006) for x, z in side(s)], *sorted((s * .2325, s * .2350)), .001, "wood", PLY, shape=flare)
        e = cr([(-.20, 0, .70), (-.05, 0, .735), (.30, 0, .70), (.62, 0, .60), (.74, 0, .54)], 24)
        e[:, 1] = s * (.244 + .10 * np.clip((e[:, 2] - .26) / .45, 0, 1.2))
        trim.pipe(e, .012, "wood", "#b67c3c", 8)
    solid(coat, [(-.235, .26), (-.335, .70), (.335, .70), (.235, .26)], -.128, -.110, .006, shape=lambda P: np.column_stack([P[:, 0] - .08 * (P[:, 2] - .26) / .44, P[:, 1], P[:, 2]]), axis="x")
    solid(coat, [(-.235, .26), (-.298, .54), (.298, .54), (.235, .26)], .655, .673, .006, shape=lambda P: np.column_stack([P[:, 0] + .08 * (P[:, 2] - .26) / .28, P[:, 1], P[:, 2]]), axis="x")
    trim.box(-.12, .67, -.236, .236, .250, .268, "wood", PLY, .003)
    for x in np.linspace(-.02, .58, 6):
        trim.box(x - .002, x + .002, -.23, .23, .2675, .2695, "rubber", "#8a6334", 0)
    # The bench with cushions for two, belts, and a rug.
    solid(trim, [(-.13, .27), (-.13, .42), (.10, .42), (.10, .27)], -.232, .232, .006, "wood", PLY)
    for y in (-.125, .125):
        pad(trim, -.115, .115, y - .112, y + .112, .42, .475, .022, "fabric", "#ffd23f")
        pad(trim, -.155, -.105, y - .118, y + .118, .48, .68, .022, "fabric", "#ffd23f", shape=lambda P: np.column_stack([P[:, 0] - .15 * (P[:, 2] - .48), P[:, 1], P[:, 2]]))
        dome(trim, (.02, y, .474), (.018, .018, .006), "gloss", RED, seg=12, rows=6)
    # Sunflower on both sides, and lights all along the rim.
    for s in (-1, 1):
        w = np.array([0, s * 1., -.22])
        c = np.array([.24, s * .318, .485])
        for k in range(12):
            a = 2 * PI * k / 12
            badge(trim, np.array([(.030 + .056 * u, .022 * math.sin(PI * u) * v) for u, v in ((0, 1), (.3, 1), (.6, 1), (.85, 1), (1, 0), (.85, -1), (.6, -1), (.3, -1), (0, -1))]) @ np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]]), c, w, .004, "gloss", "#ffffff")
        badge(trim, circle(0, 0, .036, 20), c, w, .009, "gloss", SUN)
        for k, x in enumerate(np.linspace(-.17, .72, 11)):
            z = float(lerp([x], [(-.20, .70), (-.05, .735), (.30, .70), (.62, .60), (.74, .54)])[0][0])
            y = s * (.262 + .10 * min(1.2, (z - .26) / .45))
            trim.ball((x, y, z - .012), .013, "glow", ("#ffd23f", "#ff6b6b", "#5fd4ff", "#8fe36b")[k % 4], 10, 6)
    # Frame: a low long tube under the box, up to the saddle.
    fr = dict(mat="gloss", col="#2b2e32", seg=14)
    trim.pipe(cr([(.70, 0, .50), (.66, 0, .30), (.50, 0, .225), (-.10, 0, .225), (-.34, 0, .27)], 24), .024, **fr)
    trim.pipe(cr([(-.34, 0, .27), (-.42, 0, .50), (-.50, 0, .74)], 10), .020, **fr)
    trim.pipe(cr([(-.14, 0, .30), (-.24, 0, .50), (-.27, 0, .72), (-.285, 0, .86)], 14), .022, **fr)
    trim.pipe([(-.26, 0, .58), (-.45, 0, .60)], .016, **fr)
    for s in (-1, 1):
        trim.pipe([(-.35, s * .030, .27), (B, s * .062, R0)], .011, **fr)
        trim.pipe([(-.47, s * .020, .66), (B, s * .062, R0)], .009, **fr)
        trim.pipe([(-.10, s * .02, .235), (.10, s * .19, .25)], .010, **fr)
        trim.pipe([(-.62, s * .10, .625), (-1.05, s * .10, .625)], .008, **fr)
        trim.pipe([(-1.0, s * .10, .625), (B, s * .062, R0)], .007, **fr)
        trim.pipe([(.28, s * .08, .24), (.24, s * .20, .02 + .02)], .010, "steel", SILVER, 8) if False else None
    for x in np.linspace(-.64, -1.03, 6):
        trim.pipe([(x, -.10, .625), (x, .10, .625)], .006, **{**fr, "seg": 8})
    mudguard(trim, (B, 0, R0), .318, .085, 20, 195, "gloss", "#2b2e32", .004)
    mudguard(trim, (F, 0, R0), .312, .085, 20, 165, "gloss", "#2b2e32", .004)
    glowdot(trim, (-1.115, 0, .47), (-1, 0, .15), .026, "#ff2a1c")
    saddle(trim, -.52, .800)
    trim.cyl((-.495, 0, .72), (-.515, 0, .775), .014, "steel", CHROME, 12)
    # The chain and its cover; pedals.
    solid(trim, [(-.42, .19), (-.44, .27), (-.38, .35), (-.60, .325), (-.86, .305), (-.86, .255), (-.60, .225)], .052, .064, .008, "gloss", SUN)
    crank(r, "Trappers", -.36, .27, .115, .16, geared=1.5)
    # The handlebar and the rod that takes the steering to the front wheel.
    H = (-.29, .84)
    p = r.part("Stang", at=(H[0], 0, H[1]), move="steer", axis=(-.10, 0, .995), amount=1.)
    p.cyl((-.285, 0, .82), (-.300, 0, 1.00), .014, "steel", CHROME, 14)
    bars(p, -.30, 1.005, .275, .040, .150, .012, CHROME, "#8a4a26", .11)
    gold = Part()
    gold.lathe([(.002, .058), (.022, .055), (.046, .040), (.060, .016), (.070, -.006), (.076, -.014), (.070, -.016), (.054, .012), (.002, .046)], "steel", GOLD, 32)
    gold.ball((0, 0, .062), .010, "steel", GOLD, 12, 8)
    p.put(gold, ((-.235, 0, 1.055),))
    p.cyl((-.29, 0, 1.01), (-.235, 0, 1.045), .008, "steel", CHROME, 8)
    k = r.part("Klepel", at=(-.235, 0, 1.095), move="act", axis=(1, 0, 0), amount=.9, rate=9.)
    k.pipe([(-.235, 0, 1.095), (-.235, .075, 1.09), (-.235, .095, 1.055)], .005, "steel", CHROME, 8)
    k.ball((-.235, .093, 1.050), .012, "gloss", RED, 12, 8)
    f = r.part("Voor", at=(.71, 0, .52), move="steer", axis=(-.40, 0, .917), amount=1.)
    for s in (-1, 1):
        f.pipe(cr([(.715, s * .040, .50), (.80, s * .052, .42), (F, s * .055, R0)], 8), .013, **fr)
    f.cyl((.735, -.05, .485), (.735, .05, .485), .020, "gloss", "#2b2e32", 14)
    f.cyl((F, -.07, R0), (F, .07, R0), .007, "steel", CHROME, 10)
    lamp(trim, (.775, 0, .515), (1, 0, -.08), .048, "#fff6d8", CHROME, shell="#2b2e32")
    trim.pipe([(.70, 0, .47), (.75, 0, .515)], .010, **{**fr, "seg": 8})
    # A pennant on a bendy stick behind.
    trim.pipe(cr([(-1.03, -.10, .62), (-1.05, -.10, 1.1), (-1.12, -.10, 1.60)], 14), .005, "gloss", WHITE_, 6)
    flag(trim, (-1.115, -.10, 1.59), .34, .20, pattern=lambda u, v: "#ff7a1a" if u + v * .2 < .55 else SUN)
    beads = ("#ffd23f", "#ff5f8f", "#4ecdc4", "#7b6cf6", "#ff8a1f", "#8fe36b")
    r.wheels(bike_wheel(R0, .042, "#e9dcc0", beads=beads * 2), [(F, 0, R0), None, (B, 0, R0), None], "Wiel")
    r.seat(-.53, 0, .800, 0, True)
    r.grasp("Bars", -.44, 0, 1.045, .245, 8, .16, .13, .27, .8)
    r.guest(.02, -.125, .475, 12)
    r.dog(.42, .02, .27)


def Tandem(r):
    """A bicycle for two, with flowers in front and tassels that wave."""
    F, B, R0 = .90, -.90, .34
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    pipe = lambda pts, w=.019, p=coat: p.pipe(cr(pts, 10) if len(pts) > 2 else pts, w, "gloss", WHITE, 16)
    A, C, D, E_ = (.36, .30), (-.44, .30), (.24, .79), (-.56, .79)          # two bottom brackets, two saddle posts
    pipe([(.60, 0, .86), (.64, 0, .70)], .026)
    pipe([(.605, 0, .83), (D[0] + .01, 0, .745)])
    pipe([(.635, 0, .72), (A[0], 0, A[1])], .022)
    pipe([(D[0] + .005, 0, .77), (A[0], 0, A[1])])
    pipe([(D[0] + .01, 0, .73), (E_[0] + .015, 0, .73)])
    pipe([(D[0] + .035, 0, .62), (C[0], 0, C[1])])
    pipe([(A[0], 0, A[1]), (C[0], 0, C[1])], .022)
    pipe([(E_[0] + .005, 0, .77), (C[0], 0, C[1])])
    for s in (-1, 1):
        pipe([(C[0], s * .032, C[1]), (B, s * .062, R0)], .010)
        pipe([(E_[0] + .02, s * .018, .73), (B, s * .062, R0)], .009)
    for x, z in (A, C):
        coat.cyl((x, -.045, z), (x, .045, z), .028, "gloss", WHITE, 18)
    # White bands and rings on the frame.
    for a, b in (((.605, 0, .83), (.25, 0, .745)), ((.25, 0, .73), (-.545, 0, .73))):
        a, b = np.array(a), np.array(b)
        for t in (.12, .16, .84, .88):
            c = a + (b - a) * t
            d = (b - a) / np.linalg.norm(b - a)
            trim.cyl(c - d * .008, c + d * .008, .0205, "gloss", WHITE_, 16)
    # Saddles on their posts, bars for the one behind.
    for x, z, c in ((D[0], .84, "#8a4a26"), (E_[0], .84, "#8a4a26")):
        trim.cyl((x + .005, 0, .76), (x - .010, 0, z - .03), .013, "steel", CHROME, 12)
        saddle(trim, x - .015, z, col=c)
    trim.pipe(cr([(D[0] - .005, 0, .80), (D[0] - .06, 0, .88), (D[0] - .05, 0, .99)], 8), .012, "steel", CHROME, 10)
    bars(trim, D[0] - .05, .995, .245, .035, .13, .011, CHROME, "#8a4a26", .10, lever=False)
    # Pedals for two, joined by a chain.
    crank(r, "TrapVoor", A[0], A[1], .120, .15, geared=1.5, ringcol=SUN)
    crank(r, "TrapAchter", C[0], C[1], .120, .15, geared=1.5, ringcol=SUN, phase=.6)
    for (x0, z0, r0), (x1, z1, r1), y in (((A[0], A[1], .076), (C[0], C[1], .076), .046), ((C[0], C[1], .076), (B, R0, .036), .054)):
        trim.pipe([(x0, y, z0 + r0), (x1, y, z1 + r1)], .0042, "steel", "#5b6066", 5)
        trim.pipe([(x0, y, z0 - r0), (x1, y, z1 - r1)], .0042, "steel", "#5b6066", 5)
    for x, a0, a1, on in ((B, 15, 195, trim),):
        mudguard(on, (x, 0, R0), .368, .066, a0, a1, "gloss", CREAM, .003)
        for s in (-1, 1):
            on.pipe([(x, s * .05, R0), (x - .28, s * .030, R0 + .235)], .003, "steel", CHROME, 5)
    glowdot(trim, (-1.235, 0, .52), (-1, 0, .2), .026, "#ff2a1c")
    # A luggage rack with a hamper on it.
    for s in (-1, 1):
        trim.pipe([(-.62, s * .07, .745), (-1.12, s * .07, .745)], .006, "steel", CHROME, 8)
        trim.pipe([(-1.06, s * .07, .745), (B, s * .065, R0)], .005, "steel", CHROME, 6)
    for x in np.linspace(-.70, -1.10, 5):
        trim.pipe([(x, -.07, .745), (x, .07, .745)], .005, "steel", CHROME, 6)
    wick = lambda c, h: "#c08a4a" if (int(c[2] * 60) + int((c[0] + c[1]) * 40)) % 2 else "#a8733a"
    rows = [np.column_stack([rrect(-1.10, -.76, -.13, .13, .05, 6)[:, 0] * 1. + (rrect(-1.10, -.76, -.13, .13, .05, 6)[:, 0] + .93) * .10 * u, rrect(-1.10, -.76, -.13, .13, .05, 6)[:, 1] * (1 + .10 * u), np.full(28, .755 + .19 * u)]) for u in np.linspace(0, 1, 13)]
    skin(trim, rows, "fabric", "#c08a4a", True, lambda c: wick(c, 0))
    pad(trim, -1.12, -.74, -.145, .145, .940, .975, .014, "fabric", "#b67c3c")
    for x in (-1.02, -.84):
        trim.pipe([(x, -.150, .86), (x, -.150, .975), (x, .150, .975), (x, .150, .86)], .009, "fabric", "#6b3a1c", 6)
    # What steers: fork, bars, lamp, and a basket full of flowers.
    p = fork(r, "Vork", (.592, .90), (F, R0), .048, .06, .0115, CHROME, "#e2e6ea")
    p.cyl((.590, 0, .86), (.575, 0, 1.00), .012, "steel", CHROME, 12)
    bars(p, .565, 1.005, .270, .045, .150, .012, CHROME, "#8a4a26", .105)
    mudguard(p, (F, 0, R0), .368, .066, 5, 150, "gloss", CREAM, .003)
    lamp(p, (.735, 0, .72), (1, 0, -.10), .045, "#fff6d8", CHROME, shell=CHROME)
    base = np.array([.70, 0, .84])
    rr = lambda u: rrect(-.085 - .015 * u, .085 + .015 * u, -.135 - .02 * u, .135 + .02 * u, .045, 6)
    rows = [np.column_stack([base[0] + rr(u)[:, 0], rr(u)[:, 1], np.full(28, base[2] + .15 * u)]) for u in np.linspace(0, 1, 11)]
    skin(p, rows, "fabric", "#c08a4a", True, lambda c: wick(c, 0))
    rng = np.random.default_rng(8)
    green = [(rng.uniform(-.075, .075), rng.uniform(-.125, .125)) for _ in range(26)]
    for x, y in green:
        dome(p, (base[0] + x, y, base[2] + .150), (.030, .030, .022), "gloss", ("#4c9a3f", "#5fb04a", "#3d8436")[int(abs(x * 900)) % 3], seg=10, rows=6)
    for k in range(22):
        x, y = rng.uniform(-.075, .075), rng.uniform(-.13, .13)
        z = base[2] + .185 + rng.uniform(0, .045)
        c = ("#ff5f8f", "#ffd23f", "#ffffff", "#b388eb", "#ff8a1f")[k % 5]
        p.cyl((base[0] + x * .8, y * .85, base[2] + .13), (base[0] + x, y, z), .003, "gloss", "#4c9a3f", 5)
        for j in range(6):
            a = 2 * PI * j / 6
            dome(p, (base[0] + x + .016 * math.cos(a), y + .016 * math.sin(a), z), (.011, .011, .005), "gloss", c, seg=8, rows=5)
        dome(p, (base[0] + x, y, z + .003), (.008, .008, .006), "gloss", SUN if c != "#ffd23f" else "#8a4a26", seg=8, rows=5)
    # Tassels on both ends of the bars.
    for s in (-1, 1):
        for k, c in enumerate(("#ff5f8f", "#ffffff", "#ffd23f", "#4ecdc4")):
            a = (.412, s * .272, 1.050)
            G = np.array([[(a[0] - .19 * u, a[1] + s * .012 * u + .006 * (k - 1.5) + (v - .5) * .010, a[2] - .16 * u * u - .004 * k) for v in (0, 1)] for u in np.linspace(0, 1, 9)])
            Cc = np.array([[np.append(rgb(c)[:3], 1 - .9 * u)] for u in np.linspace(0, 1, 8)])
            p.sheet(G, "cloth", Cc, two=True)
    p.lathe([(.002, .028), (.020, .022), (.028, .004), (.024, 0)], "steel", CHROME, 20, at=(.50, -.13, 1.035))
    r.wheels(bike_wheel(R0, .040, "#e9dcc0"), [(F, 0, R0), None, (B, 0, R0), None], "Wiel")
    r.seat(D[0] - .03, 0, .840, 0, True)
    r.grasp("Bars", .425, 0, 1.050, .245, 6, .13, .12, .30, .8)
    r.guest(E_[0] - .03, 0, .840, 2, "Sits")
    r.dog(-.93, 0, .975, 0, "Seat")


def Rolschaatsen(r):
    """High boots on four wheels each, with lights in the wheels."""
    for s in (-1, 1):
        y = s * .125
        # Each boot on its own: they push off in turn (wagen::StrideOf).
        coat = r.part("Schoen" + "LR"[s > 0], at=(0, y, 0), move="skate", amount=s, coat=True)
        trim = r.part("Veters" + "LR"[s > 0], at=(0, y, 0), move="skate", amount=s)
        # The boot: from the sole up round the ankle.
        rows = []
        for z, x0, x1, w in ((.092, -.105, .150, .040), (.105, -.112, .160, .046), (.125, -.114, .160, .048), (.150, -.112, .148, .046), (.175, -.108, .105, .043), (.200, -.102, .055, .041), (.235, -.098, .022, .041), (.290, -.098, .018, .045), (.335, -.102, .022, .049), (.345, -.100, .020, .046)):
            o = oval((x1 - x0) / 2, w, 2.3, 32)
            rows.append(np.column_stack([o[:, 0] + (x0 + x1) / 2, o[:, 1] + y, np.full(32, z) + (.012 * (o[:, 0] / ((x1 - x0) / 2)) if z > .3 else 0)]))
        skin(coat, rows)
        # Fur or wool round the top, sole, toe stop, laces, a star.
        a = np.linspace(0, 2 * PI, 33)[:-1]
        trim.pipe([(-.040 + .064 * math.cos(t), y + .050 * math.sin(t), .345 + .010 * math.cos(t)) for t in a], .014, "fabric", WHITE_, 10, loop=True)
        o = oval(.140, .050, 2.5, 36)
        solid(trim, [(px + .024, py + y) for px, py in o], .078, .094, .005, "gloss", WHITE_, axis="z")
        solid(trim, [(-.12, .066), (-.12, .080), (.15, .080), (.15, .066)], y - .030, y + .030, .005, "steel", SILVER)
        for k in range(6):
            u = k / 5
            x, z = .098 - .072 * u, .172 + .125 * u ** 1.1
            for q in (-1, 1):
                trim.pipe([(x + .004, y + q * .022, z), (x + .008 - .008 * u, y - q * .022, z + .020)], .0035, "gloss", WHITE_, 6)
        for q, d in ((-1, .020), (1, .020)):
            trim.pipe(cr([(.026, y, .318), (.040, y + q * .030, .328), (.034, y + q * .040, .305), (.026, y + q * .006, .312)], 12), .0032, "gloss", WHITE_, 6)
        badge(trim, star(.026), (-.040, y + s * .0425, .255), (0, s, 0), .004, "gloss", SUN)
        for q in (-1, 1):
            trim.pipe([(-.10, y + q * .047, .125), (.05, y + q * .052, .128), (.145, y + q * .026, .130)], .004, "gloss", WHITE_, 6)
        solid(trim, [(.150, .050), (.140, .082), (.172, .080), (.178, .056)], y - .018, y + .018, .008, "rubber", RED)
        for x in (.090, -.075):
            solid(trim, [(x - .018, .072), (x + .018, .072), (x + .008, .040), (x - .008, .040)], y - .026, y + .026, .005, "steel", STEEL)
            trim.cyl((x, y - .058, .040), (x, y + .058, .040), .005, "steel", CHROME, 8)
    q = Part()
    for k in (-1, 1):
        o = Part()
        o.lathe([(.012, -.017), (.032, -.018), (.040, -.010), (.040, .010), (.032, .018), (.012, .017), (.012, -.017)], "gloss", "#7fe3ff", 24)
        o.lathe([(.022, .0185), (.030, .0185)][::-1], "glow", "#ff5fd0", 24)
        o.lathe([(.022, -.0185), (.030, -.0185)], "glow", "#ff5fd0", 24)
        o.lathe([(.002, .020), (.011, .019), (.012, .012)][::-1], "steel", CHROME, 12)
        for j in range(3):
            t = 2 * PI * j / 3
            o.cyl((.021 * math.cos(t), .021 * math.sin(t), -.0192), (.021 * math.cos(t), .021 * math.sin(t), .0192), .005, "glow", "#fff36b", 8)
        q.put(o, ((0, k * .040, 0),), R=AX)
    # On the front and rear axle of its own boot; the numbers of the wheels are those of a car.
    w = Part()
    w.put(q, ((0, 0, 0),))
    r.wheels(q, [(.090, -.125, .040), None, (-.075, -.125, .040), None], "WielL")
    r.wheels(w, [None, (.090, .125, .040), None, (-.075, .125, .040)], "WielR")
    r.info["WielL"]["on"], r.info["WielR"]["on"] = "SchoenL", "SchoenR"
    r.seat(0, 0, .094, 0, False, True, 0.)
    r.dog(-.04, .42, .0)                                # beside him, and it runs


def Ballonquad(r):
    """A quad on four beach balls: it bounces over everything and floats."""
    X, Y, R0 = .81, .73, .48
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    DARK = "#262a30"
    # The body: a nose, a tank to grip with the knees, a tail.
    hull(coat, np.linspace(-.02, .98, 26), [(-.02, .10, .74, .94, 2.6, 2.6), (.10, .15, .72, 1.02, 2.8, 2.8), (.30, .19, .70, 1.05, 2.8, 2.8), (.50, .24, .66, 1.02, 2.8, 2.8), (.72, .27, .60, .92, 3, 3), (.90, .22, .58, .80, 2.8, 2.8), (.98, .06, .64, .72, 2, 2)], n=36)
    hull(coat, np.linspace(-1.05, -.36, 18), [(-1.05, .10, .82, .90, 2.4, 2.4), (-.98, .22, .74, .93, 3, 3), (-.70, .26, .66, .90, 3.4, 3), (-.45, .22, .62, .86, 3.4, 3), (-.36, .12, .66, .82, 3, 3)], n=32)
    # Wide wings over the wheels.
    for sx in (-1, 1):
        for s in (-1, 1):
            def wrap(u, v):
                a = math.radians(28 + 124 * u)
                rr = .60
                x, z = X * sx + rr * math.cos(a) * 1.06, R0 + rr * math.sin(a) * .98
                y = s * (.26 + .66 * v)
                drop = .05 * v ** 3 + .015 * (2 * u - 1) ** 4
                return x, y, z - drop
            G = np.array([[wrap(u, v) for v in np.linspace(0, 1, 9)] for u in np.linspace(0, 1, 17)])
            top = np.array(G)
            low = top - [0, 0, .016]
            rows = [np.concatenate([top[i], low[i][::-1]]) for i in range(17)]
            skin(coat, rows, hard=50)
            trim.pipe(np.concatenate([top[0], top[:, -1][1:-1], top[-1][::-1]]) - [0, 0, .008], .014, "rubber", DARK, 8)
    # The saddle for two.
    hull(trim, np.linspace(-.98, .06, 26), [(-.98, .12, .90, .98, 2.6, 3), (-.90, .20, .88, 1.05, 3, 3), (-.62, .21, .86, 1.04, 3, 3), (-.48, .19, .85, .985, 3, 3), (-.25, .175, .82, .965, 3, 3), (-.05, .13, .84, .975, 3, 3), (.06, .05, .92, .97, 2.4, 2.4)], "fabric", DARK, 30)
    for s in (-1, 1):
        trim.pipe(cr([(-.90, s * .185, .985), (-.62, s * .197, .975), (-.30, s * .168, .905), (-.05, s * .125, .915)], 16), .007, "gloss", WHITE_, 6)
    # Frame, bull bar, racks, steps.
    fr = dict(mat="gloss", col="#3a3f45", seg=12)
    for s in (-1, 1):
        trim.pipe(cr([(.98, s * .16, .60), (.70, s * .20, .44), (0, s * .22, .40), (-.70, s * .20, .44), (-.98, s * .16, .62)], 24), .024, **fr)
        trim.pipe([(.40, s * .20, .42), (.42, s * .16, .72)], .018, **fr)
        trim.pipe([(-.42, s * .20, .42), (-.44, s * .15, .70)], .018, **fr)
        solid(trim, [(-.32, .385), (-.32, .415), (.36, .415), (.36, .385)], *sorted((s * .24, s * .50)), .010, "rubber", DARK)
        for x in np.linspace(-.27, .31, 8):
            trim.box(x - .012, x + .012, *sorted((s * .26, s * .48)), .414, .424, "steel", STEEL, .003)
        trim.pipe(cr([(1.00, s * .30, .56), (1.14, s * .30, .64), (1.16, s * .27, .84), (1.02, s * .25, .92)], 14), .020, "steel", CHROME, 12)
        lamp(trim, (.965, s * .155, .755), (1, 0, -.03), .070, "#fff6d8", CHROME, shell=DARK)
        glowdot(trim, (-1.035, s * .155, .845), (-1, 0, .05), .036, "#ff2a1c")
        for sx in (-1, 1):
            # Arms to the wheels, with a fat yellow spring on each.
            c = X * sx
            for z, d in ((.42, .10), (.56, .06)):
                trim.pipe([(c + d, s * .20, z), (c, s * .47, R0 - .02 + (z - .48) * .4)], .015, **fr)
                trim.pipe([(c - d, s * .20, z), (c, s * .47, R0 - .02 + (z - .48) * .4)], .015, **fr)
            coil(trim, (c - .02 * sx, s * .205, .72), (c, s * .40, .49), .038, .0085, 6, "gloss", SUN)
            trim.cyl((c - .02 * sx, s * .20, .73), (c, s * .41, .485), .015, "steel", CHROME, 10)
            trim.cyl((c, s * .42, R0), (c, s * .56, R0), .045, "steel", STEEL, 16)
    trim.pipe([(1.16, -.27, .84), (1.16, .27, .84)], .018, "steel", CHROME, 10)
    trim.pipe([(1.14, -.30, .64), (1.14, .30, .64)], .018, "steel", CHROME, 10)
    for z in (.70, .77):
        trim.pipe([(1.155, -.285, z), (1.155, .285, z)], .009, "steel", CHROME, 8)
    for x0, x1, z in ((.60, .92, 1.08), (-1.18, -.98, 1.06)):
        for y in np.linspace(-.26, .26, 6):
            trim.pipe([(x0, y, z), (x1, y, z)], .009, "steel", CHROME, 8)
        for x in (x0, x1):
            trim.pipe([(x, -.28, z), (x, .28, z)], .012, "steel", CHROME, 8)
    for s in (-1, 1):
        trim.pipe([(.62, s * .24, 1.08), (.58, s * .22, .98)], .010, "steel", CHROME, 8)
        trim.pipe([(.90, s * .24, 1.08), (.86, s * .20, .84)], .010, "steel", CHROME, 8)
        trim.pipe([(-1.16, s * .24, 1.06), (-1.00, s * .18, .86)], .010, "steel", CHROME, 8)
    # Exhaust and a number.
    limb(trim, [(-.55, .235, .60), (-1.08, .245, .70)], [.050, .058], "steel", CHROME, 20, 8)
    limb(trim, [(-1.075, .245, .699), (-1.11, .246, .706)], [.040, .036], "rubber", INK, 16)
    number(trim, "4", (.845, 0, .905), (.62, 0, .78), .085)
    # Handlebars.
    H = (.36, 1.02)
    p = r.part("Stang", at=(H[0], 0, H[1]), move="steer", axis=(-.40, 0, .917), amount=.8)
    p.cyl((.37, 0, 1.00), (.325, 0, 1.12), .022, "steel", CHROME, 14)
    bars(p, .315, 1.130, .345, .050, .135, .015, CHROME, INK, .12)
    solid(p, [(.28, 1.135), (.27, 1.175), (.36, 1.175), (.37, 1.135)], -.105, .105, .014, "gloss", "#ffffff")
    gauge(p, (.292, 0, 1.180), (-.30, 0, .95), .036, .3)
    # A tall whip with a flag, for in the dunes.
    trim.pipe(cr([(-.92, -.30, .82), (-.95, -.30, 1.6), (-1.06, -.30, 2.42)], 16), .006, "gloss", "#ffffff", 6)
    flag(trim, (-1.055, -.30, 2.40), .42, .26, pattern=lambda u, v: ("#ff5f8f", "#ffffff")[int(u * 5) % 2])
    # The beach balls.
    pal = ("#e8332c", "#ffffff", "#ffb800", "#ffffff", "#1f8fe0", "#ffffff", "#36b24a", "#ffffff")
    q = Part()
    m = 64
    prof = np.array([(.17, -.150), (.26, -.215), (.36, -.245), (.44, -.205), (.474, -.12), (.48, 0), (.474, .12), (.44, .205), (.36, .245), (.26, .215), (.17, .150)])
    prof = cr(np.column_stack([prof[:, 0], prof[:, 1], prof[:, 0] * 0]), 27)[:, :2]
    t = np.arange(m) / m * 2 * PI
    rows = [np.stack([rr * np.cos(t), np.full(m, y), rr * np.sin(t)], 1) for rr, y in prof]
    skin(q, rows, "gloss", WHITE_, False, lambda c: pal[int((math.atan2(c[2], c[0]) / 2 / PI * 8) % 8)])
    o = Part()
    o.lathe([(.175, -.155), (.185, -.10), (.185, .13), (.205, .165), (.195, .185), (.165, .190), (.13, .165), (.06, .160), (.045, .20), (.002, .205)], "steel", CHROME, 40)
    o.lathe([(.002, -.14), (.175, -.155)], "steel", STEEL, 40)
    for k in range(6):
        a = 2 * PI * k / 6
        o.cyl((.10 * math.cos(a), .10 * math.sin(a), .155), (.10 * math.cos(a), .10 * math.sin(a), .180), .014, "gloss", RED, 10)
    q.put(o, ((0, 0, 0),), R=AX)
    r.wheels(q, [(X, -Y, R0), (X, Y, R0), (-X, -Y, R0), (-X, Y, R0)], "Wiel")
    r.seat(-.28, 0, .965, 0, True)
    r.grasp("Bars", .185, 0, 1.180, .310, 20, .06, .26, .424, .9)
    r.guest(-.72, 0, 1.04, 2, "Behind")
    r.dog(.76, 0, 1.095)


def Dragster(r):
    """Seven metres of needle with a motor behind his head that shakes the ground, and a parachute to stop."""
    F, B, RF, RB = 2.50, -2.50, .30, .56
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-1.72, .30, .30, .92, 4, 4), (-1.45, .37, .22, .96, 4, 4), (-.90, .38, .16, .98, 4, 4), (-.35, .36, .15, .90, 3.6, 4), (.05, .31, .15, .74, 3.4, 4), (.9, .24, .16, .58, 3, 4), (2.0, .17, .16, .45, 3, 4), (3.0, .13, .15, .33, 2.8, 4), (3.42, .11, .14, .25, 2.6, 3), (3.58, .05, .16, .20, 2, 2)]
    def flames(c):
        x, y, z = c
        wav = .55 + .30 * math.sin(7.5 * z + 2.2) + .26 * math.sin(17 * z + abs(y) * 9)
        k = x - 1.55 + wav * .9
        return None if k < 0 else "#ffd23f" if k < .16 else "#ff8a1f" if k < .42 else "#ff4a2a"
    q = Part()
    edge = carve(q, trim, np.linspace(-1.72, 3.58, 90), T, -1.46, -.18, .245, .30, inner="#22252b", n=44)
    # The lacquer and the flames on it are two pieces of one skin.
    for V, F_, N, U, C in q.mats["gloss"]:
        V = np.asarray(V, float)
        mid = V[F_].mean(1)
        cols = [flames(c) for c in mid]
        on = np.array([c is not None for c in cols])
        coat.add("gloss", V, F_[~on], N[~on], None, rgb(WHITE))
        trim.add("gloss", V, F_[on], N[on], None, np.array([rgb(c) for c in cols if c]))
    trim.pipe(edge + [0, 0, .004], .016, "rubber", INK, 8, loop=True)
    # Name and number.
    for s in (-1, 1):
        number(trim, "1", (.10, s * .318, .47), (0, s, 0), .22, WHITE_, INK)
    # The cage round his head, padded.
    for x, h, w in ((-1.36, 1.46, .22), (-1.10, 1.44, .21)):
        trim.pipe(cr([(x, -.27, .90), (x, -.25, 1.20), (x + .02, -w * .72, h - .04), (x + .02, 0, h), (x + .02, w * .72, h - .04), (x, .25, 1.20), (x, .27, .90)], 30), .022, "gloss", WHITE_, 12)
    for s in (-1, 1):
        trim.pipe(cr([(-1.08, s * .15, 1.40), (-.78, s * .20, 1.24), (-.52, s * .25, .93)], 12), .020, "gloss", WHITE_, 12)
        trim.pipe([(-1.35, s * .15, 1.42), (-1.09, s * .15, 1.405)], .020, "gloss", WHITE_, 12)
        trim.pipe([(-1.36, s * .24, 1.18), (-1.85, s * .20, .80)], .020, "gloss", WHITE_, 12)
        pad(trim, -1.40, -1.06, *sorted((s * .165, s * .235)), 1.12, 1.30, .028, "fabric", RED)
    pad(trim, -1.42, -1.33, -.17, .17, 1.10, 1.36, .035, "fabric", RED)
    seatchair(trim, -1.10, 0, .46, .42, .46, .60, 16, "#22252b", RED, head=False)
    # The motor: a block with two heads, a blower with a belt, an injector hat with three holes.
    solid(trim, [(-.30, .28), (-.30, .56), (-.18, .70), (.18, .70), (.30, .56), (.30, .28), (.14, .16), (-.14, .16)], -2.42, -1.78, .03, "gloss", "#c7281e", axis="x")
    for s in (-1, 1):
        def heads(P, s=s):
            return P
        solid(trim, [(s * .14, .70), (s * .22, .80), (s * .40, .64), (s * .32, .54)], -2.38, -1.82, .022, "steel", SILVER, axis="x")
        solid(trim, [(s * .225, .805), (s * .275, .850), (s * .425, .695), (s * .395, .650)], -2.36, -1.84, .022, "steel", CHROME, axis="x")
        for x in np.linspace(-2.30, -1.90, 4):
            # Straight pipes up and out: here the flames come.
            limb(trim, [(x, s * .36, .58), (x - .02, s * .50, .60), (x - .08, s * .62, .76), (x - .20, s * .70, 1.02)], [.034, .036, .038, .040], "steel", "#d9b48a", 14, 14)
            limb(trim, [(x - .197, s * .698, 1.013), (x - .206, s * .704, 1.032)], [.030, .028], "rubber", INK, 12)
            trim.pipe(cr([(x, s * .33, .77), (x + .02, s * .24, .93), (x + .02, s * .14, .96)], 8), .008, "rubber", "#1f8fe0", 6)
    solid(trim, [(-.15, .72), (-.18, .80), (-.17, 1.02), (.17, 1.02), (.18, .80), (.15, .72)], -2.36, -1.84, .035, "steel", CHROME, axis="x")
    for x in np.linspace(-2.30, -1.90, 9):
        trim.box(x - .008, x + .008, -.178, .178, .82, 1.0, "steel", STEEL, .003)
    o = Part()
    for rr, z in ((.075, .93), (.105, .42)):
        q = Part()
        q.lathe([(.002, 0), (rr, 0), (rr, .075), (.002, .075)], "steel", CHROME, 28)
        trim.put(q, ((-1.80, 0, z),), R=FW)
    trim.box(-1.785, -1.735, -.108, -.098, .42, .93, "rubber", INK, .003)
    trim.box(-1.785, -1.735, .098, .108, .42, .93, "rubber", INK, .003)
    # The hat looks ahead, over the cage.
    solid(trim, [(-2.32, 1.02), (-2.30, 1.18), (-2.16, 1.33), (-1.86, 1.36), (-1.82, 1.14), (-1.92, 1.02)], -.215, .215, .035, "gloss", "#c7281e")
    for y in (-.135, 0, .135):
        q = Part()
        q.lathe([(.058, -.01), (.062, .012), (.050, .010), (.048, -.004), (.002, -.004)], "steel", CHROME, 24)
        q.lathe([(.049, .001), (.002, .001)][::-1], "rubber", "#0c0d0f", 24)
        trim.put(q, ((-1.835, y, 1.25),), R=np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]))
    # The big axle, wheelie bars with their own little wheels.
    trim.cyl((B, -.62, RB), (B, .62, RB), .055, "gloss", INK, 18)
    solid(trim, [(-2.72, .40), (-2.72, .72), (-2.30, .72), (-2.30, .40)], -.17, .17, .05, "gloss", INK)
    for s in (-1, 1):
        trim.pipe([(-2.42, s * .24, .32), (-3.42, s * .20, .13)], .017, "gloss", WHITE_, 10)
        trim.pipe([(-2.60, s * .24, .60), (-3.38, s * .20, .14)], .014, "gloss", WHITE_, 10)
        q = Part()
        q.lathe([(.004, -.02), (.060, -.02), (.075, -.012), (.075, .012), (.060, .02), (.004, .02)], "rubber", SOOT, 24)
        trim.put(q, ((-3.42, s * .20, .078),), R=AX)
        # A second pair of rails to the front, a needle of a front axle.
        trim.pipe([(F, s * .12, RF), (F, s * .56, RF)], .018, "steel", CHROME, 10)
        trim.pipe([(F - .32, s * .13, .30), (F, s * .50, RF)], .010, "steel", CHROME, 8)
        glowdot(trim, (3.39, s * .070, .235), (1, 0, .12), .026, "#fff6d8", "glow")
        glowdot(trim, (-2.735, s * .10, .62), (-1, 0, 0), .036, "#ff2a1c")
        # Struts of the wing.
        trim.pipe([(-2.62, s * .24, .70), (-3.12, s * .34, 1.78)], .018, "steel", CHROME, 10)
        trim.pipe([(-2.30, s * .24, .78), (-2.86, s * .34, 1.72)], .015, "steel", CHROME, 10)
    # The wing: high, three planes.
    from een import aerofoil
    for x, z, c, tw, col in ((-2.78, 1.83, .42, .16, None), (-3.10, 1.94, .26, .42, RED), (-3.30, 2.07, .20, .75, SUN)):
        a = aerofoil(c, .13, -.05, 22)
        P = np.column_stack([x + a[:, 0] * math.cos(tw) + a[:, 1] * math.sin(tw) * 0, z - a[:, 0] * math.sin(tw) + a[:, 1]])
        solid(coat if col is None else trim, P[::-1], -.70, .70, 0, "gloss", col or WHITE)
    for s in (-1, 1):
        solid(trim, [(-2.72, 1.66), (-2.74, 2.00), (-3.10, 2.22), (-3.54, 2.30), (-3.56, 1.92), (-3.20, 1.70)], *sorted((s * .70, s * .722)), .008, "gloss", INK)
        badge(trim, star(.12), (-3.16, s * .724, 1.97), (0, s, 0), .004, "gloss", SUN)
    # The parachutes: two packs, and what comes out of them.
    for s in (-1, 1):
        solid(trim, [(-2.74, .74), (-2.98, .80), (-2.98, .98), (-2.72, .94)], *sorted((s * .03, s * .20)), .03, "fabric", "#ff8a1f" if s < 0 else "#1f8fe0")
        c = r.part("ChuteL" if s < 0 else "ChuteR", at=(-2.98, s * .115, .90), move="grow", axis=(1, 0, 0))
        m = 24
        # Low and to either side: between them he keeps seeing the car and the road.
        o = np.array([-5.1, s * 1.55, 1.12])
        rows = []
        for t in np.linspace(.02, 1.62, 13):
            rr = .76 * math.sin(t)
            xx = -.52 * math.cos(t)
            rows.append([o + [xx, rr * math.cos(a), rr * math.sin(a)] for a in np.arange(m) / m * 2 * PI])
        C = np.array([[np.append(rgb((("#ff8a1f", "#ffffff") if s < 0 else ("#1f8fe0", "#ffffff"))[(j // 3) % 2])[:3], .55) for j in range(m)] for i in range(12)])
        c.sheet(np.array(rows), "cloth", C, closed_v=True, two=True)
        for a in np.arange(12) / 12 * 2 * PI:
            c.pipe([(-2.98, s * .115, .90), o + [.03, .76 * math.cos(a), .76 * math.sin(a)]], .006, "gloss", WHITE_, 4)
    # His own things: a butterfly of a wheel and three lights.
    trim.pipe([(-.30, 0, .72), (-.56, 0, .82)], .020, "steel", STEEL, 10)
    w = r.part("Stuur", at=(-.58, 0, .83), move="steer", axis=(-.94, 0, .34), amount=1.6)
    q = Part()
    q.pipe(cr([(-.055, .085, 0), (.02, .125, 0), (.075, .10, 0), (.075, .02, 0), (.055, 0, 0), (.075, -.02, 0), (.075, -.10, 0), (.02, -.125, 0), (-.055, -.085, 0), (-.03, 0, 0)], 48, True), .013, "rubber", INK, 10, loop=True)
    q.box(-.03, .05, -.03, .03, -.012, .008, "gloss", RED, .006)
    w.put(q, ((-.58, 0, .83),), R=np.stack([np.array([.34, 0, .94]), np.array([0, 1., 0]), np.array([-.94, 0, .34])], 1))
    solid(trim, [(-.245, .70), (-.19, .82), (.19, .82), (.245, .70)], -.285, -.225, .012, "rubber", INK, axis="x")
    gauge(trim, (-.292, -.11, .755), (-1, 0, .15), .048, .8)
    gauge(trim, (-.292, .11, .755), (-1, 0, .15), .048, -.6)
    for k, c in enumerate(("#ff2a1c", "#ffc531", "#42d95a")):
        glowdot(trim, (-.290, -.034 + .034 * k, .785), (-1, 0, .15), .010, c)
    qf, qb = Part(), Part()
    tyre(qf, RF, .085, .205, "slick")
    rim(qf, .205, .06, "spoke", CHROME, SILVER, spokes=8, mat="steel")
    tyre(qb, RB, .46, .30, "slick")
    rim(qb, .30, .42, "spoke", CHROME, SILVER, spokes=5, mat="steel")
    o = Part()
    for s in (-1, 1):
        o.lathe([(.405, s * .2325), (.480, s * .2325)][::-s], "rubber", SUN, 56)
    qb.put(o, ((0, 0, 0),), R=AX)
    r.wheels(qf, [(F, -.60, RF), (F, .60, RF), None, None], "Voorwiel")
    r.wheels(qb, [None, None, (B, -.72, RB), (B, .72, RB)], "Achterwiel")
    r.seat(-1.10, 0, .46, 16, True)
    r.grasp("Wheel", -.58, 0, .83, .12, 70, .0, .10, .36)
    r.dog(1.42, 0, .515, 0, "Seat")                     # the figurehead, low enough to look over


def Zilverpijl(r):
    """The silver arrow of long ago: a bonnet with straps, wheels with wire spokes, and pipes that spit fire."""
    F, B, R0, Y = 1.25, -1.25, .36, .68
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    T = [(-2.02, .015, .50, .55, 2, 2), (-1.90, .10, .40, .72, 2, 2), (-1.60, .24, .30, .92, 2.2, 2.4), (-1.20, .35, .24, 1.03, 2.4, 2.8), (-.85, .405, .22, 1.05, 2.6, 3), (-.40, .41, .21, 1.00, 2.8, 3.2), (.05, .385, .21, .955, 2.8, 3.2), (.70, .335, .22, .925, 2.6, 3), (1.30, .285, .24, .865, 2.5, 2.8), (1.68, .245, .27, .795, 2.4, 2.6), (1.76, .215, .31, .745, 2.3, 2.4)]
    edge = carve(coat, trim, np.linspace(-2.02, 1.76, 74), T, -1.02, -.02, .275, .42, inner="#7d3b22", n=46)
    trim.pipe(edge + [0, 0, .004], .020, "fabric", "#6b3018", 10, loop=True)
    # The headrest runs out in a fin.
    hull(coat, np.linspace(-1.98, -1.00, 26), [(-1.98, .006, .52, .66, 2, 2), (-1.80, .022, .72, .90, 2, 2), (-1.50, .055, .86, 1.10, 2, 2), (-1.20, .110, .94, 1.24, 2.2, 2.2), (-1.04, .130, .96, 1.27, 2.4, 2.4), (-1.00, .110, .98, 1.25, 2.4, 2.4)], n=26)
    pad(trim, -1.02, -.965, -.105, .105, 1.03, 1.235, .024, "fabric", "#7d3b22")
    # The grille: an oval mouth with a grid.
    xs = np.linspace(1.755, 1.80, 4)
    ring = lambda k, x: np.column_stack([np.full(40, x), oval(.215 * k, .2175 * k, 2.3, 40)[:, 0], oval(.215 * k, .2175 * k, 2.3, 40)[:, 1] + .5275])
    trim.pipe(ring(1.0, 1.762), .022, "steel", CHROME, 12, loop=True)
    trim.sheet(np.array([ring(.96, 1.755), ring(.02, 1.758)]), "rubber", "#101214", closed_v=True, two=True)
    for y in np.linspace(-.18, .18, 11):
        h = .2175 * (1 - (abs(y) / .215) ** 2.3) ** (1 / 2.3)
        trim.pipe([(1.768, y, .5275 - h), (1.775, y, .5275), (1.768, y, .5275 + h)], .0045, "steel", CHROME, 6)
    for z in np.linspace(-.15, .15, 6):
        h = .215 * (1 - (abs(z) / .2175) ** 2.3) ** (1 / 2.3)
        trim.pipe([(1.772, -h, .5275 + z), (1.776, h, .5275 + z)], .0030, "steel", CHROME, 6)
    badge(trim, star(.032), (1.775, 0, .775), (1, 0, .35), .006, "gloss", RED)
    top = lambda x: lerp([x], [(a, d) for a, _, _, d, _, _ in T])[0][0]
    wide = lambda x: lerp([x], [(a, b, (c + d) / 2, (d - c) / 2, e) for a, b, c, d, e, _ in T])[0]
    def on(x, a):
        """A place on the body at angle a from its top."""
        w, m, h, e = wide(x)
        return np.array([x, w * math.copysign(abs(math.sin(a)) ** (2 / e), math.sin(a)), m + h * abs(math.cos(a)) ** (2 / e) * (1 if math.cos(a) > 0 else -1)])
    def out(x, a):
        p = on(x, a)
        t1, t2 = on(x, a + .01) - on(x, a - .01), on(x + .01, a) - on(x - .01, a)
        n = np.cross(t1, t2)
        n /= np.linalg.norm(n)
        return n if np.dot(n, p - [x, 0, wide(x)[1]]) > 0 else -n
    # Two leather straps over the bonnet, a hinge along the middle, louvres.
    for x in (.30, 1.28):
        A = np.linspace(-2.0, 2.0, 41)
        L = [np.stack([on(x + d, a) + out(x + d, a) * .006 for a in A]) for d in (-.022, .022)]
        U = [np.stack([on(x + d, a) - out(x + d, a) * .004 for a in A]) for d in (-.026, .026)]
        rows = np.stack([U[0], L[0], L[1], U[1]], 1)
        trim.sheet(rows, "fabric", "#7d3b22", two=True)
        for s in (-1, 1):
            c, n_ = on(x, s * 1.15), out(x, s * 1.15)
            q = Part()
            q.box(-.030, .030, -.026, .026, 0, .012, "steel", CHROME, .004)
            trim.put(q, (c + n_ * .004,), R=aim(n_))
    trim.pipe([(x, 0, top(x) + .002) for x in np.linspace(.12, 1.66, 16)], .005, "steel", CHROME, 6)
    for s in (-1, 1):
        for k in range(12):
            x = .42 + .066 * k
            a0, a1 = 1.02, 1.42
            G = []
            for a in np.linspace(a0, a1, 6):
                c, n_ = on(x, s * a), out(x, s * a)
                G.append([c + [.022, 0, 0], c + n_ * .013 + [-.012, 0, 0], c + [-.016, 0, 0]])
            trim.sheet(np.array(G), "steel", SILVER, two=True)
    # Pipes: six out of the side, into one long one with a fishtail, on his right.
    for k in range(6):
        x = 1.16 - .16 * k
        c = on(x, 1.50)
        limb(trim, [c - [0, .02, 0], c + [-.02, .055, -.005], (x - .12, .455, .555), (x - .20, .470, .52)], [.026, .027, .027, .027], "steel", "#d3a679", 12, 12)
    limb(trim, [(1.02, .470, .54), (.80, .475, .515), (.10, .490, .500), (-.60, .520, .480), (-1.30, .505, .470), (-1.72, .48, .475)], [.030, .046, .052, .052, .052, .050], "steel", "#dcb48c", 20, 44)
    rows = [np.column_stack([np.full(24, -1.72 - .20 * u), .48 + oval(.050 * (1 - .45 * u), .050 * (1 + 1.3 * u), 2 + 2 * u, 24)[:, 0], .475 + oval(.050 * (1 - .45 * u), .050 * (1 + 1.3 * u), 2 + 2 * u, 24)[:, 1]]) for u in np.linspace(0, 1, 6)]
    skin(trim, rows, "steel", "#dcb48c", False, two=True)
    for x in (.05, -.95):
        trim.box(x - .015, x + .015, .36, .50, .47, .49, "steel", STEEL, .003)
    # Axles, leaf springs, drums and rods.
    for x in (F, B):
        trim.cyl((x, -Y + .06, R0), (x, Y - .06, R0), .032, "steel", STEEL, 16)
        for s in (-1, 1):
            for k in range(4):
                h = .31 - .05 * k
                trim.sweep(cr([(x - h, s * .42, .335 - .012 * k + .05 * (h / .31) ** 2), (x, s * .42, .325 - .012 * k), (x + h, s * .42, .335 - .012 * k + .05 * (h / .31) ** 2)], 9), np.array([(-.022, -.005), (.022, -.005), (.022, .005), (-.022, .005)]), "steel", SOOT)
            trim.cyl((x, s * (Y - .16), R0), (x, s * (Y - .07), R0), .15, "gloss", SILVER, 32)
            for k in range(3):
                q = Part()
                q.lathe([(.152, -.006), (.162, 0), (.152, .006)], "steel", STEEL, 32)
                trim.put(q, ((x, s * (Y - .15 + .03 * k), R0),), R=AX)
            trim.pipe([(x, s * .42, .34), (x - .30 * (1 if x > 0 else -1), s * .30, .40)], .014, "steel", SOOT, 8)
            solid(trim, [(x - .035, .32), (x - .035, .42), (x + .035, .42), (x + .035, .32)], *sorted((s * .385, s * .455)), .010, "steel", STEEL)
    # Little screen, mirrors, filler cap, lamps, number, wheel, dials.
    G = np.array([[(-.02 - .10 * abs(u) ** 2 - .055 * v, u * (.24 - .03 * v), top(-.02) - .035 * abs(u) ** 2 + .16 * v - .035 * v * abs(u) ** 3) for u in np.linspace(-1, 1, 13)] for v in np.linspace(0, 1, 6)])
    r.part("Ruit", clear=True).sheet(G, "glass", "#bfe0e8", two=True)
    trim.pipe(np.concatenate([G[:, 0], G[-1][1:-1], G[:, -1][::-1]]), .008, "steel", CHROME, 8)
    for s in (-1, 1):
        mirror(trim, (.02, s * .33, .93), (-.02, s * .46, 1.05), .055, .045, CHROME)
        lamp(trim, (1.56, s * .395, .72), (1, 0, -.04), .085, "#fff1c8", CHROME, shell=CHROME)
        trim.pipe([(1.50, s * .24, .60), (1.53, s * .385, .65)], .014, "steel", CHROME, 10)
        glowdot(trim, (-1.83, s * .135, .56), (-1, s * .35, 0), .030, "#ff2a1c")
        for x, w_ in ((-1.40, .0), (.95, .0)):
            pass
        c = on(-.62, s * 1.62)
        number(trim, "7", c + np.array([0, s * .012, 0]), (0, s, .02), .27, INK, WHITE_)
    q = Part()
    q.lathe([(.075, 0), (.078, .012), (.060, .022), (.020, .028), (.002, .029)], "steel", CHROME, 28)
    trim.put(q, ((-1.33, .145, 1.005),), R=aim((-.10, .45, 1.)))
    solid(trim, [(-.27, .60), (-.25, .90), (-.12, .955), (.12, .955), (.25, .90), (.27, .60)], -.085, -.055, .010, "wood", "#8a5428", axis="x")
    for y, rr, a in ((-.13, .055, .5), (.13, .055, -.7), (0, .038, .1), (-.045, .0, 0)):
        if rr:
            gauge(trim, (-.090, y, .845), (-1, 0, .10), rr, a)
    trim.pipe([(-.08, 0, .76), (-.34, 0, .885)], .018, "steel", CHROME, 10)
    w = r.part("Stuur", at=(-.355, 0, .895), move="steer", axis=(-.90, 0, .43), amount=1.8)
    steering(w, .185, .013, "#8a5428", 4, CHROME, .45, "wood", (-.355, 0, .895))
    seatchair(trim, -.70, 0, .50, .46, .44, .50, 14, "#7d3b22", None, head=False)
    trim.pipe(cr([(-.20, .32, .60), (-.22, .455, .85), (-.24, .47, 1.03)], 8), .012, "steel", CHROME, 8)
    trim.ball((-.24, .47, 1.045), .024, "gloss", INK, 14, 8)
    q = Part()
    tyre(q, R0, .135, .235, "road")
    rim(q, .235, .10, "wire", CHROME, CHROME)
    o = Part()
    o.lathe([(.034, .085), (.038, .10), (.020, .125), (.002, .13)], "steel", CHROME, 20)
    for k in range(2):
        o.box(-.085, .085, -.012, .012, .100, .116, "steel", CHROME, .005, R=np.array([[math.cos(k * PI / 2), -math.sin(k * PI / 2), 0], [math.sin(k * PI / 2), math.cos(k * PI / 2), 0], [0, 0, 1.]]))
    q.put(o, ((0, 0, 0),), R=AX)
    r.wheels(q, [(F, -Y, R0), (F, Y, R0), (B, -Y, R0), (B, Y, R0)], "Wiel")
    # A wicker basket over the left rear wheel, with a cushion, on two straps and a bracket: there sits his dog.
    X, Yb, Zb, th = -1.30, -.60, .845, np.linspace(0, 2 * PI, 56, endpoint=False)
    def ring(k, z, wave=0., ph=0.):
        o = oval(.250 * k, .225 * k, 2.6, 56)
        q = 1 + wave * np.cos(14 * th + ph)
        return np.column_stack([X + o[:, 0] * q, Yb + o[:, 1] * q, np.full(56, z)])
    trim.sheet(np.array([ring(.03, Zb), ring(.84, Zb), ring(.97, Zb + .21), ring(.90, Zb + .21), ring(.78, Zb + .022), ring(.03, Zb + .022)]), "wood", "#6d421f", closed_v=True, two=True)
    for j in range(8):
        t = j / 7
        trim.pipe(ring(.86 + .12 * t, Zb + .012 + .19 * t, .022, PI * j), .0125, "wood", ("#c98f4e", "#b67c3e")[j % 2], 6, loop=True)
    trim.pipe(ring(.965, Zb + .215), .019, "wood", "#d9a463", 8, loop=True)
    trim.sheet(np.array([ring(.80, Zb + .03), ring(.74, Zb + .062), ring(.40, Zb + .070), ring(.02, Zb + .066)]), "fabric", RED, closed_v=True, two=True)
    for d in (-.13, .13):
        trim.pipe(cr([(X + d, -.225, .80), (X + d, -.34, .825), (X + d, -.56, .835), (X + d, -.80, .845)], 12), .013, "steel", CHROME, 8)
        trim.pipe(cr([(X + d, -.832, Zb + .02), (X + d, -.850, Zb + .11), (X + d, -.850, Zb + .20)], 8), .010, "fabric", "#7d3b22", 6)
    r.seat(-.70, 0, .50, 14, True)
    r.grasp("Wheel", -.355, 0, .895, .185, 64, .30, .10, .42)
    r.dog(X, Yb, Zb + .068, 0, "Seat")


def Tuktuk(r):
    """Three wheels, a roof with fringes, flowers, lights and a bench for the family."""
    F, B, R0, Y = .95, -.95, .22, .56
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    ROOF = "#ffc531"
    # Nose: a round shield low over the front wheel, open above.
    n = 40
    def nose(z, k):
        a = np.linspace(-PI / 2, PI / 2, n)
        w = .30 + .36 * k
        x = .62 + (.72 - .16 * k ** 2) * np.cos(a) ** (.8)
        y = w * np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .75
        return np.column_stack([x, y, np.full(n, z)])
    Z = [(.34, .10), (.40, .42), (.50, .72), (.62, .88), (.76, .93), (.88, .93), (.93, .90)]
    outside = np.array([nose(z, k) for z, k in Z])
    walls(coat, trim, outside, lambda c: False, .022, inner="#f3ead6", closed=False)
    trim.pipe(outside[-1] + [0, 0, .004], .018, "steel", CHROME, 10)
    trim.pipe(outside[2] + (outside[2] - [.62, 0, .50]) * [.012, .012, 0], .012, "steel", CHROME, 8)
    # The floor and the tub behind, with an open way in on both sides.
    solid(coat, [(.72, .25), (.72, .34), (-1.30, .34), (-1.36, .30), (-1.30, .22)], -.64, .64, .020)
    trim.box(-.40, .70, -.60, .60, .340, .352, "rubber", "#3a3f45", .003)
    for s in (-1, 1):
        solid(coat, [(-.42, .33), (-.46, .78), (-.62, .86), (-1.34, .88), (-1.38, .33)], *sorted((s * .60, s * .645)), .020)
        trim.pipe(cr([(-.44, s * .622, .78), (-.62, s * .622, .875), (-1.36, s * .622, .895)], 14), .016, "steel", CHROME, 10)
        # Arches over the back wheels.
        mudguard(coat, (B, s * .63, R0), .30, .16, 0, 180, crown=.25)
        # A painted peacock eye row on the side.
        for k, x in enumerate((-.62, -.78, -.94, -1.10, -1.26)):
            for rr, c, d in ((.062, "#ffffff", .001), (.050, "#ff5f8f", .003), (.034, "#ffc531", .005), (.018, "#1f8fe0", .007)):
                badge(trim, circle(0, 0, rr, 20), (x, s * (.645 + d), .70), (0, s, 0), .002, "gloss", c)
        trim.pipe([(-.52, s * .652, .58), (-1.34, s * .652, .58)], .008, "gloss", "#ffffff", 6)
    solid(coat, [(-.64, .33), (-.64, .86), (.64, .86), (.64, .33)], -1.385, -1.345, .018, axis="x")
    # The bench.
    pad(trim, -1.20, -.66, -.56, .56, .46, .60, .045, "fabric", "#d8262c")
    pad(trim, -1.335, -1.20, -.57, .57, .56, 1.06, .045, "fabric", "#d8262c", shape=lambda P: np.column_stack([P[:, 0] - .10 * (P[:, 2] - .56), P[:, 1], P[:, 2]]))
    solid(trim, [(-.68, .35), (-.68, .47), (-1.2, .47), (-1.2, .35)], -.56, .56, .010, "gloss", "#f3ead6")
    for x in np.linspace(-.70, -1.16, 4):
        for y in np.linspace(-.44, .44, 5):
            dome(trim, (x, y, .600), (.012, .012, .005), "gloss", SUN, seg=8, rows=5)
    for z in (.72, .88, 1.0):
        for y in np.linspace(-.44, .44, 5):
            dome(trim, (-1.195 - .10 * (z - .56), y, z), (.006, .012, .012), "gloss", SUN, seg=8, rows=5)
    # His own seat, over the motor.
    solid(trim, [(-.10, .35), (-.12, .54), (.24, .54), (.22, .35)], -.24, .24, .020, "gloss", "#f3ead6")
    pad(trim, -.14, .27, -.24, .24, .54, .63, .035, "fabric", "#d8262c")
    pad(trim, -.21, -.13, -.23, .23, .66, .98, .032, "fabric", "#d8262c", shape=lambda P: np.column_stack([P[:, 0] - .18 * (P[:, 2] - .66), P[:, 1], P[:, 2]]))
    for s in (-1, 1):
        trim.pipe([(-.12, s * .15, .58), (-.17, s * .15, .72)], .012, "steel", CHROME, 8)
    # Posts and the roof: a soft top with stripes and a fringe that waves.
    posts = [(.92, .52, .92), (-.44, .615, .80), (-1.36, .60, .88)]
    for s in (-1, 1):
        for (x, y, z), x1 in zip(posts, (.70, -.44, -1.33)):
            trim.pipe([(x, s * y, z), (x1, s * .585, 1.72)], .018, "steel", CHROME, 10)
    XS = np.linspace(-1.46, .94, 25)
    def rf(x, u):
        d = 1.79 + .075 * (1 - ((x + .26) / 1.25) ** 2)
        return (x, u * .68, d - .10 * abs(u) ** 2.6)
    top = np.array([[rf(x, u) for u in np.linspace(-1, 1, 21)] for x in XS])
    low = top - [0, 0, .028]
    C = lambda c: ROOF if int((c[0] + 1.46) / .10) // 2 % 2 else "#ffffff"
    rows = [np.concatenate([a, b[::-1]]) for a, b in zip(top, low)]
    skin(trim, rows, "fabric", ROOF, True, C, hard=60)
    edge = np.concatenate([top[0], top[1:-1, -1], top[-1][::-1], top[1:-1, 0][::-1]])
    m = len(edge)
    k2 = 2
    E = cr(edge, m * k2, True)
    G = np.stack([E - [0, 0, .010], E - [0, 0, .075], E - np.column_stack([np.zeros((m * k2, 2)), .135 + .030 * (np.arange(m * k2) % 2)])], 0)
    Cc = np.array([[np.append(rgb("#d8262c" if (j // 2) % 2 else "#ffffff")[:3], .75 if i == 0 else .30) for j in range(m * k2)] for i in range(2)])
    trim.sheet(G, "cloth", Cc, closed_v=True, two=True)
    trim.pipe(E - [0, 0, .010], .011, "gloss", "#d8262c", 6, loop=True)
    # Fairy lights under the edge, a garland of flowers over the screen.
    for j in range(0, m * k2, 5):
        trim.ball(E[j] * [.97, .97, 1] - [0, 0, .045], .016, "glow", ("#ffd23f", "#ff6b9d", "#5fd4ff", "#8fe36b")[(j // 5) % 4], 10, 6)
    # The screen with its frame.
    W = [(.90, -.50, .94), (.90, .50, .94), (.72, .46, 1.60), (.72, -.46, 1.60)]
    pane(r.part("Ruit", clear=True), W, "#b9dde6", bulge=.04)
    trim.pipe(cr([(.90, -.52, .94), (.80, -.50, 1.30), (.715, -.46, 1.62), (.715, 0, 1.64), (.715, .46, 1.62), (.80, .50, 1.30), (.90, .52, .94)], 40), .016, "steel", CHROME, 10)
    rng = np.random.default_rng(4)
    L = cr([(.74, -.46, 1.60), (.82, -.24, 1.47), (.86, 0, 1.42), (.82, .24, 1.47), (.74, .46, 1.60)], 26)
    for k, c in enumerate(L):
        col = ("#ff8a1f", "#ffd23f", "#ff5f8f", "#ffffff")[k % 4]
        for j in range(6):
            a = 2 * PI * j / 6
            dome(trim, c + [.022, .020 * math.cos(a), .020 * math.sin(a)], (.008, .014, .014), "gloss", col, seg=8, rows=5)
        dome(trim, c + [.028, 0, 0], (.008, .010, .010), "gloss", "#8a4a26" if col == "#ffd23f" else SUN, seg=8, rows=5)
    # Lamps: one big eye in front, two small ones, red ones behind, a hand horn with a rubber ball.
    lamp(trim, (1.315, 0, .74), (1, 0, -.02), .095, "#fff6d8", CHROME)
    for s in (-1, 1):
        lamp(trim, (1.165, s * .37, .66), (1, s * .45, -.02), .050, "#ffd98a", CHROME)
        glowdot(trim, (-1.390, s * .50, .66), (-1, 0, 0), .040, "#ff2a1c")
        glowdot(trim, (-1.390, s * .50, .56), (-1, 0, 0), .026, "#ff9a1c")
        mirror(trim, (.90, s * .53, 1.06), (.93, s * .70, 1.16), .065, .050, CHROME)
    write_on(trim, "TUK TUK", (-1.387, 0, .69), (0, 1, 0), (0, 0, 1), .135, .006, "gloss", SUN)
    limb(trim, [(.93, .40, .99), (1.05, .42, .99), (1.12, .43, .99)], [.012, .018, .048], "steel", GOLD, 18, 10)
    dome(trim, (.885, .392, .99), (.045, .034, .034), "rubber", INK, seg=16, rows=8)
    # Bars to steer with, as a moped has; front wheel in its fork.
    p = r.part("Stang", at=(.62, 0, .80), move="steer", axis=(-.25, 0, .968), amount=.9)
    p.cyl((.68, 0, .55), (.565, 0, 1.00), .022, "steel", CHROME, 14)
    bars(p, .555, 1.010, .29, .040, .130, .015, CHROME, "#d8262c", .115)
    lam = r.part("Voor", at=(.90, 0, .50), move="steer", axis=(-.20, 0, .98), amount=1.)
    for s in (-1, 1):
        lam.pipe([(.88, s * .075, .46), (F, s * .078, R0)], .018, "gloss", SOOT, 10)
    lam.cyl((.88, -.09, .46), (.88, .09, .46), .026, "gloss", SOOT, 12)
    mudguard(lam, (F, 0, R0), .262, .150, 10, 170, "gloss", "#ffffff", .006)
    solid(trim, [(.60, .90), (.66, 1.0), (.80, 1.0), (.90, .92), (.88, .86), (.64, .86)], -.44, .44, .018, "gloss", "#f3ead6")
    gauge(trim, (.640, 0, .965), (-.85, 0, .45), .055, .4)
    for y, c in ((-.13, "#42d95a"), (.13, "#ffc531"), (-.20, "#1f8fe0"), (.20, "#ff2a1c")):
        glowdot(trim, (.640, y, .965), (-.85, 0, .45), .014, c)
    # A nodding dog on the dash and a dangling elephant from the roof.
    limb(trim, [(-.95, .16, .16), (-1.22, .17, .15), (-1.48, .175, .19)], [.030, .036, .032], "steel", CHROME, 14, 10)
    q = Part()
    tyre(q, R0, .105, .130, "road", wall="#ffffff")
    rim(q, .130, .085, "moon", CHROME, SILVER, mat="steel")
    r.wheels(q, [(F, 0, R0), None, None, None], "Voorwiel")
    r.wheels(q, [None, None, (B, -Y - .06, R0), (B, Y + .06, R0)], "Achterwiel")
    r.seat(.04, 0, .63, 6, True)
    r.grasp("Bars", .425, 0, 1.050, .255, 14, .52, .10, .355, .8)
    r.guest(-.95, -.28, .60, 6)
    r.guest(-.95, .28, .60, 6)
    r.dog(-.50, .30, .355)


def Kampeerbus(r):
    """A camper of long ago in two colours. The button puts the roof up, the awning out, and the chairs and the lights with it."""
    F, B, R0, Y = 1.20, -1.20, .33, .75
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    CR, IN = "#f7f1e1", "#efe3c8"
    WX = [-2.02, -1.36, -1.26, -.42, -.32, .52, .64, 1.42]                   # side windows: from, to, from, to ...
    # The outline seen from above, with points on both sides of every window.
    def ring(z, f, b, w, nose, tail):
        side = [(f - nose + nose * math.cos(t) ** .8, w - nose * .9 + nose * .9 * math.sin(t) ** .8) for t in np.linspace(0, PI / 2, 9)]
        xs = sorted(set(WX) | {1.05, .10, -.85, -1.7}, reverse=True)
        side += [(x, w) for x in xs]
        side += [(b + tail - tail * math.sin(t) ** .8, w - tail + tail * math.cos(t) ** .8) for t in np.linspace(0, PI / 2, 7)]
        front = [(f, y) for y in (.42, .06, 0, -.06, -.42)]
        out = [(x, y) for x, y in side] + [(b, y) for y in (.50, 0, -.50)] + [(x, -y) for x, y in side[::-1]] + [(f, y) for y in (-.45, -.05, .05, .45)]
        return np.array([(x, y, z) for x, y in out])
    LV = [(.30, 2.20, -2.24, .86, .32, .22), (.40, 2.27, -2.28, .915, .26, .24), (.62, 2.30, -2.30, .93, .26, .26), (.90, 2.29, -2.30, .93, .26, .26), (1.02, 2.25, -2.29, .925, .26, .26), (1.08, 2.225, -2.28, .915, .26, .26), (1.13, 2.20, -2.275, .905, .26, .26), (1.62, 1.95, -2.20, .845, .25, .25), (1.66, 1.925, -2.18, .833, .25, .25), (1.70, 1.90, -2.16, .82, .25, .26)]
    rows = [ring(*v) for v in LV]
    def hole(c):
        x, y, z = c
        if not 1.10 < z < 1.60:
            # The arches over the wheels.
            return z < .66 and abs(y) > .84 and any(abs(x - w) < .40 for w in (F, B)) and False
        if 1.13 - .01 < z < 1.62 + .01:
            if abs(y) > .80 and any(a < x < b for a, b in zip(WX[::2], WX[1::2])):
                return True
            if x > 1.85 and .05 < abs(y) < .665:
                return True
            if x < -2.1 and abs(y) < .50:
                return True
        return False
    walls(coat, trim, rows, hole, .045, CR, IN, split_=lambda c: c[2] > 1.05 and True)
    # V in front, a line all round in chrome.
    belt = np.array(ring(1.05, 2.243, -2.288, .925, .26, .26))
    trim.pipe(belt, .014, "steel", CHROME, 8, loop=True)
    def frontx(y, z):
        f = float(lerp([z], [(v[0], v[1], v[4]) for v in LV])[0][0])
        w, no = (float(v) for v in lerp([z], [(v[0], v[3], v[4]) for v in LV])[0])
        d = max(0., abs(y) - (w - no * .9)) / (no * .9)
        return f - no + no * max(0., 1 - d ** 2.5) ** .4
    Vee = []
    for s in (-1, 1):
        L = []
        for t in np.linspace(0, 1, 15):
            y, z = s * (.02 + .60 * t ** .8), .52 + .53 * t ** 1.25
            L.append((frontx(y, z) + .003, y, z))
        G = np.array([[(frontx(s * yy, z) + .004, s * yy, z) for yy in np.linspace(0, abs(y), 5)] for (_, y, z) in L])
        trim.sheet(G, "gloss", CR, two=True)
        trim.pipe(np.array(L) + [.004, 0, 0], .011, "steel", CHROME, 8)
    q = Part()
    q.lathe([(.150, 0), (.162, .010), (.150, .020), (.138, .014)], "steel", CHROME, 40)
    trim.put(q, ((frontx(0, .80) + .004, 0, .80),), R=FW)
    badge(trim, star(.125, .45), (frontx(0, .80) + .006, 0, .80), (1, 0, 0), .010, "steel", CHROME)
    # The roof, with a lid that comes up.
    def lid(z, k, dx=0):
        return np.column_stack([ring(z, 1.90, -2.16, .82, .25, .26)[:, 0] * k - .13 * (1 - k) + dx, ring(z, 1.90, -2.16, .82, .25, .26)[:, 1] * k, np.full(len(rows[0]), z)])
    skin(trim, [lid(1.70, 1.), lid(1.76, .975), lid(1.80, .93), lid(1.825, .86)], "gloss", CR, False)
    skin(trim, [lid(1.68, .95), lid(1.69, .94)], "gloss", IN, True)
    inner_top = Part()
    trim.sheet(np.array([lid(1.825, .86), lid(1.79, .84), lid(1.785, .01)]), "gloss", CR, closed_v=True, two=True)
    up = r.part("Dak", at=(-1.80, 0, 1.83), move="act", axis=(0, 1, 0), amount=-.40)
    prof = [(1.50, 1.835), (1.52, 1.87), (1.40, 1.935), (.4, 1.975), (-1.0, 1.965), (-1.74, 1.915), (-1.80, 1.86), (-1.79, 1.835)]
    solid(up, prof, -.66, .66, .035, "gloss", CR)
    for y in (-.44, -.22, 0, .22, .44):
        up.pipe(cr([(1.25, y, 1.955), (.4, y, 1.985), (-1.0, y, 1.975), (-1.6, y, 1.935)], 12), .012, "gloss", "#f28c28", 6)
    # Cloth sides of the raised roof, hidden in it until then.
    tent = r.part("Tent", at=(-1.80, 0, 1.84), move="grow", axis=(0, 1, 0))
    a = .40
    for s in (-1, 1):
        G, Cc = [], []
        for u in np.linspace(0, 1, 13):
            x = -1.75 + 3.15 * u
            h = math.sin(a) * 3.15 * u
            G.append([(x * 1. - .10 * u * v, s * (.62 - .03 * math.sin(v * PI)), 1.835 + h * v) for v in np.linspace(0, 1, 5)])
        C_ = np.array([[np.append(rgb("#f28c28" if (i // 1) % 2 else "#ffffff")[:3], 1.) for j in range(4)] for i in range(12)])
        tent.sheet(np.array(G), "cloth", C_, two=True)
    G = [[(1.40 - .10 * v, y, 1.835 + math.sin(a) * 3.15 * v) for y in np.linspace(-.62, .62, 9)] for v in np.linspace(0, 1, 5)]
    tent.sheet(np.array(G), "cloth", np.array([[np.append(rgb("#ffffff" if j % 2 else "#f28c28")[:3], 1.) for j in range(8)] for i in range(4)]), two=True)
    tent.box(1.36, 1.39, -.24, .24, 2.2, 2.75, "glow", "#ffe9a8", .01)
    # The awning on the right: cloth, two poles, chairs, a table, a string of lights, a little fire of lamps.
    lu = r.part("Luifel", at=(-.40, .86, 1.70), move="grow", axis=(0, 1, 0))
    G = np.array([[(x, .84 + 1.65 * v, 1.70 - .10 * v - .05 * math.sin(v * PI)) for v in np.linspace(0, 1, 9)] for x in np.linspace(-1.55, .75, 14)])
    C_ = np.array([[np.append(rgb("#f28c28" if i % 2 else "#ffffff")[:3], 1 - .35 * (j + .5) / 8) for j in range(8)] for i in range(13)])
    lu.sheet(G, "cloth", C_, two=True)
    E_ = np.array([[(x, 2.49 + .01 * k, 1.60 - .13 * k - (.03 if (i % 2) and k else 0)) for k in (0, 1)] for i, x in enumerate(np.linspace(-1.55, .75, 27))])
    lu.sheet(E_, "cloth", np.array([[np.append(rgb("#ffffff" if (i // 2) % 2 else "#f28c28")[:3], .5)] for i in range(26)]), two=True)
    for x in (-1.52, .72):
        lu.cyl((x, 2.47, .0), (x, 2.47, 1.60), .018, "steel", CHROME, 10)
    for k, x in enumerate(np.linspace(-1.45, .65, 12)):
        z = 1.50 - .07 * math.sin((k % 4) / 4 * PI + .4)
        lu.ball((x, 2.45, z), .030, "glow", ("#ffd98a", "#ffb0c8", "#b8ecff", "#d4ffb0")[k % 4], 12, 8)
    lu.pipe([(x, 2.45, 1.545 - .05 * math.sin(k * 1.3) ** 2) for k, x in enumerate(np.linspace(-1.5, .7, 16))], .004, "rubber", INK, 5)
    for x, c in ((-1.05, "#1f8fe0"), (.25, "#d8262c")):
        for s in (-1, 1):
            lu.pipe([(x + s * .20, 1.40, .02), (x + s * .20, 1.92, .44)], .011, "steel", SILVER, 8)
            lu.pipe([(x + s * .20, 1.92, .02), (x + s * .20, 1.44, .44), (x + s * .20, 1.32, .86)], .011, "steel", SILVER, 8)
            lu.box(x + s * .20 - .025, x + s * .20 + .025, 1.42, 1.90, .55, .575, "wood", WOODY, .008)
        G = np.array([[(x + u * .19, y, z) for u in np.linspace(-1, 1, 5)] for y, z in cr([(1.92, .43, 0), (1.65, .37, 0), (1.45, .40, 0), (1.38, .62, 0), (1.32, .85, 0)], 12)[:, :2]])
        lu.sheet(G, "fabric", c, two=True)
    lu.cyl((-.40, 1.72, .02), (-.40, 1.72, .50), .022, "steel", SILVER, 10)
    lu.cyl((-.40, 1.72, .50), (-.40, 1.72, .53), .28, "wood", WOODY, 36)
    lu.lathe([(.002, 0), (.05, 0), (.055, .012), (.05, .11), (.042, .11), (.045, .02)], "gloss", "#4ecdc4", 20, at=(-.32, 1.66, .53))
    lu.lathe([(.002, .02), (.09, .02), (.10, .045), (.02, .035)], "gloss", WHITE_, 24, at=(-.47, 1.78, .515))
    for a_ in range(5):
        lu.ball((-.47 + .035 * math.cos(a_ * 1.26), 1.78 + .035 * math.sin(a_ * 1.26), .575), .022, "gloss", "#e8332c", 10, 6)
    # A roll on the roof side where it comes from.
    trim.cyl((-1.55, .875, 1.70), (.75, .875, 1.70), .042, "fabric", "#f28c28", 18)
    # Windows with rubber round them.
    glass = r.part("Ruiten", clear=True)
    def at(z, s, x):
        w = float(lerp([z], [(v[0], v[3]) for v in LV])[0][0])
        return (x, s * (w - .022), z)
    for s in (-1, 1):
        for a_, b_ in zip(WX[::2], WX[1::2]):
            q4 = [at(1.13, s, a_), at(1.13, s, b_), at(1.62, s, b_), at(1.62, s, a_)]
            pane(glass, q4, "#a9ccd4")
            c4 = np.array(q4) + [0, s * .026, 0]
            trim.pipe(rounded(c4, .07), .014, "rubber", INK, 8, loop=True)
    for s in (-1, 1):
        q4 = np.array([(frontx(s * .06, 1.13) - .02, s * .05, 1.13), (frontx(s * .66, 1.13) - .02, s * .66, 1.13), (frontx(s * .615, 1.62) - .02, s * .615, 1.62), (frontx(s * .06, 1.62) - .02, s * .05, 1.62)])
        pane(glass, q4, "#a9ccd4")
        trim.pipe(rounded(q4 + [.026, 0, 0], .06), .014, "rubber", INK, 8, loop=True)
        trim.pipe([(frontx(s * .30, 1.11) + .03, s * .30, 1.11), (frontx(s * .44, 1.40) + .02, s * .46, 1.42)], .007, "rubber", INK, 6)
    q4 = np.array([(-2.262, -.50, 1.13), (-2.262, .50, 1.13), (-2.197, .50, 1.62), (-2.197, -.50, 1.62)])
    pane(glass, q4, "#a9ccd4")
    trim.pipe(rounded(q4 - [.022, 0, 0], .07), .014, "rubber", INK, 8, loop=True)
    # Curtains.
    for s in (-1, 1):
        for a_, b_ in list(zip(WX[::2], WX[1::2]))[:3]:
            for x0, d in ((a_ + .01, 1), (b_ - .01, -1)):
                G = np.array([[(x0 + d * .17 * u, s * (.80 - .035 * (z - 1.13) / .4 + .012 * math.sin(u * 19)), z) for z in (1.12, 1.38, 1.64)] for u in np.linspace(0, 1, 11)])
                trim.sheet(G, "fabric", "#ffb347" if d > 0 else "#ffb347", two=True)
    # Bumpers, lamps, wheels' arches, mirrors, plate, ladder.
    for f, b in ((2.40, 1), (-2.40, -1)):
        L = cr([(f - b * .42, -.93, .40), (f - b * .10, -.86, .40), (f, -.45, .40), (f + b * .02, 0, .40), (f, .45, .40), (f - b * .10, .86, .40), (f - b * .42, .93, .40)], 40)
        trim.sweep(L, np.array([(-.012, -.055), (.018, -.045), (.030, 0), (.018, .045), (-.012, .055)]), "gloss", CR)
        trim.sweep(L + [b * .02, 0, 0], np.array([(-.004, -.012), (.018, 0), (-.004, .012)]), "steel", CHROME)
    for s in (-1, 1):
        lamp(trim, (frontx(s * .62, .78) - .015, s * .62, .78), (1, s * .16, 0), .115, "#fff6d8", CHROME)
        glowdot(trim, (frontx(s * .64, .97) + .004, s * .64, .97), (1, s * .2, 0), .042, "#ff9a1c")
        solid(trim, [(s * .74, .70), (s * .74, .92), (s * .85, .92), (s * .85, .70)], -2.312, -2.27, .014, "glow", "#ff2a1c", axis="x")
        mirror(trim, (1.78, s * .86, 1.14), (1.90, s * 1.05, 1.28), .075, .085, CHROME)
        for x in (F, B):
            a_ = np.linspace(-.12, PI + .12, 25)
            trim.pipe([(x + .43 * math.cos(t), s * .932, R0 + .43 * math.sin(t)) for t in a_], .018, "gloss", CR, 8)
            G = np.array([[(x + rr * math.cos(t), s * .934, max(.30, R0 + rr * math.sin(t))) for t in a_] for rr in (.42, .01)])
            trim.sheet(G, "rubber", "#15171a", two=True)
        # Doors: lines and a handle.
        for x in (.58, 1.50) if s < 0 else (.58, 1.50, -.37):
            trim.pipe([(x, s * .934, .44), (x, s * .934, 1.04)], .005, "rubber", "#3a3f45", 5)
        trim.pipe([(.68, s * .945, .96), (.84, s * .945, .96)], .012, "steel", CHROME, 8)
    solid(trim, [(-.17, .52), (-.17, .64), (.17, .64), (.17, .52)], -2.325, -2.30, .006, "gloss", "#f5c518", axis="x")
    write_on(trim, "ZEE 1", (-2.326, 0, .55), (0, 1, 0), (0, 0, 1), .085, .003, "gloss", INK)
    # A surfboard on the back of the roof lid, a spare wheel in front? No: the board on the side opposite the awning.
    hull(trim, np.linspace(-1.75, .60, 26), [(-1.75, .02, 1.40, 1.44, 2, 2), (-1.5, .022, 1.22, 1.62, 2, 2), (-.6, .026, 1.12, 1.72, 2, 2), (.2, .022, 1.22, 1.62, 2, 2), (.60, .006, 1.40, 1.44, 2, 2)], "gloss", "#4ecdc4", 24, lift=lambda x: (-.98, .22)) if False else None
    # Inside: his side is on the left.
    trim.box(-2.18, 2.0, -.84, .84, .36, .40, "wood", "#b98a4f", .005)
    solid(trim, [(1.62, .40), (1.58, .98), (1.70, 1.07), (2.10, 1.06), (2.12, .40)], -.80, .80, .03, "gloss", "#f28c28")
    gauge(trim, (1.592, -.40, 1.00), (-.95, 0, .30), .085, .3)
    gauge(trim, (1.592, -.18, .99), (-.95, 0, .30), .045, -.5)
    solid(trim, [(1.585, .84), (1.575, .96), (1.66, .96), (1.66, .84)], .10, .42, .010, "steel", CHROME)
    trim.pipe([(1.66, -.40, .80), (1.49, -.40, 1.0)], .022, "gloss", CR, 10)
    w = r.part("Stuur", at=(1.47, -.40, 1.01), move="steer", axis=(-.62, 0, .785), amount=2.2)
    steering(w, .20, .012, CR, 2, "#f28c28", .90, "gloss", (1.47, -.40, 1.01))
    for y in (-.40, .40):
        seatchair(trim, 1.06, y, .72, .50, .46, .56, 10, "#ffb347", "#ffffff", head=False)
        solid(trim, [(.84, .40), (.84, .64), (1.26, .64), (1.26, .40)], y - .22, y + .22, .02, "gloss", IN)
    # A bed at the back with cushions, a little kitchen.
    solid(trim, [(-2.15, .40), (-2.15, .74), (-1.10, .74), (-1.10, .40)], -.80, .80, .02, "wood", "#d9b27a")
    pad(trim, -2.14, -1.10, -.79, .79, .74, .88, .05, "fabric", "#4ecdc4")
    for y, c in ((-.45, "#ffd23f"), (0, "#ffffff"), (.45, "#ff5f8f")):
        pad(trim, -2.12, -1.96, y - .19, y + .19, .90, 1.16, .06, "fabric", c)
    solid(trim, [(-.90, .40), (-.90, 1.0), (.20, 1.0), (.20, .40)], -.82, -.42, .015, "wood", "#d9b27a")
    trim.box(-.92, .22, -.83, -.40, 1.0, 1.025, "gloss", WHITE_, .006)
    for x in (-.62, -.32):
        trim.lathe([(.10, 0), (.10, .010), (.08, .012)], "rubber", INK, 24, at=(x, -.62, 1.025))
    trim.lathe([(.002, .012), (.075, .012), (.085, .10), (.078, .10), (.07, .02)], "gloss", "#d8262c", 24, at=(-.32, -.62, 1.025))
    r.wheels(_bus_wheel(R0), [(F, -Y - .125, R0), (F, Y + .125, R0), (B, -Y - .125, R0), (B, Y + .125, R0)], "Wiel")
    r.seat(1.08, -.40, .72, 8, True)
    r.grasp("Wheel", 1.47, -.40, 1.01, .20, 38, .50, .10, .41)
    r.guest(1.08, .40, .72, 8)
    r.dog(-1.55, .30, .885, .3, "Seat")


def _bus_wheel(R0):
    q = Part()
    tyre(q, R0, .17, .20, "road", wall="#ffffff")
    rim(q, .20, .14, "moon", CHROME, "#f28c28", mat="steel")
    return q


def Treintje(r):
    """The little steam train of the holiday park, with three carriages full of benches."""
    F, B, R0, Y = 1.05, -1.05, .34, .70
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    BLACK, BRASS = "#23262b", "#e0a93a"
    q = Part()
    # Boiler with bands.
    def lying(p, x0, x1, rr, z, mat, col, seg=44, y=0.):
        p.cyl((x0, y, z), (x1, y, z), rr, mat, col, seg)
    lying(coat, -.42, 1.42, .43, 1.02, "gloss", WHITE)
    for x in (-.30, .30, .90, 1.36):
        q = Part()
        q.lathe([(.430, -.020), (.442, -.018), (.442, .018), (.430, .020)], "steel", BRASS, 44)
        trim.put(q, ((x, 0, 1.02),), R=FW)
    # Smoke box and its door.
    lying(trim, 1.40, 1.78, .445, 1.02, "gloss", BLACK)
    q = Part()
    q.lathe([(.445, 0), (.440, .020), (.36, .045), (.34, .050), (.20, .085), (.002, .098)], "gloss", BLACK, 44)
    q.lathe([(.350, .046), (.356, .060), (.338, .060)], "steel", BRASS, 44)
    q.cyl((0, 0, .09), (0, 0, .13), .030, "steel", BRASS, 16)
    q.ball((0, 0, .125), .052, "gloss", RED, 20, 14)
    trim.put(q, ((1.78, 0, 1.02),), R=FW)
    # A face that laughs: two eyes and a mouth. He sees it coming.
    for s in (-1, 1):
        q = Part()
        q.lathe([(.090, 0), (.088, .018), (.050, .034), (.002, .038)], "gloss", WHITE_, 28)
        q.lathe([(.045, .034), (.040, .044), (.002, .048)], "gloss", "#1f6fd0", 24)
        q.lathe([(.024, .046), (.020, .052), (.002, .054)], "rubber", INK, 20)
        q.ball((.018, .018, .052), .008, "gloss", WHITE_, 8, 6)
        trim.put(q, ((1.832, s * .155, 1.10),), R=FW)
    trim.pipe(cr([(1.850, -.20, .90), (1.868, -.11, .835), (1.874, 0, .815), (1.868, .11, .835), (1.850, .20, .90)], 18), .016, "gloss", RED, 10)
    # Chimney, dome, bell, whistle.
    trim.lathe([(.16, 0), (.15, .03), (.115, .08), (.105, .30), (.115, .42), (.165, .52), (.195, .56), (.195, .60), (.17, .615), (.15, .60), (.12, .50), (.002, .48)], "gloss", BLACK, 36, at=(1.56, 0, 1.43))
    trim.lathe([(.198, .555), (.205, .575), (.198, .60)], "steel", BRASS, 36, at=(1.56, 0, 1.43))
    trim.lathe([(.19, 0), (.175, .03), (.165, .12), (.14, .20), (.08, .25), (.002, .265)], "steel", BRASS, 36, at=(.62, 0, 1.41))
    for s in (-1, 1):
        trim.pipe([(1.05, s * .085, 1.42), (1.05, s * .085, 1.62)], .012, "steel", BRASS, 8)
    trim.pipe([(1.05, -.10, 1.63), (1.05, .10, 1.63)], .012, "steel", BRASS, 8)
    b = r.part("Bel", at=(1.05, 0, 1.63), move="act", axis=(0, 1, 0), amount=.75, rate=7.)
    b.lathe([(.002, 0), (.022, -.004), (.034, -.03), (.042, -.08), (.062, -.115), (.056, -.118), (.036, -.08), (.002, -.02)], "steel", BRASS, 28, at=(1.05, 0, 1.63))
    b.ball((1.05, 0, 1.515), .016, "steel", STEEL, 10, 6)
    trim.lathe([(.022, 0), (.022, .10), (.030, .105), (.030, .17), (.012, .185), (.002, .20)], "steel", BRASS, 18, at=(.02, .13, 1.40))
    # Frame, buffer beam, cowcatcher.
    solid(trim, [(-1.80, .42), (-1.80, .58), (1.86, .58), (1.86, .42)], -.46, .46, .02, "gloss", RED)
    solid(trim, [(1.84, .36), (1.84, .62), (1.92, .62), (1.92, .36)], -.72, .72, .02, "gloss", RED)
    for s in (-1, 1):
        q = Part()
        q.lathe([(.035, 0), (.035, .07), (.10, .08), (.10, .095), (.06, .11), (.002, .115)], "steel", CHROME, 24)
        trim.put(q, ((1.91, s * .50, .50),), R=FW)
        solid(coat, [(-.40, .58), (-.40, .66), (1.62, .66), (1.72, .58)], *sorted((s * .44, s * .80)), .018)
        trim.pipe([(-.38, s * .80, .62), (1.68, s * .80, .62)], .012, "steel", BRASS, 8)
        trim.pipe(cr([(-.38, s * .52, 1.22), (.5, s * .52, 1.22), (1.50, s * .52, 1.22), (1.70, s * .46, 1.10)], 14), .013, "steel", BRASS, 8)
        for x in (-.1, .6, 1.3):
            trim.cyl((x, s * .43, 1.20), (x, s * .52, 1.22), .010, "steel", BRASS, 8)
        lamp(trim, (1.80, s * .60, .82), (1, 0, -.02), .085, "#fff1b8", BRASS, shell=BLACK)
        trim.cyl((1.76, s * .60, .62), (1.76, s * .60, .75), .016, "steel", BLACK, 8)
        # Cylinders, and what moves them.
        lying(trim, 1.42, 1.80, .105, .36, "gloss", BLACK, 24, s * .74)
        for x in (1.42, 1.80):
            lying(trim, x - .012, x + .012, .112, .36, "steel", BRASS, 24, s * .74)
        rod = r.part("Stang" + ("L" if s < 0 else "R"), at=(0, 0, 0), move="fixed")
        rod.pipe([(1.43, s * .80, .36), (.80, s * .80, .36)], .014, "steel", CHROME, 8)
    for k in range(9):
        y = -.60 + .15 * k
        trim.pipe([(1.92, y, .38), (2.10 - .40 * abs(y) ** 1.6 * .5, y * .92, .10)], .014, "gloss", BRASS if k % 2 else RED, 8)
    trim.pipe(cr([(1.98, -.56, .10), (2.10, -.25, .10), (2.12, 0, .10), (2.10, .25, .10), (1.98, .56, .10)], 14), .016, "steel", BRASS, 8)
    # The cab: open at the back, a round roof.
    for s in (-1, 1):
        solid(coat, [(-1.72, .56), (-1.72, 1.24), (-1.56, 1.30), (-.60, 1.30), (-.44, 1.40), (-.40, .56)], *sorted((s * .74, s * .785)), .018)
        for x in (-.44, -1.68):
            trim.cyl((x, s * .76, 1.24), (x, s * .76, 2.02), .024, "steel", BRASS, 14)
        trim.pipe([(-1.70, s * .763, 1.27), (-1.54, s * .763, 1.315), (-.62, s * .763, 1.315)], .018, "steel", BRASS, 8)
        number(trim, "9", (-1.06, s * .787, .95), (0, s, 0), .26, "#7a1414", "#ffe08a")
        solid(trim, [(-1.75, .20), (-1.75, .24), (-1.40, .24), (-1.40, .20)], *sorted((s * .62, s * .86)), .008, "gloss", BLACK)
    solid(coat, [(-.755, .56), (-.755, 1.40), (.755, 1.40), (.755, .56)], -.45, -.41, .015, axis="x")
    # Two wide windows with brass round them: he looks over the boiler, past the chimney.
    for s in (-1, 1):
        for y0, y1, z0, z1 in ((.70, .76, 1.38, 2.02), (0, .045, 1.38, 2.10), (.045, .70, 1.38, 1.455), (.045, .70, 1.955, 2.03)):
            trim.box(-.445, -.415, *sorted((s * y0, s * y1)), z0, z1, "gloss", RED, .006)
        q4 = np.array([(-.43, s * .045, 1.455), (-.43, s * .70, 1.455), (-.43, s * .70, 1.955), (-.43, s * .045, 1.955)])
        for xx in (-.448, -.412):
            trim.pipe(rounded(q4 * [0, 1, 1] + [xx, 0, 0], .06), .014, "steel", BRASS, 8, loop=True)
        pane(r.part("Ruit", clear=True), q4, "#b9dde6")
    XS = np.linspace(-1.92, -.26, 7)
    top = np.array([[(x, .90 * math.sin(a), 1.62 + .62 * math.cos(a)) for a in np.linspace(-.86, .86, 25)] for x in XS])
    skin(trim, [np.concatenate([a, a[::-1] - [0, 0, .035]]) for a in top], "gloss", BLACK, True, hard=50)
    for x in (-1.92, -.26):
        trim.pipe([(x, .905 * math.sin(a), 1.61 + .625 * math.cos(a)) for a in np.linspace(-.87, .87, 25)], .018, "steel", BRASS, 8)
    # Inside: bench, fire door, dials, wheel, regulator.
    trim.box(-1.78, -.44, -.74, .74, .575, .60, "wood", "#a9713a", .004)
    pad(trim, -1.62, -1.16, -.62, .62, .86, .98, .04, "fabric", "#7a1f1f")
    solid(trim, [(-1.60, .60), (-1.60, .87), (-1.18, .87), (-1.18, .60)], -.60, .60, .015, "wood", "#a9713a")
    pad(trim, -1.74, -1.64, -.62, .62, 1.02, 1.36, .035, "fabric", "#7a1f1f")
    trim.pipe([(-1.70, -.72, 1.24), (-1.70, .72, 1.24)], .020, "steel", BRASS, 10)
    q = Part()
    q.lathe([(.36, 0), (.36, .05), (.33, .07), (.002, .07)], "gloss", BLACK, 40)
    q.lathe([(.13, .072), (.13, .09), (.11, .095), (.002, .095)], "steel", BRASS, 28)
    for k in range(5):
        q.box(-.09, .09, -.075 + .034 * k, -.060 + .034 * k, .094, .099, "glow", "#ff7a1a", 0)
    trim.put(q, ((-.45, 0, 1.0),), R=np.array([[0, 0, -1.], [0, 1., 0], [1., 0, 0]]))
    for y, rr, a in ((-.23, .062, .6), (.23, .062, -.5), (.0, .075, .1)):
        gauge(trim, (-.525, y, 1.31 + (.05 if y == 0 else 0)), (-1, 0, .10), rr, a, col=BRASS)
        trim.cyl((-.45, y, 1.31 + (.05 if y == 0 else 0)), (-.52, y, 1.31 + (.05 if y == 0 else 0)), rr * .9, "gloss", BLACK, 20)
    trim.pipe([(-.52, 0, 1.15), (-.80, 0, 1.235)], .020, "steel", BRASS, 10)
    w = r.part("Stuur", at=(-.82, 0, 1.24), move="steer", axis=(-.88, 0, .47), amount=2.)
    steering(w, .20, .014, "#a9713a", 5, BRASS, .50, "wood", (-.82, 0, 1.24))
    lev = r.part("Hendel", at=(-.60, .42, .95), move="gas", axis=(0, 1, 0), amount=.7)
    lev.pipe([(-.60, .42, .95), (-.74, .42, 1.24)], .012, "steel", CHROME, 8)
    lev.ball((-.745, .42, 1.25), .026, "gloss", RED, 14, 8)
    trim.pipe(cr([(-.80, .52, 2.10), (-.82, .52, 1.92), (-.82, .52, 1.80)], 6), .005, "fabric", WHITE_, 6)
    solid(trim, [(-.86, 1.76), (-.84, 1.80), (-.80, 1.80), (-.78, 1.76)], .48, .56, .008, "wood", "#a9713a")
    # Coal behind his back, and the hook.
    rng = np.random.default_rng(3)
    solid(trim, [(-1.98, .60), (-1.98, .98), (-1.80, .98), (-1.80, .60)], -.70, .70, .015, "gloss", BLACK)
    for k in range(46):
        a = rng.uniform(.045, .075)
        dome(trim, (rng.uniform(-1.94, -1.84), rng.uniform(-.62, .62), 1.0 + rng.uniform(-.03, .05)), (a, a * .8, a * .7), "rubber", "#17191c", seg=7, rows=4)
    for s in (-1, 1):
        glowdot(trim, (-1.985, s * .55, .80), (-1, 0, 0), .045, "#ff2a1c", ring=BRASS)
    trim.pipe([(-1.96, 0, .45), (-2.05, 0, .45)], .025, "steel", STEEL, 10)
    # Driving wheels, red with thick spokes; a rod from one to the other goes round with them.
    q = Part()
    tyre(q, R0, .14, .275, "slick")
    rim(q, .275, .12, "spoke", RED, RED, spokes=10)
    o = Part()
    o.cyl((.13, 0, .06), (.13, 0, .125), .024, "steel", CHROME, 12)
    q.put(o, ((0, 0, 0),), R=AX)
    r.wheels(q, [(F, -Y, R0), (F, Y, R0), (B, -Y, R0), (B, Y, R0)], "Wiel")
    # The carriages.
    for k, (c, c2) in enumerate((("#1f8fe0", "#ffd23f"), ("#36b24a", "#ffffff"), ("#f2a900", "#e8332c"))):
        n = "Rijtuig" + "ABC"[k]
        p = r.part(n, move="wagon", amount=3, phase=k + 1., rate=3.5)
        x0, x1 = -1.30, 1.30
        solid(p, [(x0, .36), (x0, .48), (x1, .48), (x1, .36)], -.72, .72, .02, "gloss", BLACK)
        p.box(x0 + .02, x1 - .02, -.72, .72, .48, .50, "wood", "#c08a4a", .004)
        for x in (x0, x1):
            solid(p, [(-.76, .48), (-.76, 1.06), (-.60, 1.14), (.60, 1.14), (.76, 1.06), (.76, .48)], x - .022, x + .022, .015, "gloss", c, axis="x")
        for s in (-1, 1):
            # Low doors between the benches, open above.
            solid(p, [(x0, .48), (x0, .92), (x0 + .28, .84), (x1 - .28, .84), (x1, .92), (x1, .48)], *sorted((s * .735, s * .77)), .012, "gloss", c)
            p.pipe(cr([(x0, s * .752, .93), (x0 + .28, s * .752, .853), (x1 - .28, s * .752, .853), (x1, s * .752, .93)], 16), .014, "steel", BRASS, 8)
            for j in range(5):
                badge(p, star(.058), (-.96 + .48 * j, s * .7705, .66), (0, s, 0), .004, "gloss", c2)
            for x in (x0 + .02, 0, x1 - .02):
                p.cyl((x, s * .752, .85 if abs(x) < 1 else .92), (x, s * .752, 1.86), .018, "steel", BRASS, 10)
        for x in (-.86, .0, .86):
            solid(p, [(x - .16, .50), (x - .16, .74), (x + .16, .74), (x + .16, .50)], -.68, .68, .010, "wood", "#c08a4a")
            pad(p, x - .19, x + .19, -.70, .70, .74, .80, .022, "fabric", c2)
            if x > -.5:
                pass
            pad(p, x - .24, x - .19, -.70, .70, .84, 1.14, .020, "fabric", c2)
            for y in (-.6, .6):
                p.cyl((x - .21, y, .72), (x - .215, y, .90), .010, "steel", BRASS, 8)
        XS = np.linspace(x0 - .12, x1 + .12, 14)
        top = np.array([[(x, .86 * u, 1.98 - .12 * abs(u) ** 2.2 + .02 * math.cos(x * 1.2)) for u in np.linspace(-1, 1, 19)] for x in XS])
        skin(p, [np.concatenate([a, a[::-1] - [0, 0, .025]]) for a in top], "fabric", c, True, lambda m_, c=c: c if int((m_[0] - XS[0]) / (XS[1] - XS[0])) % 2 else "#ffffff", hard=60)
        for s in (0, -1):
            e = top[:, s]
            E = cr(e, 53)
            G = np.stack([E - [0, 0, .010], E - [0, 0, .06], E - np.column_stack([np.zeros((53, 2)), .10 + .03 * (np.arange(53) % 2)])], 0)
            p.sheet(G, "cloth", np.array([[np.append(rgb(c2 if (j // 2) % 2 else "#ffffff")[:3], .75 if i == 0 else .35) for j in range(52)] for i in range(2)]), two=True)
        for j, x in enumerate(np.linspace(x0, x1, 9)):
            for s in (-1, 1):
                p.ball((x, s * .84, 1.80), .020, "glow", ("#ffd23f", "#ff6b9d", "#5fd4ff", "#8fe36b")[j % 4], 10, 6)
        p.pipe([(x1, 0, .42), (1.96, 0, .45)], .025, "steel", STEEL, 10)
        p.ball((1.95, 0, .45), .045, "steel", BRASS, 14, 8)
        p.pipe([(x0, 0, .42), (-1.55, 0, .45)], .025, "steel", STEEL, 10)
        for s in (-1, 1):
            glowdot(p, (x0 - .024, s * .60, .62), (-1, 0, 0), .034, "#ff2a1c", ring=BRASS)
        for j, x in enumerate((-.62, .62)):
            wq = r.part("As%s%d" % ("ABC"[k], j), at=(x, 0, .22), move="drive", axis=(0, 1, 0), amount=1 / .22, on=n)
            for s in (-1, 1):
                o, o2 = Part(), Part()
                tyre(o, .22, .10, .165, "slick")
                rim(o, .165, .08, "spoke", c2, c2, spokes=8)
                wq.put(o, ((x, s * .58, .22),), R=np.eye(3) if s > 0 else np.diag([-1., -1., 1.]))
            wq.cyl((x, -.58, .22), (x, .58, .22), .025, "steel", STEEL, 12)
    r.seat(-1.38, 0, .98, 8, True)
    r.grasp("Wheel", -.82, 0, 1.24, .20, 62, .52, .10, .61)
    r.guest(-1.38, .40, .98, 8)
    r.dog(-.98, -.45, .605)


ALL = [("Scooter", 0x7fd6c2), ("Bakfiets", 0xf0a020), ("Tandem", 0x2f7fd6), ("Rolschaatsen", 0xff5fa2), ("Ballonquad", 0xffc21a), ("Dragster", 0x6a2bd9), ("Zilverpijl", 0xc9d0d6), ("Tuktuk", 0x18a558), ("Kampeerbus", 0xf28c28), ("Treintje", 0xc62828)]
