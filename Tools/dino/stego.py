"""The stegosaurus: 2.7 m to the unit, 7 m long, its plates to 3.6 m."""
from kit import *  # noqa: F401,F403

S = 2.7


def make(size=2048, fast=1.0):
    T = Trunk([(1.32, .70, .014, .014, .016), (1.12, .665, .044, .050, .056), (.90, .675, .080, .092, .104), (.66, .735, .126, .145, .165), (.40, .815, .186, .195, .245), (.12, .845, .228, .222, .320), (-.14, .785, .240, .205, .330),
               (-.38, .675, .212, .176, .275), (-.56, .565, .160, .142, .200), (-.70, .495, .116, .114, .138), (-.82, .465, .096, .098, .106), (-.92, .462, .088, .090, .096)])
    B = Beast("stego", S, T, size)
    H = B.head = Head((0, -.865, .465), [(-.06, .070, .065, -.065), (.00, .100, .094, -.092), (.08, .110, .110, -.106), (.16, .092, .092, -.100), (.24, .070, .062, -.086), (.30, .054, .036, -.074), (.335, .022, .000, -.050)], pitch=-8, sq=2.3)
    B.headin = (-.04, .05)
    M = B.mouth = Mouth(H, (.085, -.045), [(-.1, -.018), (.05, -.022), (.11, -.044), (.19, -.052), (.28, -.044), (.36, -.044)], gape=15, lip=.008)
    B.spine([("hips", (.16, .845)), ("tail1", (.46, .79)), ("tail2", (.68, .73)), ("tail3", (.88, .675)), ("tail4", (1.06, .665))], [("back", (-.08, .80)), ("chest", (-.34, .69)), ("neck1", (-.58, .555)), ("neck2", (-.74, .48))], H.at)
    B.bone("jaw", "head", M.joint)
    hind, fore = [(.155, .18, .82), (.194, .04, .48), (.182, .18, .18), (.182, .13, .052)], [(.160, -.42, .53), (.196, -.33, .34), (.178, -.41, .13), (.178, -.435, .052)]
    B.limb(["thigh", "shin", "foot"], "hips", hind, [.150, .105, .078, .082], reach=.07, tau=.022)
    B.limb(["arm", "fore", "hand"], "chest", fore, [.108, .084, .070, .074], reach=.06, tau=.018)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    BODY, TOP, LOW, DARK, SUN, RED = (.80, .62, .30), (.56, .42, .20), (.99, .92, .74), (.38, .22, .16), (1., .78, .26), (.94, .36, .22)

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(3.0) + 7, 3)
        leg = B.legs(P)
        o["rgb"][:] = lin(BODY)
        mixc(o, TOP, .85 * ramp(h + .20 * w, .10, .85) * (1 - leg))
        mixc(o, LOW, np.maximum(ramp(-h + .12 * w, .40, .78) * (1 - leg), leg * ramp(-N[:, 0] * np.sign(P[:, 0]), .2, .8) * .5))
        s, z = H.local(P)
        body = 1 - ramp(s, -.08, .02)
        # slanting stripes that split
        g = np.sin((P[:, 1] * F(1.0) + F(.30) * P[:, 2]) * F(27) + F(2.6) * NOISE(P * F(2.6) + 3))
        mixc(o, DARK, .66 * ramp(g, .30, .62) * ramp(h, -.42, .02) * body * (1 - leg))
        mixc(o, DARK, .55 * leg * ramp(np.sin(P[:, 2] * F(40) + 2.4 * w), .40, .75) * ramp(P[:, 2], .12, .2) * ramp(N[:, 0] * np.sign(P[:, 0]), -.1, .4))
        f = ramp(s, -.03, .06)
        mixc(o, LOW, f * ramp(-z + .02 * w, .012, .055))
        mixc(o, RED, .55 * f * ramp(z + .02 * w, .055, .09) * (1 - ramp(s, .18, .28)))
        eye = np.sqrt((s - .115) ** 2 + (z - .032) ** 2)
        mixc(o, LOW, .85 * f * (1 - ramp(eye, .034, .050)) * (np.abs(P[:, 0]) > .05))
    skin = mouthy(B, hide(B, colour, size=.019, fine=.0078, depth=.0016, wrinkle=.0034))
    A = asset.Asset("dino_stego", B.C, size)
    ex = (.094, .115, .034, .0265)
    B.eyes(A, *ex, look=60, up=6, iris=(.55, .34, .12), rim=(.2, .1, .03), lid=skin, pupil=.60, gap=50)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.055)
    socket(fld, B, skin, *ex, look=60, brow=(.020, .036, .012), browat=(-.014, 0, .034), ringr=.0060)
    for q in (1, -1):
        fld.ell(H.world(q * .072, .055, -.030), (.040, .058, .052), skin, k=.035)
        fld.ell(H.world(q * .050, .285, .030), (.014, .019, .012), skin, k=.015)
        fld.ell(H.world(q * .060, .292, .030), (.008, .011, .008), skin, k=.006, cut=True)
        fld.ell((q * .185, -.38, .53), (.065, .14, .165), skin, k=.06)
    pillar(A, B, fld, skin, hind, [.150, .105, .078, .082], foot=.094, bulge=((.172, .12, .72), (.095, .180, .230), -12))
    pillar(A, B, fld, skin, fore, [.108, .084, .070, .074], foot=.084, bone="hand")
    A.sculpt(fld, .0066 / fast, int(23000 * fast), weights=B.weights, keep=.05)
    # beak
    for up in (True, False):
        bk = geo.Field()

        def beak(P, up=up):
            Q = P if up else M.shut(P)
            s, _ = H.local(Q)
            return smax(smax(H(Q) - F(.005), (-1 if up else 1) * M.above(Q) + F(.001), .005), F(.268) + F(.3) * np.abs(M.above(Q)) - s, .006)
        bk.add(beak, *M.box(.02), horn((.62, .48, .34), (.36, .26, .20), H.f, H.world(0, .25, 0), .14))
        B.hard(A, bk, "head" if up else "jaw", .0036, 300)
    # the plates: two rows that take turns, each follows the piece of back it stands on
    n = 17
    for i in range(n):
        q = 1 if i % 2 else -1
        u = i / (n - 1)
        t = np.interp(u, [0, 1], [T.place(-.80, .47), T.place(1.02, .67)])
        big = np.interp(u, [0, .12, .30, .52, .72, .9, 1.], [.060, .100, .200, .300, .230, .120, .075])
        p, nrm = T.rim(t, q * 13)
        ix = np.arange(T.n)
        along = -v(0, np.interp(t, ix, T.ty), np.interp(t, ix, T.tz))
        along = along if along[1] < 0 else -along
        upw = nrm - along * (nrm @ along)
        upw = upw / np.linalg.norm(upw)
        upw = upw * .92 + v(q * .10, .22, 0)              # leaning back a little and to its side
        upw /= np.linalg.norm(upw)
        al = along - upw * (along @ upw)
        al /= np.linalg.norm(al)
        nn = np.cross(al, upw)
        p = p - upw * big * .10
        wide = big * .56

        def local(P, p=p, al=al, upw=upw, nn=nn):
            z = P - p.astype(F)
            return z @ al.astype(F), z @ upw.astype(F), z @ nn.astype(F)

        def plate(P, local=local, big=big, wide=wide):
            a, b, c = local(P)
            vv = b / F(big)
            wd = np.interp(vv, [-.05, .0, .22, .45, .70, .88, 1.0, 1.06], [.40, .55, .88, 1., .74, .42, .13, .0]).astype(F) * F(wide)
            lean = a + F(.10 * wide) * vv
            edge = np.maximum((np.abs(lean) - wd) * F(.75), np.maximum(-b, (vv - F(1.05)) * F(big)))
            th = F(.026 * (big / .3) ** .5) * (1 - F(.62) * np.clip(vv, 0, 1)) * np.sqrt(np.clip(1 - .8 * (lean / np.maximum(wd, 1e-3)) ** 2, .10, 1)).astype(F)
            return smax(edge, np.abs(c) - th, .012) * F(.85)

        def dress(P, N, o, local=local, big=big, wide=wide):
            a, b, c = local(P)
            vv = b / F(big)
            w = NOISE.fbm(P * F(9) + 3, 3)
            o["rgb"][:] = lin((.62, .34, .18))
            mixc(o, RED, ramp(vv + .10 * w, .06, .40))
            mixc(o, (1., .60, .18), ramp(vv + .12 * w, .38, .80))
            mixc(o, SUN, ramp(vv + .10 * w, .74, 1.0))
            fan = np.sin(np.arctan2(a, b + F(big * .45)) * F(34) + 1.2 * w)
            o["rgb"] *= (1 - .17 * ramp(fan, .2, .9) * ramp(vv, .0, .25))[:, None] * (1 + .10 * NOISE.fbm(P * F(40), 2))[:, None]
            o["rough"][:] = .52
        m = Mat((1, 1, 1), .52, detail=dress, bump=lambda P, local=local, big=big: F(.0022) * np.sin(np.arctan2(local(P)[0], local(P)[1] + F(big * .45)) * F(34) + 1.2 * NOISE(P * F(9))) + F(.0010) * NOISE.fbm(P * F(60), 2), wash=.8)
        pf = geo.Field()
        cc = p + upw * big * .5
        r = big * .72 + .02
        pf.add(plate, cc - r, cc + r, m)
        W0 = B.weights(T.point(t)[None] + v(0, 0, .02))
        A.sculpt(pf, max(.0030, big * .024), int(260 + 1500 * big), weights=lambda P, W0=W0: np.repeat(W0, len(P), 0), keep=.05)
    sp = geo.Field()
    W0 = B.weights(np.array([[0, 1.18, .67]]))
    for y, a in ((1.10, .0), (1.22, .25)):
        for q in (1, -1):
            p0 = np.array([q * .020, y, .685])
            d = np.array([q * .74, .42 + a * .4, .46])
            d /= np.linalg.norm(d)
            sp.tube([p0, p0 + d * .11, p0 + d * .205 + (0, 0, .012), p0 + d * .27 + (0, 0, .030)], [.032, .027, .018, .010], horn((.97, .92, .78), (.68, .52, .38), d, p0, .28))
    A.sculpt(sp, .0042, 900, weights=lambda P: np.repeat(W0, len(P), 0), keep=0.)
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .27, -.05)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, .4, 1.5), 15, 62, 8), ((0, -2.4, 1.4), 6.0, 28, 6), ((0, .4, 1.6), 15, 150, 18), ((0, -2.6, 1.3), 4.0, 78, 2)]
BOY = (1.6, -2.6, 0)
