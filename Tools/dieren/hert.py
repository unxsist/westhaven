"""The deer: bok with antlers, hinde without (the same skeleton), and kalf: their fawn, all legs, ears and white spots. 1 unit is S metres."""
from dierkit import *  # noqa: F401,F403


def make(size=2048, fast=1.0, variant="bok"):
    kid = variant == "kalf"
    S = .62 if kid else 1.06
    if kid:
        T = Trunk([(.66, 1.02, .02, .02, .02), (.62, 1.02, .040, .036, .036), (.55, 1.03, .090, .080, .100), (.40, 1.04, .128, .100, .160), (.15, 1.02, .128, .095, .155), (-.10, 1.02, .130, .105, .165), (-.26, 1.06, .112, .115, .150), (-.36, 1.15, .086, .096, .108), (-.43, 1.28, .072, .078, .080), (-.475, 1.40, .068, .070, .070), (-.49, 1.46, .068, .068, .068)])
        H = Head((0, -.490, 1.49), [(-.150, .018, .030, -.026), (-.130, .044, .052, -.046), (-.09, .072, .078, -.070), (-.02, .100, .104, -.088), (.05, .106, .100, -.092), (.11, .084, .076, -.082), (.17, .054, .048, -.066), (.22, .042, .032, -.056), (.260, .032, .016, -.048), (.282, .018, .000, -.036)], pitch=-14, sq=2.1)
        ex = (.078, .088, .030, .0320)
    else:
        REIN = [(.86, 1.05, .02, .02, .02), (.81, 1.06, .045, .040, .042), (.72, 1.08, .110, .095, .125), (.54, 1.10, .168, .128, .215), (.20, 1.08, .172, .120, .215), (-.12, 1.09, .180, .145, .245), (-.32, 1.14, .150, .155, .205), (-.45, 1.25, .105, .120, .140), (-.535, 1.40, .084, .094, .098), (-.590, 1.54, .076, .080, .080), (-.608, 1.61, .074, .076, .076)]
        T = Trunk(REIN)
        H = Head((0, -.608, 1.64), [(-.165, .018, .030, -.026), (-.145, .044, .052, -.046), (-.10, .070, .078, -.070), (-.02, .096, .100, -.088), (.05, .102, .096, -.092), (.12, .082, .074, -.084), (.19, .054, .050, -.070), (.26, .044, .034, -.060), (.315, .036, .018, -.052), (.342, .020, .000, -.038)], pitch=-16, sq=2.1)
        ex = (.0780, .090, .030, .0275)
    if variant == "rendier":                                                                        # stocky: a barrel on strong legs, a thick neck, a blunt soft muzzle; the skeleton is that of the deer
        r_ = [(y, z, w * (1.20 if y > -.40 else 1.42), u * (1.04 if y > -.40 else 1.32), d * (1.16 if y > -.40 else 1.42)) for y, z, w, u, d in REIN]
        T = Trunk(r_)
        H = Head((0, -.608, 1.64), [(-.165, .022, .030, -.030), (-.145, .052, .052, -.054), (-.10, .080, .080, -.080), (-.02, .106, .102, -.098), (.05, .110, .098, -.102), (.12, .092, .078, -.096), (.19, .073, .060, -.086), (.26, .067, .050, -.079), (.315, .058, .036, -.070), (.345, .034, .010, -.052)], pitch=-16, sq=2.2)
        ex = (.0830, .090, .032, .0305)
    tip = .272 if kid else .330
    B = Dier("kalf" if kid else "hert", S, T, size)
    B.head = H
    B.headin = (-.06, .04)
    J = (.085, -.044)
    line = [(-.1, -.022), (.07, -.032), (.13, -.046), (.19, -.050), (tip - .02, -.040), (tip + .03, -.037)]
    M = B.mouth = Mouth(H, J, line, gape=9, lip=.0045)
    if kid:
        B.spine([("hips", (.42, 1.03)), ("tail1", (.58, 1.03)), ("tail2", (.63, 1.00))], [("back", (.12, 1.02)), ("chest", (-.14, 1.03)), ("neck1", (-.31, 1.10)), ("neck2", (-.405, 1.24))], H.at)
        hind = [(.075, .42, .95), (.092, .30, .70), (.080, .47, .43), (.078, .43, .105), (.078, .405, .0)]
        fore = [(.075, -.17, .95), (.088, -.11, .70), (.078, -.150, .385), (.077, -.150, .100), (.077, -.175, .0)]
        hr, fr = [.090, .056, .027, .024, .024], [.070, .044, .027, .024, .024]
    else:
        B.spine([("hips", (.52, 1.09)), ("tail1", (.76, 1.07)), ("tail2", (.82, 1.02))], [("back", (.17, 1.08)), ("chest", (-.14, 1.10)), ("neck1", (-.39, 1.19)), ("neck2", (-.505, 1.36))], H.at)
        hind = [(.105, .53, .98), (.125, .38, .72), (.110, .59, .450), (.108, .54, .115), (.108, .515, .0)]
        fore = [(.105, -.19, .98), (.122, -.12, .72), (.108, -.165, .400), (.106, -.165, .110), (.106, -.190, .0)]
        hr, fr = [.120, .074, .033, .029, .029], [.092, .058, .033, .029, .029]
        if variant == "rendier":
            hr, fr = [.138, .092, .046, .041, .040], [.112, .076, .045, .040, .040]
    B.bone("jaw", "head", M.joint)
    B.sight(*ex[:3])
    B.limb(["thigh", "shin", "foot", "hoof"], "hips", hind, hr, reach=.05, tau=.014)
    B.limb(["arm", "fore", "hand", "nail"], "chest", fore, fr, reach=.05, tau=.014)
    B.info["soles"] = {"hind": (hind[4][0], hind[4][1], 0.), "fore": (fore[4][0], fore[4][1], 0.)}
    RED, GOLD, WHITE, DARK, NOSE = (.70, .40, .20) if not kid else (.76, .44, .22), (.86, .62, .38), (.98, .955, .90), (.30, .17, .10), (.060, .048, .048)
    deer = variant == "rendier"                                                                     # grey-brown, a white bib like a scarf, and antlers like a tree
    if deer:
        RED, GOLD, DARK = (.400, .315, .250), (.620, .540, .450), (.200, .155, .130)
    rng = np.random.RandomState(7)
    spots = np.array([(-.23 + .066 * i + .033 * (k % 2) + rng.uniform(-.010, .010), h0 + rng.uniform(-.07, .07)) for k, h0 in enumerate((.80, .50, .18, -.14)) for i in range(12) if -.23 + .066 * i < (.50 if k < 2 else .40) and (k < 3 or i % 3)]) if kid else np.zeros((0, 2))

    def colour(P, N, o):
        w = NOISE.fbm(P * F(5.) + 9, 3)
        t, h = place(B, P)
        lg = B.legs(P)
        s, z = H.local(P)
        head = ramp(s, -.05, .02) * (H(P) < .08)
        o["rgb"][:] = lin(RED)
        if deer:
            mixc(o, WHITE, .92 * ramp(-P[:, 1] + .05 * w, .27, .42) * ramp(P[:, 2], .92, 1.06) * (1 - head))
        mixc(o, DARK, .42 * ramp(h + .3 * w, .70, 1.05) * (1 - lg))
        mixc(o, GOLD, .70 * ramp(-h + .25 * w, .15, .75) * (1 - head))
        mixc(o, WHITE, .95 * ramp(-h + .2 * w, .74, .92) * (1 - lg) * (P[:, 1] > -.22) * (1 - head))
        rump = ramp(P[:, 1] + .03 * w, .50 if kid else .66, .57 if kid else .73) * ramp(N[:, 1], .15, .5)
        mixc(o, WHITE, .97 * rump * (1 - ramp(P[:, 2], 1.12, 1.17)))                               # the white mirror under its tail
        mixc(o, GOLD, .60 * lg * ramp(.62 - P[:, 2], .0, .15))
        mixc(o, DARK, .45 * lg * ramp(.16 - P[:, 2], .0, .08))
        if kid:                                                                                    # snow on its back, in rows
            for y0, h0 in spots:
                r = .0135 + .0035 * math.sin(y0 * 91)
                d = np.hypot(P[:, 1] - y0, (h - h0) * .115)
                mixc(o, WHITE, .95 * (1 - ramp(d, r * .7, r)) * (1 - lg) * (1 - head) * (np.abs(P[:, 0]) > .015))
        mixc(o, WHITE, .95 * head * ramp(-z + .012 * w, .030, .050) * ramp(s, .06, .12))           # chin
        mixc(o, GOLD, .75 * head * np.exp(-((s - ex[1]) / .050) ** 2) * ramp(np.abs(P[:, 0]), .04, .06))
        mixc(o, WHITE, .85 * np.exp(-((s - (tip - .045)) / .016) ** 2) * head)                     # the light ring behind its nose
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, GOLD, .75 * np.exp(-((d - ex[3] * 1.60) / (ex[3] * .30)) ** 2))
            mixc(o, WHITE, .30 * np.exp(-((d - ex[3] * 1.55) / (ex[3] * .20)) ** 2) * ramp(z, .0, .03))
            mixc(o, NOSE, .95 * (1 - ramp(d, ex[3] * 1.10, ex[3] * 1.38)))
        mixc(o, NOSE, .8 * np.exp(-(M.above(P) / F(.0035)) ** 2) * ramp(s, .10, .13))
        ear_ = ears(B, P)
        mixc(o, WHITE, ear_ * ramp(N @ H.f.astype(F), .25, .7) * .9)
        mixc(o, DARK, .5 * ear_ * ramp(np.abs(P[:, 0]), .19, .22))
        o["rgb"] *= (1 + .08 * NOISE.fbm(P * F(24), 2))[:, None]
        o["rough"][:] = .8
    skin = mouthy(B, Mat((1, 1, 1), .8, detail=colour, bump=lambda P: F(.0010) * NOISE.fbm(P * F((50, 24, 50)), 2), grain=.02, wash=.4), inner=(.74, .42, .42), deep=(.32, .10, .13))
    A = asset.Asset("dier_" + variant, B.C, size)
    black = Mat(NOSE, .26, grain=0., wash=.5, bump=lambda P: F(.0008) * NOISE.fbm(P * F(150), 2))
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.045)
    k_ = .72 if kid else 1.
    for q in (1, -1):
        fld.ell(H.world(q * .052, .040, -.036), (.040, .060, .050), skin, k=.03)
        fld.ell(H.world(q * .054, ex[1] - .006, ex[2] + ex[3] * 1.10), (.030, .036, .012), skin, k=.018)
        fld.ell((q * .092 * k_, fore[0][1] - .01, 1.0), (.066 * k_, .12 * k_, .16 * k_), skin, k=.06)
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .05, e + .05, skin, k=.006, cut=True)
    big = 1.18 if kid else 1.
    ear(B, fld, skin, H.world(.066, -.010, .060), H.world(.215 * big, -.075, .165 * big), .050 * big, .012, out=(.35, -1., -.10), hollow=.62, k=.014, round_=1.9, point=.62)
    snout(fld, B, skin, 0, tip, -.006, *(((.024, .016, .020), (.007, .007, .006), .012) if variant != "rendier" else ((.036, .017, .026), (.009, .008, .008), .018)), black)
    leg(B, fld, skin, hind, hr, flesh=[((hind[0][0] + .006, hind[0][1] - .02, hind[0][2] - .07), (.082 * k_, .145 * k_, .175 * k_), -14)])
    leg(B, fld, skin, fore, fr, flesh=[((fore[0][0], fore[0][1], fore[0][2] - .05), (.066 * k_, .095 * k_, .130 * k_), 0)])
    A.sculpt(fld, .0062 / fast, int((9000 if kid else 12000) * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.94, look=66, up=4, iris=(.17, .09, .045), rim=(.04, .025, .02), lid=Mat((.42, .24, .13), .6, grain=0., wash=.3), pupil=.74, gap=58, roll=4)
    lash(B, A, ex, 66, .020)
    wide = 1.05 if variant != "rendier" else 1.22
    hooves(B, A, hind, hr[-1] * wide, "hoof", split=True, voxel=.0040, rgb=(.13, .105, .095), top=(.26, .20, .16))
    hooves(B, A, fore, fr[-1] * wide, "nail", split=True, voxel=.0040, rgb=(.13, .105, .095), top=(.26, .20, .16))
    if variant in ("bok", "rendier"):                                                                           # five points on each side, warm brown with light tips
        def bony(P, N, o):
            d = np.linalg.norm(P - np.float32(H.world(0, -.02, .10)), axis=1)
            o["rgb"][:] = lin((.46, .32, .21))
            o["rgb"] *= (1 + .30 * NOISE.fbm(P * F((60, 60, 14)), 3))[:, None]
            mixc(o, (.93, .86, .72), .85 * ramp(d, .34, .62))
            o["rough"][:] = .62
        horny = Mat((1, 1, 1), .6, detail=bony, grain=.02, wash=.5, bump=lambda P: F(.0022) * NOISE.fbm(P * F((80, 80, 16)), 2))
        hs = geo.Field()
        for q in (1, -1):
            w = lambda x, s, z, q=q: H.world(q * x, s, z)  # noqa: E731
            hs.ell(w(.040, .005, .098), (.022, .022, .016), horny)
            hs.tube([w(.040, .005, .090), w(.075, -.050, .200), w(.150, -.130, .330), w(.215, -.140, .470), w(.205, -.085, .600), w(.165, -.040, .690)], [.0185, .0175, .0155, .0140, .0110, .0050], horny, k=.004)
            hs.tube([w(.052, -.010, .128), w(.070, .070, .165), w(.080, .125, .235)], [.0130, .0105, .0045], horny, k=.006)
            hs.tube([w(.120, -.098, .275), w(.150, -.020, .330), w(.165, .035, .410)], [.0125, .0100, .0045], horny, k=.006)
            hs.tube([w(.212, -.142, .450), w(.265, -.090, .540), w(.285, -.050, .630)], [.0115, .0090, .0042], horny, k=.006)
            hs.tube([w(.208, -.095, .580), w(.230, -.060, .660), w(.232, -.040, .720)], [.0095, .0075, .0040], horny, k=.005)
            if deer:                                                                               # further up and out, and a fork over its nose
                hs.tube([w(.165, -.040, .690), w(.160, .040, .800), w(.120, .120, .880)], [.0120, .0100, .0045], horny, k=.010)
                hs.tube([w(.160, .035, .795), w(.200, .060, .880), w(.215, .085, .940)], [.0095, .0075, .0040], horny, k=.006)
                hs.tube([w(.205, -.085, .600), w(.250, -.160, .690), w(.262, -.190, .790)], [.0110, .0085, .0042], horny, k=.006)
                hs.tube([w(.046, .000, .125), w(.036, .070, .162), w(.028, .125, .200), w(.022, .160, .250)], [.0135, .0130, .0110, .0050], horny, k=.006)
                hs.tube([w(.031, .105, .185), w(.024, .160, .188), w(.020, .205, .212)], [.0110, .0085, .0042], horny, k=.008)
        B.hard(A, hs, "head", .0050, 1500 if not deer else 2300)
    seat, _ = T.rim(T.place(.05, 1.08), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, tip, -.035)]
    B.info["gape"] = M.gape

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        head = ramp(s, -.05, .04) * (H(P) < .06)
        low = 1 - ramp(P[:, 2], .60, .82)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.60)
        G[:, 0] = s_ * .10
        G = G * (1 - low)[:, None] + np.array([0, .15, -1.], F) * low[:, None]
        G = G * (1 - head)[:, None] + (np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None]).astype(F) * head[:, None]
        eb = ears(B, P)
        G = G * (1 - eb)[:, None] + (H.u[None] * .6 - H.f[None] * .3 + np.stack([s_ * .8, np.zeros(len(P)), np.zeros(len(P))], 1)).astype(F) * eb[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        ruff = ramp(-N[:, 1], .1, .6) * ramp(P[:, 2], 1.02, 1.12) * (1 - head) * (P[:, 1] < -.25) * (0 if kid else 1)
        L = (.018 if kid else .014 if not deer else .024) + (.034 if not deer else .070) * ruff
        L = L * (1 - low) + .0055 * low
        L = L * (1 - head) + .0060 * head
        end = T.y.max()
        L += .040 * ramp(P[:, 1], end - .14, end - .05) * (P[:, 2] > .90)
        L = L * (1 - eb) + (.0045 + .008 * ramp(N @ H.f.astype(F), .4, .8)) * eb
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.15, ex[3] * 1.7)
        L = L * (1 - ramp(s, tip - .024, tip - .010) * ramp(z, -.036, -.026))
        L = L * (1 - np.exp(-(M.above(P) / F(.006)) ** 2) * ramp(s, .09, .12) * .97)
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .22
    A.how = dict(shell=((5200, 10), (2400, 6), (900, 3)), lock=700 if not kid else 260, lock_kw=dict(wide=(.0028, .0070), least=.024, long_=(1.0, 1.6)), fine=11., deep=.78)
    return A, B


LOOKS = [((0, 0, 1.05), 5.4, 55, 7), ((0, -.75, 1.75), 2.4, 28, 3), ((0, 0, 1.0), 5.4, 145, 14), ((0, 0, 1.05), 5.2, 88, 3)]
LOOKS_BOK = LOOKS
LOOKS_HINDE = LOOKS
LOOKS_RENDIER = LOOKS
LOOKS_KALF = [((0, 0, .52), 2.9, 55, 7), ((0, -.33, .92), 1.1, 28, 3), ((0, 0, .5), 2.9, 145, 14), ((0, 0, .52), 2.9, 88, 3)]
