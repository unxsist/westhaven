"""The little ones that run along in a troop: 0.72 m to the unit, 1.9 m from nose to tail, as high as his chest."""
from kit import *  # noqa: F401,F403

S = .72


def make(size=2048, fast=1.0):
    T = Trunk([(1.44, .87, .008, .008, .008), (1.18, .855, .023, .026, .028), (.90, .84, .041, .046, .050), (.62, .83, .066, .072, .080), (.36, .83, .100, .104, .118), (.12, .835, .134, .130, .152), (-.10, .85, .142, .132, .165),
               (-.27, .90, .122, .114, .145), (-.385, .985, .088, .086, .100), (-.455, 1.085, .067, .068, .072), (-.51, 1.185, .061, .061, .064), (-.58, 1.245, .062, .060, .064)])
    B = Beast("klein", S, T, size)
    H = B.head = Head((0, -.545, 1.245), [(-.06, .055, .055, -.055), (.00, .096, .096, -.088), (.07, .114, .118, -.102), (.14, .102, .104, -.096), (.21, .070, .066, -.078), (.275, .048, .038, -.062), (.305, .020, .006, -.040)], pitch=-6, sq=2.2)
    B.headin = (-.04, .04)
    M = B.mouth = Mouth(H, (.080, -.045), [(-.1, -.012), (.05, -.018), (.11, -.040), (.18, -.044), (.26, -.034), (.33, -.032)], gape=16, lip=.007)
    B.spine([("hips", (.06, .84)), ("tail1", (.34, .83)), ("tail2", (.58, .83)), ("tail3", (.82, .84)), ("tail4", (1.06, .85)), ("tail5", (1.26, .86))], [("back", (-.10, .85)), ("chest", (-.25, .89)), ("neck1", (-.385, .985)), ("neck2", (-.475, 1.12))], H.at)
    B.bone("jaw", "head", M.joint)
    leg = [(.090, .03, .78), (.108, -.110, .520), (.100, .110, .250), (.100, .020, .042), (.100, -.090, .026)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", leg, [.098, .056, .034, .030, .022], reach=.05, tau=.014)
    arm = [(.100, -.285, .830), (.125, -.255, .720), (.115, -.345, .660), (.108, -.385, .635)]
    B.limb(["arm", "fore", "hand"], "chest", arm, [.036, .026, .020, .016], reach=.025, tau=.010)
    B.info["soles"] = {"hind": (.100, -.030, 0.)}
    BODY, TOP, LOW, BLUE, RED = (.98, .80, .22), (.96, .58, .12), (1., .95, .78), (.10, .42, .62), (.92, .28, .20)

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(5) + 4, 3)
        leg_ = B.legs(P)
        o["rgb"][:] = lin(BODY)
        mixc(o, TOP, ramp(h + .16 * w, .15, .80) * (1 - leg_))
        mixc(o, LOW, np.maximum(ramp(-h + .12 * w, .38, .72) * (1 - leg_), leg_ * ramp(-N[:, 0] * np.sign(P[:, 0]), .2, .8) * .5))
        s, z = H.local(P)
        body = 1 - ramp(s, -.05, .03)
        # two blue lines along the sides, rings round the tail
        line = np.exp(-((h - .30 + .05 * w) / .17) ** 2) * ramp(.62 - P[:, 1], .0, .2)
        mixc(o, BLUE, .90 * line * body * (1 - leg_ * .9))
        ring = ramp(np.sin(P[:, 1] * F(36) + w), -.05, .25) * ramp(P[:, 1], .44, .56)
        mixc(o, BLUE, .90 * ring)
        mixc(o, BLUE, .85 * leg_ * ramp(.40 - P[:, 2] + .03 * w, .0, .12))
        f = ramp(s, -.02, .05)
        mixc(o, BLUE, .92 * f * ramp(z + .02 * w, .015, .055))
        mixc(o, LOW, f * ramp(-z + .02 * w, .000, .035))
        mixc(o, RED, .85 * f * np.exp(-(((s - .24) / .075) ** 2 + ((z - .045) / .036) ** 2)))
        eye = np.sqrt((s - .100) ** 2 + (z - .034) ** 2)
        mixc(o, (1., .93, .60), .92 * f * (1 - ramp(eye, .048, .062)) * (np.abs(P[:, 0]) > .05))
    skin = mouthy(B, hide(B, colour, size=.020, fine=.0095, depth=.0013, wrinkle=.0014, groove=.30))
    A = asset.Asset("dino_klein", B.C, size)
    ex = (.090, .100, .034, .0400)
    B.eyes(A, *ex, look=52, up=5, iris=(.98, .52, .10), lid=skin, pupil=.62, gap=50)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.045)
    socket(fld, B, skin, *ex, look=52, brow=(.030, .046, .012), browat=(-.016, 0, .046), ringr=.0062)
    for q in (1, -1):
        L = [np.array(p) * (q, 1, 1) for p in leg]
        fld.ell((q * .092, -.030, .700), (.066, .115, .160), skin, R=geo.rx(-22), k=.04)
        fld.cap(L[0] + (0, -.02, -.05), L[1], .078, .048, skin, k=.035)
        fld.ell((q * .106, -.040, .445), (.040, .054, .095), skin, R=geo.rx(46), k=.025)
        fld.cap(L[1], L[2], .043, .027, skin, k=.02)
        fld.cap(L[2], L[3], .028, .028, skin, k=.018)
        for ang, ln in ((-.42, .115), (0., .140), (.42, .115)):
            d = np.array([math.sin(ang), -math.cos(ang), 0])
            fld.cap(L[3], L[3] + d * ln * .6 + (0, 0, -.012), .026, .021, skin, k=.012)
            fld.cap(L[3] + d * ln * .6 + (0, 0, -.012), L[3] + d * ln + (0, 0, -.018), .022, .017, skin, k=.008)
        R = [np.array(p) * (q, 1, 1) for p in arm]
        fld.ell((q * .092, -.275, .845), (.040, .055, .060), skin, k=.03)
        fld.cap(R[0], R[1], .036, .026, skin, k=.025)
        fld.cap(R[1], R[2], .026, .019, skin, k=.014)
        for g in (-.018, 0, .018):
            fld.cap(R[2], R[3] + (g, 0, 0), .014, .010, skin, k=.008)
        fld.ell(H.world(q * .046, .268, .030), (.010, .013, .009), skin, k=.006, cut=True)
        fld.ell(H.world(q * .072, .055, -.034), (.040, .050, .046), skin, k=.03)
    A.sculpt(fld, .0056 / fast, int(17000 * fast), weights=B.weights, keep=.05)
    # a crest of soft quills on its head
    cr = geo.Field()
    for i in range(7):
        u = i / 6
        p0 = H.world(0, .095 - .155 * u, .112 - .030 * u - .05 * u * u)
        d = H.way(0, -.55 - .55 * u, 1.05 - .55 * u)
        ln = .11 + .055 * math.sin(math.pi * (u * .8 + .15))
        m = horn((.96, .34, .18), (1., .80, .22), d, p0, ln)
        cr.tube([p0 - d * .015, p0 + d * ln * .5, p0 + d * ln + H.f * -.02], [.013, .017, .008], m, k=.006)
    B.hard(A, cr, "head", .0040, 700)
    for e, q in SIDES:
        claws = geo.Field()
        L3 = np.array(leg[3]) * (q, 1, 1)
        for ang, ln in ((-.42, .115), (0., .140), (.42, .115)):
            d = np.array([math.sin(ang), -math.cos(ang), 0])
            p = L3 + d * ln + (0, 0, -.018)
            claws.cap(p + d * .008, p + d * .034 + (0, 0, -.006), .0125, .006, horn((.30, .26, .26), (.16, .13, .12), d, p, .04))
        B.hard(A, claws, f"toes_{e}", .0032, 240)
    tong = geo.Field()
    c1, c2 = H.world(0, .10, -.070), H.world(0, .255, -.052)
    p, q = M.open(c1), M.open(c2)
    tong.add(lambda P: np.maximum(geo.capsule(M.shut(P), c1, c2, .034, .022), np.abs(H.local(M.shut(P))[1] + F(.056)) - F(.009)), np.minimum(p, q) - .04, np.maximum(p, q) + .04, Mat((.92, .42, .44), .35, grain=.05))
    B.hard(A, tong, "jaw", .0040, 160)
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .24, -.04)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, .15, .55), 3.6, 62, 8), ((0, -.42, .86), 1.6, 24, 4), ((0, .15, .55), 3.6, 150, 18), ((0, -.46, .88), 1.4, 80, 2)]
BOY = (1.1, .3, 0)
