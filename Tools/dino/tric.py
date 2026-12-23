"""The triceratops he rides: 2.6 m to the unit, 6.6 m long, back at 2.6 m. The variant `baby` hatches from an egg: 0.95 m long, all head and eyes."""
from kit import *  # noqa: F401,F403


def make(size=2048, fast=1.0, variant=None):
    baby = variant == "baby"
    S = .62 if baby else 2.6
    if baby:      # rounder, shorter, a head too big for it
        T = Trunk([(.92, .42, .016, .016, .018), (.80, .45, .040, .045, .050), (.66, .52, .078, .088, .095), (.52, .60, .125, .135, .150), (.36, .67, .185, .185, .225), (.16, .705, .228, .210, .285),
                   (-.06, .70, .240, .205, .300), (-.26, .685, .220, .190, .275), (-.42, .69, .185, .170, .225), (-.54, .72, .155, .155, .180), (-.66, .745, .140, .140, .155)])
        at, rows, pitch = (0, -.56, .775), [(-.10, .11, .10, -.11), (.00, .175, .170, -.165), (.09, .200, .200, -.185), (.19, .185, .185, -.180), (.28, .140, .130, -.160), (.36, .095, .070, -.135), (.42, .055, .025, -.115), (.445, .022, -.02, -.10)], -6
    else:
        T = Trunk([(1.26, .33, .014, .014, .016), (1.08, .41, .048, .052, .058), (.88, .53, .090, .100, .110), (.68, .645, .142, .158, .172), (.46, .745, .212, .205, .240), (.20, .795, .268, .238, .305), (-.08, .795, .290, .238, .330),
                   (-.32, .770, .266, .220, .305), (-.50, .745, .222, .195, .255), (-.64, .735, .178, .172, .200), (-.78, .735, .150, .150, .165)])
        at, rows, pitch = (0, -.70, .745), [(-.10, .11, .10, -.11), (.00, .150, .140, -.145), (.09, .165, .165, -.160), (.19, .150, .155, -.155), (.29, .115, .115, -.140), (.38, .080, .072, -.122), (.45, .048, .028, -.105), (.485, .020, -.015, -.092)], -13
    B = Beast("baby" if baby else "tric", S, T, size)
    H = B.head = Head(at, rows, pitch=pitch, sq=2.25)
    B.headin = (-.06, .06)
    e_ = H.s[-1]
    M = B.mouth = Mouth(H, (.13, -.075), [(-.1, -.030), (.08, -.040), (.16, -.072), (.26, -.086), (.36, -.078), (e_ + .02, -.082)], gape=15, lip=.010)
    if baby:
        B.spine([("hips", (.16, .705)), ("tail1", (.44, .64)), ("tail2", (.62, .54)), ("tail3", (.78, .46))], [("back", (-.02, .70)), ("chest", (-.24, .685)), ("neck1", (-.43, .69))], H.at)
        hind, fore = [(.150, .22, .62), (.180, .13, .38), (.170, .23, .15), (.170, .19, .055)], [(.160, -.30, .58), (.185, -.23, .36), (.172, -.29, .13), (.172, -.31, .055)]
        hr, fr, foot = [.135, .100, .082, .085], [.110, .088, .078, .080], .092
    else:
        B.spine([("hips", (.20, .795)), ("tail1", (.52, .72)), ("tail2", (.74, .61)), ("tail3", (.94, .49)), ("tail4", (1.10, .40))], [("back", (-.05, .795)), ("chest", (-.32, .77)), ("neck1", (-.54, .74))], H.at)
        hind, fore = [(.175, .24, .74), (.218, .12, .45), (.205, .26, .18), (.205, .21, .055)], [(.190, -.40, .64), (.232, -.31, .42), (.212, -.40, .15), (.212, -.43, .055)]
        hr, fr, foot = [.165, .118, .086, .090], [.125, .096, .080, .084], .100
    B.bone("jaw", "head", M.joint)
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.07, tau=.022)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.06, tau=.020)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    BODY, TOP, LOW, DARK = ((.45, .66, .85), (.30, .52, .78), (.98, .93, .80), (.18, .34, .58)) if baby else ((.36, .57, .78), (.20, .40, .64), (.95, .90, .76), (.12, .25, .46))
    SUN, RED, CREAM = (1., .74, .20), (.93, .33, .16), (.99, .92, .72)

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(3.1) + 5, 3)
        leg = B.legs(P)
        o["rgb"][:] = lin(BODY)
        mixc(o, TOP, ramp(h + .20 * w, .0, .75) * (1 - leg * .8))
        inner = leg * ramp(-N[:, 0] * np.sign(P[:, 0]), .2, .8) * .6
        mixc(o, LOW, np.maximum(ramp(-h + .12 * w, .42, .80) * (1 - leg), inner))
        s, z = H.local(P)
        body = 1 - ramp(s, -.10, .02)
        # round spots along his flanks, larger to the top
        c, n = CELLS(P * F(1 / .105) + F(.25) * w[:, None])
        spot = ramp(c, .34, .50) * ramp(n, .42, .50) * ramp(h, -.30, .10) * body * (1 - leg)
        mixc(o, DARK, .72 * spot)
        mixc(o, SUN, .55 * ramp(c, .62, .74) * ramp(n, .42, .50) * ramp(h, -.30, .10) * body * (1 - leg))
        mixc(o, DARK, .40 * leg * ramp(.30 - P[:, 2] + .03 * w, .0, .16))
        # the face: cream cheeks and lips, a yellow brow
        f = ramp(s, -.03, .06)
        mixc(o, LOW, f * ramp(-z + .03 * w, .020, .080))
        mixc(o, SUN, .70 * f * ramp(z + .02 * w, .085, .13) * (1 - ramp(s, .26, .36)))
        eye = np.sqrt((s - ex[1]) ** 2 + (z - ex[2]) ** 2)
        mixc(o, CREAM, .85 * f * (1 - ramp(eye, ex[3] * 1.25, ex[3] * 1.8)) * (np.abs(P[:, 0]) > .06))
    ex = (.170, .175, .035, .062) if baby else (.143, .170, .050, .034)
    skin = mouthy(B, hide(B, colour, size=.026 if baby else .021, fine=.0085, depth=.0017 if not baby else .0012, wrinkle=.0034 if not baby else .0016, groove=.36 if baby else .42))

    A = asset.Asset("dino_baby" if baby else "dino_tric", B.C, size)
    B.eyes(A, ex[0], ex[1], ex[2], ex[3], look=58 if not baby else 50, up=6, iris=(.45, .27, .12), rim=(.16, .08, .03), lid=skin, pupil=.60, gap=50)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.07)
    socket(fld, B, skin, *ex, look=58 if not baby else 50, brow=(.030, .052, .018) if not baby else (.05, .07, .02), browat=(-.022, .0, .046) if not baby else (-.04, -.01, .072), ringr=.008 if not baby else .010)
    for q in (1, -1):
        fld.ell(H.world(q * (rows[2][1] * .72), .09, -.055), (.060, .085, .080), skin, k=.05)
        fld.ell(H.world(q * rows[5][1] * .70, rows[5][0] + .02, .010), (.020, .026, .018), skin, k=.02)
        fld.ell(H.world(q * rows[5][1] * .92, rows[5][0] + .028, .012), (.010, .014, .010), skin, k=.008, cut=True)
    if not baby:
        for q in (1, -1):
            fld.ell((q * .225, -.36, .64), (.075, .16, .19), skin, k=.07)
        pillar(A, B, fld, skin, hind, hr, foot=foot, bulge=((.190, .20, .66), (.105, .185, .215), -12))
        pillar(A, B, fld, skin, fore, fr, foot=foot * .95, bone="hand")
    else:
        pillar(A, B, fld, skin, hind, hr, foot=foot, bulge=((.150, .19, .56), (.085, .14, .16), -12))
        pillar(A, B, fld, skin, fore, fr, foot=foot * .95, bone="hand")
    for i in range(16):
        t = np.interp(i, [0, 15], [T.place(1.10 if not baby else .84, .40), T.place(-.36, .77)])
        p, n = T.rim(t, 0)
        r = (.012 + .014 * math.sin(math.pi * min(1., i / 13))) * (.8 if baby else 1)
        fld.ell(p, (r * .8, r * 1.4, r * .9), skin, k=.02)
    A.sculpt(fld, .0066 / fast, int((20000 if baby else 25000) * fast), weights=B.weights, keep=.05)

    # the shield: a dish that stands up behind his head, with knobs along its edge
    fw, fh, tilt, up0 = (.27, .20, 40, .10) if baby else (.355, .325, 38, .13)
    c = H.world(0, -.015, up0)
    a = math.radians(tilt)
    fu, fn = v(0, math.sin(a), math.cos(a)), v(0, -math.cos(a), math.sin(a))       # up along the shield, and out of its front
    shut = geo.Field()

    def local(P):
        q = P - c.astype(F)
        return q[:, 0], q @ fu.astype(F), q @ fn.astype(F)

    def shield(P):
        x, y, n = local(P)
        y0 = y - F(fh * .52)
        r = np.sqrt((x / F(fw)) ** 2 + (y0 / F(fh)) ** 2) + 1e-6
        ang = np.arctan2(x / F(fw), y0 / F(fh))
        edge = (r - 1 - F(.018) * np.cos(ang * F(17))) * F(min(fw, fh)) * F(.92)
        bend = n - F(.55) * x * x / F(fw) - F(.10) * y0 * y0 / F(fh)
        th = F(.024 if not baby else .030) * (1 - F(.45) * np.minimum(r, 1.2) ** 2) + F(.010) * np.exp(-((r - F(.95)) / F(.06)) ** 2)
        return smax(edge, np.abs(bend) - th, .018) * F(.85)

    def dress(P, N, o):
        x, y, n = local(P)
        y0 = y - F(fh * .52)
        r = np.sqrt((x / F(fw)) ** 2 + (y0 / F(fh)) ** 2) + 1e-6
        ang = np.abs(np.arctan2(x / F(fw), y0 / F(fh)))
        w = NOISE.fbm(P * F(6) + 5, 3)
        front = ramp(N @ fn.astype(F), -.25, .2)
        o["rgb"][:] = lin(BODY)
        k = front
        mixc(o, SUN, k)
        mixc(o, RED, k * ramp(r + .05 * w, .60, .92) * .92)
        # two big round marks and rays between them
        e2 = np.sqrt(((ang - .72) * r / .30) ** 2 + ((r - .62) / .24) ** 2)
        mixc(o, DARK, k * (1 - ramp(e2 + .06 * w, .78, .88)))
        mixc(o, CREAM, k * (1 - ramp(e2 + .05 * w, .52, .60)))
        mixc(o, RED, k * (1 - ramp(e2 + .05 * w, .24, .32)))
        mixc(o, CREAM, k * ramp(np.cos(ang * F(17)), .55, .85) * ramp(r, .88, .95) * .8)
        d, num = CELLS(P * F(1 / .017))
        o["rgb"] *= (1 - .24 * (1 - ramp(d, 0, .3)))[:, None] * (1 + (num - .5) * .16)[:, None]
        o["rough"][:] = .58
    mm = Mat((1, 1, 1), .58, detail=dress, bump=lambda P: F(.0014) * np.minimum(CELLS(P * F(1 / .017))[0] * 2.2, 1) ** F(.6) + F(.004) * NOISE.fbm(P * F(9), 2), wash=.9)
    e0 = c + fu * fh * .52
    box = v(fw * 1.1, max(abs(fu[1]) * fh * 1.15 + abs(fn[1]) * fw * .7, .1), max(abs(fu[2]) * fh * 1.15 + abs(fn[2]) * fw * .7, .1))
    shut.add(shield, e0 - box, e0 + box, mm)
    for i in range(13):
        g = math.radians(-118 + 236 * i / 12)
        x, y = math.sin(g) * fw * 1.0, math.cos(g) * fh * 1.0
        p = c + fu * (y + fh * .52) + v(x, 0, 0) + fn * (.55 * x * x / fw + .10 * y * y / fh)
        kn = horn(CREAM, (.93, .70, .42), fu * math.cos(g) + v(math.sin(g), 0, 0), p, .05)
        r = .030 if not baby else .020
        shut.ell(p, (r, r * .8, r), kn, k=.010)
    B.hard(A, shut, "head", .0055 / fast, int(5200 * fast), keep=.02)
    # horns with round tips, and the beak
    hs = geo.Field()
    if not baby:
        for q in (1, -1):
            p0, d = H.world(q * .095, .135, .125), np.array([q * .16, -.62, .77])
            m = horn((.97, .92, .78), (.66, .50, .36), d, p0, .40)
            pts = [p0 - d * .03, p0 + d * .11, p0 + d * .22 + (0, -.020, -.006), p0 + d * .32 + (0, -.058, -.012), p0 + d * .385 + (0, -.095, -.010)]
            hs.tube(pts, [.050, .044, .034, .023, .013], m)
        p0, d = H.world(0, .355, .060), np.array([0, -.35, .94])
        hs.tube([p0 - d * .02, p0 + d * .07, p0 + d * .135 + (0, -.012, 0)], [.040, .030, .013], horn((.97, .92, .78), (.66, .50, .36), d, p0, .15))
    else:
        for q in (1, -1):
            p0, d = H.world(q * .110, .120, .165), np.array([q * .16, -.55, .80])
            hs.tube([p0 - d * .02, p0 + d * .04, p0 + d * .075], [.036, .032, .022], horn((.99, .95, .84), (.90, .76, .58), d, p0, .10))
        p0, d = H.world(0, .335, .085), np.array([0, -.35, .94])
        hs.tube([p0 - d * .02, p0 + d * .03, p0 + d * .05], [.032, .028, .020], horn((.99, .95, .84), (.90, .76, .58), d, p0, .07))
    B.hard(A, hs, "head", .0040, 1500 if not baby else 700)
    for up in (True, False):
        bk = geo.Field()
        zz = H.world(0, e_, 0)
        def beak(P, up=up):
            Q = P if up else M.shut(P)
            s, z = H.local(Q)
            d = H(Q) - F(.007)
            cut = -M.above(Q) + F(.001) if up else M.above(Q) + F(.001)
            back = F(e_ - .105) + F(.30) * np.abs(M.above(Q)) - s
            hook = d
            return smax(smax(hook, cut, .006), back, .008)
        m = horn((.95, .86, .62), (.72, .52, .32), H.f, H.world(0, e_ - .11, 0), .16)
        lo, hi = M.box(.02)
        bk.add(beak, lo, hi, m)
        B.hard(A, bk, "head" if up else "jaw", .0045, 420)
    tong = geo.Field()
    c1, c2 = H.world(0, .16, -.120), H.world(0, e_ - .10, -.112)
    p, q = M.open(c1), M.open(c2)
    tong.add(lambda P: np.maximum(geo.capsule(M.shut(P), c1, c2, .050, .032), np.abs(H.local(M.shut(P))[1] + F(.105)) - F(.012)), np.minimum(p, q) - .06, np.maximum(p, q) + .06, Mat((.92, .46, .46), .35, grain=.05))
    B.hard(A, tong, "jaw", .0050, 200)
    p, _ = T.rim(T.place(-.18, .78), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in p]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .40, -.08)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, -.1, 1.4), 13.5, 62, 8), ((0, -2.2, 2.1), 6.2, 26, 5), ((0, 0, 1.4), 13.5, 150, 18), ((0, -2.3, 2.1), 6.0, 80, 2)]
LOOKS_BABY = [((0, -.1, .42), 3.4, 50, 10), ((0, -.40, .52), 2.0, 18, 4), ((0, 0, .40), 3.4, 150, 18), ((0, 0, .42), 3.2, 85, 2)]
BOY = (1.9, -2.2, 0)
