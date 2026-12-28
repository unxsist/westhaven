"""What the three new islands got of their own (round eight, step 2): the aeroplane that is a sign, a monument and a station, the little train that looks
like one, the gates over the roads, the round boards with a picture for whoever cannot read, shelters. Parts Eil<Name> of the railway kit, because that kit
has every material they need. Axes as everywhere: x along, y to the right (south), z up, metres. IslandKleed.inl puts them down, IslandKleedShow.cpp moves them."""
from werk import *

TEAL, ORANGE, CREAM, WIT, GEEL, ROOD, ZWART, BLAUW = "#12a19c", "#ff8420", "#fbf6ea", "#ffffff", "#ffc91f", "#e2342c", "#1b1d20", "#2b7fd0"
Z3 = np.array([0, 0, 1.0])


def loft(p, P, mat, col, cap=True):
    """A closed skin through rings: P (rings, points, 3). col: one colour, or a function of the middle of a face (ring u 0..1, point v 0..1, xyz) that gives one. Always looks outwards."""
    P = np.asarray(P, float); a, b = P.shape[:2]
    c = P.mean(1)
    i, j = a // 2 if a > 2 else 0, 0
    i = min(i, a - 2)
    n = np.cross(P[i + 1, j] - P[i, j], P[i, (j + 1) % b] - P[i, j])
    flip = float(np.dot(n, P[i, j] - c[i])) < 0
    C = col
    if callable(col):
        C = np.zeros((a - 1, b, 4), F)
        for u in range(a - 1):
            for v in range(b):
                m = (P[u, v] + P[u + 1, v] + P[u, (v + 1) % b] + P[u + 1, (v + 1) % b]) / 4
                C[u, v] = rgb(col((u + .5) / (a - 1), (v + .5) / b, m))
    p.sheet(P, mat, C, None, True, closed_v=True, flip=flip)
    if cap:
        for k, s in ((0, -1), (a - 1, 1)):
            r = P[k]
            if np.linalg.norm(r - r.mean(0), axis=1).max() < .03:
                continue
            q = np.vstack([r.mean(0)[None], r])
            T = np.array([(0, 1 + v, 1 + (v + 1) % b) for v in range(b)])
            out = c[k] - c[k - 1 if k else 1]
            m = np.cross(q[T[:, 1]] - q[T[:, 0]], q[T[:, 2]] - q[T[:, 0]]).sum(0)
            if np.dot(m, out) < 0:
                T = T[:, ::-1]
            cc = col if not callable(col) else col(0. if k == 0 else 1., .5, r.mean(0))
            p.add(mat, q, T, None, None, cc)
    return p


def vleugel(n=9):
    """The section of a wing: (along, up) for a chord of 1 with its nose at 0, thick 1 at its thickest; under side flat."""
    t = (1 - np.cos(np.linspace(0, PI, n))) / 2
    top = 1.45 * (1.4845 * np.sqrt(t) - .63 * t - 1.758 * t ** 2 + 1.4215 * t ** 3 - .518 * t ** 4)
    low = -.30 * top / max(top) * .9
    return np.vstack([np.column_stack([t, top / max(top) * .72]), np.column_stack([t, low])[1:-1][::-1]])


def ster(r, k=.45, n=5, turn=0.):
    a = np.arange(2 * n) * PI / n + PI / 2 + turn
    q = np.where(np.arange(2 * n) % 2, r * k, r)
    return np.column_stack([q * np.cos(a), q * np.sin(a)])


# ------------------------------------------------------------------ the aeroplane
ROMP = np.array([(-13.4, .16, 1.25), (-12.6, .52, 1.10), (-11.2, .98, .80), (-9.2, 1.52, .42), (-7.0, 1.98, .14), (-4.6, 2.24, .02), (-2.0, 2.3, 0), (2.0, 2.3, 0), (5.6, 2.3, 0), (7.4, 2.22, -.02),
                 (8.9, 2.02, -.06), (10.0, 1.72, -.12), (10.9, 1.32, -.18), (11.6, .84, -.22), (12.0, .42, -.24), (12.15, .02, -.24)])


def romp(x):
    return np.interp(x, ROMP[:, 0], ROMP[:, 1]), np.interp(x, ROMP[:, 0], ROMP[:, 2])


def huid(x, a, off=0.):
    r, z = romp(x)
    return np.array([x, (r + off) * math.cos(a), z + (r + off) * math.sin(a)])


def lap(p, x0, x1, a0, a1, mat, col, off=.02, n=7, m=7, uv=None):
    """A piece of the skin once more, a little further out: windscreens and stripes. Angles in degrees, 0 to the right, 90 up."""
    X, A = np.linspace(x0, x1, n), np.radians(np.linspace(a0, a1, m))
    P = np.array([[huid(x, a, off) for a in A] for x in X])
    k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); mid = np.array([X[0], 0, romp(X[0])[1]])
    p.sheet(P, mat, col, None, True, flip=float(np.dot(k, P[0, 0] - mid)) < 0)


def vliegtuig(p, gear=True, engines=True, naam=False, seed=3):
    """A fat airliner with two propellers; the axis of its body is x, z 0 its middle. 25.5 m long, 23 m wide. The propellers are EilSchroef, at SCHROEVEN."""
    r = np.random.default_rng(seed)
    X = np.unique(np.concatenate([ROMP[:, 0], np.linspace(-13, 11.8, 34)])); A = np.arange(48) / 48 * 2 * PI
    def kleur(u, v, m):
        s = (m[2] - romp(m[0])[1]) / max(.05, romp(m[0])[0])
        if m[0] > 11.25:
            return ORANGE
        return TEAL if s < -.38 else ORANGE if s < -.20 else WIT
    loft(p, [[huid(x, a) for a in A] for x in X], "lak", kleur, cap=False)
    # windows along both sides, a door with rounded corners, and its handle
    q = Part()
    for x in np.arange(-6.6, 6.7, 1.2):
        if abs(x - 5.4) < .7 or abs(x + 5.4) < .7:
            continue
        plaat(q, rrect(x - .34, x + .34, .02, .92, .24, 6), [rrect(x - .25, x + .25, .11, .83, .17, 6)], 2.20, -1, .14, "lak", "#dfe6e8")
        q.quad((x, -2.255, .47), (-1, 0, 0), (0, 0, 1), .56, .78, "kamer", (0, 0, 1, 1), rgb("#ffffff", r.uniform(.3, .95)))
    deuren = Part()
    for x in (-5.4, 5.4):
        o = rrect(x - .55, x + .55, -1.05, 1.18, .3, 6)
        plaat(deuren, o, [rrect(x - .49, x + .49, -.99, 1.12, .25, 6)], 2.12, -1, .22, "lak", TEAL)
        plaat(deuren, rrect(x - .20, x + .20, .32, .86, .14, 5), (), 2.20, -1, .10, "darkglass", "#31424c")
        deuren.pipe([(x + .30, -2.36, -.08), (x + .06, -2.36, -.08)], .03, "messing", WHITE, 7)
    if naam:                                                           # one side keeps a white field for the name
        q2 = Part()
        for x in (-7.8, -6.6, -4.2, 4.2, 6.6):
            plaat(q2, rrect(x - .34, x + .34, .02, .92, .24, 6), [rrect(x - .25, x + .25, .11, .83, .17, 6)], 2.20, -1, .14, "lak", "#dfe6e8"); q2.quad((x, -2.255, .47), (-1, 0, 0), (0, 0, 1), .56, .78, "kamer", (0, 0, 1, 1), rgb("#ffffff", r.uniform(.3, .95)))
        p.put(q2); p.put(deuren); plaat(p, rrect(-3.72, 3.72, -.16, 1.10, .3, 7), (), 2.26, -1, .10, "lak", TEAL); p.put(q, yaw=PI)
    else:
        p.put(q); p.put(q, yaw=PI)
    p.put(deuren, yaw=PI)
    if not naam:
        p.put(deuren)
    # the windscreen: four panes round the nose, and two small side windows
    for a0, a1 in ((93, 122), (58, 87), (124, 148), (32, 56)):
        lap(p, 8.75 if 57 < a0 < 100 else 8.35, 9.95 if 57 < a0 < 100 else 9.7, a0, a1, "darkglass", "#22323c", .025)
    # the wings, one skin from tip to tip, thicker in the middle
    W = vleugel(11); rings = []
    S = np.array([-11.5, -11.2, -10.4, -8.0, -5.0, -2.0, 0, 2.0, 5.0, 8.0, 10.4, 11.2, 11.5])
    for y in S:
        t = abs(y) / 11.5; ch = np.interp(t, [0, .17, .90, .975, 1], [6.6, 6.3, 3.9, 2.9, 1.6]); le = np.interp(t, [0, .17, .9, .975, 1], [3.7, 3.6, 2.5, 2.05, 1.4]); th = np.interp(t, [0, .17, .9, 1], [.86, .80, .42, .12]); z = -1.52 + .078 * max(0, abs(y) - 1.5)
        rings.append([(le - ch * a, y, z + th * b) for a, b in W])
    loft(p, rings, "lak", lambda u, v, m: ORANGE if abs(m[1]) > 10.3 else ("#e8eeee" if v > .5 else WIT))
    for s in (-1, 1):                                                  # lamps under the wings, and one at each tip
        for x in (1.9, -.6):
            p.sweep([(x, s * 3.0, -1.72 + .078 * 1.5 - .02), (x - .4, s * 9.4, -1.72 + .078 * 7.9 + .03)], [(-.07, -.03), (.07, -.03), (.07, .03), (-.07, .03)], "schijn", "#fff1cf", True, up=Z3)
        p.ball((.75, s * 11.52, -.76), .12, "lamp", ROOD if s < 0 else "#3ddc5a", 12, 8)
        if engines:
            e = Part()
            turned(e, [(.05, -2.9), (.34, -2.6), (.62, -1.6), (.84, -.2), (.86, 1.2), (.78, 1.75), (.62, 1.95), (.60, 1.80), (.02, 1.80)], (0, 0, 0), "x", "lak", TEAL, 30)
            turned(e, [(.862, .2), (.885, .22), (.885, .50), (.862, .52)], (0, 0, 0), "x", "lak", ORANGE, 30)
            p.put(e, [(3.55, s * 5.6, -1.02)])
    # the tail
    T = vleugel(9); T[:, 1] = np.where(T[:, 1] > 0, T[:, 1] / .72, T[:, 1] / .27) * .5
    fin = [(1.0, -9.0, 4.3, .46), (2.0, -9.35, 3.95, .42), (5.0, -11.15, 2.95, .30), (7.2, -12.45, 2.15, .22), (7.75, -13.0, 1.5, .14), (7.95, -13.4, .9, .05)]
    loft(p, [[(x - ch * a, th * b, z) for a, b in T] for z, x, ch, th in fin], "lak", lambda u, v, m: ORANGE if m[2] > 7.15 else TEAL)
    for s in (-1, 1):
        plaat(p, ster(1.02) + [-12.05, 4.05], (), .20 if s < 0 else .20, s, .03, "lak", GEEL)
        loft(p, [[(x - ch * a, s * y, z + th * b) for a, b in T] for y, x, ch, th, z in ((.3, -9.9, 2.7, .30, 1.35), (3.4, -11.0, 1.9, .20, 1.55), (4.3, -11.5, 1.2, .10, 1.62), (4.5, -11.8, .7, .04, 1.63))], "lak", lambda u, v, m: ORANGE if abs(m[1]) > 3.9 else WIT)
    p.ball((-1.5, 0, 2.34), .16, "lamp", ORANGE, 12, 8)
    if gear:
        for x, y, h, w in ((8.2, 0, 3.02 + 2.10, .46), (-.7, -1.9, 3.05 + 1.55, .66), (-.7, 1.9, 3.05 + 1.55, .66)):
            top = -h + 3.05 - (2.5 if x > 0 else 0)
            p.cyl((x, y, -5.55 + w), (x, y, -1.5 if x < 0 else -1.9), .13 if x < 0 else .11, "chroom", WHITE, 14); p.cyl((x, y, -5.55 + w + .9), (x, y, -1.5 if x < 0 else -1.9), .20 if x < 0 else .16, "lak", "#dfe6e8", 14)
            p.cyl((x - 1.0, y, -1.7), (x, y, -5.55 + w + 1.0), .06, "lak", "#dfe6e8", 8); p.cyl((x, y - .52, -5.55 + w), (x, y + .52, -5.55 + w), .09, "ijzer", "#3a3f45", 10)
            for s in (-1, 1):
                turned(p, [(.02, -.04), (w * .30, -.05), (w * .58, .02), (w * .62, .06), (w * .92, .02), (w, .08), (w, .26), (w * .92, .32), (w * .62, .28), (w * .4, .30), (.02, .30)][::-1] if False else [(w * .60, 0), (w * .92, 0), (w, .07), (w, .25), (w * .92, .32), (w * .60, .32)], (x, y + s * .20, -5.55 + w), "y", "rubber", "#17181a", 28, s=s)
                turned(p, [(.02, .02), (w * .60, .02), (w * .62, .16), (w * .60, .27), (w * .40, .20), (.10, .24), (.02, .26)], (x, y + s * .20, -5.55 + w), "y", "lak", "#e9edee", 24, s=s)
            for e in (-1, 1):                                           # blocks before and behind the wheels
                beam(p, x + e * (w + .02), x + e * (w + .42), [(y - .5, -5.55), (y + .5, -5.55), (y + .5, -5.30), (y - .5, -5.30)], "lak", GEEL)
    return p


SCHROEVEN = ((5.62, -5.6, -1.02), (5.62, 5.6, -1.02))


def schroef(p, r=1.72, n=3):
    """A propeller, turning about x, its nose to +x."""
    turned(p, [(.30, -.10), (.34, 0), (.30, .22), (.17, .46), (.02, .56)], (0, 0, 0), "x", "lak", ORANGE, 24); turned(p, [(.02, -.12), (.30, -.10)], (0, 0, 0), "x", "lak", ORANGE, 24)
    W = vleugel(7)
    for k in range(n):
        q = Part(); rg = []
        for t in np.linspace(.12, 1, 9):
            ch = .30 + .24 * math.sin(PI * min(1, t * .95)) if t < .97 else .30; a = math.radians(58 - 36 * t); c, s = math.cos(a), math.sin(a)
            rg.append([((u - .4) * ch * -s * 1. + v * .06 * c, (u - .4) * ch * c + v * .06 * s, t * r) for u, v in W])
        loft(q, rg, "lak", lambda u, v, m: GEEL if m[2] > r * .86 else "#2a2e33"); p.put(q, R=rotx(k * 2 * PI / n))
    return p


# ------------------------------------------------------------------ the little train of the airport
VLOER = .42


def wielen(p, xs, y=.78, r=.30):
    for x in xs:
        for s in (-1, 1):
            turned(p, [(r * .5, 0), (r * .92, 0), (r, .05), (r, .17), (r * .92, .22), (r * .5, .22)], (x, s * y, r), "y", "rubber", "#17181a", 24, s=s); turned(p, [(.02, .03), (r * .52, .03), (r * .54, .16), (r * .2, .20), (.02, .20)], (x, s * y, r), "y", "lak", WIT, 20, s=s)


def bak(p, x0, x1, half=1.0):
    """The low tray of a car: floor, a skirt with a teal and an orange band, bumpers."""
    o = rrect(x0, x1, -half, half, .28, 6); p.prism([tuple(v) for v in o], .20, VLOER, "lak", WIT)
    for z0, z1, d, c in ((.14, .30, .03, TEAL), (.30, .36, .035, ORANGE)):
        q = rrect(x0 - d, x1 + d, -half - d, half + d, .28 + d, 6); p.plate(q, [rrect(x0 + .1, x1 - .1, -half + .1, half - .1, .2, 6)], z1, z1 - z0, "lak", c)
    p.plate(rrect(x0 + .08, x1 - .08, -half + .08, half - .08, .22, 6), (), VLOER + .012, .02, "rubber", "#3a4248")


def dak(p, x0, x1, half=1.08, z=2.28, col=WIT):
    """The roof of a car: a flat wing with round corners, its edge teal, lamps below."""
    p.plate(rrect(x0, x1, -half, half, .34, 7), (), z + .12, .12, "lak", col); p.plate(rrect(x0 - .03, x1 + .03, -half - .03, half + .03, .36, 7), [rrect(x0 + .06, x1 - .06, -half + .06, half - .06, .30, 7)], z + .09, .07, "lak", TEAL)
    p.box(x0 + .35, x1 - .35, -.05, .05, z - .05, z + .005, "schijn", "#fff1cf", .01)


def palen(p, xs, half=.92, z=2.28):
    for x in xs:
        for s in (-1, 1):
            p.cyl((x, s * half, VLOER), (x, s * half, z + .02), .028, "messing", WHITE, 9)


def banken(p, xs, col=ORANGE):
    """Benches across, all looking ahead; on either side a hand's breadth is left: nobody has to climb over anything."""
    for x in xs:
        p.box(x - .22, x + .22, -.62, .62, VLOER + .30, VLOER + .40, "stof", col, .04); p.box(x - .16, x + .16, -.52, .52, VLOER, VLOER + .31, "lak", WIT, .03)
        q = Part().box(-.05, .05, -.62, .62, 0, .52, "stof", col, .04); p.put(q, [(x - .24, 0, VLOER + .42)], R=roty(-.14))


def pendel_kop(p):
    bak(p, -2.0, .55); wielen(p, (-1.35, .35))
    A = np.arange(32) / 32 * 2 * PI
    neus = [(.35, .92, .98), (.55, .94, .98), (1.0, .90, .96), (1.45, .78, .92), (1.8, .60, .88), (2.02, .36, .85), (2.10, .04, .84)]
    loft(p, [[(x, 1.06 * r * math.cos(a), z + (r if math.sin(a) > 0 else r * .80) * math.sin(a)) for a in A] for x, r, z in neus], "lak", lambda u, v, m: TEAL if m[2] < .66 else ORANGE if m[2] < .80 else WIT)
    def op(x, a, off):                                                 # a point on the skin of the nose, and where it looks
        def q(x, a):
            r, z = np.interp(x, [n[0] for n in neus], [n[1] for n in neus]), np.interp(x, [n[0] for n in neus], [n[2] for n in neus])
            return np.array([x, 1.06 * r * math.cos(a), z + r * (1 if math.sin(a) > 0 else .80) * math.sin(a)])
        o = q(x, a); n = unit(np.cross(q(x + .02, a) - q(x - .02, a), q(x, a + .02) - q(x, a - .02)))
        n = n if n[1] * math.cos(a) + n[2] * math.sin(a) > 0 else -n
        return o + n * off, n
    for s in (-1, 1):                                                  # its eyes, and a smile below them
        o, d = op(1.50, PI / 2 - s * .72, .0)
        q = Part(); q.lathe([(.02, .0), (.20, .0), (.21, .05), (.165, .08), (.165, .05), (.02, .055)], "chroom", WHITE, 22); q.lathe([(.16, .05), (.10, .085), (.01, .10)], "lamp", rgb("#fff6dc"), 18); q.ball((0, 0, .075), .062, "lak", ZWART, 14, 8); p.put(q, [o], R=along((0, 0, 0), d))
    p.pipe([op(1.88, -PI / 2 + t * 1.15, .012)[0] for t in np.linspace(-1, 1, 17)], .028, "lak", WIT, 7)
    # the windscreen with its frame, the wheel, one bench for whoever drives
    for s in (-1, 1):
        p.cyl((.42, s * .84, 1.45), (.02, s * .90, 2.29), .034, "lak", TEAL, 9)
    p.pipe([(.44, y, 1.50 + .36 * math.sqrt(max(0, 1 - (y / .86) ** 2))) for y in np.linspace(-.84, .84, 15)], .030, "lak", TEAL, 8)
    p.box(-.05, .36, -.80, .80, VLOER, 1.12, "lak", TEAL, .06); q = Part(); turned(q, [(.17, -.015), (.20, 0), (.17, .015)], (0, 0, 0), "z", "ijzer", "#22262a", 24); q.cyl((0, 0, -.3), (0, 0, 0), .02, "ijzer", "#22262a", 8); p.put(q, [(-.18, -.32, 1.18)], R=roty(-.7))
    banken(p, (-1.05,)); palen(p, (-1.80,)); dak(p, -2.05, .12)
    # wings on the roof of the engine: nobody bumps into them there
    W = vleugel(9)
    loft(p, [[(.0 - abs(y) * .10 - ch * a, y, 2.42 + .05 * abs(y) + th * b) for a, b in W] for y, ch, th in ((-2.05, .5, .05), (-1.9, .85, .10), (-.9, 1.15, .16), (0, 1.2, .18), (.9, 1.15, .16), (1.9, .85, .10), (2.05, .5, .05))], "lak", lambda u, v, m: ORANGE if abs(m[1]) > 1.55 else WIT)


def pendel_wagen(p, staart=False):
    """An open car: he steps on wherever he likes, and nothing hangs between him and the sky (or the camera)."""
    bak(p, -2.0, 2.0); wielen(p, (-1.3, 1.3)); banken(p, (-1.25, -.05, 1.15))
    p.box(1.95, 2.30, -.08, .08, .24, .34, "ijzer", "#3a3f45", .01)      # the bar to the one before it
    for s in (-1, 1):                                                  # a grip at the end of every bench
        for x in (-1.25, -.05, 1.15):
            p.pipe([(x + .20, s * .66, VLOER + .02), (x + .20, s * .66, 1.12), (x + .10, s * .66, 1.24), (x - .12, s * .66, 1.24), (x - .30, s * .66, 1.10)], .024, "messing", WHITE, 8)
        p.box(-1.9, 1.9, s * 1.03 - .012, s * 1.03 + .012, .335, .355, "schijn", "#fff1cf", 0)
    if staart:
        T = vleugel(9); T[:, 1] = np.where(T[:, 1] > 0, T[:, 1] / .72, T[:, 1] / .27) * .5
        loft(p, [[(x, r * math.cos(a) * 1.0, z + r * (1. if math.sin(a) > 0 else .8) * math.sin(a)) for a in np.arange(28) / 28 * 2 * PI] for x, r, z in ((-1.52, .90, .84), (-1.75, .84, .86), (-2.05, .62, .92), (-2.35, .36, 1.0), (-2.62, .04, 1.08))], "lak", lambda u, v, m: TEAL if m[2] < .70 else ORANGE if m[2] < .84 else WIT)
        loft(p, [[(x - ch * a, th * b, z) for a, b in T] for z, x, ch, th in ((1.30, -1.45, 1.15, .16), (2.0, -1.80, .95, .13), (2.62, -2.12, .72, .09), (2.74, -2.26, .42, .03))], "lak", lambda u, v, m: ORANGE if m[2] > 2.42 else TEAL)
        for s in (-1, 1):
            plaat(p, ster(.25) + [-2.20, 1.92], (), .075, s, .012, "lak", GEEL); loft(p, [[(x - ch * a, s * y, 1.22 + .05 * y + th * b) for a, b in T] for y, x, ch, th in ((.10, -1.75, .7, .10), (.95, -2.0, .48, .07), (1.2, -2.12, .28, .02))], "lak", lambda u, v, m: ORANGE if abs(m[1]) > .9 else WIT)
            p.ball((-2.30, s * .30, .96), .07, "lamp", ROOD, 10, 7)


# ------------------------------------------------------------------ the crossings
def boom(p):
    """The arm of a barrier: 5.4 m long, it turns about its foot (y), a round weight behind."""
    for k in range(9):
        p.box(.25 + k * .6, .25 + (k + 1) * .6, -.045, .045, -.075, .075, "lak", ROOD if k % 2 == 0 else WIT, .008)
    p.box(-.95, .25, -.05, .05, -.08, .08, "lak", TEAL, .01); turned(p, [(.02, -.10), (.24, -.10), (.26, 0), (.24, .10), (.02, .10)], (-.85, 0, 0), "y", "ijzer", "#3a3f45", 20)
    p.ball((5.68, 0, 0), .085, "lamp", ROOD, 10, 7)
    for x in (1.7, 3.6):
        p.ball((x, 0, .10), .06, "lamp", ROOD, 9, 6)


def boompaal(p):
    """Its post: a plane on a yellow diamond (here something flies past), below it the two lamps that wink (EilBoomLamp), and the hinge at 1.05 m."""
    p.cyl((0, .16, 0), (0, .16, 3.55), .07, "lak", WIT, 14); turned(p, [(.30, 0), (.30, .06), (.13, .14), (.075, .34)], (0, .16, 0), "z", "ijzer", "#3a3f45", 18); p.box(-.16, .16, -.02, .32, .1, 1.22, "lak", TEAL, .03)
    z = 3.55
    for k, (r, c) in enumerate(((.62, ZWART), (.56, GEEL))):
        o = np.array([(0, z - r), (r, z), (0, z + r), (-r, z)])
        for s in (-1, 1):
            q = Part(); plaat(q, o, (), .085 + .012 * k, s, .03, "lak", c)
            if k:
                for n, (cc, oo, hh) in enumerate(beeldje("Vlieg")):
                    f = np.array([-1.0 if s > 0 else 1.0, 1.0]) * .74; plaat(q, np.asarray(oo) * f + [0, z], (), .115, s, .018, "lak", ZWART)
            p.put(q, [(0, .16, 0)])
    p.box(-.52, .52, .06, .26, 2.42, 2.76, "lak", ZWART, .03)


def boomlamp(p):
    """One of the two lamps, as seen from the front (-y) and the back."""
    for s in (-1, 1):
        q = Part(); turned(q, [(.13, .10), (.14, .16), (.10, .17), (.02, .19)], (0, 0, 0), "y", "lamp", ROOD, 20, s=s); p.put(q)


# ------------------------------------------------------------------ shelters, boards with a picture, the monument
def abri(p):
    """Where the little train stops: a wing on three legs, a bench, glass at the back. Its open side is -y."""
    W = vleugel(11)
    loft(p, [[(x, 1.35 - ch * a, z + th * b) for a, b in W] for x, ch, th, z in ((-4.2, 1.5, .08, 2.86), (-3.9, 2.3, .20, 2.80), (-2.0, 2.9, .28, 2.74), (0, 3.0, .30, 2.72), (2.0, 2.9, .28, 2.74), (3.9, 2.3, .20, 2.80), (4.2, 1.5, .08, 2.86))], "lak", lambda u, v, m: ORANGE if abs(m[0]) > 3.7 else WIT)
    for x in (-3.0, 0, 3.0):
        p.sweep([(x, 1.0, 0), (x, .98, 1.7), (x, .55, 2.74)], [(-.09, -.06), (.09, -.06), (.09, .06), (-.09, .06)], "lak", TEAL, True, up=(1, 0, 0), hard=80)
    p.box(-3.2, 3.2, -.9, -.8, 2.66, 2.70, "schijn", "#fff1cf", .01)
    for x0, x1 in ((-2.9, -.1), (.1, 2.9)):
        p.box(x0, x1, .93, .96, .35, 2.2, "darkglass", "#8fb4c0", .005)
        p.box(x0 + .1, x1 - .1, .30, .74, .42, .50, "plankhout", "#d99a55", .02); p.box(x0 + .1, x1 - .1, .76, .82, .62, 1.02, "plankhout", "#d99a55", .015)
        for x in (x0 + .5, x1 - .5):
            p.box(x - .03, x + .03, .34, .80, 0, .43, "ijzer", TEAL, .01)


def beeldje(kind):
    """Small pictures, 1 m high and wide, as outlines (x, z): [(colour, outline, holes)]."""
    if kind == "Vlieg":                                                 # from above, its nose up to the right
        h = np.array([(0, .50), (.055, .44), (.065, .20), (.46, -.06), (.46, -.15), (.065, -.04), (.05, -.30), (.17, -.40), (.17, -.47), (0, -.42)]); o = np.vstack([h, (h * [-1, 1])[1:-1][::-1]]); a = -PI / 4; R = np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]])
        return [(WIT, o @ R, ())]
    if kind == "Bal":
        q = [(WIT, circle(0, 0, .46, 40), ())]; f = ster(.17, .809)      # a five sided patch, and five more at the rim
        pent = lambda x, z, r, t: np.array([(x + r * math.cos(t + k * 2 * PI / 5), z + r * math.sin(t + k * 2 * PI / 5)) for k in range(5)])
        q.append((ZWART, pent(0, 0, .16, PI / 2), ()))
        for k in range(5):
            a = PI / 2 + k * 2 * PI / 5; c, s = math.cos(a), math.sin(a); n = np.array([-s, c]); m = np.array([c, s])
            q.append((ZWART, np.array([m * .32 + n * 0, m * .39 + n * .12, m * .445 + n * .075, m * .445 - n * .075, m * .39 - n * .12]), ())); q.append((ZWART, np.array([m * .15 + n * .012, m * .33 + n * .012, m * .33 - n * .012, m * .15 - n * .012]), ()))
        return q
    if kind == "Rad":
        q = [(WIT, circle(0, .06, .40, 36), [circle(0, .06, .35, 36)]), (WIT, circle(0, .06, .07, 16), ()), (WIT, np.array([(-.03, .06), (.03, .06), (.24, -.50), (.17, -.50), (0, -.06), (-.17, -.50), (-.24, -.50)]), ())]
        for k in range(8):
            a = k * PI / 4 + .2; c, s = math.cos(a), math.sin(a); n = np.array([-s, c]) * .012; m = np.array([c, s])
            q.append((WIT, np.array([[0, .06] + m * .05 + n, [0, .06] + m * .37 + n, [0, .06] + m * .37 - n, [0, .06] + m * .05 - n]), ())); x, z = .375 * c, .06 + .375 * s
            q.append(((ROOD, GEEL, TEAL, ORANGE)[k % 4], rrect(x - .075, x + .075, z - .12, z + .01, .03, 4), ()))
        return q
    if kind == "Trein":
        return [(WIT, rrect(-.30, .30, -.30, .44, .14, 7), [rrect(-.21, .21, .04, .30, .05, 5)]), (GEEL, circle(-.17, -.14, .06, 16), ()), (GEEL, circle(.17, -.14, .06, 16), ()), (WIT, np.array([(-.22, -.33), (-.13, -.33), (-.24, -.48), (-.35, -.48)]), ()), (WIT, np.array([(.13, -.33), (.22, -.33), (.35, -.48), (.24, -.48)]), ())]
    if kind == "Boot":
        return [(WIT, np.array([(-.46, -.12), (.46, -.12), (.32, -.36), (-.30, -.36)]), ()), (WIT, np.array([(-.02, -.06), (-.02, .46), (-.36, -.06)]), ()), (GEEL, np.array([(.05, -.06), (.05, .34), (.32, -.06)]), ())]
    if kind == "Spook":
        o = [(.32 * math.cos(t), .12 + .32 * math.sin(t)) for t in np.linspace(0, PI, 17)] + [(-.32, -.40), (-.21, -.30), (-.105, -.42), (0, -.30), (.105, -.42), (.21, -.30), (.32, -.40)]
        return [(WIT, np.array(o), ()), (ZWART, circle(-.12, .15, .065, 16), ()), (ZWART, circle(.12, .15, .065, 16), ()), (ZWART, np.array([(.10 * math.cos(t), -.02 + .09 * math.sin(t)) for t in np.linspace(PI, 2 * PI, 11)]), ())]
    if kind == "Kabel":
        return [(WIT, np.array([(-.46, .38), (.46, .46), (.46, .41), (-.46, .33)]), ()), (WIT, rect(-.03, .03, .14, .40), ()), (WIT, rrect(-.28, .28, -.36, .16, .10, 6), [rrect(-.20, -.03, -.10, .08, .03, 4), rrect(.03, .20, -.10, .08, .03, 4)]), (GEEL, rrect(-.20, .20, -.27, -.17, .02, 3), ())]
    if kind == "Skate":
        a = np.linspace(0, 1, 9)
        return [(WIT, np.array([(-.46, .14), (-.34, .03), (.34, .03), (.46, .14), (.43, .18), (.32, .09), (-.32, .09), (-.43, .18)]), ()), (GEEL, circle(-.23, -.05, .075, 18), ()), (GEEL, circle(.23, -.05, .075, 18), ()), (WIT, np.array([(-.46, -.40), (.46, -.40), (.46, .0), (.40, -.18), (.28, -.29), (.10, -.34), (-.46, -.34)]), ())]
    if kind == "Stunt":                                                 # a car that flies off a ramp, over a star
        a = .42; R = np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]]); t = lambda o: np.asarray(o, float) @ R + [.10, .16]
        return [(WIT, np.array([(-.46, -.40), (.06, -.40), (.06, -.13)]), ()), (WIT, t([(-.27, -.05), (.29, -.05), (.29, .05), (.17, .08), (.08, .19), (-.12, .19), (-.20, .08), (-.27, .06)]), ()), (GEEL, t(circle(-.15, -.06, .07, 16)), ()), (GEEL, t(circle(.17, -.06, .07, 16)), ()), (GEEL, ster(.13) + [.28, -.26], ())]
    raise KeyError(kind)


BORDEN = dict(Vlieg=TEAL, Bal="#2f9a4c", Rad="#8a4fd0", Trein=BLAUW, Boot="#1f6fae", Spook="#5b3f8f", Kabel="#d0503a", Skate="#e0457b", Stunt="#e8622a")


def bord(p, kind, r=.92):
    """A round board on a post: the picture on both sides, twice as large as his head. The post stands at 0, 0; it looks along -y and +y."""
    p.cyl((0, 0, 0), (0, 0, 2.55), .07, "lak", WIT, 14); turned(p, [(.26, 0), (.26, .05), (.12, .12), (.075, .30)], (0, 0, 0), "z", "ijzer", "#3a3f45", 20)
    z = 2.55 + r * .92
    turned(p, [(.02, -.07), (r, -.07), (r + .06, -.05), (r + .06, .05), (r, .07), (.02, .07)], (0, 0, z), "y", "lak", WIT, 48)
    for s in (-1, 1):
        plaat(p, circle(0, z, r - .05, 48), (), .075, s, .01, "lak", BORDEN[kind])
        for k, (c, o, holes) in enumerate(beeldje(kind)):
            f = np.array([-1.0 if s > 0 else 1.0, 1.0]) * r * 1.32
            o2 = np.asarray(o, float) * f + [0, z]
            plaat(p, o2, [np.asarray(h, float) * f + [0, z] for h in holes], .088 + .004 * k, s, .012, "lak", c)
    p.pipe([(-.30, 0, z + r + .02), (0, 0, z + r + .14), (.30, 0, z + r + .02)], .03, "schijn", "#fff1cf", 7)


def pijl(p):
    """An arrow for on the post of a board: it points along +x, seen from both sides."""
    o = np.array([(-.62, -.17), (.28, -.17), (.28, -.36), (.78, 0), (.28, .36), (.28, .17), (-.62, .17)]); q = Part()
    q.plate(o, (), .035, .07, "lak", GEEL); p.put(q, [(0, -.0, 1.95)], R=side(-1)); q = Part(); i = np.array([(-.55, -.10), (.35, -.10), (.35, -.22), (.65, 0), (.35, .22), (.35, .10), (-.55, .10)])
    for s in (-1, 1):
        plaat(p, i * [1, 1] + [0, 1.95], (), .045, s, .012, "lak", ZWART)


def monument(p):
    """An aeroplane on the end of its own white trail, climbing out of a round bed: the middle of the square before the hall."""
    turned(p, [(3.6, 0), (3.6, .42), (3.45, .50), (3.0, .50), (3.0, .34), (.02, .34)][::1], (0, 0, 0), "z", "steen", "#d8d2c4", 48)
    r = np.random.default_rng(5)
    for k in range(260):
        a, d = r.uniform(0, 2 * PI), 2.9 * math.sqrt(r.uniform(.03, 1)); q = (d * math.cos(a), d * math.sin(a)); c = (ORANGE, WIT, GEEL, "#ff5d8f")[int(d * 1.4) % 4]; h = r.uniform(.22, .40)
        p.cyl((*q, .32), (*q, .34 + h), .018, "leaf", "#3f8a3a", 5); p.ball((*q, .36 + h), r.uniform(.07, .11), "stof", c, 8, 5)
    t = np.linspace(0, 1, 25); path = np.stack([-4.6 + 9.6 * t ** 1.25, 0 * t, .30 + 8.2 * t ** 1.9], 1); w = 1.05 - .62 * t
    p.sweep(path, [(-.5, -.16), (.5, -.16), (.5, .16), (-.5, .16)], "lak", WIT, True, up=(0, 1, 0) if False else None, hard=50, scale=w)
    a = math.radians(33); q = Part(); v = Part(); vliegtuig(v, False); u = Part(); schroef(u)
    for s in SCHROEVEN:
        v.put(u, [s])
    q.put(v, scale=.42, R=rotx(.30)); p.put(q, [path[-1] + np.array([2.2, 0, 1.75])], R=roty(-a))


def vlieger(p):
    """The same aeroplane as a sign, 10 m long: its middle at 0, its nose to +x."""
    v = Part(); vliegtuig(v, False); u = Part(); schroef(u)
    for s in SCHROEVEN:
        v.put(u, [s])
    p.put(v, scale=.40)


# ------------------------------------------------------------------ the gates over the roads: he drives through along x; the road is 14 m wide
def poort_vlieg(p):
    """Two tail fins taller than a house with a beam of lamps between them; the aeroplane goes over it by itself (EilVlieger)."""
    T = vleugel(11); T[:, 1] = np.where(T[:, 1] > 0, T[:, 1] / .72, T[:, 1] / .27) * .5
    for s in (-1, 1):
        y = s * 9.4
        loft(p, [[(x + 2.4 - ch * a, y + s * .035 * z + th * b, z) for a, b in T] for z, x, ch, th in ((-.6, .9, 5.4, .90), (1.0, .55, 5.0, .82), (5.0, -.75, 3.95, .62), (9.0, -2.15, 2.9, .46), (10.6, -2.8, 2.3, .34), (11.1, -3.3, 1.5, .15))], "lak", lambda u, v, m: ORANGE if m[2] > 9.4 or m[2] < .3 else TEAL)
        for f in (-1, 1):
            q = Part(); plaat(q, ster(1.25) + [-.75, 6.9], (), .32, f, .04, "lak", GEEL); p.put(q, [(0, y + s * .24, 0)])
        p.box(-3.0, 3.4, y - 1.0, y + 1.0, -.5, .16, "steen", "#d8d2c4", .06)
    ys = np.linspace(-9.2, 9.2, 33); z = 6.55 + .75 * np.cos(ys / 9.2 * PI / 2)
    for dx, dz, r in ((-.42, 0, .09), (.42, 0, .09), (0, .72, .07)):
        p.pipe([(dx - .3, a, b + dz) for a, b in zip(ys, z)], r, "lak", WIT, 10)
    for i in range(len(ys) - 1):
        a, b = np.array([-.3, ys[i], z[i]]), np.array([-.3, ys[i + 1], z[i + 1]]); e = 1 if i % 2 else -1
        p.cyls([a + [-.42, 0, 0], a + [-.42 * e, 0, 0], a + [.42 * e, 0, 0]], [a + [.42, 0, 0], b + [0, 0, .72], b + [0, 0, .72]], .028, "lak", WIT, 7)
    for y in np.linspace(-8.4, 8.4, 15):
        zz = 6.55 + .75 * math.cos(y / 9.2 * PI / 2)
        for dx in (-.42, .42):
            p.ball((dx - .3, y, zz - .13), .10, "lamp", rgb("#ffe3a8"), 10, 7)


def poort_bal(p):
    """Two striped masts with the scarf of the supporters across the road; a ball lies in its middle (the ball of the stadium, larger)."""
    for s in (-1, 1):
        for k in range(9):
            turned(p, [(.46 - k * .012, k * 1.0), (.46 - (k + 1) * .012, (k + 1) * 1.0)], (0, s * 9.4, .3), "z", "lak", ZWART if k % 2 else WIT, 28)
        turned(p, [(.95, 0), (.95, .30), (.60, .42), (.46, .44)], (0, s * 9.4, 0), "z", "steen", "#d8d2c4", 30); turned(p, [(.35, 9.3), (.62, 9.45), (.62, 9.62), (.30, 9.8), (.12, 10.0), (.10, 12.6), (.02, 12.65)], (0, s * 9.4, 0), "z", "lak", GEEL, 24)
        p.ball((0, s * 9.4, 9.98), .34, "lamp", rgb("#ffe9b8"), 16, 10)
        P = np.array([[(-.02 - u * 2.6, s * 9.4 + .16 * math.sin(u * 5) * (u + .2), 12.45 - .10 * u - v * 1.35) for v in (0, .33, .34, .66, .67, 1)] for u in np.linspace(0, 1, 13)])
        for j, c in ((0, ZWART), (2, WIT), (4, ZWART)):
            p.sheet(P[:, j:j + 2], "stof", c, None, True, two=True)
    n = 72; ys = np.linspace(-9.1, 9.1, n + 1); dip = lambda y: 7.35 - .95 * (1 - (y / 9.1) ** 2)
    for i in range(n):                                                 # knitted in broad bands, hanging a little
        c = ZWART if (i // 6) % 2 else WIT
        q = np.array([[(.10 * math.sin(y * .9), y, dip(y) + h) for h in (0, .9, 1.7)] for y in (ys[i], ys[i + 1])])
        p.sheet(q, "stof", c, None, True, two=True)
    for i in range(0, n, 1):
        y = (ys[i] + ys[i + 1]) / 2
        if abs(y) > 7.9:
            p.cyl((.10 * math.sin(y * .9), y, dip(y)), (.10 * math.sin(y * .9), y, dip(y) - .42), .035, "stof", GEEL, 5)
    p.pipe([(.10 * math.sin(y * .9), y, dip(y) + 1.72) for y in ys[::3]], .035, "ijzer", "#3a3f45", 7)


def ico():
    """The twelve middles of the black patches."""
    f = (1 + 5 ** .5) / 2; v = np.array([(0, a, b * f) for a in (-1, 1) for b in (-1, 1)], float); v = np.vstack([v, v[:, [2, 0, 1]], v[:, [1, 2, 0]]])
    return v / np.linalg.norm(v[0])


def voetbal(p, at, r, R=None, mat="lak", seg=48, rows=24):
    """A real ball: white, twelve black patches with five sides, and the seams between the white ones."""
    q = Part(); q.ball((0, 0, 0), r, mat, WIT, seg, rows); V = ico(); edge = []
    for v in V:
        near = [w for w in V if 0 < np.linalg.norm(w - v) < 1.2]; m = np.array([unit(v * 2 + w) for w in near]); u = unit(m[0] - v * np.dot(m[0], v)); t = np.cross(v, u)
        m = m[np.argsort([math.atan2(np.dot(a, t), np.dot(a, u)) for a in m])]; rim = np.array([unit(m[i] * (1 - s) + m[(i + 1) % 5] * s) for i in range(5) for s in (0, .25, .5, .75)])
        P = np.array([[unit(v * (1 - s) + a * s) * r * 1.006 for a in rim] for s in (0.001, .33, .66, 1.)]); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); q.sheet(P, "lak", ZWART, None, True, closed_v=True, flip=float(np.dot(k, v)) < 0)
        for w in near:
            if tuple(v) < tuple(w):
                edge.append((unit(v * 2 + w), unit(w * 2 + v)))
    for a, b in edge:
        q.pipe([unit(a * (1 - s) + b * s) * r * (1.001 if r < 5 else .9935) for s in np.linspace(0, 1, 6 if r < 5 else 12)], r * .012, "lak", ZWART, 5)
    p.put(q, [at], R=R)


def beker(p):
    """A golden cup as tall as a house, on steps in black and white. The ball in it turns by itself (EilBal, 2.3 times as large, its middle at 6.9 m)."""
    for r0, r1, z0, z1, c in ((3.0, 2.95, 0, .42, "#d8d2c4"), (2.35, 2.3, .42, .95, ZWART), (1.75, 1.7, .95, 1.5, WIT)):
        turned(p, [(.02, z0), (r0, z0), (r0, z1 - .05), (r0 - .06, z1), (.02, z1)], (0, 0, 0), "z", "steen" if c == "#d8d2c4" else "lak", c, 48)
    turned(p, [(1.0, 1.5), (1.02, 1.62), (.60, 1.85), (.42, 2.3), (.40, 2.6), (.62, 2.75), (.62, 2.92), (.42, 3.05), (.75, 3.3), (1.55, 3.7), (2.05, 4.35), (2.25, 5.1), (2.32, 5.75), (2.44, 5.85), (2.40, 5.98), (2.22, 5.95), (2.12, 5.2), (1.85, 4.4), (1.2, 3.85), (.02, 3.7)], (0, 0, 0), "z", "messing", WHITE, 56)
    for s in (-1, 1):                                                  # its ears
        p.pipe([(s * a, 0, z) for a, z in ((2.15, 5.45), (2.75, 5.62), (3.22, 5.30), (3.28, 4.70), (2.95, 4.15), (2.40, 3.95), (1.90, 4.10))], .13, "messing", WHITE, 12)
    for t in (0, 1):                                                   # a star on both sides
        o = ster(.80); q = Part().plate(o, (), .06, .16, "nacht", WIT); p.put(q, [(0, (2.24 if t else -2.24), 4.95)], R=rotx(PI / 2 + .20) if not t else rotz(PI) @ rotx(PI / 2 + .20))
    for k in range(4):
        q = Part(); q.lathe([(.02, 0), (.17, 0), (.20, .12), (.14, .16), (.02, .13)], "ijzer", "#22262a", 14); q.ball((0, 0, .13), .12, "lamp", rgb("#fff1cf"), 12, 6); a = PI / 4 + k * PI / 2; p.put(q, [(2.65 * math.cos(a), 2.65 * math.sin(a), .42)])


def ballamp(p):
    """A lamp post for the way to the match: black and white rings, a ball that gives light, and the scarf of the club round its neck."""
    turned(p, [(.30, 0), (.30, .10), (.16, .22), (.10, .26)], (0, 0, 0), "z", "ijzer", "#22262a", 20)
    for k in range(8):
        p.cyl((0, 0, .24 + k * .56), (0, 0, .24 + (k + 1) * .56), .085, "lak", ZWART if k % 2 else WIT, 16)
    turned(p, [(.09, 4.7), (.20, 4.78), (.20, 4.86), (.08, 4.92)], (0, 0, 0), "z", "messing", WHITE, 18); voetbal(p, (0, 0, 5.28), .42, mat="nacht")
    turned(p, [(.10, 4.10), (.19, 4.16), (.21, 4.28), (.19, 4.40), (.10, 4.46)], (0, 0, 0), "z", "stof", ZWART, 18)
    for n, x in ((0, -.07), (1, .10)):
        for j in range(5):
            z = 4.20 - n * .08 - j * .24; P = np.array([[(x - .11, -.20 - .012 * j, z), (x - .11, -.22 - .012 * j, z - .24)], [(x + .11, -.20 - .012 * j, z), (x + .11, -.22 - .012 * j, z - .24)]]); p.sheet(P, "stof", ZWART if (j + n) % 2 else WIT, None, True, two=True)


def boog(p):
    """An arch of lamps over the road to the fair (14 m wide): two candy sticks and a string between them."""
    for s in (-1, 1):
        for k in range(10):
            a0 = k / 10 * 2 * PI
            P = np.array([[(.24 * math.cos(a0 + da + z * .9), s * 8.7 + .24 * math.sin(a0 + da + z * .9), z) for da in np.linspace(0, 2 * PI / 10, 3)] for z in np.linspace(.2, 6.6, 25)])
            m = P.mean((0, 1)); n = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "nacht", "#ff5d9e" if k % 2 else WIT, None, True, flip=float(np.dot(n, P[0, 0] - [0, s * 8.7, P[0, 0][2]])) < 0)
        turned(p, [(.60, 0), (.60, .22), (.42, .34), (.24, .36)], (0, s * 8.7, 0), "z", "lak", "#8a4fd0", 26); turned(p, [(.24, 6.55), (.40, 6.62), (.40, 6.78), (.20, 6.86)], (0, s * 8.7, 0), "z", "lak", GEEL, 22); p.ball((0, s * 8.7, 7.12), .34, "lamp", rgb("#ff9ec2" if s > 0 else "#9ff0e6"), 18, 10)
    dip = lambda y: 6.75 - .85 * (1 - (y / 8.7) ** 2); ys = np.linspace(-8.5, 8.5, 41); p.pipe([(0, y, dip(y)) for y in ys[::2]], .022, "ijzer", "#22262a", 6)
    for i, y in enumerate(np.linspace(-7.9, 7.9, 23)):
        p.cyl((0, y, dip(y)), (0, y, dip(y) - .12), .02, "ijzer", "#22262a", 6); p.ball((0, y, dip(y) - .22), .13, "lamp", rgb(("#ffd76a", "#ff7fb0", "#7fe6da", "#b79bff")[i % 4]), 12, 7)
    for i, y in enumerate(np.linspace(-7.6, 7.6, 20)):                 # little flags between them
        z = dip(y) - .02; o = np.array([(y - .24, z), (y + .24, z), (y, z - .5)]); p.sheet(np.array([[(0, y - .20, z), (.0, y, z - .46)], [(0, y + .20, z), (.0, y + .001, z - .46)]]), "stof", (GEEL, "#ff5d9e", TEAL, "#8a4fd0")[i % 4], None, True, two=True)


def licht(p):
    """A light on a low yellow foot, for the row that leads to the runway: it bends when somebody drives over it."""
    turned(p, [(.20, 0), (.20, .05), (.07, .10), (.05, .62)], (0, 0, 0), "z", "lak", GEEL, 14); turned(p, [(.02, .60), (.17, .62), (.20, .78), (.02, .80)], (0, 0, 0), "z", "ijzer", "#22262a", 16)


def poort_kermis(p):
    """The gate of the fair: two striped towers with onion roofs, an arch in three colours full of lamps. The turning star goes in its middle by itself (EilPoortRad)."""
    PINK, LILA = "#ff5d9e", "#8a4fd0"
    for s in (-1, 1):
        y = s * 10.2
        for k in range(16):                                            # a candy stick: slanting bands
            a0 = k / 16 * 2 * PI
            P = np.array([[(1.25 * math.cos(a0 + da + z * .16), y + 1.25 * math.sin(a0 + da + z * .16), z) for da in np.linspace(0, 2 * PI / 16, 3)] for z in np.linspace(.6, 9.2, 24)])
            nrm = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "lak", PINK if k % 2 else WIT, None, True, flip=float(np.dot(nrm, P[0, 0] - [0, y, .6])) < 0)
        turned(p, [(1.75, 0), (1.75, .45), (1.55, .60), (1.25, .62)], (0, y, 0), "z", "lak", LILA, 40); turned(p, [(1.25, 9.1), (1.70, 9.25), (1.70, 9.55), (1.45, 9.65), (1.95, 10.5), (1.75, 11.4), (1.0, 12.2), (.38, 12.8), (.16, 13.6), (.02, 14.3)], (0, y, 0), "z", "lak", TEAL, 40, hard=60)
        p.ball((0, y, 14.35), .22, "messing", WHITE, 16, 10)
        for k in range(18):
            a = k / 18 * 2 * PI; p.ball((1.72 * math.cos(a), y + 1.72 * math.sin(a), 9.40), .10, "lamp", rgb(("#ffe08a", "#ff9ec2", "#9ff0e6")[k % 3]), 9, 6)
        P = np.array([[(-.02 - u * 2.0, y + .14 * math.sin(u * 6) * (u + .2), 15.7 - .08 * u - v * .95) for v in (0, 1)] for u in np.linspace(0, 1, 11)]); p.cyl((0, y, 14.3), (0, y, 15.75), .035, "messing", WHITE, 8); p.sheet(P, "stof", GEEL, None, True, two=True)
    a = np.linspace(0, PI, 41); mid = 7.1
    for r, z0, w, c in ((9.0, 0, .75, LILA), (8.3, 0, .62, GEEL), (7.7, 0, .5, PINK)):
        path = [(0, r * 1.02 * math.cos(t), mid + r * .42 * math.sin(t)) for t in a]
        p.sweep(path, [(-.34, -w * w * 0), (.34, 0), (.34, .30), (-.34, .30)] if False else [(-.34, -.16), (.34, -.16), (.34, .16), (-.34, .16)], "lak", c, True, up=(1, 0, 0), hard=50)
        for i, t in enumerate(np.linspace(.10, PI - .10, 34)):
            for sx in (-1, 1):
                p.ball((sx * .36, r * 1.02 * math.cos(t), mid + r * .42 * math.sin(t)), .085, "lamp", rgb(("#fff1c0", "#ffd0e4", "#c9fff8")[i % 3]), 8, 6)
    for t in np.linspace(.35, PI - .35, 11):                           # little bars that hold the three together
        c, s = math.cos(t), math.sin(t); p.cyl((0, 7.7 * 1.02 * c, mid + 7.7 * .42 * s), (0, 9.0 * 1.02 * c, mid + 9.0 * .42 * s), .07, "messing", WHITE, 8)
    for s in (-1, 1):
        for x in (-1, 1):
            p.pipe([(x * .3, s * 9.1, 4.2), (x * .3, s * 8.2, 5.6), (x * .3, s * 8.7, 7.0)], .10, "lak", GEEL, 8)


def poort_rad(p):
    """The star of lamps in the arch, turning about x: 4.6 m."""
    turned(p, [(.02, -.22), (.62, -.20), (.70, 0), (.62, .20), (.02, .22)], (0, 0, 0), "x", "lak", GEEL, 36); q = Part()
    for sx in (-1, 1):
        o = ster(2.3, .52, 8); q = Part().plate(o, (), 0, .10, "lak", ROOD if sx > 0 else ROOD); p.put(q, [(sx * .02, 0, 0)], R=FRONT if sx > 0 else BACK); o = ster(1.75, .52, 8); q = Part().plate(o, (), 0, .03, "lak", WIT); p.put(q, [(sx * .05, 0, 0)], R=FRONT if sx > 0 else BACK)
        for k in range(8):
            a = k / 8 * 2 * PI + PI / 2
            for r in (.95, 1.35, 1.75, 2.12):
                p.ball((sx * .12, r * math.cos(a), r * math.sin(a)), .10, "lamp", rgb(("#fff1c0", "#ffd0e4", "#c9fff8")[k % 3]), 8, 6)


LOOSE = ("EilBoog", "EilBalLamp", "EilBal", "EilPoortVlieg", "EilPoortBal", "EilPoortKermis", "EilVlieger", "EilMonument", "EilPendelKop", "EilPendelStaart")


def make(parts, seats):
    vlieger(parts["EilVlieger"]); schroef(parts["EilSchroef"]); monument(parts["EilMonument"])
    pendel_kop(parts["EilPendelKop"]); pendel_wagen(parts["EilPendelWagen"]); pendel_wagen(parts["EilPendelStaart"], True)
    abri(parts["EilAbri"]); pijl(parts["EilPijl"]); boom(parts["EilBoom"]); boompaal(parts["EilBoomPaal"]); boomlamp(parts["EilBoomLamp"])
    for k in BORDEN:
        bord(parts["EilBord" + k], k)
    poort_vlieg(parts["EilPoortVlieg"]); poort_bal(parts["EilPoortBal"]); poort_kermis(parts["EilPoortKermis"]); poort_rad(parts["EilPoortRad"])
    voetbal(parts["EilBal"], (0, 0, 0), 1.0, mat="nacht"); beker(parts["EilBeker"]); ballamp(parts["EilBalLamp"]); boog(parts["EilBoog"]); licht(parts["EilLicht"])
    for n, c in (("Wit", "#fff6e6"), ("Groen", "#35ff7a"), ("Rood", "#ff3b2e")):
        parts["EilLicht" + n].ball((0, 0, 0), .16, "lamp", rgb(c), 12, 8)


def views(parts, out):
    P = parts
    trein = [(P["EilPendelKop"], (0, 0, 0)), (P["EilPendelWagen"], (-4.5, 0, 0)), (P["EilPendelStaart"], (-9.0, 0, 0)), (P["EilSchroef"].moved(scale=.32), (2.12, 0, .84)), (P["EilAbri"], (-3, 3.2, 0))]
    look_at(scene(trein), {"eil_neus": ((5.2, -2.6, 1.9), (1.2, 0, 1.1), 42), "eil_trein_a": ((7.5, -7.5, 2.6), (-3.0, 0, 1.3), 50), "eil_trein_b": ((-15, -6.5, 3.2), (-4, 0, 1.4), 45)}, out, ground=0)
    look_at(scene([(P["EilMonument"], (0, 0, 0))]), {"eil_monument": ((-7, -16, 4.0), (1, 0, 5.5), 60)}, out, ground=0)
    look_at(scene([(P["EilBord" + k], (i * 2.6, 0, 0)) for i, k in enumerate(BORDEN)] + [(P["EilPijl"], (0, 0, 0))]), {"eil_borden": ((9.1, -13, 2.6), (9.1, 0, 2.4), 78)}, out, ground=0)
    look_at(scene([(P["EilBoomPaal"], (0, 0, 0)), (P["EilBoom"], (0, 0, 1.05)), (P["EilBoomLamp"], (-.28, .16, 2.59)), (P["EilBoomLamp"], (.28, .16, 2.59))]), {"eil_boom": ((-1.5, -7, 2.0), (1.6, 0, 2.2), 64)}, out, ground=0)
    look_at(scene([(P["EilPoortVlieg"], (0, 0, 0)), (P["EilVlieger"], (0, 0, 9.6))]), {"eil_poort_vlieg": ((-26, 4, 2.6), (0, 0, 6), 62)}, out, ground=0)
    look_at(scene([(P["EilPoortBal"], (0, 0, 0))]), {"eil_poort_bal": ((-24, 4, 2.6), (0, 0, 6), 62)}, out, ground=0)
    look_at(scene([(P["EilPoortKermis"], (0, 0, 0)), (P["EilPoortRad"], (0, 0, 12.0))]), {"eil_poort_kermis": ((-26, 5, 2.6), (0, 0, 7), 66)}, out, ground=0)
    look_at(scene([(P["EilBeker"], (0, 0, 0)), (P["EilBal"].moved(scale=2.3), (0, 0, 6.9)), (P["EilBalLamp"], (-5, -3, 0)), (P["EilBalLamp"], (5, -3, 0)), (P["EilLicht"], (1.5, -5, 0))]), {"eil_beker": ((-5, -15, 2.2), (0, 0, 4.2), 60)}, out, ground=0)
    look_at(scene([(P["EilBoog"], (0, 0, 0)), (P["EilBoog"], (24, 0, 0))]), {"eil_boog": ((-15, 3, 2.4), (0, 0, 3.8), 64)}, out, ground=0)
