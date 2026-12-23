"""The pterosaur: 2.5 m to the unit, wings six metres wide, spread as it is made. The game beats and folds them."""
from kit import *  # noqa: F401,F403

S = 2.5
Z = 1.0


def make(size=2048, fast=1.0):
    T = Trunk([(.40, .985, .010, .010, .010), (.30, .985, .036, .034, .036), (.14, .990, .078, .070, .078), (-.03, 1.000, .104, .092, .106), (-.18, 1.018, .100, .090, .100), (-.29, 1.050, .066, .064, .070), (-.37, 1.095, .049, .049, .053), (-.44, 1.140, .046, .046, .048), (-.52, 1.165, .047, .046, .050)])
    B = Beast("ptero", S, T, size)
    H = B.head = Head((0, -.485, 1.160), [(-.06, .040, .040, -.040), (.00, .066, .066, -.060), (.07, .074, .078, -.070), (.14, .058, .062, -.064), (.24, .038, .038, -.050), (.38, .024, .020, -.036), (.52, .014, .006, -.024), (.58, .006, -.006, -.014)], pitch=-10, sq=2.2)
    B.headin = (-.04, .03)
    M = B.mouth = Mouth(H, (.090, -.030), [(-.1, -.004), (.06, -.010), (.12, -.026), (.22, -.018), (.40, -.012), (.60, -.012)], gape=14, lip=.005)
    B.spine([("body", (.02, .998)), ("tail1", (.24, .988))], [("chest", (-.16, 1.015)), ("neck1", (-.30, 1.055)), ("neck2", (-.40, 1.115))], H.at)
    B.bone("jaw", "head", M.joint)
    wing = [(.082, -.170, 1.045), (.300, -.040, 1.045), (.470, -.215, 1.045), (.860, -.125, 1.045), (1.220, .120, 1.045)]
    names = ["arm", "fore", "hand", "tip"]
    for e, q in SIDES:
        up = "chest"
        for n, a in zip(names, wing):
            B.bone(f"{n}_{e}", up, np.array(a) * (q, 1, 1))
            up = f"{n}_{e}"
    leg = [(.050, .160, .965), (.085, .330, .950), (.090, .470, .935)]
    B.limb(["thigh", "foot"], "body", leg, [.036, .022, .018], reach=.03, tau=.012)
    WHITE, TOP, RED, BLUE, SUN = (.98, .95, .88), (.38, .46, .62), (.94, .30, .16), (.13, .32, .56), (1., .72, .22)
    ix = B.C.i

    def armw(P, soft=.05):
        """The bones of the wing, by how far out."""
        x = np.abs(P[:, 0])
        W = np.zeros((len(P), len(B.C.names)))
        c = [ramp(x, .055, .125), ramp(x, .300 - soft, .300 + soft), ramp(x, .470 - soft, .470 + soft), ramp(x, .860 - soft, .860 + soft)]
        base = ramp(P[:, 1], .02, .14)
        W[:, ix["body"]] = (1 - c[0]) * base
        W[:, ix["chest"]] = (1 - c[0]) * (1 - base)
        for e, q in SIDES:
            m = (P[:, 0] * q > 0)
            for k, n in enumerate(names):
                W[:, ix[f"{n}_{e}"]] = (c[k] - (c[k + 1] if k < 3 else 0)) * m
        return W

    def colour(P, N, o, t, h):
        w = NOISE.fbm(P * F(6) + 4, 3)
        o["rgb"][:] = lin(WHITE)
        mixc(o, TOP, ramp(h + .2 * w, -.05, .35))
        mixc(o, BLUE, .8 * ramp(np.sin(P[:, 1] * F(42) + 2 * w), .2, .6) * ramp(h, .1, .5) * (P[:, 1] > -.3))
        s, z = H.local(P)
        f = ramp(s, -.03, .04)
        mixc(o, SUN, f)
        mixc(o, RED, f * ramp(z + .02 * w, .012, .045) * (1 - ramp(s, .30, .55)))
        mixc(o, WHITE, f * ramp(-z + .01 * w, .012, .04))
        mixc(o, BLUE, .9 * ramp(s, .44, .56))
        eye = np.sqrt((s - .075) ** 2 + (z - .018) ** 2)
        mixc(o, (1., .95, .75), .92 * f * (1 - ramp(eye, .030, .040)) * (np.abs(P[:, 0]) > .03))
    skin = mouthy(B, hide(B, colour, size=.016, fine=.008, depth=.0010, wrinkle=.0012, groove=.22, rough=.7))
    A = asset.Asset("dino_ptero", B.C, size)
    ex = (.058, .075, .018, .0245)
    B.eyes(A, *ex, look=62, up=2, iris=(.98, .62, .10), lid=skin, pupil=.60, gap=50)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.03)
    socket(fld, B, skin, *ex, look=62, brow=(.018, .032, .008), browat=(-.010, 0, .028), ringr=.0045)
    for q in (1, -1):
        L = [np.array(p) * (q, 1, 1) for p in leg]
        fld.cap(L[0], L[1], .036, .020, skin, k=.03)
        fld.cap(L[1], L[2], .019, .013, skin, k=.012)
        for a in (-.3, 0, .3):
            d = np.array([math.sin(a) * .5, math.cos(a), -.10])
            fld.cap(L[2], L[2] + d * .055, .010, .006, skin, k=.006)
    A.sculpt(fld, .0050 / fast, int(11000 * fast), weights=B.weights, keep=.05)
    # the arm: strong at the shoulder, thin along the finger, three little fingers at the wrist
    for e, q in SIDES:
        W = [np.array(p) * (q, 1, 1) for p in wing]
        af = geo.Field()

        def armc(P, N, o):
            o["rgb"][:] = lin(TOP)
            mixc(o, SUN, ramp(np.abs(P[:, 0]), .44, .60))
            o["rgb"] *= (1 + .12 * NOISE.fbm(P * F(30), 2))[:, None]
        m = Mat((1, 1, 1), .66, detail=armc, bump=lambda P: F(.0008) * NOISE.fbm(P * F(50), 2))
        af.cap(W[0] + (-q * .03, .02, -.01), W[1], .050, .030, m)
        af.cap(W[1], W[2], .030, .024, m, k=.02)
        af.tube([W[2], W[3], (W[3] + W[4]) / 2 + (q * .03, -.03, 0), W[4]], [.022, .015, .010, .005], m, k=.012)
        for a in (-.35, 0., .35):
            d = np.array([q * math.sin(a), -math.cos(a), -.30])
            af.cap(W[2], W[2] + d * .062, .012, .008, m, k=.006)
            af.cap(W[2] + d * .062, W[2] + d * .080 + (0, 0, -.010), .008, .004, horn((.3, .25, .22), (.15, .12, .1), d, W[2] + d * .06, .03), k=.0)
        A.sculpt(af, .0046, 1700, weights=armw, keep=0.)
    # the wing itself: thin skin between the arm, the finger, his side and his knee
    span = np.array([.030, .080, .140, .200, .260, .300, .340, .390, .440, .475, .540, .620, .700, .780, .860, .940, 1.02, 1.10, 1.17, 1.215])
    lead = np.interp(span, [.03, .082, .30, .47, .86, .97, 1.06, 1.15, 1.22], [-.165, -.170, -.040, -.215, -.125, -.075, -.018, .055, .118])
    trail = np.interp(span, [.03, .09, .16, .26, .40, .56, .72, .88, 1.02, 1.12, 1.18, 1.22], [.40, .455, .40, .305, .235, .195, .175, .165, .165, .170, .165, .135])
    up = [0., .10, .28, .50, .74, .92, 1.]
    thick = .0042

    def web(P, N, o):
        x, y = np.abs(P[:, 0]), P[:, 1]
        le, tr = np.interp(x, span, lead), np.interp(x, span, trail)
        c = np.clip((y - le) / np.maximum(tr - le, .01), 0, 1)
        w = NOISE.fbm(P * F(5) + 2, 3)
        o["rgb"][:] = lin((.98, .66, .30))
        mixc(o, RED, ramp(x + .10 * w, .50, 1.10) * .85)
        mixc(o, (.60, .22, .20), ramp(c + .10 * w, .72, 1.0) * .75)
        mixc(o, (1., .88, .58), ramp(-(c - .12), -.18, .0) * .6)
        # round spots, as on a butterfly
        for px, pc, r in ((.42, .62, .060), (.62, .60, .052), (.80, .58, .044), (.96, .56, .034)):
            d = np.hypot(x - px, (c - pc) * np.interp(px, span, trail - lead))
            mixc(o, BLUE, 1 - ramp(d, r - .008, r + .004))
            mixc(o, SUN, 1 - ramp(d, r * .55 - .006, r * .55 + .004))
        fib = np.sin(x * F(210) + c * F(8) + 3 * w)
        o["rgb"] *= (1 - .10 * ramp(fib, .3, .9))[:, None]
        o["rough"][:] = .60
    vane = Mat((1, 1, 1), .60, detail=web, grain=.02, wash=.3, bump=lambda P: F(.0006) * np.sin(np.abs(P[:, 0]) * F(210) + 3 * NOISE.fbm(P * F(5) + 2, 3)))
    for e, q in SIDES:
        sheets = []
        for side in (1, -1):
            sheets.append(np.stack([np.stack([np.full(len(up), q * x), le + (tr - le) * np.array(up), Z + .045 + side * thick * (1 - .7 * np.array(up)) + .030 * np.sin(np.pi * np.array(up)) * min(1., x / .3)], 1) for x, le, tr in zip(span, lead, trail)]))
        n, m = len(span), len(up)
        V = np.concatenate([s.reshape(-1, 3) for s in sheets])
        idx = np.arange(n * m).reshape(n, m)
        top = np.stack([idx[:-1, :-1].ravel(), idx[1:, :-1].ravel(), idx[1:, 1:].ravel(), idx[:-1, 1:].ravel()], 1)
        rim = [(idx[i, 0], idx[i + 1, 0]) for i in range(n - 1)] + [(idx[n - 1, j], idx[n - 1, j + 1]) for j in range(m - 1)] + [(idx[i + 1, m - 1], idx[i, m - 1]) for i in range(n - 1)]
        rimq = np.array([(b, a, a + n * m, b + n * m) for a, b in rim])
        Q = np.concatenate([top, top[:, ::-1] + n * m, rimq])
        g = np.cross(V[top[20, 1]] - V[top[20, 0]], V[top[20, 2]] - V[top[20, 0]])
        if g[2] < 0:
            Q = Q[:, ::-1]
        # the skin along his side goes with his body and his leg
        W = armw(V.astype(F), .06)
        c = np.tile(np.array(up), n * 2)
        x = np.abs(V[:, 0])
        k = ramp(.30 - x, .0, .20) * ramp(c, .25, .95)
        lg = ramp(c, .75, 1.) * ramp(.16 - x, .0, .07)
        W = W * (1 - k)[:, None]
        W[:, ix["body"]] += k * (1 - lg * .8)
        W[:, ix[f"thigh_{e}"]] += k * lg * .8
        A.skin(V, Q, W / W.sum(1, keepdims=True), vane, density=.85)
    # the crest and the beak
    cr = geo.Field()

    def crest(P):
        s, z = H.local(P)
        u = np.clip((F(.06) - s) / F(.44), 0, 1)
        mid = F(.050) + F(.60) * (F(.06) - s) * F(.62)
        hh = np.interp(u, [0, .15, .5, .85, 1.], [.030, .060, .055, .026, .004]).astype(F)
        return smax(np.maximum(np.abs(z - mid) - hh, np.maximum(s - F(.075), F(-.385) - s)) * F(.8), np.abs(P[:, 0]) - F(.013) * (1 - F(.6) * u), .010)

    def crc(P, N, o):
        s, z = H.local(P)
        o["rgb"][:] = lin(RED)
        mixc(o, SUN, ramp(np.sin(s * F(46) + 1.2 * NOISE(P * F(8))), .1, .5) * ramp(-s, .0, .08))
        mixc(o, BLUE, ramp(-s, .27, .33))
        o["rgb"] *= (1 + .10 * NOISE.fbm(P * F(40), 2))[:, None]
    c = np.array([H.world(0, s, z) for s, z in ((.08, .0), (-.39, .30), (-.39, .0), (.08, .12))])
    cr.add(crest, c.min(0) - .03, c.max(0) + .03, Mat((1, 1, 1), .5, detail=crc, bump=lambda P: F(.0008) * NOISE.fbm(P * F(50), 2)))
    B.hard(A, cr, "head", .0042, 520, keep=.02)
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, .40, -.02)]
    B.info["gape"] = M.gape
    return A, B


LOOKS = [((0, 0, 2.5), 9.5, 50, 30), ((0, -1.2, 2.8), 4.2, 40, 6), ((0, 0, 2.5), 9, 170, 40), ((0, 0, 2.5), 9, 15, -12)]
BOY = (2.0, -1.8, 1.2)
