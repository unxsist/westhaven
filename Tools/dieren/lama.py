"""The llama: woolly, with a face that thinks for itself, a blanket from the market on its back and tassels in its ears. Metres."""
from dierkit import *  # noqa: F401,F403

S = 1.12


def make(size=2048, fast=1.0, variant=None):
    T = Trunk([(.74, .88, .028, .028, .028), (.70, .95, .060, .055, .060), (.62, .99, .125, .110, .140), (.44, 1.00, .195, .160, .240), (.16, 1.00, .225, .165, .275), (-.12, 1.00, .225, .175, .275), (-.31, 1.03, .190, .180, .240),
               (-.43, 1.11, .140, .150, .175), (-.50, 1.24, .108, .112, .122), (-.545, 1.38, .094, .096, .100), (-.575, 1.50, .088, .088, .090), (-.590, 1.57, .086, .086, .088)])
    B = Dier("lama", S, T, size)
    H = B.head = Head((0, -.590, 1.600), [(-.09, .070, .074, -.070), (-.02, .094, .100, -.092), (.05, .100, .104, -.100), (.10, .088, .088, -.098), (.145, .070, .064, -.090), (.185, .062, .050, -.082), (.222, .056, .036, -.072), (.246, .034, .010, -.052)], pitch=-13, sq=2.2)
    B.headin = (-.05, .04)
    M = B.mouth = Mouth(H, (.085, -.052), [(-.1, -.026), (.07, -.040), (.11, -.056), (.16, -.063), (.215, -.053), (.27, -.049)], gape=12, lip=.005)
    B.spine([("hips", (.40, 1.00)), ("tail1", (.66, .98)), ("tail2", (.72, .92))], [("back", (.08, 1.00)), ("chest", (-.20, 1.01)), ("neck1", (-.41, 1.09)), ("neck2", (-.505, 1.26)), ("neck3", (-.555, 1.42))], H.at)
    B.bone("jaw", "head", M.joint)
    ex = (.0810, .078, .034, .0290)
    B.sight(*ex[:3])
    hind, fore = [(.115, .40, .90), (.140, .28, .66), (.122, .44, .415), (.120, .405, .110), (.120, .385, .0)], [(.115, -.27, .90), (.135, -.20, .66), (.122, -.245, .365), (.120, -.245, .105), (.120, -.265, .0)]
    hr, fr = [.120, .082, .044, .037, .034], [.100, .070, .044, .037, .034]
    B.limb(["thigh", "shin", "foot", "hoof"], "hips", hind, hr, reach=.05, tau=.016)
    B.limb(["arm", "fore", "hand", "nail"], "chest", fore, fr, reach=.05, tau=.016)
    B.info["soles"] = {"hind": (hind[4][0], hind[4][1], 0.), "fore": (fore[4][0], fore[4][1], 0.)}
    CREAM, RUST, DEEP, NOSE = (.945, .885, .770), (.640, .375, .190), (.340, .190, .110), (.20, .14, .13)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(5.) + 6, 3)
        lg = B.legs(P)
        s, z = H.local(P)
        o["rgb"][:] = lin(CREAM)
        neck = ramp(P[:, 2] + .06 * w, 1.10, 1.30)
        mixc(o, RUST, .92 * neck)
        mixc(o, RUST, .90 * lg * ramp(.56 - P[:, 2] + .05 * w, .0, .10))
        big = NOISE.fbm(P * F((2.1, 1.7, 2.1)) + 2.2, 2)
        mixc(o, RUST, .85 * ramp(big, .16, .24) * (1 - lg))
        mixc(o, DEEP, .7 * lg * ramp(.22 - P[:, 2], .0, .10))
        head = ramp(s, -.03, .03) * (H(P) < .08)
        mixc(o, CREAM, head * ramp(s + .01 * w, .09, .14) * .95)                                   # a white muzzle and a blaze
        mixc(o, CREAM, head * ramp(.022 + .008 * w - np.abs(P[:, 0]), -.004, .004) * ramp(z, .0, .03))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, NOSE, .95 * (1 - ramp(d, ex[3] * 1.10, ex[3] * 1.42)))
            n = np.hypot(P[:, 0] - q * .021, (s - .236) * .8 + (z - .002) * .5)
            mixc(o, (.05, .03, .03), (1 - ramp(n, .005, .010)) * (s > .20))
        mixc(o, NOSE, .45 * ramp(s, .222, .244))
        mixc(o, (.10, .06, .06), .85 * np.exp(-(M.above(P) / F(.0040)) ** 2) * ramp(s, .09, .12))
        mixc(o, (.72, .48, .42), .7 * ramp(z, .15, .18) * ramp(N @ H.f.astype(F), .30, .75) * (np.abs(P[:, 0]) > .03))
        o["rgb"] *= (1 + .10 * NOISE.fbm(P * F(22), 2))[:, None]
        o["rough"][:] = .82
    skin = mouthy(B, Mat((1, 1, 1), .8, detail=colour, bump=lambda P: F(.0012) * NOISE.fbm(P * F((60, 30, 60)), 2), grain=.02, wash=.9), inner=(.74, .42, .42), deep=(.32, .10, .13))
    A = asset.Asset("dier_lama", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.05)
    for q in (1, -1):
        fld.ell(H.world(q * .050, .045, -.035), (.044, .062, .055), skin, k=.03)
        fld.ell(H.world(q * .060, .062, .080), (.030, .040, .014), skin, k=.022)
        fld.ell(H.world(q * .026, .205, -.030), (.032, .040, .034), skin, k=.014)                  # a split upper lip
        fld.ell((q * .090, -.29, .92), (.080, .13, .16), skin, k=.07)
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .05, e + .05, skin, k=.007, cut=True)
        fld.ell(H.world(q * .021, .240, .000), (.008, .010, .010), skin, k=.004, cut=True)
    ear(B, fld, skin, H.world(.046, .000, .080), H.world(.078, -.012, .255), .032, .013, out=(.30, -1., .10), hollow=.60, k=.014, round_=1.6)
    leg(B, fld, skin, hind, hr, flesh=[((.125, .37, .84), (.090, .150, .165), -12)])
    leg(B, fld, skin, fore, fr, flesh=[((.115, -.27, .84), (.080, .110, .130), 0)])
    A.sculpt(fld, .0064 / fast, int(16000 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, look=56, up=3, disc=.96, iris=(.20, .11, .05), rim=(.05, .03, .02), lid=Mat((.36, .22, .14), .6, grain=0., wash=.3), pupil=.70, gap=44, roll=16)
    lash(B, A, ex, 62, .022)
    hooves(B, A, hind, .037, "hoof", split=True, voxel=.0045)
    hooves(B, A, fore, .037, "nail", split=True, voxel=.0045)
    # a blanket from the market: stripes, zigzags, a fringe
    COL = [(.80, .12, .22), (.98, .70, .14), (.10, .52, .56), (.96, .93, .86), (.36, .14, .46), (.95, .42, .16)]

    def woven(P, N, o):
        x = np.abs(P[:, 0]) + np.maximum(1.17 - P[:, 2], 0) * 1.0
        y = P[:, 1]
        k = np.floor(y / F(.052)).astype(int)
        f = y / F(.052) - k
        zig = np.abs(((x / F(.052)) % 1) - .5) * 2
        a, b = np.array([lin(c) for c in COL], F)[k % 6], np.array([lin(c) for c in COL], F)[(k + 2) % 6]
        o["rgb"][:] = np.where((((k % 3) == 1) & (np.abs(f - .5) * 2 < zig))[:, None], b, a)
        edge = ramp(.700 - P[:, 2], -.035, -.030)
        mixc(o, COL[1], edge)
        o["rgb"] *= (1 + .18 * np.sin(x * F(520)) * np.sin(y * F(520)))[:, None]
        o["rough"][:] = .86
    cloth = Mat((1, 1, 1), .86, detail=woven, grain=.03, wash=.9, bump=lambda P: F(.0012) * np.sin(P[:, 1] * F(520)) * np.sin((np.abs(P[:, 0]) + P[:, 2]) * F(520)))
    blanket(B, A, -.215, .235, .690, None, cloth, thick=.012, lift=.040, voxel=.0085, tris=2600)
    fringe(B, A, -.205, .225, .690, .052, COL, n=22, long=.055)
    # tassels at the tips of its ears
    for e, q in SIDES:
        tip = H.world(q * .078, -.012, .250)
        tz = geo.Field()
        for i, c in enumerate((COL[0], COL[1], COL[2])):
            tz.ell(tip + v(q * (.010 + .004 * i), -.012, -.020 - .030 * i), (.017, .017, .018), Mat(c, .85, grain=.10, bump=lambda P: F(.003) * NOISE.fbm(P * F(160), 2)), k=.002)
        B.hard(A, tz, f"ear_{e}", .0042, 420)
    seat, _ = T.rim(T.place(.0, 1.0), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat + v(0, 0, .07)]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .230, -.045)]
    B.info["gape"] = M.gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        head = ramp(s, -.05, .03) * (H(P) < .06)
        face = ramp(s, .02, .12) * head
        low = 1 - ramp(P[:, 2], .40, .56)
        neck = ramp(P[:, 2], 1.12, 1.24)
        G = np.zeros_like(P)
        G[:] = (0, .55, -1.)
        G[:, 0] = s_ * .20
        G = G * (1 - head)[:, None] + (np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None] + H.u[None] * .35).astype(F) * head[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = .075 + .025 * ramp(NOISE.fbm(P * F(9), 2), -.2, .4)
        L = L * (1 - neck) + .062 * neck
        L = L * (1 - low) + .007 * low
        top = ramp(z, .05, .08) * (1 - ramp(s, .07, .11)) * head
        hl = .030 * (1 - face) + .0065 * face
        L = L * (1 - head) + np.maximum(hl, .060 * top) * head
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.2, ex[3] * 2.0)
        L = L * (1 - ramp(s, .222, .240))
        L = L * (1 - np.exp(-(M.above(P) / F(.007)) ** 2) * ramp(s, .08, .11) * .97)
        ear_ = ramp(np.abs(P[:, 0]), .036, .044) * ramp(z, .105, .125) * head
        L = L * (1 - ear_) + .010 * ear_
        # under the blanket it lies flat
        y = P[:, 1]
        under = ramp(y, -.235, -.20) * (1 - ramp(y, .22, .255)) * ramp(P[:, 2], .66, .70)
        L = L * (1 - .72 * under)
        tail = ramp(y, .60, .68)
        L = L * (1 + .35 * tail)
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.how = dict(shell=((6200, 16), (3000, 9), (1200, 5)), lock=3000, lock_kw=dict(wide=(.0055, .015), least=.020, curl=True, long_=(1.0, 1.6), keep=lambda C: ~((C[:, 1] > -.25) & (C[:, 1] < .27) & (C[:, 2] > .66))), fine=9.)
    return A, B


LOOKS = [((0, -.05, 1.05), 6.2, 55, 7), ((0, -.75, 1.75), 2.1, 28, 3), ((0, 0, 1.0), 6.2, 145, 14), ((0, 0, 1.05), 6.0, 88, 3)]
BOY = (1.0, -1.0, 0)
