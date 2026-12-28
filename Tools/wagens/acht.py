"""The ride of the island of blocks: a car of blocks, and the robot of five metres that it folds out into. One body of eighteen stiff pieces (Source/Eiland/IslandBlokRobot.cpp says where each of them is); here each
piece is made round its own joint, in the frame of the robot that stands straight: x ahead, y to its right, z up. The car is the same pieces, put where they are when it is folded up.
Every face is a sheet of little squares, sixteen to a metre, as the blocks of the island are painted."""
import random
from basis import *
from acht_stand import AUTO, RECHT, LOOP, ZWAAI

POSES = {"recht": RECHT, "auto": AUTO, "loop": LOOP, "zwaai": ZWAAI}
PX = 1 / 16
WIT, GEEL, DGEEL, ROOD, DROOD, GRIJS, LICHT, DONKER, ZWART, HOUT = "#ffffff", "#ffc62e", "#e59a12", "#e4483a", "#b32d2a", "#9aa4b0", "#ccd3da", "#454d59", "#23272e", "#c98f55"


def mat3(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


# ---------------------------------------------------------------- a block with painted faces
FACES = {"voor": (0, 1), "achter": (0, -1), "rechts": (1, 1), "links": (1, -1), "boven": (2, 1), "onder": (2, -1)}


def doos(p, x0, x1, y0, y1, z0, z1, col=WIT, bevel=.03, mat="paint", art=None, ruw=.08, zonder=(), rand=.10):
    """A block. art(face, i, j, nu, nv): the colour of one little square or nothing; i runs ahead or to the right, j up (or to the right on top). rand: how much lighter its upper edge is, and darker its lower."""
    lo, hi = np.array([min(x0, x1), min(y0, y1), min(z0, z1)]), np.array([max(x0, x1), max(y0, y1), max(z0, z1)])
    b = min(bevel, (hi - lo).min() * .3)
    base = rgb(col)[:3]
    r = random.Random(round(1000 * float(lo.sum() + 7 * hi.sum() + 3.1 * hi[2])))
    P, T, N, C = [], [], [], []

    def quad(q, n, c):
        k = len(P)
        P.extend(q)
        T.extend([(k, k + 1, k + 2), (k, k + 2, k + 3)])
        N.extend([[n] * 3] * 2)
        C.extend([[*np.clip(c, 0, 1), 1.]] * 2)

    for naam, (a, s) in FACES.items():
        if naam in zonder:
            continue
        u, v = [(1, 2), (0, 2), (0, 1)][a]
        nu, nv = (max(1, int(round((hi[k] - lo[k] - 2 * b) / PX))) for k in (u, v))
        us, vs = np.linspace(lo[u] + b, hi[u] - b, nu + 1), np.linspace(lo[v] + b, hi[v] - b, nv + 1)
        n = np.zeros(3)
        n[a] = s
        for i in range(nu):
            for j in range(nv):
                c = art(naam, i, j, nu, nv) if art else None
                c = base if c is None else np.asarray(rgb(c)[:3] if isinstance(c, str) else c, float) if not isinstance(c, (int, float)) else base * c
                k = 1 + r.uniform(-ruw, ruw)
                if a != 2 and nv > 4:
                    k += rand if j == nv - 1 else -rand if j == 0 else 0
                q = np.zeros((4, 3))
                q[:, a] = hi[a] if s > 0 else lo[a]
                q[:, u], q[:, v] = (us[i], us[i + 1], us[i + 1], us[i]), (vs[j], vs[j], vs[j + 1], vs[j + 1])
                if np.dot(np.cross(q[1] - q[0], q[2] - q[0]), n) < 0:
                    q = q[::-1]
                quad(q, n, np.asarray(c) * k)
    # Its edges and corners, broken off a little: they catch the light.
    for a in range(3):
        u, v = [(1, 2), (0, 2), (0, 1)][a]
        for su in (-1, 1):
            for sv in (-1, 1):
                q = np.zeros((4, 3))
                q[:, a] = lo[a] + b, hi[a] - b, hi[a] - b, lo[a] + b
                eu, ev = hi[u] if su > 0 else lo[u], hi[v] if sv > 0 else lo[v]
                q[:, u], q[:, v] = (eu, eu, eu - su * b, eu - su * b), (ev - sv * b, ev - sv * b, ev, ev)
                n = np.zeros(3)
                n[u], n[v] = su, sv
                if np.dot(np.cross(q[1] - q[0], q[2] - q[0]), n) < 0:
                    q = q[::-1]
                quad(q, n / 2 ** .5, base * 1.10)
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                s3 = np.array([sx, sy, sz])
                e = np.where(s3 > 0, hi, lo)
                q = [e - s3 * b * np.array(m) for m in ((0, 1, 1), (1, 0, 1), (1, 1, 0))]
                n = s3 / 3 ** .5
                if np.dot(np.cross(q[1] - q[0], q[2] - q[0]), n) < 0:
                    q = q[::-1]
                k = len(P)
                P.extend(q)
                T.append((k, k + 1, k + 2))
                N.append([n] * 3)
                C.append([*np.clip(base * 1.10, 0, 1), 1.])
    p.add(mat, np.array(P), np.array(T), np.array(N), None, np.array(C))
    return p


def rooster(face, om=2, licht=LICHT, diep=ZWART, marge=2):
    """Slits: dark with light bars, for a grille or a vent, on one face."""
    def art(f_, i, j, nu, nv):
        if f_ != face or i < marge or j < marge or i >= nu - marge or j >= nv - marge:
            return None
        return licht if (j - marge) % om == 0 else diep
    return art


def naad(*lijnen, col=.72, also=None):
    """Seams between plates: (face, "i" or "j", where from 0 to 1)."""
    def art(f_, i, j, nu, nv):
        if also:
            c = also(f_, i, j, nu, nv)
            if c is not None:
                return c
        for face, w, at in lijnen:
            if face == f_ and (i if w == "i" else j) == int(at * (nu if w == "i" else nv)):
                return col
        return None
    return art


def gevaar(face, a=GEEL, b=ZWART, rijen=None):
    """Slanting stripes along the lower edge."""
    def art(f_, i, j, nu, nv):
        if f_ != face or (rijen and j >= rijen):
            return None
        return a if (i + j) // 2 % 2 else b
    return art


STER = ("...#...", "...#...", "#######", ".#####.", "..###..", ".##.##.", ".#...#.")[::-1]


def oog(p, x, y, z, w=.40, h=.36, deep=.12, pupil=0):
    """An eye of blocks that shines: a frame, a light square, a dark pupil with a spark in it."""
    doos(p, x - deep, x, y - w / 2, y + w / 2, z - h / 2, z + h / 2, DONKER, .025)
    p.box(x - .01, x + .022, y - w / 2 + .045, y + w / 2 - .045, z - h / 2 + .045, z + h / 2 - .045, "signal", sign("#fff4c4", "head"), .008)
    p.box(x + .01, x + .036, y - .06 + pupil, y + .06 + pupil, z - .10, z + .08, "rubber", "#15171a", .004)
    p.box(x + .03, x + .043, y - .045 + pupil, y - .005 + pupil, z + .025, z + .065, "glow", WIT, .002)


def as_(p, a, b, r=.13, col=ZWART):
    """A joint: a thick round pin with lighter caps."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = (b - a) / np.linalg.norm(b - a)
    p.cyl(a, b, r, "rubber", col, 20)
    p.cyl(a - d * .012, a + d * .03, r * .62, "steel", LICHT, 16)
    p.cyl(b - d * .03, b + d * .012, r * .62, "steel", LICHT, 16)


def wiel(q):
    """A fat wheel with blocks for a tread, and a square cap of blocks. Outside +y."""
    tyre(q, .575, .36, .33, "slick", "#262a30", 40)
    k = 16
    for i in range(k):
        t = 2 * PI * i / k
        c, d = math.cos(t), math.sin(t)
        for s in (-1, 1):
            o = Part()
            o.box(-.075, .075, *sorted((s * .015, s * .178)), .545, .600, "rubber", "#30353c" if i % 2 else "#1f2227", .012)
            t2 = t + (PI / k if s > 0 else 0)
            c, d = math.cos(t2), math.sin(t2)
            q.put(o, ((0, 0, 0),), R=np.array([[-d, 0, c], [0, 1., 0], [c, 0, d]]) @ np.diag([1., 1., 1.]))
    rim(q, .335, .34, "solid", GEEL, DGEEL, 32, "gloss", mat2="steel")
    doos(q, -.17, .17, .10, .185, -.17, .17, ROOD, .02, art=lambda f_, i, j, nu, nv: WIT if f_ == "rechts" and 1 <= i < nu - 1 and 1 <= j < nv - 1 and (i in (1, nu - 2)) == (j in (1, nv - 2)) and i in (1, 2, 3) and j in (1, 2, 3) and i == j == 2 else None)
    for i in range(4):
        a = PI / 4 + PI / 2 * i
        q.box(.235 * math.cos(a) - .03, .235 * math.cos(a) + .03, .135, .165, .235 * math.sin(a) - .03, .235 * math.sin(a) + .03, "rubber", ZWART, .006)
    return q


# ---------------------------------------------------------------- the pieces. V: what wears the paint of the garage; D: all the rest; G: glass
def bekken(V, D, G):
    doos(D, -.40, .40, -.74, .74, -.26, .28, DONKER, .04, art=naad(("achter", "j", .5), ("voor", "j", .5)))
    doos(D, .38, .47, -.22, .22, -.17, .19, GEEL, .025)                    # its belt
    doos(D, .45, .50, -.11, .11, -.08, .10, ROOD, .015)
    for s in (-1, 1):
        as_(D, (0, s * .70, -.20), (0, s * .86, -.20), .17)
        doos(D, -.46, -.36, s * .16, s * .62, -.18, .18, LICHT, .02, art=rooster("achter", 2, GRIJS, ZWART, 1))


def borst(V, D, G):
    def rug(f_, i, j, nu, nv):
        # What is its back is the bonnet of the car: a white stripe down the middle, seams, and dark slits up there between the wheels.
        if f_ != "achter":
            return None
        return .74 if j in (int(nv * .33),) and abs(i - nu / 2 + .5) > 3 else None
    doos(V, -.50, .53, -.79, .79, .02, 1.33, WIT, .045, art=naad(("links", "j", .30), ("rechts", "j", .30), ("links", "i", .5), ("rechts", "i", .5), also=rug))
    for s in (-1, 1):
        doos(D, -.545, -.49, s * .09, s * .23, .06, 1.29, WIT, .015)      # two stripes over the bonnet
        doos(D, -.55, -.49, s * .36, s * .70, .10, .36, GRIJS, .018, art=rooster("achter", 2, GRIJS, ZWART, 1))
        doos(D, -.05, .30, s * .77, s * .84, .95, 1.27, GEEL, .025)       # the sockets of its shoulders
        as_(D, (0, s * .74, 1.05), (0, s * .90, 1.05), .16)
        doos(D, .50, .56, s * .46, s * .74, 1.02, 1.24, LICHT, .02, art=rooster("voor", 2, LICHT, DONKER, 1))
    doos(D, -.30, .42, -.44, .44, 1.31, 1.40, DONKER, .02)                   # its neck
    doos(D, -.36, .42, -.62, .62, -.07, .05, ZWART, .02)                     # and its waist
    for s in (-1, 1):
        D.pipe([(-.28, s * .34, -.05), (-.34, s * .34, .06)], .05, "steel", LICHT, 10)


def neus(V, D, G):
    doos(D, -.15, .11, -.70, .70, -.36, .38, GEEL, .04, art=naad(("boven", "i", .5)))
    for s in (-1, 1):
        doos(D, .09, .150, s * .37, s * .66, -.05, .24, DONKER, .02)
        D.box(.145, .172, *sorted((s * .405, s * .625)), -.015, .205, "signal", sign("#fff2c0", "head"), .008)
        D.box(.10, .152, *sorted((s * .56, s * .69)), -.16, -.09, "signal", sign("#ff9a1c", "right" if s > 0 else "left"), .006)
    doos(D, .09, .145, -.31, .31, -.18, .27, ZWART, .02)
    for j, rij in enumerate(STER):                                          # a star of little squares: its own mark
        for i, c in enumerate(rij):
            if c == "#":
                D.box(.135, .166, (i - 3.5) * .058, (i - 2.5) * .058 - .004, -.155 + j * .058, -.101 + j * .058, "glow", "#ffe27a", .003)
    doos(D, -.10, .20, -.76, .76, -.47, -.25, DONKER, .03, art=gevaar("voor"))                          # the bumper
    doos(D, -.06, .12, -.42, .42, .36, .42, ROOD, .02)


def kop(V, D, G):
    # The cabin: always upright, he sits in it. Low walls and a roof in the paint, posts, panes all round.
    H, R0, R1 = .47, 1.10, 1.27
    laag = naad(("links", "i", .62), ("rechts", "i", .62))
    doos(V, .62, .78, -.75, .75, .03, H, WIT, .03)
    doos(V, -.78, -.64, -.75, .75, .03, H + .10, WIT, .03)
    for s in (-1, 1):
        doos(V, -.70, .70, s * .62, s * .75, .03, H, WIT, .03, art=laag)
        doos(D, -.08, .12, s * .745, s * .785, .335, .385, LICHT, .01, "steel")   # the handle of its door
        for x in (-.71, .70):
            doos(V, x - .07, x + .07, s * .61, s * .75, H - .03, R0 + .03, WIT, .02)
        doos(D, -.20, .14, s * .745, s * .86, .93, 1.21, GEEL, .03, art=lambda f_, i, j, nu, nv: ROOD if f_ in ("links", "rechts") and 1 <= i < nu - 1 and 1 <= j < nv - 1 else None)      # its ears
        G.sheet(np.array([[(x, s * .685, z) for z in (H - .01, R0 + .01)] for x in (-.645, .635)]), "glass", "#a9d8ec", two=True)
        oog(D, .87, s * .37, 1.33, pupil=-s * .035)
    doos(V, -.82, .84, -.79, .79, R0, R1, WIT, .04)
    doos(D, .80, .90, -.70, .70, 1.075, 1.135, GEEL, .02)                    # a peak over the glass
    for a, b in ((.70, .66), (-.71, -.71)):
        z0 = H + (.09 if a < 0 else -.01)
        G.sheet(np.array([[(a if z == z0 else b, y, z) for z in (z0, R0 + .01)] for y in (-.615, .615)]), "glass", "#a9d8ec", two=True)
    # It smiles.
    for i, z in zip(range(-4, 5), (.30, .235, .19, .175, .175, .175, .19, .235, .30)):
        D.box(.77, .802, i * .1 - .048, i * .1 + .048, z - .034, z + .034, "rubber", "#1c1f24", .006)
    for i in range(-2, 3):
        D.box(.775, .806, i * .1 - .044, i * .1 + .044, .213, .262, "gloss", WIT, .004)
    # The roof: a little fence, where the dog likes to be, and a feeler with a red block.
    for s in (-1, 1):
        D.pipe(cr([(.40, s * .66, R1 + .16), (-.70, s * .66, R1 + .16)], 5), .022, "steel", LICHT, 8)
        for x in (.40, -.15, -.70):
            D.cyl((x, s * .66, R1 - .02), (x, s * .66, R1 + .16), .020, "steel", LICHT, 8)
    D.pipe([(-.70, -.66, R1 + .16), (-.70, .66, R1 + .16)], .022, "steel", LICHT, 8)
    D.box(-.62, .34, -.54, .54, R1 - .01, R1 + .022, "fabric", ROOD, .008)
    D.pipe([(-.74, .60, R1 - .02), (-.80, .60, R1 + .55)], .016, "steel", ZWART, 8)
    doos(D, -.87, -.73, .53, .67, R1 + .52, R1 + .66, ROOD, .02)
    # Inside.
    doos(D, -.72, .70, -.68, .68, -.02, .06, DONKER, .02)
    doos(D, .40, .64, -.60, .60, .05, .43, ZWART, .03)
    for y, r_, a in ((-.26, .075, .6), (.26, .075, -.5)):
        gauge(D, (.395, y, .37), (-.95, 0, .31), r_, a)
    for k in range(4):
        D.box(.375, .405, -.115 + .062 * k, -.069 + .062 * k, .335, .385, "glow", (ROOD, GEEL, "#42d95a", "#3aa7ff")[k], .004)
    doos(D, -.26, .20, -.22, .22, .05, .17, ROOD, .03, "fabric")
    doos(D, -.30, -.21, -.21, .21, .16, .56, ROOD, .03, "fabric")
    doos(D, -.62, -.34, -.24, .24, .05, .30, GRIJS, .03, "fabric")
    for y in (-.42, .42):
        D.box(-.60, -.10, y - .05, y + .05, .05, .20, "wood", HOUT, .01)


def arm(s):
    def maak(V, D, G):
        doos(V, -.27, .15, -.27, .27, -.26, .26, WIT, .04, art=naad(("achter", "j", .5), ("links", "j", .5), ("rechts", "j", .5)))
        doos(D, -.285, -.25, -.12, .12, -.12, .12, GEEL, .015)
        doos(D, -.21, .10, -.17, .17, -.70, -.22, GRIJS, .03, art=naad(("achter", "i", .5), ("voor", "i", .5)))
        as_(D, (0, -.29, -.85), (0, .29, -.85), .14)
        doos(D, -.15, .06, -.14, .14, -.86, -.66, DONKER, .02)
    return maak


def onder(s):
    def maak(V, D, G):
        pijl = lambda f_, i, j, nu, nv: DGEEL if f_ == "achter" and (j + abs(i - nu // 2)) % 6 == 0 else None
        doos(D, -.28, .24, -.27, .27, -.80, .03, GEEL, .04, art=pijl)
        doos(D, -.25, .21, -.24, .24, -.90, -.76, ZWART, .02)
        doos(D, -.31, .29, -.32, .32, -1.28, -.88, DONKER, .045, art=naad(("voor", "i", .25), ("voor", "i", .5), ("voor", "i", .75), ("onder", "j", .25), ("onder", "j", .5), ("onder", "j", .75), col=.55))
        doos(D, .10, .34, -s * .42, -s * .28, -1.18, -.94, DONKER, .03)      # a thumb, on the inside
        doos(D, -.35, -.28, -.18, .18, -.70, -.14, LICHT, .02, art=rooster("achter", 3, LICHT, ZWART, 1))
    return maak


def dij(s):
    def maak(V, D, G):
        doos(D, -.34, .34, -.36, .36, -.76, .14, GRIJS, .04, art=naad(("voor", "j", .55), ("achter", "j", .55), ("links", "j", .55), ("rechts", "j", .55)))
        doos(D, -.38, -.31, -.22, .22, -.62, -.10, LICHT, .02, art=naad(("achter", "i", .5)))
        doos(D, .31, .39, -.24, .24, -.56, -.06, GEEL, .025)
        as_(D, (0, -.40, -.93), (0, .40, -.93), .19)
        doos(D, -.22, .20, -.30, .30, -.92, -.72, DONKER, .02)
    return maak


def scheen(s):
    def maak(V, D, G):
        doos(V, -.40, .42, -.42, .42, -.88, -.05, WIT, .045, art=naad(("voor", "j", .30), ("links", "j", .30), ("rechts", "j", .30), ("achter", "j", .72)))
        doos(D, .36, .50, -.27, .27, -.24, .13, GEEL, .035)                  # its knee
        for y in (-.20, .20):                                               # the pipes that blow when it runs, and behind the car
            D.pipe([(-.44, y, -.18), (-.44, y, -.80)], .075, "steel", LICHT, 14)
            D.cyl((-.44, y, -.79), (-.44, y, -.86), .062, "rubber", "#111316", 14)
            D.box(-.46, -.38, y - .10, y + .10, -.36, -.30, "steel", DONKER, .01)
        y0, y1 = sorted((s * .40, s * .87))                                 # the mudguard over the wheel
        doos(V, -.455, -.30, y0, y1, -1.00, .06, WIT, .03)
        doos(V, -.36, -.10, y0, y1, .02, .10, WIT, .025)
        as_(D, (0, s * .40, -.42), (0, s * .56, -.42), .15)
    return maak


def voet(s):
    def maak(V, D, G):
        doos(D, -.33, .56, -.44, .44, -.22, .06, DONKER, .035)
        doos(D, .44, .78, -.45, .45, -.24, .05, ROOD, .045, art=naad(("voor", "i", .5), ("boven", "j", .5)))
        doos(D, -.36, .79, -.47, .47, -.30, -.18, ZWART, .02)
        # Its sole is the back of the car: in the colour of the car, with a big star. (Up is where its heel is.)
        doos(V, -.29, .72, -.40, .40, -.322, -.26, WIT, .02)
        for r, rij in enumerate(("...#...", "..###..", "#######", ".#####.", "..###..", ".##.##.", "#.....#")):
            j = 0
            while j < 7:
                if rij[j] != "#":
                    j += 1
                    continue
                k = j
                while k < 7 and rij[k] == "#":
                    k += 1
                D.box(-.10 + r * .092, -.10 + (r + 1) * .092 + .001, -.322 + j * .092, -.322 + k * .092, -.345, -.31, "gloss", GEEL, .006)
                j = k
        y0, y1 = sorted((s * .18, s * .44))                                 # the lamps behind the car
        D.box(-.385, -.20, y0, y1, -.308, -.14, "signal", sign("#ff2a1c", "tail"), .012)
        y0, y1 = sorted((s * .06, s * .16))
        D.box(-.380, -.24, y0, y1, -.306, -.18, "signal", sign("#ff9a1c", "right" if s > 0 else "left"), .008)
        as_(D, (0, -.30, .02), (0, .30, .02), .15)
    return maak


STUK = {"Bekken": bekken, "Borst": borst, "Neus": neus, "Kop": kop, "ArmL": arm(-1), "ArmR": arm(1), "OnderL": onder(-1), "OnderR": onder(1), "DijL": dij(-1), "DijR": dij(1), "ScheenL": scheen(-1), "ScheenR": scheen(1), "VoetL": voet(-1), "VoetR": voet(1)}
VOLG = list(RECHT)


def stuk(naam):
    V, D, G = Part(), Part(), Part()
    STUK[naam](V, D, G)
    return V, D, G


def binnen(r, robot):
    """What moves inside its head."""
    kx, _, kz = (RECHT if robot else AUTO)["Kop"][0]
    if robot:
        for y in (-.24, .24):
            p = r.part("Hendel" + ("L" if y < 0 else "R"), at=(kx + .30, y, kz + .16), move="gas", axis=(0, 1, 0), amount=.28 if y > 0 else -.28, on="Kop")
            p.pipe([(kx + .30, y, kz + .10), (kx + .25, y, kz + .40)], .016, "steel", LICHT, 10)
            p.ball((kx + .247, y, kz + .42), .042, "gloss", ROOD, 16, 10)
    else:
        p = r.part("Stuur", at=(kx + .30, 0, kz + .42), move="steer", axis=(-.42, 0, .907), amount=2.4, on="Kop")
        steering(p, .17, .018, INK, 3, ROOD, 1.14, "rubber", (kx + .30, 0, kz + .42))
        r.parts["Kop"].pipe([(kx + .45, 0, kz + .30), (kx + .31, 0, kz + .40)], .022, "rubber", INK, 10)


def Blokkenrobot(r):
    for n in VOLG:
        if n.startswith("Wiel"):
            continue
        at, _ = RECHT[n]
        V, D, G = stuk(n)
        for wat, p, kw in (("Verf", V, dict(coat=True)), ("", D, {}), ("Ruit", G, dict(clear=True))):
            if p.mats:
                r.part(n + wat, at=at, move="blok", phase=VOLG.index(n), **kw).put(p, (at,))
    # Its wheels: one, four times.
    at = RECHT["WielAR"][0]
    w = r.part("Wiel", at=at, move="blok", phase=VOLG.index("WielAR"), more=[tuple(np.subtract(RECHT[n][0], at)) + (VOLG.index(n),) for n in ("WielAL", "WielVL", "WielVR")])
    wiel(w0 := Part())
    w.put(w0, (at,))
    binnen(r, True)
    x, _, z = RECHT["Kop"][0]
    r.seat(x - .02, 0, z + .18, 4, False)
    r.grasp("Levers", x + .247, 0, z + .42, .24, 0, x + .34, .12, z + .07)
    r.guest(x - .47, 0, z + .30, 0, "Sits")
    r.dog(x - .14, 0, z + 1.292, 0, "Stand")
    DIALS[:] = [([a + b for a, b in zip(d[0], (x, 0, z))], *d[1:]) for d in DIALS]          # they were made round the joint of its head


def Blokkenwagen(r):
    V, D, G = r.part("Romp", coat=True), r.part("Trim"), r.part("Ruiten", clear=True)
    for n in VOLG:
        if n.startswith("Wiel"):
            continue
        at, q = AUTO[n]
        S = stuk(n)
        if n == "Kop":                                                       # it can shake it
            for wat, p, kw in (("Verf", S[0], dict(coat=True)), ("", S[1], {}), ("Ruit", S[2], dict(clear=True))):
                r.part(n + wat, at=at, move="blok", phase=VOLG.index(n), **kw).put(p, (at,))
            continue
        for doel, p in zip((V, D, G), S):
            doel.put(p, (at,), R=mat3(q))
    r.wheels(wiel(Part()), [AUTO[n][0] for n in ("WielVL", "WielVR", "WielAL", "WielAR")])
    binnen(r, False)
    x, _, z = AUTO["Kop"][0]
    r.seat(x - .02, 0, z + .18, 4, True)
    r.grasp("Wheel", x + .30, 0, z + .42, .17, 24, x + .34, .10, z + .07)
    r.guest(x - .47, 0, z + .30, 0, "Sits")
    r.dog(x - .14, 0, z + 1.292, 0, "Stand")
    DIALS[:] = [([a + b for a, b in zip(d[0], (x, 0, z))], *d[1:]) for d in DIALS]          # they were made round the joint of its head


ALL = [("Blokkenwagen", 0x2f7fd6), ("Blokkenrobot", 0x2f7fd6)]
