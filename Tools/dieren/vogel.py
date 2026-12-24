"""Birds. flamingo: all neck and legs, pink; eend: a white mother duck; eendje: her yellow little ones. uil: the owl, a round face with two dark lakes for eyes; ooievaar: the stork of the church tower, on red stockings. Each has two pairs of wings: one folded against its body
(bones arm_l/r) and one spread out (wing1..3): the game shows the pair it needs (IslandDinoBody.cpp, Vogel). 1 unit is S metres."""
from dierkit import *  # noqa: F401,F403


def pens(fld, q, root, tip, first, last, long, wide, n, z, m, lift=.05):
    """A row of flight feathers between root and tip (x, y), turning from backwards to outwards. long: (first, last)."""
    a, b = np.asarray(root, float), np.asarray(tip, float)
    for i in range(n):
        t = i / (n - 1)
        p = a + (b - a) * t
        ang = first + (last - first) * t ** 1.6
        L = long[0] + (long[1] - long[0]) * t
        d = np.array([math.sin(math.radians(ang)), math.cos(math.radians(ang))])
        c = p + d * L * .5
        w = wide[0] + (wide[1] - wide[0]) * t
        fld.ell((q * c[0], c[1], z + lift * t + .0045 * (i % 2)), (w, L * .54, .0070), m, R=geo.rz(-q * ang), k=.0)


def wings(B, A, fast, W, thick, colour, sec, pri, z, fine):
    """Spread wings. W: shoulder, elbow, wrist, end of the hand (x, y); sec, pri: (first angle, last angle, (length root, tip), (width), number)."""
    for e, q in SIDES:
        up = "chest"
        for i in range(3):
            B.bone(f"wing{i + 1}_{e}", up, (q * W[i][0], W[i][1], z + .05 * i))
            up = f"wing{i + 1}_{e}"
    for e, q in SIDES:
        m = Mat((1, 1, 1), .62, detail=lambda P, N, o, q=q: colour(P, N, o, q), grain=.02, wash=.35, bump=fine)
        f = geo.Field()
        L = [np.array((q * x, y, z + .05 * i)) for i, (x, y) in enumerate(W)]
        for i in range(3):
            f.cap(L[i], L[i + 1], thick[i], thick[i + 1], m, k=.02)
            mid = (L[i] + L[i + 1]) / 2
            f.ell(mid + v(0, thick[i] * 1.1, 0), (abs(L[i + 1][0] - L[i][0]) * .62 + .02, thick[i] * 2.3, thick[i] * .55), m, k=.03)      # the short feathers over it
        pens(f, q, (W[0][0] - .02, W[0][1] + .03), W[2], sec[0], sec[1], sec[2], sec[3], sec[4], z, m)
        pens(f, q, W[2], W[3], pri[0], pri[1], pri[2], pri[3], pri[4], z + .05 * 2, m, lift=.05)

        def w(P, q=q, e=e):
            x = np.abs(np.asarray(P, float)[:, 0])
            k1, k2 = ramp(x, W[1][0] - .05, W[1][0] + .05), ramp(x, W[2][0] - .05, W[2][0] + .05)
            K = np.zeros((len(x), len(B.C.names)))
            K[:, B.C.i[f"wing1_{e}"]], K[:, B.C.i[f"wing2_{e}"]], K[:, B.C.i[f"wing3_{e}"]] = 1 - k1, k1 * (1 - k2), k1 * k2
            return K
        A.sculpt(f, .0062 / fast, int(3400 * fast), weights=w, keep=0.)


def make(size=2048, fast=1.0, variant="uil"):
    return {"ooievaar": stork, "flamingo": flamingo, "eend": duck, "eendje": duckling, "toekan": toucan}.get(variant, owl)(size, fast)


# ================================================================ the owl
def owl(size, fast):
    S = .60
    T = Trunk([(.245, .100, .02, .015, .015), (.205, .155, .085, .050, .060), (.140, .245, .160, .105, .130), (.085, .360, .205, .140, .180), (.045, .490, .222, .155, .200), (.018, .610, .205, .150, .185),
               (.000, .700, .178, .142, .158), (-.010, .760, .165, .140, .145)], smooth=5)
    B = Dier("uil", S, T, size)
    H = B.head = Head((0, -.020, .850), [(-.165, .09, .09, -.085), (-.095, .180, .160, -.150), (.0, .222, .190, -.178), (.070, .212, .174, -.172), (.112, .176, .136, -.138), (.140, .110, .080, -.088), (.155, .04, .03, -.03)], sq=2.15)
    B.headin = (-.12, .02)
    B.spine([("hips", (.085, .340)), ("tail1", (.205, .160))], [("back", (.062, .440)), ("chest", (.025, .580)), ("neck1", (.0, .715))], H.at)
    hinge = H.world(0, .125, -.040)
    B.bone("jaw", "head", hinge)
    ex = (.088, .118, .022, .0440)
    B.sight(*ex[:3])
    hind = [(.085, .060, .270), (.092, .000, .200), (.092, .045, .105), (.092, .005, .030), (.092, -.060, .014)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", hind, [.080, .066, .044, .034, .020], reach=.04, tau=.014)
    B.info["soles"] = {"hind": (.092, .000, 0.)}
    for e, q in SIDES:
        B.bone(f"arm_{e}", "chest", (q * .185, .020, .640))
    BUFF, BROWN, DARK, CREAM = (.80, .62, .42), (.50, .33, .20), (.20, .125, .080), (.965, .920, .840)

    def mottle(P, o, k):
        """Owl: bars and flames of dark on buff."""
        w = NOISE.fbm(P * F((9, 9, 6)) + 3, 3)
        mixc(o, BROWN, k * .85 * ramp(w, -.15, .25))
        bar = np.sin(P[:, 2] * F(95) + 3.0 * NOISE.fbm(P * F(7) + 9, 2))
        mixc(o, DARK, k * .60 * ramp(bar, .35, .8) * ramp(w, -.2, .2))

    def colour(P, N, o):
        s, z = H.local(P)
        head = ramp(P[:, 2], .72, .78)
        front = ramp(-N[:, 1], -.05, .55)
        o["rgb"][:] = lin(BUFF)
        mottle(P, o, (1 - .75 * front * (1 - head)))
        mixc(o, CREAM, .88 * front * (1 - head))
        d, num = CELLS(P * F((1 / .046, 1 / .046, 1 / .105)))[:2]                                    # drops down its front, no two alike
        mixc(o, BROWN, .74 * ramp(d, .30, .46) * (num > .35) * front * (1 - head))
        # the face: two pale discs, each with a dark ring, a heart between them
        for q in (1, -1):
            d = np.hypot((P[:, 0] - q * .092) / 1.0, (z - .012) / 1.10)
            on = head * ramp(s, .03, .07)
            mixc(o, CREAM, on * (1 - ramp(d, .108, .122)) * (P[:, 0] * q > -.004))
            fibre = NOISE.fbm(np.stack([np.arctan2(z - .012, P[:, 0] - q * .092) * 7, d * 6, d * 0], 1).astype(F), 2)
            mixc(o, BUFF, on * (1 - ramp(d, .105, .120)) * .55 * ramp(fibre, .0, .35) * (P[:, 0] * q > 0))
            mixc(o, DARK, on * np.exp(-((d - .126) / .010) ** 2) * .85 * (P[:, 0] * q > -.02))
            mixc(o, DARK, .75 * on * (1 - ramp(d, ex[3] * 1.05, ex[3] * 1.55)))
        mixc(o, CREAM, head * ramp(s, .06, .1) * np.exp(-((P[:, 0]) / .016) ** 2) * ramp(z, .02, .05) * .9)
        o["rgb"] *= (1 + .10 * NOISE.fbm(P * F(40), 2))[:, None]
        o["rough"][:] = .82

    def fine(P):
        c, _ = CELLS(P * F((1 / .020, 1 / .020, 1 / .034)))
        return F(.0016) * np.minimum(c * 2.0, 1) ** F(.7) + F(.0010) * NOISE.fbm(P * F((50, 50, 18)), 2)
    skin = Mat((1, 1, 1), .82, detail=colour, bump=fine, grain=.02, wash=.55)
    A = asset.Asset("dier_uil", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(H, *H.box(), skin, k=.07)
    for q in (1, -1):
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.ell(H.world(q * .092, .185, .012), (.100, .072, .110), skin, k=.020, cut=True)         # the dish round its eye
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .98), e - .06, e + .06, skin, k=.006, cut=True)
        fld.ell((q * .092, .035, .215), (.082, .090, .110), skin, k=.05)                           # feathered trousers
        fld.cap(np.array(hind[2]) * (q, 1, 1), np.array(hind[3]) * (q, 1, 1), .036, .030, skin, k=.03)
    A.sculpt(fld, .0056 / fast, int(9000 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.95, look=14, up=2, iris=(.34, .17, .07), rim=(.05, .03, .02), lid=Mat((.86, .74, .58), .7, grain=0., wash=.3), pupil=.66, gap=64, roll=0)
    BILL = horn((.90, .80, .52), (.55, .46, .28), (0, -1, -.4), H.world(0, .13, -.02), .08)
    up_, lo_ = geo.Field(), geo.Field()
    p = H.world(0, .120, -.010)
    up_.tube([p, p + v(0, -.040, -.012), p + v(0, -.058, -.045), p + v(0, -.048, -.078)], [.024, .021, .013, .004], BILL)
    B.hard(A, up_, "head", .0042, 320)
    lo_.tube([hinge, hinge + v(0, -.022, -.020), hinge + v(0, -.028, -.036)], [.014, .011, .004], BILL)
    B.hard(A, lo_, "jaw", .0042, 160)
    # claws in the feathers
    for e, q in SIDES:
        c = geo.Field()
        for i in (-1, 0, 1):
            b = np.array((q * .092 + i * .030, -.030 + .010 * abs(i), .020))
            c.cap((q * .092, .0, .026), b, .020, .016, Mat((.72, .56, .38), .7, grain=.05), k=.012)
            c.tube([b, b + v(i * .006, -.024, -.002), b + v(i * .008, -.040, -.014)], [.011, .008, .002], Mat((.09, .07, .06), .3, grain=0.), k=.003)
        B.hard(A, c, f"toes_{e}", .0045, 420)

    def pen(P, N, o, q=1):
        x, y = np.abs(P[:, 0]), P[:, 1]
        o["rgb"][:] = lin(BUFF)
        w = NOISE.fbm(P * F(8) + 5, 3)
        under = ramp(-N[:, 2], .1, .6)
        mixc(o, BROWN, .75 * ramp(w, -.2, .2) * (1 - under))
        mixc(o, DARK, .70 * ramp(np.sin(np.hypot(x * .6, y) * F(58) + 1.2 * w), .30, .75) * ramp(y, .07, .16) * (1 - .55 * under))
        mixc(o, CREAM, .70 * under)
        o["rgb"] *= (1 + .10 * NOISE.fbm(P * F((60, 14, 60)), 2))[:, None]
        o["rough"][:] = .82
    wings(B, A, fast, [(.150, .000), (.420, .060), (.700, -.010), (.930, .040)], (.050, .036, .026, .010), pen, (0, 8, (.30, .31), (.050, .046), 9), (10, 74, (.33, .30), (.044, .034), 8), .640, lambda P: F(.0010) * NOISE.fbm(P * F((90, 12, 90)), 2))
    folded(B, A, fast, [(.195, .035, .640), (.222, .085, .420), (.165, .170, .215)], (.050, .150, .200), (.024, .036, .016), pen2(mottle, BUFF, DARK), .0055, 1500)
    tail(B, A, (0, .225, .150), 7, .13, .20, (.034, .150), -58, pen2(mottle, BUFF, DARK))
    seat, _ = T.rim(T.place(.05, .5), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .17, -.07)]
    B.info["gape"] = 0.

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s, z = H.local(P)
        head = ramp(P[:, 2], .72, .78)
        G = np.zeros_like(P)
        G[:] = (0, .15, -1.)
        out = np.stack([np.sign(P[:, 0]) * .8, np.zeros(len(P)), (z - .012) * 6], 1).astype(F)
        k = (head * ramp(s, .03, .07))[:, None]
        G = G * (1 - k) + out * k
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = .026 * ramp(P[:, 2], .035, .08)
        L = L * (1 - k[:, 0]) + .008 * k[:, 0]
        for q in (1, -1):
            L = L * ramp(np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1), ex[3] * 1.05, ex[3] * 1.5)
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .30
    A.how = dict(shell=((3600, 12), (1700, 7), (700, 4)), lock=0, fine=10., deep=.72)
    return A, B


def pen2(mottle, base, dark):
    def f(P, N, o):
        o["rgb"][:] = lin(base)
        mottle(P, o, 1.)
        mixc(o, dark, .75 * ramp(np.sin(P[:, 2] * F(70) + 2 * NOISE.fbm(P * F(6), 2)), .45, .85) * ramp(-P[:, 2], -.48, -.34))
        o["rough"][:] = .82
    return f


def folded(B, A, fast, line, high, thick, colour, voxel, tris):
    """The wing against its body: a long leaf from the shoulder to over the tail. high: how wide the leaf is there, front to back."""
    for e, q in SIDES:
        L = [np.array(p) * (q, 1, 1) for p in line]
        f = geo.Field()
        m = Mat((1, 1, 1), .75, detail=colour, grain=.02, wash=.4, bump=lambda P: F(.0012) * NOISE.fbm(P * F((50, 50, 14)), 2))
        n = 9
        for i in range(n):
            t = i / (n - 1)
            at = np.array([np.interp(t, [0, .5, 1], [p[k] for p in L]) for k in range(3)])
            w, th = np.interp(t, [0, .35, .8, 1], [high[0], high[1] * .62, high[2] * .45, .040]), np.interp(t, [0, .4, 1], thick)
            f.ell(at, (th, w, .085), m, R=geo.rx(-18 - 22 * t), k=.022)
        B.hard(A, f, f"arm_{e}", voxel / fast, int(tris * fast))


def tail(B, A, at, n, spread, long, size, down, colour):
    f = geo.Field()
    m = Mat((1, 1, 1), .75, detail=colour, grain=.02, wash=.4)
    for i in range(n):
        a = (i - (n - 1) / 2) / ((n - 1) / 2)
        g = math.radians(down)
        d = unit(v(a * spread, math.cos(g), math.sin(g)))
        c = np.array(at) + v(a * size[0] * .9, 0, -.004 * abs(a)) + d * long * .5
        R = geo.rx(down) @ geo.rz(-math.degrees(a * spread))
        f.ell(c, (size[0], long * .56, .008), m, R=R, k=.0)
    B.hard(A, f, "tail1", .0052, 700)


# ================================================================ the toucan of the jungle
def toucan(size, fast):
    """Black as ink with a white bib, a sky blue ring in an orange one round its eye, and a bill as long as its body."""
    S = .66
    T = Trunk([(.215, .118, .020, .015, .015), (.175, .160, .070, .045, .052), (.112, .240, .122, .085, .102), (.052, .340, .156, .112, .138), (.004, .440, .158, .114, .140), (-.036, .530, .128, .100, .116),
               (-.060, .610, .104, .090, .098), (-.070, .665, .096, .086, .090)], smooth=5)
    B = Dier("toekan", S, T, size)
    H = B.head = Head((0, -.088, .722), [(-.112, .045, .045, -.045), (-.066, .090, .086, -.082), (.0, .108, .104, -.098), (.050, .099, .095, -.088), (.086, .078, .075, -.068), (.108, .050, .046, -.044)], sq=2.1)
    B.headin = (-.08, .02)
    B.spine([("hips", (.090, .270)), ("tail1", (.190, .150))], [("back", (.056, .370)), ("chest", (.010, .470)), ("neck1", (-.052, .610))], H.at)
    hinge = H.world(0, .070, -.034)
    B.bone("jaw", "head", hinge)
    ex = (.0905, .036, .030, .0200)
    B.sight(*ex[:3])
    hind = [(.066, .050, .220), (.072, .000, .165), (.072, .034, .090), (.072, .000, .026), (.072, -.056, .012)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", hind, [.060, .046, .026, .022, .014], reach=.035, tau=.012)
    B.info["soles"] = {"hind": (.072, -.004, 0.)}
    for e, q in SIDES:
        B.bone(f"arm_{e}", "chest", (q * .135, .000, .510))
    INK, BIB, SKY, ORANGE, RED, SLATE = (.030, .030, .042), (.985, .965, .890), (.10, .52, .92), (1.0, .46, .04), (.86, .09, .05), (.34, .46, .60)

    def colour(P, N, o):
        s, z = H.local(P)
        w = NOISE.fbm(P * F(9) + 4, 3)
        o["rgb"][:] = lin(INK)
        mixc(o, (.075, .080, .125), .55 * ramp(w, -.1, .35))                                       # a gleam of blue in the black
        front = ramp(-N[:, 1], -.12, .30) + ramp(s, .0, .05)
        low = P[:, 2] + .030 * w - .55 * np.abs(P[:, 0]) ** 1.5
        bib = np.clip(front, 0, 1) * ramp(low, .462, .480) * (1 - ramp(z, -.030, .000)) * (1 - ramp(np.abs(P[:, 0]), .100, .118))
        mixc(o, RED, np.clip(front, 0, 1) * ramp(low, .440, .452) * (1 - ramp(low, .470, .484)))
        mixc(o, BIB, bib)
        mixc(o, (1.0, .86, .40), .55 * bib * (1 - ramp(low, .50, .56)))
        mixc(o, RED, ramp(P[:, 1], .10, .14) * ramp(-N[:, 2], .15, .5) * (1 - ramp(P[:, 2], .20, .24)))      # under its tail
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, ORANGE, 1 - ramp(d, .050, .056))
            mixc(o, SKY, 1 - ramp(d, .031, .035))
        leg = (1 - ramp(P[:, 2], .115, .135)) * (np.abs(P[:, 1] - .015) < .085)
        mixc(o, SLATE, leg)
        o["rough"][:] = .66
        o["rough"] = np.where(leg > .5, .5, o["rough"]).astype(F)

    def fine(P):
        c, _ = CELLS(P * F((1 / .018, 1 / .018, 1 / .030)))
        return F(.0013) * np.minimum(c * 2.0, 1) ** F(.7) + F(.0008) * NOISE.fbm(P * F((50, 50, 18)), 2)
    skin = Mat((1, 1, 1), .66, detail=colour, bump=fine, grain=.02, wash=.35)
    A = asset.Asset("dier_toekan", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(H, *H.box(), skin, k=.05)
    fld.ell((0, -.085, .560), (.092, .070, .100), skin, k=.05)                                     # its bib is full
    for q in (1, -1):
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .97), e - .04, e + .04, skin, k=.005, cut=True)
        fld.ell((q * .070, .030, .185), (.062, .072, .080), skin, k=.045)
        fld.cap(np.array(hind[2]) * (q, 1, 1), np.array(hind[3]) * (q, 1, 1), .019, .016, skin, k=.02)
    A.sculpt(fld, .0050 / fast, int(9000 * fast), weights=B.weights, keep=.025)
    B.eyes(A, *ex, disc=.95, look=66, up=2, iris=(.10, .06, .04), rim=(.02, .02, .02), lid=Mat((.10, .50, .90), .6, grain=0., wash=.2), pupil=.62, gap=62, roll=0)

    # The bill: narrow and high, with a bow in it, and a black drop at its end. (s along the bill, from the head out)
    def bow(t): return .030 - .086 * t ** 2.1

    def paint(P, N, o):
        s, z = H.local(P)
        t = np.clip((s - .075) / .37, 0, 1)
        o["rgb"][:] = lin((1.0, .43, .03))
        mixc(o, (1.0, .78, .10), .85 * ramp(z - (.030 - .086 * t ** 2.1), .012, .040))              # yellow along the top
        mixc(o, (.93, .16, .04), .75 * ramp(-(z - (.030 - .086 * t ** 2.1)), .034, .062))           # red along the under side
        mixc(o, (1.0, .62, .10), .35 * ramp(NOISE.fbm(P * F((6, 26, 26)), 2), -.1, .4))
        mixc(o, (.022, .020, .026), ramp(np.hypot((s - .425) / .085, (z + .040) / .060), 1.06, .94))
        mixc(o, (.022, .020, .026), 1 - ramp(s, .094, .099))
        o["rough"][:] = .30
    BILL = Mat((1, 1, 1), .30, detail=paint, grain=.01, wash=.15, bump=lambda P: F(.0006) * NOISE.fbm(P * F((9, 40, 40)), 2))
    gape = 17.                                                                                      # it is made with its bill open
    R = geo.rx(gape)

    def turned(p):
        return R @ (np.asarray(p) - hinge) + hinge
    LOW = Mat((1, 1, 1), .30, detail=lambda P, N, o: paint(((np.asarray(P, float) - hinge) @ R + hinge).astype(F), N, o), grain=.01, wash=.15)
    up_, lo_ = geo.Field(), geo.Field()
    n = 13
    for i in range(n):
        t = i / (n - 1)
        up_.ell(H.world(0, .080 + .350 * t, bow(t) + .004), (.040 * (1 - t) ** .55 + .008, .034, .050 * (1 - t ** 2.2) ** .8 + .010), BILL, k=.016)
        if i < n - 1:
            lo_.ell(turned(H.world(0, .080 + .335 * t, bow(t) - .042 + .020 * t ** 1.4)), (.036 * (1 - t) ** .55 + .006, .032, .026 * (1 - t ** 2.0) ** .8 + .006), LOW, R=R, k=.014)
    B.hard(A, up_, "head", .0040, 1100)
    B.hard(A, lo_, "jaw", .0040, 700)
    for e, q in SIDES:
        c = geo.Field()
        for x, y in ((-.020, -.060), (.022, -.056), (-.018, .046), (.024, .040)):                  # two toes to the front, two to the back
            b = np.array((q * .072 + x, y * .62, .013))
            c.cap((q * .072, .0, .022), b, .015, .012, Mat(SLATE, .55, grain=.05), k=.010)
            c.tube([b, b + v(x * .2, y * .28, -.001), b + v(x * .25, y * .46, -.010)], [.0085, .006, .002], Mat((.08, .08, .09), .3, grain=0.), k=.003)
        B.hard(A, c, f"toes_{e}", .0042, 420)

    def pen(P, N, o, q=1):
        o["rgb"][:] = lin(INK)
        mixc(o, (.085, .095, .150), .55 * ramp(NOISE.fbm(P * F((60, 12, 60)), 2), -.2, .3))
        o["rough"][:] = .60
    wings(B, A, fast, [(.105, -.030), (.300, .025), (.500, -.030), (.650, .010)], (.040, .030, .022, .010), pen, (0, 8, (.21, .22), (.042, .038), 9), (12, 70, (.23, .20), (.036, .028), 8), .520, lambda P: F(.0009) * NOISE.fbm(P * F((90, 12, 90)), 2))
    folded(B, A, fast, [(.140, .000, .510), (.166, .056, .350), (.112, .130, .215)], (.045, .125, .160), (.022, .032, .014), lambda P, N, o: pen(P, N, o), .0050, 1500)
    tail(B, A, (0, .200, .150), 7, .10, .26, (.030, .13), -44, lambda P, N, o: pen(P, N, o))
    seat, _ = T.rim(T.place(.05, .5), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .42, -.050)]
    B.info["gape"] = gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s, z = H.local(P)
        G = np.zeros_like(P)
        G[:] = (0, .35, -1.)
        head = ramp(P[:, 2], .60, .66)[:, None]
        G = G * (1 - head) + np.array((0, 1., -.25), F) * head
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = .015 * ramp(P[:, 2], .120, .160) * (1 - .45 * head[:, 0]) * (1 - ramp(s, .070, .095))
        for q in (1, -1):
            L = L * ramp(np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1), .048, .062)
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .22
    A.how = dict(shell=((3200, 12), (1500, 7), (650, 4)), lock=0, fine=11., deep=.66)
    return A, B


# ================================================================ the stork
def stork(size, fast):
    S = 1.12
    T = Trunk([(.330, .560, .018, .014, .014), (.270, .580, .060, .046, .050), (.170, .625, .105, .080, .100), (.060, .670, .128, .096, .130), (-.050, .715, .120, .094, .130), (-.130, .765, .086, .076, .096), (-.175, .830, .052, .050, .056), (-.190, .910, .036, .036, .038),
               (-.182, .990, .032, .032, .032), (-.176, 1.045, .032, .032, .032)], smooth=4)
    B = Dier("ooievaar", S, T, size)
    H = B.head = Head((0, -.180, 1.075), [(-.055, .030, .030, -.032), (-.020, .044, .042, -.042), (.020, .046, .042, -.040), (.055, .036, .028, -.030), (.080, .024, .016, -.022), (.095, .012, .006, -.012)], pitch=-10, sq=2.1)
    B.headin = (-.04, .02)
    B.spine([("hips", (.110, .650)), ("tail1", (.270, .580))], [("back", (.040, .680)), ("chest", (-.060, .720)), ("neck1", (-.160, .800)), ("neck2", (-.188, .930))], H.at)
    hinge = H.world(0, .050, -.010)
    B.bone("jaw", "head", hinge)
    ex = (.0400, .030, .012, .0098)
    B.sight(*ex[:3])
    hind = [(.055, .090, .580), (.062, .040, .440), (.060, .075, .225), (.060, .045, .020), (.060, -.040, .010)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", hind, [.060, .024, .0115, .0125, .010], reach=.04, tau=.012)
    B.info["soles"] = {"hind": (.060, .030, 0.)}
    for e, q in SIDES:
        B.bone(f"arm_{e}", "chest", (q * .100, -.040, .750))
    WHITE, BLACK, RED, GREY = (.980, .970, .940), (.055, .055, .068), (.90, .17, .08), (.74, .73, .72)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(8.) + 2, 3)
        o["rgb"][:] = lin(WHITE)
        mixc(o, GREY, .35 * ramp(w, -.1, .4))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, BLACK, .95 * (1 - ramp(d, ex[3] * 1.2, ex[3] * 1.8)))
        s, z = H.local(P)
        mixc(o, RED, ramp(s, .064, .072) * (H(P) < .02))
        thin = ramp(.470 - P[:, 2], -.01, .02)
        mixc(o, RED, thin)
        o["rough"][:] = .78
        o["rough"] = np.where(thin > .5, .5, o["rough"]).astype(F)
    skin = Mat((1, 1, 1), .78, detail=colour, bump=lambda P: F(.0012) * NOISE.fbm(P * F((70, 26, 40)), 2) + F(.0010) * np.minimum(CELLS(P * F(1 / .011))[0] * 2.2, 1) * (P[:, 2] < .46), grain=.02, wash=.5)
    A = asset.Asset("dier_ooievaar", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(H, *H.box(), skin, k=.02)
    fld.ell((0, -.170, .770), (.050, .050, .090), skin, k=.04)                                     # the loose feathers on its breast
    for q in (1, -1):
        L = [np.array(p) * (q, 1, 1) for p in hind]
        fld.cap(L[0], L[1], .056, .022, skin, k=.04)
        fld.cap(L[1], L[2], .0135, .0115, skin, k=.012)
        fld.cap(L[2], L[3], .0115, .0105, skin, k=.004)
        fld.ell(L[2], (.016, .018, .020), skin, k=.008)
        for i in (-1, 0, 1):
            fld.cap(L[3] + v(0, 0, -.004), L[3] + v(i * .042, -.075 + .012 * abs(i), -.010), .0095, .0065, skin, k=.006)
        fld.cap(L[3], L[3] + v(0, .032, -.010), .009, .006, skin, k=.006)
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .95), e - .02, e + .02, skin, k=.003, cut=True)
    A.sculpt(fld, .0046 / fast, int(8000 * fast), weights=B.weights, keep=.02)
    B.eyes(A, *ex, disc=.9, look=80, up=2, iris=(.20, .11, .06), rim=(.03, .02, .02), lid=Mat((.10, .09, .10), .6, grain=0., wash=.2), pupil=.72, gap=64, roll=0)
    BILL = Mat(RED, .34, grain=.02, wash=.3)
    gape = 9.
    up_, lo_ = geo.Field(), geo.Field()
    up_.tube([H.world(0, .055, .004), H.world(0, .14, .004), H.world(0, .24, -.004), H.world(0, .345, -.014)], [.0175, .0135, .0090, .0022], BILL)
    B.hard(A, up_, "head", .0036, 360)
    R = geo.rx(gape)
    turned = lambda p: R @ (np.asarray(p) - hinge) + hinge  # noqa: E731
    lo_.tube([turned(H.world(0, .055, -.012)), turned(H.world(0, .14, -.014)), turned(H.world(0, .24, -.017)), turned(H.world(0, .335, -.021))], [.0145, .0115, .0075, .0020], BILL)
    B.hard(A, lo_, "jaw", .0036, 300)

    def pen(P, N, o, q=1):
        x, y = np.abs(P[:, 0]), P[:, 1]
        o["rgb"][:] = lin(WHITE)
        far = np.where(x < .60, ramp(y + .03 * NOISE.fbm(P * F(9), 2), .13, .16), ramp(y + .5 * (x - .60), .06, .10))
        mixc(o, BLACK, far)
        o["rgb"] *= (1 + .16 * NOISE.fbm(P * F((90, 9, 90)), 2))[:, None]
        o["rough"][:] = .70
    wings(B, A, fast, [(.075, -.050), (.330, .020), (.600, -.060), (.800, -.020)], (.036, .030, .022, .010), pen, (0, 6, (.235, .25), (.038, .036), 12), (12, 66, (.33, .30), (.026, .018), 9), .740, lambda P: F(.0008) * NOISE.fbm(P * F((90, 10, 90)), 2))

    def shut(P, N, o):
        o["rgb"][:] = lin(WHITE)
        mixc(o, BLACK, ramp(P[:, 1] + .9 * (.66 - P[:, 2]) + .02 * NOISE.fbm(P * F(9), 2), .155, .175))
        o["rgb"] *= (1 + .10 * NOISE.fbm(P * F((60, 12, 60)), 2))[:, None]
        o["rough"][:] = .7
    for e, q in SIDES:
        f = geo.Field()
        m = Mat((1, 1, 1), .72, detail=shut, grain=.02, wash=.4, bump=lambda P: F(.0010) * NOISE.fbm(P * F((60, 14, 60)), 2))
        for i in range(9):
            t = i / 8
            at = np.array((q * np.interp(t, [0, .4, 1], [.098, .118, .034]), np.interp(t, [0, 1], [-.070, .360]), np.interp(t, [0, .3, 1], [.745, .715, .560])))
            f.ell(at, (np.interp(t, [0, .4, 1], [.020, .022, .010]), .085, np.interp(t, [0, .35, .8, 1], [.050, .092, .055, .020])), m, R=geo.rx(-22), k=.018)
        B.hard(A, f, f"arm_{e}", .0052 / fast, int(1500 * fast))
    tail(B, A, (0, .280, .580), 5, .10, .13, (.026, .07), -18, lambda P, N, o: (o["rgb"].__setitem__(slice(None), lin(WHITE)), o["rough"].__setitem__(slice(None), .75)))
    seat, _ = T.rim(T.place(.0, .7), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .34, -.015)]
    B.info["gape"] = gape
    return A, B


# ================================================================ the flamingo
def flamingo(size, fast):
    S = 1.04
    T = Trunk([(.300, .690, .018, .014, .014), (.245, .705, .058, .044, .050), (.150, .745, .104, .080, .100), (.045, .780, .122, .094, .122), (-.060, .800, .108, .086, .112), (-.135, .800, .072, .062, .080), (-.190, .790, .044, .042, .046),
               (-.245, .815, .033, .033, .033), (-.272, .880, .030, .030, .030), (-.258, .950, .029, .029, .029), (-.212, 1.010, .029, .029, .029), (-.176, 1.080, .029, .029, .029), (-.172, 1.160, .030, .030, .030), (-.182, 1.225, .031, .031, .031)], smooth=4)
    B = Dier("flamingo", S, T, size)
    H = B.head = Head((0, -.196, 1.262), [(-.052, .028, .028, -.030), (-.020, .043, .043, -.042), (.018, .045, .041, -.040), (.050, .034, .026, -.032), (.074, .024, .014, -.026), (.092, .012, .004, -.016)], pitch=-6, sq=2.1)
    B.headin = (-.04, .02)
    B.spine([("hips", (.100, .755)), ("tail1", (.245, .705))], [("back", (.030, .775)), ("chest", (-.060, .800)), ("neck1", (-.190, .790)), ("neck2", (-.268, .870)), ("neck3", (-.212, 1.010)), ("neck4", (-.174, 1.120))], H.at)
    hinge = H.world(0, .046, -.010)
    B.bone("jaw", "head", hinge)
    ex = (.0410, .026, .012, .0100)
    B.sight(*ex[:3])
    hind = [(.050, .080, .690), (.056, .045, .560), (.054, .078, .300), (.054, .055, .018), (.054, -.030, .009)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", hind, [.056, .021, .0105, .0120, .009], reach=.04, tau=.012)
    B.info["soles"] = {"hind": (.054, .040, 0.)}
    for e, q in SIDES:
        B.bone(f"arm_{e}", "chest", (q * .094, -.045, .830))
    PINK, PALE, CORAL, BLACK, LEG = (.985, .560, .520), (.995, .740, .690), (.960, .310, .270), (.060, .052, .060), (.940, .440, .440)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(8.) + 2, 3)
        o["rgb"][:] = lin(PINK)
        mixc(o, PALE, .75 * ramp(P[:, 1] * -1 + .05 * w, .10, .24))
        mixc(o, CORAL, .55 * ramp(P[:, 1] + .05 * w, .10, .26) * ramp(P[:, 2], .6, .7))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, PALE, .9 * (1 - ramp(d, ex[3] * 1.5, ex[3] * 2.2)))
        thin = ramp(.590 - P[:, 2], -.01, .02)
        mixc(o, LEG, thin)
        knee = np.exp(-((P[:, 2] - .30) / .022) ** 2) * thin
        mixc(o, CORAL, .7 * knee)
        o["rough"] = np.where(thin > .5, .5, .78).astype(F)
    skin = Mat((1, 1, 1), .78, detail=colour, bump=lambda P: F(.0012) * NOISE.fbm(P * F((70, 26, 40)), 2) + F(.0008) * np.minimum(CELLS(P * F(1 / .010))[0] * 2.2, 1) * (P[:, 2] < .58), grain=.02, wash=.5)
    A = asset.Asset("dier_flamingo", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(H, *H.box(), skin, k=.018)
    for q in (1, -1):
        L = [np.array(p) * (q, 1, 1) for p in hind]
        fld.cap(L[0], L[1], .050, .019, skin, k=.04)
        fld.cap(L[1], L[2], .0125, .0105, skin, k=.012)
        fld.cap(L[2], L[3], .0105, .0098, skin, k=.004)
        fld.ell(L[2], (.0165, .018, .021), skin, k=.008)
        for i in (-1, 0, 1):
            fld.cap(L[3] + v(0, 0, -.004), L[3] + v(i * .036, -.070 + .012 * abs(i), -.009), .0088, .0060, skin, k=.006)
        fld.ell(L[3] + v(0, -.034, -.010), (.030, .036, .0045), skin, k=.006)                       # skin between its toes
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .95), e - .02, e + .02, skin, k=.003, cut=True)
    A.sculpt(fld, .0044 / fast, int(8000 * fast), weights=B.weights, keep=.02)
    B.eyes(A, *ex, disc=.9, look=80, up=2, iris=(.98, .80, .28), rim=(.60, .20, .18), lid=Mat((.98, .66, .60), .6, grain=0., wash=.2), pupil=.52, gap=64, roll=0)
    # the bill that goes straight and then thinks better of it

    def beak(P, N, o):
        s, z = H.local(P)
        o["rgb"][:] = lin((.985, .86, .80))
        mixc(o, BLACK, ramp(-z, .034, .042))
        o["rough"][:] = .34
    BILL = Mat((1, 1, 1), .34, detail=beak, grain=.02, wash=.3)
    gape = 9.
    up_, lo_ = geo.Field(), geo.Field()
    up_.tube([H.world(0, .050, .004), H.world(0, .095, .002), H.world(0, .128, -.016), H.world(0, .142, -.050), H.world(0, .136, -.078)], [.0200, .0165, .0150, .0100, .0030], BILL)
    B.hard(A, up_, "head", .0034, 420)
    R = geo.rx(gape)
    turned = lambda p: R @ (np.asarray(p) - hinge) + hinge  # noqa: E731
    lo_.tube([turned(H.world(0, .050, -.016)), turned(H.world(0, .088, -.022)), turned(H.world(0, .112, -.040)), turned(H.world(0, .122, -.064))], [.0160, .0150, .0125, .0035], BILL)
    B.hard(A, lo_, "jaw", .0034, 320)

    def pen(P, N, o, q=1):
        x, y = np.abs(P[:, 0]), P[:, 1]
        o["rgb"][:] = lin(CORAL)
        mixc(o, PINK, .7 * ramp(NOISE.fbm(P * F(9), 2), -.1, .3) * (y < .1))
        far = np.where(x < .56, ramp(y + .03 * NOISE.fbm(P * F(9), 2), .12, .15), ramp(y + .5 * (x - .56), .05, .09))
        mixc(o, BLACK, far)
        o["rgb"] *= (1 + .14 * NOISE.fbm(P * F((90, 9, 90)), 2))[:, None]
        o["rough"][:] = .70
    wings(B, A, fast, [(.070, -.050), (.300, .020), (.545, -.050), (.720, -.015)], (.034, .028, .020, .010), pen, (0, 6, (.205, .22), (.036, .034), 12), (12, 66, (.29, .26), (.024, .017), 9), .820, lambda P: F(.0008) * NOISE.fbm(P * F((90, 10, 90)), 2))

    def shut(P, N, o):
        o["rgb"][:] = lin(PINK)
        w = NOISE.fbm(P * F(9), 2)
        mixc(o, CORAL, ramp(P[:, 1] + .9 * (.76 - P[:, 2]) + .05 * w, -.02, .10))
        mixc(o, BLACK, ramp(P[:, 1] + .9 * (.76 - P[:, 2]) + .02 * w, .245, .262))
        o["rgb"] *= (1 + .10 * NOISE.fbm(P * F((60, 12, 60)), 2))[:, None]
        o["rough"][:] = .72
    for e, q in SIDES:
        f = geo.Field()
        m = Mat((1, 1, 1), .72, detail=shut, grain=.02, wash=.4, bump=lambda P: F(.0010) * NOISE.fbm(P * F((60, 14, 60)), 2))
        for i in range(9):
            t = i / 8
            at = np.array((q * np.interp(t, [0, .4, 1], [.090, .112, .032]), np.interp(t, [0, 1], [-.070, .330]), np.interp(t, [0, .3, 1], [.825, .800, .690])))
            f.ell(at, (np.interp(t, [0, .4, 1], [.020, .022, .010]), .080, np.interp(t, [0, .35, .8, 1], [.048, .088, .052, .018])), m, R=geo.rx(-16), k=.018)
        B.hard(A, f, f"arm_{e}", .0052 / fast, int(1500 * fast))
    tail(B, A, (0, .245, .705), 5, .10, .10, (.024, .06), -20, lambda P, N, o: (o["rgb"].__setitem__(slice(None), lin(CORAL)), o["rough"].__setitem__(slice(None), .75)))
    seat, _ = T.rim(T.place(.0, .8), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .136, -.076)]
    B.info["gape"] = gape
    return A, B


# ================================================================ the duck and her little ones
def duck(size, fast):
    return paddler(size, fast, False)


def duckling(size, fast):
    return paddler(size, fast, True)


def paddler(size, fast, kid):
    if kid:
        S = .215
        T = Trunk([(.420, .470, .020, .020, .020), (.370, .450, .070, .060, .060), (.260, .400, .165, .130, .140), (.080, .370, .225, .185, .200), (-.090, .390, .215, .180, .195), (-.200, .460, .165, .150, .150), (-.250, .560, .125, .125, .118), (-.265, .640, .115, .115, .110)], smooth=5)
        H = Head((0, -.285, .760), [(-.185, .040, .050, -.046), (-.150, .108, .112, -.106), (-.070, .168, .166, -.150), (.020, .176, .170, -.156), (.095, .140, .120, -.128), (.145, .088, .062, -.090), (.172, .040, .010, -.050)], sq=2.1)
        ex = (.140, .062, .040, .0330)
        spine = ([("hips", (.110, .380)), ("tail1", (.330, .440))], [("back", (.040, .380)), ("chest", (-.080, .400)), ("neck1", (-.225, .500))])
        hind = [(.105, .060, .270), (.112, .020, .190), (.112, .050, .085), (.112, .010, .030), (.112, -.110, .014)]
        hr = [.075, .050, .030, .028, .022]
    else:
        S = .50
        T = Trunk([(.580, .450, .016, .014, .014), (.520, .440, .062, .040, .044), (.400, .390, .130, .090, .110), (.210, .345, .186, .140, .165), (.010, .330, .200, .160, .180), (-.170, .350, .180, .155, .175), (-.285, .420, .124, .125, .130), (-.340, .520, .080, .082, .082), (-.350, .620, .066, .068, .066),
                   (-.350, .710, .062, .064, .062)], smooth=5)
        H = Head((0, -.372, .780), [(-.100, .034, .040, -.036), (-.075, .066, .072, -.064), (-.020, .092, .096, -.082), (.035, .092, .084, -.080), (.080, .070, .050, -.064), (.108, .038, .018, -.040)], sq=2.1)
        ex = (.0800, .028, .026, .0165)
        spine = ([("hips", (.140, .345)), ("tail1", (.440, .410))], [("back", (.050, .345)), ("chest", (-.120, .360)), ("neck1", (-.315, .465)), ("neck2", (-.350, .600))])
        hind = [(.090, .060, .240), (.098, .020, .170), (.098, .045, .080), (.098, .010, .028), (.098, -.095, .012)]
        hr = [.070, .044, .024, .024, .018]
    B = Dier("eendje" if kid else "eend", S, T, size)
    B.head = H
    B.headin = (-.06, .03)
    B.spine(*spine, H.at)
    far = H.s[-1]
    hinge = H.world(0, far - .045, -.045 if kid else -.026)
    B.bone("jaw", "head", hinge)
    B.sight(*ex[:3])
    B.limb(["thigh", "shin", "shank", "toes"], "hips", hind, hr, reach=.04, tau=.014)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1] - .02, 0.)}
    for e, q in SIDES:
        B.bone(f"arm_{e}", "chest", (q * (.195 if kid else .165), -.090, .430 if kid else .430))
    MAIN, SOFT_, ORANGE = ((1.00, .840, .270), (1.00, .930, .560), (.98, .52, .13)) if kid else ((.985, .975, .945), (.90, .89, .86), (.985, .56, .11))

    def colour(P, N, o):
        w = NOISE.fbm(P * F(7.) + 5, 3)
        o["rgb"][:] = lin(MAIN)
        mixc(o, SOFT_, (.75 if kid else .45) * ramp(-N[:, 2] + .3 * w, .0, .7))
        if kid:
            mixc(o, (.86, .62, .22), .45 * ramp(N[:, 2] + .4 * w, .45, 1.))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, (.10, .08, .07), .9 * (1 - ramp(d, ex[3] * 1.05, ex[3] * 1.4)))
        lg = B.legs(P) * (1 - ramp(P[:, 2], .130, .165))
        mixc(o, ORANGE, lg)
        o["rough"] = np.where(lg > .5, .45, .80).astype(F)

    def fine(P):
        c, _ = CELLS(P * F((1 / .020, 1 / .038, 1 / .024)))
        return F(.0006 if not kid else .0) * np.minimum(c * 2.0, 1) ** F(.7) + F(.0012) * NOISE.fbm(P * F((40, 26, 40)), 2)
    skin = Mat((1, 1, 1), .8, detail=colour, bump=fine, grain=.02, wash=.5)
    A = asset.Asset("dier_eendje" if kid else "dier_eend", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(H, *H.box(), skin, k=.05 if kid else .035)
    for q in (1, -1):
        L = [np.array(p) * (q, 1, 1) for p in hind]
        fld.cap(L[0], L[1], hr[0], hr[1], skin, k=.05)
        fld.cap(L[1], L[2], hr[1] * .9, hr[2], skin, k=.02)
        fld.cap(L[2], L[3], hr[2], hr[3] * .92, skin, k=.008)
        for i in (-1, 0, 1):
            fld.cap(L[3] + v(0, 0, -.008), L[4] + v(i * .055, .020 * abs(i), 0), hr[3] * .8, .013, skin, k=.010)
        fld.ell(L[3] + v(0, -.058, -.014), (.062, .064, .009), skin, k=.012)                       # its paddles
        fld.ell(H.world(q * ex[0] * .92, ex[1] - .010, ex[2] - ex[3] * 2.4), ((.052, .066, .048) if kid else (.030, .042, .030)), skin, k=.03)      # cheeks
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .95), e - .05, e + .05, skin, k=.005, cut=True)
    A.sculpt(fld, .0070 / fast, int(7000 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.95, look=66, up=4, iris=(.10, .06, .04), rim=(.03, .02, .02), lid=Mat(SOFT_, .7, grain=0., wash=.2), pupil=.80, gap=62, roll=0)
    BILL = Mat(ORANGE, .36, grain=.02, wash=.4)
    gape = 11.
    R = geo.rx(gape)
    turned = lambda p: R @ (np.asarray(p) - hinge) + hinge  # noqa: E731
    k = 1.25 if kid else 1.
    z0 = -.022 if kid else -.006
    up_, lo_ = geo.Field(), geo.Field()
    up_.ell(H.world(0, far + .010, z0 + .006), (.048 * k, .055, .026 * k), BILL)
    up_.ell(H.world(0, far + .062 * k, z0 - .010), (.052 * k, .060 * k, .013 * k), BILL, k=.030)
    up_.ell(H.world(0, far + .104 * k, z0 - .014), (.042 * k, .028 * k, .010 * k), BILL, k=.016)
    B.hard(A, up_, "head", .0052, 460)
    c = turned(H.world(0, far + .050 * k, z0 - .030 * k))
    lo_.ell(c, (.043 * k, .070 * k, .010 * k), BILL, R=R)
    lo_.ell(turned(H.world(0, far - .014, z0 - .028 * k)), (.036 * k, .036, .014 * k), BILL, k=.02)
    B.hard(A, lo_, "jaw", .0052, 300)

    def shut(P, N, o):
        o["rgb"][:] = lin(MAIN)
        mixc(o, SOFT_, .7 * ramp(np.sin((P[:, 1] * 1.2 - P[:, 2] * .6) * F(2 * np.pi / .075) + 1.5 * NOISE.fbm(P * F(5), 2)), .55, .95))
        o["rough"][:] = .78
    if kid:
        for e, q in SIDES:                                                                         # two little stumps
            f = geo.Field()
            m = Mat(tuple(.84 * c for c in MAIN), .85, grain=.10, wash=.4)
            f.ell((q * .212, -.020, .400), (.026, .100, .058), m, R=geo.rx(-14))
            f.ell((q * .204, .070, .385), (.016, .060, .034), m, R=geo.rx(-20), k=.03)
            B.hard(A, f, f"arm_{e}", .0070, 500)
        A.light = .28
    else:
        for e, q in SIDES:
            f = geo.Field()
            m = Mat((1, 1, 1), .78, detail=shut, grain=.02, wash=.4, bump=lambda P: F(.0016) * NOISE.fbm(P * F((40, 9, 40)), 2))
            for i in range(9):
                t = i / 8
                at = np.array((q * np.interp(t, [0, .4, 1], [.172, .192, .060]), np.interp(t, [0, 1], [-.130, .440]), np.interp(t, [0, .3, 1], [.395, .390, .450])))
                f.ell(at, (np.interp(t, [0, .4, 1], [.026, .028, .012]), .105, np.interp(t, [0, .35, .8, 1], [.070, .115, .060, .022])), m, R=geo.rx(10), k=.024)
            B.hard(A, f, f"arm_{e}", .0070 / fast, int(1500 * fast))
        tail(B, A, (0, .520, .445), 5, .14, .15, (.034, .08), 26, lambda P, N, o: (o["rgb"].__setitem__(slice(None), lin(MAIN)), o["rough"].__setitem__(slice(None), .75)))
        A.light = .34
    seat, _ = T.rim(T.place(.0, .35), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, far + .10 * k, z0 - .02)]
    B.info["gape"] = gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.35)
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = (.050 if kid else .0165) * ramp(P[:, 2], .15, .24)
        for q in (1, -1):
            L = L * ramp(np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1), ex[3] * 1.1, ex[3] * 1.7)
        s, z = H.local(P)
        L = L * (1 - ramp(s, far - .05, far - .02) * (H(P) < .03))
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.how = dict(shell=((4200, 11), (1900, 7), (700, 3)) if kid else ((4200, 8), (1900, 5), (700, 2)), lock=0, fine=9. if kid else 12., deep=.74 if kid else .86)
    return A, B


LOOKS_FLAMINGO = [((0, .0, .74), 4.2, 50, 6), ((0, -.16, 1.28), 1.5, 40, 4), ((0, .05, .76), 4.4, 145, 24), ((0, .0, .72), 3.9, 88, 3)]
LOOKS_EEND = [((0, .0, .22), 1.7, 50, 9), ((0, -.16, .38), .75, 34, 5), ((0, .02, .22), 1.8, 145, 20), ((0, .0, .22), 1.6, 88, 3)]
LOOKS_EENDJE = [((0, .0, .10), .85, 50, 9), ((0, -.05, .16), .42, 34, 5), ((0, .0, .10), .85, 145, 20), ((0, .0, .10), .80, 88, 3)]
LOOKS_UIL = [((0, .04, .30), 2.2, 30, 5), ((0, -.02, .50), .9, 14, 3), ((0, .05, .32), 2.4, 145, 24), ((0, .04, .30), 2.0, 88, 3)]
LOOKS_OOIEVAAR = [((0, .02, .66), 4.0, 50, 6), ((0, -.18, 1.12), 1.5, 40, 4), ((0, .05, .70), 4.2, 145, 24), ((0, .04, .64), 3.6, 88, 3)]
LOOKS = LOOKS_UIL
