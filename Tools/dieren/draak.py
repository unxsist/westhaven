"""The kind dragon: green as young grass with a belly of honey, wings like a sunset, and a smile. 1.75 m to the unit, eight metres from tip to tip."""
from dierkit import *  # noqa: F401,F403

S = 1.75
WING = [(.150, -.200, 1.120), (.520, .060, 1.330), (.900, -.215, 1.360), (1.420, -.110, 1.340), (2.150, .260, 1.300)]


def make(size=2048, fast=1.0, variant=None):
    T = Trunk([(1.82, .46, .012, .012, .012), (1.62, .45, .036, .036, .036), (1.36, .47, .062, .062, .064), (1.08, .53, .100, .100, .105), (.82, .63, .150, .150, .165), (.56, .74, .218, .205, .250), (.28, .82, .275, .245, .320), (-.02, .865, .285, .255, .340),
               (-.28, .915, .250, .240, .300), (-.46, 1.00, .190, .195, .220), (-.575, 1.13, .148, .155, .165), (-.645, 1.27, .130, .138, .140), (-.70, 1.38, .128, .130, .130)])
    B = Dier("draak", S, T, size)
    H = B.head = Head((0, -.72, 1.425), [(-.11, .100, .100, -.100), (-.02, .172, .172, -.150), (.08, .188, .186, -.168), (.17, .168, .150, -.166), (.26, .140, .096, -.150), (.35, .132, .082, -.138), (.43, .118, .070, -.120), (.485, .080, .040, -.096), (.505, .036, .006, -.066)], pitch=-9, sq=2.25)
    B.headin = (-.06, .05)
    M = B.mouth = Mouth(H, (.12, -.080), [(-.1, -.030), (.10, -.044), (.18, -.078), (.28, -.098), (.38, -.094), (.47, -.074), (.53, -.066)], gape=15, lip=.009)
    B.spine([("hips", (.34, .81)), ("tail1", (.74, .665)), ("tail2", (1.06, .535)), ("tail3", (1.36, .47)), ("tail4", (1.62, .45))], [("back", (.04, .86)), ("chest", (-.26, .91)), ("neck1", (-.50, 1.04)), ("neck2", (-.625, 1.22))], H.at)
    B.bone("jaw", "head", M.joint)
    ex = (.140, .160, .064, .0520)
    for e, q in SIDES:                                     # the eyes themselves go with the head: the bones are needed for the wings
        B.bone(f"lid_{e}", "head", H.world(q * ex[0], ex[1], ex[2]))
    names = [f"wing{i}" for i in (1, 2, 3, 4)]
    for e, q in SIDES:
        up = "chest"
        for n, a in zip(names, WING):
            B.bone(f"{n}_{e}", up, np.array(a) * (q, 1, 1))
            up = f"{n}_{e}"
    hind, fore = [(.185, .32, .74), (.235, .18, .46), (.216, .34, .185), (.216, .285, .058)], [(.175, -.29, .74), (.222, -.21, .45), (.206, -.30, .165), (.206, -.335, .055)]
    hr, fr, foot = [.185, .130, .094, .100], [.135, .104, .088, .094], .108
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.07, tau=.022)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.06, tau=.020)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    ix = B.C.i
    GREEN, DEEP, LIME, HONEY, SUN, RED, PLUM, CREAM = (.30, .66, .40), (.10, .42, .36), (.62, .86, .38), (1., .88, .58), (1., .72, .20), (.94, .36, .18), (.48, .18, .38), (1., .95, .80)

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(3.4) + 5, 3)
        lg = B.legs(P)
        o["rgb"][:] = lin(GREEN)
        mixc(o, DEEP, ramp(h + .22 * w, .05, .85) * (1 - lg * .7))
        mixc(o, LIME, .55 * ramp(-np.abs(h + .10 * w), -.35, .0) * (1 - lg))
        s, z = H.local(P)
        body = 1 - ramp(s, -.08, .02)
        # his belly: honey, in broad plates from the throat to the tail
        belly = ramp(-h + .08 * w, .46, .58) * (1 - lg) * body * (1 - ramp(np.abs(P[:, 0]), .17, .23))
        mixc(o, HONEY, belly)
        o["rgb"] *= (1 - .30 * belly * np.exp(-(((P[:, 1] * F(.8) + P[:, 2] * F(.6)) * F(13) % 1 - .5) / F(.10)) ** 2))[:, None]
        c, n = CELLS(P * F(1 / .125) + F(.25) * w[:, None])
        spot = ramp(c, .36, .52) * ramp(n, .52, .58) * ramp(h, -.15, .15) * body * (1 - lg)
        mixc(o, DEEP, .60 * spot)
        mixc(o, SUN, .75 * ramp(c, .66, .76) * ramp(n, .52, .58) * ramp(h, -.15, .15) * body * (1 - lg))
        mixc(o, DEEP, .35 * lg * ramp(.30 - P[:, 2] + .03 * w, .0, .16))
        f = ramp(s, -.03, .06)
        mixc(o, HONEY, f * ramp(-z + .03 * w, .030, .085))
        mixc(o, LIME, .6 * f * ramp(s, .22, .34) * ramp(z + .02 * w, -.03, .03))
        mixc(o, (.96, .50, .42), .55 * f * np.exp(-(((s - .215) / .055) ** 2 + ((z + .052) / .040) ** 2)))            # red cheeks
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, CREAM, .85 * f * (1 - ramp(d, ex[3] * 1.22, ex[3] * 1.55)))
    skin = mouthy(B, hide(B, colour, size=.024, fine=.0095, depth=.0016, wrinkle=.0022, groove=.34, rough=.56))
    A = asset.Asset("dier_draak", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.08)
    socket(fld, B, skin, *ex, look=48, brow=(.046, .062, .022), browat=(-.030, -.01, .062), ringr=.009)
    for q in (1, -1):
        fld.ell(H.world(q * .118, .10, -.060), (.072, .100, .088), skin, k=.05)
        fld.ell(H.world(q * .062, .430, .062), (.036, .040, .028), skin, k=.022)                   # round nostrils
        fld.ell(H.world(q * .066, .458, .066), (.014, .016, .012), skin, k=.008, cut=True)
        fld.ell((q * .160, -.28, .82), (.100, .17, .20), skin, k=.07)
        # ears like fins
        a, b = H.world(q * .150, .010, .080), H.world(q * .330, -.120, .150)
        ax = unit(b - a)
        up_ = unit(H.u - ax * (H.u @ ax))
        nn = np.cross(ax, up_)

        def fin(P, a=np.float32(a), ax=np.float32(ax), up_=np.float32(up_), nn=np.float32(nn), LL=float(np.linalg.norm(b - a))):
            p = P - a
            x, y, zz = p @ ax / LL, p @ up_, p @ nn
            w_ = np.interp(x, [-.1, .1, .45, .8, 1.02], [.03, .055, .082, .060, .006]).astype(F) * (1 + F(.10) * np.cos(x * F(20)))
            return smax(np.abs(zz + F(.25) * y * y / F(.08) * F(.10)) - F(.011), np.maximum(np.abs(y) - w_, np.maximum(-x - F(.1), x - F(1.03)) * F(LL)) * F(.8), .008)
        fld.add(fin, np.minimum(a, b) - .11, np.maximum(a, b) + .11, skin, k=.018)
    pillar(A, B, fld, skin, hind, hr, foot=foot, toes=3, bulge=((.205, .26, .62), (.120, .200, .225), -12), nail=((.98, .90, .72), (.80, .62, .42))) if False else column(fld, skin, hind, hr, foot, bulge=((.205, .26, .62), (.120, .200, .225), -12))
    column(fld, skin, fore, fr, foot * .95)
    for limb, w in ((hind, foot), (fore, foot * .95)):
        for q in (1, -1):
            for i in range(3):
                c = np.array(limb[-1]) * (q, 1, 0) + ((i - 1) * w * .74, -w * (1.42 if i == 1 else 1.20), w * .42)
                fld.add(lambda P, c=c, w=w: np.maximum(geo.ellipsoid(P, c, (w * .40, w * .58, w * .46)), .003 - P[:, 2]), c - w * .8, c + w * .8, skin, k=.016)
    A.sculpt(fld, .0074 / fast, int(24000 * fast), weights=B.weights, keep=.03)
    B.bone = lambda *a, **k: None                                                                  # its eyes turn with the head
    keepone = B.C.one
    B.C.one = lambda P, n: keepone(P, "head" if n.startswith("eye_") else n)
    B.eyes(A, *ex, look=48, up=6, iris=(.98, .66, .14), rim=(.55, .22, .04), lid=skin, pupil=.56, gap=50, roll=8)
    B.C.one = keepone
    # nails, horns with round tips, and soft plates down his back to the arrow at the end of his tail
    for limb, w, b in ((hind, foot, "foot"), (fore, foot * .95, "hand")):
        for e, q in SIDES:
            h = geo.Field()
            for i in range(3):
                c = np.array(limb[-1]) * (q, 1, 0) + ((i - 1) * w * .74, -w * (1.86 if i == 1 else 1.64), w * .34)
                h.tube([c + v(0, .03, .012), c, c + v(0, -w * .26, -w * .16)], [w * .20, w * .19, w * .07], horn((.99, .93, .78), (.85, .68, .48), v(0, -1, -.4), c, w * .4))
            B.hard(A, h, f"{b}_{e}", .0055, 360)
    hs = geo.Field()
    for q in (1, -1):
        p0 = H.world(q * .092, .020, .150)
        hs.tube([p0, p0 + v(q * .025, .055, .090), p0 + v(q * .040, .135, .155), p0 + v(q * .036, .215, .185)], [.040, .036, .028, .015], horn((1., .90, .66), (.92, .58, .28), v(0, .6, .7), p0, .26))
    p0 = H.world(0, .335, .066)
    hs.tube([p0, p0 + v(0, -.005, .045)], [.028, .013], horn((1., .90, .66), (.92, .58, .28), v(0, 0, 1), p0, .06))
    B.hard(A, hs, "head", .0055, 900)

    def platec(P, N, o):
        tt = B.trunk.flat(P)[1]
        o["rgb"][:] = lin(SUN)
        mixc(o, RED, ramp(tt, .10, .30))
        o["rgb"] *= (1 + .12 * np.sin(P[:, 1] * F(160)))[:, None]
        o["rough"][:] = .5
    pm = Mat((1, 1, 1), .5, detail=platec, grain=.02, wash=.8, bump=lambda P: F(.0012) * np.sin(P[:, 1] * F(160)))
    pf = geo.Field()
    n = 15
    for i in range(n):
        y, z = np.interp(i, [0, n * .42, n * .70, n - 1], [1.56, .62, -.10, -.665]), 0
        t = T.place(y, float(np.interp(y, T.y[::-1], T.z[::-1])))
        if i > n - 5:
            t = np.interp(i, [n - 5, n - 1], [T.place(-.36, .95), T.place(-.69, 1.36)])
        if -.28 < T.point(t)[1] < -.02:                                                            # there he sits
            continue
        p, d = T.rim(t, 0)
        big = (.050 + .075 * math.sin(math.pi * min(1., (i + .8) / (n * .85))))
        R = geo.align((0, 0, 1), unit(d + v(0, .45, 0)))
        pf.add(lambda P, p=p, big=big, R=R: smax(geo.ellipsoid(P, p, (big * .22, big * .62, big * 1.10), R=R), -(P - np.float32(p)) @ np.float32(d) - F(.03), .006), p - big * 1.3, p + big * 1.3, pm)
    A.sculpt(pf, .0062 / fast, int(3400 * fast), weights=lambda P: B.weights(np.asarray(P) * np.array([0, 1, 1])), keep=0.)
    end, back = T.point(0), unit(T.point(0) - T.point(12))
    ar = geo.Field()

    def arrow(P, c=np.float32(end), bk=np.float32(back)):
        p = P - c
        y, x, z = p @ bk, np.abs(p[:, 0]), p[:, 2] + p[:, 1] * 0
        zz = p @ np.float32(np.cross(back, (1., 0, 0)))
        w = np.interp(y, [-.06, -.03, .03, .12, .20], [.012, .095, .105, .055, .004]).astype(F)
        return smax((x - w) * F(.75), np.abs(zz) - F(.024) * (1 - F(.5) * x / F(.11)), .012)
    ar.add(arrow, end - .24, end + .24, Mat(RED, .5, grain=.04, wash=.7))
    A.sculpt(ar, .0060, 700, weights=lambda P: B.C.one(P, "tail4"), keep=0.)

    # ---- the wings
    def armw(P, soft=.05):
        x = np.abs(P[:, 0])
        W = np.zeros((len(P), len(B.C.names)))
        c = [ramp(x, .10, .20), ramp(x, .520 - soft, .520 + soft), ramp(x, .900 - soft, .900 + soft), ramp(x, 1.420 - soft, 1.420 + soft)]
        base = ramp(P[:, 1], .0, .16)
        W[:, ix["back"]] = (1 - c[0]) * base
        W[:, ix["chest"]] = (1 - c[0]) * (1 - base)
        for e, q in SIDES:
            m = (P[:, 0] * q > 0)
            for k, n_ in enumerate(names):
                W[:, ix[f"{n_}_{e}"]] = (c[k] - (c[k + 1] if k < 3 else 0)) * m
        return W
    span = np.array([.10, .16, .24, .32, .42, .52, .60, .70, .80, .90, 1.00, 1.12, 1.26, 1.42, 1.56, 1.70, 1.84, 1.98, 2.10, 2.16])
    lead = np.interp(span, [.10, .15, .52, .90, 1.42, 1.62, 1.82, 2.02, 2.16], [-.20, -.200, .060, -.215, -.110, -.040, .055, .165, .255])
    trail = np.interp(span, [.10, .20, .34, .52, .66, .82, .98, 1.14, 1.32, 1.50, 1.70, 1.90, 2.06, 2.16], [.44, .55, .56, .66, .52, .60, .44, .50, .38, .43, .345, .375, .325, .285])
    high = np.interp(span, [.10, .15, .52, .90, 1.42, 2.16], [1.06, 1.12, 1.33, 1.36, 1.34, 1.30])
    up = [0., .08, .22, .40, .60, .80, .93, 1.]

    def web(P, N, o):
        x, y = np.abs(P[:, 0]), P[:, 1]
        le, tr = np.interp(x, span, lead), np.interp(x, span, trail)
        c = np.clip((y - le) / np.maximum(tr - le, .01), 0, 1)
        w = NOISE.fbm(P * F(3.5) + 2, 3)
        o["rgb"][:] = lin((1., .74, .30))
        mixc(o, RED, ramp(x + .14 * w + .25 * c, .75, 1.75) * .92)
        mixc(o, PLUM, ramp(c + .10 * w, .74, 1.0) * .70)
        mixc(o, (1., .90, .60), ramp(-(c - .14), -.18, .0) * .65)
        for px, pc, r in ((.46, .60, .085), (.80, .58, .078), (1.15, .56, .066), (1.48, .56, .052), (1.78, .55, .040)):
            d = np.hypot(x - px, (c - pc) * np.interp(px, span, trail - lead))
            mixc(o, CREAM, 1 - ramp(d, r - .008, r + .006))
            mixc(o, (.20, .62, .60), 1 - ramp(d, r * .66 - .006, r * .66 + .005))
        fib = np.sin(x * F(120) + c * F(9) + 3 * w)
        o["rgb"] *= (1 - .10 * ramp(fib, .3, .9))[:, None]
        o["rough"][:] = .52
    vane = Mat((1, 1, 1), .52, detail=web, grain=.02, wash=.3, bump=lambda P: F(.0010) * np.sin(np.abs(P[:, 0]) * F(120) + 3 * NOISE.fbm(P * F(3.5) + 2, 3)))
    for e, q in SIDES:
        W = [np.array(p) * (q, 1, 1) for p in WING]
        af = geo.Field()

        def armc(P, N, o):
            o["rgb"][:] = lin(GREEN)
            mixc(o, DEEP, ramp(N[:, 2] + .3 * NOISE.fbm(P * F(12), 2), .0, .8) * .8)
            mixc(o, SUN, ramp(np.abs(P[:, 0]), .86, 1.10))
            o["rgb"] *= (1 + .12 * NOISE.fbm(P * F(30), 2))[:, None]
            o["rough"][:] = .58
        m = Mat((1, 1, 1), .6, detail=armc, bump=lambda P: F(.0012) * NOISE.fbm(P * F(40), 2))
        af.cap(W[0] + v(-q * .05, .02, -.05), W[1], .085, .046, m)
        af.cap(W[1], W[2], .048, .038, m, k=.03)
        af.tube([W[2], W[3], (W[3] + W[4]) / 2 + v(q * .05, -.05, 0), W[4]], [.036, .024, .016, .007], m, k=.02)
        for bx, by in ((1.32, .375), (.98, .435)):                                                 # two fingers in the skin behind
            i = int(np.argmin(np.abs(span - bx)))
            af.tube([W[2], np.array([q * (W[2][0] * q * .5 + bx * .5), (W[2][1] + by) / 2 - .02, 1.352]), np.array([q * bx, by - .02, float(high[i])])], [.026, .017, .007], m, k=.02)
        p0 = W[2] + v(0, -.02, .01)
        af.tube([p0, p0 + v(q * .02, -.07, .03), p0 + v(q * .02, -.115, .015)], [.026, .021, .009], horn((.99, .93, .78), (.85, .68, .48), v(0, -1, 0), p0, .12), k=.008)
        A.sculpt(af, .0072, 2400, weights=armw, keep=0.)
        sheets = []
        for side in (1, -1):
            sheets.append(np.stack([np.stack([np.full(len(up), q * x), le + (tr - le) * np.array(up), h_ + side * .0055 * (1 - .7 * np.array(up)) + .050 * np.sin(np.pi * np.array(up)) * min(1., x / .4) - .03 * np.array(up)], 1) for x, le, tr, h_ in zip(span, lead, trail, high)]))
        n_, m_ = len(span), len(up)
        V = np.concatenate([s.reshape(-1, 3) for s in sheets])
        idx = np.arange(n_ * m_).reshape(n_, m_)
        top = np.stack([idx[:-1, :-1].ravel(), idx[1:, :-1].ravel(), idx[1:, 1:].ravel(), idx[:-1, 1:].ravel()], 1)
        rim = [(idx[i, 0], idx[i + 1, 0]) for i in range(n_ - 1)] + [(idx[n_ - 1, j], idx[n_ - 1, j + 1]) for j in range(m_ - 1)] + [(idx[i + 1, m_ - 1], idx[i, m_ - 1]) for i in range(n_ - 1)]
        rimq = np.array([(b_, a_, a_ + n_ * m_, b_ + n_ * m_) for a_, b_ in rim])
        Q = np.concatenate([top, top[:, ::-1] + n_ * m_, rimq])
        g = np.cross(V[top[20, 1]] - V[top[20, 0]], V[top[20, 2]] - V[top[20, 0]])
        if g[2] < 0:
            Q = Q[:, ::-1]
        Wt = armw(V.astype(F), .06)
        c = np.tile(np.array(up), n_ * 2)
        x = np.abs(V[:, 0])
        k = ramp(.46 - x, .0, .30) * ramp(c, .25, .95)
        Wt = Wt * (1 - k)[:, None]
        Wt[:, ix["back"]] += k * .6
        Wt[:, ix["hips"]] += k * .4
        A.skin(V, Q, Wt / Wt.sum(1, keepdims=True), vane, density=.85)
    tong = geo.Field()
    c1, c2 = H.world(0, .17, -.128), H.world(0, .42, -.118)
    p, q = M.open(c1), M.open(c2)
    tong.add(lambda P: np.maximum(geo.capsule(M.shut(P), c1, c2, .060, .036), np.abs(H.local(M.shut(P))[1] + F(.118)) - F(.012)), np.minimum(p, q) - .08, np.maximum(p, q) + .08, Mat((.94, .44, .48), .35, grain=.05))
    B.hard(A, tong, "jaw", .0062, 260)
    seat, _ = T.rim(T.place(-.16, .89), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat + v(0, 0, .01)]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .43, -.09)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, .1, 1.7), 17.5, 50, 16), ((0, -1.4, 2.3), 5.4, 28, 3), ((0, 0, 1.6), 17.5, 150, 26), ((0, 0, 1.4), 15, 88, 3)]
BOY = (1.9, -2.0, 0)
