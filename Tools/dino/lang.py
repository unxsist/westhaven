"""The long-neck: 5 m to the unit. His head is thirteen metres up; the back of his neck, his back and his tail are one long slide down to the grass."""
from kit import *  # noqa: F401,F403

S = 5.0


def make(size=2048, fast=1.0):
    T = Trunk([(2.02, .050, .014, .014, .014), (1.74, .125, .034, .038, .040), (1.44, .275, .060, .066, .072), (1.13, .475, .098, .106, .118), (.82, .680, .152, .162, .185), (.50, .860, .222, .220, .280), (.15, .975, .278, .248, .350),
               (-.20, 1.055, .292, .250, .365), (-.50, 1.165, .252, .230, .315), (-.72, 1.320, .195, .192, .236), (-.88, 1.520, .152, .156, .176), (-1.00, 1.750, .125, .130, .140), (-1.09, 2.000, .108, .112, .119), (-1.17, 2.240, .097, .100, .106),
               (-1.27, 2.425, .090, .090, .098), (-1.39, 2.505, .086, .084, .092)])
    B = Beast("lang", S, T, size)
    H = B.head = Head((0, -1.335, 2.490), [(-.07, .072, .066, -.072), (.00, .100, .094, -.096), (.07, .112, .114, -.110), (.15, .102, .100, -.106), (.23, .090, .070, -.098), (.31, .082, .056, -.092), (.355, .062, .040, -.078), (.375, .026, .010, -.050)], pitch=-10, sq=2.35)
    B.headin = (-.05, .05)
    M = B.mouth = Mouth(H, (.080, -.046), [(-.1, -.014), (.04, -.016), (.10, -.040), (.18, -.054), (.27, -.050), (.36, -.046), (.40, -.046)], gape=15, lip=.008)
    B.spine([("hips", (.30, .93)), ("tail1", (.62, .80)), ("tail2", (.92, .615)), ("tail3", (1.18, .44)), ("tail4", (1.42, .285)), ("tail5", (1.62, .18)), ("tail6", (1.82, .10))],
            [("back", (.0, 1.01)), ("chest", (-.34, 1.10)), ("neck1", (-.64, 1.25)), ("neck2", (-.84, 1.46)), ("neck3", (-.96, 1.66)), ("neck4", (-1.05, 1.88)), ("neck5", (-1.13, 2.11)), ("neck6", (-1.215, 2.34))], H.at)
    B.bone("jaw", "head", M.joint)
    hind, fore = [(.180, .34, .86), (.222, .23, .50), (.208, .36, .18), (.208, .32, .056)], [(.205, -.40, 1.00), (.242, -.33, .60), (.226, -.41, .18), (.226, -.435, .056)]
    hr, fr = [.180, .122, .092, .098], [.150, .108, .088, .094]
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.08, tau=.024)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.07, tau=.022)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    BODY, TOP, LOW, DARK, SUN = (.50, .70, .72), (.30, .50, .60), (.99, .94, .80), (.20, .37, .50), (1., .72, .42)

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(2.8) + 9, 3)
        leg = B.legs(P)
        o["rgb"][:] = lin(BODY)
        mixc(o, TOP, .85 * ramp(h + .20 * w, .05, .85) * (1 - leg))
        mixc(o, LOW, np.maximum(ramp(-h + .12 * w, .35, .78) * (1 - leg), leg * ramp(-N[:, 0] * np.sign(P[:, 0]), .2, .8) * .5))
        s, z = H.local(P)
        body = 1 - ramp(s, -.08, .02)
        # patches like a giraffe's, smaller up the neck, with a light seam between them
        g = 1 / np.interp(t, [0, .25, .55, .8, 1.], [.075, .12, .155, .095, .07]).astype(F)
        c, n = CELLS((P + F(.030) * np.stack([NOISE(P * F(9)), NOISE(P * F(9) + 7), NOISE(P * F(9) + 15)], 1)) * F(1 / .125) if True else P * g[:, None])
        patch = ramp(c, .10, .22) * ramp(h, -.30, .12) * body * (1 - leg)
        mixc(o, DARK, .70 * patch * (.65 + .7 * n))
        mixc(o, SUN, .38 * (1 - ramp(c, .0, .10)) * ramp(h, -.05, .30) * body * (1 - leg))
        mixc(o, DARK, .35 * leg * ramp(.34 - P[:, 2] + .03 * w, .0, .2))
        f = ramp(s, -.03, .06)
        mixc(o, LOW, f * ramp(-z + .02 * w, .010, .055))
        mixc(o, SUN, .60 * f * np.exp(-(((s - .30) / .10) ** 2 + ((z - .055) / .040) ** 2)))
        eye = np.sqrt((s - .115) ** 2 + (z - .036) ** 2)
        mixc(o, LOW, .85 * f * (1 - ramp(eye, .036, .054)) * (np.abs(P[:, 0]) > .05))
        # rosy cheeks
        mixc(o, (.98, .62, .55), .45 * f * np.exp(-(((s - .125) / .036) ** 2 + ((z + .030) / .026) ** 2)) * (np.abs(P[:, 0]) > .05))
    skin = mouthy(B, hide(B, colour, size=.0155, fine=.0070, depth=.0014, wrinkle=.0040))
    A = asset.Asset("dino_lang", B.C, size)
    ex = (.096, .115, .036, .0270)
    B.eyes(A, *ex, look=60, up=2, iris=(.40, .26, .14), rim=(.14, .08, .04), lid=skin, pupil=.62, gap=48)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.050)
    socket(fld, B, skin, *ex, look=60, brow=(.022, .038, .012), browat=(-.014, 0, .036), ringr=.0060)
    fld.ell(H.world(0, .095, .108), (.046, .072, .034), skin, k=.04)                    # the bump on his head: something to hold on to
    for q in (1, -1):
        fld.ell(H.world(q * .074, .055, -.034), (.040, .058, .052), skin, k=.035)
        fld.ell(H.world(q * .056, .335, .036), (.018, .023, .015), skin, k=.016)
        fld.ell(H.world(q * .068, .345, .038), (.009, .012, .009), skin, k=.006, cut=True)
        fld.ell((q * .245, -.40, .98), (.090, .18, .23), skin, k=.08)
    pillar(A, B, fld, skin, hind, hr, foot=.112, bulge=((.198, .30, .76), (.115, .205, .250), -10))
    pillar(A, B, fld, skin, fore, fr, foot=.108, bone="hand", toes=3)
    A.sculpt(fld, .0085 / fast, int(30000 * fast), weights=B.weights, keep=.05)
    tong = geo.Field()
    c1, c2 = H.world(0, .11, -.074), H.world(0, .325, -.066)
    p, q = M.open(c1), M.open(c2)
    tong.add(lambda P: np.maximum(geo.capsule(M.shut(P), c1, c2, .040, .036), np.abs(H.local(M.shut(P))[1] + F(.066)) - F(.010)), np.minimum(p, q) - .05, np.maximum(p, q) + .05, Mat((.90, .48, .52), .35, grain=.05))
    B.hard(A, tong, "jaw", .0050, 200)
    # where he slides: the ridge from the top of the head to the tip of the tail (place on the spine and height come from the bones in the game)
    line = []
    for t in np.linspace(T.place(-1.30, 2.46), T.place(1.90, .07), 26):
        p, _ = T.rim(t, 0)
        j = np.argsort(-B.weights((T.point(t)[None]).astype(float))[0])[:2]
        w = B.weights(T.point(t)[None].astype(float))[0]
        line.append([*[round(float(q) * S, 4) for q in p[1:]], int(j[0]), int(j[1]), round(float(w[j[0]] / (w[j[0]] + w[j[1]])), 4)])
    B.info["slide"] = line
    B.info["seat"] = [round(float(q) * S, 4) for q in H.world(0, .01, .092)]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .32, -.05)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, 1.0, 6.2), 40, 62, 6), ((0, -7.2, 12.4), 9, 28, -6), ((0, 1., 6), 40, 150, 16), ((0, 0, 3.0), 22, 40, 2)]
BOY = (2.4, -5.4, 0)
