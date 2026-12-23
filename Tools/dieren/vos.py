"""The fox: a tail as big as herself, black stockings, a white bib. Variant welp: her cub, all head and ears. 1 unit is S metres."""
from dierkit import *  # noqa: F401,F403


def make(size=2048, fast=1.0, variant=None):
    kid = variant == "welp"
    S = .30 if kid else .52
    if kid:                                                                                        # short and round, on short legs, a carrot of a tail
        rows = [(1.42, .66, .02, .02, .02), (1.34, .69, .060, .060, .062), (1.16, .75, .090, .088, .092), (.96, .82, .070, .066, .076), (.80, .87, .060, .055, .066),
                (.68, .88, .130, .115, .155), (.48, .88, .175, .140, .205), (.22, .87, .175, .140, .205), (-.04, .88, .175, .150, .215), (-.24, .92, .160, .155, .200), (-.36, 1.00, .130, .140, .150), (-.44, 1.08, .120, .125, .125), (-.50, 1.14, .115, .115, .115)]
    else:
        rows = [(2.06, .56, .02, .02, .02), (1.94, .60, .085, .085, .085), (1.68, .69, .128, .126, .132), (1.38, .80, .118, .116, .122), (1.10, .90, .076, .070, .080), (.92, .95, .058, .054, .064),
                (.76, .97, .125, .112, .150), (.55, .97, .172, .138, .205), (.25, .96, .170, .138, .212), (-.05, .97, .172, .150, .235), (-.30, 1.00, .162, .160, .225), (-.46, 1.08, .125, .135, .165), (-.58, 1.18, .108, .115, .125), (-.66, 1.25, .102, .105, .110)]
    T = Trunk(rows)
    B = Dier("welp" if kid else "vos", S, T, size)
    if kid:
        H = B.head = Head((0, -.52, 1.18), [(-.185, .030, .045, -.040), (-.165, .076, .086, -.080), (-.13, .115, .125, -.115), (-.03, .180, .175, -.140), (.07, .195, .175, -.145), (.15, .155, .125, -.128), (.205, .090, .076, -.100), (.25, .058, .048, -.080), (.290, .042, .028, -.066), (.318, .026, .008, -.052)], pitch=-6, sq=2.1)
        ex, J, line, tip = (.100, .150, .040, .0375), (.11, -.064), [(-.1, -.036), (.09, -.046), (.16, -.064), (.22, -.070), (.28, -.058), (.34, -.054)], .306
    else:
        H = B.head = Head((0, -.68, 1.28), [(-.165, .026, .040, -.036), (-.145, .066, .074, -.070), (-.11, .102, .105, -.102), (-.02, .152, .140, -.118), (.06, .168, .142, -.122), (.13, .138, .108, -.112), (.19, .083, .068, -.090), (.25, .054, .046, -.074), (.31, .039, .027, -.061), (.350, .024, .008, -.047)], pitch=-8, sq=2.1)
        ex, J, line, tip = (.086, .136, .040, .0290), (.10, -.056), [(-.1, -.030), (.08, -.040), (.15, -.057), (.22, -.064), (.30, -.054), (.37, -.050)], .336
    B.headin = (-.07, .05)
    M = B.mouth = Mouth(H, J, line, gape=11, lip=.005)
    if kid:
        B.spine([("hips", (.50, .88)), ("tail1", (.78, .87)), ("tail2", (.98, .81)), ("tail3", (1.18, .745))], [("back", (.22, .87)), ("chest", (-.06, .88)), ("neck1", (-.28, .95))], H.at)
        hind = [(.105, .52, .76), (.130, .42, .50), (.118, .58, .25), (.118, .53, .0)]
        fore = [(.105, -.16, .76), (.125, -.10, .47), (.112, -.16, .20), (.112, -.19, .0)]
        hr, fr = [.112, .078, .050, .066], [.088, .064, .050, .064]
    else:
        B.spine([("hips", (.56, .97)), ("tail1", (.90, .95)), ("tail2", (1.18, .87)), ("tail3", (1.44, .78)), ("tail4", (1.72, .68))], [("back", (.24, .96)), ("chest", (-.10, .97)), ("neck1", (-.36, 1.03)), ("neck2", (-.54, 1.15))], H.at)
        hind = [(.098, .60, .84), (.122, .46, .56), (.110, .67, .285), (.110, .62, .0)]
        fore = [(.098, -.24, .86), (.118, -.17, .53), (.105, -.23, .215), (.105, -.26, .0)]
        hr, fr = [.115, .076, .040, .054], [.086, .056, .040, .052]
    B.bone("jaw", "head", M.joint)
    B.sight(*ex[:3])
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.05, tau=.016)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.05, tau=.016)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    RED, GOLD, WHITE, BLACK, GREY = ((.86, .52, .27), (.93, .68, .42), (.985, .965, .925), (.14, .095, .085), (.62, .50, .42)) if kid else ((.89, .40, .115), (.97, .58, .22), (.985, .965, .925), (.105, .075, .070), (.50, .33, .24))
    y1 = T.y.max()

    def colour(P, N, o):
        w = NOISE.fbm(P * F(6.) + 4, 3)
        t, h = place(B, P)
        lg = B.legs(P)
        s, z = H.local(P)
        head = ramp(s, -.05, .03) * (H(P) < .09)
        o["rgb"][:] = lin(RED)
        mixc(o, GOLD, .60 * ramp(-h + .3 * w, -.1, .8) * (1 - head))
        mixc(o, GREY, .35 * ramp(h + .3 * w, .6, 1.1) * (P[:, 1] < y1 * .6))
        mixc(o, WHITE, ramp(-h + .22 * w, .62, .82) * (P[:, 1] < .60) * (1 - lg) * (1 - head))      # its belly, and the bib up to its chin
        mixc(o, WHITE, ramp(-N[:, 1] + .3 * w, .45, .75) * ramp(-P[:, 1], .10, .30) * ramp(P[:, 2], .62, .78) * (1 - ramp(P[:, 2], 1.16, 1.26)) * (1 - lg) * (1 - head))
        mixc(o, WHITE, ramp(P[:, 1] + .05 * w, y1 - .40, y1 - .28))                                 # the tip of its tail
        mixc(o, BLACK, .30 * ramp(P[:, 1] + .08 * w, y1 - .60, y1 - .44) * (1 - ramp(P[:, 1] + .05 * w, y1 - .42, y1 - .32)) * (0 if kid else 1))
        mixc(o, BLACK, .96 * lg * ramp(.44 - P[:, 2] + .06 * w, .0, .10))                          # stockings
        # white cheeks and lips, a line between them over the nose
        side = np.abs(P[:, 0])
        ck = ramp(-z + .020 * w + .30 * np.maximum(s - .10, 0), -.004, .022) * ramp(s, .02, .07)
        mixc(o, WHITE, head * np.clip(ck, 0, 1))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, BLACK, .95 * (1 - ramp(d, ex[3] * 1.12, ex[3] * 1.50)))
        mixc(o, BLACK, .85 * np.exp(-(M.above(P) / F(.0040)) ** 2) * ramp(s, .12, .16))
        back = ears(B, P)
        mixc(o, BLACK, back * ramp(-(N @ H.f.astype(F)), -.35, .0) * ramp(z, .19, .25) * .95)                          # the backs of its ears
        mixc(o, (.96, .88, .80), back * ramp(N @ H.f.astype(F), .25, .6) * .95)
        o["rgb"] *= (1 + .08 * NOISE.fbm(P * F(26), 2))[:, None]
        o["rough"][:] = .8
    skin = mouthy(B, Mat((1, 1, 1), .8, detail=colour, bump=lambda P: F(.0012) * NOISE.fbm(P * F((50, 24, 50)), 2), grain=.02, wash=.35), inner=(.76, .40, .42), deep=(.32, .10, .13))
    A = asset.Asset("dier_welp" if kid else "dier_vos", B.C, size)
    black = Mat((.040, .036, .040), .26, grain=0., wash=.5, bump=lambda P: F(.0010) * NOISE.fbm(P * F(150), 2))
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.05)
    for q in (1, -1):
        fld.ell(H.world(q * ex[0] * 1.10, .070, -.045), (.062, .080, .062), skin, k=.04)           # cheeks
        fld.ell(H.world(q * ex[0] * .80, ex[1] - .010, ex[2] + ex[3] * 1.25), (.034, .036, .014), skin, k=.02)
        fld.ell((q * .080, fore[0][1] - .02, .86), (.070, .12, .15), skin, k=.06)
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .05, e + .05, skin, k=.006, cut=True)
    if kid:
        ear(B, fld, skin, H.world(.100, .000, .135), H.world(.165, -.030, .345), .074, .017, out=(.36, -1., .05), hollow=.62, k=.018, round_=1.5, point=.78)
    else:
        ear(B, fld, skin, H.world(.088, .000, .110), H.world(.142, -.030, .320), .068, .015, out=(.36, -1., .05), hollow=.62, k=.016, round_=1.4, point=.82)
    snout(fld, B, skin, 0, tip, -.004, (.024, .020, .018), (.006, .008, .005), .011, black)
    leg(B, fld, skin, hind, hr, kind="paw", flesh=[((hind[0][0] + .008, hind[0][1] - .02, hind[0][2] - .06), (.075, .135, .165), -14)])
    leg(B, fld, skin, fore, fr, kind="paw", flesh=[((fore[0][0], fore[0][1], fore[0][2] - .04), (.060, .090, .130), 0)])
    A.sculpt(fld, .0066 / fast, int((9000 if kid else 11000) * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.94, look=48, up=5, iris=(.30, .42, .62) if kid else (.78, .46, .10), rim=(.05, .03, .02), lid=Mat((.16, .10, .07), .6, grain=0., wash=.3), pupil=.66 if kid else .60, gap=60, roll=2)
    tong = geo.Field()
    c1, c2 = H.world(0, J[0] + .03, line[3][1] - .008), H.world(0, tip - .045, line[4][1] - .012)
    p, q = M.open(c1), M.open(c2)
    tong.add(lambda P: np.maximum(geo.capsule(M.shut(P), c1, c2, .024, .017), np.abs(H.local(M.shut(P))[1] - F(line[4][1] - .012)) - F(.006)), np.minimum(p, q) - .04, np.maximum(p, q) + .04, Mat((.90, .42, .46), .35, grain=.05))
    B.hard(A, tong, "jaw", .0040, 160)
    seat, _ = T.rim(T.place(.05, .97), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, tip, -.05)]
    B.info["gape"] = M.gape
    root = .80 if kid else .92

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        head = ramp(s, -.05, .04) * (H(P) < .07)
        face = ramp(s, .06, .15) * head
        low = 1 - ramp(P[:, 2], .42, .62)
        tail = ramp(P[:, 1], root, root + .20)
        low = low * (1 - tail)
        neck = ramp(-P[:, 1], .24, .44) * (1 - head)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.42)
        G[:, 0] = s_ * .18
        G = G * (1 - low)[:, None] + np.array([0, .2, -1.], F) * low[:, None]
        G = G * (1 - tail)[:, None] + np.array([0, .93, -.36], F) * tail[:, None]
        G = G * (1 - head)[:, None] + (np.stack([s_ * .75, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None] * 1.0 + H.u[None] * -.10).astype(F) * head[:, None]
        eb = ears(B, P)
        G = G * (1 - eb)[:, None] + (H.u * .9 - H.f * .35).astype(F)[None] * eb[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        t, h = place(B, P)
        L = (.042 if kid else .036) + .020 * ramp(-h, .3, .9) + .034 * neck
        L = L * (1 - low) + .008 * low
        L = L * (1 - tail) + (.070 if kid else .105) * tail
        cheek = ramp(np.abs(P[:, 0]), ex[0] * 1.0, ex[0] * 1.6) * (1 - ramp(s, .08, .16)) * head
        hl = .024 * (1 - face) + .0062 * face + .030 * cheek
        L = L * (1 - head) + hl * head
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.2, ex[3] * 2.0)
        L = L * (1 - ramp(s, tip - .022, tip - .008) * ramp(z, -.040, -.028))
        L = L * (1 - np.exp(-(M.above(P) / F(.007)) ** 2) * ramp(s, .10, .14) * .97)
        L = L * (1 - eb) + (.0055 + .006 * ramp(N @ H.f.astype(F), .4, .8)) * eb
        L = L * (1 - ramp(-N[:, 2], .6, .85) * (P[:, 2] < .03))
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .30
    A.how = dict(shell=((4600, 14), (2200, 8), (900, 4)), lock=2100, lock_kw=dict(wide=(.0028, .0070), least=.024, long_=(1.1, 1.8)), fine=9., deep=.72)
    return A, B


LOOKS = [((0, .15, .42), 3.0, 55, 8), ((0, -.42, .66), 1.1, 24, 4), ((0, .15, .40), 3.0, 140, 14), ((0, .2, .42), 3.0, 88, 3)]
LOOKS_WELP = [((0, .08, .24), 1.7, 55, 8), ((0, -.18, .36), .75, 24, 4), ((0, .08, .24), 1.7, 140, 14), ((0, .08, .24), 1.7, 88, 3)]
