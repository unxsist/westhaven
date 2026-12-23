"""The otter: one long wave of wet fur, a broad whiskered face, webbed feet. 1 unit is S metres."""
from dierkit import *  # noqa: F401,F403

S = .62


def make(size=2048, fast=1.0, variant=None):
    T = Trunk([(1.66, .13, .016, .014, .014), (1.50, .165, .036, .032, .034), (1.22, .235, .066, .060, .064), (.98, .315, .100, .090, .098), (.78, .385, .146, .122, .150), (.56, .430, .186, .145, .188), (.26, .440, .186, .145, .190), (-.06, .415, .176, .138, .180), (-.32, .430, .165, .142, .172),
               (-.52, .480, .146, .138, .150), (-.67, .545, .132, .128, .130), (-.76, .585, .126, .120, .120)])
    B = Dier("otter", S, T, size)
    H = B.head = Head((0, -.78, .605), [(-.190, .030, .042, -.040), (-.165, .078, .080, -.078), (-.11, .124, .116, -.110), (-.02, .160, .134, -.122), (.06, .162, .120, -.122), (.13, .140, .090, -.112), (.18, .104, .060, -.094), (.22, .080, .040, -.080), (.250, .052, .018, -.066), (.268, .026, .000, -.050)], pitch=-4, sq=2.3)
    B.headin = (-.07, .05)
    J = (.10, -.056)
    line = [(-.1, -.034), (.08, -.042), (.13, -.060), (.18, -.066), (.23, -.054), (.30, -.050)]
    M = B.mouth = Mouth(H, J, line, gape=10, lip=.005)
    B.spine([("hips", (.56, .43)), ("tail1", (.84, .365)), ("tail2", (1.06, .290)), ("tail3", (1.28, .220)), ("tail4", (1.48, .170))], [("back", (.20, .440)), ("chest", (-.18, .42)), ("neck1", (-.46, .465)), ("neck2", (-.63, .530))], H.at)
    B.bone("jaw", "head", M.joint)
    ex = (.080, .146, .054, .0250)
    B.sight(*ex[:3])
    hind = [(.115, .56, .34), (.155, .47, .215), (.148, .60, .105), (.152, .56, .0)]
    fore = [(.108, -.28, .34), (.142, -.21, .205), (.134, -.27, .095), (.137, -.30, .0)]
    hr, fr = [.095, .066, .042, .066], [.078, .056, .040, .058]
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.05, tau=.016)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.05, tau=.016)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    BROWN, LIGHT, CREAM, DARK = (.36, .235, .150), (.56, .40, .27), (.90, .82, .70), (.055, .042, .040)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(7.) + 2, 3)
        t, h = place(B, P)
        s, z = H.local(P)
        head = ramp(s, -.05, .03) * (H(P) < .08)
        o["rgb"][:] = lin(BROWN)
        mixc(o, LIGHT, .55 * ramp(-h + .25 * w, .0, .8))
        mixc(o, CREAM, .90 * ramp(-h + .15 * w, .55, .85) * ramp(-P[:, 1], .05, .40) * (1 - head))
        mixc(o, CREAM, .92 * head * ramp(-z + .012 * w, .008, .036))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, DARK, .95 * (1 - ramp(d, ex[3] * 1.10, ex[3] * 1.45)))
            # the dots his whiskers come out of
            for i in range(9):
                c = np.float32(H.world(q * (.044 + .012 * (i % 3)), .205 - .014 * (i % 3), -.026 - .011 * (i // 3)))
                mixc(o, DARK, .7 * (1 - ramp(np.linalg.norm(P - c, axis=1), .0022, .0040)))
        mixc(o, DARK, .8 * np.exp(-(M.above(P) / F(.0035)) ** 2) * ramp(s, .11, .14))
        mixc(o, DARK, .35 * B.legs(P) * ramp(.09 - P[:, 2], .0, .06))
        o["rgb"] *= (1 + .08 * NOISE.fbm(P * F(26), 2))[:, None]
        o["rough"][:] = .5
    skin = mouthy(B, Mat((1, 1, 1), .55, detail=colour, bump=lambda P: F(.0012) * NOISE.fbm(P * F((50, 18, 50)), 2), grain=.02, wash=.4), inner=(.78, .42, .44), deep=(.32, .10, .13))
    A = asset.Asset("dier_otter", B.C, size)
    black = Mat((.050, .040, .042), .22, grain=0., wash=.5, bump=lambda P: F(.0008) * NOISE.fbm(P * F(150), 2))
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.05)
    for q in (1, -1):
        fld.ell(H.world(q * .046, .200, -.036), (.044, .046, .034), skin, k=.020)                  # the thick lip under his whiskers
        fld.ell(H.world(q * .090, .06, -.045), (.055, .075, .055), skin, k=.04)
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .04, e + .04, skin, k=.005, cut=True)
    ear(B, fld, skin, H.world(.132, .010, .068), H.world(.168, -.004, .120), .032, .012, out=(.35, -1., .10), hollow=.5, k=.012, round_=2.8)
    snout(fld, B, skin, 0, .246, .012, (.034, .018, .020), (.008, .008, .006), .015, black)
    leg(B, fld, skin, hind, hr, kind="paw", flesh=[((.122, .54, .31), (.078, .140, .110), -10)])
    leg(B, fld, skin, fore, fr, kind="paw", flesh=[((.110, -.27, .31), (.062, .090, .090), 0)])
    A.sculpt(fld, .0056 / fast, int(10000 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.94, look=44, up=10, iris=(.10, .055, .030), rim=(.03, .02, .02), lid=Mat((.20, .13, .09), .6, grain=0., wash=.3), pupil=.74, gap=64, roll=0)
    # whiskers
    wh = geo.Field()
    for q in (1, -1):
        for i in range(7):
            a = math.radians(-26 + 13 * i)
            c = H.world(q * .058, .205, -.034 - .006 * (i % 3))
            d = H.way(q * math.cos(a) * .92, -.05 + .10 * (i % 2), math.sin(a) * .55 - .08)
            wh.tube([c, c + d * .085, c + d * .165 + (0, 0, -.018)], [.0017, .0014, .0007], Mat((.92, .88, .80), .4, grain=0., wash=0.), k=0.)
    B.hard(A, wh, "head", .0016, 420)
    seat, _ = T.rim(T.place(.05, .44), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .25, -.05)]
    B.info["gape"] = M.gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        head = ramp(s, -.05, .04) * (H(P) < .06)
        low = 1 - ramp(P[:, 2], .16, .28)
        tail = ramp(P[:, 1], .80, .95)
        low = low * (1 - tail)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.25)
        G = G * (1 - low)[:, None] + np.array([0, .3, -1.], F) * low[:, None]
        G = G * (1 - head)[:, None] + (np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None]).astype(F) * head[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = .020 * (1 - low) + .006 * low
        L = L * (1 - .4 * tail)
        L = L * (1 - head) + .0070 * head
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.15, ex[3] * 1.8)
        L = L * (1 - ramp(s, .222, .236) * ramp(z, -.016, -.006))
        L = L * (1 - np.exp(-(M.above(P) / F(.006)) ** 2) * ramp(s, .10, .13) * .97)
        L = L * (1 - ramp(-N[:, 2], .6, .85) * (P[:, 2] < .03))
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .18
    A.how = dict(shell=((4600, 12), (2200, 7), (900, 4)), lock=0, fine=10., deep=.62)
    return A, B


LOOKS = [((0, .15, .28), 2.8, 55, 9), ((0, -.55, .40), 1.0, 24, 5), ((0, .15, .26), 2.8, 140, 16), ((0, .2, .28), 2.8, 88, 3)]
