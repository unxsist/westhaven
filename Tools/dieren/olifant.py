"""The elephant: three metres high, ears like sails, a trunk that finds everything, and a cloth of honour on its back. 1.36 m to the unit."""
from dierkit import *  # noqa: F401,F403

S = 1.36
SLURF = [(0, -1.255, 1.490), (0, -1.370, 1.240), (0, -1.410, .980), (0, -1.395, .720), (0, -1.375, .480), (0, -1.400, .270)]
SLURFR = [.168, .136, .112, .094, .080, .070]


def make(size=2048, fast=1.0, variant=None):
    T = Trunk([(1.10, .72, .018, .018, .018), (1.095, .92, .020, .020, .020), (1.07, 1.16, .026, .026, .026), (1.02, 1.36, .045, .045, .050), (.94, 1.46, .130, .110, .170), (.80, 1.47, .285, .270, .370), (.52, 1.46, .420, .400, .510), (.16, 1.43, .470, .420, .560),
               (-.20, 1.45, .455, .425, .540), (-.50, 1.52, .385, .390, .450), (-.72, 1.59, .310, .320, .360), (-.88, 1.63, .275, .280, .310)], smooth=5)
    B = Dier("olifant", S, T, size)
    H = B.head = Head((0, -.86, 1.66), [(-.16, .22, .22, -.20), (-.03, .305, .340, -.270), (.10, .325, .380, -.310), (.22, .290, .320, -.330), (.32, .220, .180, -.310), (.40, .150, .040, -.270), (.45, .080, -.050, -.215)], pitch=-6, sq=2.15)
    B.headin = (-.12, .08)
    M = B.mouth = Mouth(H, (.12, -.215), [(-.1, -.200), (.10, -.215), (.20, -.250), (.30, -.262), (.42, -.255), (.50, -.25)], gape=14, lip=.010)
    B.spine([("hips", (.58, 1.46)), ("tail1", (1.02, 1.36)), ("tail2", (1.095, .92))], [("back", (.16, 1.43)), ("chest", (-.28, 1.47)), ("neck1", (-.66, 1.57))], H.at)
    B.bone("jaw", "head", M.joint)
    ex = (.262, .215, .052, .0410)
    B.sight(*ex[:3])
    for e, q in SIDES:
        B.bone(f"ear_{e}", "head", (q * .285, -.880, 1.74))
    up = "head"
    for i, p in enumerate(SLURF[:-1]):
        B.bone(f"trunk{i + 1}", up, p)
        up = f"trunk{i + 1}"
    hind, fore = [(.240, .58, 1.26), (.272, .50, .76), (.262, .62, .30), (.262, .60, .075)], [(.250, -.42, 1.26), (.282, -.36, .76), (.270, -.42, .28), (.270, -.43, .075)]
    hr, fr, foot = [.255, .190, .150, .160], [.220, .175, .148, .160], .168
    B.limb(["thigh", "shin", "foot"], "hips", hind, hr, reach=.08, tau=.026)
    B.limb(["arm", "fore", "hand"], "chest", fore, fr, reach=.07, tau=.024)
    B.info["soles"] = {"hind": (hind[3][0], hind[3][1], 0.), "fore": (fore[3][0], fore[3][1], 0.)}
    GREY, LIGHT, DARK, PINK, IVORY = (.545, .520, .520), (.690, .650, .635), (.330, .310, .320), (.800, .600, .560), (.965, .925, .800)
    LV = np.array(SLURF, F)

    def onslurf(P):
        """0 to 1 down the trunk, and how far from its middle."""
        best, at = np.full(len(P), 9., F), np.zeros(len(P), F)
        for i in range(len(LV) - 1):
            a, b = LV[i], LV[i + 1] - LV[i]
            h = np.clip((P - a) @ b / (b @ b), 0, 1)
            d = np.linalg.norm(P - a - h[:, None] * b, axis=1)
            k = d < best
            best[k], at[k] = d[k], (i + h[k]) / (len(LV) - 1)
        return at, best

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(2.6) + 8, 3)
        lg = B.legs(P)
        o["rgb"][:] = lin(GREY)
        mixc(o, LIGHT, .55 * ramp(-h + .3 * w, .3, .9) * (1 - lg) + .30 * ramp(w, .0, .45))
        mixc(o, DARK, .45 * ramp(.42 - P[:, 2] + .08 * w, .0, .35) + .25 * ramp(h + .3 * w, .6, 1.))
        s, z = H.local(P)
        a, d = onslurf(P)
        tr = (1 - ramp(d, .17, .22)) * ramp(-P[:, 1], 1.08, 1.20)
        fr_ = ramp(NOISE.fbm(P * F(34) + 2, 3), -.15, .50)
        mixc(o, PINK, .55 * np.maximum(tr * (1 - ramp(a, .0, .55)) * .7, ramp(s, .20, .34) * (H(P) < .05) * .8) * (.35 + .65 * fr_))                 # freckles of pink on the trunk and the face
        for q in (1, -1):
            e = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, DARK, .75 * (1 - ramp(e, ex[3] * 1.15, ex[3] * 2.1)))
    wr = CELLS

    def bump(P):
        """Deep folds: a net of them everywhere, rings on the trunk."""
        c, _ = wr(P * F((1 / .034, 1 / .052, 1 / .024)) + F(.45) * NOISE.fbm(P * F(9), 2)[:, None])
        out = F(.0024) * np.minimum(c * 2.4, 1) ** F(.6)
        c, _ = wr(P * F(1 / .012))
        fold = np.abs(np.sin(P[:, 2] * F(34) + F(2.6) * NOISE.fbm(P * F((3, 3, 1.5)) + 4, 2)))
        out += F(.0034) * np.minimum(fold * F(2.2), 1) * B.legs(P)                                  # slack folds round its legs, as if its trousers are too long
        out += F(.0007) * np.minimum(c * 2.2, 1) ** F(.6)
        a, d = onslurf(P)
        k = (1 - ramp(d, .17, .20)) * ramp(-P[:, 1], 1.10, 1.22)
        out = out * (1 - k * .7) + k * F(.0075) * np.abs(np.sin(a * F(88) + .8 * NOISE(P * F(6)))) ** F(.7)
        return out

    def det(P, N, o):
        tt, h = place(B, P)
        colour(P, N, o, tt, h)
        c, _ = wr(P * F((1 / .034, 1 / .052, 1 / .024)) + F(.45) * NOISE.fbm(P * F(9), 2)[:, None])
        o["rgb"] *= (.90 + .10 * np.minimum(c * 3, 1))[:, None]
        o["rough"][:] = .74 + .06 * NOISE(P * F(12))
    skin = mouthy(B, Mat((1, 1, 1), .74, detail=det, bump=bump, grain=.02, wash=1.), inner=(.84, .48, .46), deep=(.42, .14, .16))
    wild = variant == "olifantwild"                                                                # one of the herd: without a cloth
    A = asset.Asset("dier_olifantwild" if wild else "dier_olifant", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.ell((0, .945, 1.455), (.150, .125, .150), skin, k=.06)                                       # where its tail begins the line of the back turns sharply: filled, else a crack shows there
    fld.add(M, *M.box(), skin, k=.12)
    for q in (1, -1):
        fld.ell(H.world(q * .175, .06, -.09), (.125, .17, .17), skin, k=.09)
        fld.ell(H.world(q * .120, .08, .270), (.150, .17, .120), skin, k=.09)                      # the two domes of its forehead
        fld.ell(H.world(q * .225, .195, .114), (.058, .080, .034), skin, k=.04)
        fld.ell(H.world(q * .125, .300, -.190), (.075, .085, .080), skin, k=.05)                   # where the tusks come out
        fld.ell((q * .200, -.44, 1.30), (.17, .23, .30), skin, k=.12)
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .97), e - .05, e + .05, skin, k=.012, cut=True)
    fld.tube([H.world(0, .24, .02)] + SLURF, [.185] + SLURFR, skin, k=.075, tag="slurf")
    tip = np.array(SLURF[-1])
    fld.ell(tip + v(0, -.055, .012), (.030, .034, .020), skin, k=.03)                              # the finger at its end
    for q in (1, -1):
        fld.cap(tip + v(q * .024, .004, -.09), tip + v(q * .020, -.004, .03), .019, .012, skin, k=.008, cut=True)
    column(fld, skin, hind, hr, foot, bulge=((.250, .54, 1.12), (.190, .27, .33), -8), k=.07)
    column(fld, skin, fore, fr, foot * .98, k=.07)
    names = [f"trunk{i + 1}" for i in range(5)]

    def wslurf(P):
        W = B.weights(P)
        Q = np.asarray(P, F)
        a, d = onslurf(Q)
        s, _ = H.local(Q)
        k = (1 - ramp(d, .19, .25)) * ramp(-Q[:, 1], 1.10, 1.26) * ramp(np.maximum(a * 5, (s - .36) * 6), .0, .55)
        W = W * (1 - k)[:, None]
        u = a * 5
        cum = np.ones(len(Q))
        for i, n in enumerate(names):
            nx = ramp(u, i + 1 - .32, i + 1 + .32) if i < 4 else np.zeros(len(Q))
            W[:, B.C.i[n]] += k * (cum - nx)
            cum = nx
        return W
    A.sculpt(fld, .0118 / fast, int(26000 * fast), weights=wslurf, keep=.03)
    B.eyes(A, *ex, look=60, up=2, disc=.86, iris=(.40, .23, .10), rim=(.10, .05, .03), lid=skin, pupil=.58, gap=50, roll=14)
    lash(B, A, ex, 66, .040, n=11)
    # the ears: sails that hang from their front edge
    for e, q in SIDES:
        a0 = np.array([q * .285, -.880, 1.74])
        ef = geo.Field()
        out_ = unit(v(q * .74, .62, -.05))                                                         # away from the head, a little back
        dn = unit(v(q * .10, .06, -1.))
        dn = unit(dn - out_ * (dn @ out_))
        nn = np.cross(out_, dn)

        def sail(P, a0=np.float32(a0), out_=np.float32(out_), dn=np.float32(dn), nn=np.float32(nn)):
            p = P - a0
            x, y, z = p @ out_, p @ dn, p @ nn
            c, r = np.interp(y, [-.26, -.1, .1, .3, .5, .66], [.20, .25, .27, .24, .18, .13]).astype(F), np.interp(y, [-.27, -.2, -.05, .15, .35, .52, .66, .70], [.02, .19, .29, .32, .27, .19, .08, .01]).astype(F)
            d = np.maximum(np.abs(x - c) - r, np.maximum(-y - F(.26), y - F(.69))) * F(.75)
            wave = F(.030) * np.sin(x * F(9) + y * F(5)) * ramp(x, .05, .4) + F(.10) * x * x
            return smax(np.abs(z - wave) - F(.014) - F(.010) * ramp(-x, -.10, .02), d, .018)
        lo, hi = a0 - .75, a0 + .75

        def earc(P, N, o, nn=np.float32(nn), a0=np.float32(a0), out_=np.float32(out_)):
            det(P, N, o)
            x = (P - a0) @ out_
            front = ramp(np.abs(N @ nn), .3, .8) * (N[:, 1] < 0)
            fr_ = ramp(NOISE.fbm(P * F(16) + 5, 3), -.10, .25)
            mixc(o, PINK, (.30 + .55 * fr_) * ramp(x, .16, .46) * (.45 + .55 * front))
        ef.add(sail, lo, hi, Mat((1, 1, 1), .74, detail=earc, bump=lambda P: F(.0026) * NOISE.fbm(P * F(16), 3), grain=.02, wash=.9))
        A.sculpt(ef, .0105 / fast, int(3000 * fast), weights=lambda P, e=e, a0=a0, out_=out_: (lambda k: B.C.one(P, f"ear_{e}") * k[:, None] + B.C.one(P, "head") * (1 - k)[:, None])(ramp((np.asarray(P) - a0) @ out_, .0, .12)), keep=.02)
    # tusks, short and round at the end; nails; the tuft of its tail
    hs = geo.Field()
    for q in (1, -1):
        p0 = H.world(q * .128, .325, -.215)
        a = np.linspace(0, 1, 9)                                                                    # one bow: down, forwards and up again
        hs.tube([p0 + v(q * .055 * math.sin(2.2 * k), -.345 * k, -.30 * k + .235 * k * k) for k in a], [.046 - .010 * k - .018 * k ** 3 for k in a], horn(IVORY, (.93, .86, .70), v(0, -.9, -.3), p0, .34, rough=.30))
    B.hard(A, hs, "head", .0075, 900)
    for limb, w, b in ((hind, foot, "foot"), (fore, foot * .98, "hand")):
        for e, q in SIDES:
            f, h = np.array(limb[-1]) * (q, 1, 0), geo.Field()
            for i in range(4):
                g = (i - 1.5) * .42
                d = v(math.sin(g), -math.cos(g), 0)
                c = f + d * (w * 1.13, w * 1.36, 0) + v(0, -w * .16, w * .20)
                h.add(lambda P, c=c, g=g: np.maximum(geo.ellipsoid(P, c, (w * .24, w * .13, w * .26), R=geo.rz(math.degrees(g))), .004 - P[:, 2]), c - w * .4, c + w * .4, horn((.80, .74, .66), (.60, .54, .48), (0, 0, -1), c + v(0, 0, w * .2), w * .4))
            B.hard(A, h, f"{b}_{e}", .0075, 420)
    # the cloth of honour: deep red, golden border, stars and tassels
    GOLD, RED, BLUE = (1., .76, .22), (.74, .10, .16), (.14, .22, .52)

    def grand(P, N, o):
        y = P[:, 1]
        d = P[:, 2] - 1.000                                                                        # counted from the lower border, so that no star is cut off
        o["rgb"][:] = lin(RED)
        b = np.minimum(np.minimum(y + .335, .400 - y), P[:, 2] - 1.000)                            # how far from the edge
        mixc(o, BLUE, ramp(.150 - b, -.004, .004))
        mixc(o, GOLD, ramp(.034 - b, -.003, .003))
        mixc(o, GOLD, ramp(.012 - np.abs(b - .150), -.003, .003))
        # little stars in the blue, big ones in the red
        for cell, rr, k in ((.085, .30, ramp(.140 - b, .0, .004) * ramp(b, .040, .044)), (.200, .34, ramp(b, .175, .18))):
            u, w_ = (y - .0325) / cell + (.5 if cell > .1 else 0.) * 0, (d - (.150 if cell > .1 else .034)) / cell
            du, dw = u - np.floor(u) - .5, w_ - np.floor(w_) - .5
            r = np.hypot(du, dw)
            an = np.arctan2(dw, du)
            star = rr * (.72 + .28 * np.cos(an * 5))
            mixc(o, GOLD, k * ramp(star - r, -.02, .02))
        o["rgb"] *= (1 + .10 * np.sin(y * F(420)) * np.sin(P[:, 2] * F(420)))[:, None]
        gold = np.clip(o["rgb"][:, 1] / np.maximum(o["rgb"][:, 0], 1e-4), 0, 1)
        o["rough"][:] = .78 - .30 * ramp(gold, .4, .55)
    if not wild:
        blanket(B, A, -.340, .405, .990, None, Mat((1, 1, 1), .8, detail=grand, grain=.02, wash=.9, bump=lambda P: F(.0010) * np.sin(P[:, 1] * F(420)) * np.sin(P[:, 2] * F(420))), thick=.016, lift=.022, voxel=.0125, tris=3600)
    if not wild:
        fringe(B, A, -.325, .390, .990, .024, [GOLD, (1., .86, .45)], n=20, long=.085, r=.011)
    seat, _ = T.rim(T.place(-.40, 1.49), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat + v(0, 0, .02)]
    B.info["mouth"] = [round(float(q) * S, 4) for q in tip + v(0, -.02, -.05)]
    B.info["gape"] = M.gape
    # hair: a tuft on its tail, a few on its crown
    end = T.point(0)
    dye = tuple(end + v(0, 0, .02))
    import sys as _s
    _s.path.insert(0, os.path.join(os.path.dirname(HERE), "farm"))
    ring = [(.012 * math.cos(a), end[1] + .012 * math.sin(a), end[2] + .03 - .01 * (i % 3)) for i, a in enumerate(np.linspace(0, 6.28, 9))]
    tufts(A, B, [(ring, [(math.cos(a), math.sin(a), .1) for a in np.linspace(0, 6.28, 9)], [(.12 * math.cos(a), .12 * math.sin(a), -1.) for a in np.linspace(0, 6.28, 9)], .20, .012, "tail2", 40, dye, dict(seed=4, droop=.2))])
    A.how = dict()
    return A, B


LOOKS = [((0, -.35, 1.45), 12.5, 55, 6), ((0, -1.5, 2.1), 6.2, 25, 3), ((0, 0, 1.45), 12.5, 145, 16), ((0, -.3, 1.45), 12.0, 88, 3)]
BOY = (1.9, -2.2, 0)
