"""The penguin: a gentleman in a tailcoat with a golden collar, that comes up to his chest. Variant kuiken: the young one, a ball of grey down with a white face.
Both have the same joints. 1 unit is S metres."""
from dierkit import *  # noqa: F401,F403

S = .92


def make(size=2048, fast=1.0, variant=None):
    kid = variant == "kuiken"
    fat = 1.10 if kid else 1.
    rows = [(.265, .050, .012, .010, .010), (.215, .080, .050, .022, .026), (.130, .140, .125, .065, .085), (.062, .225, .188, .112, .150), (.030, .340, .212, .130, .182), (.022, .470, .205, .130, .180),
            (.018, .590, .172, .118, .150), (.012, .690, .128, .098, .112), (.004, .765, .100, .086, .090), (-.006, .830, .094, .084, .087), (-.010, .885, .096, .086, .082), (-.012, .925, .080, .070, .062)]
    T = Trunk([(y, z, a * fat, u * fat, d * fat) for y, z, a, u, d in rows], smooth=5)
    B = Dier("pinguin", S, T, size)
    H = B.head = Head((0, -.012, .885), [(-.095, .066, .066, -.070), (-.045, .096, .094, -.088), (.010, .103, .098, -.090), (.055, .086, .076, -.074), (.085, .058, .044, -.052), (.105, .034, .022, -.036), (.140, .021, .011, -.028), (.185, .014, .003, -.023), (.215, .008, -.008, -.021), (.228, .003, -.014, -.020)], pitch=4, sq=2.1)
    B.headin = (-.05, .04)
    J, line = (.070, -.020), [(-.1, -.014), (.070, -.018), (.110, -.011), (.160, -.012), (.24, -.018)]
    M = B.mouth = Mouth(H, J, line, gape=16, lip=.004)
    B.spine([("hips", (.050, .270)), ("tail1", (.175, .110))], [("back", (.028, .390)), ("chest", (.020, .530)), ("neck1", (.008, .730))], H.at)
    B.bone("jaw", "head", M.joint)
    ex = (.0800, .040, .026, .0170)
    B.sight(*ex[:3])
    hind = [(.092, .040, .200), (.102, .010, .135), (.102, .035, .062), (.102, -.015, .026), (.102, -.090, .010)]
    B.limb(["thigh", "shin", "shank", "toes"], "hips", hind, [.070, .058, .034, .030, .024], reach=.035, tau=.012)
    B.info["soles"] = {"hind": (.102, -.020, 0.)}
    arm = [(.178 * fat, .030, .640), (.262 * fat, .040, .475), (.292 * fat, .055, .335), (.285 * fat, .065, .235)]
    for e, q in SIDES:
        up = "chest"
        for n, a in zip(("arm", "fore", "hand"), arm):
            B.bone(f"{n}_{e}", up, np.array(a) * (q, 1, 1))
            up = f"{n}_{e}"
    BLACK, SLATE, WHITE, GOLD, YOLK = (.060, .064, .080), (.175, .200, .245), (.975, .970, .945), (1.00, .66, .13), (.99, .86, .48)
    DOWN, FACE, CAP = (.50, .50, .515), (.95, .94, .92), (.110, .105, .115)
    ORANGE = (.96, .45, .12)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(6.) + 4, 3)
        s, z = H.local(P)
        head = ramp(s, -.115, -.07) * (H(P) < .05) * ramp(P[:, 2], .76, .81)
        beak = ramp(s, .094, .108) * head
        front = -N[:, 1]
        up = P[:, 2]
        if kid:
            o["rgb"][:] = lin(DOWN)
            mixc(o, (.70, .69, .69), .55 * ramp(front + .3 * w, .1, .9))
            mixc(o, CAP, head * .97)
            mask = head * (1 - ramp(np.hypot((s - .030) / .072, (z + .006) / .070) + .10 * w, .86, 1.05)) * ramp(np.abs(P[:, 0]), .012, .026)
            mixc(o, FACE, mask)
        else:
            o["rgb"][:] = lin(BLACK)
            mixc(o, SLATE, .75 * ramp(-front + .35 * w, -.1, .7) * (1 - head) * ramp(up, .10, .2))
            # the white front, with a wavy edge, up to the collar
            edge = np.abs(P[:, 0]) - np.interp(up, [.05, .20, .45, .62, .72, .80], [.12, .165, .170, .140, .100, .055]).astype(F)
            shirt = (1 - ramp(edge + .018 * w, -.004, .010)) * (P[:, 1] < .030) * ramp(front, -.30, .05)
            mixc(o, WHITE, shirt * (1 - head))
            mixc(o, YOLK, .85 * shirt * ramp(up + .02 * w, .56, .72) * (1 - head))
            # the golden drop behind its cheek, running down into the collar
            for q in (1, -1):
                c = H.local(P)
                d = np.hypot((c[0] + .036) / .038, (c[1] + .010 + (c[0] + .036) * .5) / .060)
                mixc(o, GOLD, (1 - ramp(d + .10 * w, .72, 1.02)) * (P[:, 0] * q > .02))
            mixc(o, GOLD, .9 * shirt * ramp(up, .69, .74) * (1 - ramp(up, .785, .815)))
        mixc(o, (.10, .09, .10), beak)
        mixc(o, ORANGE, beak * ramp(-M.above(P), -.001, .004) * ramp(s, .100, .118) * (1 - ramp(s, .19, .215)) * (.35 if kid else 1))
        for q in (1, -1):
            d = np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1)
            mixc(o, (.05, .045, .05), .95 * (1 - ramp(d, ex[3] * 1.05, ex[3] * 1.35)))
        lg = B.legs(P) * (1 - ramp(up, .085, .105))
        mixc(o, (.16, .14, .15) if not kid else (.20, .18, .19), lg)
        o["rgb"] *= (1 + .05 * NOISE.fbm(P * F(30), 2))[:, None]
        o["rough"][:] = .52
        o["rough"] = np.where(beak > .5, .30, o["rough"]).astype(F)

    def feathers(P):
        """So short and close that it is a smooth coat, with a fine grain from top to bottom."""
        return F(.00050) * NOISE.fbm(P * F((105, 105, 26)), 3)
    skin = mouthy(B, Mat((1, 1, 1), .55, detail=colour, bump=feathers, grain=.02, wash=.5), inner=(.88, .48, .44), deep=(.40, .14, .15))
    A = asset.Asset("dier_kuiken" if kid else "dier_pinguin", B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.04)
    for q in (1, -1):
        fld.ell((q * .085, .020, .190), (.095, .110, .110), skin, k=.05)                           # its trousers
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .95), e - .03, e + .03, skin, k=.005, cut=True)
        for a, b, ra, rb in ((hind[1], hind[2], .050, .034), (hind[2], hind[3], .034, .030)):
            fld.cap(np.array(a) * (q, 1, 1), np.array(b) * (q, 1, 1), ra, rb, skin, k=.02)
        # the foot: three toes with skin between them
        f = np.array((q * .102, -.02, 0.))
        for i in (-1, 0, 1):
            fld.cap(f + (0, .030, .020), f + (i * .044, -.098 + .016 * abs(i), .014), .024, .017, skin, k=.018)
        fld.ell(f + (0, -.035, .010), (.056, .064, .012), skin, k=.014)
    A.sculpt(fld, .0052 / fast, int(9000 * fast), weights=B.weights, keep=.03)
    B.eyes(A, *ex, disc=.95, look=74, up=3, iris=(.30, .16, .08), rim=(.03, .02, .02), lid=Mat((.09, .085, .09) if not kid else (.75, .74, .73), .6, grain=0., wash=.2), pupil=.72, gap=66, roll=2)
    # flippers: flat, a little hollow, dark outside and pale inside
    for e, q in SIDES:
        L = [np.array(p) * (q, 1, 1) for p in arm]
        pts = np.array(L)

        def flip(P, L=L):
            best, w_, th = np.full(len(P), 9., F), np.zeros(len(P), F), np.zeros(len(P), F)
            Wd, Th = (.044, .058, .050, .012), (.030, .017, .012, .006)
            for i in range(3):
                a, b = L[i].astype(F), (L[i + 1] - L[i]).astype(F)
                h = np.clip((P - a) @ b / (b @ b), 0, 1)
                r = P - a - h[:, None] * b
                n = np.cross(b, np.float32((0, 1, 0)))
                n = n / np.linalg.norm(n)
                y, x, t = r[:, 1], r @ n, r @ (b / np.linalg.norm(b))
                wd, tt = Wd[i] + h * (Wd[i + 1] - Wd[i]), Th[i] + h * (Th[i + 1] - Th[i])
                d = (np.sqrt((y / wd) ** 2 + (x / tt) ** 2 + (t / wd) ** 2) - 1) * tt * .8
                g = np.clip(.5 + .5 * (d - best) / F(.030), 0, 1)
                best = d * (1 - g) + best * g - F(.030) * g * (1 - g)
            return best.astype(F)

        def paint_(P, N, o, q=q):
            out = N[:, 0] * q
            o["rgb"][:] = lin(DOWN if kid else BLACK)
            if not kid:
                mixc(o, SLATE, .6 * ramp(out, .0, .8))
                mixc(o, WHITE, .92 * ramp(-out, .15, .5))
            o["rough"][:] = .55
        ff = geo.Field()
        ff.add(flip, pts.min(0) - .07, pts.max(0) + .07, Mat((1, 1, 1), .55, detail=paint_, bump=feathers, grain=.02, wash=.4))
        names = [f"{n}_{e}" for n in ("arm", "fore", "hand")]

        def w(P, L=L, names=names):
            P = np.asarray(P, float)
            z = P[:, 2]
            k1, k2 = ramp(L[1][2] - z, -.05, .05), ramp(L[2][2] - z, -.05, .05)
            W = np.zeros((len(P), len(B.C.names)))
            W[:, B.C.i[names[0]]], W[:, B.C.i[names[1]]], W[:, B.C.i[names[2]]] = 1 - k1, k1 * (1 - k2), k1 * k2
            return W
        A.sculpt(ff, .0042 / fast, int(1300 * fast), weights=w, keep=0.)
    # its tail: a few stiff pens
    tl = geo.Field()
    for i in range(5):
        a = (i - 2) * .16
        c = np.array((.030 * (i - 2) * .6, .205, .092))
        d = unit(v(math.sin(a), 1., -.52))
        tl.tube([c, c + d * .06, c + d * .115], [.016, .013, .005], Mat(DOWN if kid else BLACK, .6, grain=.05), k=.006)
    B.hard(A, tl, "tail1", .0045, 420)
    seat, _ = T.rim(T.place(.02, .55), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .21, -.018)]
    B.info["gape"] = M.gape
    if not kid:
        return A, B

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s, z = H.local(P)
        head = ramp(s, -.115, -.07) * (H(P) < .05) * ramp(P[:, 2], .76, .81)
        G = np.zeros_like(P)
        G[:] = (0, .15, -1.)
        G = G * (1 - head)[:, None] + (-H.f[None] + H.u[None] * -.2).astype(F) * head[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = .040 * ramp(P[:, 2], .085, .14)
        L = L * (1 - head) + .013 * head * (1 - ramp(s, .072, .092))
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.15, ex[3] * 1.8)
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.light = .35
    A.how = dict(shell=((4200, 14), (2000, 8), (800, 4)), lock=0, fine=11., deep=.74)
    return A, B


LOOKS = [((0, .02, .48), 3.0, 40, 6), ((0, -.06, .80), 1.1, 28, 4), ((0, .02, .46), 3.0, 140, 12), ((0, .02, .47), 3.0, 88, 3)]
LOOKS_KUIKEN = LOOKS
