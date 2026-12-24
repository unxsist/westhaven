"""The snow bear: as high as a man at the shoulder, all fur, a head you want to put your arms around. 1.5 m to the unit... he sits just behind the shoulders."""
from dierkit import *  # noqa: F401,F403

S = 1.45


def make(size=2048, fast=1.0, variant=None):
    T = Trunk([(.985, .70, .04, .04, .04), (.94, .73, .15, .145, .15), (.83, .79, .255, .215, .255), (.62, .85, .325, .250, .345), (.32, .875, .345, .240, .385), (.02, .88, .340, .235, .40), (-.26, .90, .318, .255, .39),
               (-.47, .94, .262, .235, .315), (-.63, 1.00, .212, .195, .245), (-.76, 1.06, .182, .170, .200), (-.86, 1.10, .168, .160, .175)])
    B = Dier("beer", S, T, size)
    H = B.head = Head((0, -.86, 1.12), [(-.14, .17, .17, -.155), (-.03, .250, .238, -.188), (.08, .270, .255, -.202), (.17, .232, .204, -.192), (.24, .166, .126, -.164), (.30, .132, .086, -.140), (.350, .108, .062, -.120), (.384, .068, .030, -.092)], pitch=-10, sq=2.1)
    B.headin = (-.08, .05)
    M = B.mouth = Mouth(H, (.13, -.095), [(-.1, -.050), (.10, -.066), (.18, -.102), (.26, -.116), (.34, -.101), (.42, -.096)], gape=13, lip=.007)
    B.spine([("hips", (.42, .885)), ("tail1", (.84, .83)), ("tail2", (.95, .78))], [("back", (.10, .88)), ("chest", (-.24, .90)), ("neck1", (-.56, .97))], H.at)
    B.bone("jaw", "head", M.joint)
    hind, fore = [(.190, .44, .80), (.232, .30, .50), (.218, .47, .205), (.218, .425, .062)], [(.200, -.34, .80), (.238, -.25, .48), (.222, -.35, .175), (.222, -.385, .060)]
    hr, fr, foot = [.215, .160, .112, .118], [.180, .138, .112, .116], .128
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.07, tau=.022)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.06, tau=.020)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    WHITE, WARM, SHADE, NOSE = (.995, .985, .955), (.985, .925, .800), (.955, .950, .935), (.045, .042, .048)
    brown = variant == "bruin"                                                                     # his cousin of the woods
    if brown:
        WHITE, WARM, SHADE = (.50, .310, .180), (.37, .215, .120), (.56, .360, .220)
    ex = (.128, .196, .080, .0400)
    B.sight(*ex[:3])

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(4.2) + 3, 3)
        lg = B.legs(P)
        o["rgb"][:] = lin(WHITE)
        mixc(o, WARM, .75 * ramp(-h + .25 * w, .20, .95) * (1 - lg * .5) + .20 * ramp(w, .1, .5))
        mixc(o, WARM, .55 * lg * ramp(.36 - P[:, 2] + .06 * w, .0, .3))
        s, z = H.local(P)
        f = ramp(s, .19, .27)
        mixc(o, WARM if not brown else (.80, .600, .400), .45 * f if not brown else .85 * f)
        mixc(o, SHADE, .22 * ramp(h + .3 * w, .5, 1.) * (1 - lg))
        # dark skin round the eyes, the lips, inside the ears, on the soles
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, NOSE, .92 * (1 - ramp(d, ex[3] * 1.12, ex[3] * 1.50)))
        mixc(o, NOSE, .85 * np.exp(-(M.above(P) / F(.0060)) ** 2) * ramp(s, .20, .25))
        mixc(o, NOSE, ramp(-N[:, 2], .75, .92) * (P[:, 2] < .012))
        ear_ = ramp(np.abs(P[:, 0]), .15, .18) * ramp(z, .228, .255) * ramp(N @ H.f.astype(F), .35, .8)
        mixc(o, (.42, .34, .32), .7 * ear_)
        o["rough"][:] = .8
    skin = mouthy(B, Mat((1, 1, 1), .8, detail=lambda P, N, o: colour(P, N, o, *place(B, P)), bump=lambda P: F(.0014) * NOISE.fbm(P * F((30, 16, 30)), 2), grain=.02, wash=.35), inner=(.72, .40, .42), deep=(.30, .10, .13))
    A = asset.Asset("dier_bruin" if brown else "dier_beer", B.C, size)
    black = Mat(NOSE, .30, grain=0., wash=.5, bump=lambda P: F(.0010) * NOISE.fbm(P * F(120), 2))
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.08)
    for q in (1, -1):
        fld.ell(H.world(q * .170, .07, -.060), (.105, .125, .118), skin, k=.05)                    # cheeks
        fld.ell(H.world(q * .092, .168, .158), (.058, .055, .028), skin, k=.03)                    # brows
        fld.ell(H.world(q * .048, .312, -.056), (.060, .062, .050), skin, k=.025)                  # the lips hang a little over
        fld.ell((q * .150, -.36, .80), (.125, .20, .23), skin, k=.09)                              # shoulders
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .05, e + .05, skin, k=.010, cut=True)
    ear(B, fld, skin, H.world(.172, .030, .172), H.world(.232, .010, .296), .082, .028, out=(.25, -1., .05), hollow=.50, k=.026, round_=3.2)
    snout(fld, B, skin, 0, .376, .018, (.058, .034, .038), (.013, .016, .012), .021, black)
    column(fld, skin, hind, hr, foot, bulge=((.200, .40, .70), (.150, .22, .25), -10))
    column(fld, skin, fore, fr, foot * .98)
    for limb, w in ((hind, foot), (fore, foot * .98)):
        for q in (1, -1):
            for i in range(4):
                c = np.array(limb[-1]) * (q, 1, 0) + ((i - 1.5) * w * .56, -w * (1.42 if i in (1, 2) else 1.22), w * .42)
                fld.add(lambda P, c=c, w=w: np.maximum(geo.ellipsoid(P, c, (w * .34, w * .52, w * .46)), .003 - P[:, 2]), c - w * .7, c + w * .7, skin, k=.014)
    A.sculpt(fld, .0088 / fast, int(17000 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, look=34, up=5, disc=.95, iris=(.16, .09, .05), rim=(.03, .02, .02), lid=Mat((.10, .08, .08), .6, grain=0., wash=.3), pupil=.66, gap=56, roll=6)
    claws(B, A, hind, foot, "foot")
    claws(B, A, fore, foot, "hand")
    tong = geo.Field()
    c1, c2 = H.world(0, .17, -.112), H.world(0, .325, -.112)
    p, q = M.open(c1), M.open(c2)
    tong.add(lambda P: np.maximum(geo.capsule(M.shut(P), c1, c2, .040, .030), np.abs(H.local(M.shut(P))[1] + F(.112)) - F(.010)), np.minimum(p, q) - .06, np.maximum(p, q) + .06, Mat((.80, .38, .42), .35, grain=.05))
    B.hard(A, tong, "jaw", .0050, 200)
    seat, _ = T.rim(T.place(-.16, .90), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .36, -.07)]
    B.info["gape"] = M.gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        head = ramp(s, -.06, .06) * (H(P) < .10)
        face = ramp(s, .10, .30) * head
        low = 1 - ramp(P[:, 2], .16, .42)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.55)
        G[:, 0] = s_ * .30
        G = G * (1 - low)[:, None] + np.array([0, .30, -1.], F) * low[:, None]
        G = G * (1 - head)[:, None] + (np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None] * 1.0 + H.u[None] * -.15).astype(F) * head[:, None]
        down = (ramp(N[:, 1], .15, .75) * (1 - low) * (1 - head))[:, None]                          # over its behind it falls down
        G = G * (1 - down) + np.array([0, .10, -1.], F) * down
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        t, h = place(B, P)
        L = .042 + .030 * ramp(-h, .2, .9) + .016 * ramp(-P[:, 1], .30, .55) * (1 - head)
        L = L * (1 - low) + .026 * low
        L += .030 * ramp(N[:, 1], .3, .9) * ramp(P[:, 2], .12, .25) * (1 - ramp(P[:, 2], .50, .65))
        hl = .030 * (1 - face) + .0075 * face
        L = L * (1 - head) + hl * head
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.2, ex[3] * 2.2)
        L = L * (1 - ramp(s, .342, .356) * ramp(z, -.024, -.014))
        L = L * (1 - np.exp(-(M.above(P) / F(.010)) ** 2) * ramp(s, .16, .22) * .97)
        L = L * (1 - ramp(-N[:, 2], .6, .85) * (P[:, 2] < .03))
        ear_ = ramp(np.abs(P[:, 0]), .15, .18) * ramp(z, .215, .240) * head
        L = L * (1 - ear_) + .016 * ear_
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .72
    A.how = dict(shell=((6000, 16), (3000, 9), (1200, 5)), lock=5600, lock_kw=dict(wide=(.0030, .0085), least=.018, long_=(1.0, 1.7)), fine=12., deep=.84)
    return A, B


LOOKS = [((0, -.15, 1.05), 7.6, 55, 7), ((0, -1.45, 1.65), 3.0, 22, 4), ((0, 0, 1.0), 7.8, 145, 14), ((0, -.1, 1.05), 7.4, 88, 3)]
BOY = (1.3, -1.7, 0)
