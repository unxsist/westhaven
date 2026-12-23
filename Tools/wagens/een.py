"""The first ten rides of round six."""
from basis import *


def fork(r, name, head, foot, half, wide, tube=.026, col=CHROME, low=SOOT, tilt=None, amount=1.):
    """The part that turns with the handlebars: two legs from under the clamps at `head` to the axle at `foot` (x, z)."""
    a = math.atan2(foot[0] - head[0], head[1] - foot[1]) if tilt is None else tilt
    p = r.part(name, at=(head[0], 0, head[1]), move="steer", axis=(-math.sin(a), 0, math.cos(a)), amount=amount)
    d = np.array([foot[0] - head[0], 0, foot[1] - head[1]])
    L = np.linalg.norm(d)
    d = d / L
    h, f = np.array([head[0], 0, head[1]]), np.array([foot[0], 0, foot[1]])
    for s in (-1, 1):
        o = np.array([0, s * half, 0])
        p.cyl(h - d * .06 + o, h + d * L * .62 + o, tube * .82, "steel", col, 18)
        p.cyl(h + d * L * .50 + o, f + d * .02 + o, tube * 1.12, "gloss", low, 18)
        p.cyl(h + d * L * .49 + o, h + d * L * .53 + o, tube * 1.25, "rubber", INK, 18)
        p.ball(f + o, tube * 1.5, "steel", SILVER, 14, 8)
    for t in (-.03, .13):
        q = h + d * t
        solid(p, [(q[0] - .045, q[2] - .016), (q[0] - .045, q[2] + .016), (q[0] + .045, q[2] + .016), (q[0] + .045, q[2] - .016)], -half - .035, half + .035, .012, "gloss", SOOT)
    p.cyl(f + [0, -wide, 0], f + [0, wide, 0], .012, "steel", CHROME, 12)
    return p


def Motor(r):
    """A big naked motorbike with a round lamp and fat tyres."""
    F, B, R0, H = .76, -.76, .33, (.505, .945)
    hull_, trim = r.part("Hull", coat=True), r.part("Trim")
    # Tank, side panels and tail in the lacquer.
    tank = [(-.17, .060, .70, .765, 2.4, 2.2), (-.13, .095, .665, .800, 2.4, 2.4), (.02, .125, .630, .880, 2.5, 2.8), (.18, .168, .615, .945, 2.6, 3.0), (.32, .176, .640, .955, 2.5, 3.0), (.42, .140, .690, .925, 2.3, 2.6), (.465, .070, .755, .880, 2.1, 2.1), (.475, .010, .80, .84, 2, 2)]
    hull(hull_, np.linspace(-.17, .475, 26), tank, n=40)
    tail = [(-1.02, .012, .935, .955, 2, 2), (-1.00, .040, .905, .965, 2.4, 2.2), (-.90, .085, .855, .965, 2.6, 2.4), (-.74, .125, .785, .905, 2.8, 2.6), (-.58, .130, .735, .830, 3.0, 2.8), (-.46, .100, .705, .775, 3, 3)]
    hull(hull_, np.linspace(-1.02, -.46, 20), tail, n=36)
    for s in (-1, 1):
        solid(hull_, [(-.44, .56), (-.50, .70), (-.40, .755), (-.16, .73), (-.13, .62), (-.24, .54)], *sorted((s * .100, s * .140)), .014)
    # The seat: his place, and a step up to the place behind.
    line = cr([(-.115, 0, .800), (-.22, 0, .765), (-.40, 0, .775), (-.50, 0, .825), (-.56, 0, .865), (-.72, 0, .905), (-.86, 0, .955)], 26)
    wide = lerp(np.linspace(0, 1, 26), [(0, .070), (.25, .125), (.5, .145), (.62, .125), (.8, .115), (1, .060)])[:, 0]
    skin(trim, [np.stack([np.full(24, c[0]), o[:, 0], o[:, 1] + c[2] - .012], 1) for c, w in zip(line, wide) for o in [oval(w, .038, 3.2, 24)]], "fabric", "#23262a")
    for k in range(9):
        c = line[3 + k]
        trim.pipe([(c[0], y, c[2] + .027 - .006 * (abs(y) / .1) ** 2) for y in np.linspace(-.085, .085, 7)], .0045, "gloss", RED, 6)
    # Frame of tubes, like lattice work.
    red = dict(mat="gloss", col="#3a3f45", seg=12)
    for s in (-1, 1):
        trim.pipe(cr([(.47, s * .035, .90), (.30, s * .125, .74), (.08, s * .150, .63), (-.14, s * .130, .55), (-.20, s * .11, .40)], 22), .019, **red)
        trim.pipe(cr([(.47, s * .030, .82), (.34, s * .11, .60), (.20, s * .14, .46)], 16), .017, **red)
        trim.pipe([(.30, s * .125, .74), (.34, s * .11, .60)], .013, **red)
        trim.pipe([(.08, s * .150, .63), (.27, s * .13, .53)], .013, **red)
        trim.pipe(cr([(-.14, s * .125, .58), (-.45, s * .095, .72), (-.80, s * .06, .86)], 14), .015, **red)
        trim.pipe([(-.18, s * .12, .44), (-.50, s * .09, .73)], .013, **red)
        # The swinging arm and what it hangs on.
        solid(trim, [(-.12, .36), (-.12, .43), (-.40, .43), (-.72, .365), (-.80, .345), (-.80, .305), (-.72, .295), (-.40, .33)], *sorted((s * .125, s * .160)), .014, "steel", SILVER)
        trim.cyl((B, s * .105, R0), (B, s * .19, R0), .024, "steel", CHROME, 14)
        # Footrests, and the pedal.
        trim.cyl((-.20, s * .13, .345), (-.20, s * .265, .355), .012, "steel", CHROME, 10)
        trim.cyl((-.20, s * .185, .350), (-.20, s * .268, .355), .017, "rubber", INK, 12)
        trim.cyl((-.52, s * .12, .46), (-.52, s * .225, .465), .013, "rubber", INK, 12)
        solid(trim, [(-.25, .30), (-.25, .40), (-.16, .42), (-.13, .33)], *sorted((s * .130, s * .146)), .006, "steel", SILVER)
        # Orange lamps front and back.
        trim.cyl((-.90, s * .07, .875), (-.92, s * .165, .875), .008, "rubber", INK, 8)
        dome(trim, (-.925, s * .180, .875), (.030, .024, .022), "glow", "#ff9a1c", seg=16, rows=8)
    # The engine: two cylinders in a V between round covers.
    solid(trim, [(.30, .22), (.34, .30), (.30, .44), (.10, .50), (-.12, .49), (-.21, .40), (-.18, .25), (-.06, .19), (.18, .185)], -.125, .125, .030, "steel", "#7e858c")
    fins(trim, (.13, 0, .44), (.62, 0, 1.), .088, .20)
    fins(trim, (-.04, 0, .45), (-.55, 0, 1.), .088, .19)
    for s in (-1, 1):
        q = Part()
        q.lathe([(.105, 0), (.110, .014), (.100, .030), (.060, .036), (.052, .046), (.002, .048)], "steel", CHROME, 32)
        q.lathe([(.040, .047), (.036, .052), (.002, .053)], "gloss", RED, 24)
        for k in range(6):
            a = 2 * PI * k / 6
            q.cyl((.088 * math.cos(a), .088 * math.sin(a), .026), (.088 * math.cos(a), .088 * math.sin(a), .038), .007, "steel", STEEL, 6)
        trim.put(q, ((.02, s * .122, .335),), R=AX * np.array([[1, 1, 1], [s, s, s], [1, 1, 1]]))
        q2 = Part()
        q2.lathe([(.062, 0), (.064, .012), (.050, .024), (.002, .026)], "steel", CHROME, 28)
        trim.put(q2, ((.19, s * .122, .315),), R=AX * np.array([[1, 1, 1], [s, s, s], [1, 1, 1]]))
    # Radiator behind the front wheel, with ribs.
    solid(trim, [(.385, .40), (.355, .60), (.385, .605), (.415, .405)], -.15, .15, .008, "rubber", INK)
    for z in np.linspace(.42, .59, 9):
        trim.box(.408 - .19 * (z - .40), .418 - .19 * (z - .40), -.14, .14, z - .003, z + .003, "steel", STEEL, 0)
    # Two exhausts that run together and end high on the right.
    hot = "#c9a27a"
    limb(trim, [(.245, .02, .56), (.36, .06, .50), (.36, .10, .32), (.22, .12, .205), (.0, .14, .20), (-.22, .16, .26)], [.024] * 6, "steel", hot, 14, 34)
    limb(trim, [(-.15, .03, .60), (-.24, .10, .54), (-.25, .155, .42), (-.24, .165, .30), (-.22, .165, .27)], [.024] * 5, "steel", hot, 14, 24)
    limb(trim, [(-.20, .165, .255), (-.30, .178, .30), (-.38, .185, .345)], [.026, .034, .052], "steel", CHROME, 18, 10)
    limb(trim, [(-.38, .185, .345), (-.42, .188, .365), (-.86, .205, .560), (-.90, .207, .577)], [.050, .058, .058, .050], "steel", CHROME, 24, 14)
    limb(trim, [(-.895, .2065, .574), (-.93, .208, .59)], [.040, .036], "rubber", "#101214", 18)
    for t in (.12, .82):
        c = np.array([-.42, .188, .365]) * (1 - t) + np.array([-.86, .205, .560]) * t
        d = np.array([-.44, .017, .195])
        d /= np.linalg.norm(d)
        trim.cyl(c - d * .010, c + d * .010, .0605, "gloss", INK, 24)
    # Chain and sprocket on the left.
    trim.pipe([(x, -.165, z) for x, z in ((.02, .375), (B, .405), (B - .055, .385), (B - .075, R0), (B - .055, .275), (B, .255), (.02, .300), (.055, .335))], .008, "steel", "#5b6066", 6, loop=True)
    coil(trim, (-.16, 0, .47), (-.47, 0, .70), .040, .0085, 7, "gloss", SUN)
    trim.cyl((-.13, 0, .45), (-.50, 0, .72), .017, "steel", CHROME, 12)
    # Behind: the red lamp, the plate.
    solid(trim, [(-.055, .885), (-.055, .925), (.055, .925), (.055, .885)], -1.012, -.985, .010, "glow", "#ff2a1c", axis="x")
    trim.pipe(cr([(-.90, 0, .86), (-1.00, 0, .80), (-1.06, 0, .70)], 9), .012, "rubber", INK, 8)
    solid(trim, [(-.085, .60), (-.085, .72), (.085, .72), (.085, .60)], -1.068, -1.056, .005, "gloss", "#f5c518", axis="x")
    write_on(trim, "EVI 7" if False else "ROEF", (-1.069, 0, .635), (0, 1, 0), (0, 0, 1), .070, .003, "gloss", INK)
    # The lettering on the tank: a white star.
    for s in (-1, 1):
        badge(trim, star(.052), (.20, s * .1665, .800), (0, s, .10), .006, "gloss", WHITE_)
    trim.lathe([(.040, 0), (.042, .008), (.030, .014), (.002, .015)], "steel", CHROME, 24, at=(.20, 0, .944))
    # Everything that steers.
    p = fork(r, "Vork", H, (F, R0), .098, .125)
    hands = bars(p, .455, 1.040, .345, .045, .205)
    for s in (-1, 1):
        p.cyl((.463, s * .045, .975), (.457, s * .045, 1.045), .014, "steel", SOOT, 12)
        mirror(p, (.40, s * .23, 1.085), (.41, s * .335, 1.215), .066, .044)
        p.cyl((.60, s * .10, .905), (.61, s * .165, .905), .008, "rubber", INK, 8)
        dome(p, (.612, s * .182, .905), (.030, .024, .022), "glow", "#ff9a1c", seg=16, rows=8)
        p.pipe([(.565, s * .092, .885), (.625, s * .085, .905)], .011, "gloss", SOOT, 8)
    lamp(p, (.655, 0, .905), (1, 0, -.06), .098, "#fff6d8", CHROME, shell=SOOT)
    gauge(p, (.548, -.047, 1.045), (-.80, 0, .60), .042, -.4)
    gauge(p, (.548, .047, 1.045), (-.80, 0, .60), .042, .7)
    solid(p, [(.555, .985), (.535, 1.035), (.560, 1.052), (.60, 1.00)], -.10, .10, .012, "rubber", INK)
    g = r.part("Spat", at=(H[0], 0, H[1]), coat=True, move="steer", axis=(-math.sin(.392), 0, math.cos(.392)), amount=1.)
    mudguard(g, (F, 0, R0), .362, .150, -8, 150)
    for s in (-1, 1):
        solid(p, [(F - .02, R0), (F - .06, R0 + .30), (F + .02, R0 + .32), (F + .02, R0)], *sorted((s * .078, s * .085)), .002, "steel", SOOT)
        # Brakes that pinch the disc.
        solid(p, [(F - .10, R0 + .02), (F - .13, R0 + .12), (F - .07, R0 + .14), (F - .05, R0 + .04)], *sorted((s * .068, s * .100)), .012, "gloss", SUN)
    # A little windscreen.
    pane = r.part("Ruit", at=(H[0], 0, H[1]), move="steer", axis=(-math.sin(.392), 0, math.cos(.392)), amount=1., clear=True)
    G = np.array([[(.655 - .115 * v ** 1.2 - .05 * abs(u) ** 2.2, u * (.115 - .025 * v), 1.000 + .165 * v - .03 * v * abs(u) ** 2) for u in np.linspace(-1, 1, 11)] for v in np.linspace(0, 1, 7)])
    pane.sheet(G, "glass", "#9fc4d6", two=True)
    # Wheels: the rear one much fatter.
    for name, w, places in (("Voorwiel", .135, [(F, 0, R0), None, None, None]), ("Achterwiel", .200, [None, None, (B, 0, R0), None])):
        q = Part()
        tyre(q, R0, w, .215, "road")
        rim(q, .215, w * .80, "spoke", "#20242a", SILVER, spokes=5)
        o = Part()
        for s in ((-1, 1) if w < .15 else (1,)):
            o.lathe([(.085, s * w * .44), (.150, s * w * .44), (.150, s * w * .44 + .005), (.085, s * w * .44 + .005), (.085, s * w * .44)], "steel", "#c9ced3", 40)
            for k in range(10):
                a = 2 * PI * k / 10
                o.cyl((.118 * math.cos(a), .118 * math.sin(a), s * w * .44 - .002), (.118 * math.cos(a), .118 * math.sin(a), s * w * .44 + .007), .008, "rubber", INK, 8)
        o.lathe([(.2165, w * .405), (.2165, w * .43), (.205, w * .43)], "gloss", RED, 48)
        o.lathe([(.2165, -w * .43), (.2165, -w * .405)], "gloss", RED, 48)
        q.put(o, ((0, 0, 0),), R=AX)
        r.wheels(q, places, name)
    r.seat(-.30, 0, .785, 4, True)
    r.grasp("Bars", .272, 0, 1.078, .320, 23, -.18, .20, .365, .9)
    r.guest(-.64, 0, .895, 2, "Behind")
    r.dog(-.62, 0, .90)


def Skateboard(r):
    """Seven layers of maple with a star underneath, big orange wheels."""
    deck = r.part("Plank", at=(0, 0, .09), move="clip", axis=(1, 0, 0), amount=2 * PI)
    under = r.part("Onder", at=(0, 0, .09), move="clip", axis=(1, 0, 0), amount=2 * PI, coat=True)
    n = 56
    def out(s):
        a = np.linspace(-PI / 2, PI / 2, n // 2)
        X = .265 + .205 * np.cos(a) ** .9
        return [(x, .118 * math.sin(t)) for x, t in zip(X, a)] + [(-x, -.118 * math.sin(t)) for x, t in zip(X, a)]
    def bend(P):
        Q = P.copy()
        k = np.clip((np.abs(P[:, 0]) - .30) / .17, 0, 1)
        Q[:, 2] += .070 * k ** 1.5 + .010 * (np.abs(P[:, 1]) / .118) ** 2
        return Q
    base = .098
    # Finely divided, so that it can bend: rings from the outline towards the middle.
    o = np.array(out(1))
    def sheet_(p, z, mat, col, up, paint=None):
        rows = [np.column_stack([o * k, np.full(len(o), z)]) for k in np.linspace(.004, 1, 14)]
        rows = np.array([bend(x) for x in rows])
        p.sheet(rows, mat, col, closed_v=True, flip=not up)
    wall = [np.column_stack([o * (1 + .012 * math.sin(PI * t)), np.full(len(o), base + .014 * t)]) for t in np.linspace(0, 1, 8)]
    sheet_(deck, base + .0142, "rubber", "#26282c", False)
    sheet_(under, base, "gloss", WHITE, True)
    cols = ["#e9c38f", "#d23b3b", "#e9c38f", "#e9c38f", "#2f7fd6", "#e9c38f", "#e9c38f"]
    for k in range(7):
        deck.sheet(np.array([bend(wall[k]), bend(wall[k + 1])]), "wood" if False else "gloss", cols[k], closed_v=True, flip=False)
    # The star and stripes underneath, eight bolts on top.
    for x in (-.235, .235):
        for dx in (-.028, .028):
            for y in (-.021, .021):
                deck.cyl((x + dx, y, base + .014), (x + dx, y, base + .0165), .006, "steel", CHROME, 10)
    q = Part()
    q.prism(star(.082), 0, .002, "gloss", SUN)
    deck.put(q, ((0, 0, base - .0005),), R=np.array([[0, 1., 0], [1., 0, 0], [0, 0, -1.]]))
    for x in (-.125, .125):
        deck.box(x - .012, x + .012, -.100, .100, base - .0016, base + .001, "gloss", WHITE_, 0)
    for s in (-1, 1):
        x = s * .235
        solid(deck, [(x - .045, .088), (x - .045, base), (x + .045, base), (x + .045, .088)], -.032, .032, .004, "gloss", SUN)
        solid(deck, [(x - .020 * s, .090), (x + .030 * s, .090), (x + .012 * s, .045), (x - .012 * s, .040)], -.030, .030, .008, "steel", SILVER)
        deck.cyl((x, -.115, .045), (x, .115, .045), .0065, "steel", CHROME, 10)
        solid(deck, [(x - .015, .036), (x - .015, .058), (x + .015, .058), (x + .015, .036)], -.075, .075, .008, "steel", SILVER)
        deck.cyl((x - .022 * s, 0, .058), (x - .022 * s, 0, .078), .015, "gloss", RED, 14)
    w = Part()
    o2 = Part()
    o2.lathe([(.012, -.026), (.034, -.027), (.0435, -.018), (.045, 0), (.0435, .018), (.034, .027), (.012, .026), (.012, .010)], "gloss", "#ff7a1a", 32)
    o2.lathe([(.0125, .012), (.0125, .024), (.004, .0245)], "steel", CHROME, 16)
    o2.lathe([(.020, .0268), (.022, .0278), (.028, .0278), (.030, .0268)], "gloss", WHITE_, 28)
    w.put(o2, ((0, 0, 0),), R=AX)
    r.wheels(w, [(.235, -.098, .045), (.235, .098, .045), (-.235, -.098, .045), (-.235, .098, .045)], "Wiel")
    r.info["Wiel"]["on"] = "Plank"
    r.seat(.0, 0, .117, 0, False, True, 1.25)
    r.dog(-.05, 0, .118)
    r.guest(-.30, 0, .117, 0, "Stands")


def Badkuip(r):
    """A bath on lion's paws with a shower, foam to the edge and a duck."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    GOLD = "#e0a93a"
    n = 56
    def ring(hx, hy, z, shift=0., lift=0., power=2.5):
        o = oval(hx, hy, power, n)
        # The end behind him is higher, as with a good bath.
        return np.column_stack([o[:, 0] + shift, o[:, 1], z + lift * np.clip(-(o[:, 0]) / hx, 0, 1) ** 2])
    rows = [ring(*v) for v in ((.02, .015, .205, .02), (.44, .20, .205, .02), (.60, .30, .222, .02), (.70, .37, .27, .015), (.775, .42, .36, .01, .01), (.83, .452, .48, .005, .03), (.875, .470, .60, 0, .06), (.90, .478, .68, 0, .09), (.91, .482, .705, 0, .10))]
    skin(coat, rows, caps=False)
    inside = [ring(*v) for v in ((.885, .458, .705, 0, .10), (.862, .444, .66, 0, .085), (.82, .425, .56, .005, .05), (.76, .395, .42, .01, .015), (.66, .33, .31, .015), (.45, .21, .275, .02), (.02, .01, .270, .02))]
    q = Part()
    skin(q, inside, "gloss", WHITE_, False)
    for c in q.mats["gloss"]:
        c[1] = c[1][:, ::-1]
        c[2] = -c[2][:, ::-1]
    trim.merge(q)
    # The rolled edge.
    edge = ring(.900, .473, .708, 0, .10)
    trim.pipe(edge, .030, "gloss", WHITE_, 14, loop=True)
    # Paws with golden toes, each on a wheel.
    for sx in (-1, 1):
        for s in (-1, 1):
            x, y = .60 * sx, .43 * s
            limb(trim, [(x * .86, y * .74, .33), (x * .95, y * .86, .335), (x * 1.0, y, .29), (x, y * 1.01, .22)], [.030, .055, .050, .034], "steel", GOLD, 14, 14)
            for k in (-1, 0, 1):
                dome(trim, (x + .035 * sx, y + .026 * k, .205), (.034, .017, .021), "steel", GOLD, seg=12, rows=8)
            solid(trim, [(x - .035, .10), (x - .028, .205), (x + .028, .205), (x + .035, .10)], y - .052, y - .042, .003, "steel", GOLD)
            solid(trim, [(x - .035, .10), (x - .028, .205), (x + .028, .205), (x + .035, .10)], y + .042, y + .052, .003, "steel", GOLD)
            trim.cyl((x, y - .056, .14), (x, y + .056, .14), .012, "steel", CHROME, 12)
    # Taps in front, and the wheel of the main tap is what he steers with.
    solid(trim, [(.80, .66), (.80, .76), (.95, .76), (.95, .66)], -.15, .15, .024, "steel", GOLD)
    limb(trim, [(.87, 0, .74), (.87, 0, .86), (.82, 0, .915), (.74, 0, .90), (.715, 0, .84)], [.024, .022, .021, .021, .025], "steel", GOLD, 14, 20)
    for s, c in ((-1, "#3f8fe0"), (1, "#e8402f")):
        trim.cyl((.875, s * .10, .755), (.875, s * .10, .81), .013, "steel", GOLD, 12)
        for k in range(4):
            a = PI * k / 2 + .4
            trim.cyl((.875, s * .10, .815), (.875 + .042 * math.cos(a), s * .10 + .042 * math.sin(a), .817), .008, "steel", GOLD, 8)
            trim.ball((.875 + .044 * math.cos(a), s * .10 + .044 * math.sin(a), .817), .012, "steel", GOLD, 10, 6)
        dome(trim, (.875, s * .10, .822), (.015, .015, .010), "gloss", c, seg=14, rows=8)
    trim.pipe(cr([(.86, 0, .75), (.70, 0, .72), (.56, 0, .80), (.47, 0, .885)], 14), .014, "steel", GOLD, 10)
    w = r.part("Stuur", at=(.455, 0, .90), move="steer", axis=(-.78, 0, .62), amount=2.4)
    steering(w, .135, .013, "#e8402f", 5, WHITE_, .90, "gloss", (.455, 0, .90))
    # The shower: from behind him over his head.
    trim.pipe(cr([(-.90, 0, .60), (-.93, 0, .90), (-.93, 0, 1.55), (-.90, 0, 1.92), (-.74, 0, 2.06), (-.52, 0, 2.05), (-.42, 0, 1.99)], 34), .017, "steel", GOLD, 12)
    q = Part()
    q.lathe([(.018, .070), (.030, .045), (.085, .012), (.092, 0), (.086, -.006), (.002, -.006)][::-1], "steel", GOLD, 28)
    for k in range(18):
        a = 2.4 * k
        q.cyl((.018 * math.sqrt(k) * math.cos(a), .018 * math.sqrt(k) * math.sin(a), -.006), (.018 * math.sqrt(k) * math.cos(a), .018 * math.sqrt(k) * math.sin(a), -.011), .004, "rubber", INK, 6)
    trim.put(q, ((-.40, 0, 1.93),), R=aim((-.25, 0, 1.)))
    # A towel hangs out at the back and waves; its end is free.
    rows = []
    for v in np.linspace(0, 1, 15):
        rows.append([(-.905 - .05 * min(1, v * 4) - .30 * v ** 1.4, -.02 + u * .22, .83 - .06 * v - .36 * v * v) for u in np.linspace(-1, 1, 9)])
    C = np.array([[rgb("#ff5f8f" if (int((i + .5) / 2)) % 2 else "#ffffff") for j in range(8)] for i in range(14)])
    C[..., 3] = 1 - np.linspace(0, 1, 14)[:, None] ** 1.3
    trim.sheet(np.array(rows), "cloth", C, two=True)
    # The water and the foam on it: bubbles of all sizes, heaped against the edges, with room for him.
    foam = r.part("Schuim", at=(0, 0, .62), move="bob", axis=(0, 0, 1), amount=.012, rate=2.1)
    ring_ = [np.column_stack([oval(.84 * k, .43 * k, 2.5, 40), np.full(40, .615)]) for k in (.01, .5, .85, 1.0)]
    foam.sheet(np.array(ring_), "gloss", "#8fd8ee", closed_v=True)
    rng = np.random.default_rng(5)
    done = []
    b = {k: Part().ball((0, 0, 0), 1, "gloss", c, *s) for k, (c, s) in enumerate((("#ffffff", (14, 8)), ("#eefaff", (14, 8)), ("#fff2f8", (12, 6))))}
    for k in range(900):
        x, y = rng.uniform(-.80, .80), rng.uniform(-.40, .40)
        e = (abs(x) / .82) ** 2.5 + (abs(y) / .42) ** 2.5
        if e > .92:
            continue
        him = ((x + .32) / .30) ** 2 + (y / .24) ** 2
        if him < 1:
            continue
        rad = rng.uniform(.018, .058) * (1.15 if e > .5 else .9)
        z = .615 + rng.uniform(0, .11) * (e ** .7 + .25)
        if any((x - a) ** 2 + (y - c) ** 2 + (z - d) ** 2 < (.62 * (rad + f)) ** 2 for a, c, d, f in done):
            continue
        done.append((x, y, z, rad))
        foam.put(b[k % 3], ((x, y, z),), scale=rad)
    # A few that hang over the edge.
    for x, y, z, rad in ((.35, .475, .73, .05), (.41, .50, .69, .04), (.28, .49, .70, .035), (-.5, -.47, .76, .05), (-.56, -.495, .71, .04), (-.44, -.49, .72, .03)):
        foam.put(b[0], ((x, y, z),), scale=rad)
    # The duck on the edge, a brush, two bottles.
    duckling(trim, (.60, -.445, .735), .10, .9)
    for x, y, c, h in ((-.70, .425, "#7b4fd0", .15), (-.60, .447, "#35b86b", .12)):
        trim.lathe([(.002, 0), (.036, 0), (.038, .01), (.036, h * .75), (.014, h * .90), (.014, h)], "gloss", c, 20, at=(x, y, .765 if x < -.65 else .755), squash=.7)
        trim.cyl((x, y, .765 + h - .01), (x, y, .765 + h + .03), .018, "gloss", WHITE_, 14)
    for s in (-1, 1):
        lamp(trim, (.915, s * .25, .60), (1, 0, 0), .065, "#fff6d8", GOLD, shell=GOLD)
        glowdot(trim, (-.905, s * .20, .62), (-1, 0, .1), .034, "#ff2a1c", ring=GOLD)
    q = Part()
    tyre(q, .14, .070, .085, "slick", "#f4f1ea")
    rim(q, .085, .055, "moon", GOLD, WHITE_)
    r.wheels(q, [(.60, -.43, .14), (.60, .43, .14), (-.60, -.43, .14), (-.60, .43, .14)])
    r.seat(-.33, 0, .40, 14, True)
    r.grasp("Wheel", .455, 0, .90, .135, 51)
    r.guest(-.74, 0, .52, 6, "Behind")
    r.dog(.18, 0, .66)


def duckling(p, at, s, yaw=0., body="#ffcf1a", beak="#ff8a1f"):
    """A rubber duck, s metres long."""
    q = Part()
    xs = np.linspace(-.52, .50, 18)
    hull(q, xs, [(-.52, .02, .40, .46, 2, 2), (-.44, .12, .20, .44, 2, 2.2), (-.25, .28, .03, .40, 2, 2.4), (.05, .34, 0, .42, 2, 2.6), (.30, .28, .02, .42, 2, 2.4), (.46, .13, .10, .34, 2, 2), (.50, .02, .20, .26, 2, 2)], "gloss", body, 22)
    dome(q, (.24, 0, .62), (.25, .225, .24), "gloss", body, seg=22, rows=14)
    for u in (-1, 1):
        dome(q, (-.10, u * .31, .25), (.20, .06, .11), "gloss", body, seg=16, rows=8)
        dome(q, (.405, u * .115, .69), (.045, .040, .055), "gloss", "#ffffff", seg=14, rows=8)
        dome(q, (.437, u * .112, .69), (.022, .022, .032), "rubber", INK, seg=12, rows=6)
    hull(q, np.linspace(.42, .66, 10), [(.42, .10, .54, .62, 2, 2), (.52, .115, .555, .61, 2.4, 2.4), (.62, .09, .57, .605, 2.4, 2.4), (.66, .02, .58, .595, 2, 2)], "gloss", beak, 18)
    c, d = math.cos(yaw), math.sin(yaw)
    p.put(q, (at,), yaw=yaw, scale=s)


def Bed(r):
    """His bed with golden springs, a patchwork cover, and his bear along."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    BRASS, WOOD = "#e3b04b", "#e9d3ad"
    # The frame: two long boards, a high end behind and a low one in front, with round tops.
    for s in (-1, 1):
        solid(coat, [(-1.08, .24), (-1.08, .42), (1.04, .42), (1.04, .24)], *sorted((s * .585, s * .635)), .020)
    def arch(half, low, side, top):
        return [(-half, low)] + [(half * math.sin(t), side + (top - side) * math.cos(t)) for t in np.linspace(-PI / 2, PI / 2, 19)] + [(half, low)]
    solid(coat, arch(.60, .22, .80, 1.10), -1.135, -1.085, .020, axis="x")
    solid(coat, arch(.60, .22, .55, .72), 1.045, 1.095, .020, axis="x")
    for x, h, o in ((-1.11, 1.02, .30), (1.07, .72, .24)):
        for s in (-1, 1):
            trim.cyl((x, s * .635, .17), (x, s * .635, h), .032, "gloss", WHITE_, 18)
            trim.lathe([(.034, 0), (.044, .010), (.034, .022), (.020, .030), (.040, .055), (.048, .085), (.038, .115), (.014, .130), (.002, .132)], "steel", BRASS, 24, at=(x, s * .635, h))
            for z in (.24, h - .06):
                trim.lathe([(.032, -.012), (.040, 0), (.032, .012)], "steel", BRASS, 20, at=(x, s * .635, z))
    # A moon and stars on both ends.
    q = np.array([(.15 * math.cos(t), .15 * math.sin(t)) for t in np.linspace(.9, 2 * PI - .9, 26)] + [(.055 + .115 * math.cos(t), .115 * math.sin(t)) for t in np.linspace(2 * PI - 1.35, 1.35, 22)])
    for x, w, z in ((1.0955, 1, .47), (-1.1355, -1, .74), (-1.0845, 1, .84)):
        badge(trim, q * (1 if z > .5 else .8), (x, -.05, z), (w, 0, 0), .010, "gloss", SUN)
        for y, dz, k in ((.24, .10, .055), (.33, -.05, .040), (.12, .17, .035)):
            badge(trim, star(k), (x, y * w, z + dz * (1 if z > .5 else .7)), (w, 0, 0), .010, "gloss", WHITE_)
    # Golden coils that carry the mattress.
    for x in np.linspace(-.90, .88, 8):
        for y in (-.44, -.15, .15, .44):
            coil(trim, (x, y, .30), (x, y, .47), .058, .0085, 4, "steel", BRASS, 6)
    trim.box(-1.06, 1.04, -.58, .58, .275, .300, "wood", WOOD, .006)
    # Everything soft moves: it sags and swings when the bed jumps.
    m = r.part("Matras", at=(0, 0, .46), move="act", axis=(0, 0, 1), amount=.0, rate=0.)
    r.info["Matras"].update(move="bob", amount=.022, rate=5.5)
    pad(m, -1.06, 1.03, -.565, .565, .465, .625, .055, "fabric", "#f6f3ea")
    for z in (.500, .590):
        m.pipe(rrect(-1.066, 1.036, -.571, .571, .06, 5).tolist() and [(x, y, z) for x, y in rrect(-1.066, 1.036, -.571, .571, .06, 5)], .008, "fabric", "#7fb2e8", 8, loop=True)
    pal = ["#ff6b6b", "#ffd166", "#4ecdc4", "#5a8ff0", "#ff9f5a", "#b388eb", "#8fd66b", "#fff3d6"]
    nx, ny = 44, 40
    X, Y = np.linspace(-.30, 1.055, nx + 1), np.linspace(-1, 1, ny + 1)
    def top(x, u):
        # Over the edge of the mattress and down along it.
        w, over = .600, .185
        s = abs(u) * (w + over)
        if s < w - .05:
            y, z = s, .660
        elif s < w + .03:
            a = (s - (w - .05)) / .08 * PI / 2
            y, z = w - .05 + .055 * math.sin(a), .660 - .055 * (1 - math.cos(a))
        else:
            y, z = w + .005 + .012 * math.sin(x * 17), .605 - (s - w - .03)
        puff = .020 * abs(math.sin((x + .30) / 1.355 * PI * 6)) ** .6 * abs(math.sin(u * PI * 4)) ** .6
        f = 1 - max(0, (x - .98) / .075) ** 2
        return (x, math.copysign(y, u) if u else 0., z * 1. + puff * (1 if s < w else .3) - .03 * (1 - f) + (0 if s < w + .03 else 0))
    G = np.array([[top(x, u) for u in Y] for x in X])
    C = np.zeros((nx, ny, 4))
    for i in range(nx):
        for j in range(ny):
            a, b_ = int(6 * i / nx), int(8 * abs(0) + 8 * j / ny)
            C[i, j] = rgb(pal[(a * 3 + b_ * 5 + a * b_) % 8])
    m.sheet(G, "fabric", C, two=True)
    # Turned back at the top, with a white lining.
    L = np.array([[(x, y, z + .012 + .030 * math.sin(k)) for (_, y, z) in [top(-.28, u) for u in Y]] for k, x in zip(np.linspace(0, PI, 7), np.linspace(-.33, -.12, 7))])
    m.sheet(L, "fabric", "#ffffff", two=True)
    # Two pillows.
    for y, c in ((-.29, "#ffffff"), (.29, "#dff0ff")):
        def plump(P, y=y):
            Q = P.copy()
            u, v = (P[:, 0] + .86) / .17, (P[:, 1] - y) / .25
            k = np.clip(1 - np.abs(u) ** 2.4, 0, 1) * np.clip(1 - np.abs(v) ** 2.4, 0, 1)
            Q[:, 2] = .70 + (P[:, 2] - .70) * (.25 + 1.15 * k ** .5) + .10 * np.clip(-u, 0, 1)
            return Q
        rows = []
        for t in np.linspace(0, PI, 13):
            pts = oval(.17 * max(.02, math.sin(t) ** .35), .25 * max(.02, math.sin(t) ** .35), 5, 36)
            rows.append(plump(np.column_stack([pts[:, 0] - .86, pts[:, 1] + y, np.full(36, .70 - .07 * math.cos(t))])))
        skin(m, rows, "fabric", c)
    bear(m, (-.80, .40, .74), .30, -.35)
    # In front: lamps like night lights, the wheel on the foot end, a horn.
    for s in (-1, 1):
        lamp(trim, (1.115, s * .43, .50), (1, 0, 0), .088, "#fff1b8", BRASS, shell=BRASS)
        glowdot(trim, (-1.138, s * .46, .46), (-1, 0, 0), .042, "#ff2a1c", ring=BRASS)
    trim.pipe(cr([(1.06, 0, .62), (.92, 0, .78), (.76, 0, .87), (.62, 0, .915)], 14), .018, "steel", BRASS, 12)
    w = r.part("Stuur", at=(.60, 0, .925), move="steer", axis=(-.80, 0, .60), amount=2.0)
    steering(w, .165, .015, "#f7f5ef", 3, RED, .93, "gloss", (.60, 0, .925))
    # A night cap waves from the post behind him.
    limb(trim, [(-1.11, .635, 1.13), (-1.13, .635, 1.24), (-1.22, .635, 1.31), (-1.36, .635, 1.27), (-1.44, .635, 1.17)], [.058, .050, .036, .022, .010], "fabric", RED, 16, 20)
    trim.lathe([(.060, 0), (.072, .012), (.072, .034), (.058, .046)], "fabric", "#ffffff", 20, at=(-1.11, .635, 1.10))
    trim.ball((-1.445, .635, 1.150), .040, "fabric", "#ffffff", 14, 8)
    # A racing number on both sides.
    for s in (-1, 1):
        for k in range(9):
            solid(trim, [(-.95 + .20 * k, .30), (-.91 + .20 * k, .36), (-.81 + .20 * k, .36), (-.85 + .20 * k, .30)], *sorted((s * .6345, s * .640)), .002, "gloss", WHITE_ if k % 2 else SUN)
    for x in (-.875, .875):
        trim.cyl((x, -.58, .13), (x, .58, .13), .016, "steel", SOOT, 12)
        for s in (-1, 1):
            solid(trim, [(x - .03, .12), (x - .05, .27), (x + .05, .27), (x + .03, .12)], *sorted((s * .49, s * .505)), .004, "steel", BRASS)
    q = Part()
    tyre(q, .13, .095, .078, "slick", SOOT, wall="#ffffff")
    rim(q, .078, .080, "moon", BRASS, SOOT)
    r.wheels(q, [(.875, -.59, .13), (.875, .59, .13), (-.875, -.59, .13), (-.875, .59, .13)])
    r.seat(-.28, 0, .665, 6, True)
    r.grasp("Wheel", .60, 0, .925, .165, 53)
    r.guest(-.74, -.28, .72, 4)
    r.guest(-.74, .10, .72, 4)
    r.dog(.42, 0, .69, .6, "Seat")


def bear(p, at, s, yaw=0.):
    """A teddy bear that sits, s metres high."""
    q, F, L = Part(), "#b9793f", "#f0d9ae"
    dome(q, (0, 0, .30), (.20, .22, .28), "fabric", F, seg=20, rows=12)
    dome(q, (.10, 0, .28), (.12, .14, .19), "fabric", L, seg=18, rows=10)
    dome(q, (.02, 0, .72), (.19, .21, .19), "fabric", F, seg=20, rows=12)
    dome(q, (.17, 0, .67), (.10, .10, .075), "fabric", L, seg=16, rows=10)
    dome(q, (.265, 0, .70), (.025, .035, .024), "rubber", INK, seg=12, rows=6)
    for u in (-1, 1):
        dome(q, (-.01, u * .16, .88), (.05, .075, .075), "fabric", F, seg=14, rows=8)
        dome(q, (.030, u * .16, .88), (.025, .045, .045), "fabric", L, seg=12, rows=6)
        dome(q, (.185, u * .080, .765), (.018, .020, .022), "rubber", INK, seg=10, rows=6)
        limb(q, [(.02, u * .19, .48), (.12, u * .28, .36), (.20, u * .27, .24)], [.075, .070, .065], "fabric", F, 14, 9)
        limb(q, [(.05, u * .13, .10), (.24, u * .19, .09), (.36, u * .21, .11)], [.095, .085, .080], "fabric", F, 14, 9)
        dome(q, (.425, u * .215, .12), (.022, .065, .070), "fabric", L, seg=14, rows=8)
    limb(q, [(.165, -.07, .56), (.19, 0, .54), (.165, .07, .56)], [.035, .016, .035], "fabric", RED, 10, 9)
    p.put(q, (at,), yaw=yaw, scale=s)


def Sneeuwscooter(r):
    """Two skis in front, a rubber track behind, and a windscreen to hide behind."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    BLACK, GREY = "#202328", "#5b6168"
    # The bonnet: one sharp-nosed shape, split by a black band with the lamps in it.
    body = [(-.42, .20, .30, .62, 3, 3), (-.25, .255, .27, .70, 3, 3), (.05, .315, .25, .82, 2.8, 3), (.35, .345, .25, .86, 2.6, 3), (.62, .335, .27, .80, 2.5, 3), (.90, .285, .30, .67, 2.3, 2.8), (1.12, .190, .34, .54, 2.1, 2.4), (1.24, .080, .38, .465, 2, 2), (1.262, .010, .41, .435, 2, 2)]
    xs = np.linspace(-.42, 1.262, 46)
    rows = []
    for x, (w, lo, hi, a, b) in zip(xs, lerp(xs, body)):
        o = oval(w, (hi - lo) / 2, a, 48, b)
        rows.append(np.stack([np.full(48, x), o[:, 0], o[:, 1] + (hi + lo) / 2], 1))
    band = lambda c: max(.40 + .06 * min(1., max(0., (c[0] - .55) / .3)) - c[2], min(abs(c[1]) - .10 - .11 * max(0, .75 - c[0]), .78 - c[0], c[0] - .22, .030 * min(1., (c[0] - .20) / .25) - abs(c[2] - (.62 + .16 * (.75 - c[0])))), -.36 - c[0])
    split(coat, trim, rows, band, "gloss", BLACK)
    for s in (-1, 1):
        # Vents with lamellae, side lamps under eyelids.
        for k in range(5):
            x = .10 + .055 * k
            trim.pipe([(x, s * .325, .47), (x + .045, s * .338, .56)], .010, "rubber", INK, 8)
        dome(trim, (1.000, s * .175, .575), (.120, .060, .036), "glow", "#fff6d8", R=np.array([[math.cos(.5), s * math.sin(.5) * 1., 0], [-s * math.sin(.5), math.cos(.5), 0], [0, 0, 1.]]), seg=20, rows=10)
        limb(trim, [(1.13, s * .10, .600), (1.02, s * .19, .632), (.86, s * .26, .650)], [.008, .017, .006], "gloss", BLACK, 10, 12)
        # Running boards with teeth, and an edge to put his foot against.
        solid(trim, [(-1.02, .215), (-1.02, .240), (.30, .240), (.42, .30), (.43, .275), (.31, .215)], *sorted((s * .20, s * .43)), .008, "steel", GREY)
        for x in np.linspace(-.95, .22, 14):
            trim.box(x - .012, x + .012, *sorted((s * .24, s * .41)), .238, .252, "rubber", INK, .003)
        limb(trim, [(.20, s * .42, .245), (.36, s * .425, .33), (.40, s * .36, .44)], [.014] * 3, "rubber", INK, 10, 10)
        solid(coat, [(-.98, .245), (-.98, .42), (-.86, .47), (-.30, .47), (-.22, .28), (-.30, .245)], *sorted((s * .205, s * .228)), .010)
        badge(trim, [(-.26, -.045), (.20, -.045), (.30, .055), (-.16, .055)], (-.62, s * .2285, .365), (0, s, 0), .004, "gloss", BLACK)
        write_on(trim, "SNEEUW", (-.62 - .0 * s, s * .2325, .345), (s * 1., 0, 0) if s > 0 else (-1., 0, 0), (0, 0, 1), .085, .003, "gloss", "#ffffff")
    # The seat.
    line = cr([(-1.06, 0, .66), (-.95, 0, .665), (-.62, 0, .645), (-.34, 0, .66), (-.16, 0, .70)], 22)
    wide = lerp(np.linspace(0, 1, 22), [(0, .13), (.15, .165), (.55, .150), (.85, .115), (1, .085)])[:, 0]
    skin(trim, [np.stack([np.full(28, c[0]), o[:, 0], o[:, 1] + c[2] - .075], 1) for c, w in zip(line, wide) for o in [oval(w, .075, 4.5, 28)]], "fabric", "#26292e")
    trim.pipe([(c[0], -w - .002, c[2] - .03) for c, w in zip(line, wide)], .005, "gloss", "#8ee000", 6)
    trim.pipe([(c[0], w + .002, c[2] - .03) for c, w in zip(line, wide)], .005, "gloss", "#8ee000", 6)
    pad(trim, -1.16, -1.05, -.13, .13, .66, .92, .04, "fabric", "#26292e")
    solid(trim, [(-1.10, .30), (-1.12, .56), (-1.00, .60), (-.30, .58), (-.30, .46), (-1.02, .44)], -.19, .19, .02, "gloss", BLACK)
    glowdot(trim, (-1.135, -.10, .52), (-1, 0, 0), .034, "#ff2a1c")
    glowdot(trim, (-1.135, .10, .52), (-1, 0, 0), .034, "#ff2a1c")
    solid(trim, [(-1.15, .10), (-1.10, .46), (-1.085, .46), (-1.135, .10)], -.21, .21, .005, "rubber", INK)
    trim.pipe(cr([(-1.06, -.17, .60), (-1.24, -.15, .62), (-1.27, 0, .62), (-1.24, .15, .62), (-1.06, .17, .60)], 24), .014, "steel", CHROME, 10)
    # The track: a flat loop round four wheels, with cleats that run.
    loop = []
    for cx, cz, rr, a0, a1 in ((.06, .165, .125, 90, -80), (-.98, .165, .125, -100, -270)):
        for t in np.radians(np.linspace(a0, a1, 14)):
            loop.append((cx + rr * math.cos(t), cz + rr * math.sin(t)))
    for a, b in ((0, 1.),):
        L3 = [(x, 0, z) for x, z in loop]
        trim.sweep(np.array(L3), rect(-.185, .185, -.014, .014), "rubber", INK, True, True, up=None) if False else None
    outer = np.array(loop)
    c = np.array([-.46, .165])
    inn = outer - (outer - np.column_stack([np.clip(outer[:, 0], -.98, .06), np.full(len(outer), .165)])) / .125 * .020
    rows = [np.array([(outer[i][0], y, outer[i][1]) for y in (-.185, .185)] + [(inn[i][0], y, inn[i][1]) for y in (.185, -.185)]) for i in list(range(len(outer))) + [0]]
    q = Part()
    m = np.array(rows)
    for e in range(4):
        a, b_ = m[:, e], m[:, (e + 1) % 4]
        q.sheet(np.stack([a, b_], 1), "rubber", INK, two=True, smooth=False)
    trim.merge(q)
    lugs = r.part("Rups", at=(0, 0, 0), move="slide", axis=(-1, 0, 0), amount=.1154, rate=1.)
    for k in range(10):
        x = .02 - .1154 * k
        solid(lugs, [(x - .018, .046), (x - .012, .010), (x + .012, .010), (x + .018, .046)], -.180, .180, .006, "rubber", "#2c3035")
    for x, rr in ((.06, .095), (-.24, .055), (-.50, .055), (-.76, .055), (-.98, .095)):
        for s in (-1, 1):
            trim.cyl((x, s * .10, .165 if rr > .06 else .110), (x, s * .15, .165 if rr > .06 else .110), rr, "gloss", "#8ee000" if rr > .06 else GREY, 24)
            trim.cyl((x, s * .14, .165 if rr > .06 else .110), (x, s * .155, .165 if rr > .06 else .110), rr * .35, "steel", CHROME, 14)
    solid(trim, [(-.90, .10), (-.90, .135), (-.02, .135), (.02, .10)], -.10, .10, .010, "steel", GREY)
    # The skis turn with the handlebars.
    for s, name in ((-1, "SkiL"), (1, "SkiR")):
        p = r.part(name, at=(.86, s * .475, .20), move="steer", axis=(-.26, 0, .96), amount=1.)
        L = cr([(.33, s * .475, .022), (.60, s * .475, .014), (.95, s * .475, .014), (1.22, s * .475, .030), (1.38, s * .475, .095), (1.46, s * .475, .190)], 26)
        w = lerp(np.linspace(0, 1, 26), [(0, .050), (.1, .070), (.6, .070), (.9, .055), (1, .030)])[:, 0]
        skin(p, [np.stack([np.full(16, a[0]), a[1] + o[:, 0], a[2] + o[:, 1]], 1) for a, b in zip(L, w) for o in [oval(b, .013, 4, 16)]], "gloss", "#8ee000")
        p.pipe(cr([(1.40, s * .475, .13), (1.36, s * .475, .21), (1.22, s * .475, .20), (1.10, s * .475, .05)], 14), .012, "gloss", BLACK, 10)
        solid(p, [(.72, .025), (.80, .15), (.90, .15), (1.00, .025)], *sorted((s * .445, s * .505)), .010, "gloss", BLACK)
        p.pipe([(.86, s * .475, .13), (.80, s * .455, .33)], .026, "steel", SILVER, 14)
        for z in (.38, .28):
            trim.pipe([(.80, s * .445, z), (.62, s * .22, z + .05)], .014, "gloss", "#e23b3b", 10)
            trim.pipe([(.80, s * .445, z), (.92, s * .20, z + .05)], .014, "gloss", "#e23b3b", 10)
        coil(trim, (.80, s * .425, .34), (.74, s * .24, .62), .034, .007, 6, "gloss", SUN)
        trim.pipe([(.80, s * .425, .34), (.74, s * .24, .62)], .013, "steel", CHROME, 10)
    # Handlebars on a post, a screen, dials.
    b = r.part("Stuur", at=(.10, 0, .84), move="steer", axis=(-.42, 0, .91), amount=1.)
    limb(b, [(.13, 0, .78), (.06, 0, .92)], [.035, .030], "rubber", INK, 14)
    bars(b, .055, .945, .335, .03, .085, grip="#8ee000")
    pad(b, .01, .10, -.09, .09, .93, .985, .02, "rubber", INK)
    gauge(trim, (.215, -.075, .875), (-.85, 0, .52), .046, -.7)
    gauge(trim, (.215, .075, .875), (-.85, 0, .52), .046, .4)
    solid(trim, [(.20, .80), (.215, .915), (.27, .905), (.30, .82)], -.15, .15, .014, "rubber", INK)
    pane = r.part("Ruit", clear=True)
    G = np.array([[(.44 - .24 * v - .16 * abs(u) ** 2.2, u * (.30 - .06 * v), .845 + .36 * v - .06 * v * abs(u) ** 2.4 - .04 * abs(u) ** 2 * (1 - v)) for u in np.linspace(-1, 1, 15)] for v in np.linspace(0, 1, 8)])
    pane.sheet(G, "glass", "#9fd6b0", two=True)
    trim.pipe(G[-1], .007, "rubber", INK, 8)
    # A whip with a flag, so that they see him behind a bank of snow.
    trim.pipe([(-1.12, -.16, .62), (-1.16, -.16, 1.2), (-1.24, -.16, 1.75)], .006, "steel", SILVER, 6)
    F = np.array([[(-1.232 - .30 * u, -.16, 1.70 - .06 * u + (v - .5) * .19 * (1 - .9 * u)) for v in (0, .5, 1)] for u in np.linspace(0, 1, 10)])
    C = np.array([[np.append(rgb("#ff7a1a")[:3], 1 - u ** 1.1 * .7) for _ in range(2)] for u in np.linspace(0, 1, 9)])
    trim.sheet(F, "cloth", C, two=True)
    r.wheels(Part(), [(.95, -.475, .12), (.95, .475, .12), (-.95, -.19, .12), (-.95, .19, .12)], "Geen")
    r.seat(-.42, 0, .655, 3, True)
    r.grasp("Bars", -.03, 0, .975, .30, 25, .10, .31, .262, .8)
    r.guest(-.84, 0, .668, 2, "Behind")
    r.dog(-.80, 0, .67)


def Slee(r):
    """Ash wood bent by steam, two irons, a sheepskin and a bell."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    ASH, IRON = "#e2b679", "#6f767d"
    for s in (-1, 1):
        y = s * .235
        L = cr([(-.68, y, .050), (-.60, y, .034), (0, y, .030), (.42, y, .034), (.58, y, .070), (.68, y, .160), (.70, y, .280), (.64, y, .385), (.54, y, .415), (.47, y, .375)], 46)
        trim.sweep(L, rrect(-.016, .016, -.017, .017, .006, 3), "wood", ASH, True)
        trim.sweep(L[:30] + [0, 0, -.0195], rrect(-.013, .013, -.003, .003, .002, 2), "steel", IRON, True)
        # Upright posts and a rail under the seat.
        for x in (-.50, -.10, .30):
            solid(trim, [(x - .020, .045), (x - .016, .255), (x + .016, .255), (x + .020, .045)], y - .013, y + .013, .006, "wood", ASH)
            trim.cyl((x, y - s * .02, .235), (x, y + s * .018, .235), .008, "steel", "#d9a441", 10)
        solid(coat, [(-.62, .250), (-.62, .285), (.46, .285), (.50, .268), (.46, .250)], y - .016, y + .016, .007)
        trim.pipe([(.30, y, .06), (.60, y, .30)], .009, "steel", IRON, 8)
    # Slats, painted, with round heads.
    for k, y in enumerate(np.linspace(-.205, .205, 6)):
        q = coat
        solid(q, [(-.64, y - .028), (-.655, y), (-.64, y + .028), (.44, y + .028), (.465, y), (.44, y - .028)], .286, .304, .006, axis="z")
        for x in (-.50, -.10, .30):
            trim.lathe([(.009, 0), (.008, .003), (.002, .004)], "steel", "#d9a441", 10, at=(x, y, .304))
    for x in (-.50, -.10, .30):
        trim.box(x - .020, x + .020, -.25, .25, .255, .286, "wood", ASH, .006)
    trim.cyl((.62, -.255, .385), (.62, .255, .385), .016, "wood", ASH, 14)
    # A back rest of bent wood, so that a second one does not fall off.
    trim.sweep(cr([(-.60, -.225, .30), (-.655, -.225, .46), (-.675, -.17, .545), (-.68, 0, .565), (-.675, .17, .545), (-.655, .225, .46), (-.60, .225, .30)], 34), rrect(-.012, .012, -.014, .014, .005, 3), "wood", ASH, True)
    for y in (-.11, 0, .11):
        solid(trim, [(-.615, .30), (-.665, .53), (-.650, .535), (-.60, .305)], y - .020, y + .020, .005, "wood", ASH)
    # A sheepskin: soft curls.
    rng = np.random.default_rng(2)
    wool = Part().ball((0, 0, 0), 1, "fabric", "#fbf6ea", 10, 6)
    pts = []
    for k in range(240):
        x, y = rng.uniform(-.56, .20), rng.uniform(-.205, .205)
        e = ((x + .18) / .39) ** 4 + (y / .205) ** 4
        if e < 1:
            pts.append((x, y, .318 + .012 * (1 - e) + rng.uniform(0, .010), rng.uniform(.026, .042)))
    a = np.array(pts)
    trim.put(wool, a[:, :3], scale=np.column_stack([a[:, 3] * 1.15, a[:, 3] * 1.15, a[:, 3] * .62]))
    pad(trim, -.55, .18, -.19, .19, .303, .325, .010, "fabric", "#efe6d2")
    # The rope he holds, knotted to the horns; a lantern and a bell.
    rope = cr([(.60, -.235, .39), (.48, -.215, .50), (.26, -.13, .60), (.12, -.05, .635), (.09, 0, .64), (.12, .05, .635), (.26, .13, .60), (.48, .215, .50), (.60, .235, .39)], 60)
    trim.pipe(rope, .010, "fabric", RED, 8)
    for s in (-1, 1):
        trim.ball((.605, s * .235, .392), .022, "fabric", RED, 12, 8)
    lamp(trim, (.665, 0, .335), (1, 0, -.05), .050, "#ffd98a", "#d9a441", shell="#d9a441")
    trim.pipe([(.62, 0, .385), (.645, 0, .36)], .008, "steel", "#d9a441", 8)
    bell = r.part("Bel", at=(.62, -.12, .37), move="sway", axis=(1, 0, 0), amount=.35, rate=9.)
    bell.lathe([(.034, -.060), (.030, -.052), (.022, -.022), (.012, -.008), (.002, -.005)], "steel", "#e8bb4c", 20, at=(.62, -.12, .372))
    bell.ball((.62, -.12, .312), .010, "steel", SOOT, 10, 6)
    r.wheels(Part(), [(.45, -.235, .03), (.45, .235, .03), (-.45, -.235, .03), (-.45, .235, .03)], "Geen")
    r.seat(-.22, 0, .350, 6, False)
    r.grasp("Levers", .115, 0, .635, .055, 0, .42, .20, .33, .3)
    r.guest(-.50, 0, .350, 4, "Behind")
    r.dog(.20, 0, .32, 0, "Seat")


def Hovercraft(r):
    """A round rubber skirt full of air, a cockpit like a rally boat and two big fans with rudders behind them."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    NAVY_, GREY = "#1d2a44", "#4a525c"
    n = 72
    def ring(k, z, dx=0., p=3.4):
        o = oval(2.62 * k, 1.36 * (k if k > .5 else k), p, n)
        x = o[:, 0]
        # The bow is rounder than the stern.
        y = o[:, 1] * (1 - .20 * np.clip(x / 2.62, 0, 1) ** 2.2)
        return np.column_stack([x + dx, y, np.full(n, z) if np.isscalar(z) else z])
    # The skirt: a fat bag with fingers under it.
    rows = [ring(.845, .02), ring(.885, .10), ring(.975, .22), ring(1.015, .33), ring(1.02, .42), ring(.99, .51), ring(.945, .56)]
    q = np.array(rows)
    wob = np.where(np.arange(n) % 2 == 0, 1., -1.)
    for i, amp in enumerate((.030, .034, .020, .008, 0, 0, 0)):
        d = q[i] - [0, 0, q[i][0][2]]
        L = np.linalg.norm(d[:, :2], axis=1)[:, None]
        q[i][:, :2] += d[:, :2] / L * (wob * amp)[:, None]
    skin(trim, q, "rubber", "#2a2d31", True)
    trim.pipe(ring(.957, .555), .030, "gloss", "#f4c21c", 10, loop=True)
    # The deck.
    deck = [ring(.93, .55), ring(.94, .62), ring(.925, .70), ring(.88, .735), ring(.60, .75), ring(.01, .755)]
    skin(coat, deck, caps=False)
    trim.pipe(ring(.937, .640), .016, "gloss", WHITE_, 8, loop=True)
    # The nose over the cockpit: a wedge with a scoop, a windscreen behind.
    nose = [(.42, .74, .72, 1.02, 4, 6), (.75, .72, .72, 1.05, 4, 6), (1.20, .62, .72, .985, 3.4, 6), (1.70, .46, .72, .875, 3, 5), (2.05, .25, .72, .80, 2.4, 4), (2.16, .03, .73, .75, 2, 3)]
    hull(coat, np.linspace(.42, 2.16, 24), nose, n=40)
    for s in (-1, 1):
        # Sides of the cockpit.
        solid(coat, [(-.98, .74), (-.98, 1.06), (-.88, 1.10), (.30, 1.04), (.60, 1.00), (.62, .74)], *sorted((s * .70, s * .765)), .024)
        trim.pipe(cr([(-.95, s * .733, 1.09), (-.3, s * .733, 1.075), (.44, s * .733, 1.025)], 12), .022, "rubber", INK, 10)
        # Rails along the deck, a buoy, cleats, numbers.
        L = cr([(1.75, s * .72, .74), (1.70, s * .75, .95), (1.0, s * .99, .97), (.1, s * 1.09, .97), (-.7, s * 1.10, .97), (-.78, s * 1.10, .74)], 40)
        trim.pipe(L, .014, "steel", CHROME, 10)
        for x, y in ((1.0, .99), (.1, 1.09)):
            trim.cyl((x, s * y, .74), (x, s * y, .97), .011, "steel", CHROME, 8)
        lamp(trim, (1.90, s * .30, .93), (1, 0, -.04), .075, "#fff6d8", CHROME, shell=NAVY_)
        trim.cyl((1.86, s * .30, .80), (1.86, s * .30, .88), .018, "steel", SOOT, 10)
        glowdot(trim, (-2.38, s * .80, .68), (-1, 0, 0), .050, "#ff2a1c")
        # Stripes over the nose.
        rowsS = []
        for x, (w, lo, hi, a, b) in zip(np.linspace(.60, 2.08, 26), lerp(np.linspace(.60, 2.08, 26), nose)):
            f = []
            for y in (s * .10 * min(1, w / .30), s * .20 * min(1, w / .30)):
                zz = (hi + lo) / 2 + (hi - lo) / 2 * max(0, 1 - abs(y / w) ** a) ** (1 / a)
                f.append((x, y, zz + .003))
            rowsS.append(f if s > 0 else f[::-1])
        trim.sheet(np.array(rowsS), "gloss", WHITE_, two=True)
    solid(coat, [(-.74, .74), (-.74, 1.02), (-.60, 1.13), (.60, 1.13), (.74, 1.02), (.74, .74)], -1.05, -.97, .03, axis="x")
    trim.box(-.98, .46, -.71, .71, .752, .772, "rubber", INK, .004)
    # Seats side by side, the dash and the wheel.
    for y in (-.34, .34):
        pad(trim, -.70, -.16, y - .24, y + .24, .78, .96, .06, "fabric", "#e9e4d8")
        solid(trim, [(-.86, .84), (-.94, 1.36), (-.86, 1.40), (-.76, 1.36), (-.66, .90)], y - .23, y + .23, .055, "fabric", "#e9e4d8")
        for t in (-.10, 0, .10):
            trim.pipe([(-.22, y + t, .963), (-.60, y + t, .962), (-.688, y + t, 1.0), (-.768, y + t, 1.34)], .006, "gloss", "#f2542d", 6)
    solid(trim, [(.36, .78), (.30, 1.06), (.40, 1.15), (.72, 1.09), (.74, .80)], -.70, .70, .030, "gloss", NAVY_)
    for y, rr in ((-.48, .060), (-.33, .060), (-.18, .038), (.0, .038), (.18, .060), (.36, .038)):
        gauge(trim, (.325, y, 1.075), (-.85, 0, .30), rr, y * 3)
    steer = r.part("Stuur", at=(.17, -.34, 1.10), move="steer", axis=(-.86, 0, .50), amount=2.)
    steering(steer, .165, .016, INK, 3, "#f2542d", .52, "rubber", (.17, -.34, 1.10))
    trim.pipe([(.38, -.34, .99), (.19, -.34, 1.09)], .022, "rubber", INK, 10)
    pane = r.part("Ruit", clear=True)
    G = np.array([[(.74 - .30 * v - .26 * abs(u) ** 2.4, u * (.74 - .07 * v), 1.01 + .40 * v - .05 * v * abs(u) ** 2) for u in np.linspace(-1, 1, 19)] for v in np.linspace(0, 1, 7)])
    pane.sheet(G, "glass", "#a9d4e4", two=True)
    trim.pipe(G[-1], .013, "steel", CHROME, 10)
    # Two fans in their rings, on a frame, each with its rudders.
    for s, name in ((-1, "FanL"), (1, "FanR")):
        c = np.array([-1.78, s * .66, 1.45])
        prof = [(.60, .17), (.585, .06), (.590, -.17), (.605, -.19), (.625, -.17), (.660, .06), (.655, .16), (.63, .195), (.60, .17)]
        q = Part()
        q.lathe(prof, "gloss", WHITE, 56)
        coat.put(q, (c,), R=FW)
        q = Part()
        q.lathe([(.664, .02), (.670, .03), (.670, .07), (.660, .08)], "gloss", "#f4c21c", 56)
        trim.put(q, (c,), R=FW)
        for a in np.linspace(0, 2 * PI, 7)[:-1]:
            trim.cyl(c + [.06, .09 * math.cos(a), .09 * math.sin(a)], c + [.06, .60 * math.cos(a), .60 * math.sin(a)], .010, "steel", GREY, 8)
        for k in (.22, .36, .49):
            trim.pipe([c + [.075, k * math.cos(t), k * math.sin(t)] for t in np.linspace(0, 2 * PI, 41)[:-1]], .0055, "steel", CHROME, 6, loop=True)
        trim.cyl(c + [-.10, 0, 0], c + [.09, 0, 0], .085, "gloss", SOOT, 24, r2=.050)
        f = r.part(name, at=tuple(c - [.06, 0, 0]), move="spin", axis=(1, 0, 0), amount=10., rate=46. * -s)
        for k in range(6):
            a = 2 * PI * k / 6
            rr = np.linspace(.07, .570, 9)
            blade = []
            for t in rr:
                tw = 1.05 - 1.15 * (t - .07)
                w = .075 + .045 * math.sin((t - .07) / .5 * PI)
                o = oval(w, .010, 2, 14)
                P = np.stack([-.06 + o[:, 0] * math.sin(tw) * .9 + o[:, 1] * math.cos(tw), o[:, 0] * math.cos(tw) - o[:, 1] * math.sin(tw), np.full(14, t)], 1)
                blade.append(np.stack([P[:, 0], P[:, 1] * math.cos(a) - P[:, 2] * math.sin(a), P[:, 1] * math.sin(a) + P[:, 2] * math.cos(a)], 1) + c)
            skin(f, blade, "gloss", "#23272d" if k % 2 else "#f4c21c")
        q = Part()
        q.lathe([(.10, -.07), (.10, .02), (.07, .07), (.002, .085)], "gloss", RED, 24)
        f.put(q, (c - [.06, 0, 0],), R=FW)
        limb(trim, [(-1.70, s * .66, .74), (-1.76, s * .66, .86)], [.16, .10], "gloss", NAVY_, 20)
        for y in (-.30, .30):
            trim.pipe([(-1.5, s * .66 + y, .74), (-1.80, s * .66 + y * 1.1, .93)], .022, "steel", GREY, 10)
        for j, y in enumerate((-.24, .24)):
            v = r.part("Roer%d%s" % (j, name[-1]), at=(-2.02, s * .66 + y, 1.45), move="steer", axis=(0, 0, 1), amount=-.75)
            solid(v, [(-2.36, .98), (-2.40, 1.45), (-2.36, 1.92), (-2.06, 1.97), (-2.0, 1.90), (-2.0, 1.00), (-2.06, .93)], s * .66 + y - .016, s * .66 + y + .016, .014, "gloss", WHITE_)
            solid(v, [(-2.365, 1.55), (-2.35, 1.75), (-2.02, 1.75), (-2.02, 1.55)], s * .66 + y - .0185, s * .66 + y + .0185, .002, "gloss", "#f2542d")
            trim.cyl((-2.02, s * .66 + y, .86), (-2.02, s * .66 + y, .96), .014, "steel", CHROME, 8)
    solid(trim, [(-1.30, .78), (-1.30, 1.10), (-1.20, 1.18), (.0 - 1.02, 1.12), (-1.02, .78)], -.58, .58, .03, "gloss", SOOT)
    for y in np.linspace(-.45, .45, 9):
        trim.box(-1.27, -1.05, y - .012, y + .012, 1.14, 1.185, "steel", STEEL, .004)
    # Lifebuoy and an aerial with a flag.
    q = Part()
    a = np.linspace(0, 2 * PI, 49)[:-1]
    rr = Part()
    for k in range(8):
        t = np.linspace(k * PI / 4, (k + 1) * PI / 4, 9)
        rr.pipe([(.19 * math.cos(u), .19 * math.sin(u), 0) for u in t], .052, "gloss", WHITE_ if k % 2 else RED, 14)
    trim.put(rr, ((1.02, -.93, .86),), R=aim((0, -1, .35)))
    trim.pipe([(-1.0, .80, 1.05), (-1.03, .80, 1.7), (-1.10, .80, 2.35)], .007, "steel", SILVER, 6)
    F = np.array([[(-1.095 - .42 * u, .80, 2.30 - .06 * u + (v - .5) * .26) for v in (0, .5, 1)] for u in np.linspace(0, 1, 12)])
    C = np.array([[np.append(rgb("#ffffff" if v else "#f2542d")[:3], 1 - .75 * u) for v in (0, 1)] for u in np.linspace(0, 1, 11)])
    trim.sheet(F, "cloth", C, two=True)
    r.wheels(Part(), [(1.5, -1.1, .3), (1.5, 1.1, .3), (-1.5, -1.1, .3), (-1.5, 1.1, .3)], "Geen")
    r.seat(-.44, -.34, .965, 8, True)
    r.grasp("Wheel", .17, -.34, 1.10, .165, 30)
    r.guest(-.44, .34, .965, 8)
    r.dog(1.30, 0, .98)


def Badeend(r):
    """The biggest rubber duck there is, with a seat in its back."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    ORANGE = "#ff8a1f"
    n = 56
    # The body, widest behind the middle, the tail turned up.
    body = [(-1.62, .03, 1.18, 1.26, 2, 2), (-1.55, .16, .98, 1.27, 2, 2), (-1.38, .42, .60, 1.20, 2, 2.2), (-1.05, .86, .16, 1.10, 2.1, 2.4), (-.60, 1.13, -.14, 1.08, 2.2, 2.6), (0, 1.24, -.26, 1.12, 2.2, 2.7), (.55, 1.14, -.22, 1.20, 2.1, 2.6), (.98, .86, -.04, 1.16, 2, 2.4), (1.25, .52, .22, .98, 2, 2.2), (1.38, .20, .46, .76, 2, 2), (1.41, .02, .58, .64, 2, 2)]
    hull(coat, np.concatenate([np.linspace(-1.62, -1.40, 7), np.linspace(-1.36, 1.20, 30), np.linspace(1.24, 1.41, 7)]), body, n=n)
    # Neck and head in one, so that there is no seam.
    neck = cr([(.62, 0, .88), (.66, 0, 1.10), (.72, 0, 1.28), (.80, 0, 1.50), (.86, 0, 1.76), (.86, 0, 2.02), (.84, 0, 2.26), (.83, 0, 2.38), (.83, 0, 2.42)], 40)
    rad = [v[0] for v in lerp(np.linspace(0, 1, 40), [(0, .74), (.12, .62), (.22, .545), (.32, .60), (.48, .70), (.64, .68), (.80, .50), (.92, .24), (1, .01)])]
    rows = []
    a = np.arange(n) / n * 2 * PI
    for c, q in zip(neck, rad):
        rows.append(np.stack([c[0] + q * np.cos(a) * 1.02, q * .96 * np.sin(a), np.full(n, c[2])], 1))
    skin(coat, rows, caps=False)
    # Wings that flap when it quacks.
    for s, name in ((-1, "VleugelL"), (1, "VleugelR")):
        w = r.part(name, at=(.30, s * 1.10, .72), move="act", axis=(1, 0, 0), amount=-s * .95, rate=3., coat=True)
        rows = []
        for t in np.linspace(0, 1, 16):
            x = .42 - 1.22 * t
            h = .30 * math.sin(PI * min(1, .12 + t * 1.02)) ** .6 * (1 - .45 * t) + .01
            o = oval(.075 * math.sin(PI * min(1, .10 + t * .92)) ** .6 + .006, h, 2, 24)
            rows.append(np.stack([np.full(24, x), s * (1.155 + .055 * math.sin(PI * t)) + o[:, 0], .70 + .22 * t ** 1.6 + o[:, 1]], 1))
        skin(w, rows)
        for k in range(3):
            q = Part()
            z = .60 + .12 * k
            L = cr([(-.18 - .06 * k, s * 1.262, z), (-.46, s * 1.262, z + .03), (-.70 + .03 * k, s * 1.235, z + .13)], 12)
            r.part(name + "V", at=(.30, s * 1.10, .72), move="act", axis=(1, 0, 0), amount=-s * .95, rate=3.).pipe(L, .016, "gloss", "#e8a800", 8)
    # The beak: the upper half is fixed, the lower one opens.
    up = [(1.40, .30, 1.60, 1.84, 2, 6), (1.52, .33, 1.62, 1.81, 2, 6), (1.68, .335, 1.645, 1.775, 2, 6), (1.84, .27, 1.67, 1.765, 2, 6), (1.94, .14, 1.69, 1.755, 2, 4), (1.97, .02, 1.705, 1.735, 2, 2)]
    hull(trim, np.linspace(1.40, 1.97, 18), up, "gloss", ORANGE, 32)
    for s in (-1, 1):
        dome(trim, (1.60, s * .10, 1.782), (.030, .014, .012), "rubber", "#7a3a08", seg=12, rows=6)
    j = r.part("Snavel", at=(1.38, 0, 1.62), move="act", axis=(0, 1, 0), amount=.42, rate=1.)
    low = [(1.36, .26, 1.50, 1.615, 6, 2), (1.55, .29, 1.51, 1.63, 6, 2), (1.72, .25, 1.54, 1.645, 6, 2), (1.84, .12, 1.585, 1.655, 4, 2), (1.87, .02, 1.62, 1.65, 2, 2)]
    hull(j, np.linspace(1.36, 1.87, 16), low, "gloss", "#f57a10", 30)
    dome(trim, (1.42, 0, 1.625), (.16, .22, .05), "gloss", "#c0392b", seg=20, rows=8)
    # Eyes with a gleam, and blushing cheeks.
    for s in (-1, 1):
        d = np.array([.80, s * .60, .10])
        d /= np.linalg.norm(d)
        c = np.array([.86, 0, 1.94]) + d * np.array([.66, .64, .66])
        dome(trim, c, (.060, .165, .205), "gloss", "#ffffff", R=aim_x(d), seg=28, rows=14)
        dome(trim, c + d * .030 + [0, -s * .010, -.01], (.048, .110, .145), "gloss", "#16181c", R=aim_x(d), seg=24, rows=12)
        dome(trim, c + d * .064 + [.0, -s * .035, .055], (.020, .036, .044), "gloss", "#ffffff", R=aim_x(d), seg=14, rows=8)
        e = np.array([.62, s * .78, -.18])
        e /= np.linalg.norm(e)
        dome(trim, np.array([.86, 0, 1.80]) + e * np.array([.685, .665, .69]), (.016, .115, .085), "gloss", "#ff9d4d", R=aim_x(e), seg=20, rows=8)
    # A tuft on its head.
    for k in (-1, 0, 1):
        limb(coat, [(.42, k * .03, 2.22), (.33, k * .07, 2.38), (.18, k * .12, 2.45), (.06, k * .15, 2.40)], [.055, .050, .034, .008], "gloss", WHITE, 12, 12)
    # He rides on its head, as on an elephant: a cushion with golden tassels, and ribbons from its beak in his hands.
    hull(trim, np.linspace(.56, 1.10, 14), [(.56, .16, 2.38, 2.475, 3, 3), (.62, .235, 2.365, 2.505, 3, 3), (.82, .26, 2.375, 2.500, 3, 3), (1.02, .235, 2.345, 2.485, 3, 3), (1.10, .15, 2.35, 2.43, 3, 3)], "fabric", RED, 32)
    ring_ = [(.83 + .275 * math.copysign(abs(math.cos(t)) ** .7, math.cos(t)), .262 * math.copysign(abs(math.sin(t)) ** .7, math.sin(t)), 2.425 - .02 * math.cos(t)) for t in np.linspace(0, 2 * PI, 49)[:-1]]
    trim.pipe(ring_, .014, "gloss", SUN, 8, loop=True)
    for i in range(4):
        q = ring_[6 + 12 * i]
        limb(trim, [q, np.array(q) * [1, 1.12, 1] - [0, 0, .07], np.array(q) * [1, 1.2, 1] - [0, 0, .16]], [.016, .020, .028], "gloss", SUN, 10, 8)
    for s in (-1, 1):
        trim.pipe(cr([(1.50, s * .335, 1.735), (1.56, s * .44, 2.02), (1.44, s * .40, 2.40), (1.16, s * .20, 2.70), (1.10, s * .15, 2.715), (1.06, s * .13, 2.62)], 30), .013, "fabric", RED, 8)
        dome(trim, (1.50, s * .340, 1.735), (.035, .012, .035), "steel", "#e3b04b", seg=16, rows=8)
    # The seat in its back: a rim, a floor just under it, a red bench, a wheel.
    rim_ = [(-.42 + .56 * math.cos(t), .66 * math.sin(t), 1.10 + .012 * math.cos(2 * t)) for t in np.linspace(0, 2 * PI, 49)[:-1]]
    trim.pipe(rim_, .075, "gloss", "#ffffff", 16, loop=True)
    for k in range(4):
        t = np.linspace(k * PI / 2 + .55, k * PI / 2 + 1.05, 7)
        trim.pipe([(-.42 + .56 * math.cos(u), .66 * math.sin(u), 1.10 + .012 * math.cos(2 * u)) for u in t], .0775, "gloss", RED, 16)
    rowsF = [np.column_stack([-.42 + .53 * k * np.cos(a), .63 * k * np.sin(a), np.full(n, 1.112)]) for k in (.01, .5, 1.)]
    trim.sheet(np.array(rowsF), "rubber", "#4a2f12", closed_v=True)
    pad(trim, -.86, -.40, -.46, .46, 1.08, 1.25, .06, "fabric", RED)
    solid(trim, [(-.90, 1.10), (-1.02, 1.58), (-.94, 1.63), (-.84, 1.58), (-.74, 1.14)], -.46, .46, .06, "fabric", RED)
    for y in (-.23, 0, .23):
        trim.pipe([(-.43, y, 1.254), (-.76, y, 1.252), (-.80, y, 1.30), (-.895, y, 1.60)], .007, "gloss", "#ffffff", 6)
    solid(trim, [(.02, 1.08), (-.03, 1.36), (.06, 1.42), (.20, 1.36), (.24, 1.08)], -.30, .30, .035, "gloss", "#ffffff")
    gauge(trim, (-.020, -.18, 1.32), (-.98, 0, .20), .055, .2)
    gauge(trim, (-.020, .18, 1.32), (-.98, 0, .20), .055, -.8)
    w = r.part("Stuur", at=(-.13, 0, 1.40), move="steer", axis=(-.86, 0, .50), amount=2.2)
    steering(w, .160, .016, ORANGE, 4, "#ffffff", .52, "gloss", (-.13, 0, 1.40))
    trim.pipe([(.02, 0, 1.32), (-.12, 0, 1.39)], .020, "steel", CHROME, 10)
    # A line of rope round its middle, a flag on the tail.
    for s in (-1, 1):
        lamp(trim, (1.30, s * .42, .98), (.92, s * .30, .05), .070, "#fff6d8", CHROME, shell=ORANGE)
    trim.pipe([(-1.30, 0, 1.18), (-1.34, 0, 1.75), (-1.38, 0, 2.10)], .012, "steel", CHROME, 8)
    trim.ball((-1.38, 0, 2.12), .030, "steel", "#e3b04b", 12, 8)
    F = np.array([[(-1.375 - .46 * u, 0, 2.05 - .05 * u + (v - .5) * .30) for v in np.linspace(0, 1, 4)] for u in np.linspace(0, 1, 14)])
    C = np.array([[np.append(rgb(("#d8262c", "#ffffff", "#2f5fc4")[2 - v])[:3], 1 - .8 * u) for v in range(3)] for u in np.linspace(0, 1, 13)])
    trim.sheet(F, "cloth", C, two=True)
    # Its children.
    k = r.part("Kuiken", move="wagon", amount=8)
    duckling(k, (0, 0, -.13), .95)
    r.seat(.80, 0, 2.50, 0, True)
    r.grasp("Bars", 1.12, 0, 2.71, .16, 0, .30, .20, -.30, .7)
    r.guest(-.62, -.02, 1.262, 10)
    r.guest(-.62, .30, 1.262, 10)
    r.dog(-1.10, .0, 1.20)


def aim_x(d):
    """Turns what looks ahead (x) to the way d looks; its y stays level."""
    d = np.asarray(d, float) / np.linalg.norm(d)
    y = np.cross([0, 0, 1.], d)
    y /= np.linalg.norm(y)
    return np.stack([d, y, np.cross(d, y)], 1)


def aerofoil(chord, thick, camber=.03, n=26):
    """Points (back to front, up) round a wing section: 0 at the front edge, -chord at the back."""
    t = np.linspace(0, PI, n // 2 + 1)
    x = .5 * (1 - np.cos(t))
    y = 5 * thick * (.2969 * np.sqrt(x) - .126 * x - .3516 * x ** 2 + .2843 * x ** 3 - .1036 * x ** 4)
    m = camber * 4 * x * (1 - x)
    up = np.column_stack([-x * chord, (m + y) * chord])
    lo = np.column_stack([-x * chord, (m - y) * chord])
    return np.concatenate([up, lo[-2:0:-1]])


def wing(stations, n=26):
    """Rings of a wing. stations: (y, x of the front edge, z, chord, thickness, camber, twist)."""
    rows = []
    for y, x, z, c, th, cam, tw in stations:
        a = aerofoil(c, th, cam, n)
        rows.append(np.stack([x + a[:, 0] * math.cos(tw) + a[:, 1] * math.sin(tw), np.full(len(a), y), z + a[:, 1] * math.cos(tw) - a[:, 0] * math.sin(tw) * -1.], 1))
    return rows


def Dubbeldekker(r):
    """An aerobatic biplane with a round engine, sunbeams on the wings and two open cockpits."""
    coat, trim = r.part("Hull", coat=True), r.part("Trim")
    body = [(-3.05, .035, 1.26, 1.36, 2, 2), (-2.80, .07, 1.17, 1.42, 2, 2), (-2.2, .155, 1.05, 1.52, 2.1, 2.2), (-1.4, .27, .93, 1.64, 2.2, 2.4), (-.7, .36, .86, 1.72, 2.3, 2.6), (0, .41, .83, 1.76, 2.3, 2.6), (.8, .435, .83, 1.80, 2.2, 2.6), (1.5, .46, .88, 1.90, 2.1, 2.4), (2.0, .475, .98, 2.03, 2, 2.1), (2.16, .47, 1.07, 2.07, 2, 2)]
    xs = np.linspace(-3.05, 2.16, 64)
    # The two cockpits: the skin goes down there, a leather edge round each.
    pits = ((-.62, .42, .235), (.52, .36, .225))
    rows = []
    for x, (w, lo, hi, a, b) in zip(xs, lerp(xs, body)):
        o = oval(w, (hi - lo) / 2, a, 48, b)
        rows.append(np.stack([np.full(48, x), o[:, 0], o[:, 1] + (hi + lo) / 2], 1))
    def flash(c):
        # A white arrow along the side, from the cowling to the tail.
        m = lerp([c[0]], body)[0]
        mid = (m[1] + m[2]) / 2 + .02
        return min(.115 * (c[0] + 2.75) / 4.9 - abs(c[2] - mid), abs(c[1]) - .4 * m[0])
    split(coat, trim, rows, flash)
    top = lambda x: lerp([x], body)[0][2]
    for cx, a, b in pits:
        t = np.linspace(0, 2 * PI, 41)[:-1]
        E = np.array([(cx + a * math.cos(u), b * math.sin(u), top(cx + a * math.cos(u)) - (1 - math.sqrt(max(0, 1 - abs(b * math.sin(u) / .40) ** 2.2))) * .40 + .004) for u in t])
        trim.pipe(E, .036, "fabric", "#7a4422", 14, loop=True)
        # Dark inside, just under the edge: what is deeper nobody sees.
        c = E.mean(0)
        F = np.array([[c * (1 - k) + e * k + [0, 0, -.012] for e in E] for k in (.01, .55, 1.0)])
        trim.sheet(F, "rubber", "#17130f", closed_v=True)
    # Cushions behind his back.
    for cx, a, b in pits:
        pad(trim, cx - a - .02, cx - a + .10, -.17, .17, top(cx - a) - .10, top(cx - a) + .16, .05, "fabric", "#9a5a2e")
    # The round engine: a ring of nine cylinders inside a cowling.
    q = Part()
    q.lathe([(.50, -.14), (.545, -.10), (.575, .10), (.570, .30), (.535, .38), (.50, .375), (.49, .28), (.50, 0), (.50, -.14)], "gloss", WHITE, 60)
    coat.put(q, ((2.16, 0, 1.57),), R=FW)
    q = Part()
    q.lathe([(.577, .085), (.584, .095), (.584, .150), (.576, .160)], "gloss", SUN, 60)
    trim.put(q, ((2.16, 0, 1.57),), R=FW)
    trim.cyl((2.10, 0, 1.57), (2.22, 0, 1.57), .49, "rubber", "#15171a", 48)
    for k in range(9):
        a = 2 * PI * k / 9 + PI / 2
        d = np.array([0, math.cos(a), math.sin(a)])
        fins(trim, np.array([2.37, 0, 1.57]) + d * .17, d, .085, .225, 7, "#aeb4ba", "#4a4f55")
        trim.pipe([np.array([2.46, 0, 1.57]) + d * .16 + np.array([0, -d[2], d[1]]) * .03, np.array([2.44, 0, 1.57]) + d * .41 + np.array([0, -d[2], d[1]]) * .035], .008, "steel", CHROME, 6)
    q = Part()
    q.lathe([(.20, -.10), (.21, .06), (.17, .15), (.10, .22), (.06, .30), (.002, .31)], "steel", "#8b9299", 36)
    trim.put(q, ((2.40, 0, 1.57),), R=FW)
    # Exhausts.
    for s in (-1, 1):
        limb(trim, [(2.05, s * .40, 1.16), (1.85, s * .50, 1.03), (1.45, s * .50, .94), (1.20, s * .50, .92)], [.050, .055, .055, .050], "steel", "#a08060", 18, 18)
        trim.cyl((1.205, s * .50, .92), (1.185, s * .50, .92), .042, "rubber", "#0c0d0e", 18)
    # The propeller of varnished wood, with yellow tips.
    p = r.part("Schroef", at=(2.86, 0, 1.57), move="spin", axis=(1, 0, 0), amount=9., rate=42.)
    for k in (0, 1):
        rows = []
        rr = np.linspace(.05, 1.12, 22)
        for t in rr:
            u = t / 1.12
            w = .045 + .080 * math.sin(PI * min(1, .15 + u * .82)) ** 1.1
            tw = 1.25 - 1.0 * u
            o = oval(w, .040 * (1 - u) ** .8 + .010, 2.2, 18)
            P = np.stack([2.86 + o[:, 0] * math.sin(tw) * .5 + o[:, 1] * math.cos(tw), o[:, 0] * math.cos(tw * .72) - o[:, 1] * math.sin(tw), np.full(18, t)], 1)
            if k:
                P[:, 1:] *= -1
            rows.append(P + [0, 0, 1.57])
        skin(p, rows, "gloss", "#9a5b2a", True, lambda c: "#ffcf1a" if abs(c[2] - 1.57) > .98 else ("#6d3c18" if int((abs(c[2] - 1.57)) * 24) % 3 == 0 else None))
    q = Part()
    q.lathe([(.12, -.07), (.125, 0), (.11, .05), (.085, .14), (.045, .21), (.002, .235)], "steel", CHROME, 32)
    p.put(q, ((2.86, 0, 1.57),), R=FW)
    # Wings with round tips: sunbeams from the middle outwards.
    half = 4.15
    def plane(x0, z0, dihedral, c0, sweep, tag):
        ys = np.concatenate([np.linspace(-1, -.86, 8), np.linspace(-.80, .80, 41), np.linspace(.86, 1, 8)])
        st = []
        for v in ys:
            e = abs(v)
            k = 1. if e < .80 else math.sqrt(max(.0009, 1 - ((e - .80) / .20) ** 2.3))
            c = c0 * (.30 + .70 * k) if e < 1 else c0 * .30
            st.append((v * half, x0 - sweep * e - (c0 - c) * .38, z0 + dihedral * e, c, .115, .035, 0.))
        rows = wing(st, 28)
        def beam(p_):
            y, x = p_[1], p_[0]
            a = math.degrees(math.atan2(x - (x0 + .85), abs(y) + 1e-6))
            return min(abs(y) - .55, .09 * abs(y) * math.sin((a + 90) / 7.0 * PI))
        split(coat, trim, rows, beam)
        return rows
    plane(1.62, 2.42, .10, 1.22, .10, "boven")
    plane(1.08, 1.02, .20, 1.16, .05, "onder")
    # Struts like drops of water, and the wires between them.
    drop = np.array([(.055 * math.cos(t) * (1 if math.cos(t) > 0 else 1.6), .016 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]])
    def strut(a, b):
        a, b = np.asarray(a, float), np.asarray(b, float)
        d = b - a
        d /= np.linalg.norm(d)
        x = np.array([1., 0, 0]) - d * d[0]
        x /= np.linalg.norm(x)
        y = np.cross(d, x)
        skin(trim, [c + drop[:, :1] * x + drop[:, 1:] * y for c in (a, b)], "gloss", WHITE_)
    for s in (-1, 1):
        strut((.82, s * 2.75, 1.16), (1.32, s * 2.75, 2.47))
        strut((.20, s * 2.75, 1.17), (.72, s * 2.75, 2.48))
        strut((.80, s * 2.75, 1.20), (.72, s * 2.75, 2.46))
        strut((1.32, s * .30, 1.80), (1.36, s * .62, 2.42))
        strut((.85, s * .32, 1.76), (.76, s * .62, 2.42))
        for a, b in (((.90, s * .42, .98), (1.30, s * 2.72, 2.44)), ((.60, s * .42, .98), (.74, s * 2.72, 2.44)), ((.82, s * 2.72, 1.18), (1.34, s * .64, 2.42)), ((.22, s * 2.72, 1.18), (.78, s * .64, 2.42))):
            trim.cyl(a, b, .0055, "steel", CHROME, 5)
        # Stars on the wings.
    for y in (-3.05, 3.05):
        c = np.array([1.05, y, 2.60])
        q = Part()
        q.prism(circle(0, 0, .36, 36), 0, .006, "gloss", "#1f3f8f")
        q.prism(star(.33), .006, .012, "gloss", WHITE_)
        trim.put(q, (c,), R=np.array([[0, 1., 0], [1., 0, 0], [0, 0, 1.]]) if False else rotz(-PI / 2))
    # The tail.
    def fin(rows_, part):
        skin(part, rows_, "gloss", WHITE)
    tail_ = wing([(v * 1.45, -2.18 - .22 * abs(v) - .10 * max(0, abs(v) - .8) * 3, 1.40, .80 * (1. if abs(v) < .7 else math.sqrt(max(.01, 1 - ((abs(v) - .7) / .30) ** 2.2))) * .72 + .22, .07, 0., 0.) for v in np.linspace(-1, 1, 33)], 20)
    skin(coat, tail_, "gloss", WHITE)
    F = []
    for v in np.linspace(0, 1, 18):
        c = .95 * (1 - .28 * v) * (1. if v < .6 else math.sqrt(max(.012, 1 - ((v - .6) / .40) ** 2.2)))
        a = aerofoil(max(.05, c), .07, 0., 20)
        F.append(np.stack([-2.10 - .40 * v - (.95 * (1 - .28 * v) - c) * .4 + a[:, 0], a[:, 1], np.full(len(a), 1.36 + 1.05 * v)], 1))
    split(coat, trim, F, lambda c: min(-math.sin((c[2] - 1.36) / .105 * PI) * .03, -2.72 - c[0]))
    for s in (-1, 1):
        trim.cyl((-2.62, s * .02, 2.02), (-2.58, s * .95, 1.42), .006, "steel", CHROME, 5)
        trim.cyl((-2.62, s * .03, 1.10), (-2.58, s * .95, 1.40), .006, "steel", CHROME, 5)
    # Legs, wheels in teardrops.
    for s in (-1, 1):
        limb(trim, [(1.42, s * .30, .92), (1.46, s * .78, .40)], [.045, .035], "gloss", WHITE_, 14, squash=.6)
        limb(trim, [(.90, s * .32, .88), (1.38, s * .78, .38)], [.040, .032], "gloss", WHITE_, 14, squash=.6)
        q = [(.98, .015, .24, .30, 2, 2), (1.10, .075, .18, .40, 2, 2.4), (1.30, .115, .145, .50, 2, 3), (1.50, .120, .140, .52, 2, 3), (1.68, .085, .19, .44, 2, 2.6), (1.77, .015, .28, .34, 2, 2)]
        hull(coat, np.linspace(.98, 1.77, 22), q, n=30, lift=lambda x, s=s: (s * .84, 0))
        t = Part()
        tyre(t, .27, .13, .15, "road")
        rim(t, .15, .10, "moon", CHROME)
        trim.put(t, ((1.46, s * .84, .27),), yaw=0 if s > 0 else PI)
        glowdot(trim, (1.10, s * 4.12, 2.54), (.2, s, 0), .035, "#ff2a1c" if s < 0 else "#32e06a")
    trim.cyl((1.42, -.80, .30), (1.42, .80, .30), .028, "gloss", WHITE_, 12)
    trim.pipe(cr([(-2.55, 0, 1.12), (-2.80, 0, .82), (-2.92, 0, .66)], 9), .022, "steel", STEEL, 10)
    t = Part()
    tyre(t, .10, .06, .05, "slick")
    rim(t, .05, .05, "solid", CHROME)
    trim.put(t, ((-2.93, 0, .60),))
    trim.pipe([(-2.92, -.045, .66), (-2.93, -.045, .60)], .010, "steel", STEEL, 6)
    # Windscreens; his own dials, a stick.
    pane = r.part("Ruit", clear=True)
    for cx, a, b in pits:
        G = np.array([[(cx + a + .16 - .20 * v - .17 * abs(u) ** 2.2, u * (.215 - .035 * v), top(cx + a) - .02 - .07 * abs(u) ** 2.4 + .27 * v - .03 * v * abs(u)) for u in np.linspace(-1, 1, 13)] for v in np.linspace(0, 1, 6)])
        pane.sheet(G, "glass", "#b4dbe8", two=True)
        trim.pipe(G[-1], .009, "steel", CHROME, 8)
        solid(trim, [(cx + a - .07, top(cx + a) - .14), (cx + a - .09, top(cx + a) + .012), (cx + a + .02, top(cx + a) + .015), (cx + a + .04, top(cx + a) - .14)], -.20, .20, .012, "wood", "#7a4422")
        for y, rr in ((-.12, .042), (0, .050), (.12, .042)):
            gauge(trim, (cx + a - .092, y, top(cx + a) - .055), (-1, 0, .12), rr, y * 5)
    st = r.part("Knuppel", at=(-.40, 0, 1.40), move="steer", axis=(1, 0, 0), amount=-.45)
    st.pipe([(-.40, 0, 1.40), (-.39, 0, 1.66)], .013, "steel", CHROME, 10)
    pad(st, -.415, -.365, -.024, .024, 1.64, 1.76, .02, "rubber", INK)
    # Smoke comes out of two pipes under the belly.
    number(trim, "7", (-1.75, .245, 1.32), (-.12, 1, .02), .26)
    number(trim, "7", (-1.75, -.245, 1.32), (-.12, -1, .02), .26)
    r.seat(-.70, 0, 1.40, 6, False)
    r.grasp("Stick", -.39, 0, 1.72, 0, 0)
    r.guest(.46, 0, 1.42, 6)
    r.dog(.46, 0, 1.52, 0, "Seat")


def Tapijt(r):
    """A carpet out of a palace: rosettes, two borders and tassels. It ripples by itself (the material does that)."""
    p = r.part("Kleed", coat=False)
    HX, HY = 1.12, .80
    nx, ny = 150, 104
    X, Y = np.linspace(-HX, HX, nx + 1), np.linspace(-HY, HY, ny + 1)
    WINE, NIGHT_, GOLD, IVORY, TEAL, ROSE = "#8a1f3f", "#1c2a5a", "#e6b045", "#f6e6c4", "#1f8a86", "#e0607a"
    def colour(x, y):
        ax, ay = abs(x), abs(y)
        edge = min(HX - ax, HY - ay)
        if edge < .022:
            return GOLD
        if edge < .115:
            t = (ax if HY - ay < HX - ax else ay) / .092
            f = t - math.floor(t)
            d = abs(f - .5) + abs((edge - .068) / .092)
            return IVORY if d < .17 else TEAL if d < .36 else NIGHT_
        if edge < .135:
            return GOLD
        if edge < .185:
            t = (ax if HY - ay < HX - ax else ay)
            return ROSE if int(t / .035) % 2 == 0 else IVORY
        if edge < .200:
            return GOLD
        # Corners: quarter rosettes.
        cx, cy = HX - .20, HY - .20
        d = math.hypot(ax - cx, ay - cy)
        a = math.atan2(ay - cy, ax - cx)
        if d < .30 + .025 * math.cos(a * 16):
            return GOLD if d > .275 else NIGHT_ if d > .20 + .02 * math.cos(a * 16) else TEAL if d > .11 else IVORY
        # The middle: a star of sixteen petals in rings.
        m = math.hypot(x / 1.25, y)
        b = math.atan2(y, x / 1.25)
        k = .5 + .5 * math.cos(b * 16)
        k8 = .5 + .5 * math.cos(b * 8)
        if m < .40 + .035 * k:
            if m > .375 + .035 * k:
                return GOLD
            if m > .27 + .05 * k8:
                return NIGHT_ if k < .75 else IVORY
            if m > .245 + .05 * k8:
                return GOLD
            if m > .13 + .03 * k:
                return TEAL if k8 < .6 else ROSE
            if m > .11 + .02 * k:
                return IVORY
            return WINE if m > .05 else GOLD
        # Little flowers over the field.
        gx, gy = (ax + .06) / .14, (ay + .07) / .14
        fx, fy = gx - math.floor(gx) - .5, gy - math.floor(gy) - .5
        w = math.hypot(fx, fy)
        if w < .13:
            return GOLD if w < .06 else IVORY
        if w < .24 and abs(math.sin(2 * math.atan2(fy, fx))) < .35:
            return TEAL
        return WINE
    C = np.array([[np.append(rgb(colour((X[i] + X[i + 1]) / 2, (Y[j] + Y[j + 1]) / 2))[:3], 0.) for j in range(ny)] for i in range(nx)])
    # Alpha is how free it is: the edges flap more than the place where he sits.
    for i in range(nx):
        for j in range(ny):
            x, y = X[i] / HX, Y[j] / HY
            C[i, j, 3] = 1 - np.clip(.18 + .82 * max(abs(x) ** 2, .55 * abs(y) ** 2), 0, 1)
    P = np.array([[(x, y, .100 + .012 * abs(x / HX) ** 3) for y in Y] for x in X])
    p.sheet(P, "cloth", C)
    D = C.copy()
    D[..., :3] *= .45
    Q = P - [0, 0, .018]
    p.sheet(Q, "cloth", D, flip=True)
    # A thick golden cord along the long sides, tassels at both ends.
    for s in (-1, 1):
        L = [(x, s * HY, .092 + .012 * abs(x / HX) ** 3) for x in X[::3]]
        col = np.append(rgb(GOLD)[:3], .45)
        p.pipe(L, .013, "cloth", col, 8)
        for y in np.linspace(-HY + .02, HY - .02, 27):
            q = Part()
            x = s * HX
            n = 7
            line = [(x + s * .145 * t, y + .008 * math.sin(t * 5 + y * 9), .103 - .045 * t * t) for t in np.linspace(0, 1, n)]
            q.sweep(np.array(line), np.stack([np.cos(np.arange(6) / 6 * 2 * PI), np.sin(np.arange(6) / 6 * 2 * PI)], 1) * .010, "cloth", np.append(rgb(GOLD if int(round(y * 100)) % 2 else IVORY)[:3], .10), scale=np.array([.7, 1.1, .75, .9, 1.1, 1.25, 1.2]))
            p.merge(q)
        for y in (-HY, HY):
            limb(p, [(s * HX, y, .10), (s * (HX + .03), y * 1.02, .098), (s * (HX + .06), y * 1.03, .085), (s * (HX + .16), y * 1.05, .04)], [.018, .030, .022, .036], "cloth", np.append(rgb(RED)[:3], .10), 12, 12)
    # Two cushions and a lamp with a genie's light.
    t = r.part("Trim")
    for x, y, c, d in ((-.48, -.02, "#e6b045", "#8a1f3f"),):
        rows = []
        for v in np.linspace(0, PI, 13):
            k = max(.02, math.sin(v) ** .4)
            o = oval(.27 * k, .30 * k, 4.4, 40)
            rows.append(np.column_stack([o[:, 0] + x, o[:, 1] + y, np.full(40, .165 - .065 * math.cos(v))]))
        skin(t, rows, "fabric", c)
        t.pipe([(x + a, y + b, .165) for a, b in oval(.275, .305, 4.4, 40)], .010, "gloss", d, 8, loop=True)
    lamp_ = Part()
    lamp_.lathe([(.002, 0), (.045, 0), (.048, .010), (.020, .022), (.022, .032), (.070, .055), (.082, .080), (.066, .102), (.030, .112), (.034, .118), (.012, .140), (.002, .150)], "steel", "#f0b92e", 28)
    limb(lamp_, [(.06, 0, .075), (.13, 0, .080), (.185, 0, .115)], [.030, .022, .016], "steel", "#f0b92e", 14, 12)
    lamp_.pipe(cr([(-.066, 0, .095), (-.115, 0, .105), (-.115, 0, .055), (-.068, 0, .062)], 14), .008, "steel", "#f0b92e", 8)
    dome(lamp_, (.200, 0, .135), (.016, .014, .030), "lamp", "#ffd27a", seg=12, rows=8)
    t.put(lamp_, ((.62, .42, .112),), scale=1.15)
    r.seat(-.46, 0, .235, 0, False)
    r.guest(-.86, 0, .15, 0, "Behind")
    r.dog(.30, -.35, .12, .3)


ALL = [("Motor", 0xc8102e), ("Skateboard", 0xff7a1a), ("Badkuip", 0xffffff), ("Bed", 0x2f6fd0), ("Sneeuwscooter", 0x8ee000), ("Slee", 0xd3202a), ("Hovercraft", 0xf2542d), ("Badeend", 0xffcf1a), ("Dubbeldekker", 0xd8262c), ("Tapijt", 0x8a1f4a)]
