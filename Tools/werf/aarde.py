"""Right through the earth: the yellow pipe with its lid, the lever, the board on which one sees how far the drill is, and what he falls past. Eight rooms of thirty metres
in two shafts and the cave with the heart between them. Every room stands upright: its axis is the origin, its floor z = 0, its wall about six metres from the axis;
nothing solid comes nearer than 4.7. The numbers are those of IslandAarde.h.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P aarde.py -- [--only A,B] [--foto DIR]"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
sys.path.insert(0, str(Path(__file__).resolve().parent))            # the kits put their own folder in front, and there is another visser.py
from visser import vis_, laars
from ruimte import beer, eend

GEEL, ORANJE, ROOD, ZEE, NACHT, ROOM, WIT, ROZE, INKT, GROEN = "#ffc62b", "#ff8a2b", "#e2362b", "#2b86c5", "#17386b", "#ffe9b8", "#f8f5ec", "#ff8fb0", "#1c2126", "#4aa84e"
RIM, WIDE, ROUND, HOOG, SIDE, CAVE, R0, GROT, DIEP = .40, 1.12, 1.72, 30., 15., 20., 6.15, 23., 1.25
OP = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)           # a drawing (right, up) that is seen by whoever looks along -y: right is +x
g0 = np.random.default_rng(41)


# ---------------------------------------------------------------- helpers
def ruis(P, f, seed):
    g = np.random.default_rng(seed)
    s = np.zeros(len(P))
    for k in range(8):
        d = unit(g.normal(size=3))
        s += np.sin(P @ d * f * (.6 + 1.1 * g.random()) + g.random() * 6.3)
    return s / 4.


def meng(a, b, t):
    """Between two colours; t (n,)."""
    return rgb(a)[None] * (1 - t[:, None]) + rgb(b)[None] * t[:, None]


def rondom(p, kleurfn, bult=.22, mat="maan", z0=0., z1=HOOG, na=128, nz=88, seed=1, r=R0, vorm=None, lagen=None, golf=None):
    """The wall of a shaft, seen from the inside: kleurfn(angle, height, place) gives its colours. lagen: [(colour, thickness)] round and round, with sharp edges that wave as golf(angle) says."""
    a = np.linspace(0, 2 * PI, na + 1)
    if lagen:
        zs, tint, z, k = [z0], [lagen[0][0]], z0, 0
        while z < z1 - .02:
            c, d = lagen[k % len(lagen)]
            top = min(z1, z + d)
            m = max(1, int(math.ceil((top - z) / .4)))
            for h in np.linspace(z + (.012 if z > z0 else 0), top - (.012 if top < z1 else 0), m + 1):
                zs.append(h)
                tint.append(c)
            z, k = top, k + 1
        z, tint = np.array(zs[1:]), np.array([rgb(c) for c in tint[1:]])
        nz = len(z) - 1
    else:
        z = np.linspace(z0, z1, nz + 1)
    A, Z = np.meshgrid(a, z, indexing="ij")
    D = np.column_stack([np.cos(A).ravel() * 3, np.sin(A).ravel() * 3, Z.ravel()])
    e = np.clip(np.minimum(Z - z0, z1 - Z) / 1.6, 0, 1).ravel()     # at both ends exactly round, so that the rooms join
    d = bult * ruis(D, .9, seed) + bult * .45 * ruis(D, 2.6, seed + 1)
    if vorm is not None:
        d = d + vorm(A.ravel(), Z.ravel())
    R = r + np.maximum(d * e, -1.2)
    H = Z.ravel() + (golf(A.ravel()) * np.clip(np.minimum(Z - z0, z1 - Z) / 3., 0, 1).ravel() if golf else 0)
    P = np.column_stack([np.cos(A).ravel() * R, np.sin(A).ravel() * R, H])
    i, j = np.meshgrid(np.arange(na), np.arange(nz), indexing="ij")
    i, j, b = i.ravel(), j.ravel(), nz + 1
    T = np.concatenate([np.stack([i * b + j, i * b + j + 1, (i + 1) * b + j + 1], 1), np.stack([i * b + j, (i + 1) * b + j + 1, (i + 1) * b + j], 1)])
    G = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    if np.mean(np.sum(G * -P[T[:, 0]] * (1, 1, 0), 1)) < 0:
        T, G = T[:, ::-1], -G
    N = np.zeros_like(P)
    for k in range(3):
        np.add.at(N, T[:, k], G)
    N = N.reshape(na + 1, nz + 1, 3)
    N[0] += N[na]
    N[na] = N[0]
    N = unit(N.reshape(-1, 3))
    C = np.clip(np.tile(tint, (na + 1, 1)) * kleurfn(A.ravel(), Z.ravel(), D)[:, None] if lagen else kleurfn(A.ravel(), Z.ravel(), D), 0, 1)
    U = np.column_stack([A.ravel() * r, H]) / 3.
    p.add(mat, P, T, N[T], U[T], C[T])
    return p

def wand(a, z, bult, seed, r=R0, z0=0., z1=HOOG):
    """How far from the axis the wall of rondom() lies there (the same bumps)."""
    a, z = np.broadcast_arrays(np.asarray(a, float), np.asarray(z, float))
    D = np.column_stack([np.cos(a).ravel() * 3, np.sin(a).ravel() * 3, z.ravel()])
    e = np.clip(np.minimum(z - z0, z1 - z) / 1.6, 0, 1).ravel()
    return (r + np.maximum((bult * ruis(D, .9, seed) + bult * .45 * ruis(D, 2.6, seed + 1)) * e, -1.2)).reshape(a.shape)


def vuur(p, P, heet, val=0., groot=0., naar=(0, 0, 1), rond=False):
    """Fire on a grid of points P (a,b,3), in M_WerfLava: heet (a,b) says how hot it is (0 black crust with a glimmer in its seams, 1 its bright heart), val how it runs down, groot
    how great the pieces of crust are. naar: the side one sees it from."""
    P = np.asarray(P, float)
    V = P.reshape(-1, 3)
    q = Part().sheet(P, "lava", closed_v=rond)
    for c in q.mats["lava"]:
        T, N = c[1], c[2]
        w = np.broadcast_to(np.asarray(naar(V) if callable(naar) else naar, float), V.shape)[T]
        if np.sum(N * w) < 0:
            c[1], c[2] = T[:, ::-1], -N[:, ::-1]
        K = np.stack(np.broadcast_arrays(np.clip(heet, 0, 1), val, groot, 1.), -1) if np.ndim(heet) == 2 else None
        c[4] = np.array(K.reshape(-1, 4)[c[1]], dtype=c[4].dtype)
    for m, l in q.mats.items():
        for c in l:
            p.add(m, c[0], c[1], c[2], c[3], c[4])
    return p


def strooi(k, z0=1.5, z1=28.):
    """Place k of a scattering that leaves no rows and no holes: angle and height."""
    return 2 * PI * ((.5 + k * .7548776662) % 1), z0 + (z1 - z0) * ((.5 + k * .5698402910) % 1)


def aan(p, q, a, z, r=5.95, schaal=1., kantel=0.):
    """A thing with its back at x = 0 that looks along +x, on the wall: it looks at the axis."""
    p.put(q, [(r * math.cos(a), r * math.sin(a), z)], R=rotz(a + PI) @ rotx(kantel), scale=schaal)
    return p


def plat(q, o, x, mat, col, dik=.03):
    """A flat drawing (right as seen, up) standing on x, looking along +x."""
    o = np.asarray(o, float)
    if np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1]) < 0:
        o = o[::-1]
    q.put(Part().prism(o, 0, dik, mat, col), [(x, 0, 0)], R=np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float))
    return q


def rondje(x, y, rx, ry=None, n=22, turn=0.):
    a = np.arange(n) * 2 * PI / n
    u, v = rx * np.cos(a), (ry or rx) * np.sin(a)
    return np.column_stack([x + u * math.cos(turn) - v * math.sin(turn), y + u * math.sin(turn) + v * math.cos(turn)])


def zacht(o, n=5):
    q = np.asarray(o, float)
    out = []
    for i in range(len(q)):
        a, b, c, d = q[i - 1], q[i], q[(i + 1) % len(q)], q[(i + 2) % len(q)]
        for t in np.arange(n) / n:
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out)


def ogen(q, x, y, z, r, uit=1., kijk=(0, 0)):
    """Two eyes that look along +x."""
    for s in (-1, 1):
        q.ball((x, s * y, z), r, "gloss", "#fbfaf5", 16, 9)
        q.ball((x + r * .62 * uit, s * y + kijk[0] * r, z + kijk[1] * r), r * .52, "gloss", "#15110f", 12, 7)
        q.ball((x + r * 1.06 * uit, s * y + kijk[0] * r + .16 * r, z + kijk[1] * r + .2 * r), r * .13, "gloss", "#ffffff", 6, 4)
    return q


# ---------------------------------------------------------------- at the pipe
def pijp():
    """The pipe in the ground: a yellow ring with stripes, and the dark in it with a dot of daylight at the very end."""
    p = Part()
    n = 48
    a = np.arange(n + 1) * 2 * PI / n
    p.lathe([(1.98, -.05), (1.98, .07), (1.88, .11), (ROUND, .11)], "beton", "#ffffff", n)
    for k in range(16):
        t = (2 * PI * k / 16, 2 * PI * (k + 1) / 16)
        p.lathe([(ROUND, .08), (ROUND, RIM - .07), (ROUND - .07, RIM), (WIDE + .06, RIM), (WIDE, RIM - .05), (WIDE, RIM - .12)], "laknieuw", GEEL if k % 2 else INKT, 6, turn=t)
    prof = [(WIDE, RIM - .10), (WIDE - .02, .16), (.80, .10), (.52, .075), (.28, .062), (.10, .056)]
    tint = ["#3a3227", "#241f1b", "#15130f", "#0b0a09", "#050505"]
    for k in range(5):
        P = np.stack([np.column_stack([r * np.cos(a), r * np.sin(a), np.full(n + 1, z)]) for r, z in prof[k:k + 2]], 1)
        p.sheet(P, "laknieuw", tint[k], None, True, flip=True)
    p.lathe([(.10, .054), (.09, .062), (.001, .064)], "bordlicht", "#dff2ff", 16)
    for k in range(12):                                             # bolts
        b = 2 * PI * (k + .5) / 12
        p.lathe([(.055, .10), (.055, .145), (.03, .16), (.001, .16)], "staal", "#b8bec2", 6, (1.80 * math.cos(b), 1.80 * math.sin(b), 0))
    p.box(-.28, .28, -ROUND - .16, -ROUND + .10, .10, RIM + .04, "staal", "#6d757b", .03)
    return p


def deksel():
    """The lid; origin on its hinge at the back, it lies towards +y."""
    p = Part()
    q = Part().lathe([(1.36, -.03), (1.40, .0), (1.40, .05), (1.34, .09), (1.05, .10), (1.0, .13), (.001, .15)], "laknieuw", ORANJE, 44)
    q.lathe([(.001, -.05), (1.08, -.05), (1.12, -.03), (1.36, -.03)], "laknieuw", GEEL, 44)
    q.lathe([(.62, .135), (.60, .165), (.001, .175)], "laknieuw", GEEL, 40)
    t = np.linspace(PI * .15, PI * .85, 13)
    for z, k in ((.17, 1), (-.045, -1)):                            # a face on both sides: asleep on top, and wide awake beneath
        for s in (-1, 1):
            if k > 0:
                q.pipe(np.column_stack([s * .24 + .12 * np.cos(t), np.full(13, -.16) + .07 * np.sin(t), np.full(13, z + .008)]), .020, "laknieuw", INKT, 7)
            else:
                q.ball((s * .34, .22, z), .20, "gloss", "#fbfaf5", 18, 10)
                q.ball((s * .30, .20, z - .13), .115, "gloss", "#15110f", 14, 8)
                q.ball((s * .30 + .04, .25, z - .225), .03, "gloss", "#ffffff", 8, 5)
        if k > 0:
            q.pipe(np.column_stack([.20 * np.cos(t), .04 + .16 * np.sin(t), np.full(13, z + .008)]), .020, "laknieuw", INKT, 7)
        else:
            o = zacht([(-.62, -.16), (0, -.26), (.62, -.16), (.46, -.62), (0, -.82), (-.46, -.62)], 6)
            q.prism(o, z - .03, z + .02, "laknieuw", "#5a0f22")
            q.prism(zacht([(-.30, -.60), (0, -.48), (.30, -.60), (.18, -.72), (0, -.77), (-.18, -.72)], 6), z - .05, z, "laknieuw", "#ff8fae")
    p.put(q, [(0, ROUND, 0)])
    for s in (-1, 1):
        p.box(s * .20 - .06, s * .20 + .06, -.05, .50, -.02, .10, "staal", "#6d757b", .02)
    p.cyl((-.34, 0, .02), (.34, 0, .02), .05, "staal", "#b8bec2", 12)
    return p


def hoop():
    """The mound round the pipe at the rocket: thrown-up earth with grass, a spade in it."""
    p = Part()
    g = np.random.default_rng(3)
    n = 64
    a = np.linspace(0, 2 * PI, n + 1)
    prof = [(3.05, -.06), (2.85, .06), (2.55, .19), (2.25, .27), (2.02, .22), (1.94, .02)]
    k = 1 + .05 * np.sin(a * 5 + 1) + .035 * np.sin(a * 9)
    P = np.stack([np.column_stack([r * (k if r > 2. else 1) * np.cos(a), r * (k if r > 2. else 1) * np.sin(a), z * (1 + .18 * np.sin(a * 7 + r) * (z > .05))]) for r, z in prof], 1)
    p.sheet(P, "maan", "#8a5a34", np.stack([np.broadcast_to(a[:, None] * 2.4, P.shape[:2]), P[..., 2] * 0 + np.arange(6)[None] * .3], 2) / 3, True, flip=False)
    for _ in range(70):
        b, r, s = g.random() * 2 * PI, 2.1 + .8 * g.random(), .05 + .09 * g.random()
        p.ball((r * math.cos(b), r * math.sin(b), .20 - .22 * abs(r - 2.3)), s, "maan", "#7a4c2a" if g.random() < .6 else "#a07a55", 8, 5)
    s = Part()                                                      # the spade
    s.cyl((0, 0, .34), (0, 0, 1.18), .024, "teak", "#ffffff", 10)
    s.box(-.13, .13, -.02, .02, 1.16, 1.20, "laknieuw", ROOD, .015)
    s.put(Part().prism(zacht([(-.13, .36), (.13, .36), (.14, .08), (0, -.06), (-.14, .08)], 4), -.012, .012, "staal", "#b8bec2"), R=OP)
    p.put(s, [(2.35, -.9, .16)], R=rotz(.5) @ rotx(.22))
    return p


def hendel():
    """The desk with the lever (its arm is a part of its own); he stands at +y and looks along -y."""
    p = Part()
    p.lathe([(.56, 0), (.56, .07), (.50, .10), (.001, .10)], "beton", "#ffffff", 28)
    p.lathe([(.30, .10), (.26, .30), (.24, .72), (.30, .80), (.36, .84), (.36, .92), (.30, .96), (.001, .97)], "laknieuw", ZEE, 30)
    p.lathe([(.365, .855), (.375, .88), (.365, .905)], "laknieuw", GEEL, 30)
    p.box(-.07, .07, -.30, .30, .94, 1.0, "staal", "#6d757b", .02)
    q = Part()                                                      # on its front a drawing: a drill that goes down
    q.prism(rondje(0, 0, .17), 0, .02, "laknieuw", WIT)
    q.prism([(-.07, .06), (.07, .06), (.0, -.12)], .02, .03, "laknieuw", ROOD)
    q.prism([(-.07, .07), (.07, .07), (.07, .11), (-.07, .11)], .02, .03, "laknieuw", INKT)
    p.put(q, [(0, .262, .50)], R=np.array([[-1, 0, 0], [0, 0, 1], [0, 1, 0]], float))
    return p


def arm():
    """The arm of the lever, from its axle; upright is up."""
    p = Part()
    p.cyl((-.10, 0, 0), (.10, 0, 0), .06, "staal", "#b8bec2", 14)
    p.cyl((0, 0, 0), (0, 0, .62), .035, "staal", "#dfe3e6", 14)
    p.ball((0, 0, .68), .115, "gloss", ROOD, 20, 12)
    return p


LAAG = [("#45b6d8", "#1c6fa8"), ("#e2b36a", "#b9834a"), ("#8a5ad0", "#4a2f8a"), ("#5a3a36", "#ff7a2a"), ("#ff4f7f", "#ffb03a"), ("#ff9ec8", "#a8603a"), ("#a88a6a", "#c86ab0"), ("#8a5a34", "#ffcf7a"), ("#6a4526", "#5fae48")]


def bord():
    """The earth cut through, two metres and a half round, on two posts; it looks along +y. The way of the drill runs from the left to the right, as he sees it (from +x to -x). Middle at z = 3.1."""
    p = Part()
    q = Part()                                                      # drawn (right, up) for who looks along -y: x to the right is world -x, put there with R below
    R1, M = 2.35, 3.1
    q.lathe([(.001, -.16), (R1 + .02, -.16), (R1 + .12, -.10), (R1 + .12, .02), (R1, .06), (R1 - .10, .05), (R1 - .10, .0)], "laknieuw", "#3a78c8", 72)
    band = [(R1 - .10, "#4aa84e"), (2.06, "#7a5230"), (1.86, "#a06c3c"), (1.52, "#c98f52"), (1.18, "#b5603a"), (.86, "#8a3a30"), (.56, "#ff7a2a"), (.30, "#ffc62b")]
    for k, (r, c) in enumerate(band):
        w = 1 + (.018 * np.sin(np.arange(90) * 2 * PI / 90 * (7 + k)) if 0 < k < 7 else 0)
        o = rondje(0, 0, 1, 1, 90) * (r * w * np.ones(90))[:, None]
        q.prism(o, -.02, .006 * (k + 1), "bordlicht" if k > 5 else "laknieuw", c)
    h = .06
    ding = lambda o, c, m="laknieuw", z=0.: q.prism(zacht(o, 4), h + z, h + .02 + z, m, c)
    # what lies in the layers, small: fish, a bone, crystals, a flame, a sweet, a sock, a mole, a mushroom
    for x, y in ((-1.80, .62), (-1.62, -.78), (-1.72, .98)):
        ding([(x - .15, y), (x, y + .08), (x + .13, y), (x + .21, y + .07), (x + .21, y - .07), (x + .13, y), (x, y - .08)], "#ffd23f")
    for x, y, t in ((-1.24, .60, .5), (-1.18, -.52, -.6)):
        c, s = math.cos(t), math.sin(t)
        q.prism([(x + u * c - v * s, y + u * s + v * c) for u, v in ((-.15, -.03), (.15, -.03), (.15, .03), (-.15, .03))], h, h + .02, "laknieuw", WIT)
        for u in (-.17, .17):
            for v in (-.05, .05):
                q.prism(rondje(x + u * c - v * s, y + u * s + v * c, .055, n=12), h, h + .02, "laknieuw", WIT)
    for x, y, r in ((-.72, .86, .17), (-.88, .68, .11), (-.80, -.86, .14)):
        q.prism([(x, y + r * 1.4), (x + r * .55, y + r * .3), (x + r * .3, y - r), (x - r * .3, y - r), (x - r * .55, y + r * .3)], h, h + .02, "bordlicht", "#c79aff")
    for x, y in ((-.42, .62), (-.40, -.66)):
        ding([(x, y + .20), (x + .11, y), (x + .06, y - .12), (x - .06, y - .12), (x - .11, y)], "#ffb03a", "bordlicht")
    for x, y, c in ((.44, .62, "#ff6fa8"), (.42, -.64, "#5fd0c0")):
        q.prism(rondje(x, y, .13), h, h + .02, "laknieuw", c)
        q.prism([(x - .025, y - .32), (x + .025, y - .32), (x + .025, y - .13), (x - .025, y - .13)], h, h + .02, "laknieuw", WIT)
    for x, y, c in ((.84, .82, "#e2362b"), (.92, -.72, "#7ac74f")):
        ding([(x - .06, y + .17), (x + .06, y + .17), (x + .06, y - .02), (x + .19, y - .09), (x + .17, y - .17), (x - .02, y - .15), (x - .07, y - .06)], c)
    for x, y in ((1.26, .56), (1.22, -.62)):
        q.prism(rondje(x, y, .15, .13), h, h + .02, "laknieuw", "#3f3a3a")
        q.prism(rondje(x, y - .03, .05, .04, 12), h + .02, h + .035, "laknieuw", ROZE)
    for x, y in ((1.78, .66), (1.62, -.82)):
        ding([(x - .15, y), (x - .09, y + .13), (x + .09, y + .13), (x + .15, y)], ROOD)
        q.prism([(x - .04, y - .13), (x + .04, y - .13), (x + .04, y), (x - .04, y)], h, h + .02, "laknieuw", ROOM)
    # the heart in the middle, and the way right through it
    t = np.linspace(0, 2 * PI, 41)[:-1]
    hart = np.column_stack([16 * np.sin(t) ** 3, 13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)]) / 17. * .27 + (0, .02)
    q.prism([(-R1 + .06, -.10), (R1 - .06, -.10), (R1 - .06, .10), (-R1 + .06, .10)], .062, .080, "laknieuw", "#241a16")
    q.prism(hart, .08, .115, "bordlicht", "#ff3f6a")
    for k in range(10):
        x = -2.06 + 4.12 * k / 9
        q.lathe([(.055, .079), (.05, .095), (.001, .10)], "laknieuw", "#8a7a5a", 12, (x, .17 if k % 2 else -.17, 0))
    p.put(q, [(0, 0, M)], R=np.array([[-1, 0, 0], [0, 0, 1], [0, 1, 0]], float))
    # what stands on both sides: a little rig on the left, a little rocket on the right (he looks along -y: left is +x)
    b = Part()
    for s in (-1, 1):
        b.cyl((s * .22, 0, 0), (s * .10, 0, .55), .022, "laknieuw", GEEL, 8)
        b.cyl((s * .20, 0, .14), (-s * .13, 0, .40), .014, "laknieuw", ROOD, 6)
    b.box(-.32, .32, -.05, .05, -.03, .03, "laknieuw", ROOD, .01)
    b.box(-.13, .13, -.05, .05, .53, .60, "laknieuw", GEEL, .01)
    p.put(b, [((R1 + .08) * math.cos(.02), -.02, M)], R=roty(PI / 2))
    b = Part().lathe([(.10, 0), (.13, .10), (.13, .42), (.10, .56), (.04, .68), (.001, .72)], "laknieuw", WIT, 18)
    b.lathe([(.112, .50), (.04, .69), (.001, .735)], "laknieuw", ROOD, 18)
    for k in range(3):
        c = 2 * PI * k / 3
        b.put(Part().prism([(.10, 0), (.24, -.06), (.24, .06), (.12, .24)], -.012, .012, "laknieuw", ROOD), R=rotz(c) @ OP)
    p.put(b, [(-(R1 + .10), -.02, M)], R=roty(-PI / 2))
    for s in (-1, 1):                                               # the posts
        p.cyl((s * 1.5, -.14, 0), (s * 1.5, -.14, 4.5), .09, "laknieuw", WIT, 16)
        p.lathe([(.26, 0), (.26, .06), (.12, .10), (.12, .14)], "beton", "#ffffff", 20, (s * 1.5, -.14, 0))
        p.ball((s * 1.5, -.14, 4.56), .14, "laknieuw", ROOD, 16, 9)
        p.cyl((s * 1.5, -.14, 5.0), (s * 1.0, .75, 5.05), .03, "laknieuw", WIT, 8)
        p.cyl((s * 1.5, -.14, 4.5), (s * 1.5, -.14, 5.02), .035, "laknieuw", WIT, 8)
        p.put(Part().lathe([(.001, .10), (.07, .09), (.17, .0), (.16, -.02), (.06, .06)], "laknieuw", ROOD, 20).lathe([(.10, .0), (.07, -.04), (.001, -.05)], "bordlicht", "#fff0d0", 16), [(s * 1.0, .78, 5.03)], R=rotx(.5))
    return p


def bordboor():
    """The drill on the board: its point is the origin and looks along -x (to the right, as he sees it)."""
    p = Part()
    q = Part().lathe([(.001, 0), (.05, .05), (.10, .16), (.12, .24), (.12, .30), (.001, .30)], "staal", "#dfe3e6", 20)
    q.lathe([(.09, .30), (.09, .52), (.001, .52)], "laknieuw", ROOD, 16)
    t = np.linspace(0, 1, 40)
    q.pipe(np.column_stack([(.02 + .115 * t) * np.cos(t * 16), (.02 + .115 * t) * np.sin(t * 16), .01 + .25 * t]), .016, "goud", "#ffffff", 6)
    p.put(q, R=roty(PI / 2))
    return p


def bordkind():
    """Who falls, on the board: a round face with a red cap; looks along +y, radius .13."""
    p = Part()
    p.ball((0, 0, 0), .125, "laknieuw", "#f2c29a", 20, 12)
    for s in (-1, 1):
        p.ball((s * .045, .112, .018), .018, "gloss", "#15110f", 8, 5)
    t = np.linspace(PI * 1.2, PI * 1.8, 9)
    p.pipe(np.column_stack([.055 * np.cos(t), np.full(9, .117), .0 + .055 * np.sin(t)]), .009, "laknieuw", INKT, 5)
    q = np.linspace(.12, PI / 2, 9)
    p.lathe(np.column_stack([np.maximum(.001, .137 * np.cos(q)), .137 * np.sin(q) + .012]), "laknieuw", ROOD, 22)
    p.box(-.075, .075, .10, .215, .028, .046, "laknieuw", ROOD, .008)
    return p


# ---------------------------------------------------------------- what floats and what flies out: each about .7 m
def ster_kristal(col="#c79aff"):
    p = Part()
    for d, l in (((0, 0, 1), .42), ((0, 0, -1), .34), ((1, 0, .2), .30), ((-1, .2, 0), .32), ((.1, 1, .1), .31), ((0, -1, -.1), .29)):
        d = unit(np.array(d, float))
        q = Part().lathe([(.09, -.02), (.11, l * .55), (.001, l)], "bordlicht", col, 6, hard=10)
        p.put(q, R=along((0, 0, 0), d))
    return p


def bot():
    p = Part()
    p.cyl((-.26, 0, 0), (.26, 0, 0), .065, "laknieuw", "#f4ecd8", 14)
    for s in (-1, 1):
        for t in (-1, 1):
            p.ball((s * .29, 0, t * .075), .10, "laknieuw", "#f4ecd8", 14, 8)
    return p


def rookring():
    p = Part()
    a = np.arange(28) * 2 * PI / 28
    return p.pipe(np.column_stack([np.cos(a) * .55, np.sin(a) * .55, a * 0]), .14, "fabric", "#f2ece6", 12, loop=True)


def spek():
    """A marshmallow with a face."""
    p = Part()
    p.lathe([(.001, -.30), (.30, -.30), (.38, -.22), (.39, 0), (.38, .22), (.30, .30), (.001, .30)], "fabric", "#ffd3e2", 30, hard=80)
    for s in (-1, 1):
        p.ball((.365, s * .11, .05), .035, "gloss", "#15110f", 8, 5)
        p.ball((.35, s * .20, -.04), .045, "fabric", "#ff8fb0", 10, 6)
    t = np.linspace(PI * 1.2, PI * 1.8, 9)
    p.pipe(np.column_stack([np.full(9, .385), .08 * np.cos(t), .0 + .08 * np.sin(t)]), .014, "gloss", "#15110f", 6)
    return p


def sok(a="#e2362b", b="#f8f5ec", s=1.):
    """A sock, .8 high, seen from the side (y right, z up); it hangs from its top at the origin."""
    p = Part()
    q = Part()
    w, d = .15, .055
    for k in range(5):
        q.box(-d, d, -w, w, -.09 * (k + 1), -.09 * k, "fabric", b if k in (0, 2, 4) else a, .02)
    been = zacht([(-w, -.44), (w, -.44), (w, -.56), (.30, -.60), (.42, -.68), (.40, -.80), (.24, -.83), (-.04, -.81), (-.16, -.70)], 4)
    plat(q, been, -d, "fabric", a, d * 2)
    plat(q, zacht([(.27, -.605), (.42, -.68), (.41, -.80), (.26, -.83)], 4), -d - .008, "fabric", b, d * 2 + .016)
    plat(q, zacht([(-.155, -.56), (-.03, -.62), (-.02, -.76), (-.10, -.78), (-.17, -.70)], 4), -d - .008, "fabric", b, d * 2 + .016)
    p.put(q, scale=s)
    return p


def kop_thee():
    p = Part()
    p.lathe([(.001, -.16), (.15, -.16), (.20, -.10), (.27, .10), (.28, .16), (.255, .16), (.23, .08), (.001, .07)], "gloss", "#ff8a5c", 28)
    p.lathe([(.235, .085), (.001, .095)], "gloss", "#8a4a1c", 24)
    a = np.linspace(-1.35, 1.35, 13)
    p.pipe(np.column_stack([np.full(13, 0.), .24 + .13 * np.cos(a), .02 + .11 * np.sin(a)]), .03, "gloss", "#ff8a5c", 8)
    p.lathe([(.001, -.20), (.26, -.18), (.40, -.13), (.39, -.115), (.24, -.16), (.001, -.17)], "gloss", "#f8f5ec", 30)
    for k in range(6):
        b = 2 * PI * k / 6
        p.ball((.262 * math.cos(b), .262 * math.sin(b), .06), .035, "gloss", "#f8f5ec", 8, 5)
    return p


def paddestoel():
    p = Part()
    p.lathe([(.001, -.32), (.12, -.30), (.09, -.14), (.08, .02)], "laknieuw", "#ffe9b8", 18)
    t = np.linspace(-.12, PI / 2, 12)
    p.lathe(np.column_stack([np.maximum(.001, .34 * np.cos(t)), .02 + .26 * np.sin(t)]), "laknieuw", ROOD, 28, hard=80)
    p.lathe([(.08, .0), (.30, -.02), (.338, -.01)][::-1], "laknieuw", "#ffd9a0", 26)
    for a, h in ((0, .9), (.9, .35), (2.2, .45), (3.3, .3), (4.3, .5), (5.4, .32), (1.6, .75), (3.8, .8)):
        c = math.cos(h)
        p.ball((.33 * c * math.cos(a), .33 * c * math.sin(a), .02 + .255 * math.sin(h)), .05, "bordlicht", "#fff6df", 10, 5)
    return p


def bel():
    return Part().ball((0, 0, 0), .52, "druppel", "#bfe8ff", 36, 18)


# ---------------------------------------------------------------- the rooms
def kamer_zee():
    """The sea behind glass: a whale looks in, corals, stars, shells, sand."""
    p = Part()
    g = np.random.default_rng(11)
    zand = lambda A, Z: 1.2 + .5 * np.sin(A * 2 + 1) + .3 * np.sin(A * 5)

    def kl(A, Z, D):
        t = np.clip((Z - 1.5) / 27, 0, 1)
        c = meng("#0d4f8f", "#5fd6e6", t ** 1.3)
        lijn = np.clip(np.sin(D @ np.array([1.3, .7, 1.9]) + 1.6 * ruis(D, 1.1, 5)) - .82, 0, 1) * 5 * (.3 + t)      # light that plays on it
        c = c + lijn[:, None] * np.array([.5, .75, .7, 0]) * .30
        z = np.clip((zand(A, Z) - Z) / .3, 0, 1)
        return c * (1 - z[:, None]) + rgb("#ecd6a0")[None] * z[:, None]
    rondom(p, kl, .16, "laknieuw", seed=11, vorm=lambda A, Z: -.9 * np.clip((zand(A, Z) - Z) / 1.2, 0, 1))
    # a round window as high as a house, with the whale behind it
    wa, wz = PI * .5, 13.5
    q = Part()
    q.put(Part().lathe([(2.75, -.05), (2.95, .30), (3.25, .34), (3.35, .10), (3.35, -.3)], "goud", "#ffffff", 60), R=roty(PI / 2))
    q.put(Part().lathe([(.001, -.28), (2.8, -.28)], "laknieuw", "#0a3f78", 60), R=roty(PI / 2))
    for k in range(16):
        a = 2 * PI * k / 16
        q.ball((.33, 3.12 * math.cos(a), 3.12 * math.sin(a)), .11, "goud", "#ffffff", 10, 6)
    w = Part()                                                      # its face: it fills the window
    ell_(w, (-.9, .3, -.1), (1.35, 2.6, 2.25), "#2f7cc0")
    ell_(w, (-.72, .3, -1.15), (1.35, 2.2, 1.15), "#d8ecf4")
    t = np.linspace(-1.15, .75, 21)
    w.pipe(np.column_stack([.44 - .16 * t * t, .15 + 1.5 * t, -.86 + .34 * t * t - .1 * t]), .06, "laknieuw", "#12406a", 9)
    w.ball((.14, 1.35, .42), .46, "gloss", "#fbfaf5", 26, 16)
    w.ball((.42, 1.24, .42), .27, "gloss", "#1c4f86", 20, 12)
    w.ball((.58, 1.20, .44), .16, "gloss", "#0b0d10", 16, 10)
    w.ball((.70, 1.27, .56), .055, "bordlicht", "#ffffff", 10, 6)
    w.pipe([(.02, .82, .92), (.24, 1.3, 1.03), (.10, 1.8, .84)], .10, "laknieuw", "#25659f", 10)
    ell_(w, (.16, 1.62, -.32), (.14, .34, .2), "#ff9fb8")
    q.merge(w)
    aan(p, q, wa, wz, 6.05)
    # corals, sponges, anemones, starfish and shells, more of them below
    kleuren = ["#ff5f7f", "#ff9a3a", "#c86ae0", "#ffd23f", "#ff7ab8", "#5fe0b0"]
    for k in range(52):
        a, z = strooi(k, 1., 28.)
        if abs(math.remainder(a - wa, 2 * PI)) * 6 < 3.9 and abs(z - wz) < 4.2:
            continue
        q, c, soort, s = Part(), kleuren[g.integers(6)], g.integers(4), 1.0 + .9 * g.random()
        if soort == 0:                                              # branches
            for j in range(6):
                b = -1.1 + 2.2 * j / 5
                e = np.array([.30 + .3 * g.random(), .75 * math.sin(b), .85 * math.cos(b)])
                q.pipe([(0, 0, 0), e * .5 + (.12, 0, 0), e], .075, "laknieuw", c, 8)
                q.ball(tuple(e), .10, "laknieuw", c, 8, 5)
        elif soort == 1:                                            # an anemone
            q.put(Part().lathe([(.34, 0), (.30, .22), (.001, .26)], "laknieuw", c, 18), R=roty(PI / 2))
            for j in range(12):
                b = 2 * PI * j / 12
                q.pipe([(.20, .22 * math.cos(b), .22 * math.sin(b)), (.45, .36 * math.cos(b), .36 * math.sin(b)), (.62, .36 * math.cos(b + .3), .36 * math.sin(b + .3))], .045, "laknieuw", "#ffe0ee", 6)
        elif soort == 2:                                            # a starfish with a face
            o = []
            for j in range(10):
                b, r = PI / 2 + j * PI / 5, .55 if j % 2 == 0 else .25
                o.append((r * math.cos(b), r * math.sin(b)))
            plat(q, zacht(o, 4), 0, "laknieuw", c, .13)
            ogen(q, .14, .08, .05, .045)
        else:                                                       # tubes
            for j in range(4):
                b, h = 2 * PI * j / 4, .45 + .5 * g.random()
                q.put(Part().lathe([(.10, 0), (.15, h), (.12, h), (.08, h - .25), (.001, h - .3)], "laknieuw", c, 12), [(.0, .2 * math.cos(b), .2 * math.sin(b))], R=roty(PI / 2 - .5 * (1 if j % 2 else .4)))
        aan(p, q, a, z, 5.9, s)
    ch = Part()                                                     # a chest full of gold in the sand
    ch.box(0, .8, -.6, .6, 0, .5, "teak", "#8a5a2c", .03)
    ch.box(-.1, .75, -.62, .62, .55, .75, "teak", "#8a5a2c", .06, R=roty(-.5))
    for j in range(26):
        ch.lathe([(.075, 0), (.075, .02), (.001, .02)], "goud", "#ffffff", 10, (.12 + .56 * g.random(), -.46 + .92 * g.random(), .47 + .12 * g.random()))
    aan(p, ch, 4.2, 1.9, 5.5)
    return p


def ell_(p, at, r, col, mat="laknieuw", seg=28, rows=16):
    from gereed import ell
    return ell(p, at, r, col, mat, seg, rows)


def vissen():
    """A shoal that goes round, five metres from the axis; the game turns it (seen from above from +x to +y)."""
    p = Part()
    g = np.random.default_rng(6)
    for k in range(17):
        a, z, s = 2 * PI * k / 17 + .1 * g.random(), 1.5 * math.sin(k * 1.9), 1.4 + 1.6 * g.random()
        c, d = [("#ffb52e", "#fff1c8"), ("#ff5f4a", "#ffd9c0"), ("#48d0c0", "#e0fff4")][k % 3]
        p.put(vis_(Part(), c, d, s), [(4.95 * math.cos(a), 4.95 * math.sin(a), z)], yaw=a + PI / 2)
    return p


def kamer_botten():
    """Sandstone in layers, with somebody very big in it: he falls right through its ribs."""
    p = Part()
    lagen = [("#e8c27e", 1.5), ("#c98f52", .7), ("#f0d8a4", 1.9), ("#b5713e", 1.1), ("#dba663", 2.1), ("#8f5230", .5), ("#e2b36a", 1.4), ("#c47a44", 1.2)]
    rondom(p, lambda A, Z, D: .93 + .10 * ruis(D, 1.7, 4), .26, "maan", seed=21, lagen=lagen, golf=lambda A: .75 * np.sin(A * 2 + .6) + .22 * np.sin(A * 7))
    B, BD = "#f6eedc", "#d9c7a2"
    # the spine runs down the wall at angle 0, ribs come from it and lie round him
    for k in range(22):
        z = 3.4 + 1.12 * k
        a = .10 * math.sin(k * .5)
        q = Part()
        ell_(q, (0, 0, 0), (.44, .40, .40), B, seg=18, rows=10)
        q.pipe([(.0, 0, 0), (-.5, 0, .22)], .15, "laknieuw", B, 10)
        for s in (-1, 1):
            q.pipe([(0, 0, 0), (0, s * .62, .10)], .13, "laknieuw", B, 10)
        p.put(q, [(5.35 * math.cos(a), 5.35 * math.sin(a), z)], yaw=a + PI)
        if 2 <= k <= 17:
            r = 5.05
            for s in (-1, 1):
                t = np.linspace(.10, 2.35 - .5 * abs(k - 9) / 9, 26)
                d = -1.1 * np.sin(t * .62) ** 2
                rr = r + .10 * np.sin(t * 3)
                w = np.linspace(1, .45, 26)
                p.sweep(np.column_stack([rr * np.cos(a + s * t), rr * np.sin(a + s * t), z + d]), np.column_stack([.10 * np.cos(np.arange(10) * PI / 5), .19 * np.sin(np.arange(10) * PI / 5)]), "laknieuw", B if k % 2 else BD, True, False, True, hard=80, scale=w)
    # shells turned to stone, a footprint, a small one with a ball
    g = np.random.default_rng(5)
    for a, z, s in ((2.3, 5., 1.2), (3.9, 9., .8), (2.9, 14., 1.0), (4.4, 21., 1.3), (1.9, 25., .8), (3.4, 27., .7), (5.0, 3., .9)):
        q = Part()
        t = np.linspace(0, 6 * PI, 90)
        r = .06 * np.exp(t * .118)
        q.sweep(np.column_stack([np.full(90, .04), r * np.cos(t), r * np.sin(t)]), np.column_stack([np.cos(np.arange(8) * PI / 4), np.sin(np.arange(8) * PI / 4)]) * .5, "laknieuw", "#fff0d0", True, False, True, up=(1, 0, 0), hard=80, scale=.02 + r * .34)
        aan(p, q, a, z, 5.95, s, g.random() * 6)
    # the skull of its friend, with its mouth open (the jaw is a part of its own); it looks along +x
    aan(p, schedel(), PI * .94, 17.5, 6.1, 1.6)
    return p


def schedel():
    """A great lizard's skull from the side and in front, teeth and all, 3.6 m long; its back in the wall."""
    p = Part()
    B = "#f6eedc"
    ell_(p, (-.2, 0, .72), (1.0, 1.05, .86), B)
    ell_(p, (.52, 0, .42), (.98, .78, .46), B)
    ell_(p, (1.02, 0, .34), (.46, .62, .34), B)
    for s in (-1, 1):
        ell_(p, (.44, s * .62, .86), (.34, .22, .30), "#2a201a", "laknieuw", 20, 12)
        p.ball((.58, s * .70, .86), .12, "bordlicht", "#ffd23f", 14, 8)              # a little light in its eye: it winks
        ell_(p, (1.34, s * .24, .54), (.10, .08, .07), "#2a201a", "laknieuw", 12, 8)
        p.pipe([(.10, s * .82, 1.10), (.52, s * .84, 1.22), (.86, s * .62, 1.06)], .10, "laknieuw", B, 10)
        for k in range(6):
            x = .22 + .20 * k
            y = s * (.70 - .10 * k * k / 12)
            p.lathe([(.075, .0), (.05, -.16), (.001, -.30)][::-1], "laknieuw", "#ffffff", 10, (x, y, .16))
    return p


def kaak():
    """Its lower jaw; the hinge is the origin."""
    return Part().put(kaakje(), scale=1.6)


def kaakje():
    p = Part()
    B = "#ece0c6"
    for s in (-1, 1):
        p.pipe([(0, s * .72, 0), (.55, s * .70, -.08), (1.10, s * .48, -.06), (1.38, s * .14, -.02)], .13, "laknieuw", B, 12)
        for k in range(5):
            p.lathe([(.07, 0), (.045, .14), (.001, .26)], "laknieuw", "#ffffff", 10, (.42 + .19 * k, s * (.68 - .08 * k * k / 8), .04))
    ell_(p, (1.30, 0, -.03), (.22, .30, .14), B, seg=16, rows=10)
    ell_(p, (.86, 0, -.08), (.62, .36, .10), "#ff7a8a", "fabric", 20, 10)
    return p


def kamer_kristal():
    """Dark violet rock full of crystals that glow."""
    p = Part()
    g = np.random.default_rng(31)

    def kl(A, Z, D):
        c = meng("#241a4a", "#5a3a9a", np.clip(.5 + .5 * ruis(D, .9, 8), 0, 1))
        ader = np.clip(1 - np.abs(ruis(D, 1.4, 9)) * 9, 0, 1)
        return c + ader[:, None] * np.array([.35, .20, .55, 0]) * .9
    rondom(p, kl, .34, "maan", seed=31)
    tint = ["#b98aff", "#7fd8ff", "#ff9ae0", "#9affd8", "#ffe08a"]
    vorm_ = []
    for k in range(5):                                              # five clusters
        q = Part()
        for j in range(7):
            b, u = 2 * PI * j / 7 + g.random(), .15 + .75 * g.random()
            d = unit(np.array([1., u * math.cos(b), u * math.sin(b)]))
            l, r = .55 + .95 * g.random() * (1.4 - u), .10 + .10 * g.random()
            c = Part().lathe([(r * .82, -.1), (r, l * .72), (.001, l)], "bordlicht" if j % 3 else "gloss", tint[k], 6, hard=10)
            q.put(c, [(0, .30 * u * math.cos(b), .30 * u * math.sin(b))], R=along((0, 0, 0), d))
        vorm_.append(q)
    n = 58
    for k in range(n):
        a, z = strooi(k, 1., 29.)
        aan(p, vorm_[g.integers(5)], a, z, 6.1, .8 + .8 * g.random() ** 1.5, g.random() * 6)
    for k in range(11):                                             # and a few as long as he is, twice
        q = Part()
        d = unit(np.array([.30, math.cos(k * 2.1), .9 * math.sin(k * 2.1)]))
        q.put(Part().lathe([(.20, -.2), (.27, 1.9), (.001, 2.7)], "bordlicht" if k % 2 else "gloss", tint[k % 5], 6, hard=10), R=along((0, 0, 0), d))
        q.put(Part().lathe([(.13, -.2), (.17, 1.0), (.001, 1.5)], "bordlicht", tint[(k + 1) % 5], 6, hard=10), R=along((0, 0, 0), unit(d + (.35, .3, -.25))))
        aan(p, q, 1.0 + k * 2.399, 2.5 + 2.5 * k, 6.15)
    # a harp of crystal rods along the wall, from high to low
    for k in range(13):
        a = .6 + .11 * k
        l = 1.0 + .17 * k
        p.cyl((5.45 * math.cos(a), 5.45 * math.sin(a), 15 - l), (5.45 * math.cos(a), 5.45 * math.sin(a), 15 + l * .3), .065, "bordlicht", tint[k % 5], 8)
    a = np.linspace(.5, 2.02, 25)
    p.pipe(np.column_stack([5.5 * np.cos(a), 5.5 * np.sin(a), 15.35 + .5 * (a - .5) / 1.5 + 0 * a]), .11, "goud", "#ffffff", 10)
    return p


def kamer_draak():
    """Black rock with fire behind its cracks; on a ledge sleeps a dragon (a part of its own)."""
    p = Part()

    def kl(A, Z, D):
        c = meng("#2a2020", "#5a4038", np.clip(.5 + .5 * ruis(D, 1.0, 14), 0, 1))
        v = np.abs(ruis(D, .75, 15))
        warm = np.clip(1 - v * 3.2, 0, 1) ** 2
        return c + warm[:, None] * np.array([.55, .12, .02, 0])
    rondom(p, kl, .34, "maan", seed=41)
    # the cracks themselves: glowing lines that wander over the wall
    g = np.random.default_rng(42)
    for k in range(22):
        a, z = g.random() * 2 * PI, 2 + 26 * g.random()
        pts, da = [], (g.random() - .5) * .5
        for j in range(13):
            pts.append((a, z))
            da = da * .6 + (g.random() - .5) * .42
            a += da * .55
            z += (.55 if k % 2 else -.55) * (.4 + g.random())
            z = min(28.6, max(1.4, z))
        q = np.array(pts)
        u = np.linspace(0, 12, 49)
        q = np.column_stack([np.interp(u, np.arange(13), q[:, 0]) + .012 * np.sin(u * 5 + k), np.interp(u, np.arange(13), q[:, 1]) + .10 * np.sin(u * 3.1 + k)])
        w = (.07 + (.22 if k % 3 else .38) * np.sin(np.linspace(.03, PI - .03, 49))) * (1 + .22 * np.sin(np.linspace(0, 34, 49) + k))
        d = np.gradient(q * (5.9, 1), axis=0)
        d = np.column_stack([-d[:, 1], d[:, 0]]) / np.linalg.norm(d, axis=1)[:, None]
        # it follows the bumps of the wall, a hand thick in the middle and its edges in the rock
        rij, heet, lang = [], [], np.sin(np.linspace(.0, PI, 49)) ** .6
        for f, op, h in ((-1, -.10, 0.), (-.72, .03, .22), (-.38, .07, .72), (0, .085, 1.), (.38, .07, .72), (.72, .03, .22), (1, -.10, 0.)):
            a_, z_ = q[:, 0] + d[:, 0] * w * f / 5.9, q[:, 1] + d[:, 1] * w * f
            r = wand(a_, z_, .34, 41) - op
            rij.append(np.column_stack([r * np.cos(a_), r * np.sin(a_), z_]))
            heet.append(h * (.25 + .75 * lang))
        vuur(p, np.stack(rij, 1), np.stack(heet, 1), 0., 0., lambda V: V * (-1, -1, 0))
    # the ledge, warm stones round it
    t = np.linspace(-.66, .66, 19)
    for k, (z0, r0) in enumerate(((11.0, 4.05), (10.4, 4.7))):
        o = [(6.6 * math.cos(b), 6.6 * math.sin(b)) for b in t] + [((r0 + .12 * math.sin(b * 9)) * math.cos(b), (r0 + .12 * math.sin(b * 9)) * math.sin(b)) for b in t[::-1]]
        p.prism(o, z0 - .6, z0, "maan", "#5a453c" if k == 0 else "#40302a")
    for k in range(9):
        b = -.55 + 1.1 * k / 8
        p.ball((4.18 * math.cos(b), 4.18 * math.sin(b), 11.02), .13 + .05 * (k % 3), "maan", "#6a544a", 9, 6)
    for n, (a, z, l) in enumerate(((2.2, 8, 5.), (3.4, 22, 7.), (4.6, 12, 6.), (2.9, 28, 8.), (5.4, 27, 9.))):      # falls of kind fire, with a pool below them
        t, b = np.linspace(0, 1, 34), np.linspace(-PI * .62, PI * .62, 15)                  # round at the front, open where it lies against the rock
        dik = .46 * (.72 + .55 * t + .10 * np.sin(t * 17 + n) + .05 * np.sin(t * 41 + 2 * n)) * np.sqrt(np.minimum(1, t / .10))      # it wells up out of the rock
        a_ = a + .03 * np.sin(t * 7 + n)
        r = wand(a_, z - l * t, .34, 41) + .10 - .34 * np.sin(np.minimum(t * 1.5, 1.) * PI / 2)
        B, S = np.meshgrid(b, t, indexing="ij")
        ribbel = 1 + .10 * np.sin(B * 7 + S * 6 + n) + .05 * np.sin(B * 13 - S * 9)
        uit, opzij = dik[None] * np.cos(B) * ribbel, dik[None] * np.sin(B) * 1.15
        R_ = r[None] - uit
        P = np.stack([R_ * np.cos(a_)[None] - opzij * np.sin(a_)[None], R_ * np.sin(a_)[None] + opzij * np.cos(a_)[None], np.broadcast_to(z - l * t, B.shape)], -1)
        vuur(p, P, np.clip(np.cos(B * .80) ** 1.3 * (.70 + .30 * S) + .10 * np.sin(B * 5 + S * 11 + n), 0, 1), 1., .15, lambda V: V * (-1, -1, 0))
        # the pool: a dish of fire on a shelf of stones, hottest where the fall comes in
        c, f = np.linspace(0, 2 * PI, 41), np.linspace(1, 0, 13)
        C, F_ = np.meshgrid(c, f, indexing="ij")
        r1 = max(5.85, float(wand(a, z - l, .34, 41)) - .35)
        X, Y = .92 * F_ * np.cos(C) * (1 + .05 * np.sin(C * 3 + n)), 1.10 * F_ * np.sin(C)
        Zp = z - l - .02 + .16 * np.exp(-((X ** 2 + Y ** 2) / .12)) - .10 * F_ ** 4
        P = np.stack([(r1 + X) * math.cos(a) - Y * math.sin(a), (r1 + X) * math.sin(a) + Y * math.cos(a), Zp], -1)
        vuur(p, P, np.clip(1.05 - .95 * np.hypot(X, Y), .12, 1), 0., .25)
        p.lathe([(.05, -.95), (.50, -.62), (.86, -.30), (1.00, -.12), (.95, -.03)], "maan", "#4a362e", 22, ((r1) * math.cos(a), (r1) * math.sin(a), z - l), hard=60)
        for k in range(9):
            b_ = PI / 2 + PI * (k + .5) / 9 + .12 * math.sin(k * 5. + n)
            x, y = .93 * math.cos(b_), 1.10 * math.sin(b_)
            p.ball(((r1 + x) * math.cos(a) - y * math.sin(a), (r1 + x) * math.sin(a) + y * math.cos(a), z - l - .05), .17 + .06 * ((k * 3 + n) % 4) / 3, "maan", "#5a453c", 9, 6)
    return p


def draak():
    """It sleeps, curled up, its chin on its tail; origin under its belly, it looks along +x. Four metres."""
    return Part().put(draakje(), scale=1.55)


def draakje():
    p = Part()
    G, L, W = "#4fae5a", "#e8e08a", "#ff9a3a"
    ell_(p, (-.10, 0, .52), (.95, .80, .56), G)
    ell_(p, (.02, 0, .40), (.85, .70, .42), L)
    t = np.linspace(.2, 4.4, 30)
    r = np.linspace(1.12, 1.30, 30)
    p.sweep(np.column_stack([-.05 + r * np.cos(PI + t), r * np.sin(PI + t) * .92, np.full(30, .22)]), np.column_stack([np.cos(np.arange(12) * PI / 6), np.sin(np.arange(12) * PI / 6)]), "laknieuw", G, True, False, True, hard=80, scale=np.linspace(.30, .06, 30))
    ell_(p, (1.02, .12, .52), (.44, .36, .32), G)
    ell_(p, (1.38, .12, .44), (.30, .28, .20), G)
    for s in (-1, 1):
        ell_(p, (1.60, .12 + s * .11, .54), (.07, .05, .05), "#2f7a3a", seg=10, rows=6)
        a = np.linspace(-1., 1., 9)
        p.pipe(np.column_stack([1.24 + .02 * a, .12 + s * (.31 + .015 * a * a) + 0 * a, .60 - .07 * (1 - a * a)]) + np.column_stack([a * .12, a * 0, a * 0]), .024, "laknieuw", INKT, 6)      # a shut eye
        p.lathe([(.09, 0), (.06, .18), (.001, .36)], "laknieuw", "#fff0d0", 12, (.82, .12 + s * .20, .74))
        w = zacht([(0, 0), (.30, .55), (.72, .70), (.62, .34), (.86, .16), (.52, .02), (.50, -.18), (.2, -.12)], 4)
        q = Part().prism(w, -.02, .02, "fabric", W)
        p.put(q, [(-.30, s * .55, .86)], R=rotz(PI + s * .5) @ rotx(s * -1.1 + PI / 2 * (0)))
    for k in range(7):
        x = -.85 + .24 * k
        p.lathe([(.11, 0), (.001, .24)], "laknieuw", W, 8, (x, 0, .52 + .53 * math.sqrt(max(0., 1 - ((x + .1) / .97) ** 2))))
    return p


def kamer_snoep():
    """Cake in layers, chocolate that drips, doughnuts, lollipops, canes and bears of jelly."""
    p = Part()
    g = np.random.default_rng(51)
    lagen = [("#ff9fc0", 2.3), ("#fff4dc", .5), ("#f7c25e", 2.0), ("#6a3418", .8), ("#ffd98a", 2.2), ("#fff4dc", .5), ("#7fdcb4", 2.0), ("#ff6f9c", .8)]
    rondom(p, lambda A, Z, D: .95 + .06 * ruis(D, 3., 3), .10, "laknieuw", seed=51, lagen=lagen, golf=lambda A: .22 * np.sin(A * 3) + .10 * np.sin(A * 8 + 1))
    # the chocolate edge on top, with drops
    n = 120
    a = np.linspace(0, 2 * PI, n + 1)
    drop = 1.6 + 1.1 * np.abs(np.sin(a * 6 + .7)) ** 3 + .9 * np.abs(np.sin(a * 11)) ** 4
    f = np.linspace(0, 1, 9)
    P = np.stack([np.column_stack([(6.2 - .52 * math.sin(PI * min(1., k * 1.02)) ** .5) * np.cos(a), (6.2 - .52 * math.sin(PI * min(1., k * 1.02)) ** .5) * np.sin(a), 29.9 - k * drop]) for k in f], 1)
    p.sheet(P, "gloss", "#5a2c18", None, True, flip=False)
    for k in range(9):                                              # doughnuts
        q = Part()
        b = np.arange(30) * 2 * PI / 30
        q.pipe(np.column_stack([b * 0 + .22, np.cos(b) * .72, np.sin(b) * .72]), .36, "laknieuw", "#d99a56", 14, loop=True)
        q.pipe(np.column_stack([b * 0 + .34, np.cos(b) * .72, np.sin(b) * .72]), .32, "gloss", ["#ff7fb0", "#7a4326", "#8fe0ff", "#fff4dc"][k % 4], 14, loop=True)
        for _ in range(26):
            c, r = g.random() * 2 * PI, .72 + .20 * (g.random() - .5) * 2
            q.ball((.645, r * math.cos(c), r * math.sin(c)), .045, "laknieuw", ["#ffd23f", "#e2362b", "#4aa84e", "#2b86c5", "#ffffff"][g.integers(5)], 7, 4)
        aan(p, q, k * 2.399, 3. + 2.6 * k, 5.95, 1.15 + .45 * (k % 2))
    for k in range(8):                                              # lollipops
        q = Part()
        r = .62
        q.pipe([(.0, 0, -1.7), (.30, 0, -1.2), (.42, 0, -.4)], .05, "laknieuw", WIT, 8)
        o = Part().lathe([(.001, -.11), (r - .05, -.11), (r, -.05), (r, .05), (r - .05, .11), (.001, .11)], "gloss", ["#ff5f7f", "#ffb52e", "#5fd0c0", "#b98aff"][k % 4], 34)
        t = np.linspace(.3, 5 * PI, 70)
        o.pipe(np.column_stack([.036 * t * np.cos(t), .036 * t * np.sin(t), np.full(70, .11)]), .045, "gloss", "#ffffff", 6)
        q.put(o, [(.42, 0, .1)], R=roty(PI / 2))
        aan(p, q, 1.2 + k * 2.399, 4.4 + 3.05 * k, 5.95, 1.35 + .3 * (k % 3))
    for k in range(8):                                              # canes
        q = Part()
        t = np.concatenate([np.zeros(12), np.linspace(0, PI, 14)[1:]])
        z = np.concatenate([np.linspace(-1.2, .6, 12), .6 + .42 * np.sin(np.linspace(0, PI, 14)[1:])])
        y = np.concatenate([np.zeros(12), .42 - .42 * np.cos(np.linspace(0, PI, 14)[1:])])
        w = np.column_stack([np.full(len(z), .16), y, z])
        for j in range(len(w) - 1):
            q.cyl(tuple(w[j]), tuple(w[j + 1] + (w[j + 1] - w[j]) * .06), .13, "gloss", "#e2362b" if j % 2 else "#ffffff", 12, caps=True)
        aan(p, q, 2.4 + k * 2.399, 5. + 2.9 * k, 5.95, 1.55, (-1) ** k * .3)
    for k in range(14):                                             # bears of jelly
        q, c = Part(), ["#ff4a4a", "#ffb52e", "#5fd05a", "#4aa8ff", "#c86ae0"][k % 5]
        ell_(q, (.14, 0, 0), (.20, .30, .36), c, "gloss", 18, 10)
        ell_(q, (.18, 0, .46), (.20, .24, .22), c, "gloss", 18, 10)
        for s in (-1, 1):
            ell_(q, (.16, s * .19, .66), (.08, .09, .09), c, "gloss", 12, 7)
            ell_(q, (.26, s * .28, .10), (.12, .10, .10), c, "gloss", 12, 7)
            ell_(q, (.28, s * .17, -.32), (.16, .11, .11), c, "gloss", 12, 7)
        ogen(q, .36, .085, .50, .035)
        aan(p, q, .5 + k * 2.399, 2.2 + 1.9 * k, 5.95, 1.35)
    return p


def kamer_kwijt():
    """Here is everything that was ever lost: socks on a line that winds round, a bear, an umbrella, keys, a boot, an alarm clock, a car, and the back of a washing machine."""
    p = Part()
    g = np.random.default_rng(61)
    rondom(p, lambda A, Z, D: meng("#6a4a3a", "#a8805a", np.clip(.5 + .5 * ruis(D, 1.0, 18) + .15 * np.sin(Z * 2.2), 0, 1)), .30, "maan", seed=61)
    # the line: one and a half times round, from the top to the floor
    n = 180
    t = np.linspace(0, 1, n)
    a, z = 2 * PI * 2.6 * t, 27.6 - 24. * t
    slap = -.28 * np.abs(np.sin(t * PI * 26))
    L = np.column_stack([5.25 * np.cos(a), 5.25 * np.sin(a), z + slap])
    p.pipe(L, .022, "touw", "#f0e2c0", 6)
    kl = [("#e2362b", "#f8f5ec"), ("#2b86c5", "#ffd23f"), ("#4aa84e", "#f8f5ec"), ("#ff8fb0", "#7a3fa8"), ("#ff8a2b", "#17386b"), ("#8a5ad0", "#bfe8ff"), ("#1c2126", "#ffc62b")]
    sokken = [sok(*c) for c in kl]
    for k in range(52):
        i = int((k + .5) / 52 * (n - 1))
        p.put(sokken[(k * 3) % 7], [tuple(L[i] - (0, 0, .01))], yaw=a[i] + PI + .25 * (g.random() - .5), scale=1.25 + .7 * g.random() * (k % 4 == 0))
        p.put(Part().box(-.03, .03, -.025, .025, -.07, .07, "teak", "#e8c890", .008), [tuple(L[i])], yaw=a[i])
    def ding(q, a_, z_, s=1., k_=0.):
        aan(p, q, a_, z_, 5.85, s * 1.45, k_)
    q = Part()                                                      # a washing machine from behind: that is where they come from
    q.box(-.4, .55, -.75, .75, -.85, .85, "laknieuw", "#f4f6f7", .06)
    q.put(Part().lathe([(.52, 0), (.56, .06), (.50, .12), (.42, .10), (.40, .02)], "staal", "#b8bec2", 36).lathe([(.41, .03), (.001, .03)], "laknieuw", "#0f1a26", 34), [(.55, 0, -.08)], R=roty(PI / 2))
    for y in (-.5, -.3):
        q.ball((.56, y, .66), .07, "laknieuw", ROOD if y < -.4 else ZEE, 12, 7)
    q.box(.54, .58, .05, .62, .58, .74, "bordlicht", "#ffb03a", .01)
    q.put(sok("#e2362b"), [(.60, .05, .10)], R=rotx(.35) @ rotz(.3), scale=1.15)
    q.put(sok("#2b86c5", "#ffd23f"), [(.66, -.22, .02)], R=rotx(-.5), scale=1.)
    ding(q, .35, 21.5, 1.25, .08)
    ding(Part().put(beer(), [(.55, 0, 0)]), 2.6, 18.5, 1.05, -.15)
    q = Part()                                                      # an umbrella, open
    for k in range(8):
        b = np.linspace(k, k + 1, 7) * PI / 4
        f = np.linspace(0, 1, 7)
        r = 1.05 * np.sin(f * 1.25)
        h = .75 * np.cos(f * 1.25)
        P = np.stack([np.column_stack([hh * np.ones(7), rr * np.cos(b), rr * np.sin(b)]) for rr, hh in zip(r, h)])
        q.sheet(P, "fabric", ROOD if k % 2 else WIT, None, True, two=True)
    q.cyl((-.5, 0, 0), (.8, 0, 0), .03, "teak", "#ffffff", 8)
    ding(Part().put(q, [(.5, 0, 0)]), 4.4, 24., 1.1, .4)
    q = Part()                                                      # keys on a ring
    b = np.arange(20) * 2 * PI / 20
    q.pipe(np.column_stack([b * 0 + .1, .34 * np.cos(b), .34 * np.sin(b)]), .04, "goud", "#ffffff", 8, loop=True)
    for w in (-.5, .1, .6):
        s = Part().pipe(np.column_stack([b * 0, .16 * np.cos(b), .16 * np.sin(b)]), .05, "goud", "#ffffff", 8, loop=True)
        s.cyl((0, 0, -.16), (0, 0, -.72), .045, "goud", "#ffffff", 8)
        s.box(-.03, .03, 0, .18, -.70, -.62, "goud", "#ffffff", .01).box(-.03, .03, 0, .13, -.55, -.48, "goud", "#ffffff", .01)
        q.put(s, [(.12, .36 * math.sin(w), -.36 * math.cos(w) - .10)], R=rotx(w * .6))
    ding(q, 5.5, 14.5, 1.2)
    ding(Part().put(laars(), [(.35, 0, -.6)]), 3.5, 11.5, 1., .5)
    q = Part()                                                      # an alarm clock
    q.put(Part().lathe([(.001, 0), (.55, 0), (.60, .06), (.60, .30), (.54, .36)], "laknieuw", ZEE, 36).lathe([(.54, .33), (.001, .335)], "laknieuw", WIT, 34), R=roty(PI / 2))
    for k in range(12):
        b = 2 * PI * k / 12
        q.ball((.345, .44 * math.cos(b), .44 * math.sin(b)), .03 + .015 * (k % 3 == 0), "laknieuw", INKT, 8, 5)
    q.cyl((.36, 0, 0), (.36, .20, .18), .025, "laknieuw", INKT, 6)
    q.cyl((.36, 0, 0), (.36, -.06, .38), .02, "laknieuw", INKT, 6)
    for s in (-1, 1):
        q.put(Part().lathe([(.20, 0), (.16, .12), (.001, .17)], "goud", "#ffffff", 18), [(.18, s * .34, .58)], R=rotx(-s * .5))
    ding(q, 1.6, 9., 1.1, .15)
    q = Part()                                                      # a toy car, a ball, building blocks
    q.box(.0, .5, -.6, .6, -.18, .10, "laknieuw", ROOD, .07).box(.05, .45, -.30, .34, .08, .36, "laknieuw", "#bfe8ff", .07)
    for y in (-.38, .38):
        q.put(Part().lathe([(.17, 0), (.17, .10), (.08, .11), (.001, .11)], "rubber", "#22262a", 18), [(.46, y, -.20)], R=roty(PI / 2))
    ding(q, 2.2, 14., 1.2, -.3)
    q = Part().ball((.42, 0, 0), .5, "laknieuw", GEEL, 26, 14)
    for k in range(3):
        b = np.arange(30) * 2 * PI / 30
        q.put(Part().pipe(np.column_stack([.5 * np.cos(b), .5 * np.sin(b), b * 0]), .03, "laknieuw", ZEE, 6, loop=True), [(.42, 0, 0)], R=rotx(PI * k / 3) @ roty(.4))
    ding(q, 4.6, 7.2, 1.15)
    for k in range(7):
        q = Part().box(0, .5, -.25, .25, -.25, .25, "laknieuw", [ROOD, GEEL, ZEE, GROEN][k % 4], .04)
        ding(q, .9 + k * 1.5, 4.0 + (k * 3.7) % 22, .9, k)
    return p


MOL = 1.4                                                           # how much larger his rooms are than they are drawn


def kamer_mol():
    """The house of the mole, cut open: a room with a fire, a kitchen, bunk beds with three little ones, a bath, joined by ladders."""
    p = Part()
    g = np.random.default_rng(71)
    rondom(p, lambda A, Z, D: meng("#7a4a28", "#a86c3c", np.clip(.5 + .5 * ruis(D, 1.1, 24), 0, 1)), .24, "maan", seed=71)

    def hol(a, z, w, h, behang, vloer):
        """A niche in the wall: a rounded frame, the paper on its back wall, a floor. Drawn as (y, z); the frame stands 1.15 before the wall."""
        q = Part()
        t = np.arange(40) * 2 * PI / 40
        o = np.column_stack([np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .55 * w / 2, np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .55 * h / 2])
        q.sweep(np.column_stack([np.full(40, 1.12), o[:, 0], o[:, 1]]), np.column_stack([.16 * np.cos(np.arange(10) * PI / 5), .16 * np.sin(np.arange(10) * PI / 5)]), "teak", "#c98a4a", True, True, False, hard=80)
        P = np.stack([np.column_stack([np.full(40, x), o[:, 0], o[:, 1]]) for x in (0.02, 1.15)], 1)
        q.sheet(P, "laknieuw", behang, None, True, True, False, two=True)
        plat(q, o, 0., "laknieuw", behang, .03)
        for k in range(-3, 4):                                       # stripes
            y = k * w / 7
            hh = (1 - abs(2 * y / w) ** 3.6) ** (1 / 3.6) * h / 2 * .97 if abs(2 * y / w) < 1 else 0
            if hh > .2:
                plat(q, [(y - .05, -hh), (y + .05, -hh), (y + .05, hh), (y - .05, hh)], .03, "laknieuw", WIT, .008)
        q.box(.0, 1.2, -w / 2 * .80, w / 2 * .80, -h / 2 + .02, -h / 2 + .14, "teak", vloer, .02)
        aan(p, q, a, z, 6.25, MOL)
        return q, -h / 2 + .14
    def in_(a, z, q, x=0., y=0., zz=0., yaw=0.):
        aan(p, Part().put(q, [(x, y, zz)], yaw=yaw), a, z, 6.25, MOL)
    # the living room: a chair of its own colour, a lamp, a fire, a painting of his grandfather (the mole himself is a part of its own)
    a, z = 0., 13.5
    _, f = hol(a, z, 4.6, 3.4, "#e8d0a0", "#a86a3a")
    q = Part().box(-.35, .35, -.55, .55, .18, .50, "fabric", ROOD, .10).box(-.45, -.15, -.55, .55, .3, 1.25, "fabric", ROOD, .12)
    for s in (-1, 1):
        q.box(-.4, .4, s * .58 - .12, s * .58 + .12, .18, .78, "fabric", "#c22a20", .09)
    in_(a, z, q, .55, .55, f)
    q = Part().cyl((0, 0, 0), (0, 0, 1.75), .03, "goud", "#ffffff", 8).lathe([(.22, 0), (.20, .04), (.001, .05)], "goud", "#ffffff", 18)
    q.lathe([(.34, 1.55), (.20, 1.95), (.001, 1.95)], "bordlicht", "#ffd9a0", 22)
    in_(a, z, q, .5, 1.55, f)
    q = Part().box(-.05, .35, -.7, .7, 0, 1.2, "stone", "#ffffff", .04).box(.30, .37, -.42, .42, .05, .82, "laknieuw", "#1a1412", .02).box(-.05, .48, -.8, .8, 1.2, 1.32, "teak", "#8a5a2c", .03)
    for k in range(5):
        q.lathe([(.10, .10), (.13, .26), (.06, .46), (.001, .62)], "bordlicht", "#ff9a2a" if k % 2 else "#ffd23f", 9, (.40, -.26 + .13 * k, .0))
    in_(a, z, q, .2, -1.25, f)
    q = Part().box(0, .05, -.36, .36, -.44, .44, "goud", "#ffffff", .02).box(.03, .065, -.28, .28, -.36, .36, "laknieuw", "#bfe8ff", .01)
    ell_(q, (.08, 0, -.06), (.03, .19, .20), "#4a4340", seg=16, rows=9)
    q.ball((.12, 0, -.02), .045, "laknieuw", ROZE, 9, 6)
    in_(a, z, q, .06, -.05, .55)
    # the kitchen
    a, z = 1.95, 18.5
    _, f = hol(a, z, 3.8, 2.9, "#c8e6c0", "#d8b070")
    q = Part().box(0, .7, -1.35, .2, 0, .85, "laknieuw", ZEE, .04).box(-.02, .74, -1.39, .24, .85, .92, "teak", "#ffffff", .02)
    q.lathe([(.24, .92), (.26, 1.22), (.23, 1.22), (.21, .96), (.001, .96)], "laknieuw", ROOD, 22, (.36, -.9, 0)).lathe([(.20, 1.17), (.001, 1.18)], "laknieuw", "#c98a4a", 18, (.36, -.9, 0))
    q.lathe([(.16, .92), (.24, 1.0), (.22, 1.14), (.10, 1.2), (.001, 1.26)], "gloss", "#ffd23f", 20, (.36, -.2, 0))
    in_(a, z, q, .1, .1, f)
    q = Part().cyl((0, 0, 0), (0, 0, .62), .06, "teak", "#8a5a2c", 10).lathe([(.52, .60), (.52, .67), (.001, .68)], "teak", "#c98a4a", 26)
    q.put(kop_thee(), [(0, .12, .86)], scale=.85)
    q.lathe([(.22, .68), (.24, .84), (.001, .88)], "laknieuw", "#ffd9e6", 20, (.0, -.24, 0)).ball((0, -.24, .93), .055, "gloss", ROOD, 10, 6)
    in_(a, z, q, .75, 1.0, f)
    # the bunk beds: three noses and three blankets
    a, z = 3.55, 11.
    _, f = hol(a, z, 3.4, 4.2, "#c0d4f0", "#a86a3a")
    q = Part()
    for s in (-1, 1):
        q.box(.05, .15, s * 1.15 - .05, s * 1.15 + .05, 0, 3.4, "teak", "#c98a4a", .02).box(.85, .95, s * 1.15 - .05, s * 1.15 + .05, 0, 3.4, "teak", "#c98a4a", .02)
    for k, c in enumerate((ROOD, GEEL, GROEN)):
        h = .25 + 1.12 * k
        q.box(.05, .95, -1.12, 1.12, h - .06, h + .06, "teak", "#c98a4a", .02).box(.10, .92, -1.05, 1.05, h + .06, h + .20, "fabric", WIT, .05)
        q.box(.08, .96, -1.06, .42, h + .16, h + .40, "fabric", c, .10)
        ell_(q, (.52, .74, h + .36), (.22, .27, .22), "#4a4340", seg=18, rows=10)
        q.ball((.72, .74, h + .37), .06, "laknieuw", ROZE, 10, 6)
        for s in (-1, 1):
            q.pipe([(.64, .74 + s * .06, h + .47), (.70, .74 + s * .10, h + .46), (.66, .74 + s * .15, h + .47)], .014, "laknieuw", INKT, 5)
    in_(a, z, q, .10, 0, f)
    # the bath
    a, z = 5.15, 20.5
    _, f = hol(a, z, 3.2, 2.5, "#bfe8ff", "#e8e0d0")
    q = Part().lathe([(.45, .12), (.62, .30), (.70, .74), (.74, .78), (.68, .80), (.62, .70), (.001, .68)], "gloss", WIT, 34, squash=1.45)
    for k in range(18):
        b = g.random() * 2 * PI
        q.ball((.40 * g.random() ** .5 * math.cos(b), .75 * g.random() ** .5 * math.sin(b), .74 + .08 * g.random()), .10 + .08 * g.random(), "fabric", WIT, 10, 6)
    in_(a, z, q, .75, 0, f)
    # his store: carrots, jars, a cheese
    a, z = 1.75, 6.5
    _, f = hol(a, z, 3.4, 2.4, "#ffe0a8", "#a86a3a")
    q = Part()
    for h in (.72, 1.36):
        q.box(.05, .62, -1.25, 1.25, h - .04, h + .04, "teak", "#c98a4a", .02)
    for k in range(8):
        c = ["#e2362b", "#ffb52e", "#8a5ad0", "#4aa84e"][k % 4]
        q.lathe([(.11, .04), (.13, .08), (.13, .32), (.10, .37)], "gloss", c, 14, (.36, -1.05 + .30 * k, .72 if k % 2 else 1.36)).lathe([(.115, .37), (.115, .42), (.001, .43)], "laknieuw", WIT, 14, (.36, -1.05 + .30 * k, .72 if k % 2 else 1.36))
    for k in range(9):
        q.lathe([(.001, 0), (.09, .30), (.11, .46), (.07, .52), (.001, .53)], "laknieuw", "#ff8a2b", 10, (.4 + .1 * (k % 2), -.95 + .13 * k, .02)).lathe([(.05, .52), (.02, .72), (.001, .73)], "laknieuw", "#4aa84e", 7, (.4 + .1 * (k % 2), -.95 + .13 * k, .02))
    q.put(Part().lathe([(.001, 0), (.34, 0), (.34, .26), (.001, .26)], "laknieuw", "#ffd23f", 26), [(.5, .82, .02)])
    in_(a, z, q, .05, 0, f)
    # and where he makes music: a drum, a trumpet on the wall, notes
    a, z = 4.35, 25.2
    _, f = hol(a, z, 3.2, 2.4, "#e0c8f0", "#a86a3a")
    q = Part()
    q.put(Part().lathe([(.001, -.24), (.50, -.24), (.50, .24), (.001, .24)], "laknieuw", ROOD, 30).lathe([(.52, -.26), (.54, -.20), (.52, -.14)], "goud", "#ffffff", 30).lathe([(.52, .14), (.54, .20), (.52, .26), (.46, .255), (.001, .25)], "laknieuw", WIT, 30), [(.6, .0, .52)], R=roty(PI / 2))
    q.cyl((.5, -.9, 0), (.5, -.9, 1.0), .03, "goud", "#ffffff", 8).lathe([(.42, 1.0), (.30, 1.05), (.001, 1.10)], "goud", "#ffffff", 24, (.5, -.9, 0))
    q.pipe([(.2, .55, 1.5), (.3, .9, 1.5), (.3, 1.1, 1.36), (.3, .9, 1.24), (.3, .55, 1.24), (.3, .35, 1.4)], .045, "goud", "#ffffff", 8)
    in_(a, z, q, .05, 0, f)
    # the line of the little train, right round under the roof (the train is a part of its own)
    b = np.linspace(0, 2 * PI, 97)[:-1]
    for r in (5.22, 5.58):
        p.pipe(np.column_stack([r * np.cos(b), r * np.sin(b), b * 0 + 28.0]), .045, "staal", "#dfe3e6", 6, loop=True)
    for k in range(64):
        c = 2 * PI * k / 64
        p.put(Part().box(-.36, .55, -.07, .07, -.10, -.03, "teak", "#8a5a2c", .01), [(5.42 * math.cos(c), 5.42 * math.sin(c), 28.)], yaw=c)
        if k % 4 == 0:
            p.pipe([(5.15 * math.cos(c), 5.15 * math.sin(c), 27.9), (5.95 * math.cos(c), 5.95 * math.sin(c), 27.1)], .05, "teak", "#c98a4a", 7)
    # ladders and a rope from room to room, roots, stones, a lamp here and there
    for a0, z0, z1 in ((.98, 7., 17.5), (2.78, 8., 17.), (4.40, 10., 23.5), (5.92, 15., 27.), (.55, 17., 27.)):
        q = Part()
        for s in (-1, 1):
            q.cyl((.15, s * .24, 0), (.15, s * .24, z1 - z0), .035, "teak", "#c98a4a", 8)
        for k in range(int((z1 - z0) / .38)):
            q.cyl((.15, -.24, .2 + .38 * k), (.15, .24, .2 + .38 * k), .025, "teak", "#e8c890", 7)
        aan(p, q, a0, z0, 5.85)
    for k in range(26):
        b, z = g.random() * 2 * PI, (1 + 8 * g.random()) if k % 2 else 24 + 5 * g.random()
        s = .12 + .30 * g.random() ** 2
        p.ball((5.95 * math.cos(b), 5.95 * math.sin(b), z), s, "maan", ["#b8a890", "#8a7a6a", "#d8c8b0"][k % 3], 9, 6)
    for b, z in ((.95, 9.5), (2.0, 5.5), (3.3, 25.5), (5.0, 7.5), (6.0, 25.)):
        q = Part().cyl((0, 0, .1), (.42, 0, .22), .025, "staal", "#6d757b", 7)
        q.lathe([(.10, -.16), (.13, -.02), (.10, .10), (.04, .16), (.001, .17)], "bordlicht", "#ffd9a0", 14, (.42, 0, .02))
        aan(p, q, b, z, 5.9)
    return p


def treintje():
    """A mole's train goes round: an engine and three carts, five metres and a half from the axis (seen from above from +x to +y)."""
    p = Part()
    for k in range(4):
        c = -.21 * k
        q = Part()
        if k == 0:
            q.put(Part().lathe([(.001, -.45), (.20, -.45), (.22, -.40), (.22, .30), (.001, .31)], "laknieuw", ROOD, 20), [(0, .1, .36)], R=rotx(-PI / 2))
            q.box(-.26, .26, -.48, -.12, .14, .80, "laknieuw", ZEE, .04).box(-.32, .32, -.54, -.06, .80, .87, "laknieuw", GEEL, .02)
            q.lathe([(.05, .55), (.05, .76), (.10, .88), (.07, .88)], "goud", "#ffffff", 12, (0, .34, 0)).ball((0, .60, .40), .07, "bordlicht", "#fff0c0", 12, 7)
        else:
            q.box(-.27, .27, -.40, .40, .16, .50, "laknieuw", (GEEL, GROEN, ORANJE)[k - 1], .05)
            ell_(q, (0, 0, .62), (.17, .19, .24), "#4a4340", "fabric", 16, 10)
            q.ball((-.17, .05, .66), .045, "gloss", ROZE, 9, 5)
            q.lathe([(.14, .74), (.13, .82), (.001, .88)], "laknieuw", (ROOD, ZEE, GEEL)[k - 1], 14)
        for s in (-1, 1):
            for y in (-.26, .26):
                q.cyl((s * .15, y, .11), (s * .22, y, .11), .11, "staal", "#6d757b", 14)
        p.put(q, [(5.40 * math.cos(c), 5.40 * math.sin(c), .02)], yaw=c)
    return p


def beren():
    """Twelve bears of jelly that dance in a ring, hand in hand."""
    p = Part()
    for k in range(12):
        a, c = 2 * PI * k / 12, ["#ff4a4a", "#ffb52e", "#5fd05a", "#4aa8ff", "#c86ae0"][k % 5]
        q, h = Part(), .16 * (k % 2)
        ell_(q, (0, 0, h), (.24, .32, .38), c, "gloss", 18, 10)
        ell_(q, (0, 0, h + .50), (.24, .27, .24), c, "gloss", 18, 10)
        for s in (-1, 1):
            ell_(q, (0, s * .21, h + .72), (.08, .10, .10), c, "gloss", 12, 7)
            q.pipe([(0, s * .24, h + .14), (.02, s * .60, h + .34), (.02, s * 1.18, .30)], .085, "gloss", c, 9)
            ell_(q, (.06, s * .16, h - .40), (.13, .12, .17), c, "gloss", 12, 7)
        ogen(q, .20, .095, h + .54, .042)
        p.put(q, [(4.95 * math.cos(a), 4.95 * math.sin(a), 0)], yaw=a + PI)
    return p


def vliegsokken():
    """What became of the other sock of every pair: they have wings and fly round in a flock."""
    p = Part()
    g = np.random.default_rng(66)
    kl = [("#e2362b", "#f8f5ec"), ("#2b86c5", "#ffd23f"), ("#4aa84e", "#f8f5ec"), ("#ff8fb0", "#7a3fa8"), ("#ff8a2b", "#17386b")]
    for k in range(9):
        a, z = 2 * PI * k / 9 + .15 * g.random(), 1.3 * math.sin(k * 2.2)
        q = Part().put(sok(*kl[k % 5]), [(0, -.12, .42)])
        for s in (-1, 1):
            w = zacht([(0, 0), (.34, .30), (.86, .42), (.70, .16), (.88, .02), (.56, -.08), (.52, -.22), (.18, -.14)], 4)
            q.put(Part().prism(w if s > 0 else w * (-1, 1), -.015, .015, "fabric", WIT), [(s * .05, -.02, .10)], R=roty(-s * .32), scale=1.5)
        p.put(q, [(4.9 * math.cos(a), 4.9 * math.sin(a), z)], yaw=a)
    return p


def mol():
    """The mole in his chair: he waves; origin at his seat, he looks along +x. One metre high."""
    p = Part()
    V = "#4a4340"
    ell_(p, (0, 0, .36), (.34, .36, .42), V, "fabric")
    ell_(p, (.12, 0, .32), (.26, .27, .32), "#b8a08a", "fabric")
    ell_(p, (.06, 0, .86), (.29, .30, .27), V, "fabric")
    ell_(p, (.30, 0, .80), (.20, .15, .13), "#6a5c56", "fabric", 18, 10)
    p.ball((.49, 0, .82), .07, "gloss", ROZE, 14, 8)
    for s in (-1, 1):                                               # little round glasses, whiskers, feet
        b = np.arange(16) * 2 * PI / 16
        p.pipe(np.column_stack([b * 0 + .325, s * .115 + .085 * np.cos(b), .95 + .085 * np.sin(b)]), .014, "goud", "#ffffff", 6, loop=True)
        p.ball((.30, s * .115, .95), .035, "gloss", "#15110f", 8, 5)
        p.box(.30, .56, s * .16 - .09, s * .16 + .09, .0, .12, "fabric", ROZE, .05)
    p.lathe([(.22, 1.06), (.23, 1.10), (.20, 1.20), (.001, 1.26)], "laknieuw", GEEL, 20, (.02, 0, 0)).ball((.20, 0, 1.14), .05, "bordlicht", "#fff6df", 10, 6)      # his miner's hat with a lamp
    p.pipe([(.05, -.33, .55), (.28, -.44, .50), (.40, -.30, .58)], .08, "fabric", V, 10)
    p.put(kop_thee(), [(.48, -.27, .66)], scale=.55)
    return p


def molarm():
    """The arm he waves with; the shoulder is the origin."""
    p = Part()
    p.pipe([(0, 0, 0), (.06, .20, .10), (.10, .26, .34)], .085, "fabric", "#4a4340", 10)
    ell_(p, (.11, .27, .46), (.07, .13, .13), ROZE, "fabric", 14, 8)
    for k in range(4):
        b = -.6 + .4 * k
        p.pipe([(.11, .27 + .10 * math.sin(b), .52), (.12, .27 + .20 * math.sin(b), .56 + .12 * math.cos(b))], .028, "fabric", ROZE, 6)
    return p


def kamer_wortel():
    """Roots, toadstools that glow, holes with a rabbit in them (parts of their own), a worm that reads, and grass at the top."""
    p = Part()
    g = np.random.default_rng(81)
    rondom(p, lambda A, Z, D: meng("#4f3220", "#8a5a34", np.clip(.35 + .5 * ruis(D, 1.2, 28) + .2 * (Z / HOOG), 0, 1)), .30, "maan", seed=81)
    for k in range(26):                                             # roots that come down from above
        a, z, l = 2 * PI * k / 26 + .1 * g.random(), 29.6, 5 + 17 * g.random() ** 1.6
        n = 16
        t = np.linspace(0, 1, n)
        b = a + np.cumsum(g.normal(0, .035, n))
        r = 5.92 - .28 * np.sin(t * PI) - .10 * np.sin(t * 9 + k)
        p.sweep(np.column_stack([r * np.cos(b), r * np.sin(b), z - l * t]), np.column_stack([np.cos(np.arange(8) * PI / 4), np.sin(np.arange(8) * PI / 4)]), "bark", "#c8a888", True, False, True, hard=80, scale=np.linspace(.26, .035, n) * (.7 + .6 * g.random()))
    pad = paddestoel()
    for k in range(34):
        a, z = strooi(k, 2., 27.)
        for j in range(3):
            aan(p, Part().put(pad, R=roty(.5 + .2 * j)), a + .15 * (j - 1), z + .45 * (j % 2) - .2, 5.62, (1.0 + 1.1 * g.random()) * (1 if j == 1 else .6))
        b = Part().lathe([(.42, 0), (.40, .06), (.001, .10)], "fabric", "#5fae48", 14)
        aan(p, Part().put(b, R=roty(PI / 2)), a, z - .45, 5.95, 1.9)
    blauw = Part()                                                  # mushrooms that give light
    blauw.lathe([(.001, -.30), (.09, -.28), (.06, -.1), (.055, .1)], "laknieuw", "#e8f6ff", 14)
    t = np.linspace(-.2, PI / 2, 10)
    blauw.lathe(np.column_stack([np.maximum(.001, .26 * np.cos(t)), .04 + .34 * np.sin(t)]), "bordlicht", "#58d8ff", 22, hard=80)
    for k in range(16):
        a, z = strooi(k + 40, 2., 25.)
        for j in range(4):
            aan(p, Part().put(blauw, R=roty(.35 + .3 * g.random())), a + .10 * (j - 1.5), z + .5 * g.random(), 5.66, .8 + .9 * g.random())
    for k in range(18):                                             # what grows in the garden above
        a, z = 2 * PI * (k + .5) / 18 + .1 * g.random(), 27.6 - 3.4 * (k % 3) - .8 * g.random()
        q = Part()
        if k % 3 == 1:
            q.lathe([(.001, -1.0), (.03, -.8), (.30, -.25), (.38, .05), (.28, .30), (.001, .38)], "laknieuw", "#ff4f8a", 20).lathe([(.001, -1.02), (.035, -.8), (.20, -.44), (.10, -.42)], "laknieuw", WIT, 14)
        else:
            q.lathe([(.001, -2.0), (.08, -1.6), (.24, -.7), (.36, .1), (.30, .36), (.001, .42)], "laknieuw", "#ff8a2b", 20, hard=80)
            for j in range(6):
                h = -1.5 + .3 * j
                r = np.interp(h, [-2., -1.6, -.7, .1], [0, .08, .24, .36])
                b = np.linspace(.4 * j, .4 * j + 2.2, 12)
                q.pipe(np.column_stack([r * np.cos(b), r * np.sin(b), h + 0 * b]), .018, "laknieuw", "#c85a10", 5)
        for j in range(5):
            b = j * 1.26
            q.pipe([(0, 0, .3), (.12 * math.cos(b), .12 * math.sin(b), .9), (.34 * math.cos(b), .34 * math.sin(b), 1.5)], .05, "laknieuw", "#5fae48", 7)
        aan(p, Part().put(q, [(.30, 0, 0)], R=rotx(.12 * (-1) ** k)), a, z, 5.95, 1.25)
    for k in range(40):
        a, z = strooi(k + 80, .6, 26.)
        p.ball((5.98 * math.cos(a), 5.98 * math.sin(a), z), .14 + .34 * g.random() ** 2, "maan", ["#c8b8a0", "#9a8a7a", "#e0d0b0", "#b08a68"][k % 4], 10, 6)
    for a, z in ((.8, 21.), (2.9, 16.), (4.9, 23.5), (3.9, 8.), (1.6, 9.5)):      # the holes
        q = Part()
        q.put(Part().lathe([(.80, -.10), (.86, .16), (1.05, .20), (1.16, .02)], "maan", "#a87848", 30).lathe([(.001, .02), (.82, .02)], "laknieuw", "#1a100a", 28), R=roty(PI / 2))
        aan(p, q, a, z, 5.95, 1.35)
    w = Part()                                                      # the worm with its book
    t = np.linspace(0, 1, 30)
    w.sweep(np.column_stack([.30 + .25 * np.sin(t * 5), .9 * np.cos(t * 7) * (1 - .5 * t), -1.0 + 1.9 * t]), np.column_stack([np.cos(np.arange(14) * PI / 7), np.sin(np.arange(14) * PI / 7)]), "laknieuw", "#ff9aa8", True, False, True, hard=80, scale=.20 + .03 * np.sin(t * 60))
    h = np.array([.30 + .25 * math.sin(5), .45 * math.cos(7), .95])
    w.ball(tuple(h), .27, "laknieuw", "#ff9aa8", 20, 12)
    s = Part()
    ogen(s, .19, .11, .06, .085)
    b = np.arange(18) * 2 * PI / 18
    for k in (-1, 1):
        s.pipe(np.column_stack([b * 0 + .27, k * .11 + .10 * np.cos(b), .06 + .10 * np.sin(b)]), .015, "laknieuw", INKT, 6, loop=True)
    a = np.linspace(-1, 1, 9)
    s.pipe(np.column_stack([.27 - .03 * a * a, .09 * a, -.09 + .04 * a * a]), .013, "laknieuw", INKT, 5)
    w.put(s, [tuple(h)])
    for k in (-1, 1):
        w.put(Part().box(-.02, .02, 0, .46, -.32, .32, "laknieuw", ZEE, .01).box(.02, .05, .02, .43, -.29, .29, "laknieuw", WIT, .01), [(1.0, .02 * k, .35)], yaw=.35 * k)
    aan(p, w, 2.3, 23., 5.75, 1.7)
    # grass that hangs over the edge
    n = 260
    gr = Part()
    for k in range(5):
        l = .7 + .25 * k
        gr = Part()
        gr.put(Part().prism([(-.05, 0), (.05, 0), (.012, -l), (-.012, -l)], -.004, .004, "laknieuw", ["#6ac04e", "#4aa84e", "#86d060", "#3f8f42", "#a0d868"][k]), R=OP)
        i = np.arange(k, n, 5)
        b = 2 * PI * i / n
        r = 5.55 + .35 * g.random(len(i))
        R = np.array([rotz(x + PI / 2) @ rotx(.28 * (-1) ** j) for j, x in enumerate(b)])
        p.put(gr, np.column_stack([r * np.cos(b), r * np.sin(b), np.full(len(i), 29.95)]), R=R)
    return p


def konijn():
    """A rabbit that looks out of its hole: head, ears, two paws. It looks along +x; origin where it comes out."""
    return Part().put(konijntje(), scale=1.45)


def konijntje():
    p = Part()
    V = "#d8c4a8"
    ell_(p, (.10, 0, .10), (.34, .33, .32), V, "fabric")
    ell_(p, (.34, 0, .0), (.18, .20, .14), "#fbf6ec", "fabric", 18, 10)
    p.ball((.50, 0, .07), .045, "gloss", ROZE, 10, 6)
    ogen(p, .30, .15, .18, .062)
    for s in (-1, 1):
        ell_(p, (.04, s * .16, .62), (.07, .11, .34), V, "fabric", 16, 10)
        ell_(p, (.09, s * .16, .62), (.035, .07, .26), ROZE, "fabric", 14, 8)
        ell_(p, (.30, s * .30, -.22), (.18, .11, .10), V, "fabric", 14, 8)
        p.box(.42, .46, s * .05 - .035, s * .05 + .035, -.17, -.09, "gloss", "#ffffff", .01)
    return p


# ---------------------------------------------------------------- the cave of the heart
def grot():
    """The cave, 23 m round, with the two shafts that come down into its roof at x = -15 and x = 15; gold in the rock, fire on its floor."""
    p = Part()
    na, nt = 340, 180
    t, a = np.linspace(-PI / 2, PI / 2, nt + 1), np.linspace(0, 2 * PI, na + 1)
    TT, A = np.meshgrid(t, a, indexing="ij")
    D = np.column_stack([(np.cos(TT) * np.cos(A)).ravel(), (np.cos(TT) * np.sin(A)).ravel(), np.sin(TT).ravel()])
    gat = np.min([np.hypot(D[:, 0] * GROT - s * SIDE, D[:, 1] * GROT) + 100 * (D[:, 2] < 0) for s in (-1, 1)], 0)
    dem = np.clip((gat - 6.2) / 4., 0, 1)
    H = dem * (.9 * ruis(D * GROT, .30, 91) + .45 * ruis(D * GROT, .9, 92))
    P = D * (GROT + np.clip(H, -1.6, 1.6))[:, None] * np.where(D[:, 2:] < 0, (1, 1, DIEP), 1.)
    b = na + 1
    i, j = np.meshgrid(np.arange(nt), np.arange(na), indexing="ij")
    i, j = i.ravel(), j.ravel()
    T = np.concatenate([np.stack([i * b + j, (i + 1) * b + j + 1, i * b + j + 1], 1), np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1], 1)])
    G = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    keep = np.linalg.norm(G, axis=1) > 1e-7
    keep &= ~(np.min([np.hypot(P[T][:, :, 0] - s * SIDE, P[T][:, :, 1]) + 100 * (P[T][:, :, 2] < 0) for s in (-1, 1)], 0).max(1) < R0 + .1)
    T, G = T[keep], G[keep]
    if np.mean(np.sum(G * -P[T[:, 0]], 1)) < 0:
        T, G = T[:, ::-1], -G
    N = np.zeros_like(P)
    for k in range(3):
        np.add.at(N, T[:, k], G)
    N = N.reshape(nt + 1, na + 1, 3)
    N[:, 0] += N[:, na]
    N[:, na] = N[:, 0]
    N = unit(N.reshape(-1, 3))
    Q = D * GROT
    c = meng("#5a2a3a", "#a8503f", np.clip(.5 + .5 * ruis(Q, .35, 93), 0, 1))
    top = np.clip((D[:, 2] - .1) / .8, 0, 1)
    c = c * (1 - .45 * top[:, None]) + rgb("#3a2a6a")[None] * .45 * top[:, None]
    goud = np.clip(1 - np.abs(ruis(Q, .42, 94)) * 7.5, 0, 1)
    c = c * (1 - goud[:, None]) + rgb("#ffc24a")[None] * goud[:, None]
    U = np.column_stack([A.ravel() * GROT * .7, TT.ravel() * GROT]) / 3.4
    p.add("maan", P, T, N[T], U[T], np.clip(c, 0, 1)[T])
    # the ends of the shafts: a bit of wall down to the rock, and a golden lip round it
    for s in (-1, 1):
        a = np.linspace(0, 2 * PI, 97)
        x, y = s * SIDE + R0 * np.cos(a), R0 * np.sin(a)
        zs = np.sqrt(np.maximum(1., GROT ** 2 - x * x - y * y))
        P = np.stack([np.column_stack([x, y, zs + (CAVE - zs) * f]) for f in (0, .5, 1.)], 1)
        up_ = zs < CAVE
        P[~up_, :, 2] = np.minimum(P[~up_, :, 2], CAVE + 2.2)
        p.sheet(P, "maan", "#7a4038", None, True, flip=True, two=True)
        q = np.column_stack([x, y, zs])[:-1]
        p.pipe(q, .62, "goud", "#ffffff", 14, loop=True)
    # fire on the floor: a pool with islands, and crystals and stalactites round it
    z0 = -23.5
    r = GROT * math.sqrt(1 - (z0 / GROT / DIEP) ** 2) + 1.4
    a, q = np.linspace(0, 2 * PI, 161), np.linspace(0, 1, 50)
    Q = np.stack([np.column_stack([r * f * np.cos(a), r * f * np.sin(a), np.full(161, z0) + .05 * np.sin(a * 6 + f * 20) * (f > 0)]) for f in q[::-1]], 1)
    wel = .5 + .5 * ruis(Q.reshape(-1, 3), .32, 98).reshape(Q.shape[:2])
    vuur(p, Q, np.clip(.22 + .55 * np.clip(wel, 0, 1) - .22 * q[::-1][None], .06, 1), 0., 1.)
    g = np.random.default_rng(95)
    for k in range(6):                                              # rocks in it, each with a crystal
        b, d = (.62, 1.1, 2.3, -.75, -1.6, -2.5)[k], 7.5 + 3.5 * g.random()      # beside his way, not under it
        p.lathe([(1.5, z0 - .1), (1.25, z0 + .5), (.7, z0 + .9), (.001, z0 + 1.0)], "maan", "#5a3038", 9, (d * math.cos(b), d * math.sin(b), 0), hard=20)
        for j in range(3):
            p.put(Part().lathe([(.16, -.1), (.21, 1.1 + .5 * j), (.001, 1.6 + .6 * j)], "bordlicht", ["#ff9ae0", "#ffd86a", "#7fd8ff"][(j + k) % 3], 6, hard=10), [(d * math.cos(b), d * math.sin(b), z0 + .85)], R=rotz(j * 2.1 + k) @ rotx(.35 * (j > 0)))
    tint = ["#ff9ae0", "#ffd86a", "#7fd8ff", "#c79aff"]
    for k in range(64):
        z = -.75 + 1.55 * (k + .5) / 64
        b = k * 2.399
        d = np.array([math.sqrt(1 - z * z) * math.cos(b), math.sqrt(1 - z * z) * math.sin(b), z])
        if min(np.hypot(d[0] * GROT - s * SIDE, d[1] * GROT) for s in (-1, 1)) < 8.3 and z > 0:
            continue
        q = Part()
        for j in range(5):
            c, u = 2 * PI * j / 5, .5 * g.random()
            l, w = 1.2 + 2.2 * g.random() * (1.2 - u), .16 + .16 * g.random()
            q.put(Part().lathe([(w * .8, -.3), (w, l * .7), (.001, l)], "bordlicht" if j % 2 else "gloss", tint[k % 4], 6, hard=10), [(.35 * math.cos(c), .35 * math.sin(c), 0)], R=along((0, 0, 0), unit(np.array([u * math.cos(c), u * math.sin(c), 1.]))))
        near = abs(d[1]) * GROT < 7. and d[2] < .35                 # where he comes past they stay small
        p.put(q, [tuple(d * (GROT - .3) * (1, 1, DIEP if d[2] < 0 else 1))], R=along((0, 0, 0), -d), scale=(.75 if near else 1.1) + (.25 if near else 1.1) * g.random())
    return p


def hart():
    """The heart of the earth: 9 m high, it looks along +x; up is +z. The game lets it beat."""
    p = Part()
    n, m = 96, 48
    t, v = np.arange(n) * 2 * PI / n, np.linspace(0, PI, m + 1)
    y = 16 * np.sin(t) ** 3 / 17.
    z = (13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)) / 17. + .10
    row = []
    for a in v:                                                     # from a round front over the heart to a round back
        f = math.sin(a)
        k = f ** 2.2                                                # near the middle of front and back an ellipse, at the edge the heart itself
        row.append(np.stack([np.full(n, .50 * math.cos(a)), (k * y + (1 - k) * .80 * np.sin(t)) * f ** .8, (k * z + (1 - k) * (.78 * np.cos(t) + .02)) * f ** .8 - .10 * k], 1))
    P = np.stack(row, 1) * 4.6
    p.sheet(P, "laknieuw", "#ff3a5f", None, True, True, False)
    # golden veins round it, a shine on its shoulder, cheeks
    for k in (-1, 1):
        p.pipe([(2.02, k * 2.55, 1.35), (2.05, k * 2.05, 2.0), (1.95, k * 1.4, 2.35)], .13, "laknieuw", "#ffd3de", 10)
        ell_(p, (1.98, k * 1.75, -.55), (.22, .52, .36), "#ff8fae")
    return p


def hartoog(open_):
    """Its face, before the heart: awake (two great eyes and a laugh) or asleep."""
    p = Part()
    if open_:
        for s in (-1, 1):
            ell_(p, (2.02, s * .98, .70), (.34, .56, .72), "#fbfaf5", "gloss")
            ell_(p, (2.27, s * .90, .64), (.16, .32, .42), "#2a1216", "gloss", 22, 12)
            p.ball((2.42, s * .90 + .12, .86), .10, "bordlicht", "#ffffff", 12, 7)
            p.pipe([(2.10, s * .52, 1.62), (2.16, s * 1.0, 1.80), (2.02, s * 1.45, 1.64)], .075, "laknieuw", "#8a1430", 8)
        o = zacht([(-.72, -.42), (0, -.55), (.72, -.42), (.50, -1.12), (0, -1.38), (-.50, -1.12)], 6)
        plat(p, o, 2.05, "laknieuw", "#5a0f22", .34)
        plat(p, zacht([(-.36, -1.08), (0, -.92), (.36, -1.08), (.22, -1.26), (0, -1.33), (-.22, -1.26)], 6), 2.38, "laknieuw", "#ff8fae", .05)
        plat(p, [(-.60, -.46), (0, -.56), (.60, -.46), (.55, -.66), (0, -.74), (-.55, -.66)], 2.38, "gloss", "#ffffff", .05)
    else:
        for s in (-1, 1):
            a = np.linspace(-1, 1, 13)
            p.pipe(np.column_stack([2.18 - .10 * a * a, s * .95 + .52 * a, .52 + .26 * a * a]), .085, "laknieuw", "#5a0f22", 9)
            for k in (-1, 0, 1):
                p.pipe([(2.14, s * .95 + .34 * k, .54 + .11 * k * k), (2.26, s * .95 + .44 * k, .30 + .10 * k * k)], .04, "laknieuw", "#5a0f22", 6)
        b = np.arange(20) * 2 * PI / 20
        p.pipe(np.column_stack([b * 0 + 2.32, .20 * np.cos(b), -.72 + .24 * np.sin(b)]), .08, "laknieuw", "#5a0f22", 8, loop=True)
    return p


def brok():
    """A piece of rock with a golden ring round it, that floats round the heart."""
    p = Part()
    g = np.random.default_rng(97)
    V = Part().ball((0, 0, 0), 1., "maan", "#8a4a48", 14, 9)
    for m, l in V.mats.items():
        for c in l:
            Q = np.asarray(c[0], float)
            for _ in range(8):
                d = unit(g.normal(size=3))
                Q = Q - np.maximum(0, Q @ d - (.62 + .2 * g.random()))[:, None] * d * .9
            p.add(m, Q, c[1], None, None, "#8a4a48")
    b = np.arange(36) * 2 * PI / 36
    p.put(Part().pipe(np.column_stack([1.35 * np.cos(b), 1.35 * np.sin(b), b * 0]), .07, "goud", "#ffffff", 8, loop=True), R=rotx(.4))
    return p


KAMERS = [kamer_zee, kamer_botten, kamer_kristal, kamer_draak, None, kamer_snoep, kamer_kwijt, kamer_mol, kamer_wortel]
DINGEN = [bel, bot, ster_kristal, rookring, None, spek, sok, kop_thee, paddestoel]


def bouw():
    d = dict(AardePijp=pijp, AardeDeksel=deksel, AardeHoop=hoop, AardeHendel=hendel, AardeArm=arm, AardeBord=bord, AardeBoor=bordboor, AardeKind=bordkind, AardeVissen=vissen, AardeKaak=kaak, AardeDraak=draak,
             AardeMol=mol, AardeMolArm=molarm, AardeKonijn=konijn, AardeGrot=grot, AardeHart=hart, AardeTrein=treintje, AardeBeren=beren, AardeSokken=vliegsokken, AardeWakker=lambda: hartoog(True), AardeSlaapt=lambda: hartoog(False), AardeBrok=brok)
    for k, f in enumerate(KAMERS):
        if f:
            d["AardeKamer%d" % k] = f
    for k, f in enumerate(DINGEN):
        if f:
            d["AardeDing%d" % k] = f
    return d


loose("AardePijp", "AardeBord", "AardeHoop", *["AardeKamer%d" % k for k in range(9)], "AardeGrot", "AardeWakker", "AardeSlaapt", "AardeHart")


def foto(obs, out, put):
    from mathutils import Matrix
    to_blender(Part().box(-60, 60, -60, 60, -.3, -.005, "turf", "#ffffff", 0), "gras", material)
    put("AardeSlaapt", 0, 0, -50)
    put("AardePijp", 0, 0)
    o = put("AardeDeksel", 0, 0)
    o.matrix_world = Matrix.Translation((ROUND + .02, 0, RIM)) @ Matrix.Rotation(PI / 2, 4, "Z") @ Matrix.Rotation(math.radians(188), 4, "X")
    put("AardeHoop", 0, 0)
    put("AardeHendel", -4.2, 2.6)
    o = put("AardeArm", -4.2, 2.6, .98)
    o.matrix_world = o.matrix_world @ Matrix.Rotation(.5, 4, "X")
    put("AardeBord", 0, -5.2)
    put("AardeBoor", .4, -5.08, 3.1)
    put("AardeKind", 1.4, -5.05, 3.1)
    for k in (0, 1, 2, 3, 5, 6, 7, 8):
        put("AardeDing%d" % k, -5 + 1.25 * k, 5.5, .8)
    X = lambda k: 100 + 20 * k
    def lamp(e, r, c, at):
        l = bpy.data.lights.new("l", "POINT")
        l.energy, l.shadow_soft_size, l.color = e, r, c
        ob = bpy.data.objects.new("l", l)
        bpy.context.scene.collection.objects.link(ob)
        ob.location = at
    # the rooms side by side high up, their light as in the game: one lamp with him and one ahead of him
    for k in (0, 1, 2, 3, 5, 6, 7, 8):
        put("AardeKamer%d" % k, X(k), 0, 100)
        for z in (109, 121):
            lamp(1700, .6, (1, .93, .84), (X(k), 0, z))
    put("AardeVissen", X(0), 0, 119)
    put("AardeKaak", X(1) + 6.0 * math.cos(PI * .94), 6.0 * math.sin(PI * .94), 117.65, PI * .94 + PI)
    put("AardeDraak", X(3) + 5.35, 0, 111., PI)
    put("AardeBeren", X(5), 0, 117)
    put("AardeSokken", X(6), 0, 116)
    put("AardeMol", X(7) + 6.25 - .62 * MOL, -.55 * MOL, 113.5 + (-1.7 + .14 + .5) * MOL, PI)
    put("AardeMolArm", X(7) + 6.25 - .62 * MOL, -.55 * MOL - .33, 113.5 + (-1.7 + .14 + .5) * MOL + .55, PI)
    put("AardeTrein", X(7), 0, 128)
    for a, z in ((.8, 21.), (2.9, 16.), (4.9, 23.5), (3.9, 8.), (1.6, 9.5)):
        put("AardeKonijn", X(8) + 5.7 * math.cos(a), 5.7 * math.sin(a), 100 + z - .15, a + PI)
    put("AardeGrot", 400, 0, 100)
    put("AardeHart", 400, 0, 100, PI / 2)
    put("AardeWakker", 400, 0, 100, PI / 2)
    for k in range(5):
        put("AardeBrok", 400 + 10 * math.cos(k * 1.26), 10 * math.sin(k * 1.26), 100 + 4 * math.sin(k * 2.))
    for q, e in (((400, -12, 104), 9000), ((388, -8, 92), 5000), ((412, 9, 94), 5000)):
        lamp(e, 1.2, (1, .80, .66), q)
    stage(0)
    beeld(out / "a1.png", (-6.2, 8.5, 3.6), (-.6, -2.4, 1.7), 30)
    beeld(out / "a2.png", (-1, 2.6, 3.1), (0, -5, 3.0), 30)
    beeld(out / "a3.png", (-3.6, 3.6, 3.2), (.9, -.1, .2), 34)
    for k in (0, 1, 2, 3, 5, 6, 7, 8):
        x = X(k)
        beeld(out / ("k%da.png" % k), (x - 2.0, -.4, 127), (x + .8, 0, 108), 21)
        beeld(out / ("k%db.png" % k), (x - 2.0, .5, 103), (x + .8, 0, 122), 21)
        beeld(out / ("k%dc.png" % k), (x - 3.6, 1.5, 116) if k != 1 else (x + 3.6, 0, 119), (x + 5.5, -.6, 113) if k != 1 else (x - 5, 1, 117), 20)
    beeld(out / "g1.png", (385, 0, 112), (396, 0, 99), 17)
    beeld(out / "g2.png", (400, 16.5, 97), (400, 0, 100.5), 20)
    beeld(out / "g3.png", (400, 3, 82.5), (401, -2, 100), 17)


if __name__ == "__main__":
    go(bouw(), foto)
