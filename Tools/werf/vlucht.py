"""What flies and what moves at the launch centre: the long body with nine engines, the two boosters with their legs, the nose with the cabin, the capsule
that comes home, its parachutes, the cabin from the inside; and of the tower: the arm with the hatch room, the two arms that catch the body, the crane that
lifts a new nose out of the ground. The numbers are those of IslandRocket.h and lanceerplan.py. Every part of the rocket stands on z 0 with its axis on the
origin; the nose, the capsule and the cabin look along +x (in the game they are turned towards the islands)."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *

def opvlak(part, outline, p, right, up, mat, col, lift=.0):
    """A flat shape on a wall at p, as whoever stands before it sees it."""
    V, T = vorm(outline)
    right, up = unit(np.asarray(right, float)), unit(np.asarray(up, float))
    out = np.cross(up, right)
    P = np.asarray(p, float) + V[:, :1] * right + V[:, 1:2] * up + out * lift
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    T = T.copy()
    T[(n @ out) < 0] = T[(n @ out) < 0][:, ::-1]
    part.add(mat, P, T, np.broadcast_to(out, (len(T), 3, 3)), None, col)


R, RS = 3.7, 2.3                                   # radius of the body and of a booster
LONG, SHORT, NOSE = 44.0, 38.0, 27.0
OWN_ = OWNPAINT
WIT, ZWART, ROET, GRIJS = "#f2f3f0", "#23272c", "#4b4a47", "#8b9298"


# ------------------------------------------------------------ pictures on something round
def snij(V, T, step):
    """Cuts flat triangles (u,v) into squares of `step`, so that they can be bent."""
    out = []
    for t in T:
        polys = [V[t]]
        for ax in (0, 1):
            if step[ax] is None:
                continue
            nxt = []
            for p in polys:
                lo, hi = p[:, ax].min(), p[:, ax].max()
                for k in range(int(math.floor(lo / step[ax] + 1e-6)), int(math.ceil(hi / step[ax] - 1e-6))):
                    q = p
                    for side, lim in ((1, k * step[ax]), (-1, (k + 1) * step[ax])):
                        r = []
                        for i in range(len(q)):
                            a, b = q[i], q[(i + 1) % len(q)]
                            da, db = side * (a[ax] - lim), side * (b[ax] - lim)
                            if da >= 0:
                                r.append(a)
                            if (da > 0 > db) or (da < 0 < db):
                                r.append(a + (b - a) * da / (da - db))
                        q = np.array(r)
                        if len(q) < 3:
                            break
                    if len(q) >= 3:
                        nxt.append(q)
            polys = nxt
        for p in polys:
            for i in range(1, len(p) - 1):
                out.append((p[0], p[i], p[i + 1]))
    return np.array(out)


def oprond(part, tri, rad, ang, z, mat, col, lift=.014):
    """Bends cut triangles (m,3,2: right, up) round an upright axis. rad: the radius, a number or a function of the height; ang: where the middle looks to."""
    r_ = rad if callable(rad) else (lambda h: np.full(np.shape(h), float(rad)))
    u, v = tri[..., 0], tri[..., 1] + z
    r = r_(v) + lift
    a = ang - u / np.maximum(r, .3)
    P = np.stack([r * np.cos(a), r * np.sin(a), v], -1)
    slope = (r_(v + .05) - r_(v - .05)) / .1
    N = unit(np.stack([np.cos(a), np.sin(a), -slope], -1))
    n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])
    bad = (n * N.sum(1)).sum(1) < 0
    P[bad], N[bad] = P[bad][:, ::-1], N[bad][:, ::-1]
    good = np.linalg.norm(n, axis=1) > 1e-7
    P, N = P[good], N[good]
    part.add(mat, P.reshape(-1, 3), np.arange(len(P) * 3).reshape(-1, 3), N, None, col)
    return part


def vorm(outline):
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    o = np.asarray(outline, float)
    return o, np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in o]]))


def plaatje(part, outline, rad, ang, z, mat, col, step=.35, lift=.014):
    V, T = vorm(outline)
    return oprond(part, snij(V, T, (step, step if callable(rad) else None)), rad, ang, z, mat, col, lift)


def letters(part, text, size, rad, ang, z, mat, col, lift=.016, step=.3, stretch=1.0):
    V, T = lettering(text, 1.0, 0.0, FONT, "CENTER", 1.0, 2)
    V = V[:, :2].copy()
    V -= (V.max(0) + V.min(0)) / 2
    V *= (size, size * stretch)
    q = V[T]
    s = np.abs(np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]))
    T = T[s > 1e-9]
    _, keep = np.unique(np.sort(np.round(V[T].mean(1), 4), axis=1), axis=0, return_index=True)
    return oprond(part, snij(V, T[keep], (step, step if callable(rad) else None)), rad, ang, z, mat, col, lift)


def band(part, rad, z0, z1, mat, col, a0=0., a1=2 * PI, lift=.012, seg=96, nz=1):
    """A coat round something round, from height to height."""
    r_ = rad if callable(rad) else (lambda h: float(rad))
    n = max(2, int(seg * abs(a1 - a0) / (2 * PI)))
    full = abs(a1 - a0 - 2 * PI) < 1e-6
    a = a0 + (a1 - a0) * np.arange(n if full else n + 1) / n
    z = np.linspace(z0, z1, nz + 1)
    rr = np.array([r_(h) + lift for h in z])
    P = np.stack([rr[:, None] * np.cos(a), rr[:, None] * np.sin(a), np.broadcast_to(z[:, None], (len(z), len(a)))], 2)
    return part.sheet(P, mat, col, None, True, False, full, flip=True)


def lint(part, rad, z0, z1, a0, turns, wide, mat, col, lift=.014, n=150):
    """A ribbon that winds upwards."""
    s = np.linspace(0, 1, n)
    P = []
    for k in (-.5, .5):
        z = z0 + (z1 - z0) * s + k * wide
        a = a0 + 2 * PI * turns * s
        r = rad + lift
        P.append(np.column_stack([r * np.cos(a), r * np.sin(a), np.clip(z, z0, z1)]))
    return part.sheet(np.stack(P, 1), mat, col, None, True, flip=turns < 0)


def poot(cx=0., cy=0., s=1.):
    """The print of a dog's paw."""
    out = [np.array([(cx + s * .62 * math.cos(a) * (1.0 + .12 * math.sin(a)), cy - s * .22 + s * .50 * math.sin(a) - s * .10 * abs(math.cos(a)) * (math.sin(a) < 0)) for a in np.linspace(0, 2 * PI, 25)[:-1]])]
    for a, d, w, h in ((2.42, .86, .20, .27), (1.88, .98, .22, .31), (1.26, .98, .22, .31), (.72, .86, .20, .27)):
        out.append(np.array([(cx + s * (d * math.cos(a) + w * math.cos(t)), cy + s * (d * math.sin(a) - .02 + h * math.sin(t))) for t in np.linspace(0, 2 * PI, 17)[:-1]]))
    return out


def motor(p, x, y, r, h, col="#7d6a58"):
    """An engine: a bell of bronze with cooling ribs, black inside, with its pumps and pipes above."""
    t = np.linspace(0, 1, 9)
    prof = np.column_stack([r * (.36 + .64 * (1 - t) ** .62), h * .72 * t])
    p.lathe(prof, "staal", col, 26, (x, y, 0), hard=80)
    p.lathe(np.column_stack([prof[:, 0] - .035, prof[:, 1]])[::-1], "staal", "#1a1512", 26, (x, y, 0), hard=80)
    p.lathe([(r - .035, 0), (r + .025, 0), (r + .025, .07), (r, .09)], "staal", "#5d5148", 26, (x, y, 0))
    for k in (.18, .34, .5, .66):
        rr = r * (.36 + .64 * (1 - k) ** .62)
        p.lathe([(rr, h * .72 * k - .025), (rr + .03, h * .72 * k), (rr, h * .72 * k + .025)], "staal", "#94806b", 26, (x, y, 0))
    p.lathe([(r * .36, h * .72), (r * .44, h * .76), (r * .44, h * .88), (r * .30, h)], "staal", "#b9bec2", 16, (x, y, 0))
    p.cyl((x + r * .5, y, h * .70), (x + r * .5, y, h * 1.0), r * .16, "staal", "#a9aeb3", 10)
    p.pipe([(x + r * .5, y, h * .74), (x + r * .52, y + r * .4, h * .66), (x + r * .1, y + r * .62, h * .62)], r * .07, "staal", "#c98f52", 7)


def rooster_vin(p, at, face, wide, high, col="#6b6f73"):
    """A grid fin that stands out sideways, seen from its middle; face: the angle it points to."""
    q = Part()
    w, d = wide / 2, .22
    for a, b, c, e in ((0, .10, -w, w), (high - .10, high, -w, w), (0, high, -w, -w + .10), (0, high, w - .10, w)):
        q.box(a, b, c, e, -d, d, "staal", col, .01)
    n = 5
    for k in range(-n, n + 1):
        for s in (-1, 1):
            a0 = np.array([high / 2, k * wide / (2 * n)])
            dr = unit(np.array([1.0, s]))
            t0, t1 = -9., 9.
            for ax, lo, hi in ((0, .05, high - .05), (1, -w + .05, w - .05)):
                u, v = (lo - a0[ax]) / dr[ax], (hi - a0[ax]) / dr[ax]
                t0, t1 = max(t0, min(u, v)), min(t1, max(u, v))
            if t1 - t0 > .15:
                m, L = a0 + dr * (t0 + t1) / 2, (t1 - t0) / 2
                q.boxes([[m[0] - L, m[0] + L, m[1] - .016, m[1] + .016, -d * .9, d * .9]], "staal", col, 0, rotz(math.atan2(dr[1], dr[0])))
    q.box(-.35, .05, -.28, .28, -.3, .3, "staal", "#4a4e52", .04)
    p.put(q, [at], face)


# ------------------------------------------------------------ the body
def romp():
    p = Part()
    motor(p, 0, 0, .82, 2.6)
    for k in range(8):
        a = PI / 8 + k * PI / 4
        motor(p, 2.42 * math.cos(a), 2.42 * math.sin(a), .80, 2.6)
    # the floor with the engines through it, blankets of foil round them
    p.lathe([(.01, 2.45), (3.55, 2.45), (3.72, 2.25), (3.80, 2.25), (3.80, 6.6), (R, 6.9)], "laknieuw", ZWART, 96)
    for k in range(9):
        x, y = (0, 0) if k == 8 else (2.42 * math.cos(PI / 8 + k * PI / 4), 2.42 * math.sin(PI / 8 + k * PI / 4))
        p.lathe([(.80, 2.10), (.95, 2.24), (.86, 2.46)], "staal", "#c9ad7e", 20, (x, y, 0))
    p.lathe([(R, 6.9), (R, 41.4)], "laknieuw", WIT, 96)
    # seams of the rings it is made of, and rivets where the tanks meet
    for z in np.arange(9.6, 41, 3.3):
        band(p, R, z - .025, z + .025, "laknieuw", "#c7cac9", lift=.010)
    for z in (6.9, 24.6, 41.2):
        p.lathe([(R, z - .16), (R + .05, z - .12), (R + .05, z + .12), (R, z + .16)], "laknieuw", "#dadcda", 96)
        a = np.arange(72) / 72 * 2 * PI
        B = np.column_stack([(R + .05) * np.cos(a), (R + .05) * np.sin(a), a * 0 + z])
        p.cyls(B, B + np.column_stack([np.cos(a), np.sin(a), a * 0]) * .035, .035, "staal", "#9aa0a4", 6)
    # its coat: a broad ribbon and a small one that wind up along it, in the colour that he chose
    lint(p, R, 7.0, 41.0, .3, 1.35, 3.0, "laknieuw", OWN_)
    lint(p, R, 7.0, 41.0, .3 + .62, 1.35, .55, "laknieuw", rgb(ZWART))
    # blocks of black at the foot and the top, that show how it turns
    for k in range(4):
        band(p, R, 37.6 if k % 2 else 34.2, 41.0 if k % 2 else 37.6, "laknieuw", ZWART, k * PI / 2 + .2, (k + 1) * PI / 2 + .2, .020)
    # the name, one letter above the other, for those who look from mission control (south) and from the sea (north)
    for ang in (PI / 2, -PI / 2):
        V = [(-1.5, -13.2), (1.5, -13.2), (1.5, 13.2), (-1.5, 13.2)]
        plaatje(p, rrect(-1.45, 1.45, -13.4, 13.4, .7), R, ang, 20.6, "laknieuw", WIT, .3, .024)
        for i, c in enumerate("WESTHAVEN"):
            letters(p, c, 3.0, R, ang, 20.6 + 11.7 - i * 2.93, "laknieuw", rgb("#17386b"), .032, .3)
    # a long pipe and a cable tray down its side
    for a, w, d, col in ((.72, .34, .22, "#e4e6e4"), (PI + .72, .34, .22, "#e4e6e4")):
        q = Part().box(R - .05, R + d, -w, w, 6.0, 41.0, "laknieuw", col, .06)
        for z in np.arange(8, 41, 3.3):
            q.box(R - .02, R + d + .03, -w - .06, w + .06, z - .06, z + .06, "staal", "#a6acb0", .01)
        p.put(q, [(0, 0, 0)], a)
    # soot from the last landing, thin above, thick below
    # the open top: a black ring with the light rails for the nose, and four grid fins under it
    p.lathe([(R, 41.4), (R + .06, 41.5), (R + .06, 43.8), (R, 44.0), (R - .16, 44.0), (R - .16, 41.6), (.01, 41.6)], "laknieuw", ZWART, 96)
    for k in range(24):
        a = k * PI / 12
        q = Part().box(R + .055, R + .075, -.16, .16, 42.0, 43.4, "laknieuw", "#3a4046", 0)
        p.put(q, [(0, 0, 0)], a)
    for k in range(4):
        a = PI / 4 + k * PI / 2
        rooster_vin(p, ((R + .30) * math.cos(a), (R + .30) * math.sin(a), 40.2), a, 2.3, 2.6)
    # the two pegs on which the arms carry it, with a ring of steel
    p.lathe([(R, 37.2), (R + .09, 37.3), (R + .09, 38.1), (R, 38.2)], "staal", "#aeb4b8", 96)
    for s in (0, PI):
        q = Part().box(R - .1, R + .55, -.55, .55, 37.35, 38.05, "staal", "#d0d4d6", .06)
        q.box(R + .05, R + .42, -.75, .75, 36.6, 37.4, "staal", "#7a8085", .05)
        p.put(q, [(0, 0, 0)], s)
    # four strong shoes with which it stands on the table
    for k in range(4):
        a = PI / 4 + k * PI / 2
        q = Part().prism([(3.3, -.5), (4.1, -.34), (4.1, .34), (3.3, .5)], 1.2, 3.6, "staal", "#878d92")
        p.put(q, [(0, 0, 0)], a)
    return p


# ------------------------------------------------------------ a booster; its nose bends towards nothing: a round top with a light. Inner side: +x
def zijkant():
    p = Part()
    prof = lambda h: np.where(np.asarray(h) < 32.0, RS, RS * np.sqrt(np.clip(1 - (np.clip(np.asarray(h) - 32.0, 0, 6.0) / 6.02) ** 2, 0, 1)))
    for k in range(3):
        a = PI / 2 + k * 2 * PI / 3
        motor(p, 1.08 * math.cos(a), 1.08 * math.sin(a), .72, 2.2)
    p.lathe([(.01, 2.0), (2.2, 2.0), (RS + .10, 1.8), (RS + .10, 5.2), (RS, 5.45)], "laknieuw", ZWART, 64)
    h = np.linspace(32, 38, 14)
    p.lathe([(RS, 5.45), (RS, 32.0)], "laknieuw", WIT, 64)
    p.lathe(np.column_stack([np.maximum(prof(h), .02), h]), "laknieuw", OWN_, 64, hard=80)
    band(p, RS, 30.9, 32.0, "laknieuw", ZWART, lift=.02, seg=64)
    band(p, RS, 30.2, 30.6, "laknieuw", OWN_, lift=.02, seg=64)
    for z in np.arange(8.5, 30, 3.6):
        band(p, RS, z - .02, z + .02, "laknieuw", "#c7cac9", lift=.010, seg=64)
    lint(p, RS, 5.6, 14.0, .4, .9, 1.6, "laknieuw", OWN_, n=70)
    # a paw on the side that everybody sees, and a big star on the other two sides
    for q in poot(0, 0, 1.55):
        plaatje(p, q, RS, PI, 24.6, "laknieuw", rgb("#17386b"), .25, .02)
    for a in (PI / 2, -PI / 2):
        plaatje(p, ster(1.45), RS, a, 24.4, "laknieuw", rgb("#f2b21c"), .25, .02)
    p.ball((0, 0, 38.02), .20, "knipper", "#ff3b22", 12, 6)
    # the light over its engines, the pipes, the shoes on the body
    q = Part().box(RS - .05, RS + .16, -.24, .24, 4.6, 31.4, "laknieuw", "#e4e6e4", .05)
    p.put(q, [(0, 0, 0)], 2.2)
    for z in (3.4, 29.6):
        for s in (-1, 1):
            p.cyl((RS - .2, s * .75, z), (RS + .16, s * .5, z), .16, "staal", "#878d92", 10)
        p.box(RS + .02, RS + .14, -.85, .85, z - .25, z + .25, "staal", "#6d7378", .03)
    for k in range(4):
        a = PI / 4 + k * PI / 2
        rooster_vin(p, ((RS + .28) * math.cos(a), (RS + .28) * math.sin(a), 28.4), a, 1.5, 1.7)
        c, s = math.cos(a), math.sin(a)
        q = Part()
        for y in (-.5, .5):
            q.box(RS - .1, RS + .42, y - .09, y + .09, 1.25, 1.95, "staal", "#53585d", .03)
        q.box(RS + .0, RS + .12, -.62, .62, 1.8, 9.6, "laknieuw", "#33383e", .03)
        p.put(q, [(0, 0, 0)], a)
    return p


BEEN_UIT = math.radians(100.4)                    # so far a leg folds out (RaketShow in the game: the same number); the booster stands .30 above its circle, the hinge 1.6 above that


def been():
    """One leg, folded against the booster: it turns round its hinge (the origin), outwards is +x. Its round foot lies flat on the ground when the leg is out,
    and nearly flat against the leg when it is folded."""
    p = Part()
    L = 8.1
    out = [(-.42, 0), (.42, 0), (.55, .8), (.40, L - .9), (.24, L), (-.24, L), (-.40, L - .9), (-.55, .8)]
    q = Part().prism(out, .10, .30, "laknieuw", "#e9ebe8")
    p.put(q, R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
    p.cyl((.05, -.5, 0), (.05, .5, 0), .14, "staal", "#8a9095", 12)
    p.cyl((.06, 0, .3), (.06, 0, L - .3), .13, "staal", "#5f656a", 10)
    c, s = math.cos(BEEN_UIT), math.sin(BEEN_UIT)
    z = 8.15                                                                      # along the leg; and so far out that its sole lies on the circle
    sole = np.array([(1.6 + .30 - .032 + z * c) / s, 0, z])
    q = Part().lathe([(.001, 0), (.80, 0), (.92, .05), (.92, .11), (.80, .17), (.34, .20), (.24, .30), (.001, .32)], "staal", "#6b7176", 28)
    q.lathe([(.925, .045), (.935, .06), (.935, .10), (.925, .115)], "laknieuw", SIGNAL, 28)
    p.put(q, [sole], R=np.array([[c, 0, -s], [0, 1.0, 0], [s, 0, c]]))
    p.cyl((.17, -.34, L - .06), (.17, .34, L - .06), .12, "staal", "#8a9095", 12)
    for y in (-.33, .33):
        p.box(.305, .315, y - .05, y + .05, 1.2, 6.8, "laknieuw", SIGNAL, 0)
    return p


# ------------------------------------------------------------ the nose: tanks, a ring with round windows, and the cabin with its great window
def neusvorm(h):
    h = np.asarray(h, float)
    return np.where(h < 13.0, R, R * np.power(np.clip(1 - np.power(np.clip((h - 13.0) / 14.02, 0, 1), 1.9), 1e-6, 1), .5))


SEAT_Z = 16.0                                     # his feet, above the foot of the nose (Seat - Table - NoseFoot)
WIN = (17.05, 18.55, 1.10)                        # the great window: height from, to, half its angle
RUIT = [(-1.98, .30), (1.98, .30)]                # two small windows at the sides: the middle, half the angle


def neus():
    p = Part()
    motor(p, 0, 0, 1.05, 2.0)
    q = p
    p = Part()
    p.put(q, [(0, 0, -1.7)])
    p.lathe([(.01, .25), (3.3, .25), (3.45, .0), (R, .0), (R, .5)], "laknieuw", "#6b7176", 96)
    zs = np.r_[.5, 13.0]
    p.lathe([(R, .5), (R, 13.0)], "laknieuw", WIT, 96)
    # the skin of the cabin, with holes where the windows are
    a = np.linspace(0, 2 * PI, 145)
    z = np.unique(np.round(np.r_[np.linspace(13, 22, 25), WIN[0], WIN[1], np.linspace(22, 26.6, 14), 26.9], 4))
    rr = neusvorm(z)
    P = np.stack([rr[:, None] * np.cos(a), rr[:, None] * np.sin(a), np.broadcast_to(z[:, None], (len(z), len(a)))], 2)
    mid_a, mid_z = (a[1:] + a[:-1]) / 2, (z[1:] + z[:-1]) / 2
    A, Z = np.meshgrid((mid_a + PI) % (2 * PI) - PI, mid_z)
    hole = (np.abs(A) < WIN[2]) & (Z > WIN[0]) & (Z < WIN[1])
    for m, w in RUIT:
        hole |= (np.abs(A - m) < w) & (Z > WIN[0] + .15) & (Z < WIN[1] - .25)
    col = np.zeros((len(z) - 1, len(a) - 1, 4), F)
    col[:] = rgb(WIT)
    col[mid_z > 21.2] = OWN_
    col[(mid_z > 20.7) & (mid_z < 21.2)] = rgb(ZWART)
    i, j = np.nonzero(~hole)
    b = len(a)
    q4 = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1], 1)
    T = np.concatenate([q4[:, [0, 2, 1]], q4[:, [0, 3, 2]]])
    V = P.reshape(-1, 3)
    sl = (neusvorm(z + .03) - neusvorm(z - .03)) / .06
    N = unit(np.stack([np.cos(a)[None] * np.ones((len(z), 1)), np.sin(a)[None] * np.ones((len(z), 1)), np.broadcast_to(-sl[:, None], (len(z), len(a)))], 2)).reshape(-1, 3)
    n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    bad = (n * N[T].sum(1)).sum(1) < 0
    T[bad] = T[bad][:, ::-1]
    p.add("laknieuw", V, T, N[T], None, np.concatenate([col[i, j], col[i, j]]))
    p.lathe([(float(neusvorm(26.9)), 26.9), (.30, 27.0), (.10, 27.35), (.05, 28.6), (.01, 28.62)], "staal", "#c9ced2", 20)
    p.ball((0, 0, 28.66), .10, "knipper", "#ff3b22", 10, 5)
    # frames of the windows: what one sees of them from outside, a dark room behind them with a warm light
    def raam_(m, w, z0, z1):
        n = 14 if w > .5 else 6
        aa = np.linspace(m - w, m + w, n + 1)
        path = [(float(neusvorm(z0)) * math.cos(t), float(neusvorm(z0)) * math.sin(t), z0) for t in aa] + [(float(neusvorm(h)) * math.cos(m + w), float(neusvorm(h)) * math.sin(m + w), h) for h in np.linspace(z0, z1, 5)[1:-1]] + \
               [(float(neusvorm(z1)) * math.cos(t), float(neusvorm(z1)) * math.sin(t), z1) for t in aa[::-1]] + [(float(neusvorm(h)) * math.cos(m - w), float(neusvorm(h)) * math.sin(m - w), h) for h in np.linspace(z1, z0, 5)[1:-1]]
        p.pipe(path, .09, "laknieuw", "#40464c", 8, loop=True)
        zz, tt = np.linspace(z0, z1, 6), np.linspace(m - w, m + w, n + 1)
        rr_ = neusvorm(zz) - .22
        g = np.stack([rr_[:, None] * np.cos(tt), rr_[:, None] * np.sin(tt), np.broadcast_to(zz[:, None], (6, n + 1))], 2)
        p.sheet(g, "darkglass", "#6f8ea3", None, True, flip=True)
    raam_(0., WIN[2], WIN[0], WIN[1])
    for m, w in RUIT:
        raam_(m, w, WIN[0] + .15, WIN[1] - .25)
    # bars across the great window
    for t in (-.37, .37):
        p.pipe([(float(neusvorm(h)) * math.cos(t), float(neusvorm(h)) * math.sin(t), h) for h in np.linspace(WIN[0], WIN[1], 6)], .07, "laknieuw", "#40464c", 8)
    # the hatch (+y): a frame in black and yellow, a wheel, a little window
    out = rrect(-.72, .72, .05, 2.02, .32)
    plaatje(p, rrect(-.95, .95, -.12, 2.24, .45), neusvorm, PI / 2, SEAT_Z, "laknieuw", rgb(SAFETY), .2, .02)
    for k in range(9):
        plaatje(p, [(-.95 + .24 * k, -.10), (-.83 + .24 * k, -.10), (-.95 + .24 * k + .30, .04), (-1.07 + .24 * k + .30, .04)] if k < 7 else [(-.1, -.1), (0, -.1), (.1, .04), (0, .04)], neusvorm, PI / 2, SEAT_Z, "laknieuw", rgb(ZWART), .2, .028)
    plaatje(p, out, neusvorm, PI / 2, SEAT_Z, "laknieuw", rgb("#dfe2e2"), .2, .036)
    plaatje(p, circle(0, 1.55, .24, 20), neusvorm, PI / 2, SEAT_Z, "darkglass", rgb("#6f8ea3"), .2, .05)
    q = Part().pipe(np.column_stack([circle(0, 0, .20, 20)[:, 0], np.full(20, 0.), circle(0, 0, .20, 20)[:, 1]]), .025, "staal", "#d8242b", 6, loop=True)
    for t in (0, PI / 3, 2 * PI / 3):
        q.cyl((-.2 * math.cos(t), 0, -.2 * math.sin(t)), (.2 * math.cos(t), 0, .2 * math.sin(t)), .018, "staal", "#d8242b", 6)
    p.put(q, [(0, 3.66, SEAT_Z + .95)])
    # a ring of round windows below, with the light on; between them the paint of its coat, a star, a flag
    band(p, R, 7.4, 11.0, "laknieuw", OWN_, lift=.012)
    band(p, R, 7.05, 7.25, "laknieuw", ZWART, lift=.012)
    band(p, R, 11.15, 11.35, "laknieuw", ZWART, lift=.012)
    for k in range(12):
        t = (k + .5) * PI / 6
        q = Part()
        q.lathe([(.0001, 0), (.44, 0)], "glowpaint", rgb("#ffdf9e", .8), 24)
        q.lathe([(.42, -.04), (.42, .06), (.50, .10), (.60, .06), (.62, -.04)], "staal", "#cfd4d7", 24)
        f = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])
        r2 = rotz(t) @ f
        p.put(q, [((R + .035) * math.cos(t), (R + .035) * math.sin(t), 9.2)], R=r2)
        if k % 2:
            plaatje(p, ster(.42), R, t + PI / 12, 9.2, "laknieuw", rgb("#ffffff"), .2, .03)
    letters(p, "WESTHAVEN", 1.5, R, 0., 4.4, "laknieuw", rgb("#17386b"), .02)
    letters(p, "WESTHAVEN", 1.5, R, PI, 4.4, "laknieuw", rgb("#17386b"), .02)
    for q in poot(0, 0, 1.0):
        plaatje(p, q, neusvorm, 0., 14.9, "laknieuw", rgb("#17386b"), .2, .02)
    for z in (2.2, 6.4, 13.0):
        p.lathe([(R, z - .10), (R + .04, z - .07), (R + .04, z + .07), (R, z + .10)], "laknieuw", "#d3d6d5", 96)
    # little steering jets in groups of four, and a pipe
    for t in (PI / 4, 3 * PI / 4, -PI / 4, -3 * PI / 4):
        q = Part().box(R - .1, R + .22, -.34, .34, 12.0, 12.7, "laknieuw", "#dcdedd", .08)
        for s in (-1, 1):
            q.cyl((R + .1, s * .30, 12.35), (R + .16, s * .56, 12.35), .07, "staal", "#3c4146", 10, .12)
            q.cyl((R + .1, 0, 12.35 + s * .30), (R + .16, 0, 12.35 + s * .52), .07, "staal", "#3c4146", 10, .12)
        p.put(q, [(0, 0, 0)], t)
    return p


# ------------------------------------------------------------ the cabin from the inside. The floor is z 0; he looks along +x through the great window
CAB = 3.05                                        # its radius at the floor
def cabine():
    p = Part()
    loose_ = "fabric"
    zmax = 4.1
    rin = lambda h: np.maximum(neusvorm(np.asarray(h, float) + SEAT_Z) - .30, .05)
    a = np.linspace(0, 2 * PI, 121)
    w0, w1 = WIN[0] - SEAT_Z, WIN[1] - SEAT_Z
    z = np.unique(np.round(np.r_[np.linspace(0, zmax, 17), w0, w1, w0 + .15, w1 - .25], 4))
    rr = rin(z)
    P = np.stack([rr[:, None] * np.cos(a), rr[:, None] * np.sin(a), np.broadcast_to(z[:, None], (len(z), len(a)))], 2)
    mid_a, mid_z = (a[1:] + a[:-1]) / 2, (z[1:] + z[:-1]) / 2
    A, Z = np.meshgrid((mid_a + PI) % (2 * PI) - PI, mid_z)
    hole = (np.abs(A) < WIN[2]) & (Z > w0) & (Z < w1)
    for m, w in RUIT:
        hole |= (np.abs(A - m) < w) & (Z > w0 + .15) & (Z < w1 - .25)
    i, j = np.nonzero(~hole)
    b = len(a)
    q4 = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1], 1)
    T = np.concatenate([q4[:, [0, 1, 2]], q4[:, [0, 2, 3]]])
    V = P.reshape(-1, 3)
    N = -unit(np.stack([np.cos(a)[None] * np.ones((len(z), 1)), np.sin(a)[None] * np.ones((len(z), 1)), np.zeros((len(z), len(a)))], 2)).reshape(-1, 3)
    n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    bad = (n * N[T].sum(1)).sum(1) < 0
    T[bad] = T[bad][:, ::-1]
    cc = np.zeros((len(z) - 1, len(a) - 1, 4), F)
    cc[:] = rgb("#e6e2d8")
    cc[mid_z < .9] = rgb("#8fa7b3")
    p.add("fabric", V, T, N[T], None, np.concatenate([cc[i, j], cc[i, j]]))
    # quilted cushions: seams all over the wall
    for t in np.arange(0, 2 * PI, PI / 12):
        tt = (t + PI) % (2 * PI) - PI
        for z0, z1 in ((0, w0 - .1), (w1 + .1, zmax)) if abs(tt) < WIN[2] + .05 or any(abs(tt - m) < w + .05 for m, w in RUIT) else ((0, zmax),):
            h = np.linspace(z0, z1, 9)
            p.pipe(np.column_stack([(rin(h) - .012) * math.cos(t), (rin(h) - .012) * math.sin(t), h]), .013, "fabric", "#b9b3a4", 5)
    for h in (.9, 2.95, 3.5):
        t = np.linspace(0, 2 * PI, 73)[:-1]
        p.pipe(np.column_stack([(float(rin(h)) - .012) * np.cos(t), (float(rin(h)) - .012) * np.sin(t), t * 0 + h]), .013, "fabric", "#b9b3a4", 5, loop=True)
    # reveals of the windows: thick rounded frames
    def lijst(m, w, z0, z1, r=.10, col="#565e66"):
        n = 18 if w > .5 else 8
        aa = np.linspace(m - w, m + w, n + 1)
        pt = lambda t, h: ((float(rin(h)) + .03) * math.cos(t), (float(rin(h)) + .03) * math.sin(t), h)
        path = [pt(t, z0) for t in aa] + [pt(m + w, h) for h in np.linspace(z0, z1, 6)[1:-1]] + [pt(t, z1) for t in aa[::-1]] + [pt(m - w, h) for h in np.linspace(z1, z0, 6)[1:-1]]
        p.pipe(path, r, "laknieuw", col, 10, loop=True)
        for t in aa[1:-1:3]:
            for h in (z0, z1):
                q = np.array(pt(t, h)); d = np.array([-math.cos(t), -math.sin(t), 0])
                p.cyl(q + d * r * .8, q + d * (r + .03), .022, "staal", "#b9bec2", 8)
    lijst(0., WIN[2], w0, w1)
    for m, w in RUIT:
        lijst(m, w, w0 + .15, w1 - .25)
    for t in (-.37, .37):
        p.pipe([((float(rin(h)) + .02) * math.cos(t), (float(rin(h)) + .02) * math.sin(t), h) for h in np.linspace(w0, w1, 6)], .055, "laknieuw", "#565e66", 8)
    # floor and ceiling
    p.lathe([(.01, 0.), (float(rin(0)) + .01, 0.)][::-1], "traanplaat", "#9aa2a8", 60)
    p.lathe([(.01, zmax - .02), (float(rin(zmax)) + .02, zmax - .02)], "fabric", "#e6e2d8", 60)
    t = np.linspace(0, 2 * PI, 49)[:-1]
    p.pipe(np.column_stack([1.15 * np.cos(t), 1.15 * np.sin(t), t * 0 + zmax - .06]), .05, "glow", rgb("#fff0d2", 1.), 8, loop=True)
    # the console under the window: a bow of slopes, full of buttons, screens and lamps
    aa = np.linspace(-1.18, 1.18, 37)
    prof = [(2.55, .55), (1.92, .62), (1.86, .74), (2.42, 1.02), (float(rin(1.02)) - .02, 1.03)]
    S = np.stack([np.column_stack([r * np.cos(aa), r * np.sin(aa), aa * 0 + h]) for r, h in prof], 0)
    p.sheet(S[:3], "laknieuw", "#4a545d", None, False, flip=False, two=True)
    p.sheet(S[2:4], "laknieuw", "#2c343b", None, False, flip=False, two=True)
    p.sheet(S[3:5], "laknieuw", "#5b656e", None, False, flip=False, two=True)
    rng = np.random.default_rng(11)
    face = lambda t, u: np.array([(1.86 + .56 * u) * math.cos(t), (1.86 + .56 * u) * math.sin(t), .74 + .28 * u])
    out = lambda t: unit(np.array([-.28 * math.cos(t), -.28 * math.sin(t), .56]))
    kl = ["#ff4a2e", "#ffc02e", "#46d36a", "#38b6ff", "#ff7ad1", "#f4f4ea"]
    busy = [(-.86, .17), (-.42, .15), (0., .19), (.42, .15), (.86, .17)]      # screens
    for m, w in busy:
        c, n_ = face(m, .52), out(m)
        side = np.array([math.sin(m), -math.cos(m), 0])
        up = unit(np.cross(side, n_)) * (1 if np.cross(side, n_)[2] > 0 else -1)
        for g, mat, col, d in ((1.16, "laknieuw", "#15191d", .012), (1.0, "bordlicht", "#0c2b38", .022)):
            pts = [c + side * sx * w * 1.9 * g + up * sy * .20 * g + n_ * d for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            p.add(mat, np.array(pts), np.array([(0, 1, 2), (0, 2, 3)]) if np.dot(np.cross(pts[1] - pts[0], pts[2] - pts[0]), n_) > 0 else np.array([(0, 2, 1), (0, 3, 2)]), None, None, col)
        for k in range(9):
            col = kl[k % 6]
            if m == 0.:                                                # in the middle: the way to the station, a curve with a rocket on it
                f = k / 8.
                q = c + side * (-.30 + .6 * f) + up * (-.13 + .26 * f ** .5) + n_ * .03
                p.ball(q, .014 if k < 8 else .03, "bordlicht", "#ffd24a", 8, 4)
            else:
                f = (k + .5) / 9
                L = .02 + .22 * rng.random()
                pts = [c + side * (w * 1.8 * (2 * f - 1) + e * w * .13) + up * (-.17 + v) + n_ * .028 for e, v in ((-1, 0), (1, 0), (1, L), (-1, L))]
                p.add("bordlicht", np.array(pts), np.array([(0, 1, 2), (0, 2, 3)]) if np.dot(np.cross(pts[1] - pts[0], pts[2] - pts[0]), n_) > 0 else np.array([(0, 2, 1), (0, 3, 2)]), None, None, col)
    for t in np.arange(-1.14, 1.15, .035):
        for u in (.08, .20, .84, .95):
            if u in (.20, .84) and any(abs(t - m) < w * 1.12 for m, w in busy):
                continue
            c, n_ = face(t, u), out(t)
            k = rng.random()
            if k < .55:
                p.cyl(c, c + n_ * .03, .017, "bordlicht", kl[rng.integers(6)], 10)
            elif k < .8:
                p.cyl(c, c + n_ * .02, .02, "staal", "#c6cbce", 10)
                p.cyl(c, c + n_ * .06 + unit(np.array([math.cos(t), math.sin(t), 0])) * .02 * (1 if k < .68 else -1), .007, "staal", "#e6e9ea", 6)
    # two sticks, a great red handle with a cap, a little dog that nods stands on the board (Knikhond, its own part)
    for y in (.62, -.62):
        for s in (-.40, .40):
            pass
        c = np.array([1.30, y - .36 * (1 if y > 0 else -1), .0])
        p.cyl(c, c + [0, 0, .55], .06, "laknieuw", "#3a424a", 12)
        p.pipe([c + [0, 0, .5], c + [.0, 0, .66], c + [.04, 0, .80]], .035, "rubber", "#1c1f22", 10)
        p.ball(c + [.045, 0, .83], .055, "laknieuw", "#d8242b", 12, 6)
    # the seats of two: buckets with belts, one for him and one for whoever comes along
    for y in (.62, -.62):
        q = Part()
        w = .30
        back = [(-.10, .40), (.36, .36), (.42, .42), (.36, .50), (-.02, .52), (-.14, .62), (-.30, 1.38), (-.36, 1.46), (-.44, 1.42), (-.26, .50)]
        q.sweep([(0, w, 0), (0, -w, 0)], [(x, zz) for x, zz in back], "laknieuw", "#d9dcd9", up=(0, 0, 1))
        for s in (-1, 1):
            q.sweep([(0, s * w + .035 * s + .035, 0), (0, s * w + .035 * s - .035, 0)], [(x * 1.02, zz * 1.02 + (.05 if zz < .6 else 0)) for x, zz in back], "laknieuw", "#b9bfc2", up=(0, 0, 1))
        cush = rgb("#e2582c") if y > 0 else rgb("#2f7fc4")
        q.box(-.06, .37, -w + .02, w - .02, .49, .57, "fabric", cush, .035)
        for k in range(4):
            z0 = .66 + .18 * k
            x0 = -.13 - .05 * k * .8
            q.boxes([[x0 - .035, x0 + .035, -w + .03, w - .03, z0, z0 + .165]], "fabric", cush, .03, roty(-.20))
        # what he sees of them all the way: a paw or a star sewn on the back, a net with a book and an apple in it, a strap
        n_ = np.array([-math.cos(.20), 0, -math.sin(.20)]); u_ = np.array([-math.sin(.20), 0, math.cos(.20)])
        at_ = np.array([-.300, 0, 1.08]) + n_ * .05
        for o_, c_ in ([(circle(0, 0, .19, 30), "#17386b")] + [(k_, "#ffd24a") for k_ in (poot(0, .01, .125) if y < 0 else [ster(.15)])]):
            opvlak(q, o_, at_, (0, -1, 0), u_, "fabric", c_, .004 if len(o_) == 30 else .009)
        q.box(-.33, -.24, -w + .10, w - .10, .60, .80, "rubber", "#3a4148", .02, roty(-.20))
        q.box(-.35, -.27, -w + .16, -w + .34, .66, .92, "paint", "#d8432f", .01, roty(-.20))
        q.ball((-.31, w - .24, .84), .055, "gloss", "#7fbf3f", 12, 6)
        q.cyl((0, 0, 0), (0, 0, .42), .10, "staal", "#6d7378", 14)
        q.lathe([(.30, 0), (.30, .04), (.12, .08)], "staal", "#6d7378", 20)
        p.put(q, [(.15, y, 0)])
    # behind them: lockers with nets, the hatch, a drawing on the wall, a bottle, a fire extinguisher, a teddy's little hammock
    for t0 in (2.62, 2.95, -2.62, -2.95):
        q = Part().box(2.55, 3.0, -.42, .42, .15, 1.45, "laknieuw", "#dfe3e3", .05)
        q.box(2.53, 2.56, -.36, .36, .22, .76, "laknieuw", "#c9d0d2", .02)
        q.box(2.53, 2.56, -.36, .36, .84, 1.38, "laknieuw", "#f0b429" if t0 > 0 else "#58b09c", .02)
        for h in (.49, 1.11):
            q.box(2.50, 2.54, -.08, .08, h - .015, h + .015, "staal", "#7d8489", .01)
        p.put(q, [(0, 0, 0)], t0)
    q = Part()
    hr = float(rin(1.0)) - .02
    for k in range(3):
        pass
    p.put(q, [(0, 0, 0)])
    out_ = [(-.70, .06), (.70, .06), (.70, 1.98), (-.70, 1.98)]
    fr = np.array([(hr * math.cos(PI / 2 + x / hr), hr * math.sin(PI / 2 + x / hr), h) for x, h in rrect(-.70, .70, .06, 1.98, .30)])
    p.pipe(fr, .06, "laknieuw", SAFETY, 8, loop=True)
    fr = np.array([(hr * math.cos(PI / 2 + x / hr), hr * math.sin(PI / 2 + x / hr), h) for x, h in rrect(-.24, .24, 1.28, 1.76, .23)])
    p.pipe(fr, .035, "staal", "#aeb4b8", 8, loop=True)
    # a rail to hold on to under the ceiling, a lamp at each side
    t = np.linspace(.9, 2 * PI - .9, 40)
    p.pipe(np.column_stack([(float(rin(2.75)) - .22) * np.cos(t), (float(rin(2.75)) - .22) * np.sin(t), t * 0 + 2.75]), .026, "laknieuw", SAFETY, 8)
    for t in np.linspace(1.0, 2 * PI - 1.0, 9):
        r1, r2 = float(rin(2.75)), float(rin(2.75)) - .22
        p.cyl((r1 * math.cos(t), r1 * math.sin(t), 2.75), (r2 * math.cos(t), r2 * math.sin(t), 2.75), .02, "laknieuw", SAFETY, 6)
    # his own drawing: a house, a sun, a rocket and a dog, on a sheet with tape
    q = Part()
    q.box(-.32, .32, -.004, .004, -.24, .24, "paint", "#fbfaf3", 0)
    e = -.008
    q.box(-.32, .32, e, -.004, -.24, -.13, "paint", "#7cc35a", 0)
    q.boxes([[-.24, -.08, e, -.004, -.14, .0]], "paint", "#d8583c", 0)
    q.sheet(np.array([[(-.26, e, .0), (-.06, e, .0)], [(-.16, e, .10), (-.16, e, .10)]], float), "paint", "#8a4b2a", None, False, two=True)
    q.cyl((.22, -.004, .15), (.22, e - .002, .15), .055, "paint", "#f8c11c", 16)
    q.boxes([[.0, .07, e, -.004, -.10, .10]], "paint", "#e9eef0", 0)
    q.sheet(np.array([[(-.01, e, .10), (.08, e, .10)], [(.035, e, .19), (.035, e, .19)]], float), "paint", "#e4572e", None, False, two=True)
    q.boxes([[.15, .25, e, -.004, -.11, -.05], [.24, .30, e, -.004, -.07, -.01]], "paint", "#b98044", 0)
    t = PI + .02
    rr = float(rin(1.85)) - .04
    p.put(q, [(rr * math.cos(t), rr * math.sin(t), 1.95)], t + PI / 2 + PI)
    return p


def knikhond():
    """The little dog on the board: his head (its own part, it nods) and his body."""
    b, h = Part(), Part()
    BR, DB = "#b9783c", "#7a4a22"
    b.lathe([(.001, 0), (.055, 0), (.060, .02), (.048, .07), (.030, .10), (.001, .105)], "gloss", BR, 16, squash=1.0)
    for s in (-1, 1):
        b.ball((.045, s * .032, .018), .022, "gloss", BR, 10, 5)
    b.pipe([(-.05, 0, .03), (-.08, 0, .06), (-.075, 0, .10)], .010, "gloss", DB, 6)
    b.lathe([(.034, .088), (.040, .094), (.034, .100)], "gloss", "#d8242b", 14)
    h.ball((.012, 0, .040), .046, "gloss", BR, 16, 8)
    h.ball((.052, 0, .026), .024, "gloss", "#e6c9a0", 12, 6)
    h.ball((.075, 0, .034), .009, "gloss", "#1a1614", 8, 4)
    for s in (-1, 1):
        h.ball((.047, s * .020, .058), .008, "gloss", "#15110f", 8, 4)
        h.pipe([(.004, s * .038, .068), (-.006, s * .056, .048), (.0, s * .058, .016)], .014, "gloss", DB, 7)
    return b, h


# ------------------------------------------------------------ the capsule that comes home: a bell with a burnt shield; the same windows as the cabin
def capsule():
    p = Part()
    prof = [(.02, -.62), (1.1, -.50), (2.0, -.22), (2.62, .22), (2.74, .52)]
    p.lathe(prof, "staal", "#4a3527", 64, hard=80)
    p.lathe([(2.74, .52), (2.76, .60), (2.70, .72)], "staal", "#b98a55", 64)
    body = lambda h: np.interp(h, [.72, 3.1, 3.5, 3.9], [2.68, 1.36, 1.16, .98])
    h = np.linspace(.72, 3.1, 7)
    p.lathe(np.column_stack([body(h), h]), "laknieuw", "#e6e1d6", 64)
    p.lathe([(1.36, 3.1), (1.18, 3.42), (1.14, 3.9), (.80, 3.96), (.80, 3.72), (.01, 3.72)], "laknieuw", OWN_, 48)
    b = lambda z: body(np.asarray(z, float))
    # scorched by the sky: long brown licks
    rng = np.random.default_rng(3)
    for k in range(40):
        a = rng.random() * 2 * PI
        L, w = .35 + 1.0 * rng.random() ** 2, .08 + .14 * rng.random()
        plaatje(p, [(-w, 0), (w, 0), (w * .45, L * .6), (0, L), (-w * .5, L * .55)], b, a, .74, "laknieuw", rgb("#8a7258" if k % 3 else "#5f4d3d"), .25, .006 + .0004 * k)
    # three windows in front, one at each side, the hatch, and the paw
    for t, w in ((0, .50), (-.62, .34), (.62, .34), (-1.75, .28), (1.75, .28)):
        o = rrect(-w, w, -.30, .30, .16)
        plaatje(p, o * 1.18, b, t, 1.85, "laknieuw", rgb("#40464c"), .2, .030)
        plaatje(p, o, b, t, 1.85, "darkglass", rgb("#6f8ea3"), .2, .042)
    plaatje(p, rrect(-.52, .52, -.85, .75, .22), b, PI, 1.75, "laknieuw", rgb(SAFETY), .2, .024)
    plaatje(p, rrect(-.44, .44, -.77, .67, .18), b, PI, 1.75, "laknieuw", rgb("#dfe2e2"), .2, .034)
    for q in poot(0, 0, .30):
        plaatje(p, q, b, PI, 1.85, "laknieuw", rgb("#17386b"), .2, .044)
    letters(p, "WESTHAVEN", .34, b, 0., 1.17, "laknieuw", rgb("#17386b"), .03, .15)
    for k in range(4):
        t = PI / 4 + k * PI / 2
        q = Part().box(1.18, 1.30, -.10, .10, 3.35, 3.55, "staal", "#7d8489", .02)
        p.put(q, [(0, 0, 0)], t)
    # soft rings of air under it, which come out before it lands
    for r_, z_ in ((2.35, -.30), (1.75, -.62)):
        t = np.linspace(0, 2 * PI, 49)[:-1]
        p.pipe(np.column_stack([r_ * np.cos(t), r_ * np.sin(t), t * 0 + z_]), .34, "doek", "#f08a24" if r_ > 2 else "#f4ead6", 12, loop=True)
    return p


def scherm_(kleur0, kleur1):
    """One parachute above its lines: they come together in the origin. Twenty gores, a hole in the top."""
    p = Part()
    n, m, H, Rr = 20, 10, 17.0, 7.6
    a = np.linspace(0, 2 * PI, n * 4 + 1)
    t = np.linspace(0, 1, m + 1)
    gore = np.abs(np.sin(a * n / 2))
    r = np.array([[Rr * math.sin(.09 + 1.48 * k) * (1 + .05 * g * k) for g in gore] for k in t])
    z = np.array([[H + Rr * .80 * math.cos(.09 + 1.48 * k) + .25 * g * k for g in gore] for k in t])
    P = np.stack([r * np.cos(a), r * np.sin(a), z], 2)
    col = np.zeros((m, n * 4, 4), F)
    for j in range(n * 4):
        for i in range(m):
            col[i, j] = rgb(kleur0 if (j // 4) % 2 else kleur1) if i != 6 else rgb("#ffffff")
    U = np.stack(np.broadcast_arrays(np.linspace(0, 40, n * 4 + 1)[None], (t * 9)[:, None]), 2)
    p.sheet(P, "doek", col, U, True, two=False)
    p.sheet(P[:, ::-1] * .998, "doek", col[:, ::-1], U[:, ::-1], True, two=False)
    k = np.arange(0, n * 4, 4)
    E = P[-1, k]
    p.cyls(E, np.broadcast_to([0, 0, .4], E.shape) + unit(E * [1, 1, 0]) * .12, .022, "touw", "#efe8d8", 5, caps=False)
    p.cyl((0, 0, 0), (0, 0, .5), .06, "touw", "#efe8d8", 8)
    return p


# ------------------------------------------------------------ the arms of the tower. Origin of the bridge: the middle of the rocket at the height of the hatch
def arm():
    """The bridge with the white hatch room at its end; y -4.3 is where the rocket begins, y -19 the tower."""
    p = Part()
    y0, y1 = -19.0, -4.4
    RED_ = "#d5452b"
    p.box(-1.6, 1.6, y0, y1, -.16, 0, "traanplaat", "#aab1b6", .01)
    for s in (-1, 1):
        A, B = np.array([s * 1.5, y0, -1.9]), np.array([s * 1.5, y1 + .3, -.9])
        p.cyl(A, B, .12, "lak", RED_, 10)
        p.cyl((s * 1.5, y0, -.12), (s * 1.5, y1, -.12), .10, "lak", RED_, 10)
        ys = np.linspace(y0, y1, 9)
        lo = np.column_stack([ys * 0 + s * 1.5, ys, np.interp(ys, [y0, y1], [-1.9, -.9])])
        hi = np.column_stack([ys * 0 + s * 1.5, ys, ys * 0 - .12])
        p.cyls(lo, hi, .06, "lak", RED_, 8)
        p.cyls(lo[:-1], hi[1:], .05, "lak", RED_, 8)
        reling(p, [(s * 1.52, y0, 0), (s * 1.52, -8.3, 0)], 1.1, 1.4, "lak", SAFETY)
        # a pane of wire along the walkway, so that one can see the ground far below
        L = -8.3 - y0
        g = np.array([[(s * 1.52, y0, .1), (s * 1.52, y0, 1.05)], [(s * 1.52, -8.3, .1), (s * 1.52, -8.3, 1.05)]], float)
        p.sheet(g, "gaas", "#c9ced2", np.array([[(0, 0), (0, .95)], [(L, 0), (L, .95)]]), False)
    lo = np.linspace(y0, y1, 9)
    p.cyls(np.column_stack([lo * 0 - 1.5, lo, np.interp(lo, [y0, y1], [-1.9, -.9])]), np.column_stack([lo * 0 + 1.5, lo, np.interp(lo, [y0, y1], [-1.9, -.9])]), .05, "lak", RED_, 8)
    # the hatch room: white cloth over hoops, light inside, a bellows towards the rocket
    W = "#f4f5f3"
    for s in (-1, 1):
        p.box(s * 1.56, s * 1.72, -8.3, -4.35, -.05, 2.75, "laknieuw", W, .03)
        for y in np.arange(-8.0, -4.4, .8):
            p.box(s * 1.71, s * 1.78, y - .05, y + .05, -.05, 2.8, "laknieuw", "#c9cdcd", .01)
        p.box(s * 1.53, s * 1.565, -7.6, -5.2, 1.9, 2.1, "glow", rgb("#ffffff", 1.), 0)
        p.box(s * 1.50, s * 1.57, -7.8, -5.0, .95, 1.02, "staal", "#aeb4b8", .01)
    p.box(-1.78, 1.78, -8.35, -4.3, 2.75, 2.95, "laknieuw", W, .05)
    p.box(-1.78, 1.78, -8.35, -4.3, 2.95, 3.0, "laknieuw", OWN_, .02)
    for y in (-8.3,):
        p.box(-1.7, -.95, y - .06, y + .06, 0, 2.75, "laknieuw", W, .02)
        p.box(.95, 1.7, y - .06, y + .06, 0, 2.75, "laknieuw", W, .02)
        p.box(-.95, .95, y - .06, y + .06, 2.2, 2.75, "laknieuw", W, .02)
        write_on(p, "INSTAPPEN", (0, y - .07, 2.47), (-1, 0, 0), (0, 0, 1), .30, .03, "laknieuw", "#17386b", FONT)
    for k in range(5):
        y = -4.35 + .13 * k
        g = .05 if k % 2 else .0
        q = np.array(rrect(-1.15 - g, 1.15 + g, .0 - g * .5, 2.5 + g, .5))
        i = np.array(rrect(-.80, .80, .02, 2.12, .32))
        p.sweep([(0, y, 0), (0, y + .13, 0)], np.column_stack([-q[:, 0], q[:, 1]]), "rubber", "#2a2e33" if k % 2 else "#3b4148", caps=False, up=(0, 0, 1))
    p.box(-1.75, -.80, -4.42, -4.30, 0, 2.75, "laknieuw", W, .02)
    p.box(.80, 1.75, -4.42, -4.30, 0, 2.75, "laknieuw", W, .02)
    p.box(-.80, .80, -4.42, -4.30, 2.12, 2.75, "laknieuw", W, .02)
    # suits' hooks and a wall where everybody who went wrote his name with his hands: prints in all colours
    rng = np.random.default_rng(5)
    kl = ["#e4572e", "#f3b61f", "#35a84a", "#1f6fd0", "#e8468f", "#6f3fa8"]
    for k in range(22):
        s = -1 if k % 2 else 1
        y, z = -7.7 + 2.8 * rng.random(), 1.15 + .62 * rng.random()
        x = s * 1.555
        c, tt = kl[k % 6], rng.random() * .6 - .3
        q = Part()
        q.boxes([[-.004, .004, -.045, .045, -.05, .05]], "laknieuw", c, 0)
        for i, (yy, h) in enumerate(((-.038, .10), (-.013, .115), (.013, .11), (.038, .09))):
            q.boxes([[-.004, .004, yy - .010, yy + .010, .045, .045 + h * .75]], "laknieuw", c, 0)
        q.boxes([[-.004, .004, .045, .085, -.02, .005]], "laknieuw", c, 0)
        p.put(q, [(x - s * .002, y, z)], R=rotx(tt))
    return p


def vangarm():
    """The right arm (x > 0) with which the tower takes the body out of the air; it turns round its hinge, the origin, and reaches along +y. The left one is its mirror."""
    p = Part()
    G_ = "#e8b21e"
    L = 22.6
    p.cyl((0, 0, -2.0), (0, 0, 2.0), .55, "staal", "#7d8489", 20)
    for z in (-1.75, 0, 1.75):
        p.lathe([(.55, z - .2), (.85, z - .2), (.85, z + .2), (.55, z + .2)], "lak", G_, 24)
    # a box of tubes that grows slender towards the end, on its inner side the beam that carries
    A = [(-.55, 1.0, -1.5), (.75, 1.0, -1.5), (-.55, 1.0, 1.5), (.75, 1.0, 1.5)]
    B = [(-.95, L, -.62), (-.30, L, -.62), (-.95, L, .62), (-.30, L, .62)]
    A, B = np.array(A), np.array(B)
    p.cyls(A, B, .17, "lak", G_, 12)
    n = 12
    t = np.linspace(0, 1, n + 1)[:, None]
    Q = [a + (b - a) * t for a, b in zip(A, B)]
    for i, j in ((0, 1), (2, 3), (0, 2), (1, 3)):
        p.cyls(Q[i], Q[j], .075, "lak", G_, 8)
        p.cyls(Q[i][:-1:2], Q[j][1::2], .07, "lak", G_, 8)
        p.cyls(Q[j][1:-1:2], Q[i][2::2], .07, "lak", G_, 8)
    p.cyls(np.array([(0, 0, -1.5), (0, 0, 1.5), (0, 0, -1.5), (0, 0, 1.5)]), A[[0, 2, 1, 3]], .15, "lak", G_, 10)
    p.boxes([[-1.18, -.92, 9.0, L + .2, .55, .82]], "staal", "#aeb4b8", .03)
    for y in np.arange(9.4, L, .75):
        p.boxes([[-1.30, -1.16, y, y + .5, .48, .86]], "rubber", "#22262a", .03)
    for k, y in enumerate(np.arange(9.0, L - .5, 1.0)):
        p.boxes([[-.93, -.90, y, y + .5, .2, .5]], "laknieuw", ZWART if k % 2 else SAFETY, 0)
    # a catwalk on top with a lamp at the end, hydraulic cylinder at the root
    p.box(-.35, .35, 1.2, 9.0, 1.62, 1.68, "traanplaat", "#aab1b6", 0)
    p.cyl((.4, .3, .0), (1.2, 5.6, .0), .22, "staal", "#53585d", 14)
    p.cyl((1.2, 5.6, .0), (.58, 8.6, 0), .13, "staal", "#d6dadc", 12)
    p.ball((-.6, L + .1, .95), .20, "knipper", "#ffb01e", 12, 6)
    return p


def slede():
    """The carriage that carries the two arms up and down the front of the tower. Origin: between the hinges."""
    p = Part()
    for z in (-1.75, 1.75):
        ibeam(p, (-6.2, 0, z), (6.2, 0, z), .7, .5, .06, "lak", "#e8b21e")
    for x in (-5.6, 5.6):
        p.box(x - .5, x + .5, -.75, -.3, -2.6, 2.6, "lak", "#53585d", .04)
        for z in (-2.2, 2.2):
            p.cyl((x - .62, -.55, z), (x + .62, -.55, z), .28, "rubber", "#1d2023", 16)
    for x in (-3.4, 0, 3.4):
        p.box(x - .12, x + .12, -.12, .12, -1.5, 1.5, "lak", "#e8b21e", .02)
    p.cyls([(-5.6, 0, -1.5), (0, 0, 1.5)], [(0, 0, 1.5), (5.6, 0, -1.5)], .12, "lak", "#e8b21e", 10)
    for x in (-1.2, 1.2):
        p.cyl((x, -.5, 1.6), (x, -.5, 2.8), .3, "staal", "#8a9095", 16)
    return p


def kraan():
    """The crane on top of the tower: it turns round the middle of the tower (the origin, on the roof) and carries its load 24 m out along +x."""
    p = Part()
    K = "#e8b21e"
    p.lathe([(1.7, 0), (1.7, .5), (1.4, .7), (1.4, 1.0)], "staal", "#6d7378", 40)
    H = 9.4
    cs = np.array([(-1.1, -1.1), (1.1, -1.1), (1.1, 1.1), (-1.1, 1.1)])
    p.cyls(np.column_stack([cs, [1.0] * 4]), np.column_stack([cs, [H + 1.8] * 4]), .13, "lak", K, 10)
    for k in range(5):
        z0, z1 = 1.0 + k * (H - 1.0) / 5, 1.0 + (k + 1) * (H - 1.0) / 5
        for i in range(4):
            a, b = cs[i], cs[(i + 1) % 4]
            p.cyl((*a, z1), (*b, z1), .07, "lak", K, 8)
            p.cyl((*(a if k % 2 else b), z0), (*(b if k % 2 else a), z1), .065, "lak", K, 8)
    # the jib: a triangle of tubes, the counter jib with its weights, the ropes over the top
    a, b = 1.0, 27.0
    n = 18
    x = np.linspace(a, b, n + 1)
    lo0, lo1, up = np.column_stack([x, x * 0 - .75, x * 0 + H]), np.column_stack([x, x * 0 + .75, x * 0 + H]), np.column_stack([(x[:-1] + x[1:]) / 2, x[:-1] * 0, x[:-1] * 0 + H + 1.5])
    for l in (lo0, lo1, up):
        p.cyl(l[0], l[-1], .10, "lak", K, 10)
    p.cyls(lo0, lo1, .05, "lak", K, 8)
    for l in (lo0, lo1):
        p.cyls(l[:-1], up, .05, "lak", K, 8)
        p.cyls(up, l[1:], .05, "lak", K, 8)
    for s in (-1, 1):
        p.cyl((-10.5, s * .8, H), (0, s * .8, H), .13, "lak", K, 10)
        p.cyl((-10.0, s * .7, H + .1), (0, s * .2, H + 6.6), .035, "staal", "#53585d", 8)
        p.cyl((18.0, s * .1, H + 1.5), (0, s * .2, H + 6.6), .035, "staal", "#53585d", 8)
    p.cyls([(-1.0, -1.0, H + 1.8), (-1.0, 1.0, H + 1.8), (1.0, -1.0, H + 1.8), (1.0, 1.0, H + 1.8)], [(0, -.2, H + 6.7), (0, .2, H + 6.7), (0, -.2, H + 6.7), (0, .2, H + 6.7)], .10, "lak", K, 10)
    for k in range(3):
        p.box(-10.4 + 1.1 * k, -9.4 + 1.1 * k, -1.0, 1.0, H - 1.5, H + .5, "beton", "#c9c7c0", .05)
    p.box(-6.4, -3.6, -.7, .7, H + .1, H + 1.4, "laknieuw", "#e9ebe8", .08)
    p.cyl((-5.0, -.72, H + .75), (-5.0, .72, H + .75), .5, "staal", "#6d7378", 20)
    # the cabin with somebody in it who waves (the glass is dark), and a trolley where the hook hangs
    p.box(1.1, 2.9, 1.05, 2.7, H - 2.3, H - .3, "laknieuw", "#f2f3f0", .10)
    p.box(2.86, 2.94, 1.2, 2.55, H - 1.75, H - .5, "darkglass", "#6f8ea3", .02)
    p.box(1.4, 2.7, 2.66, 2.74, H - 1.6, H - .5, "darkglass", "#6f8ea3", .02)
    p.box(23.0, 25.0, -.8, .8, H - .32, H - .12, "lak", "#53585d", .03)
    for xx in (23.3, 24.7):
        p.cyl((xx, -.9, H - .1), (xx, .9, H - .1), .16, "staal", "#3c4146", 12)
    for s in (-.35, .35):
        p.cyl((24.0 + s, -.12, H - .35), (24.0 + s, .12, H - .35), .3, "staal", "#7d8489", 16)
    p.ball((0, 0, H + 6.95), .22, "knipper", "#ff3b22", 12, 6)
    p.ball((27.1, 0, H + .1), .18, "knipper", "#ff3b22", 12, 6)
    return p


def haak():
    """The block with the clamp that holds a nose at its tip: the origin is the tip, the ropes end at z 3."""
    p = Part()
    p.box(-.75, .75, -.35, .35, 2.0, 3.0, "lak", SAFETY, .08)
    for k in range(4):
        p.boxes([[-.75 + .4 * k, -.55 + .4 * k, -.36, .36, 2.1, 2.9]], "lak", ZWART, 0)
    for s in (-.35, .35):
        p.cyl((s, -.2, 2.75), (s, .2, 2.75), .30, "staal", "#7d8489", 16)
    p.cyl((0, 0, 1.6), (0, 0, 2.0), .14, "staal", "#aeb4b8", 12)
    # a crown with four padded fingers round the point
    p.lathe([(.35, 1.45), (1.1, 1.45), (1.2, 1.55), (1.1, 1.70), (.2, 1.70)], "lak", "#53585d", 28)
    for k in range(4):
        a = PI / 4 + k * PI / 2
        q = Part().pipe([(1.05, 0, 1.55), (1.45, 0, .9), (1.75, 0, -.2), (1.62, 0, -1.6)], .11, "lak", SAFETY, 10)
        q.boxes([[1.38, 1.60, -.28, .28, -1.9, -1.1]], "rubber", "#22262a", .05)
        p.put(q, [(0, 0, 0)], a)
    return p


def kabel():
    """Two ropes of one metre: the game makes them as long as they have to be."""
    p = Part()
    for x in (-.35, .35):
        for y in (-.12, .12):
            p.cyl((x, y, 0), (x, y, 1), .022, "staal", "#3c4146", 6, caps=False)
    return p


def deksel():
    """Half a lid of the shaft (x > 0); the two slide apart into the platform. The origin is the middle of the shaft, its upper side z 0."""
    p = Part()
    r = 4.15
    a = np.linspace(-PI / 2, PI / 2, 33)
    o = np.column_stack([r * np.cos(a), r * np.sin(a)])
    p.prism(o, -.22, 0, "lak", "#6b7277")
    n = np.arange(-r + .2, r, .62)
    for k, y in enumerate(n):
        w = math.sqrt(max(0, (r - .15) ** 2 - (y + .3) ** 2))
        if w > .8:
            strook(p, .05, .65, y, y + .31, .004, "laknieuw", ZWART if k % 2 else SAFETY)
    for t in np.linspace(-1.2, 1.2, 7):
        p.lathe([(.001, .0), (.06, .0), (.06, .02), (.001, .03)], "staal", "#aeb4b8", 10, (3.75 * math.cos(t), 3.75 * math.sin(t), 0))
    return p


def vlam():
    """Fire of one engine: a long drop of light, one metre long downwards; the game stretches it and lets it dance."""
    p = Part()
    t = np.linspace(0, 1, 25)
    prof = np.column_stack([np.maximum(.004, .5 * np.power(1 - t, .55) * (1 + .25 * np.sin(PI * np.minimum(1, t * 2.2)))), -t])
    m = (t[1:] + t[:-1]) / 2
    p.lathe(prof[::-1], "vlam", np.column_stack([m, m, m, m * 0 + 1])[::-1].astype(F), 20, hard=80)
    return p


def knuffel():
    """A little whale of cloth on a cord, as every crew takes something along that shows when there is no weight any more. The origin is where the cord is tied."""
    p = Part()
    B, W = "#4b8fc9", "#f3efe4"
    p.cyl((0, 0, -.30), (0, 0, 0), .004, "touw", "#e8dcc0", 6)
    c = np.array([0, 0, -.40])
    t = np.linspace(-PI / 2, PI / 2, 15)
    body = np.column_stack([np.maximum(.002, .105 * np.cos(t)) * (1 + .10 * np.sin(t)), .15 * np.sin(t)])
    q = Part().lathe(body, "fabric", np.array([rgb(B)] * 14), 22, hard=80)
    p.put(q, [c], R=np.array([[0, 0, 1.0], [0, 1.0, 0], [-1.0, 0, 0]]))
    p.put(Part().lathe(body * [.93, .90], "fabric", rgb(W), 20, hard=80), [c + [.012, 0, -.018]], R=np.array([[0, 0, 1.0], [0, 1.0, 0], [-1.0, 0, 0]]))
    for s in (-1, 1):
        p.ball(c + [.095, s * .072, .012], .013, "gloss", "#15110f", 10, 5)
        p.ball(c + [.101, s * .076, .017], .004, "gloss", "#ffffff", 6, 3)
        f = Part().lathe([(.001, 0), (.028, .03), (.030, .06), (.001, .11)], "fabric", rgb(B), 10, squash=.35)
        p.put(f, [c + [.01, s * .085, -.03]], R=rotz(s * .5) @ rotx(-s * 2.1))
        p.put(Part().lathe([(.001, 0), (.026, .03), (.032, .06), (.001, .10)], "fabric", rgb(B), 10, squash=.35), [c + [-.145, 0, .02]], R=rotx(-s * 1.0) @ np.array([[0, 0, -1.0], [0, 1.0, 0], [1.0, 0, 0]]))
    p.pipe([c + [.140, -.045, -.022], c + [.150, 0, -.032], c + [.140, .045, -.022]], .003, "fabric", "#17386b", 6)
    p.lathe([(.020, -.262), (.026, -.252), (.020, -.242)], "fabric", "#d8242b", 12)
    return p


KH = knikhond
loose("Parachute0", "Parachute1", "RaketVlam", "RaketKabel", "RaketCabine", "gaas")
bouw = lambda: dict(RaketRomp=romp, RaketZij=zijkant, RaketBeen=been, RaketNeus=neus, RaketCabine=cabine, RaketHond=lambda: KH()[0], RaketHondKop=lambda: KH()[1], RaketKnuffel=knuffel,
                    Capsule=capsule, Parachute0=lambda: scherm_("#e4572e", "#fbf6ea"), Parachute1=lambda: scherm_("#1f6fd0", "#fbf6ea"),
                    LanceerArm=arm, LanceerVang=vangarm, LanceerSlede=slede, LanceerKraanTop=kraan, LanceerHaak=haak, RaketKabel=kabel, LanceerDeksel=deksel, RaketVlam=vlam)


def foto(obs, out, put):
    def kleur(ob, c):
        for m in ob.data.materials:
            pass
        return ob
    to_blender(Part().box(-400, 400, -400, 400, -.4, -.01, "stone", "#a9aca9", 0), "grond", material)
    put("RaketRomp", 0, 0, 3)
    put("RaketZij", -6.1, 0, 3, 0)
    put("RaketZij", 6.1, 0, 3, PI)
    put("RaketNeus", 0, 0, 47, PI)
    put("LanceerArm", 0, 0, 63)
    put("RaketZij", 34, 14, .3)
    for k in range(4):
        a = PI / 4 + k * PI / 2
        b = put("RaketBeen", 34 + 2.5 * math.cos(a), 14 + 2.5 * math.sin(a), 1.9, a)
        from mathutils import Matrix
        b.matrix_world = b.matrix_world @ Matrix.Rotation(BEEN_UIT, 4, "Y")
    put("Capsule", 20, 34, 1.0, PI / 2)
    put("Parachute0", 20, 34, 5)
    put("LanceerKraanTop", -40, -10, 0)
    put("LanceerHaak", -16, -10, 5)
    put("LanceerVang", -30, 16, 6)
    put("LanceerSlede", -36, 16, 6)
    put("LanceerDeksel", -12, 26, .1)
    put("RaketCabine", 0, -300, 0)
    put("RaketHond", 2.45, -300, 1.03, PI)
    put("RaketHondKop", 2.45, -300, 1.13, PI)
    put("RaketKnuffel", 1.5, -299.66, 2.36)
    stage(0)
    beeld(out / "v1.png", (46, 78, 6), (4, 0, 34), 24, (900, 1200))
    beeld(out / "v2.png", (9, 17, 4), (0, 0, 7), 24)
    beeld(out / "v3.png", (-12, 14, 70), (0, 0, 62), 26)
    beeld(out / "v4.png", (7, -16, 66), (0, -6, 63.5), 24)
    beeld(out / "v5.png", (44, 26, 2.5), (33, 13, 7), 24)
    beeld(out / "v6.png", (27, 44, 3.0), (20, 34, 3), 28)
    beeld(out / "v7.png", (30, 62, 6), (20, 34, 14), 22)
    beeld(out / "v8.png", (-10, 30, 5), (-34, 4, 7), 22)
    bpy.ops.object.light_add(type="POINT", location=(0, 300, 3.2))
    bpy.context.object.data.energy = 60
    beeld(out / "v9.png", (-1.38, -300, 2.12), (3, -300, 1.27), 18)
    beeld(out / "va.png", (1.4, -300.3, 1.8), (-3, -299.6, 1.1), 18)


if __name__ == "__main__":
    go(bouw(), foto)
