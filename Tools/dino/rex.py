"""The T-rex: big and loud, and a softy. 4 m to the unit: 10 m long, his eyes at 4.9 m."""
from kit import *  # noqa: F401,F403

S = 4.0


def make(size=2048, fast=1.0):
    T = Trunk([(1.44, .72, .012, .014, .014), (1.20, .755, .036, .040, .045), (.92, .80, .066, .078, .090), (.62, .855, .110, .126, .150), (.34, .905, .165, .180, .205), (.10, .935, .208, .212, .245), (-.12, .950, .226, .218, .275),
               (-.32, .985, .222, .205, .285), (-.47, 1.055, .195, .185, .250), (-.575, 1.150, .165, .170, .190), (-.645, 1.245, .145, .150, .155), (-.715, 1.320, .135, .135, .140), (-.80, 1.350, .120, .118, .125)])
    B = Beast("rex", S, T, size)
    H = B.head = Head((0, -.715, 1.325), [(-.08, .085, .075, -.080), (.00, .138, .130, -.140), (.08, .158, .158, -.172), (.17, .150, .160, -.178), (.25, .126, .140, -.168), (.34, .112, .124, -.158), (.42, .100, .112, -.146), (.475, .072, .082, -.116), (.50, .030, .030, -.060)], pitch=-4, sq=2.7)
    B.headin = (-.04, .07)
    M = B.mouth = Mouth(H, (.075, -.060), [(-.1, -.018), (.05, -.022), (.115, -.044), (.19, -.064), (.30, -.058), (.42, -.050), (.55, -.052)], gape=20, lip=.012)
    B.spine([("hips", (.10, .935)), ("tail1", (.36, .90)), ("tail2", (.60, .86)), ("tail3", (.82, .82)), ("tail4", (1.03, .78)), ("tail5", (1.24, .75))],
            [("back", (-.12, .95)), ("chest", (-.34, .99)), ("neck1", (-.52, 1.10)), ("neck2", (-.625, 1.215))], H.at)
    B.bone("jaw", "head", M.joint)
    leg = [(.155, .02, .85), (.186, -.150, .520), (.176, .110, .240), (.176, .030, .064), (.176, -.110, .045)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", leg, [.165, .105, .064, .058, .040], reach=.07, tau=.022)
    arm = [(.165, -.500, .925), (.200, -.480, .815), (.186, -.600, .775), (.180, -.655, .755)]
    B.limb(["arm", "fore", "hand"], "chest", arm, [.055, .040, .030, .024], reach=.03, tau=.012)
    B.info["soles"] = {"hind": (.176, -.040, 0.)}

    TOP, SIDE, LOW, STRIPE, SPOT = (.13, .45, .38), (.33, .64, .42), (.97, .90, .66), (.06, .27, .30), (1., .62, .15)

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(3.3) + 2, 3)
        leg_ = B.legs(P)
        o["rgb"][:] = lin(SIDE)
        mixc(o, TOP, ramp(h + .16 * w, .05, .70) * (1 - leg_))
        under = ramp(-h + .12 * w + .35 * ramp(-P[:, 1], .30, .62), .50, .82) * (1 - leg_)
        inner = leg_ * ramp(-N[:, 0] * np.sign(P[:, 0]), .15, .75) * .8
        mixc(o, LOW, np.maximum(under, inner))
        s, z = H.local(P)
        body = 1 - ramp(s, -.06, .05)
        y = P[:, 1] + .05 * w + .10 * np.abs(P[:, 0])
        warp = 1.5 * NOISE(P * F(2.2))
        width = F(.72) - F(1.05) * ramp(-h, -1.0, .45)
        k = ramp(np.sin(y * F(30.) + warp), .62 - width, .82 - width) * ramp(h, -.40, .0) * body * (1 - leg_)
        k2 = ramp(np.sin((y - .040) * F(30.) + warp), .62 - width, .82 - width) * ramp(h, -.30, .06) * body * (1 - leg_)
        mixc(o, SPOT, .70 * k2 * (1 - k) * ramp(1.2 - P[:, 1], .0, .3))
        mixc(o, STRIPE, .88 * k)
        # the thighs carry two broad stripes, the shins bands
        band = np.sin(P[:, 2] * F(17) + 6 * P[:, 1] + 2.2 * w)
        mixc(o, TOP, .85 * leg_ * ramp(P[:, 2] + .06 * w, .56, .74))
        mixc(o, STRIPE, .75 * leg_ * ramp(band, .42, .72) * ramp(N[:, 0] * np.sign(P[:, 0]), -.1, .35) * ramp(P[:, 2], .15, .25))
        mixc(o, LOW, .55 * ramp(.11 - P[:, 2], .0, .06))
        # the face: cream jaw and lips, a warm snout, a light ring round the eyes
        f = ramp(s, -.02, .10)
        mixc(o, TOP, f * ramp(z + .02 * w, .00, .09))
        mixc(o, SPOT, .85 * f * np.exp(-(((s - .33) / .15) ** 2 + ((z - .135) / .040) ** 2)))
        mixc(o, LOW, f * ramp(-z + .02 * w, .030, .085))
        eye = np.sqrt((s - .172) ** 2 + (z - .070) ** 2)
        mixc(o, (.99, .86, .45), .85 * f * (1 - ramp(eye, .054, .078)) * (np.abs(P[:, 0]) > .06))
        mixc(o, STRIPE, .55 * f * np.exp(-((eye - .084) / .010) ** 2) * (np.abs(P[:, 0]) > .06) * ramp(s, .10, .2))
        mixc(o, SPOT, .85 * ramp(P[:, 1] + .03 * w, 1.22, 1.28))
    skin = mouthy(B, hide(B, colour, size=.0175, fine=.0072, depth=.0017, wrinkle=.0034))

    A = asset.Asset("dino_rex", B.C, size)
    B.eyes(A, .1300, .172, .070, .0430, look=48, up=6, iris=(.98, .66, .08), lid=skin, pupil=.56, gap=50)
    fld = geo.Field()
    fld.mat = skin
    lo, hi = T.box
    fld.add(T, lo, hi, skin)
    a, b = M.box()
    fld.add(M, a, b, skin, k=.080)
    # a row of round knobs along his back
    for i in range(34):
        t = np.interp(i, [0, 33], [T.place(1.18, .76), T.place(-.60, 1.32)])
        p, n = T.rim(t, 0)
        r = .013 + .013 * math.sin(math.pi * min(1., i / 30)) 
        fld.ell(p, (r * .62, r * 1.25, r * 1.15), skin, k=.016)
    for q in (1, -1):
        L = [np.array(p) * (q, 1, 1) for p in leg]
        fld.ell((q * .160, -.045, .745), (.108, .185, .245), skin, R=geo.rx(-20), k=.06)
        fld.cap(L[0] + (0, -.03, -.06), L[1] + (0, .015, .0), .130, .088, skin, k=.05)
        fld.ell((q * .186, -.022, .430), (.068, .094, .150), skin, R=geo.rx(48), k=.040)
        fld.cap(L[1], L[2], .078, .050, skin, k=.04)
        fld.cap(L[2], L[3], .053, .052, skin, k=.03)
        for ang, ln in ((-.50, .160), (0., .185), (.46, .160)):
            d = np.array([math.sin(ang), -math.cos(ang), 0])
            p0 = L[3] + d * .010
            p1, p2 = p0 + d * ln * .55 + (0, 0, -.018), p0 + d * ln + (0, 0, -.026)
            fld.cap(p0, p1, .046, .041, skin, k=.020)
            fld.cap(p1, p2, .043, .035, skin, k=.014)
        fld.cap(L[3] + (0, .02, -.005), L[3] + (0, .078, -.026), .042, .034, skin, k=.03)
        fld.cap(L[2] + (-q * .036, -.030, -.10), L[2] + (-q * .054, -.055, -.128), .020, .016, skin, k=.015)
        R = [np.array(p) * (q, 1, 1) for p in arm]
        fld.ell((q * .150, -.480, .950), (.068, .088, .095), skin, k=.05)
        fld.cap(R[0], R[1], .056, .042, skin, k=.04)
        fld.cap(R[1], R[2], .041, .031, skin, k=.02)
        for g in (-.025, .023):
            fld.cap(R[2], R[3] + (g, 0, 0), .027, .018, skin, k=.014)
        # brows that go up in the middle, round cheeks, the rim of the eye
        e = H.world(q * .130, .172, .070)
        fld.ell(H.world(q * .104, .172, .135), (.038, .064, .017), skin, R=geo.rx(-10) @ geo.rz(q * 14), k=.045)
        fld.ell(H.world(q * .118, .060, -.030), (.054, .072, .080), skin, k=.05)
        fld.add(lambda P, e=e: geo.sphere(P, e, .0415), e - .05, e + .05, skin, k=.010, cut=True)
        d = H.way(q * math.sin(math.radians(48)), math.cos(math.radians(48)), .08)
        x_ = np.cross((0, 0, 1), d)
        x_ /= np.linalg.norm(x_)
        fld.ring(e + d * .010, .0465, .0085, skin, R=np.stack([x_, np.cross(d, x_), d], 1), k=.012)
        fld.ell(H.world(q * .052, .466, .064), (.024, .034, .016), skin, k=.026)
        fld.ell(H.world(q * .060, .490, .062), (.014, .017, .012), skin, k=.010, cut=True)
        for i in range(5):
            fld.ell(H.world(q * (.062 - .003 * i), .225 + .046 * i, .134 - .010 * i), (.017, .022, .013), skin, k=.018)
    A.sculpt(fld, .0062 / fast, int(26000 * fast), weights=B.weights, keep=.05)

    tong = geo.Field()
    c1, c2, c3 = H.world(0, .10, -.090), H.world(0, .28, -.092), H.world(0, .43, -.086)

    def tongue(P):
        Q = M.shut(P)
        s, z = H.local(Q)
        d = geo.smin(geo.capsule(Q, c1, c2, .060, .056), geo.capsule(Q, c2, c3, .056, .040), .02)
        return np.maximum(d, np.abs(z - np.interp(s, [.10, .28, .43, .47], [-.078, -.082, -.070, -.062]).astype(F)) - F(.016))
    lo = np.minimum(M.open(H.world(-.08, .02, -.17)), M.open(H.world(.08, .50, .02))) - .03
    hi = np.maximum(M.open(H.world(-.08, .02, -.17)), M.open(H.world(.08, .50, .02))) + .03
    tong.add(tongue, lo, hi, Mat((.92, .42, .44), .35, grain=.05, bump=lambda P: F(.0006) * NOISE(P * F(260))))
    B.hard(A, tong, "jaw", .0045, 420)
    for up in (True, False):
        teeth = geo.Field()
        ivory = Mat((.98, .95, .86), .30, grain=.03, wash=.6)
        ss = np.linspace(.180, .470, 9 if up else 8)
        for q in (1, -1):
            for i, s in enumerate(ss):
                w = float(np.interp(s, H.s, H.w))
                zl = float(np.interp(s, M.ls, M.lz))
                big = (.0150, .0185, .0160)[i % 3] * (1.0 if up else .72)
                x = q * (w * .86 - .012) if s < .46 else q * .030
                p, d = H.world(x * (1 if up else .93), s, zl + (.010 if up else -.010)), (-H.u if up else H.u)
                if not up:
                    p, d = M.open(p), M.turn(d)
                teeth.cap(p, p + d * big * 1.75, big * .74, big * .46, ivory, k=.0)
        B.hard(A, teeth, "head" if up else "jaw", .0036, 1500)
    for e, q in SIDES:
        claws, fingers = geo.Field(), geo.Field()
        L3 = np.array(leg[3]) * (q, 1, 1)
        for ang, ln in ((-.50, .160), (0., .185), (.46, .160)):
            d = np.array([math.sin(ang), -math.cos(ang), 0])
            p = L3 + d * (.010 + ln) + (0, 0, -.022)
            m = horn((.44, .36, .29), (.22, .16, .12), d, p, .06)
            claws.cap(p + d * .012, p + d * .046 + (0, 0, -.007), .024, .016, m)
            claws.cap(p + d * .046 + (0, 0, -.007), p + d * .066 + (0, 0, -.020), .016, .008, m, k=.006)
        B.hard(A, claws, f"toes_{e}", .0040, 520)
        for g in (-.025, .023):
            p = np.array(arm[3]) * (q, 1, 1) + (g, 0, 0)
            m = horn((.44, .36, .29), (.22, .16, .12), (0, -.6, -.6), p, .03)
            fingers.cap(p + (0, -.010, -.004), p + (0, -.032, -.022), .013, .006, m)
        B.hard(A, fingers, f"hand_{e}", .0033, 200)
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .36, -.06)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, -.4, 2.7), 21, 62, 8, ), ((0, -3.6, 4.9), 8.5, 28, 2)]
POSES = [({"jaw": (-20, 0, 0)}, [((0, -3.9, 5.1), 7, 62, 2), ((0, -3.4, 4.2), 10, 8, -4)])]
