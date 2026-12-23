"""The space station "Sterrenhuis": five round rooms and two tunnels that are really hollow, with soft walls in colours, windows, a garden, bunks and a play room; the long
truss with its wings of sun cells, the port for the capsule, three doors with a skin of light. And what floats there: balls, bears, a banana, a duck, a book, helpers,
and the sledge for two. Metres from the middle of the station (x east, y south, z up); every wall lies where ruimteplan.py has it."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import ruimteplan as M
from kade import smooth
from vlucht import letters, poot, plaatje, vorm, opvlak, ster, WIT, ZWART
ROOD, BLAUW, ZEE, ZON, GROEN, PAARS = "#e4452b", "#17386b", "#3f7fb8", "#f3b61f", "#4aa85a", "#8a5fc0"
W = M.WALL
B = M.BALLS
KLEUR = dict(hal="#f4f1e8", koepel=ZEE, tuin=GROEN, speel=ZON, kajuit=PAARS)


STAP = PI / 80                                                              # one row of faces on the balls


def raam(richting, hoek):
    return unit(np.asarray(richting, float)), hoek


# windows: direction seen from the middle of the ball, half their angle
RAMEN = dict(
    hal=[raam((sx, sy, .62), .19) for sx in (-1, 1) for sy in (-1, 1)] + [raam((sx, sy, -.80), .19) for sx in (-1, 1) for sy in (-1, 1)],
    koepel=[raam((-1, 0, -.62), 1.02)],
    tuin=[raam((.35, 0, 1), .92)],
    speel=[raam((sx, .25, s), .20) for sx in (-1, 1) for s in (-.35, .55)],
    kajuit=[raam((sx, -.18, .22), .24) for sx in (-1, 1)])
# what goes through the wall of a ball: axis (0 x, 1 y, 2 z), which side, radius
GANG = dict(hal=[(0, -1, 3.2), (0, 1, 3.2), (1, -1, 3.0), (1, 1, 3.0), (2, 1, 1.75)], koepel=[(0, 1, 3.2)], tuin=[(0, -1, 3.2)], speel=[(1, -1, 3.0), (1, 1, 1.75)], kajuit=[(1, 1, 3.0), (1, -1, 1.75)])


def mond(bal, R, as_, kant, r, phi):
    """The edge where a tunnel of radius r meets the ball of radius R: points for the angles phi round the axis (the tunnels lie on the axes of the station)."""
    c = np.array(bal[:3], float)
    o = [k for k in range(3) if k != as_]
    P = np.zeros((len(phi), 3))
    P[:, o[0]], P[:, o[1]] = r * np.cos(phi), r * np.sin(phi)
    P[:, as_] = c[as_] + kant * np.sqrt(np.maximum(R * R - (P[:, o[0]] - c[o[0]]) ** 2 - (P[:, o[1]] - c[o[1]]) ** 2, 0))
    return P


def bol(p, naam, buiten, mat, kleur, n=160):
    """The wall of a room, from the inside or from the outside, with clean holes for tunnels and windows. kleur(directions) gives a colour for every face."""
    bal = B[naam]
    c, R = np.array(bal[:3], float), bal[3] + (W if buiten else 0)
    m = n // 2
    t, a = np.linspace(-PI / 2, PI / 2, m + 1), np.linspace(0, 2 * PI, n + 1)
    V = np.stack([np.cos(t)[:, None] * np.cos(a), np.cos(t)[:, None] * np.sin(a), np.broadcast_to(np.sin(t)[:, None], (m + 1, n + 1))], 2).reshape(-1, 3)
    P = c + V * R
    stap = 2 * PI * R / n
    i, j = np.meshgrid(np.arange(m), np.arange(n), indexing="ij")
    i, j = i.ravel(), j.ravel()
    q = np.stack([i * (n + 1) + j, i * (n + 1) + j + 1, (i + 1) * (n + 1) + j + 1, (i + 1) * (n + 1) + j], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    weg = np.zeros(len(T), bool)
    for as_, kant, r in GANG[naam]:
        r_ = r + (W if buiten else 0) if r > 2 else r + (.35 if buiten else 0)
        o = [k for k in range(3) if k != as_]
        side = (P[:, as_] - c[as_]) * kant > 0
        rho = np.hypot(P[:, o[0]], P[:, o[1]])
        near = side & (np.abs(rho - r_) < stap * .56)
        if near.any():
            P[near] = mond(bal, R, as_, kant, r_, np.arctan2(P[near][:, o[1]], P[near][:, o[0]]))
        Q = P[T].mean(1)
        weg |= ((Q[:, as_] - c[as_]) * kant > 0) & (np.hypot(Q[:, o[0]], Q[:, o[1]]) < r_ - 1e-3)
    for d, hoek in RAMEN[naam]:
        D = unit(P - c)
        ang = np.arccos(np.clip(D @ d, -1, 1))
        near = np.abs(ang - hoek) < 2 * PI / n * .56
        e = unit(D[near] - (D[near] @ d)[:, None] * d)
        P[near] = c + R * (math.cos(hoek) * d + math.sin(hoek) * e)
        Q = unit(P[T].mean(1) - c)
        weg |= np.arccos(np.clip(Q @ d, -1, 1)) < hoek - 1e-3
    T = T[~weg]
    s = np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1)
    T = T[s > 1e-5]
    N = unit(P[T] - c)
    D = unit(P[T].mean(1) - c)
    if not buiten:
        T, N = T[:, ::-1], -N[:, ::-1]
    p.add(mat, P, T, N, None, kleur(D))
    return p


def tint(D, col):
    return np.broadcast_to(rgb(col), (len(D), 4)).copy()


def cirkel_op(naam, d, hoek, dr=0., n=72):
    c, R = np.array(B[naam][:3], float), B[naam][3] + dr
    d = unit(np.asarray(d, float))
    e = unit(np.cross(d, (0, 0, 1.0) if abs(d[2]) < .9 else (1.0, 0, 0)))
    f = np.cross(d, e)
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    return c + R * (math.cos(hoek) * d + math.sin(hoek) * (np.cos(a)[:, None] * e + np.sin(a)[:, None] * f))


def boog(naam, d0, d1, dr=0., n=24):
    """Points along the wall from one direction to another."""
    c, R = np.array(B[naam][:3], float), B[naam][3] + dr
    d0, d1 = unit(np.asarray(d0, float)), unit(np.asarray(d1, float))
    w = math.acos(max(-1, min(1, float(d0 @ d1))))
    s = np.linspace(0, 1, n)[:, None]
    return c + R * (np.sin((1 - s) * w) * d0 + np.sin(s * w) * d1) / math.sin(w)


def buis(p, as_, r, van, tot, buiten, mat, col, n=72, uv=None):
    """A tunnel between two edges: van and tot are functions phi -> points."""
    phi = np.linspace(0, 2 * PI, n + 1)[:-1]
    A, Z = van(phi), tot(phi)
    k = 25
    s = np.linspace(0, 1, k)[:, None, None]
    P = A[None] * (1 - s) + Z[None] * s
    flat_ = P.reshape(-1, 3)
    i, j = np.meshgrid(np.arange(k - 1), np.arange(n), indexing="ij")
    i, j = i.ravel(), j.ravel()
    q = np.stack([i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    mid = flat_[T].mean(1)
    N = flat_[T].copy()
    N[..., as_] = 0
    N = unit(N)
    g = np.cross(flat_[T[:, 1]] - flat_[T[:, 0]], flat_[T[:, 2]] - flat_[T[:, 0]])
    bad = np.einsum("ij,ij->i", g, N[:, 0]) * (1 if buiten else -1) < 0
    T[bad] = T[bad][:, ::-1]
    N[bad] = N[bad][:, ::-1]
    p.add(mat, flat_, T, N if buiten else -N, None, col(mid) if callable(col) else None if col is None else np.broadcast_to(rgb(col) if isinstance(col, str) else col, (len(T), 4)))
    return p


def ring(p, P, r, mat, col, seg=10):
    p.pipe(P, r, mat, col, seg, loop=True)


def pictogram(p, kind, at, right, up, s, lift=.0):
    f = lambda o, c, l: opvlak(p, np.asarray(o, float) * s, at, right, up, "laknieuw", c, lift + l)
    f(circle(0, 0, 1.0, 36), "#ffffff", 0)
    if kind == "tuin":
        f([(-.05, -.7), (.05, -.7), (.05, .1), (-.05, .1)], GROEN, .008)
        for q in (-1, 1):
            t = np.linspace(0, PI, 10)
            f(np.column_stack([q * (.05 + .55 * np.sin(t / 2) * np.cos(t / 2) * 2 * .6 + .25 * t / PI), -.1 + .6 * t / PI + .18 * np.sin(t)]), GROEN, .008)
    elif kind == "speel":
        f(circle(0, 0, .62, 30), ROOD, .008)
        f(circle(0, 0, .30, 24), ZON, .016)
    elif kind == "kajuit":
        a = np.linspace(-1.9, 1.9, 24)
        b = np.linspace(1.45, -1.45, 24)
        f(np.r_[np.column_stack([.62 * np.cos(a + PI), .62 * np.sin(a + PI)]), np.column_stack([.22 + .55 * np.cos(b + PI), .55 * np.sin(b + PI)])], PAARS, .008)
        f(ster(.18) + [.38, .28], ZON, .008)
    elif kind == "koepel":
        f(circle(0, 0, .66, 30), ZEE, .008)
        f(circle(-.2, .15, .24, 14, .18), GROEN, .016)
        f(circle(.26, -.24, .18, 14, .12), GROEN, .016)
    elif kind == "slee":
        f([(-.6, -.2), (.55, -.2), (.7, .1), (.2, .1), (0, .45), (-.45, .45), (-.5, .1), (-.6, .1)], ROOD, .008)
    elif kind == "huis":
        f([(-.5, -.5), (.5, -.5), (.5, .1), (.0, .6), (-.5, .1)], ROOD, .008)
        f([(-.13, -.5), (.13, -.5), (.13, -.1), (-.13, -.1)], "#ffffff", .016)


# ------------------------------------------------------------ inside
def binnen():
    p = Part()
    rng = np.random.default_rng(9)
    C = {k: np.array(v[:3], float) for k, v in B.items()}
    # -- the walls. Every room its own cloth: quilted sheets in stripes from pole to pole, a band of another colour round the middle
    def stof(licht, band_, vlek=None, vakken=16):
        L_, B_ = rgb(licht), rgb(band_)
        def f(D):
            a, t = np.arctan2(D[:, 1], D[:, 0]), np.arcsin(np.clip(D[:, 2], -1, 1))
            c = np.broadcast_to(L_, (len(D), 4)).copy()
            k = np.floor((a + PI) / (2 * PI) * vakken).astype(int)
            c[:, :3] *= np.where(k % 2 == 0, 1., .90)[:, None]
            c[(np.abs(t) < STAP * 3)] = B_
            if vlek is not None:
                for q in range(vakken):
                    m = (k == q) & (np.abs(t) >= STAP * 3)
                    c[m] = rgb(vlek[q % len(vlek)])
                    c[m, :3] *= np.where(np.floor((t[m] + PI / 2) / (STAP * 10)).astype(int) % 2 == 0, 1., .86)[:, None]
            return c
        return f
    bol(p, "hal", False, "fabric", stof("#f1ece0", "#e7b23c"))
    bol(p, "koepel", False, "fabric", stof("#c7d9e6", "#2f6ea6"))
    bol(p, "tuin", False, "fabric", stof("#e6eed8", "#5b9a4a"))
    bol(p, "speel", False, "fabric", stof("#ffffff", "#ffffff", ["#e4572e", "#f3b61f", "#58b09c", "#3f7fb8", "#e87ad8", "#8bc34a", "#f28a2a", "#8a5fc0"]))
    bol(p, "kajuit", False, "fabric", stof("#d9cfe8", "#6a4aa0"))
    # -- the tunnels: lockers with little doors between rings of light, a yellow rail to pull himself along
    def lang(as_, r, a_, b_, x0, x1):
        van = lambda ph: mond(B[a_], B[a_][3], as_, 1, r, ph)
        tot = lambda ph: mond(B[b_], B[b_][3], as_, -1, r, ph)
        def kl(Q):
            o = [k for k in range(3) if k != as_]
            ph = np.arctan2(Q[:, o[1]], Q[:, o[0]])
            c = np.broadcast_to(rgb("#eef0ec"), (len(Q), 4)).copy()
            k = np.floor((ph + PI) / (PI / 6)).astype(int)
            c[:, :3] *= np.where(k % 2 == 0, 1., .93)[:, None]
            c[np.abs(ph + PI / 2) < .35] = rgb("#5f7f92")                    # where the feet would be: a darker floor
            return c
        buis(p, as_, r, van, tot, False, "laknieuw", kl)
        o = [k for k in range(3) if k != as_]
        phi = np.linspace(0, 2 * PI, 73)[:-1]
        for x in np.arange(x0 + 1.6, x1 - 1.4, 2.6):
            Q = np.zeros((72, 3))
            Q[:, as_], Q[:, o[0]], Q[:, o[1]] = x, (r - .03) * np.cos(phi), (r - .03) * np.sin(phi)
            ring(p, Q, .07, "laknieuw", "#c9d1d4", 8)
        for x in np.arange(x0 + 2.9, x1 - 1.4, 5.2):
            Q = np.zeros((72, 3))
            Q[:, as_], Q[:, o[0]], Q[:, o[1]] = x, (r - .02) * np.cos(phi), (r - .02) * np.sin(phi)
            ring(p, Q, .06, "glow", rgb("#eaf6ff", 1.), 8)
        for w in (.62, PI - .62):                                           # rails
            Q = np.zeros((2, 3))
            Q[:, as_], Q[:, o[0]], Q[:, o[1]] = (x0 + .8, x1 - .8), (r - .32) * math.cos(w), (r - .32) * math.sin(w)
            p.cyl(Q[0], Q[1], .045, "laknieuw", SAFETY, 10)
            for x in np.arange(x0 + 1.4, x1 - .8, 1.9):
                q0, q1 = np.zeros(3), np.zeros(3)
                q0[as_] = q1[as_] = x
                q0[o[0]], q0[o[1]] = (r - .32) * math.cos(w), (r - .32) * math.sin(w)
                q1[o[0]], q1[o[1]] = r * math.cos(w), r * math.sin(w)
                p.cyl(q0, q1, .03, "laknieuw", SAFETY, 8)
        # the doors of the lockers, bent into the wall: a paw, a star, a ball on them
        kl2 = ["#f0b429", "#58b09c", "#e4572e", "#7fb0d8", "#d98ac0", "#9ac07a"]
        n = 0
        for x in np.arange(x0 + 1.6, x1 - 3.6, 2.6):
            for w in (1.15, 1.62, 2.02, -.25, -2.9, 3.05 + .35, .22):
                n += 1
                if rng.random() < .30:
                    continue
                wd = .17 * r / 3.
                ph = np.linspace(w - wd, w + wd, 7)
                xs = np.linspace(x + .45, x + 2.15, 5)
                rr = r - .05
                P = np.zeros((7, 5, 3))
                P[..., as_], P[..., o[0]], P[..., o[1]] = xs[None], rr * np.cos(ph)[:, None], rr * np.sin(ph)[:, None]
                g = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0])
                mid = P[3, 2].copy()
                mid[as_] = 0
                p.sheet(P, "laknieuw", kl2[n % 6], None, True, flip=bool(g @ mid > 0))
                h0, h1 = P[2, 3].copy(), P[4, 3].copy()
                in_ = -unit(mid) * .05
                p.cyl(h0 + in_, h1 + in_, .022, "staal", "#7d8489", 8)
    lang(0, 3.2, "koepel", "hal", -23.2, -5.6)
    lang(0, 3.2, "hal", "tuin", 5.6, 23.0)
    lang(1, 3.0, "kajuit", "hal", -18.0, -5.8)
    lang(1, 3.0, "hal", "speel", 5.8, 19.6)
    # -- a collar of colour round every opening, with a ring of light in it: he knows by it where he goes
    phi = np.linspace(0, 2 * PI, 97)[:-1]
    kleur_van = {("hal", 0, -1): ZEE, ("hal", 0, 1): GROEN, ("hal", 1, -1): PAARS, ("hal", 1, 1): ZON, ("hal", 2, 1): ROOD}
    for naam, lst in GANG.items():
        for as_, kant, r in lst:
            c = kleur_van.get((naam, as_, kant), "#f4f1e8" if r > 2 else ROOD)
            Q = mond(B[naam], B[naam][3], as_, kant, r, phi)
            ring(p, Q, .20, "laknieuw", c, 12)
            q = Q.copy()
            q[:, as_] -= kant * .17
            ring(p, q, .045, "glow", rgb(c if c != "#f4f1e8" else "#fff2d6", 1.), 8)
    # signs at the openings of the hall
    for as_, kant, kind in ((0, -1, "koepel"), (0, 1, "tuin"), (1, -1, "kajuit"), (1, 1, "speel")):
        for s_ in (-1, 1):
            d = np.zeros(3)
            d[as_] = kant * .80
            d[1 - as_] = s_ * .60
            d = unit(d + [0, 0, .06])
            at = C["hal"] + d * (6.6 - .06)
            right = unit(np.cross((0, 0, 1.0), d)) * -1.
            up = unit(np.cross(right, d)) if np.cross(right, d)[2] > 0 else -unit(np.cross(right, d))
            if np.cross(up, right) @ d > 0:
                right = -right
            pictogram(p, kind, at, right, up, .62)
    at = C["hal"] + np.array([1.1, 2.6, 5.9])
    # -- frames of the windows
    for naam, lst in RAMEN.items():
        for d, hoek in lst:
            ring(p, cirkel_op(naam, d, hoek, .02), .13 if hoek < .5 else .22, "laknieuw", "#f7f5ee" if naam != "tuin" else "#e9f0e0", 12)
            if hoek < .5:
                for q in cirkel_op(naam, d, hoek + .035, -.05, 12):
                    p.ball(q, .035, "staal", "#aeb4b8", 8, 4)
    # -- rails that run through the hall from door to door, and round every room
    for a in (PI / 4, 3 * PI / 4, -PI / 4, -3 * PI / 4):
        L_ = boog("hal", (math.cos(a - .42), math.sin(a - .42), -.14), (math.cos(a + .42), math.sin(a + .42), -.14), -.30, 14)
        p.pipe(L_, .045, "laknieuw", SAFETY, 10)
        for q in (L_[1], L_[7], L_[-2]):
            p.cyl(q, C["hal"] + unit(q - C["hal"]) * 6.6, .03, "laknieuw", SAFETY, 8)
    # -- the hall: in the middle of the floor the hatch to the capsule with a ring of lamps and an arrow of light; on the ceiling a crown of lamps
    z = -math.sqrt(6.6 ** 2 - 1.6 ** 2)
    p.lathe([(1.70, -.10), (1.70, .16), (1.45, .22), (1.45, .06)], "laknieuw", ROOD, 48, (0, 0, z))
    p.lathe([(1.45, .06), (.001, .10)], "staal", "#c8ccd0", 48, (0, 0, z))
    for k in range(12):
        a = k * PI / 6
        p.ball((1.58 * math.cos(a), 1.58 * math.sin(a), z + .20), .06, "bordlicht", "#ffd24a", 10, 5)
    q = Part()
    pictogram(q, "huis", (0, 0, 0), (1, 0, 0), (0, 1, 0), .95)
    F_ = rotx(0)
    for P_, T_, N_, U_, C_ in [c for l in q.pack().mats.values() for c in l]:
        p.add("laknieuw", P_ * [1, -1, -1] + [0, 0, z + .13], T_, N_ * [1, -1, -1], None, C_)
    a = np.linspace(0, 2 * PI, 61)[:-1]
    for r_, zz in ((2.5, 5.9), (3.4, 5.4)):
        ring(p, np.column_stack([r_ * np.cos(a), r_ * np.sin(a), a * 0 + zz]), .07, "glow", rgb("#fff4dc", 1.), 8)
    # photographs and drawings of whoever was here, pinned up between the doors and the windows
    def aan(naam, a, el, dr=.07):
        """A place on the wall of a room, with which way is right and up for who looks at it from inside."""
        d = np.array([math.cos(a) * math.cos(el), math.sin(a) * math.cos(el), math.sin(el)])
        right = unit(np.cross((0, 0, 1.0), d))
        up = np.cross(d, right)
        if np.cross(up, right) @ d > 0:
            right = -right
        return C[naam] + d * (B[naam][3] - dr), right, unit(up)
    for k in range(24):
        a = PI / 4 + (k % 4) * PI / 2 + (.32 if k // 4 % 2 else -.32) * (1 if k < 16 else 1.6)
        el = (.50, .50, -.52, -.52, .92, .92)[k // 4] + rng.uniform(-.03, .03)
        at, right, up = aan("hal", a, el)
        w = rng.uniform(-.14, .14)
        right, up = right * math.cos(w) + up * math.sin(w), up * math.cos(w) - right * math.sin(w)
        opvlak(p, rrect(-.34, .34, -.25, .25, .02), at, right, up, "paint", "#fffdf4", 0)
        f = lambda o, c, l: opvlak(p, o, at, right, up, "paint", c, l)
        q = k % 6
        f(rrect(-.31, .31, -.06, .22, .01), ["#8fc4e8", "#24365e", "#ffd9a0", "#8fc4e8", "#bfe3f4", "#24365e"][q], .006)
        f(rrect(-.31, .31, -.22, -.06, .01), ["#7fbf5a", "#8d8983", "#e8cf8a", "#3f8fc0", "#ffffff", "#8d8983"][q], .006)
        if q in (0, 2):                                                      # a house with a sun
            f([(-.20, -.12), (.02, -.12), (.02, .03), (-.09, .12), (-.20, .03)], ROOD, .012)
            f(circle(.19, .13, .055, 14), "#ffd24a", .012)
        elif q == 1:                                                         # the rocket
            f([(-.04, -.10), (.04, -.10), (.04, .08), (0, .17), (-.04, .08)], "#ffffff", .012)
            f([(-.03, -.10), (.03, -.10), (0, -.19)], "#ff9a3c", .012)
        elif q == 3:                                                         # a whale
            f(circle(0, -.07, .13, 20, .0), "#2f5f9a", .012)
            f([(.10, -.07), (.24, .04), (.20, -.10), (.24, -.16)], "#2f5f9a", .012)
        elif q == 4:                                                         # a dog
            for o in poot(0, 0, .16):
                f(o, "#8a5a34", .012)
        else:                                                                # the cheese with the mice
            f(circle(-.02, .03, .10, 18), "#f6c338", .012)
            for x_, y_ in ((-.06, .05), (.02, .0), (.01, .08)):
                f(circle(x_, y_, .018, 8), "#b98a22", .018)
        opvlak(p, circle(0, .235, .022, 10), at, right, up, "gloss", [ROOD, ZEE, ZON][k % 3], .02)
    # stars and moons on the walls of the cabin, paws and stars in the band of the play room
    for k in range(40):
        a, el = k * 2.39996, math.asin(-.92 + 1.84 * ((k * .7548) % 1))
        d = np.array([math.cos(a) * math.cos(el), math.sin(a) * math.cos(el), math.sin(el)])
        if abs(d[1]) > .70 or abs(el) < .20 or any(math.acos(max(-1, min(1, float(d @ v)))) < h + .10 for v, h in RAMEN["kajuit"]) or (d[1] > .30 and abs(d[0]) > .5):
            continue
        at, right, up = aan("kajuit", a, el, .035)
        opvlak(p, ster(.12 + .10 * ((k * .37) % 1)), at, right, up, "glowpaint", rgb("#fff0b8", .5), 0)
    for k in range(16):
        a = k * PI / 8 + .02
        if abs(math.sin(a)) > .85:
            continue
        at, right, up = aan("speel", a, 0., .035)
        if k % 2:
            opvlak(p, ster(.30), at, right, up, "fabric", ["#e4572e", "#f3b61f", "#58b09c", "#3f7fb8"][k // 2 % 4], 0)
        else:
            for o in poot(0, 0, .30):
                opvlak(p, o, at, right, up, "fabric", ["#e87ad8", "#3f7fb8", "#8bc34a", "#f28a2a"][k // 2 % 4], 0)
    # -- the dome that looks at the islands: ribs, a cushioned bench, a telescope, a globe
    d0, h0 = RAMEN["koepel"][0]
    e = unit(np.cross(d0, (0, 1.0, 0)))
    f_ = np.cross(d0, e)
    for k in range(6):
        a = k * PI / 3 + PI / 6
        s = math.cos(a) * e + math.sin(a) * f_
        L_ = boog("koepel", math.cos(.36) * d0 + math.sin(.36) * s, math.cos(h0) * d0 + math.sin(h0) * s, .10, 12)
        p.pipe(L_, .085, "laknieuw", "#f7f5ee", 10)
    ring(p, cirkel_op("koepel", d0, .36, .10, 48), .085, "laknieuw", "#f7f5ee", 10)
    ring(p, cirkel_op("koepel", d0, h0 + .10, -.10), .05, "glow", rgb("#8fd0ff", .9), 8)
    for k in range(9):
        a = -1.0 + 2.0 * k / 8
        s = unit(np.array([math.cos(PI + a * 1.15 + PI) * .55, math.sin(a * 1.15) * .95, .60]))
        at = C["koepel"] + unit(np.array([.35, 1.55 * a, .78])) * 6.05
        p.ball(at, .30, "fabric", [ZON, ROOD, ZEE, "#f4f1e8"][k % 4], 16, 8)
    # -- the garden: a round lawn on earth, beds with flowers, an apple tree, strawberries that hang from the wall, a watering can with a whale's face
    g = np.array([29, 0, -3.4])
    r = 5.62
    a = np.linspace(0, 2 * PI, 73)
    rr = np.array([0.001, 1.5, 3.0, 4.4, 5.2, r])
    hh = np.array([.16, .15, .10, .05, .02, .0])
    P = np.stack([g[0] + rr[:, None] * np.cos(a), g[1] + rr[:, None] * np.sin(a), g[2] + np.broadcast_to(hh[:, None], (6, 73))], 2)
    p.sheet(P, "turf", "#6fae4a", None, True, flip=True)
    ring(p, np.column_stack([g[0] + (r - .02) * np.cos(a[:-1]), g[1] + (r - .02) * np.sin(a[:-1]), a[:-1] * 0 + g[2] + .06]), .16, "wood", "#b98d62", 10)
    for k in range(170):
        w, q = rng.random() * 2 * PI, 5.2 * math.sqrt(rng.random())
        x, y = g[0] + q * math.cos(w), q * math.sin(w)
        if math.hypot(x - 31.6, y + 2.4) < .7 or (x < 26.2 and abs(y) < 1.6):
            continue
        h = .16 + .22 * rng.random()
        z0 = g[2] + np.interp(q, rr, hh)
        c = ["#e4572e", "#f3b61f", "#e87ad8", "#8a5fc0", "#ffffff", "#ff9a3c"][rng.integers(6)]
        p.cyl((x, y, z0), (x + .03, y, z0 + h), .010, "paint", "#3f8a3a", 5)
        for j in range(5):
            b_ = j * 2 * PI / 5
            p.ball((x + .03 + .042 * math.cos(b_), y + .042 * math.sin(b_), z0 + h), .030, "paint", c, 6, 3)
        p.ball((x + .03, y, z0 + h + .012), .024, "paint", "#ffd24a" if c != "#f3b61f" else "#7a4a22", 6, 3)
    # the sunflower that is taller than he is, and looks up to the glass
    for x, y, h in ((25.6, 3.2, 2.2), (25.2, 2.5, 1.6), (26.4, 3.9, 1.9)):
        top = np.array([x + .25, y - .1, g[2] + h])
        p.pipe([(x, y, g[2]), (x - .04, y, g[2] + h * .5), top], .035, "paint", "#4c8a3a", 8)
        n_ = unit(np.array([.5, -.25, .85]))
        e_ = unit(np.cross(n_, (0, 1.0, 0)))
        f2 = np.cross(n_, e_)
        for j in range(16):
            b_ = j * 2 * PI / 16
            dd = math.cos(b_) * e_ + math.sin(b_) * f2
            p.ball(top + dd * .20, .062, "paint", "#ffc21e" if j % 2 else "#ffab1a", 7, 4)
        p.ball(top + n_ * .01, .15, "paint", "#5f3a1c", 14, 7)
        for s in (-1, 1):
            p.ball((x + s * .16, y, g[2] + h * .42), .10, "leaf" if False else "paint", "#5aa045", 8, 4)
    # the apple tree
    t0 = np.array([31.6, -2.4, g[2]])
    p.pipe([t0, t0 + [.05, .05, .7], t0 + [-.10, .08, 1.35], t0 + [.05, .02, 1.9]], .10, "bark", "#7a5a3c", 10)
    for k in range(5):
        w = k * 1.26
        p.pipe([t0 + [0, .05, 1.2 + .1 * k], t0 + [.5 * math.cos(w), .5 * math.sin(w), 1.75 + .1 * k], t0 + [.85 * math.cos(w), .85 * math.sin(w), 2.0 + .12 * k]], .045, "bark", "#7a5a3c", 8)
    for k in range(26):
        w, q = rng.random() * 2 * PI, 1.0 * math.sqrt(rng.random())
        at = t0 + [q * math.cos(w), q * math.sin(w), 2.25 + .55 * rng.random() - .3 * q]
        p.ball(at, .30 + .10 * rng.random(), "paint", ["#4f9a3f", "#5fae4a", "#478c3a"][k % 3], 9, 5)
        if k % 2 == 0:
            p.ball(at + unit(np.array([math.cos(w), math.sin(w), -.2])) * .36, .075, "gloss", "#e4342b", 10, 5)
    # pots with strawberries round the wall
    for k in range(12):
        w = -2.3 + 4.6 * k / 11
        d = unit(np.array([math.cos(w), math.sin(w), -.12]))
        at = C["tuin"] + d * 6.75
        p.lathe([(.12, -.18), (.22, .10), (.24, .12), (.20, .12), (.001, .08)], "gloss", ["#d8733a", "#f0b429", "#58b09c"][k % 3], 16, at)
        for j in range(9):
            b_ = rng.random() * 2 * PI
            e2 = at + [.26 * math.cos(b_), .26 * math.sin(b_), .10 - .30 * rng.random()]
            p.pipe([at + [0, 0, .12], at + [.16 * math.cos(b_), .16 * math.sin(b_), .24], e2], .012, "paint", "#4c9a4a", 5)
            p.ball(e2, .05, "gloss" if j % 3 == 0 else "paint", "#e4342b" if j % 3 == 0 else "#5aa84a", 8, 4)
    for k in range(4):                                                        # ribs under the glass, with lamps for the plants
        a = k * PI / 4
        d1, h1 = RAMEN["tuin"][0]
        e1 = unit(np.cross(d1, (0, 1.0, 0)))
        f1 = np.cross(d1, e1)
        s = math.cos(a) * e1 + math.sin(a) * f1
        for t in (-1, 1):
            p.pipe(boog("tuin", math.cos(.22) * d1 + math.sin(.22) * s * t, math.cos(h1) * d1 + math.sin(h1) * s * t, .10, 12), .075, "laknieuw", "#e9f0e0", 10)
    ring(p, cirkel_op("tuin", d1, .22, .10, 40), .075, "laknieuw", "#e9f0e0", 10)
    ring(p, cirkel_op("tuin", d1, h1 + .07, -.12), .05, "glow", rgb("#ffe9b0", 1.), 8)
    # -- the play room: lamps in the wall that change their colour when he pushes the great button, nets, a hoop
    for k in range(44):
        t = -1.2 + 2.4 * ((k * .618) % 1)
        w = k * 2.39996
        d = np.array([math.cos(t) * math.cos(w), math.cos(t) * math.sin(w), math.sin(t)])
        if abs(d[1]) > .80 or any(math.acos(max(-1, min(1, float(d @ v)))) < h + .10 for v, h in RAMEN["speel"]):
            continue
        at = C["speel"] + d * 6.38
        p.ball(at, .19, "glowpaint", rgb(["#ff5a3a", "#ffd24a", "#58d08a", "#58b0ff", "#ff8ad8"][k % 5], 1.), 14, 7)
    hoop = C["speel"] + np.array([0, 0, 5.2])
    ring(p, np.column_stack([hoop[0] + .8 * np.cos(a_ := np.linspace(0, 2 * PI, 41)[:-1]), hoop[1] + .8 * np.sin(a_), a_ * 0 + hoop[2]]), .06, "laknieuw", ROOD, 10)
    for k in range(12):
        w = k * PI / 6
        p.cyl(hoop + [.8 * math.cos(w), .8 * math.sin(w), 0], hoop + [.45 * math.cos(w + .3), .45 * math.sin(w + .3), -.7], .014, "touw", "#f4f1e8", 5)
        p.cyl(hoop + [.8 * math.cos(w), .8 * math.sin(w), 0], hoop + [.45 * math.cos(w - .3), .45 * math.sin(w - .3), -.7], .014, "touw", "#f4f1e8", 5)
    for w in (.4, 2.0, 3.6, 5.2):
        p.cyl(hoop + [.8 * math.cos(w), .8 * math.sin(w), 0], hoop + [1.6 * math.cos(w), 1.6 * math.sin(w), .75], .03, "laknieuw", ROOD, 8)
    # -- the cabin: sleeping bags on the wall with a lamp and a photograph each: his own, his friend's, the dog's basket with a bone, the bear's little one
    for k, (w, el, c, s) in enumerate(((.55, .1, "#e4572e", 1.), (PI - .55, .1, "#3f7fb8", 1.), (.60, -.62, "#8a5fc0", .62), (PI - .60, -.62, "#f3b61f", .5))):
        d = unit(np.array([math.cos(w) * math.cos(el), .22 * 0 + math.sin(w) * math.cos(el) * .55, math.sin(el)]))
        d = unit(np.array([math.copysign(1., math.cos(w)) * .80, .58, el]))
        at = C["kajuit"] + d * 5.12
        right = -unit(np.cross((0, 0, 1.0), d))
        up = unit(np.cross(right, d))
        up = up if up[2] > 0 else -up
        if np.cross(up, right) @ d > 0:
            right = -right
        n_ = -d
        Rm = np.column_stack([right, up, n_])
        if np.linalg.det(Rm) < 0:
            Rm[:, 0] *= -1
        q = Part()
        u, v = np.linspace(-1, 1, 17), np.linspace(-1, 1, 25)
        wide = .42 * s * (1 - .25 * np.abs(v) ** 3)
        P = np.stack([u[:, None] * wide[None], np.broadcast_to(v[None] * 1.0 * s, (17, 25)), .24 * s * np.sqrt(np.maximum(0, 1 - u ** 2))[:, None] * np.sqrt(np.maximum(0, 1 - np.abs(v) ** 6))[None] + .02], 2)
        col = np.zeros((16, 24, 4), F)
        for j in range(24):
            col[:, j] = rgb(c if j < 17 else "#f7f1e3")
            col[:, j, :3] *= 1. if j % 3 else .82
        g_ = np.cross(P[9, 12] - P[8, 12], P[8, 13] - P[8, 12])
        q.sheet(P, "fabric", col, None, True, flip=bool(g_[2] < 0))
        if k == 2:
            for o in poot(0, -.1, .20):
                opvlak(q, o, (0, 0, .26 * s), (1, 0, 0), (0, 1, 0), "fabric", "#ffffff", .012)
        p.put(q, [at], R=Rm)
        p.ball(at + up * (1.15 * s) + n_ * .10, .08, "glow", rgb("#ffd9a0", 1.), 12, 6)
        opvlak(p, rrect(-.20, .20, -.15, .15, .02), at + right * (.75 * s + .1) + up * .35 - d * .02, right, up, "paint", "#fffdf4", .0)
        opvlak(p, circle(0, 0, .09, 18), at + right * (.75 * s + .1) + up * .35 - d * .02, right, up, "paint", [ZEE, ROOD, "#b9783c", ZON][k], .008)
    return p


# ------------------------------------------------------------ outside
def buiten():
    p = Part()
    C = {k: np.array(v[:3], float) for k, v in B.items()}
    wit, grijs = rgb("#eceeea"), rgb("#cfd4d5")
    # Quilted blankets: every sheet almost white, each a breath warmer, cooler or darker than the next. (A chequer of white and grey looked like a missing texture.)
    dek = np.random.default_rng(41)
    lap = np.column_stack([dek.uniform(.93, 1., 600)] * 3) * (1 + np.outer(dek.uniform(-.012, .018, 600), [1., .2, -1.]))
    def huid(streep, vakken=20):
        S_ = rgb(streep)
        van = int(dek.integers(0, 200))
        def f(D):
            a, t = np.arctan2(D[:, 1], D[:, 0]), np.arcsin(np.clip(D[:, 2], -1, 1))
            k = np.floor((a + PI) / (2 * PI) * vakken).astype(int)
            m = np.floor((t + PI / 2) / (PI / 10)).astype(int)
            c = np.broadcast_to(wit, (len(D), 4)).astype(F).copy()
            c[:, :3] *= lap[(van + k * 11 + m) % 600]
            c[(np.abs(t) < STAP * 2)] = S_
            return c
        return f
    for naam, kl in KLEUR.items():
        bol(p, naam, True, "laknieuw", huid(kl if naam != "hal" else ROOD))
        for t in np.linspace(-1.1, 1.1, 5):                                 # seams with rivets
            r = (B[naam][3] + W) * math.cos(t) + .01
            a = np.linspace(0, 2 * PI, 97)[:-1]
            Q = C[naam] + np.column_stack([r * np.cos(a), r * np.sin(a), a * 0 + (B[naam][3] + W) * math.sin(t)])
            vrij = np.ones(len(Q), bool)
            for as_, kant, r_ in GANG[naam]:
                o = [k for k in range(3) if k != as_]
                vrij &= ~(((Q[:, as_] - C[naam][as_]) * kant > 0) & (np.hypot(Q[:, o[0]], Q[:, o[1]]) < r_ + W + .1))
            for d, h in RAMEN[naam]:
                vrij &= np.arccos(np.clip(unit(Q - C[naam]) @ d, -1, 1)) > h + .02
            i = 0
            while i < len(Q):
                if vrij[i]:
                    j = i
                    while j + 1 < len(Q) and vrij[j + 1]:
                        j += 1
                    if j - i > 2:
                        p.pipe(Q[i:j + 1], .035, "staal", "#9aa3a8", 6, caps=False)
                    i = j
                i += 1
    def lang(as_, r, a_, b_, x0, x1, streep):
        van = lambda ph: mond(B[a_], B[a_][3] + W, as_, 1, r + W, ph)
        tot = lambda ph: mond(B[b_], B[b_][3] + W, as_, -1, r + W, ph)
        o = [k for k in range(3) if k != as_]
        def kl(Q):
            ph = np.arctan2(Q[:, o[1]], Q[:, o[0]])
            c = np.broadcast_to(wit, (len(Q), 4)).astype(F).copy()
            c[:, :3] *= lap[(np.floor((ph + PI) / (PI / 8)).astype(int) * 11 + np.floor((Q[:, as_] - x0) / 2.1).astype(int) * 7 + as_ * 90 + 300) % 600]
            return c
        buis(p, as_, r + W, van, tot, True, "laknieuw", kl, 216)                 # fine enough that the edge of its own shadow is no saw
        phi = np.linspace(0, 2 * PI, 73)[:-1]
        for k, x in enumerate(np.arange(x0 + 1.4, x1 - 1.0, 2.1)):
            Q = np.zeros((72, 3))
            Q[:, as_], Q[:, o[0]], Q[:, o[1]] = x, (r + W + .02) * np.cos(phi), (r + W + .02) * np.sin(phi)
            ring(p, Q, .11, "laknieuw" if k % 3 else "goud", "#b9c0c4" if k % 3 else "#ffffff", 8)
        for w in (.9, PI - .9, -1.2, -PI + 1.2):                             # handrails along it for whoever works outside
            Q = np.zeros((2, 3))
            Q[:, as_], Q[:, o[0]], Q[:, o[1]] = (x0 + 1.0, x1 - 1.0), (r + W + .34) * math.cos(w), (r + W + .34) * math.sin(w)
            p.cyl(Q[0], Q[1], .05, "laknieuw", SAFETY, 8)
    lang(0, 3.2, "koepel", "hal", -23.0, -6.0, ZEE)
    lang(0, 3.2, "hal", "tuin", 6.0, 22.6, GROEN)
    lang(1, 3.0, "kajuit", "hal", -17.6, -6.2, PAARS)
    lang(1, 3.0, "hal", "speel", 6.2, 19.0, ZON)
    # -- the three doors: a tunnel of its own with a ring of lamps; the skin of light is glass (in SterGlas)
    phi = np.linspace(0, 2 * PI, 61)[:-1]
    for (x0, y0, z0, x1, y1, z1, r), naam in zip(M.DOORS, ("kajuit", "hal", "speel")):
        A, Z = np.array([x0, y0, z0], float), np.array([x1, y1, z1], float)
        as_ = int(np.argmax(np.abs(Z - A)))
        kant = int(np.sign((Z - A)[as_]))
        o = [k for k in range(3) if k != as_]
        def rand_(ph, r_, x):
            Q = np.zeros((len(ph), 3))
            Q[:, as_], Q[:, o[0]], Q[:, o[1]] = x, r_ * np.cos(ph), r_ * np.sin(ph)
            return Q
        buis(p, as_, r, lambda ph: mond(B[naam], B[naam][3], as_, kant, r, ph), lambda ph: rand_(ph, r, Z[as_]), False, "laknieuw", "#f3efe4")
        buis(p, as_, r + .35, lambda ph: mond(B[naam], B[naam][3] + W, as_, kant, r + .35, ph), lambda ph: rand_(ph, r + .35, Z[as_]), True, "laknieuw", "#e4e7e6")
        e0, e1 = rand_(phi, r, Z[as_]), rand_(phi, r + .35, Z[as_])
        P = np.stack([e0, e1], 1)
        g = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0])
        p.sheet(P, "laknieuw", ROOD, None, False, closed_u=True, flip=bool(g[as_] * kant < 0))
        ring(p, rand_(phi, r + .18, Z[as_] + kant * .03), .10, "glow", rgb("#7fffc0", 1.), 10)
        ring(p, rand_(phi, r + .38, Z[as_] - kant * 1.2), .10, "laknieuw", SAFETY, 10)
        for k in range(8):
            a = k * PI / 4 + .2
            p.ball(rand_(np.array([a]), r + .42, Z[as_] - kant * .45)[0], .11, "knipper", "#ffb01e", 10, 5)
        for s in (-1, 1):                                                   # a bow to hold on to
            q0 = rand_(np.array([s * .5, s * .5]), r + .75, Z[as_])
            q0[1, as_] -= kant * 2.6
            p.pipe([rand_(np.array([s * .5]), r + .3, Z[as_] - kant * .1)[0], q0[0], q0[1], rand_(np.array([s * .5]), r + .3, Z[as_] - kant * 2.8)[0]], .05, "laknieuw", SAFETY, 8)
    # -- frames of the windows, with lids that stand open
    for naam, lst in RAMEN.items():
        for d, hoek in lst:
            ring(p, cirkel_op(naam, d, hoek + .015, W), .14 if hoek < .5 else .24, "laknieuw", ZON if hoek < .5 else "#f7f5ee", 12)
    d0, h0 = RAMEN["koepel"][0]
    for k in range(6):                                                      # six shutters round the dome, folded open like petals
        e = unit(np.cross(d0, (0, 1.0, 0)))
        f_ = np.cross(d0, e)
        a = k * PI / 3 + PI / 6
        s = math.cos(a) * e + math.sin(a) * f_
        t = -math.sin(a) * e + math.cos(a) * f_
        base = C["koepel"] + 6.95 * (math.cos(h0 + .06) * d0 + math.sin(h0 + .06) * s)
        out = unit(s * .75 + d0 * .65)
        u_ = np.array([(-2.2, 0), (2.2, 0), (1.3, 3.1), (-1.3, 3.1)])
        n_ = unit(np.cross(t, out))
        P = np.array([base + t * x + out * y for x, y in u_])
        for sg, cc in ((1, "#e9ece9"), (-1, "#e7b23c")):
            Q = P + n_ * .06 * sg
            T = np.array([(0, 1, 2), (0, 2, 3)])
            nn = np.cross(Q[1] - Q[0], Q[2] - Q[0])
            p.add("laknieuw", Q, T if nn @ n_ * sg > 0 else T[:, ::-1], None, None, rgb(cc))
        for i in range(4):
            Q = np.array([P[i] - n_ * .06, P[(i + 1) % 4] - n_ * .06, P[(i + 1) % 4] + n_ * .06, P[i] + n_ * .06])
            nn = np.cross(Q[1] - Q[0], Q[2] - Q[0])
            mid = Q.mean(0) - P.mean(0)
            T = np.array([(0, 1, 2), (0, 2, 3)])
            p.add("laknieuw", Q, T if nn @ mid > 0 else T[:, ::-1], None, None, rgb("#aeb6ba"))
    # -- the port under the hall and the tunnel to the capsule
    p.lathe([(1.75, -8.1), (1.75, -6.4)], "laknieuw", "#e4e7e6", 48, hard=20)
    p.lathe([(1.10, -14.1), (1.10, -8.1), (1.75, -8.1)], "laknieuw", "#d5dadb", 40, hard=20)
    p.lathe([(.80, -14.12), (1.20, -14.12), (1.20, -13.6), (1.10, -13.6)], "laknieuw", ROOD, 40, hard=20)
    for z in (-9.0, -10.5, -12.0, -13.3):
        a = np.linspace(0, 2 * PI, 41)[:-1]
        ring(p, np.column_stack([1.12 * np.cos(a), 1.12 * np.sin(a), a * 0 + z]), .08, "laknieuw", "#8a9499", 8)
    # -- the truss with its struts
    x0, x1, z, h = -60., 60., 17., 1.1
    cs = [(-h, -h), (h, -h), (h, h), (-h, h)]
    for y, dz in cs:
        p.cyl((x0, y, z + dz), (x1, y, z + dz), .11, "staal", "#c3c9cc", 12)
    n = 48
    xs = np.linspace(x0, x1, n + 1)
    for i in range(4):
        (ya, za), (yb, zb) = cs[i], cs[(i + 1) % 4]
        A = np.column_stack([xs, xs * 0 + ya, xs * 0 + z + za])
        Bq = np.column_stack([xs, xs * 0 + yb, xs * 0 + z + zb])
        p.cyls(A, Bq, .06, "staal", "#c3c9cc", 8)
        p.cyls(A[:-1:2], Bq[1::2], .05, "staal", "#c3c9cc", 8)
        p.cyls(Bq[1:-1:2], A[2::2], .05, "staal", "#c3c9cc", 8)
    for x in (-14., 14.):
        p.box(x - .35, x + .35, -.35, .35, 3.3, 16.5, "laknieuw", "#d5dadb", .06)
        for zz in np.arange(5, 16, 2.2):
            p.box(x - .42, x + .42, -.42, .42, zz, zz + .3, "goud", "#ffffff", .03)
    for x in (-24., -8., 8., 24.):                                        # boxes with gold foil, tanks, a radiator that hangs down in folds
        p.box(x - 1.5, x + 1.5, -1.0, 1.0, z + 1.2, z + 2.6, "goud", "#ffffff", .10)
        for s in (-1, 1):
            p.ball((x + s * 2.6, 0, z + 1.9), .75, "laknieuw", "#eceeea", 20, 10)
    for s in (-1, 1):
        zz = np.array([z - 1.2 - .9 * k for k in range(9)])
        P = np.stack([np.stack([np.full(9, s * 27. - 3.2), .28 * (np.arange(9) % 2 * 2 - 1.), zz], 1), np.stack([np.full(9, s * 27. + 3.2), .28 * (np.arange(9) % 2 * 2 - 1.), zz], 1)])
        p.sheet(P, "laknieuw", "#f4f5f2", None, False, two=True)
    # -- the wings: blue cells in a gold frame, a paw in the middle of one of them
    for x, y, zz, hx, hy, hz in M.BOXES[1:5]:
        p.box(x - hx, x + hx, y - hy, y + hy, zz - .10, zz + .10, "staal", "#b98a3a", .02)
        nx, ny = 12, 10
        for k in range(nx):
            for j in range(ny):
                a0, a1 = x - hx + 2 * hx * k / nx + .06, x - hx + 2 * hx * (k + 1) / nx - .06
                b0, b1 = y - hy + 2 * hy * j / ny + .06, y - hy + 2 * hy * (j + 1) / ny - .06
                for s in (-1, 1):
                    p.box(a0, a1, b0, b1, zz + s * .12 - .02, zz + s * .12 + .02, "darkglass", "#1f3f8a" if (k + j) % 2 else "#274d9c", 0)
        p.cyl((x, y - math.copysign(hy, y) * 1.0, zz), (x, math.copysign(1.0, y), zz), .22, "staal", "#c3c9cc", 14)
        for s in (-1, 1):
            p.cyl((x + s * hx, y - hy, zz), (x + s * hx, y + hy, zz), .14, "goud", "#ffffff", 10)
        for c_ in ((x - hx, y - hy), (x + hx, y - hy), (x - hx, y + hy), (x + hx, y + hy)):
            p.ball((*c_, zz), .22, "knipper", "#ff4a2e" if c_[1] > 0 else "#46d36a", 10, 5)
    # -- what it is called: over the hall and on the play room; an antenna with a dish, and a flag that never waves
    for k, (naam, w0) in enumerate((("speel", 0.), ("tuin", 0.))):
        pass
    for s in (-1, 1):
        write_on(p, "STERRENHUIS", (0, s * .14, z + 2.95), (s, 0, 0), (0, 0, 1), 3.0, .14, "bordlicht", "#ffe9b8", FONT)
    p.box(-11.4, 11.4, -1.25, 1.25, z + 2.45, z + 2.75, "laknieuw", BLAUW, .05)
    p.box(-12.0, 12.0, -.12, .12, z + 2.7, z + 6.2, "laknieuw", BLAUW, .05)
    c = np.array([-34., 0, z + 1.1])
    p.cyl(c, c + [0, 0, 3.2], .12, "staal", "#c3c9cc", 10)
    t = np.linspace(0, 1, 9)
    q = Part().lathe(np.column_stack([np.maximum(.01, 2.6 * t), .75 * t * t])[::-1], "laknieuw", "#f4f5f2", 40, hard=80)
    q.lathe(np.column_stack([np.maximum(.01, 2.6 * t), .75 * t * t - .05]), "laknieuw", "#c3c9cc", 40, hard=80)
    q.cyl((0, 0, 0), (0, 0, 1.5), .04, "staal", "#7d8489", 8)
    q.ball((0, 0, 1.55), .16, "goud", "#ffffff", 12, 6)
    p.put(q, [c + [0, 0, 3.3]], R=rotx(.5) @ roty(-.4))
    c = np.array([36., 0, z + 1.1])
    p.cyl(c, c + [0, 0, 6.2], .07, "staal", "#c3c9cc", 10)
    P = np.array([[(c[0] + 3.4 * u, .22 * math.sin(u * 5), c[2] + 6.0 - 2.1 * v) for v in (0, .333, .667, 1)] for u in np.linspace(0, 1, 15)])
    col = np.zeros((14, 3, 4), F)
    for j, k in enumerate((BLAUW, "#f4f4ee", ZEE)):
        col[:, j] = rgb(k)
    p.sheet(P, "fabric", col, None, True, two=True)
    # mooring for the sledge, before the north door: two arms with cushions and a lamp
    sx, sy, sz = M.SLEDGE
    for s in (-1, 1):
        p.pipe([(s * 1.9, -31.0, -.6), (s * 2.1, -34.0, -1.1), (s * 1.5, -36.6, -1.2)], .09, "laknieuw", SAFETY, 10)
        p.ball((s * 1.5, -36.7, -1.2), .22, "rubber", "#2b3036", 14, 7)
    return p


def glas():
    p = Part()
    for naam, lst in RAMEN.items():
        c, R = np.array(B[naam][:3], float), B[naam][3] + W * .5
        for d, hoek in lst:
            e = unit(np.cross(d, (0, 0, 1.0) if abs(d[2]) < .9 else (1.0, 0, 0)))
            f = np.cross(d, e)
            a, t = np.linspace(0, 2 * PI, 49), np.linspace(1e-3, hoek, 5 if hoek < .5 else 12)
            P = c + R * (np.cos(t)[:, None, None] * d + np.sin(t)[:, None, None] * (np.cos(a)[None, :, None] * e + np.sin(a)[None, :, None] * f))
            p.sheet(P, "glass", "#cfe6f4", None, True, two=False)
    return p


def vlies():
    """The skin of light in a door: a disc of 1.75 m, its middle a little rounder. It looks along z."""
    p = Part()
    r = np.linspace(.001, 1.76, 9)
    a = np.linspace(0, 2 * PI, 49)
    for s in (1,):
        P = np.stack([r[:, None] * np.cos(a), r[:, None] * np.sin(a), np.broadcast_to((.22 * (1 - (r / 1.76) ** 2))[:, None], (9, 49))], 2)
        m = (r[1:] + r[:-1]) / 2 / 1.76
        col = np.zeros((8, 48, 4), F)
        col[..., 0] = (1 - m ** 3)[:, None]
        col[..., 3] = 1
        p.sheet(P, "vlies", col, None, True)
    return p


# ------------------------------------------------------------ what floats
def bal(kl, stip=False):
    p = Part()
    n, m = 40, 20
    t, a = np.linspace(-PI / 2, PI / 2, m + 1), np.linspace(0, 2 * PI, n + 1)
    P = np.stack([np.cos(t)[:, None] * np.cos(a), np.cos(t)[:, None] * np.sin(a), np.broadcast_to(np.sin(t)[:, None], (m + 1, n + 1))], 2)
    col = np.zeros((m, n, 4), F)
    for j in range(n):
        col[:, j] = rgb(kl[(j * len(kl) // n) % len(kl)])
    col[-1], col[0] = rgb("#ffffff"), rgb("#ffffff")
    p.sheet(P, "gloss", col, None, True, flip=True)
    return p


def beer(kl="#c98a4a", licht="#f0d8b0"):
    """A bear of plush, one metre across from paw to paw: arms wide open. It is scaled in the game (its ball has radius 1)."""
    p = Part()
    p.ball((0, 0, -.18), .52, "fabric", kl, 22, 11)
    p.ball((.20, 0, -.20), .38, "fabric", licht, 18, 9)
    p.ball((.04, 0, .50), .40, "fabric", kl, 22, 11)
    p.ball((.34, 0, .42), .17, "fabric", licht, 14, 7)
    p.ball((.49, 0, .47), .055, "gloss", "#2a1a12", 10, 5)
    for s in (-1, 1):
        p.ball((.37, s * .15, .60), .045, "gloss", "#15110f", 10, 5)
        p.ball((-.02, s * .33, .80), .15, "fabric", kl, 14, 7)
        p.ball((.05, s * .33, .80), .10, "fabric", licht, 12, 6)
        p.pipe([(.02, s * .40, .02), (.10, s * .68, .10), (.20, s * .88, .24)], .155, "fabric", kl, 12)
        p.ball((.22, s * .91, .27), .18, "fabric", kl, 14, 7)
        p.pipe([(.02, s * .24, -.52), (.20, s * .32, -.74), (.40, s * .36, -.78)], .18, "fabric", kl, 12)
        p.ball((.48, s * .37, -.76), .20, "fabric", kl, 14, 7)
        for o in poot(0, 0, .10):
            opvlak(p, o, (.672, s * .37, -.76), (0, -1, 0), (0, 0, 1), "fabric", licht, .012)
    t = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe(np.column_stack([.04 + .30 * np.cos(t), .33 * np.sin(t), t * 0 + .20]), .06, "fabric", ROOD, 10, loop=True)
    return p


def banaan():
    p = Part()
    t = np.linspace(-1.15, 1.15, 21)
    L_ = np.column_stack([t * 0, 1.0 * np.sin(t), .95 - 1.35 * np.cos(t) + .15])
    rr = .26 * np.sqrt(np.maximum(.03, 1 - (t / 1.22) ** 4))
    a = np.linspace(0, 2 * PI, 13)
    R_, U_ = make_frames(L_, False, np.array([1.0, 0, 0]))
    P = L_[:, None] + rr[:, None, None] * (np.cos(a)[None, :, None] * R_[:, None] + np.sin(a)[None, :, None] * U_[:, None])
    col = np.zeros((20, 12, 4), F)
    col[:] = rgb("#ffd83a")
    col[:, ::3, :3] *= .93
    col[0], col[-1] = rgb("#6b4a1e"), rgb("#7a8a2a")
    g = np.cross(P[11, 1] - P[10, 1], P[10, 2] - P[10, 1])
    p.sheet(P, "gloss", col, None, True, flip=bool(g @ (P[10, 1] - L_[10]) < 0))
    p.cyl(L_[-1], L_[-1] + unit(L_[-1] - L_[-2]) * .22, .07, "gloss", "#7a6a2a", 8)
    return p


def boek():
    p = Part()
    p.box(-.62, .62, -.86, .86, -.16, -.11, "fabric", "#2f6fb0", .02)
    p.box(-.62, .62, -.86, .86, .11, .16, "fabric", "#2f6fb0", .02)
    p.box(-.62, -.55, -.86, .86, -.15, .15, "fabric", "#245a90", .02)
    p.box(-.55, .56, -.80, .80, -.11, .11, "paint", "#fbf6e6", 0)
    opvlak(p, circle(0, 0, .36, 30), (.03, 0, .162), (0, 1, 0), (-1, 0, 0), "laknieuw", "#f7f1e3", 0)
    opvlak(p, ster(.26), (.03, 0, .162), (0, 1, 0), (-1, 0, 0), "laknieuw", ZON, .006)
    return p


def kubus():
    p = Part()
    p.box(-.62, .62, -.62, .62, -.62, .62, "fabric", "#58b09c", .16)
    o = [ster(.34), circle(0, 0, .32, 26), rrect(-.28, .28, -.28, .28, .05), poot(0, 0, .34)[0], [(-.34, -.28), (.34, -.28), (0, .36)], circle(0, 0, .32, 26)]
    kl = [ZON, ROOD, "#ffffff", PAARS, ZEE, "#ff9a3c"]
    for k, (d, r) in enumerate((((1, 0, 0), (0, -1, 0)), ((-1, 0, 0), (0, 1, 0)), ((0, 1, 0), (1, 0, 0)), ((0, -1, 0), (-1, 0, 0)))):
        opvlak(p, o[k], np.array(d) * .625, r, (0, 0, 1), "fabric", kl[k], .004)
    opvlak(p, o[4], (0, 0, .625), (1, 0, 0), (0, -1, 0), "fabric", kl[4], .004)
    opvlak(p, o[5], (0, 0, -.625), (1, 0, 0), (0, 1, 0), "fabric", kl[5], .004)
    return p


def sterding():
    p = Part()
    o = np.array(ster(1.0))
    c = np.array([0, 0, .0])
    for s in (-1, 1):
        for i in range(len(o)):
            a, b = o[i], o[(i + 1) % len(o)]
            Q = np.array([(s * .34, 0, 0), (0, a[0], a[1]), (0, b[0], b[1])])
            n = np.cross(Q[1] - Q[0], Q[2] - Q[0])
            p.add("glowpaint", Q, np.array([(0, 1, 2)]) if n[0] * s > 0 else np.array([(0, 2, 1)]), None, None, rgb("#ffd24a", .8))
    for s in (-1, 1):
        p.ball((.26, s * .13, .10), .055, "gloss", "#3a2a12", 8, 4)
    t = np.linspace(-1.0, 1.0, 9)
    p.pipe(np.column_stack([t * 0 + .29, .16 * np.sin(t), -.02 - .12 * np.cos(t)]), .025, "gloss", "#3a2a12", 6)
    return p


def eend():
    p = Part()
    Y = "#ffcf2e"
    t = np.linspace(-PI / 2, PI / 2, 13)
    p.put(Part().lathe(np.column_stack([np.maximum(.002, .62 * np.cos(t)), .46 * np.sin(t)]), "gloss", Y, 26, hard=80), [(-.10, 0, -.30)])
    p.ball((.26, 0, .34), .40, "gloss", Y, 22, 11)
    p.pipe([(-.55, 0, -.25), (-.78, 0, -.05), (-.88, 0, .14)], .13, "gloss", Y, 12)
    p.pipe([(.60, 0, .30), (.80, 0, .27)], .12, "gloss", "#f2711c", 12)
    p.ball((.80, 0, .27), .12, "gloss", "#f2711c", 12, 6)
    for s in (-1, 1):
        p.ball((.54, s * .20, .50), .07, "gloss", "#15110f", 12, 6)
        p.ball((-.18, s * .56, -.20), .26, "gloss", "#ffc21e", 14, 7)
    return p


def helper():
    """A round helper of the station: a ball with a face on a screen, two arms, jets on its sides. Radius 1; it looks along +x."""
    p = Part()
    p.ball((0, 0, 0), .86, "laknieuw", "#f2f4f2", 36, 18)
    a = np.linspace(0, 2 * PI, 49)[:-1]
    p.pipe(np.column_stack([a * 0 - .02, .87 * np.cos(a), .87 * np.sin(a)]), .07, "laknieuw", OWNPAINT, 10, loop=True)
    r_ = lambda z: np.sqrt(np.maximum(.01, .885 ** 2 - np.asarray(z, float) ** 2))
    plaatje(p, rrect(-.56, .56, -.34, .40, .24), r_, 0., 0., "laknieuw", rgb("#1a2430"), .12, .0)
    for s in (-1, 1):
        plaatje(p, circle(s * .23, .08, .115, 20, .15), r_, 0., 0., "bordlicht", rgb("#7fe0ff"), .08, .012)
        p.cyl((-.1, s * .84, .0), (-.1, s * 1.02, .0), .20, "staal", "#7d8489", 18)
        p.lathe([(.10, 0), (.16, .12)], "staal", "#53585d", 14, (-.1, s * .98, -.30))
        p.pipe([(.05, s * .98, .0), (.35, s * 1.12, -.18), (.72, s * .92, -.22)], .055, "laknieuw", "#aeb6ba", 10)
        p.ball((.35, s * 1.12, -.18), .10, "laknieuw", OWNPAINT, 12, 6)
        for q in (-1, 1):
            p.pipe([(.72, s * .92, -.22), (.86, s * .92 + q * .10, -.22), (.98, s * .92 + q * .04, -.22)], .035, "laknieuw", OWNPAINT, 8)
    t = np.linspace(-1.05, 1.05, 11)
    plaatje(p, np.r_[np.column_stack([.17 * np.sin(t), -.06 - .13 * np.cos(t)]), np.column_stack([.13 * np.sin(t[::-1]), -.06 - .075 * np.cos(t[::-1])])], r_, 0., 0., "bordlicht", rgb("#7fe0ff"), .08, .012)
    p.cyl((0, 0, .84), (0, 0, 1.12), .025, "staal", "#7d8489", 8)
    p.ball((0, 0, 1.15), .075, "knipper", "#ff4a2e", 10, 5)
    for o in poot(0, 0, .20):
        plaatje(p, o, r_, PI, .10, "laknieuw", rgb(BLAUW), .1, .006)
    return p


def druppel():
    """A ball of water: clear, with a shine; the game lets it wobble."""
    p = Part()
    p.ball((0, 0, 0), 1., "druppel", "#8fd0f4", 48, 24)
    return p


def slee():
    """The sledge for two: runners like a snow scooter, a red body with a nose like a dolphin, two seats behind each other, a windscreen, lamps, four jets. It looks along
    +x; the origin is between the seats, his feet at z 0."""
    p = Part()
    for s in (-1, 1):
        p.pipe([(-1.5, s * .62, -.42), (1.1, s * .62, -.42), (1.7, s * .60, -.30), (1.95, s * .56, .0)], .07, "laknieuw", "#e9ece9", 12)
        for x in (-1.0, .1, 1.0):
            p.cyl((x, s * .62, -.42), (x + .1, s * .36, .0), .045, "staal", "#7d8489", 10)
    st = np.array([-1.55, -1.2, -.5, .3, 1.0, 1.5, 1.95, 2.25])
    hw = np.array([.34, .44, .50, .50, .47, .38, .24, .06])
    zl = np.array([.02, -.04, -.06, -.06, -.04, .02, .12, .24])
    zh = np.array([.50, .46, .40, .40, .62, .62, .48, .30])
    a = np.linspace(0, 2 * PI, 25)
    P = np.array([[(x, w * np.sign(math.cos(t)) * abs(math.cos(t)) ** .6, (l + h) / 2 + (h - l) / 2 * np.sign(math.sin(t)) * abs(math.sin(t)) ** .6) for t in a] for x, w, l, h in zip(st, hw, zl, zh)])
    n = 36
    xs = np.linspace(0, len(st) - 1, n)
    Q = np.stack([np.stack([np.interp(xs, np.arange(len(st)), P[:, j, k]) for k in range(3)], 1) for j in range(25)], 1)
    col = np.zeros((n - 1, 24, 4), F)
    for j in range(24):
        m = (j + .5) / 24 * 360
        col[:, j] = rgb("#f4f1e8") if 200 < m < 340 else OWNPAINT
    p.sheet(Q, "laknieuw", col, None, True, flip=True)
    p.lathe([(.001, 0), (.34, 0)], "laknieuw", "#2b3440", 20, (0, 0, 0)) if False else p.box(-1.57, -1.50, -.36, .36, .02, .50, "laknieuw", "#2b3440", .04)
    for x, c in ((.28, ZEE), (-.62, ZON)):                                     # seats
        p.box(x - .30, x + .22, -.30, .30, .40, .50, "fabric", c, .05)
        p.box(x - .40, x - .28, -.30, .30, .46, .96, "fabric", c, .05)
    p.pipe([(.92, -.42, .62), (.70, -.40, .86), (.62, 0, .90), (.70, .40, .86), (.92, .42, .62)], .035, "rubber", "#2b3036", 10)       # the handlebar
    t = np.linspace(-1., 1., 13)
    W_ = np.stack([np.stack([1.10 + .28 * (1 - np.abs(t) ** 2), .46 * t, t * 0 + .60], 1), np.stack([.86 + .20 * (1 - np.abs(t) ** 2), .40 * t, 1.12 - .18 * np.abs(t) ** 3], 1)])
    p.sheet(W_, "glass", "#cfe6f4", None, True, two=True)
    p.pipe(W_[1], .022, "laknieuw", "#e9ece9", 8)
    for s in (-1, 1):
        p.ball((1.72, s * .26, .42), .13, "bordlicht", "#fff1c8", 16, 8)
        p.ball((1.98, s * .17, .36), .05, "gloss", "#15110f", 10, 5)
        for z in (.12, .40):
            p.lathe([(.07, 0), (.12, .20), (.10, .20), (.05, .02)], "staal", "#6d7378", 16, (0, 0, 0)) if False else p.put(Part().lathe([(.06, 0), (.12, .24), (.10, .24), (.045, .02)], "staal", "#6d7378", 16), [(-1.52, s * .22, z)], R=roty(-PI / 2))
    p.cyl((-1.3, -.36, .46), (-1.3, -.36, 1.65), .018, "staal", "#c8ccd0", 6)
    p.sheet(np.array([[(-1.3 - .5 * u, -.36 + .04 * math.sin(6 * u), 1.62 - .30 * v * (1 - .7 * u) - .12 * u) for v in (0, .5, 1)] for u in np.linspace(0, 1, 7)]), "fabric", ROOD, None, True, two=True)
    for o in poot(0, 0, .17):
        for s in (-1, 1):
            opvlak(p, o, (-.95, s * .478, .22), (-s, 0, 0), (0, 0, 1), "laknieuw", "#ffffff", .012)
    return p


loose("glass", "vlies", "druppel", "SterGlas", "SterVlies", "SterHuis", "SterBinnen", "SterDruppel")
bouw = lambda: dict(SterHuis=buiten, SterBinnen=binnen, SterGlas=glas, SterVlies=vlies, SterBal0=lambda: bal(["#e4452b", "#ffffff", "#f3b61f", "#ffffff", "#3f7fb8", "#ffffff"]), SterBal1=lambda: bal(["#8bc34a", "#ffffff"]),
                    SterBeer=beer, SterBanaan=banaan, SterBoek=boek, SterKubus=kubus, SterSter=sterding, SterEend=eend, SterHelper=helper, SterDruppel=druppel, SterSlee=slee)


def foto(obs, out, put):
    for n in ("SterHuis", "SterBinnen", "SterGlas"):
        if n in obs:
            put(n, 0, 0)
    y = 400
    for k, n in enumerate(("SterBal0", "SterBal1", "SterBeer", "SterBanaan", "SterBoek", "SterKubus", "SterSter", "SterEend", "SterHelper", "SterDruppel")):
        if n in obs:
            put(n, (k % 5) * 2.8, y + (k // 5) * 3.0, 1.2, -PI / 2 * -1)
    if "SterSlee" in obs:
        put("SterSlee", 5.6, y + 7, 0)
    if "SterVlies" in obs:
        put("SterVlies", 14, y + 7, 1)
    stage(-1000)
    def licht(x, y, z, e, r=.6, c=(1, .95, .88)):
        bpy.ops.object.light_add(type="POINT", location=(x, -y, z))
        o = bpy.context.object.data
        o.energy, o.shadow_soft_size, o.color = e, r, c
    for n in B:
        licht(B[n][0], B[n][1], B[n][2] + 3.2, 420)
    for x in (-15, 15):
        licht(x, 0, 2., 200)
        licht(0, x, 2., 200)
    beeld(out / "s1.png", (62, 74, 34), (0, 0, 4), 28, (1300, 800))
    beeld(out / "s2.png", (-52, -40, -18), (-12, 0, 2), 26, (1300, 800))
    beeld(out / "s3.png", (3.6, 4.6, .6), (-6, -3, 0), 16)
    beeld(out / "s4.png", (-3.2, -2.0, 1.4), (8, 2.4, -.6), 16)
    beeld(out / "s5.png", (-24, .5, .4), (-34, 0, -5), 16)
    beeld(out / "s6.png", (24.6, -.6, .6), (33, .6, -1.6), 16)
    beeld(out / "s7.png", (-2.0, 20.4, .8), (2, 30, .2), 15)
    beeld(out / "s8.png", (.4, -25.6, .3), (0, -17, -.2), 15)
    beeld(out / "s9.png", (15, .4, .5), (30, 0, 0), 18)
    beeld(out / "sa.png", (5.6, y + 16.5, 5.4), (5.6, y + 3, .8), 24, (1300, 800))
    beeld(out / "sb.png", (9.6, y + 10.5, 2.0), (5.8, y + 7, .3), 28)


if __name__ == "__main__":
    go(bouw(), foto)
