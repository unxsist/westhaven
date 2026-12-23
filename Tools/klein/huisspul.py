"""What stands and lies in his house for a boy of eight centimetres, besides the course: golden buttons, threads of wool, yo-yos, a pan of spaghetti with a slide,
half a walnut to sail in, a straw hat that is an island in the swimming pool. Metres; what is one piece with the house is made on its own place in the house."""
import math, sys
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "house"))
from kit import Mesh, lin, shade, mix
from plekken import LIJNEN, WOL, JOJO, SPAGHETTI, PAN, HOED
TAU = math.tau; GOLD, INK, WHITE = "#f2b632", "#22252b", "#ffffff"


def ring(k, c, r, t, mat, col, n=28, m=10, z=0.):
    k.tube([(c[0] + r * math.cos(a), c[1] + r * math.sin(a), c[2] + z) for a in np.linspace(0, TAU, n + 1)[:-1]], t, mat, col, m, closed=True)


def knoop():
    """A golden button, seven centimetres across, upright round z: it turns where it lies."""
    k = Mesh("KleinKnoop"); t = Mesh("t")
    # lying round z first: rim, hollow, four holes with a cross of red thread
    prof = [(.0, -.0045), (.026, -.0045), (.032, -.003), (.035, .0), (.034, .0035), (.030, .0052), (.026, .0044), (.022, .0024), (.0, .0020)]
    t.lathe(prof, "Metal", GOLD, 44, crease=40)
    for i in range(20):
        a = i * TAU / 20; t.ball(.0305 * math.cos(a), .0305 * math.sin(a), .0050, .0016, mat="Metal", col="#ffe08a", n=10, m=6)
    for s in (-1, 1):
        for q in (-1, 1): t.lathe([(.0036, .0026), (.0044, .0034), (.0044, .0022)], "Metal", "#ffe08a", 16, x=s * .0085, y=q * .0085); t.ball(s * .0085, q * .0085, .0021, .0036, .0036, .0008, "Satin", "#5a3510", 14, 6)
    for q in (-1, 1): t.tube([(-.0085, q * -.0085, .0022), (-.004, q * -.004, .0060), (.004, q * .004, .0060), (.0085, q * .0085, .0022)], .0019, "Fabric", "#e3261f", 8, smooth=4)
    t2 = Mesh("u"); t2.lathe([(0, -.0046), (.0, -.0045), (.026, -.0045)], "Metal", GOLD, 44)
    M = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float); k.stack.append((M, np.zeros(3), 1.)); k.add(t); k.stack.pop(); return k


def draad(k, p, kleur, r=.0062):
    """A thread of wool: three strands twisted round each other along a line of points."""
    P = np.array(p, float); L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]; n = max(12, int(L[-1] / .022)); s = np.linspace(0, L[-1], n); Q = np.stack([np.interp(s, L, P[:, i]) for i in range(3)], 1)
    T = np.gradient(Q, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]; A = np.cross(T, (0, 0, 1.)); bad = np.linalg.norm(A, axis=1) < .1; A[bad] = (1, 0, 0); A /= np.linalg.norm(A, axis=1)[:, None]; B = np.cross(A, T)
    for i in range(3):
        a = s / .036 * TAU + i * TAU / 3; k.tube([tuple(v) for v in Q + (A * np.cos(a)[:, None] + B * np.sin(a)[:, None]) * r * .55], r * .62, "Fabric", (kleur, shade(kleur, 1.14), shade(kleur, .86))[i], 6)


def pluis(k, c, r, kleur, seed=0):
    """A pompom of wool."""
    g = np.random.default_rng(seed)
    for i in range(150):
        z = 1 - 2 * (i + .5) / 150; a = i * 2.39996; d = np.array((math.sqrt(1 - z * z) * math.cos(a), math.sqrt(1 - z * z) * math.sin(a), z)); e = np.array(c) + d * r * g.uniform(.86, 1.08)
        k.tube([tuple(np.array(c) + d * r * .35), tuple(e)], r * .085, "Fabric", shade(kleur, g.uniform(.85, 1.15)), 5, r1=r * .06)


KLEUR = {"wol-kast": "#e8452c", "wol-plank": "#2f8fe0", "wol-hal": "#8a4fd0"}


def draden(boven):
    def maak():
        k = Mesh("KleinDraden" + ("Boven" if boven else "Hal"))
        for naam, soort, _, p in LIJNEN:
            if soort == SPAGHETTI or (min(q[2] for q in p) > 4.9) != boven: continue
            if soort == WOL:
                c = KLEUR[naam]; draad(k, p, c); pluis(k, p[0], .030, c, 1); pluis(k, p[-1], .036, mix(c, WHITE, .35), 2)
                a, b = np.array(p[0]), np.array(p[1]); d = (b - a) / np.linalg.norm(b - a); h = a + d * .055      # a paper clip to hold on to
                k.tube([tuple(h + np.array(q)) for q in ((0, 0, .008), (0, .012, -.004), (0, .012, -.040), (0, -.012, -.040), (0, -.012, -.010), (0, .006, -.008), (0, .006, -.030))], .0022, "Chrome", WHITE, 8, smooth=4)
            else:
                k.tube([p[0], p[1], p[2]], .0022, "Fabric", "#fff3da", 6); k.ball(*p[1], .012, .012, .012, "Gloss", "#e8452c", 14, 8); ring(k, (p[0][0], p[0][1], p[0][2] - .02), .0001 + .0, .0001, "Plain", INK, 3, 3) if False else None
        return k
    return maak


def jojo():
    """The yo-yo at the end of its string: round y, the string comes in at the top (origin), his hands hold the axle."""
    k = Mesh("KleinJojo"); t = Mesh("t"); R = .034
    for s in (-1, 1):
        pr = [(0, .0035), (R * .90, .0045), (R, .0070), (R * .98, .0125), (R * .80, .0165), (R * .55, .0170), (R * .50, .0155), (0, .0150)]
        q = Mesh("q"); q.lathe(pr, "Gloss", "#ffc629", 40, crease=45); q.lathe([(R * .82, .0168), (R * .70, .0174), (R * .58, .0174)], "Gloss", "#e3261f", 40)
        star = [(math.sin(i * math.pi / 5) * (.0135 if i % 2 == 0 else .006), math.cos(i * math.pi / 5) * (.0135 if i % 2 == 0 else .006)) for i in range(10)]
        with q.at(0, 0, .0152, 0, math.pi / 2): q.plate(star, .0014, "Gloss", "#2f8fe0")
        M = np.array([[1, 0, 0], [0, 0, s], [0, -s, 0]], float); k.stack.append((M, np.array((0, 0, -R)), 1.)); k.add(q); k.stack.pop()
    k.tube([(0, -.030, -R), (0, .030, -R)], .0035, "Wood", "#c89a63", 10); [k.ball(0, s * .031, -R, .0055, mat="Gloss", col="#e3261f", n=12, m=8) for s in (-1, 1)]; return k


def pot():
    """The pan itself, on its place: what the map has to know."""
    x, y, z = PAN; k = Mesh("KleinPan")
    k.lathe([(0, .004), (.112, .004), (.124, .012), (.128, .030), (.128, .150), (.134, .156), (.134, .162), (.125, .162), (.122, .150), (.122, .030), (0, .020)], "Gloss", "#e8452c", 56, x=x, y=y, z=z, crease=40)
    k.lathe([(.1285, .052), (.1292, .056), (.1292, .064), (.1285, .068)], "Gloss", "#fff3da", 56, x=x, y=y, z=z)
    for s in (-1, 1): k.tube([(x + s * .0, y + s * .126, z + .118), (x + .030, y + s * .158, z + .122), (x - .030, y + s * .158, z + .122), (x, y + s * .126, z + .118)][0:1] + [(x + .034, y + s * .124, z + .118), (x + .030, y + s * .158, z + .122), (x - .030, y + s * .158, z + .122), (x - .034, y + s * .124, z + .118)], .0065, "Satin", INK, 10, smooth=5)
    # the heap in it, as one soft hill
    k.lathe([(.121, .132), (.090, .150), (.050, .163), (0, .168)], "Satin", "#f0cf7e", 40, x=x, y=y, z=z); return k


def pan():
    k = pot(); k.name = "KleinPan"; x, y, z = PAN; g = np.random.default_rng(7)
    for i in range(70):                                                       # strings on top of the heap
        a, b, r0 = g.uniform(0, TAU), g.uniform(1.2, 3.6), g.uniform(.02, .108); pts = []
        for t in np.linspace(0, 1, 9):
            r = r0 + .016 * math.sin(t * 5 + i); w = a + b * t; h = .168 - .036 * (r / .121) ** 1.6 + .004 + .004 * math.sin(t * 9 + i); pts.append((x + r * math.cos(w), y + r * math.sin(w), z + h))
        k.tube(pts, .0030, "Satin", shade("#f3d489", g.uniform(.94, 1.06)), 6, smooth=3)
    for i, (a, r) in enumerate(((2.2, .06), (3.9, .075), (.6, .07), (5.3, .055))): bal(k, x + r * math.cos(a), y + r * math.sin(a), z + .178, .021, i)
    k.lathe([(.036, .172), (.02, .181), (0, .183)], "Gloss", "#d8301c", 26, x=x, y=y, z=z)
    # the slide: a gutter of strings from the edge of the pan down to the floor, where they curl
    p = np.array(next(l[3] for l in LIJNEN if l[1] == SPAGHETTI)); L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; s = np.linspace(0, L[-1], 64); Q = np.stack([np.interp(s, L, p[:, i]) for i in range(3)], 1)
    for _ in range(3): Q[1:-1] = .25 * Q[:-2] + .5 * Q[1:-1] + .25 * Q[2:]
    T = np.gradient(Q, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]; A = np.cross((0, 0, 1.), T); A /= np.linalg.norm(A, axis=1)[:, None]; B = np.cross(T, A)
    n = 15
    for i in range(n):
        u = (i / (n - 1) - .5) * 2.3; o = .043 * np.sin(u) ; h = .043 * (1 - np.cos(u)) - .010; f = np.array([math.sin(j * .5 + i * 1.7) * .0016 for j in range(64)]); end = Q[-1] + T[-1] * (.03 + .05 * g.random()); pts = Q + A * (o + f)[:, None] + B * (h + f * .5)[:, None]
        w = g.uniform(-1.6, 1.6); krul = [tuple(pts[-1] + np.array((T[-1][0] * q * math.cos(w * q * 6) - T[-1][1] * q * math.sin(w * q * 6), T[-1][0] * q * math.sin(w * q * 6) + T[-1][1] * q * math.cos(w * q * 6), 0)) + np.array((0, 0, -min(.018, q * .3)))) for q in np.linspace(.02, .16, 7)]
        k.tube([tuple(v) for v in pts] + krul, .0034, "Satin", shade("#f3d489", g.uniform(.93, 1.07)), 6)
    e = Q[-1]
    for i in range(9): a = i * 2.4; bal(k, e[0] - .12 + .075 * math.cos(a) * (1 + i * .10), e[1] + .10 + .075 * math.sin(a) * (1 + i * .10), .0215, .021 + .003 * (i % 3), i)
    return k


def bal(k, x, y, z, r, seed=0):
    """A meat ball with sauce."""
    k.ball(x, y, z, r, mat="Satin", col=shade("#8b4a2b", 1 + .08 * (seed % 3 - 1)), n=20, m=12); k.ball(x, y, z + r * .22, r * .93, r * .93, r * .84, "Gloss", "#d8301c", 18, 10)


def notendop():
    """Half a walnut, seventeen centimetres long: x ahead, the water at z 0, the thwart where he sits at z .012."""
    k = Mesh("KleinNotendop"); n, m = 34, 11; L, W, H = .088, .060, .052; c0, c1 = lin("#a8713c"), lin("#7b4c22")
    for binnen in (0, 1):
        P = np.zeros((n + 1, m, 3)); N = np.zeros_like(P); C = np.zeros_like(P)
        for i in range(n + 1):
            a = i * TAU / n
            for j in range(m):
                q = j / (m - 1) * math.pi / 2; bob = 1 + (.022 * math.sin(a * 9 + 3 * math.sin(q * 5)) * math.sin(q * 2) + .015 * math.sin(a * 17 + q * 11) * math.sin(q * 2)) * (1 if not binnen else .3); krimp = 1. if not binnen else .90
                punt = 1 + .10 * max(0., math.cos(a)) ** 6
                P[i, j] = (L * krimp * bob * punt * math.cos(a) * math.sin(q), W * krimp * bob * math.sin(a) * math.sin(q), .026 - H * (krimp if binnen else 1.) * bob * math.cos(q) + (.010 * math.cos(a) ** 4 * math.sin(q) ** 3)); N[i, j] = (math.cos(a) * math.sin(q) / L, math.sin(a) * math.sin(q) / W, -math.cos(q) / H); C[i, j] = mix(tuple(c0), tuple(c1), .5 + .5 * math.sin(a * 9 + 3 * math.sin(q * 5))) if False else np.array(c0) * (.72 + .28 * math.sin(a * 9 + 3 * math.sin(q * 5)) ** 2)
        N /= np.linalg.norm(N, axis=2)[..., None]
        if binnen: k.grid(P[::-1], -N[::-1], P[::-1][..., :2], "Wood", np.broadcast_to(lin("#d9ab6d"), P.shape))
        else: k.grid(P, N, P[..., :2], "Wood", C); rand = P[:-1, -1]
    k.tube([tuple(v * np.array((.95, .95, 1)) + np.array((0, 0, .0005))) for v in rand], .0042, "Wood", "#c08a4f", 8, closed=True)
    k.box(-.034, -.010, -.052, .052, .004, .010, "Wood", "#e3bd85", .0015); k.box(.026, .036, -.046, .046, .004, .009, "Wood", "#e3bd85", .0015)
    # a match for a mast, a red leaf for a sail, a flag of paper on top
    k.box(.0285, .0335, -.0025, .0025, -.012, .176, "Wood", "#f0d9a8", .0006); k.ball(.031, 0, .181, .0062, .0062, .0085, "Satin", "#c4281c", 14, 10)
    ax = np.linspace(-1, 1, 15); az = np.linspace(0, 1, 17); breed = lambda t: .066 * (math.sin(math.pi * min(1., .10 + t * .93)) ** .75) * (1 + .16 * abs(math.sin(t * math.pi * 3.5)))
    for kant in (1, -1):
        P = np.array([[(.030 + .026 * (1 - q * q) * math.sin(math.pi * (.12 + .8 * t)) + kant * .0007, q * breed(t), .040 + .122 * t + .010 * (1 - q * q)) for t in az] for q in ax]); N = np.array([[(kant, q * .7 * kant, .1 * kant) for t in az] for q in ax]); N = N / np.linalg.norm(N, axis=2)[..., None]
        C = np.array([[np.array(lin("#e0482a")) * (1 - .35 * t) + np.array(lin("#ffb52e")) * .35 * (1 - abs(q)) * (1 - t) for t in az] for q in ax]); k.grid(P if kant > 0 else P[::-1], N if kant > 0 else N[::-1], np.array([[(q * .06, t * .12) for t in az] for q in ax]) if kant > 0 else np.array([[(q * .06, t * .12) for t in az] for q in ax])[::-1], "Fabric", C if kant > 0 else C[::-1])
    nerf = lambda q, t: (.0318 + .026 * (1 - q * q) * math.sin(math.pi * (.12 + .8 * t)), q * breed(t), .040 + .122 * t + .010 * (1 - q * q))
    k.tube([nerf(0, t) for t in np.linspace(0, .98, 12)], .0013, "Wood", "#8a2a16", 6)
    for t in (.15, .33, .51, .68):
        for s in (-1, 1): k.tube([nerf(s * q, min(.98, t + .20 * q)) for q in np.linspace(0, .86, 6)], .0008, "Wood", "#8a2a16", 5)
    k.tube([(-.082, 0, .030), (-.082, 0, .004), (-.100, 0, -.018)], .0022, "Wood", "#e3bd85", 8); k.box(-.106, -.088, -.0012, .0012, -.040, -.010, "Wood", "#c08a4f", .0005)      # rudder
    return k


def strohoed(vast=False):
    """A straw hat that floats in the swimming pool: an island with a paper parasol for a palm tree. On its own place in the house."""
    x, y, z = HOED; k = Mesh("KleinStrohoed"); g = np.random.default_rng(3); C = "#e6c878"
    prof = [(.262, .020), (.270, .026), (.262, .031), (.200, .024), (.150, .026), (.118, .036), (.110, .070), (.104, .104), (.092, .116), (.050, .120), (0, .121)]
    k.lathe([(.0, -.02), (.20, -.01), (.262, .020)], "Fabric", shade(C, .7), 56, x=x, y=y, z=z)
    if vast: k.lathe(prof, "Fabric", C, 40, x=x, y=y, z=z); return k
    # plaited: one long coil of straw
    P = np.array(prof[1:]); L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]; turns = 34; n = turns * 40; pts = []
    for i in range(n + 1):
        s = L[-1] * (i / n); r, h = np.interp(s, L, P[:, 0]), np.interp(s, L, P[:, 1]); a = i / 40 * TAU; pts.append((x + r * math.cos(a), y + r * math.sin(a), z + h + .0012 * math.sin(a * 14)))
    for i in range(0, n, 240): k.tube(pts[i:i + 241], .0066, "Fabric", shade(C, .92 + .16 * g.random()), 6, caps=False)
    k.lathe([(.1195, .037), (.1215, .040), (.1165, .064), (.1130, .066)], "Fabric", "#e3387f", 56, x=x, y=y, z=z)
    for s in (-1, 1): k.tube([(x - .118, y, z + .052), (x - .150, y + s * .030, z + .070), (x - .160, y + s * .055, z + .046), (x - .125, y + s * .012, z + .050)], .007, "Fabric", "#e3387f", 8, smooth=5)
    # the paper parasol out of an ice cream
    px, py = x + .165, y + .05; k.rod((px, py, z + .015), (px + .02, py, z + .300), .0030, "Wood", "#e9d3a0", 8); n = 12
    for i in range(n):
        a, b = i * TAU / n, (i + 1) * TAU / n; top = np.array((px + .0205, py, z + .302)); q = lambda w, r, h: np.array((px + .0205 + r * math.cos(w), py + r * math.sin(w), z + .302 - h)); P = np.array([[top * (1 - t) + q(w, .118, .058) * t + np.array((0, 0, .010 * math.sin(t * math.pi) * (1 if w != (a + b) / 2 else .4))) for t in np.linspace(0, 1, 5)] for w in (a, (a + b) / 2, b)])
        c = ("#ff7a2a", "#ffe08a", "#2fb5c8")[i % 3]; N = np.broadcast_to((0, 0, 1.), P.shape); k.grid(P, N, P[..., :2], "Fabric", c); k.grid(P[::-1] - (0, 0, .0006), -N, P[..., :2], "Fabric", shade(c, .8)); k.rod(tuple(top - (0, 0, .004)), tuple(q(a, .116, .060)), .0011, "Wood", "#c89a63", 5)
    k.ball(px + .0205, py, z + .306, .006, mat="Gloss", col="#e3261f", n=12, m=8)
    return k


ALL = dict(Knoop=knoop, DradenBoven=draden(True), DradenHal=draden(False), Jojo=jojo, Pan=pan, Notendop=notendop, Strohoed=strohoed)
VAST = (pot, lambda: strohoed(True))      # for the map
