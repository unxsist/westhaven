"""The seal: a fat torpedo with the face of a wet dog. It lies on its belly, its hind flippers folded behind it like hands. Variant zeehondje: the pup,
white and woolly with eyes like marbles. Both have the same joints. 1 unit is S metres."""
from dierkit import *  # noqa: F401,F403


def make(size=2048, fast=1.0, variant=None):
    kid = variant == "zeehondje"
    S, fat, big = (.60, 1.16, 1.34) if kid else (1.0, 1., 1.)
    rows = [(.80, .085, .036, .030, .030), (.70, .095, .060, .046, .050), (.56, .115, .096, .078, .082), (.38, .145, .142, .118, .120), (.16, .180, .192, .162, .162), (-.06, .200, .214, .182, .184),
            (-.26, .215, .202, .172, .182), (-.42, .246, .170, .146, .165), (-.54, .290, .136, .122, .136), (-.62, .334, .114, .108, .116), (-.68, .368, .102, .100, .100)]
    T = Trunk([(y, z + (.02 if kid else 0) * (1 - abs(y)), a * fat, u * fat, d * (1.06 if kid else 1)) for y, z, a, u, d in rows])
    B = Dier("zeehond", S, T, size)
    h_ = lambda q: tuple(float(w) * big for w in q)  # noqa: E731
    H = B.head = Head((0, -.70, .392 + (.03 if kid else 0)), [h_(q) for q in ((-.112, .030, .040, -.040), (-.092, .068, .072, -.068), (-.045, .099, .096, -.090), (.010, .106, .098, -.094), (.052, .096, .076, -.084), (.086, .075, .048, -.072), (.112, .058, .028, -.062), (.132, .040, .012, -.050), (.146, .020, -.002, -.038))], pitch=-6, sq=2.25)
    B.headin = (-.055 * big, .035 * big)
    J = (.045 * big, -.040 * big)
    line = [h_(q) for q in ((-.06, -.028), (.045, -.034), (.070, -.045), (.095, -.050), (.122, -.040), (.17, -.036))]
    M = B.mouth = Mouth(H, J, line, gape=12, lip=.004)
    B.spine([("hips", (.30, .155)), ("tail1", (.52, .120)), ("tail2", (.68, .098))], [("back", (.06, .19)), ("chest", (-.20, .21)), ("neck1", (-.42, .246)), ("neck2", (-.56, .300))], H.at)
    B.bone("jaw", "head", M.joint)
    ex = tuple(np.array((.064, .056, .030, .0245)) * (big * (1.06 if kid else 1)))
    B.sight(*ex[:3])
    arm = [(.150 * fat, -.270, .118), (.238 * fat, -.215, .056), (.338 * fat, -.130, .020)]
    vin = [(.024, .740, .092), (.052, .870, .086), (.094, 1.010, .084)]
    for e, q in SIDES:
        for pre, up, L in ((("arm", "hand"), "chest", arm), (("vin", "teen"), "tail2", vin)):
            for n, a in zip(pre, L):
                B.bone(f"{n}_{e}", up, np.array(a) * (q, 1, 1))
                up = f"{n}_{e}"
    B.info["soles"] = {"hind": (.05, .30, 0.), "fore": (.24, -.20, 0.)}
    GREY, DEEP, SPOT, PALE, DARK = (.455, .470, .490), (.255, .270, .295), (.125, .130, .150), (.820, .800, .745), (.040, .036, .040)
    WHITE, CREAM = (.965, .955, .925), (.90, .87, .80)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(6.) + 3, 3)
        t, h = place(B, P)
        s, z = H.local(P)
        head = ramp(s, -.05 * big, .03 * big) * (H(P) < .08)
        if kid:
            o["rgb"][:] = lin(WHITE)
            mixc(o, CREAM, .75 * ramp(-h + .4 * w, -.1, .8))
            mixc(o, (.76, .73, .68), .35 * ramp(w, .1, .6) * (1 - head))
        else:
            o["rgb"][:] = lin(GREY)
            mixc(o, DEEP, .85 * ramp(h + .30 * w, .25, .95))
            mixc(o, PALE, .92 * ramp(-h + .22 * w, .10, .62))
            # rings and spots, big on its back, small on its flanks
            for k, (cell, much) in enumerate(((13., .95), (24., .8))):
                c, num = CELLS(P * F((cell, cell * .8, cell)) + F(.35) * NOISE.fbm(P * F(9) + k, 2)[:, None])
                near = ramp(c, .22, .50) * (num > (.42 if k else .50))
                mixc(o, SPOT, much * near * ramp(h + .2 * w, -.45 + .25 * k, .15) * (1 - .7 * head))
            mixc(o, PALE, .8 * head * ramp(-z + .010 * w, .012, .045))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, DARK, .95 * (1 - ramp(d, ex[3] * 1.08, ex[3] * (1.30 if kid else 1.55))))
            for i in range(9):                                      # the dots his whiskers come out of
                c = np.float32(H.world(q * (.030 + .009 * (i % 3)) * big, (.126 - .010 * (i % 3)) * big, (-.020 - .009 * (i // 3)) * big))
                mixc(o, DARK, .65 * (1 - ramp(np.linalg.norm(P - c, axis=1), .0018 * big, .0034 * big)))
        mixc(o, DARK, .8 * np.exp(-(M.above(P) / F(.0032)) ** 2) * ramp(s, .055 * big, .08 * big))
        o["rgb"] *= (1 + .06 * NOISE.fbm(P * F(26), 2))[:, None]
        o["rough"][:] = .62 if kid else .34
    skin = mouthy(B, Mat((1, 1, 1), .5, detail=colour, bump=lambda P: F(.0009) * NOISE.fbm(P * F((52, 16, 52)), 2), grain=.02, wash=.35), inner=(.80, .44, .46), deep=(.34, .11, .14))
    A = asset.Asset("dier_zeehondje" if kid else "dier_zeehond", B.C, size)
    black = Mat((.045, .038, .042), .18, grain=0., wash=.4, bump=lambda P: F(.0006) * NOISE.fbm(P * F(160), 2))
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.045)
    for q in (1, -1):
        fld.ell(H.world(q * .032 * big, .122 * big, -.026 * big), tuple(np.array((.034, .034, .027)) * big), skin, k=.016 * big)      # the thick lip under his whiskers
        fld.ell(H.world(q * .062 * big, .020 * big, -.040 * big), tuple(np.array((.040, .055, .044)) * big), skin, k=.03)          # and his cheeks
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .05, e + .05, skin, k=.005, cut=True)
        fld.ell(np.array((q * .150 * fat, -.262, .130)), (.070, .100, .070), skin, k=.05)                                         # the shoulder
    snout(fld, B, skin, 0, .143 * big, .004 * big, tuple(np.array((.019, .012, .013)) * big), tuple(np.array((.006, .006, .0045)) * big), .0085 * big, black)
    A.sculpt(fld, .0058 / fast * (1.15 if kid else 1), int(9500 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.97, look=40, up=10, iris=(.070, .040, .026), rim=(.02, .015, .015), lid=Mat((.86, .84, .80) if kid else (.27, .28, .30), .6, grain=0., wash=.3), pupil=.84, gap=70, roll=0)

    def paddle(L, wide, thin, up):
        """A flat hand along three joints, so wide and so thin at each; up: the way its back looks."""
        up = np.float32(unit(np.array(up, float)))

        def fn(P):
            best = np.full(len(P), 9., F)
            for i in range(len(L) - 1):
                a, b = L[i].astype(F), (L[i + 1] - L[i]).astype(F)
                bl = float(np.linalg.norm(b))
                h = np.clip((P - a) @ b / (b @ b), 0, 1)
                r = P - a - h[:, None] * b
                f = b / bl
                n = up - f * (up @ f)
                n = n / np.linalg.norm(n)
                x, y, t = r @ np.cross(f, n), r @ n, r @ f
                wd, tt = wide[i] + h * (wide[i + 1] - wide[i]), thin[i] + h * (thin[i + 1] - thin[i])
                rib = 1 - .16 * np.cos(np.clip(x / wd, -1.2, 1.2) * 2 * math.pi * 1.25) * (i + h) / len(L)                       # five fingers under the skin
                d = (np.sqrt((x / wd) ** 2 + (y / (tt * rib)) ** 2 + (t / wd) ** 2) - 1) * tt * .8
                g = np.clip(.5 + .5 * (d - best) / F(.03), 0, 1)
                best = d * (1 - g) + best * g - F(.03) * g * (1 - g)
            return best.astype(F)
        return fn

    def skinny(P, N, o):
        o["rgb"][:] = lin(CREAM if kid else GREY)
        w = NOISE.fbm(P * F(14.), 3)
        mixc(o, DEEP if not kid else (.70, .67, .62), .6 * ramp(w, -.2, .5))
        if not kid:
            mixc(o, SPOT, .5 * ramp(NOISE.fbm(P * F(30.) + 9, 2), .15, .35))
        o["rough"][:] = .45
    for e, q in SIDES:
        for names, L, wide, thin, up in ((("arm", "hand"), arm, (.056, .064, .030), (.034, .017, .007), (q * .35, 0, 1.)), (("vin", "teen"), vin, (.034, .052, .050), (.024, .014, .006), (q * 1., 0, .25))):
            L = [np.array(p) * (q, 1, 1) for p in L]
            pts = np.array(L)
            ff = geo.Field()
            ff.add(paddle(L, wide, thin, up), pts.min(0) - .09, pts.max(0) + .09, Mat((1, 1, 1), .5, detail=skinny, grain=.02, wash=.35))
            joint = [f"{n}_{e}" for n in names]

            def w(P, L=L, joint=joint):
                P = np.asarray(P, float)
                f = L[2] - L[0]
                h = (P - L[0]) @ f / (f @ f)
                m = (L[1] - L[0]) @ f / (f @ f)
                k = ramp(h, m - .14, m + .14)
                W = np.zeros((len(P), len(B.C.names)))
                W[:, B.C.i[joint[0]]], W[:, B.C.i[joint[1]]] = 1 - k, k
                return W
            A.sculpt(ff, .0042 / fast, int(1200 * fast), weights=w, keep=0.)
            # its nails
            nl = geo.Field()
            f = unit(L[2] - L[1])
            n = unit(np.array(up) - f * np.dot(up, f))
            side = np.cross(f, n)
            for i in range(5):
                a = L[2] + side * (i - 2) * wide[2] * .40 + f * wide[2] * (.72 - .10 * abs(i - 2)) + n * .003
                nl.cap(a, a + f * .020 - n * .002, .0040, .0014, Mat((.10, .09, .095), .35, grain=0., wash=.2), k=0.)
            B.hard(A, nl, joint[1], .0022, 260)
    # whiskers
    wh = geo.Field()
    for q in (1, -1):
        for i in range(7):
            a = math.radians(-30 + 12 * i)
            c = H.world(q * .044 * big, .128 * big, (-.022 - .004 * (i % 3)) * big)
            d = H.way(q * math.cos(a) * .92, .10 - .16 * (i % 2), math.sin(a) * .5 - .15)
            wh.tube([c, c + d * .060 * big, c + d * .115 * big + (0, 0, -.016)], [.0014, .0011, .0006], Mat((.95, .93, .88), .4, grain=0., wash=0.), k=0.)
    B.hard(A, wh, "head", .0015, 420)
    seat, _ = T.rim(T.place(.05, .20), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .152 * big, -.004 * big)]
    B.info["gape"] = M.gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        head = ramp(s, -.05 * big, .04 * big) * (H(P) < .06)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.12)
        G = G * (1 - head)[:, None] + (np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None]).astype(F) * head[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = (.050 if kid else .0085) * (1 - head) + (.024 if kid else .0050) * head
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.15, ex[3] * 1.9)
        L = L * (1 - ramp(s, .126 * big, .138 * big) * ramp(z, -.014 * big, -.006 * big))
        L = L * (1 - np.exp(-(M.above(P) / F(.006)) ** 2) * ramp(s, .05 * big, .08 * big) * .97)
        L = L * (1 - ramp(-N[:, 2], .75, .95) * (P[:, 2] < .03))
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .42 if kid else .16
    A.how = dict(shell=((4600, 14 if kid else 9), (2200, 7), (900, 4)), lock=0, fine=9. if kid else 11., deep=.60)
    return A, B


LOOKS = [((0, .10, .20), 3.0, 52, 9), ((0, -.72, .40), .92, 24, 4), ((0, .10, .20), 3.0, 142, 18), ((0, .10, .20), 3.0, 90, 3)]
LOOKS_ZEEHONDJE = [((0, .06, .13), 1.9, 52, 9), ((0, -.44, .26), .72, 22, 4), ((0, .06, .13), 1.9, 142, 18), ((0, .06, .13), 1.9, 90, 3)]
