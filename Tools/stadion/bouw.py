"""What was added to the stadium in round six, inside Blender: the players' tunnel under the north stand with the dressing room and the
cup room behind it, the ring of light above the roofs, the fan square in the west, the cup, and the things of the other evenings
(avond.py). The way of building is that of Tools/plek (basis.py, stadion.py): metres, x along a front, y away from the pitch, z above
the ground. Every part becomes Art/Stadion/SM_Stadion<Name>.fbx; Tools/StadionArt.py brings them into /Game/Stadion.
Where he can walk and what is solid stands in Source/Eiland/IslandStadionBouw.inl with the same numbers."""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "plek")]
import basis
from basis import *
from stadion import rows, reclame, balustrade, dakplaat, spant, gevel, schild, upright_x, SEAT, DARK_, ster

ART = HERE.parents[1] / "Art" / "Stadion" / "Bouw"
basis.OWN.update(led="#ffffff", rug="#17191c", keus="#d8b040", hem="#f3f4f2", ijs="#d8eef6", straal="#ffffff", kaart="#ffffff", slinger="#ffffff", gras="#3f8a20")
GOUD, ROOD = "#f2c21a", "#d8242b"
# to the right for whoever looks at a wall that faces this way (the axes of the game are left-handed)
R_ = {"+y": RIGHT, "-y": -RIGHT, "+x": np.array([0, -1.0, 0]), "-x": np.array([0, 1.0, 0])}


def patches():
    """The 32 patches of a football as corners on the unit ball: twelve black fives and twenty white sixes, each round its middle seen from outside."""
    g = (1 + math.sqrt(5)) / 2
    ico = np.array([(0, a, b * g) for a in (-1, 1) for b in (-1, 1)] + [(a, b * g, 0) for a in (-1, 1) for b in (-1, 1)] + [(b * g, 0, a) for a in (-1, 1) for b in (-1, 1)], float)
    near = [[j for j in range(12) if j != i and abs(np.linalg.norm(ico[i] - ico[j]) - 2) < .01] for i in range(12)]
    out = [(BLACK, np.array([ico[i] * 2 + ico[j] for j in near[i]]) / 3) for i in range(12)]
    for i in range(12):
        for j in near[i]:
            for k in near[i]:
                if i < j < k and k in near[j]:
                    t = [ico[i], ico[j], ico[k]]
                    out.append(("#ffffff", np.array([t[a] * 2 + t[b] for a in range(3) for b in range(3) if a != b]) / 3))
    for n, (col, P) in enumerate(out):
        c = P.mean(0)
        u = unit(P[0] - c)
        v = np.cross(unit(c), u)
        out[n] = (col, P[np.argsort(np.arctan2((P - c) @ v, (P - c) @ u))])
    return out


PATCHES = patches()


def voetbal(part, at, r, seg=48, rows=24, mat="gloss"):
    """A football with clean patches (that of basis.py colours the squares of a globe: teeth along every black patch). `seg` says how round, as there."""
    k = 2 if seg <= 24 else 3 if seg <= 36 else 4
    V, T, C = [], [], []
    for col, P in PATCHES:
        m, c, at0 = len(P) * k, P.mean(0), len(V)
        rim = np.concatenate([P[i] + (P[(i + 1) % len(P)] - P[i]) * np.linspace(0, 1, k + 1)[:-1, None] for i in range(len(P))])
        V += [unit(c)] + list(unit(c + (rim - c) * .55)) + list(unit(rim))
        for i in range(m):
            j = (i + 1) % m
            a, b, d, e = at0 + 1 + i, at0 + 1 + j, at0 + 1 + m + i, at0 + 1 + m + j
            T += [(at0, a, b), (a, d, e), (a, e, b)]
            C += [rgb(col)] * 3
    V, T = np.array(V), np.array(T)
    _, one, back = np.unique(np.round(V, 5), axis=0, return_index=True, return_inverse=True)      # the edges of neighbours are the same points
    V, T = V[one], back.reshape(-1)[T]
    part.add(mat, V * r + np.array(at, float), T, V[T], None, np.array(C))
    return part


basis.voetbal = voetbal                                      # avond.py and plein.py, which are read after this


def turned(part, q, at, face):
    """Puts a piece that was made to be seen from +y against a wall that faces another way."""
    yaw = {"+y": 0, "-y": PI, "+x": -PI / 2, "-x": PI / 2}[face]
    c, s = math.cos(yaw), math.sin(yaw)
    part.put(q, [at], R=np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]]))
    return part


# ---------------------------------------------------------------- the cup
def beker():
    """Of gold, with two big ears, a ball on the lid, and black and white ribbons. Held at half its height."""
    p = Part()
    p.lathe([(.0, 0), (.150, 0), (.150, .035), (.142, .045), (.142, .085), (.125, .095), (0, .095)], "gloss", BLACK, 40, hard=30)
    p.lathe([(.151, .012), (.156, .016), (.156, .026), (.151, .03)], "goud", GOUD, 40)
    p.lathe([(0, .09), (.105, .09), (.100, .105), (.050, .125), (.026, .155), (.022, .19), (.040, .205), (.044, .215), (.040, .226), (.024, .235),
             (.030, .25), (.085, .275), (.128, .32), (.150, .38), (.158, .45), (.156, .52), (.168, .55), (.176, .558), (.176, .57), (.160, .572)], "goud", GOUD, 48, hard=50)
    p.lathe([(.160, .572), (.150, .565), (.10, .605), (.045, .628), (.018, .634), (0, .634)], "goud", GOUD, 40, hard=60)
    voetbal(p, (0, 0, .672), .048, 24, 12)
    for s in (-1, 1):
        q = curve([(s * .150, 0, .52), (s * .215, 0, .565), (s * .275, 0, .52), (s * .262, 0, .43), (s * .190, 0, .345), (s * .128, 0, .318)], 18)
        p.pipe(q, .0125, "goud", GOUD, 10)
        p.ball((s * .283, 0, .545), .019, "goud", GOUD, 10, 6)
        for k, c in enumerate((BLACK, SNOWY)):           # ribbons
            a = curve([(s * .20, .012, .36), (s * (.225 + .03 * k), .02, .27), (s * (.215 + .045 * k), .016, .17), (s * (.235 + .05 * k), .024, .075)], 6)
            p.sweep(a, np.array([(-.017, -.0012), (.017, -.0012), (.017, .0012), (-.017, .0012)]), "fabric", c, up=(0, 1, 0))
    upright(p, ster(.062) + [0, .435], (), .170, .020, "gloss", BLACK)
    upright(p, ster(.046) + [0, .435], (), .176, .020, "gloss", SNOWY)
    return p


# ------------------------------------------------- the tunnel: ten metres of the north stand with a way through it
HALF = 2.1                       # half the width inside
DEUR = 1.6                       # half the door in the outer wall


def trede(i):
    return .75 + .45 * i


def tunnel():
    p, w = Part(), 10.
    for s in (-1, 1):
        q = Part()
        reclame(q, 2.3, 1)
        p.put(q, [(s * 3.85, 0, 0)])
        p.box(min(s * 2.3, s * 5), max(s * 2.3, s * 5), .3, 1.45, 0, .30, "concrete", "#8f9392", 0)
    # the lower tier: seven rows with the trench through them, three that go over it
    a = -5.
    for i in range(10):
        y, z = 1.4 + .95 * i, trede(i)
        for x0, x1 in (((-5, -2.3), (2.3, 5)) if i < 7 else ((-5, 5),)):
            p.box(x0, x1, y, y + 1.01, z - .70, z, "concrete", "#b9bbbb", 0)
            p.box(max(x0, -3.84), x1, y - .02, y + .04, z - .06, z + .005, "paint", "#8f9496", 0)
        p.box(a + .08, -3.91, y - .475, y + .02, z - .55, z - .225, "concrete", "#c9cbca", 0)
        p.boxes([[a + .08, -3.91, y - .03, y + .05, z - .05, z + .006], [a + .08, -3.91, y - .505, y - .425, z - .275, z - .219]], "paint", GOUD, 0)
        X = np.array([-3.49 + k * .62 for k in range(14)])
        X = X[(np.abs(X) > 2.6) | (i >= 7)]
        c = np.where((X > 0)[:, None], rgb("#f6f7f7")[None, :3], rgb("#23262b")[None, :3])
        p.put(SEAT, np.column_stack([X, np.full(len(X), y + .42), np.full(len(X), z)]), tint={"gloss": c})
    # its walls, with a white rail and a line of light
    line = [(0, 0), (12.1, 0), (12.1, 3.2), (8.02, 3.2), (8.02, 4.78), (7.0, 4.55), (0, 1.36)]
    for s in (-1, 1):
        upright_x(p, line, min(s * 2.1, s * 2.3), .2, "gloss", BLACK)
        p.cyl((s * 2.2, .1, 1.45), (s * 2.2, 7.9, 4.84), .055, "gloss", SNOWY, 10)
        for k in range(12):                              # white bars that grow with the wall
            y = .55 + k
            top = 3.05 if y > 7.6 else 1.36 + (y + .25) * .455 - .32
            p.box(min(s * 2.1, s * 2.06), max(s * 2.1, s * 2.06), y - .25, y + .25, .3, top, "gloss", SNOWY, .01)
        p.box(min(s * 2.1, s * 2.05), max(s * 2.1, s * 2.05), .4, 12.1, .19, .25, "glow", "#ffffff", 0)
    p.box(-2.3, 2.3, 7.86, 8.02, 3.15, 4.78, "gloss", BLACK, .02)
    p.box(-2.1, 2.1, 7.83, 7.87, 3.2, 3.28, "glow", "#ffffff", 0)
    for k in range(-1, 2):
        q = Part()
        voetbal(q, (0, 0, 0), .34, 32, 16)
        p.put(q, [(k * 1.15, 7.80, 4.0)])
    p.box(-2.3, 2.3, 8.0, 12.1, 3.2, 3.3, "paint", "#2b3036", 0)
    for y in (8.9, 10.2, 11.5):
        p.box(-1.7, 1.7, y - .09, y + .09, 3.14, 3.2, "lamp", "#f4f8ff", .0)
    # the floor: grass like the pitch, with white edges
    p.box(-2.1, 2.1, .45, 12.12, -.1, .172, "turf", "#5c9a38", 0)
    for s in (-1, 1):
        p.box(s * 1.95 - .05, s * 1.95 + .05, .45, 12.1, .15, .178, "paint", "#ffffff", 0)
    # the arch on the pitch
    for s in (-1, 1):
        for k in range(4):
            p.box(min(s * 2.12, s * 2.78), max(s * 2.12, s * 2.78), -.30, .42, k * .95, (k + 1) * .95, "gloss", SNOWY if k % 2 else BLACK, .02)
        p.box(min(s * 2.10, s * 2.16), max(s * 2.10, s * 2.16), -.34, -.29, .1, 3.8, "glow", "#ffffff", 0)
        p.box(min(s * 2.76, s * 2.82), max(s * 2.76, s * 2.82), -.34, -.29, .1, 3.8, "glow", "#ffffff", 0)
    p.box(-3.0, 3.0, -.36, .46, 3.8, 4.75, "gloss", BLACK, .05)
    p.box(-3.05, 3.05, -.40, .50, 4.72, 4.86, "paint", SNOWY, .03)
    p.box(-2.9, 2.9, -.39, -.35, 3.86, 3.92, "glow", "#ffffff", 0)
    q = Part()
    schild(q, 0, 0, 0, .82)
    turned(p, q, (0, -.38, 4.55), "-y")
    for s in (-1, 1):
        for k in range(2):
            q = Part()
            upright(q, ster(.30), (), 0, .05, "gloss", GOUD)
            turned(p, q, (s * (1.45 + k * .85), -.415, 4.32), "-y")
    # everything above it: as in vak(0) of Tools/plek/stadion.py
    p.box(-5, 5, 11.6, 11.8, 4.6, 7.4, "paint", "#2a2622", 0)
    p.box(-5, 5, 10.9, 11.6, 4.5, 4.8, "concrete", "#a4a7a6", 0)
    for x, c in ((-2.4, "#e23a2e"), (2.4, "#f2b01e")):
        p.box(x - 1.5, x + 1.5, 11.42, 11.6, 4.8, 5.75, "wood", "#c98d4f", .02)
        p.box(x - 1.5, x + 1.5, 11.5, 11.6, 5.75, 6.75, "lamp", "#ffdf9e", 0)
        p.box(x - 1.6, x + 1.6, 11.2, 11.6, 6.7, 6.95, "paint", c, .03)
    p.box(-5, 5, 9.9, 10.3, 7.0, 8.55, "paint", BLACK, .02)
    p.box(-5, 5, 9.84, 9.9, 7.12, 7.24, "glow", "#ffffff", 0)
    p.box(-5, 5, 9.82, 9.92, 8.35, 8.6, "paint", SNOWY, .02)
    for i in range(5):
        p.box(-4.95 + i * 2, -3.05 + i * 2, 9.86, 9.9, 7.3, 8.3, "paint", SNOWY if i % 2 else "#2b3036", 0)
    p.box(-5, 5, 10.2, 11.9, 6.95, 7.3, "concrete", "#7d8181", 0)
    balustrade(p, w, 10.1, 8.55, .75)
    rows(p, w, 10.6, 7.9, 10, .95, .62, 14, .62, -3.49, lambda X, J: ((X > 0) == False))
    p.box(-5, 5, 20.0, 20.2, 12.6, 17.2, "paint", "#3a4046", 0)
    n = np.arange(-4.4, 5, .8)
    p.boxes(np.column_stack([n - .05, n + .05, np.full(len(n), 19.92), np.full(len(n), 20.0), np.full(len(n), 13.9), np.full(len(n), 17.)]), "paint", "#5a6269", 0)
    dakplaat(p, w, -2.6, 22.9, 18.9, 20.5, 0)
    spant(p, -5, -2.4, 20.6, 18.9, 20.35, 7.2)
    p.cyls([(-5, 2., 19.0), (-5, 9., 19.45), (-5, 16., 19.88)], [(5, 2., 19.0), (5, 9., 19.45), (5, 16., 19.88)], .07, "paint", "#f1f3f3", 7)
    for y, z in ((3.5, 18.75), (12.5, 19.3)):
        p.box(-3.2, 3.2, y - .12, y + .12, z - .1, z, "lamp", "#f4f8ff", 0)
        p.boxes([[-3.0, -2.95, y - .02, y + .02, z, z + .5], [2.95, 3.0, y - .02, y + .02, z, z + .5]], "steel", "#8d9499", 0)
    for x in (-2.5, 2.5):
        p.box(x - .5, x + .5, -2.95, -2.65, 18.35, 18.75, "paint", BLACK, .03)
        p.box(x - .42, x + .42, -2.99, -2.93, 18.4, 18.7, "glow", "#f4f8ff", 0)
    gevel_open(p, 22.9, 19.9)
    return p


def gevel_open(part, y, h):
    """The outside of the stand with the players' door in it: as gevel(kind 0), without what stands in the way."""
    q = Part()
    gevel(q, 10., y, h, 0)
    keep = Part()
    for m, l in q.mats.items():
        for P, T, N, U, C in l:
            c = P[T].mean(1)
            lo, hi = P[T].min(1), P[T].max(1)
            # the doors of the middle, and the wall and its foot behind them, go; they come back round the opening below
            deur = (np.abs(c[:, 0]) < 1.45) & (hi[:, 2] < 3.95) & (lo[:, 1] > y - .7)
            wand = (lo[:, 0] < -4.9) & (hi[:, 0] > 4.9) & (lo[:, 2] < .05) & (c[:, 1] < y + .06)
            wand |= (hi[:, 2] < .95) & (hi[:, 0] - lo[:, 0] > 4.) & (c[:, 1] < y + .06)
            wand |= (hi[:, 0] - lo[:, 0] < .01) & (np.abs(c[:, 0]) > 4.9) & (c[:, 1] < y + .06) & (lo[:, 2] < .05)
            ok = ~(deur | wand)
            if ok.any():
                keep.add(m, P, T[ok], N[ok], None if U is None else U[ok], C[ok])
    part.merge(keep)
    d = DEUR + .1
    for x0, x1, z0, z1 in ((-5, -d, 0, h), (d, 5, 0, h), (-d, d, 3.1, h)):
        part.box(x0, x1, y - .5, y - .06, z0, z1, "paint", DARK_, 0)
    for x0, x1 in ((-5, -d - .3), (d + .3, 5)):
        part.box(x0, x1, y - .06, y + .05, 0, .9, "stone", "#9aa0a3", .02)
    # a frame in black and white blocks, and the ball above it
    for s in (-1, 1):
        for k in range(4):
            part.box(min(s * DEUR, s * (DEUR + .42)), max(s * DEUR, s * (DEUR + .42)), y - .52, y + .30, k * .78, (k + 1) * .78, "gloss", BLACK if k % 2 else SNOWY, .02)
        part.box(min(s * DEUR, s * (DEUR - .03)), max(s * DEUR, s * (DEUR - .03)), y + .12, y + .18, .1, 3.05, "glow", "#ffffff", 0)
    part.box(-DEUR - .5, DEUR + .5, y - .52, y + .36, 3.10, 4.2, "gloss", GOUD, .05)
    q = Part()
    schild(q, 0, 0, 0, .42)
    part.put(q, [(0, y + .34, 3.60)])
    for s in (-1, 1):
        for k in range(2):
            voetbal(part, (s * (.95 + .62 * k), y + .38, 3.65), .22, 24, 12)


# ------------------------------------------------- behind it: the hall, the dressing room (+x) and the cup room (-x)
Y0, Y1, FAR, HOOG, VLOER = 12.1, 22.2, 14.6, 3.6, .172
GAT = (15.2, 18.0)                       # the doorway to a room, along y


def shirt(q, cell=None, kit=0, slot="rug"):
    """A shirt on its hanger, its back to +y; the hook at the origin. cell: whose back it is in T_StadionRug."""
    base, stripe = ((SNOWY, BLACK), ("#2fb457", "#1d7f3a"), ("#e8562a", "#b93416"), (GOUD, "#d99a10"))[kit]
    body = np.array([(-.20, -.74), (.20, -.74), (.205, -.42), (.215, -.30), (.27, -.36), (.345, -.265), (.235, -.105), (.085, -.055), (.05, -.085), (-.05, -.085), (-.085, -.055),
                     (-.235, -.105), (-.345, -.265), (-.27, -.36), (-.215, -.30), (-.205, -.42)])
    upright(q, body, (), .035, .07, "fabric", base)
    if kit < 3:
        for x in (-.155, 0, .155):
            t = -.085 if abs(x) < .1 else -.105
            if kit == 0 or x:
                q.box(x - .034, x + .034, -.036, .041, -.735, t - .0, "fabric", stripe, .004)
    q.pipe(curve([(-.20, 0, -.10), (0, 0, -.035), (.20, 0, -.10)], 6), .010, "steel", "#d5d9db", 6)
    q.pipe(curve([(0, 0, -.035), (.0, 0, .0), (.022, 0, .022), (.0, 0, .042), (-.018, 0, .028)], 5), .006, "steel", "#d5d9db", 6)
    if cell is not None:
        c, r = cell % 4, cell // 4
        q.box(-.150, .150, .034, .0435, -.52, -.155, "fabric", BLACK if kit == 0 else stripe, .003)
        q.quad((0, .0455, -.337), RIGHT, UP, .29, .355, slot, (c / 4, 1 - (r + 1) / 4, (c + 1) / 4, 1 - r / 4) if slot == "rug" else (0, 0, 1, 1))
    return q


def schoenen(q, x, y, z, col):
    for s in (-1, 1):
        q.put(Part().ball((0, 0, 0), 1., "gloss", col, 14, 8), [(x + s * .085, y, z + .055)], R=np.diag([.052, .135, .055]))
        q.box(x + s * .085 - .045, x + s * .085 + .045, y - .12, y + .12, z, z + .022, "rubber", GOUD, .008)


def kast(cell, his=False):
    """One place in the dressing room, 1.3 m wide, its back at y=0, seen from +y."""
    q = Part()
    w, d = .65, .62
    rand = "goud" if his else "gloss"
    for s in (-1, 1):
        q.box(min(s * w, s * (w - .05)), max(s * w, s * (w - .05)), 0, d, 0, 2.55, rand, GOUD if his else SNOWY, .012)
    q.box(-w, w, 0, .03, 0, 2.55, "gloss", "#1d2024", .0)
    q.box(-w + .05, w - .05, .03, d, 2.18, 2.23, "gloss", SNOWY, .008)
    q.box(-w, w, 0, d + .03, 2.50, 2.60, rand, GOUD if his else BLACK, .015)
    q.box(-w + .08, w - .08, .06, d - .02, 2.14, 2.18, "lamp", "#fff6e2", 0)
    q.box(-w + .05, w - .05, .03, d + .12, .44, .50, "wood", "#c98d4f", .018)
    q.boxes([[-w + .1, -w + .16, .05, d + .05, 0, .44], [w - .16, w - .1, .05, d + .05, 0, .44]], "steel", "#8d9499", 0)
    q.cyl((-w + .05, .30, 1.98), (w - .05, .30, 1.98), .014, "steel", "#d5d9db", 8)
    s = shirt(Part(), 0 if his else cell, 0, "hem" if his else "rug")       # without a cell there was no patch on his shirt at all, so his name never showed (24 Dec)
    q.put(s, [(0, .30, 1.965)], scale=1.48 if his else 1.28)
    schoenen(q, -.25, .36, .50, SNOWY if his else (BLACK, SNOWY, ROOD, "#1f6fd0")[(cell or 0) % 4])
    k = (cell or 0) % 5                     # what else is on the shelf and the seat
    if k in (0, 3):
        voetbal(q, (.30, .32, 2.23 + .11), .11, 20, 10)
    if k in (1, 3):
        q.lathe([(0, 0), (.036, 0), (.038, .15), (.018, .19), (.018, .22), (0, .22)], "gloss", "#3fb4d8", 14, (.38, .40, .50))
    if k in (2, 4):
        q.box(.14, .52, .14, .44, .50, .66, "fabric", (ROOD, "#35a84a")[k == 4], .05)
    if k == 4:
        q.box(-.50, -.12, .12, .50, 2.23, 2.36, "fabric", SNOWY, .03)
    if his:
        s = Part()
        upright(s, ster(.27), (), 0, .08, "goud", GOUD)
        q.put(s, [(0, d + .06, 2.88)])
        q.box(-w + .1, w - .1, d + .03, d + .055, 2.53, 2.57, "glow", "#ffffff", 0)
    return q


def muren(p):
    """Walls, floors and ceilings of the three rooms."""
    wand = lambda x0, x1, y0, y1, z0=0., z1=HOOG: p.box(x0, x1, y0, y1, z0, z1, "paint", "#eceeed", 0)
    for s in (-1, 1):
        a, b = s * HALF, s * (HALF + .3)
        x0, x1 = min(a, b), max(a, b)
        wand(x0, x1, Y0, GAT[0])
        wand(x0, x1, GAT[1], Y1)
        wand(x0, x1, GAT[0], GAT[1], 2.75)
        # round the doorway, black and white by turns; a little further out than the wall itself, or the two faces flicker
        for y in GAT:
            for k in range(4):
                p.box(x0 - .03, x1 + .03, y - (.014 if y == GAT[1] else .16), y + (.16 if y == GAT[1] else .014), VLOER + k * .645, VLOER + (k + 1) * .645, "gloss", BLACK if k % 2 else SNOWY, .01)
        p.box(x0 - .03, x1 + .03, GAT[0] - .16, GAT[1] + .16, 2.735, 2.93, "gloss", GOUD, .015)
        p.box(x0 - .05, x1 + .05, GAT[0] - .02, GAT[1] + .02, -.1, VLOER + .010, "gloss", GOUD, .006)      # and a doorstep: between the two floors one saw the earth
        f0, f1 = min(s * (HALF + .3), s * FAR), max(s * (HALF + .3), s * FAR)
        wand(f0, f1, Y0, Y0 + .15)
        wand(f0, f1, Y1 - .15, Y1)
        wand(min(s * FAR, s * (FAR + .2)), max(s * FAR, s * (FAR + .2)), Y0, Y1)
        p.box(f0, f1, Y0, Y1, HOOG, HOOG + .1, "paint", "#f0f2f2" if s > 0 else "#2b3036", 0)
    # beside the outer door
    for s in (-1, 1):
        p.box(min(s * DEUR, s * HALF), max(s * DEUR, s * HALF), Y1 - .15, 22.42, 0, HOOG, "paint", "#eceeed", 0)
    p.box(-DEUR, DEUR, Y1 - .15, 22.42, 3.05, HOOG, "paint", "#eceeed", 0)
    p.box(-HALF, HALF, Y0 - .02, 22.42, 3.35, 3.45, "paint", "#2b3036", 0)
    p.box(-HALF, HALF, Y0, 22.98, -.1, VLOER, "rubber", "#4a5157", 0)
    for s in (-1, 1):                                   # a white line that leads to the pitch, and light above it
        p.box(s * 1.9 - .04, s * 1.9 + .04, Y0, 22.9, .15, VLOER + .006, "paint", "#ffffff", 0)
    for y in np.arange(13., 22.3, 1.55):
        p.box(-1.5, 1.5, y - .08, y + .08, 3.29, 3.35, "lamp", "#f4f8ff", 0)
        q = Part()                                       # arrows on the floor towards the grass
        q.plate(np.array([(0, -.42), (.5, .05), (.5, .33), (0, -.14), (-.5, .33), (-.5, .05)]), (), VLOER + .008, .03, "paint", GOUD)
        p.put(q, [(0, y, 0)])


def lijst(p, at, face, w, h, slot, uv=(0, 0, 1, 1), rand=GOUD, mat="gloss"):
    """A picture in a frame on a wall; `at` is the middle of its back."""
    q = Part()
    q.box(-w / 2 - .06, w / 2 + .06, 0, .05, -h / 2 - .06, h / 2 + .06, mat, rand, .015)
    q.quad((0, .056, 0), RIGHT, UP, w, h, slot, uv)
    return turned(p, q, at, face)


def prent(p, at, face, w, n):
    """One of the paintings of the square (plein.py) small, in a golden frame; `at` is its middle."""
    h = w * 2.5 / 4.9
    q = Part().box(-w / 2 - .07, w / 2 + .07, 0, .03, -h / 2 - .07, h / 2 + .07, "gloss", GOUD, .012)
    q.put(plein.muur(n), [(0, .03, -h / 2)], scale=w / 4.9)
    return turned(p, q, at, face)


def kleedkamer(p):
    x0, x1 = HALF + .3, FAR
    p.box(x0, x1, Y0 + .1, Y1 - .1, -.1, VLOER, "rubber", "#9aa4ab", 0)
    q = Part()                                             # the badge in the floor
    q.lathe([(1.55, 0), (1.55, .006), (1.42, .006)], "paint", BLACK, 48)
    q.lathe([(1.42, .006), (0, .006)], "paint", SNOWY, 48)
    p.put(q, [((x0 + x1) / 2, 17.4, VLOER)])
    for k in (-2, 0, 2):
        r = 1.36
        x = k * .38
        p.box((x0 + x1) / 2 + x - .19, (x0 + x1) / 2 + x + .19, 17.4 - math.sqrt(r * r - (abs(x) + .19) ** 2), 17.4 + math.sqrt(r * r - (abs(x) + .19) ** 2), VLOER, VLOER + .010, "paint", BLACK, 0)
    s = Part()
    s.plate(ster(.62), (), VLOER + .016, .012, "paint", GOUD)
    p.put(s, [((x0 + x1) / 2, 17.4, 0)])
    # a black band along the walls, with a yellow line
    for a, b, c, d in ((x0, x1, Y0 + .15, Y0 + .17), (x0, x1, Y1 - .17, Y1 - .15), (FAR - .02, FAR, Y0, Y1), (x0, x0 + .02, Y0, GAT[0] - .16), (x0, x0 + .02, GAT[1] + .16, Y1)):
        p.box(a, b, c, d, VLOER, 1.2, "gloss", BLACK, 0)
        p.box(a - .002, b + .002, c - .002, d + .002, 1.2, 1.26, "gloss", GOUD, 0)
    # the places of the team: his own in the middle of the long wall, opposite the door on the far side
    mid = (x0 + x1) / 2
    for i in range(7):
        turned(p, kast(None if i == 3 else (0, 1, 2, 0, 3, 4, 5)[i], i == 3), (mid + (i - 3) * 1.42, Y1 - .15, VLOER), "-y")
    for i in range(2):
        turned(p, kast(6 + i), (FAR, 14.5 + i * 1.42, VLOER), "-x")
    # the board with the plan of the match
    q = Part()
    q.box(-1.5, 1.5, 0, .05, -.85, .85, "wood", "#c98d4f", .02)
    q.box(-1.42, 1.42, .05, .06, -.77, .77, "gloss", "#2f8a45", 0)
    for a in ((-1.3, 1.3, -.68, -.66), (-1.3, 1.3, .66, .68), (-1.31, -1.29, -.68, .68), (1.29, 1.31, -.68, .68), (-.01, .01, -.68, .68),
              (-1.3, -.95, -.36, -.34), (-1.3, -.95, .34, .36), (-.96, -.94, -.36, .36), (.95, 1.3, -.36, -.34), (.95, 1.3, .34, .36), (.94, .96, -.36, .36)):
        q.box(a[0], a[1], .06, .064, a[2], a[3], "paint", "#ffffff", 0)
    r = np.linspace(0, 2 * PI, 33)
    q.pipe(np.column_stack([.26 * np.cos(r), np.full(33, .062), .26 * np.sin(r)]), .009, "paint", "#ffffff", 5)
    for x, z in ((-1.18, 0), (-.72, .42), (-.72, -.42), (-.35, 0), (.12, .45), (.18, -.4), (.55, .05)):
        q.put(Part().lathe([(.07, 0), (.07, .022), (0, .026)], "gloss", BLACK, 18), [(x, .062, z)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
    for x, z in ((1.18, 0), (.72, .5), (.85, -.2), (.3, .1), (-.2, -.5), (-.45, .5)):
        q.put(Part().lathe([(.07, 0), (.07, .022), (0, .026)], "gloss", ROOD, 18), [(x, .062, z)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
    q.pipe([(t, .068, .05 + .30 * math.sin((t - .55) * 4.2)) for t in np.linspace(.62, 1.1, 10)], .016, "paint", GOUD, 6)
    upright(q, np.array([(1.08, .20), (1.26, .16), (1.12, .04)]), (), .075, .012, "paint", GOUD)
    turned(p, q, (x0 + .02, 20.1, 2.05), "+x")
    # in the middle: a table with fruit, drinks and the balls
    tx, ty = mid, 14.2
    p.box(tx - 1.1, tx + 1.1, ty - .42, ty + .42, VLOER + .70, VLOER + .77, "wood", "#d9a05a", .025)
    for a in (-1, 1):
        for b in (-1, 1):
            p.cyl((tx + a * .95, ty + b * .32, VLOER), (tx + a * .95, ty + b * .32, VLOER + .7), .03, "gloss", BLACK, 10)
    p.lathe([(.10, 0), (.12, .01), (.24, .10), (.25, .11), (.235, .105), (.11, .02), (0, .02)], "gloss", SNOWY, 28, (tx - .55, ty, VLOER + .77))
    rng = np.random.default_rng(4)
    for i in range(9):
        a = i * 2.4
        r = .055 * math.sqrt(i)
        p.ball((tx - .55 + r * math.cos(a), ty + r * math.sin(a), VLOER + .77 + .10 + .05 * (i < 4)), .052, "gloss", ("#f58a1f", "#f5b21f", "#d8342b", "#8fc43a")[i % 4], 14, 8)
    for i in range(6):
        p.lathe([(0, 0), (.036, 0), (.038, .15), (.018, .19), (.018, .22), (0, .22)], "gloss", ("#3fb4d8", "#f58a1f", "#e8468f")[i % 3], 14, (tx + .15 + (i % 3) * .14, ty - .1 + (i // 3) * .2, VLOER + .77))
    for i in range(5):
        voetbal(p, (tx + 1.75 + (i % 2) * .30 + .1 * (i // 2 % 2), ty - .25 + (i // 2) * .27, VLOER + .145 + (.24 if i == 4 else 0)), .145, 28, 14)
    # posters above the band, and lamps
    prent(p, (x0 + 2.2, Y0 + .17, 2.3), "+y", 2.7, 0)
    prent(p, (x0 + 5.6, Y0 + .17, 2.3), "+y", 2.7, 3)
    prent(p, (x0 + 9.0, Y0 + .17, 2.3), "+y", 2.7, 1)
    for i in range(4):
        for y in (14.4, 17.4, 20.2):
            p.box(x0 + 1.5 + i * 3.05 - .55, x0 + 1.5 + i * 3.05 + .55, y - .14, y + .14, HOOG - .06, HOOG, "lamp", "#fff6e6", 0)


# the shelves for his cups: IslandStadionBouw.inl puts them there, one more for every cup he wins
PLANK_Z = (.62, 1.22, 1.82, 2.42)


def prijzenkamer(p):
    x0, x1 = -FAR, -HALF - .3
    p.box(x0, x1, Y0 + .1, Y1 - .1, -.1, VLOER, "wood", "#6b4426", 0)
    mid = (x0 + x1) / 2
    p.box(mid - 1.3, mid + 1.3, Y0 + .2, Y1 - 1.1, VLOER - .02, VLOER + .012, "fabric", "#a3182a", .0)
    p.box(mid + 1.2, x1 + .3, GAT[0] + .3, GAT[1] - .3, VLOER - .02, VLOER + .010, "fabric", "#a3182a", .0)
    for s in (-1, 1):
        p.box(mid + s * 1.24 - .04, mid + s * 1.24 + .04, Y0 + .2, Y1 - 1.1, VLOER, VLOER + .015, "fabric", GOUD, .0)
    for a, b, c, d in ((x0, x1, Y0 + .15, Y0 + .17), (x0, x0 + .02, Y0, Y1), (x1 - .02, x1, Y0, GAT[0] - .16), (x1 - .02, x1, GAT[1] + .16, Y1)):
        p.box(a, b, c, d, VLOER, HOOG, "paint", "#23282d", 0)
        p.box(a - .002, b + .002, c - .002, d + .002, 1.0, 1.05, "gloss", GOUD, 0)
    # the long cabinet, lit from behind
    a, b = x0 + .3, x1 - .3
    y = Y1 - .15
    p.box(a, b, y - .05, y, VLOER, 3.2, "gloss", "#15181b", 0)
    p.box(a - .08, b + .08, y - .62, y, VLOER, .52, "wood", "#4a2f1c", .02)
    p.box(a - .1, b + .1, y - .64, y, 3.1, 3.3, "goud", GOUD, .03)
    n = 6
    for i in range(n + 1):
        x = a + (b - a) * i / n
        p.box(x - .04, x + .04, y - .58, y, .5, 3.12, "goud", GOUD, .012)
    for z in PLANK_Z:
        p.box(a, b, y - .52, y - .02, z - .05, z, "gloss", SNOWY, .008)
        p.box(a, b, y - .50, y - .46, z + .55 if z > 2.3 else z + .50, z + .56 if z > 2.3 else z + .515, "lamp", "#fff0cf", 0)
        p.box(a, b, y - .06, y - .045, z + .02, z + .05, "glow", "#fff0cf", 0)
    # the pillar in the middle for the newest one
    p.lathe([(1.0, 0), (1.0, .12), (.94, .16), (.62, .16), (.62, .20), (.52, .24), (.46, .85), (.56, .92), (.56, 1.0), (.50, 1.03), (0, 1.03)], "gloss", BLACK, 48, (mid, 16.6, VLOER), hard=32)
    p.lathe([(.63, .165), (.65, .165), (.65, .195), (.63, .195)], "glow", "#ffffff", 48, (mid, 16.6, VLOER))
    p.lathe([(.565, .93), (.58, .93), (.58, .99), (.565, .99)], "goud", GOUD, 48, (mid, 16.6, VLOER))
    p.lathe([(.55, HOOG - .12), (.72, HOOG - .12), (.72, HOOG), (.55, HOOG)], "goud", GOUD, 40, (mid, 16.6, 0))
    p.lathe([(0, HOOG - .05), (.54, HOOG - .05), (.54, HOOG), (0, HOOG)], "lamp", "#fff6e6", 40, (mid, 16.6, 0), hard=30)
    # on the walls: pictures, and pennants in rows
    for i, yy in enumerate((13.75, 16.0, 18.25, 20.5)):
        prent(p, (x0 + .02, yy, 2.05), "+x", 1.9, (3, 4, 0, 1)[i])
        p.box(x0 + .02, x0 + .35, yy - .25, yy + .25, 2.88, 2.93, "lamp", "#fff0cf", 0)
    for i in range(12):
        x = x0 + .75 + i * .95
        q = Part()
        c = (BLACK, SNOWY, GOUD, ROOD)[i % 4]
        upright(q, np.array([(-.30, .42), (.30, .42), (.0, -.55)]), (), .03, .02, "fabric", c)
        upright(q, ster(.115) + [0, .16], (), .042, .012, "gloss", SNOWY if c != SNOWY else BLACK)
        p.put(q, [(x, Y0 + .17, 2.35)])
    p.cyl((x0 + .3, Y0 + .20, 2.79), (x1 - .3, Y0 + .20, 2.79), .014, "goud", GOUD, 8)
    # two glass cases at the sides: a golden boot and the first ball
    for k, yy in enumerate((13.7, 19.6)):
        x = x1 - .62
        p.box(x - .42, x + .42, yy - .42, yy + .42, VLOER, 1.05, "gloss", BLACK, .03)
        p.box(x - .44, x + .44, yy - .44, yy + .44, 1.03, 1.10, "goud", GOUD, .015)
        if k:
            voetbal(p, (x, yy, 1.10 + .21), .21, 40, 20)
        else:
            q = Part()
            q.put(Part().ball((0, 0, 0), 1., "goud", GOUD, 24, 12), [(0, .06, .10)], R=np.diag([.095, .25, .10]))
            q.put(Part().ball((0, 0, 0), 1., "goud", GOUD, 20, 12), [(0, -.09, .19)], R=np.diag([.085, .10, .14]))
            q.box(-.075, .075, -.20, .27, 0, .035, "goud", GOUD, .015)
            for yy_ in (-.14, -.02, .10, .2):
                q.cyls([(-.04, yy_, -.02), (.04, yy_, -.02)], [(-.04, yy_, .01), (.04, yy_, .01)], .016, "goud", GOUD, 8)
            p.put(q, [(x, yy, 1.13)], yaw=.5)
    for i in range(3):
        for yy in (14.2, 19.2):
            p.box(x0 + 2. + i * 3.9 - .55, x0 + 2. + i * 3.9 + .55, yy - .12, yy + .12, HOOG - .06, HOOG, "lamp", "#fff0d2", 0)


def binnen():
    p = Part()
    muren(p)
    kleedkamer(p)
    prijzenkamer(p)
    # in the hall: the great names, black on white, and pictures of the big days
    for s, f in ((1, "-x"), (-1, "+x")):
        prent(p, (s * HALF, 20.2, 1.95), f, 2.9, 4 if s > 0 else 2)
        for y0, y1 in ((Y0, GAT[0] - .16), (GAT[1] + .16, Y1 - .15)):
            p.box(min(s * HALF, s * (HALF - .02)), max(s * HALF, s * (HALF - .02)), y0, y1, VLOER, .95, "gloss", BLACK, 0)
            p.box(min(s * HALF, s * (HALF - .03)), max(s * HALF, s * (HALF - .03)), y0, y1, .95, 1.0, "glow", "#ffffff", 0)
    return p


# ------------------------------------------------- the lever with the pictures, in the covered part of the tunnel (he sees it from the pitch)
def keuzebord():
    """Eight pictures of 0.8 m in two rows; the one that is on now shines (M_StadionKeus). Its back at y=0, seen from +y."""
    q = Part()
    q.box(-1.78, 1.78, 0, .10, .0, 1.86, "gloss", BLACK, .04)
    q.quad((0, .108, .93), RIGHT, UP, 3.36, 1.68, "keus")
    for i in range(5):
        x = -1.68 + i * .84
        q.box(x - .025, x + .025, .09, .13, .09, 1.77, "goud", GOUD, .008)
    for z in (.09, .93, 1.77):
        q.box(-1.70, 1.70, .09, .13, z - .025, z + .025, "goud", GOUD, .008)
    pts = [(x, .11, z) for x in np.linspace(-1.73, 1.73, 15) for z in (.035, 1.825)] + [(x, .11, z) for x in (-1.735, 1.735) for z in np.linspace(.24, 1.62, 7)]
    bulbs(q, pts, .028)
    return q


def hendelvoet():
    """The box of the lever; its axle at (0, 0, .92), along x."""
    q = Part()
    q.lathe([(.36, 0), (.36, .06), (.30, .10), (0, .10)], "gloss", GOUD, 32)
    q.box(-.20, .20, -.24, .24, .08, .86, "gloss", BLACK, .05)
    for s in (-1, 1):
        q.put(Part().lathe([(0, 0), (.25, 0), (.25, .05), (.22, .07), (0, .07)], "gloss", SNOWY, 32), [(s * .142, 0, .90)], R=np.array([[0, 0, s * 1.0], [0, 1.0, 0], [-s * 1.0, 0, 0]]))
    q.box(-.12, .12, .22, .26, .30, .62, "lamp", "#ffd23f", .01)
    return q


def hendel():
    """The lever itself, straight up from its axle in the origin."""
    q = Part()
    q.cyl((-.16, 0, 0), (.16, 0, 0), .075, "steel", "#d5d9db", 20)
    q.cyl((0, 0, 0), (0, 0, .80), .036, "steel", "#e8ebec", 16)
    q.ball((0, 0, .88), .125, "gloss", ROOD, 28, 16)
    q.lathe([(.055, .72), (.07, .74), (.07, .78), (.05, .80)], "goud", GOUD, 20)
    return q


# ------------------------------------------------- the ring of light above the roofs
RX, RY, RR, RZ = 61.5, 43.5, 13., 23.0


def ringlijn(rx, ry, r, step=1.6):
    """A rectangle with round corners as points about `step` apart, and for each how far along it lies."""
    out = []
    for cx, cy, a in ((rx - r, ry - r, 0.), (-rx + r, ry - r, PI / 2), (-rx + r, -ry + r, PI), (rx - r, -ry + r, PI * 1.5)):
        n = 14
        out += [(cx + r * math.cos(a + PI / 2 * i / n), cy + r * math.sin(a + PI / 2 * i / n)) for i in range(n + 1)]
    out = np.array(out)
    q = []
    for i in range(len(out)):
        d = out[(i + 1) % len(out)] - out[i]
        k = max(1, int(np.linalg.norm(d) / 6.))
        q += [out[i] + d * j / k for j in range(k)]
    return np.array(q)


def halo():
    p = Part()
    h, d = 1.5, .30
    lijn = ringlijn(RX, RY, RR)
    n = len(lijn)
    t = unit(np.roll(lijn, -1, 0) - np.roll(lijn, 1, 0))
    uit = np.column_stack([t[:, 1], -t[:, 0]])
    uit *= np.sign((uit * lijn).sum(1))[:, None]
    dicht = lambda a: np.vstack([a, a[:1]])
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(dicht(lijn), axis=0), axis=1))])
    L *= round(L[-1] / 16.) * 16. / L[-1]                  # a whole number of times round the strip of pictures
    for s, flip in ((1, False), (-1, True)):               # outside, inside: pictures
        e = dicht(lijn + uit * d * s)
        P = np.stack([np.column_stack([e, np.full(n + 1, z)]) for z in (RZ, RZ + h)], 1)
        U = np.stack(np.broadcast_arrays((L if s < 0 else -L)[:, None], np.array([0., 1.])[None]), 2)
        a = Part().sheet(P, "led", WHITE, U, True, flip=flip)
        N = a.mats["led"][0][2]
        goed = (N[:, 0, :2] * (e[np.minimum(a.mats["led"][0][1][:, 0] // 2, n)] - 0) * s).sum(1).mean() > 0
        p.merge(a if goed else Part().sheet(P, "led", WHITE, U, True, flip=not flip))
    prof = lambda a, b, c, e: np.array([(a, c), (b, c), (b, e), (a, e)])
    pad = np.column_stack([lijn, np.zeros(n)])
    for z0, z1, m, c, more in ((RZ - .16, RZ - .005, "paint", BLACK, .08), (RZ + h + .005, RZ + h + .16, "paint", SNOWY, .08)):
        p.sweep(pad, prof(-d - more, d + more, z0, z1), m, c, True, True, up=(0, 0, 1))
    for s in (-1, 1):
        o = d + .13
        p.sweep(pad, prof(min(s * o, s * (o + .07)), max(s * o, s * (o + .07)), RZ - .15, RZ - .06), "glow", "#ffffff", True, True, up=(0, 0, 1))
        p.sweep(pad, prof(min(s * o, s * (o + .07)), max(s * o, s * (o + .07)), RZ + h + .05, RZ + h + .14), "glow", "#ffffff", True, True, up=(0, 0, 1))
    # what carries it: two legs in a V on every truss of the roofs
    for x in np.arange(-50., 51., 10.):
        for s in (-1, 1):
            for k in (-1.1, 1.1):
                p.cyl((x + k, s * (RY - 1.3), 19.05), (x, s * RY, RZ - .12), .055, "paint", "#f1f3f3", 8)
                p.cyl((x + k, s * (RY + 2.6), 19.35), (x, s * RY, RZ - .12), .055, "paint", "#f1f3f3", 8)
    for y in np.arange(-27.5, 28., 11.):
        for s in (-1, 1):
            for k in (-1.1, 1.1):
                p.cyl((s * (RX + 2.3), y + k, 19.05), (s * RX, y, RZ - .12), .055, "paint", "#f1f3f3", 8)
                p.cyl((s * (RX + 6.6), y + k, 19.5), (s * RX, y, RZ - .12), .055, "paint", "#f1f3f3", 8)
    return p


def ledlang(w):
    """Moving boards along the pitch, before the painted ones: w metres; the pictures run on from piece to piece by their place."""
    p = Part()
    p.box(-w / 2, w / 2, -.205, -.115, .05, 1.23, "paint", BLACK, .012)
    p.quad((0, -.212, .64), -RIGHT, UP, w - .02, 1.06, "led", (0, 0, w, 1))
    return p


# ------------------------------------------------- the square
def sjaalhek():
    """Three metres of fence with scarves knotted round the rails."""
    p = Part()
    for x in (-1.5, 0., 1.5):
        if x < 1.4:
            p.cyl((x, 0, 0), (x, 0, 1.12), .035, "gloss", BLACK, 12)
            p.ball((x, 0, 1.15), .055, "gloss", GOUD, 12, 8)
    for z in (.32, 1.02):
        p.cyl((-1.5, 0, z), (1.5, 0, z), .026, "gloss", SNOWY, 10)
    rng = np.random.default_rng(12)
    kl = ((BLACK, SNOWY), (SNOWY, BLACK), (BLACK, GOUD), (SNOWY, "#1f6fd0"), (ROOD, SNOWY), (BLACK, SNOWY), ("#35a84a", SNOWY), (GOUD, BLACK))
    for i in range(8):
        x = -1.33 + i * .375 + rng.uniform(-.04, .04)
        a, b = kl[i]
        m = 14
        lang = rng.uniform(.50, .86)
        col = np.zeros((2, m, 4), F)
        for j in range(m):
            col[:, j] = rgb(a if j % 2 else b)
        for s in (-1, 1):
            u, v = np.meshgrid(np.linspace(0, 1, 3), np.linspace(0, 1, m + 1), indexing="ij")
            z = 1.055 - (lang + .12 * s) * v
            y = s * (.034 + .05 * np.sin(v * 2.2))
            P = np.stack([x + (u - .5) * .165 + .02 * np.sin(v * 5 + i), y, z], 2)
            p.sheet(P, "banier", col, np.stack([u, v], 2), True)
        p.put(Part().ball((0, 0, 0), 1., "fabric", a, 12, 8), [(x, 0, 1.03)], R=np.diag([.075, .055, .055]))
    return p


def draaihek():
    """The box of a turnstile, 1.6 m long, .36 wide: the arms (DraaiArm) turn on its left side, at x=0."""
    p = Part()
    p.box(.10, .46, -.80, .80, 0, .98, "gloss", SNOWY, .05)
    for k in range(4):
        p.box(.095, .465, -.74 + k * .40, -.54 + k * .40, .10, .90, "gloss", BLACK, .02)
    p.box(.06, .50, -.84, .84, .96, 1.06, "gloss", BLACK, .04)
    p.box(.16, .40, -.70, -.42, 1.055, 1.075, "lamp", "#6dff8a", .0)
    voetbal(p, (.28, .46, 1.22), .17, 28, 14)
    p.cyl((.16, 0, .92), (.05, 0, .92), .10, "steel", "#d5d9db", 20)
    return p


def draaiarm():
    """Three arms on a leaning axle, each square to the others: one lies across the way at the height of his tummy (towards -x), two hang along the box.
    The axle goes through (0, 0, .92) along (-.577, 0, -.816): a third of a turn round it and it looks the same again (IslandStadionHuis.cpp)."""
    p = Part()
    hub = np.array([0, 0, .92])
    as_ = np.array([-.5774, 0, -.8165])
    p.cyl(hub - as_ * .10, hub + as_ * .06, .085, "gloss", GOUD, 24, r2=.06)
    p.ball(tuple(hub + as_ * .05), .062, "gloss", GOUD, 16, 10)
    for d in (np.array([-1.0, 0, 0]), np.array([0, .7071, -.7071]), np.array([0, -.7071, -.7071])):
        for r0, r1, col in ((.03, .26, SNOWY), (.26, .47, BLACK), (.47, .66, SNOWY)):
            p.cyl(hub + d * r0, hub + d * r1, .026, "gloss", col, 12)
        p.ball(tuple(hub + d * .67), .037, "gloss", GOUD, 14, 8)
    return p


def poortboog():
    """A light roof over a row of four turnstiles, with the ball on it: 5 m wide."""
    p = Part()
    for s in (-1, 1):
        p.box(s * 2.55 - .11, s * 2.55 + .11, -.5, .5, 0, 3.0, "gloss", BLACK if s > 0 else SNOWY, .03)
    a = np.linspace(PI * .12, PI * .88, 15)
    pad = np.column_stack([-3.2 * np.cos(a) , np.zeros(15), 1.3 + 2.55 * np.sin(a)])
    p.sweep(pad, np.array([(-.95, -.05), (.95, -.05), (.95, .05), (-.95, .05)]), "gloss", SNOWY, up=(0, 0, 1))
    p.sweep(pad + [0, 0, -.07], np.array([(-.8, -.02), (-.7, -.02), (-.7, .02), (-.8, .02)]), "glow", "#ffffff", up=(0, 0, 1))
    p.sweep(pad + [0, 0, -.07], np.array([(.7, -.02), (.8, -.02), (.8, .02), (.7, .02)]), "glow", "#ffffff", up=(0, 0, 1))
    voetbal(p, (0, 0, 4.45), .62, 40, 20)
    p.cyl((0, 0, 3.80), (0, 0, 3.98), .22, "gloss", GOUD, 20)
    return p


def bus():
    """The coach of the team: 12 m, black with white stripes that lean, big windows, the badge on its nose. Forward is +x, on its wheels at z=0."""
    p = Part()
    L, W, H = 6.0, 1.27, 3.35
    # the body: a rounded section swept along, its nose and tail drawn in
    sec = np.array([(-W, .38), (W, .38), (W, 1.15), (W * .995, 2.2), (W * .955, 2.85), (W * .86, 3.14), (W * .66, 3.30), (W * .3, H), (-W * .3, H), (-W * .66, 3.30), (-W * .86, 3.14), (-W * .955, 2.85), (-W * .995, 2.2), (-W, 1.15)])
    st = [(-L, .90, 1.0), (-L + .10, .955, 1.0), (-L + .3, 1., 1.0), (L - .9, 1., 1.0), (L - .42, .985, 1.0), (L - .14, .945, .995), (L, .88, .985)]
    P = np.stack([np.column_stack([np.full(len(sec), x), sec[:, 0] * k, .38 + (sec[:, 1] - .38) * m]) for x, k, m in st])
    neus = lambda y, z: L + .02 - .42 * np.clip((z - 1.25) / 2.1, 0, 1) ** 1.6 - .13 * (np.abs(y) / 1.1) ** 2.4       # one round face: the cap and the great window lie on it
    P[-1, :, 0] = neus(P[-1, :, 1], P[-1, :, 2])
    P[-2, :, 0] -= .36 * np.clip((P[-2, :, 2] - 1.25) / 2.1, 0, 1) ** 1.6
    q = Part().sheet(P, "gloss", BLACK, None, True, False, True)
    inside = (q.mats["gloss"][0][2].mean(1) * (q.mats["gloss"][0][0][q.mats["gloss"][0][1]].mean(1) - [0, 0, 1.8]))[:, 1:].sum(1).mean() < 0
    p.merge(Part().sheet(P, "gloss", BLACK, None, True, False, True, flip=True) if inside else q)
    ringen = []                                            # the nose: rings that grow smaller towards its middle, all on that face
    for k in (1., .985, .93, .8, .62, .42, .2, .0):
        yz = np.array([0, 1.65]) + (P[-1][:, 1:] - [0, 1.65]) * k
        ringen.append(np.column_stack([neus(yz[:, 0], yz[:, 1]) + (.0 if k == 1. else .012), yz]))
    a = Part().sheet(np.stack(ringen), "gloss", BLACK, None, True, False, True)
    p.merge(a if a.mats["gloss"][0][2][:, :, 0].mean() > 0 else Part().sheet(np.stack(ringen), "gloss", BLACK, None, True, False, True, flip=True))
    for e, s in ((P[0], -1),):                             # the tail
        c = e.mean(0)
        n = len(e)
        T = np.array([(i, (i + 1) % n, n) for i in range(n)])
        V = np.vstack([e, c])
        if np.cross(V[T[0, 1]] - V[T[0, 0]], V[T[0, 2]] - V[T[0, 0]])[0] * s * float(basis_sign()) < 0:
            T = T[:, ::-1]
        p.add("gloss", V, T, None, None, rgb(BLACK))
    for s in (-1, 1):
        # stripes that lean, on the sides
        for k in range(4):
            x = -5.72 + k * 1.02 + (1.55 if k > 1 else 0.)
            o = np.array([(x, .46), (x + .52, .46), (x + .52 + .38, 1.36), (x + .38, 1.36)])
            q = Part()
            upright(q, o if s > 0 else o * [-1, 1], (), 0, .02, "gloss", SNOWY)
            p.put(q, [(0, s * (W + .008), 0)], R=np.diag([s * 1.0, s * 1.0, 1.0]))
        # windows
        for k in range(6):
            x0 = -5.45 + k * 1.62
            p.box(x0, x0 + 1.54, min(s * (W - .02), s * (W + .015)), max(s * (W - .02), s * (W + .015)), 1.50, 2.62, "darkglass", "#7fa6b8", .02)
        p.box(-5.6, 5.0, min(s * W, s * (W + .02)), max(s * W, s * (W + .02)), 1.38, 1.45, "gloss", GOUD, .005)
        for x in (-3.75, 3.65):                             # wheels in their arches
            a = np.linspace(-.28, PI + .28, 25)                 # the arch: a dark hole in the side, with a rim
            o = np.column_stack([.64 * np.cos(a), .52 + .64 * np.sin(a)])
            q = Part()
            upright(q, o * [s, 1], (), 0, .02, "rubber", "#0d0e10")
            p.put(q, [(x, s * (W + .010), 0)], R=np.diag([s * 1.0, s * 1.0, 1.0]))
            p.pipe([(x + u, s * (W + .012), v) for u, v in o], .028, "gloss", SNOWY, 8)
            q = Part().lathe([(0, -.16), (.40, -.16), (.49, -.13), (.51, -.05), (.51, .05), (.49, .13), (.40, .16), (.36, .15), (.33, .06), (.12, .08), (.10, .14), (0, .15)], "rubber", "#23262a", 40, hard=30)
            p.put(q, [(x, s * (W - .06), .51)], R=np.array([[1.0, 0, 0], [0, 0, s * 1.0], [0, 1.0, 0]]))
            q = Part().lathe([(.34, .10), (.335, .13), (.13, .10), (.11, .165), (0, .17)], "steel", "#e2e5e6", 32, hard=30)
            p.put(q, [(x, s * (W - .06), .51)], R=np.array([[1.0, 0, 0], [0, 0, s * 1.0], [0, 1.0, 0]]))
        # mirrors like ears
        p.pipe(curve([(5.55, s * 1.05, 3.05), (6.0, s * 1.30, 3.02), (6.15, s * 1.38, 2.75)], 5), .035, "gloss", BLACK, 8)
        p.box(6.05, 6.17, s * 1.38 - .12, s * 1.38 + .12, 2.28, 2.80, "gloss", SNOWY, .04)
        # lamps
        p.put(Part().ball((0, 0, 0), 1., "lamp", "#fff6dc", 20, 12), [(5.965, s * .84, .86)], R=np.diag([.10, .20, .15]))
        p.box(-6.03, -5.97, s * .92 - .13, s * .92 + .13, .95, 1.5, "lamp", "#ff3a2a", .03)
    # the great window in front, the door, the badge, letters above
    a = np.linspace(-1.02, 1.02, 11)
    b = np.linspace(1.42, 2.86, 7)
    G = np.stack([np.stack([neus(a, z) + .022, a, np.full(11, z)], 1) for z in b], 1)
    g = Part().sheet(G, "darkglass", "#7fa6b8", None, True)
    if g.mats["darkglass"][0][2][:, 0, 0].mean() < 0:
        g = Part().sheet(G, "darkglass", "#7fa6b8", None, True, flip=True)
    p.merge(g)
    p.box(3.98 + .42, 5.18, W - .02, W + .03, .45, 2.72, "darkglass", "#8fb4c4", .02)
    p.box(4.76, 4.82, W, W + .045, .45, 2.72, "gloss", SNOWY, .01)
    q = Part()
    schild(q, 0, 0, 0, .26)
    p.put(q, [(6.025, 0, 1.02)], R=np.array([[0, 1.0, 0], [-1.0, 0, 0], [0, 0, 1.0]]))
    for s in (-1, 1):
        q = Part()
        words(q, "WESTHAVEN", 0, 0, 0, .80, "#ffffff", .02, "glowpaint", .6, 2.75)
        p.put(q, [(1.42, s * (W + .012), .93)], R=np.diag([s * 1.0, s * 1.0, 1.0]) @ rotx(-.0))
    p.box(-4.9, -2.2, -.72, .72, H - .06, H + .20, "gloss", SNOWY, .10)
    p.box(.6, 2.6, -.72, .72, H - .06, H + .20, "gloss", SNOWY, .10)
    p.box(-5.9, 5.75, -1.1, 1.1, .30, .42, "rubber", "#1a1c1f", 0)
    return p


def basis_sign():
    """+1 when a triangle seen the right way round has its cross product towards the viewer."""
    q = Part().box(0, 1, 0, 1, 0, 1, "paint", WHITE, 0)
    P, T, N = q.mats["paint"][0][:3]
    k = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    d = P[T].mean(1) - .5
    return 1 if (k * d).sum() > 0 else -1


def snack(ijs=False):
    """The chip stall: round corners, a counter with light, and a great cone of chips on the roof. Its front looks along +y; 4.4 x 2.4 m.
    With ijs it is the ice cream stall: mint green, with a giant cornet on the roof."""
    p = Part()
    WAND, STREEP = ("#7fd6c2", "#f28fb1") if ijs else (GOUD, ROOD)
    body = rrect(-2.2, 2.2, -1.2, 1.2, .5, 7)
    p.prism(body, .38, 2.62, "gloss", WAND)
    p.prism(rrect(-2.24, 2.24, -1.24, 1.24, .53, 7), .62, .80, "gloss", SNOWY)
    p.prism(rrect(-2.30, 2.30, -1.30, 1.30, .58, 7), 2.58, 2.76, "gloss", STREEP)
    p.box(-1.6, 1.6, 1.12, 1.215, 1.12, 2.26, "lamp", "#ffe6b0", 0)
    p.box(-1.7, 1.7, 1.18, 1.62, 1.04, 1.12, "steel", "#e2e5e6", .02)
    for x in (-1.66, 1.66):
        p.box(x - .05, x + .05, 1.17, 1.26, 1.1, 2.32, "gloss", SNOWY, .01)
    for i in range(12):                                       # striped awning
        x0, d = -1.8 + i * .3, .3
        c = rgb(STREEP if i % 2 else SNOWY)
        P = np.array([(x0, 1.2, 2.50), (x0 + d, 1.2, 2.50), (x0 + d, 2.15, 2.22), (x0, 2.15, 2.22)])
        V = np.r_[P, P - [0, 0, .04]]
        p.add("fabric", V, [(0, 1, 2), (0, 2, 3), (4, 6, 5), (4, 7, 6), (0, 5, 1), (0, 4, 5), (2, 6, 7), (2, 7, 3), (1, 5, 6), (1, 6, 2), (3, 7, 4), (3, 4, 0)], None, None, c)
        p.box(x0, x0 + d, 2.13, 2.16, 2.06, 2.22, "fabric", c, 0)
    for x in (-1.35, 1.35):
        q = Part().lathe([(0, -.09), (.30, -.09), (.34, -.05), (.34, .05), (.30, .09), (.10, .09), (0, .09)], "rubber", "#23262a", 28, hard=30)
        p.put(q, [(x, 1.12, .34)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
        p.put(q, [(x, -1.12, .34)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
    if ijs:
        # the giant cornet: a waffle with ribs crosswise, three scoops, a wafer and a cherry
        p.lathe([(0, 2.72), (.10, 2.72), (.58, 3.86), (.62, 3.90), (.62, 4.00), (.54, 4.02), (0, 4.0)], "gloss", "#d99a4e", 32, hard=40)
        for k in range(9):
            for way in (-1, 1):
                P = [(math.cos(a) * r, math.sin(a) * r, z) for a, r, z in [(k * 2 * PI / 9 + way * t * 1.5, .115 + .475 * t, 2.74 + 1.12 * t) for t in np.linspace(0, 1, 9)]]
                for a, b in zip(P, P[1:]):
                    p.cyl(a, b, .016, "gloss", "#b87434", 4)
        for (x, y, z), c in (((-.25, .12, 4.22), "#fbe3a2"), ((.27, .10, 4.22), "#f28fb1"), ((0., -.22, 4.24), "#8a5230"), ((.01, .02, 4.62), "#fffaf0")):
            p.put(Part().ball((0, 0, 0), 1., "gloss", c, 24, 14), [(x, y, z)], R=np.diag([.37, .37, .35]))
        p.put(Part().ball((0, 0, 0), 1., "gloss", "#c81420", 16, 10), [(.02, .03, 5.02)], R=np.diag([.11, .11, .11]))
        p.box(.24, .30, -.05, .12, 4.5, 5.22, "gloss", "#e0ab5e", .01)
        # on the counter: cornets in a rack, and two tubs with spoons
        p.box(-1.25, .35, 1.34, 1.52, 1.20, 1.22, "steel", "#e2e5e6", .005)
        for i in range(5):
            x, c = -1.1 + i * .33, ("#fbe3a2", "#f28fb1", "#8a5230", "#fffaf0", "#7fd6c2")[i]
            p.lathe([(0, 1.12), (.012, 1.12), (.052, 1.30), (0, 1.30)], "gloss", "#d99a4e", 12, (x, 1.43, 0))
            p.put(Part().ball((0, 0, 0), 1., "gloss", c, 14, 8), [(x, 1.43, 1.335)], R=np.diag([.062, .062, .058]))
        for x, c in ((.75, "#f28fb1"), (1.1, "#fbe3a2")):
            p.lathe([(0, 1.12), (.10, 1.12), (.13, 1.27), (.12, 1.27), (0, 1.25)], "gloss", SNOWY, 16, (x, 1.42, 0))
            p.put(Part().ball((0, 0, 0), 1., "gloss", c, 14, 8), [(x, 1.42, 1.26)], R=np.diag([.105, .105, .06]))
        return p
    # the cone of chips
    p.lathe([(0, 2.7), (.34, 2.7), (.66, 3.75), (.64, 3.78), (.60, 3.74), (.0, 3.5)], "gloss", ROOD, 32, hard=40)
    for i in range(5):
        a = i * 2 * PI / 5
        p.put(Part().ball((0, 0, 0), 1., "gloss", SNOWY, 14, 8), [(math.cos(a) * .52, math.sin(a) * .52, 3.25)], R=np.diag([.10, .10, .22]))
    rng = np.random.default_rng(8)
    for i in range(26):
        a, r = rng.uniform(0, 2 * PI), .52 * math.sqrt(rng.uniform(0, 1))
        x, y = r * math.cos(a), r * math.sin(a)
        up = unit(np.array([x * .55, y * .55, 1.0]))
        p.cyl(np.array([x, y, 3.45]), np.array([x, y, 3.45]) + up * rng.uniform(.65, 1.05), .062, "gloss", ("#f6c944", "#f2b632", "#ffd968")[i % 3], 4)
    p.put(Part().ball((0, 0, 0), 1., "gloss", "#fff3c8", 20, 12), [(.08, .1, 4.18)], R=np.diag([.34, .32, .17]))
    # on the counter: small bags of chips, and cups
    for i in range(5):
        x = -1.2 + i * .42
        p.lathe([(0, 1.12), (.05, 1.12), (.085, 1.30), (0, 1.29)], "gloss", ROOD if i % 2 else SNOWY, 14, (x, 1.42, 0))
        for k in range(6):
            a = k * 1.1
            p.cyl((x + .035 * math.cos(a), 1.42 + .035 * math.sin(a), 1.26), (x + .065 * math.cos(a), 1.42 + .065 * math.sin(a), 1.41), .012, "gloss", "#f6c944", 4)
    return p


def lampboog():
    """A pole with a string of lamps to the next one, 8 m on; black and white rings, a ball on top."""
    p = Part()
    p.lathe([(.26, 0), (.26, .10), (.14, .22), (0, .22)], "gloss", BLACK, 24)
    for k in range(10):
        p.cyl((0, 0, .2 + k * .48), (0, 0, .2 + (k + 1) * .48), .062, "gloss", SNOWY if k % 2 else BLACK, 14)
    voetbal(p, (0, 0, 5.22), .20, 28, 14)
    t = np.linspace(0, 1, 25)
    q = np.column_stack([8. * t, 0 * t, 4.95 - 1.1 * 4 * t * (1 - t) * .55])
    p.pipe(q, .010, "rubber", "#16181b", 5)
    bulbs(p, [(x, 0, z - .09) for x, _, z in q[1:-1:2]], .055)
    return p


def pop(kit):
    """A bust with something to put on: 0 his own shirt, 1 the shirt and gloves of a goalkeeper, 2 the shirt of the other side. Seen from +y."""
    p = Part()
    p.lathe([(.34, 0), (.34, .07), (.28, .12), (.06, .14), (.045, .18), (.045, .92), (0, .92)], "gloss", BLACK, 32, hard=40)
    p.lathe([(.33, .02), (.365, .02), (.365, .05), (.33, .05)], "glow", "#ffffff", 32)
    a, b = ((SNOWY, BLACK), ("#ffd23f", "#f07818"), ("#e8562a", "#b93416"))[kit]
    p.lathe([(0, .88), (.17, .88), (.19, 1.05), (.205, 1.25), (.20, 1.38), (.09, 1.47), (.065, 1.49), (0, 1.49)], "fabric", a, 32, squash=.68, hard=60)
    for s in (-1, 1):
        q = Part().cyls([(s * .17, 0, 1.36)], [(s * .36, .02, 1.16)], .072, "fabric", a, 14, r2=.082)
        p.merge(q)
        if kit == 1:
            p.cyl((s * .345, .02, 1.17), (s * .43, .05, .98), .045, "gloss", "#e8ebec", 12)
            p.put(Part().ball((0, 0, 0), 1., "gloss", SNOWY, 16, 10), [(s * .47, .08, .88)], R=np.diag([.085, .055, .12]))
            for k in range(4):
                p.put(Part().ball((0, 0, 0), 1., "gloss", ("#35a84a", SNOWY)[k % 2], 10, 6), [(s * .47 + (k - 1.5) * .042, .085, .76)], R=np.diag([.024, .03, .062]))
    if kit != 1:
        for x in (-.10, 0., .10):
            r = lambda z: float(np.interp(z, [.88, 1.05, 1.25, 1.38, 1.44], [.17, .19, .205, .20, .13]))
            Z = np.array([.885, .97, 1.05, 1.15, 1.25, 1.315, 1.379, 1.41 if x else 1.445])
            for s in (-1, 1):
                P = np.stack([np.stack([[x + dx, s * (.68 * math.sqrt(max(1e-4, r(z) ** 2 - (x + dx) ** 2)) + .007), z] for z in Z]) for dx in (-.022, 0., .022)])
                q = Part().sheet(P, "fabric", b, None, True)
                N = q.mats["fabric"][0][2]
                p.merge(q if N[:, 0, 1].mean() * s > 0 else Part().sheet(P, "fabric", b, None, True, flip=True))
    else:
        upright(p, ster(.09) + [0, 1.2], (), .150, .03, "gloss", b)
    p.ball((0, 0, 1.58), .10, "gloss", SNOWY, 24, 14)
    return p


def sokkel():
    """What his statue stands on: three steps, black and white, with a line of light and the gold star."""
    p = Part()
    for r, z0, z1, c in ((1.9, 0, .22, SNOWY), (1.55, .22, .44, BLACK), (1.2, .44, 1.65, SNOWY)):
        p.prism(rrect(-r, r, -r, r, .16, 5), z0, z1, "stone" if c == SNOWY else "gloss", c)
    for s in (-1, 0, 1):
        for a in range(4):
            yaw = a * PI / 2
            q = Part().box(s * .72 - .17, s * .72 + .17, 1.19, 1.215, .44, 1.65, "gloss", BLACK, .0)
            p.put(q, yaw=yaw)
    p.prism(rrect(-1.3, 1.3, -1.3, 1.3, .18, 5), 1.65, 1.82, "goud", GOUD)
    q = Part()
    upright(q, ster(.40), (), 1.25, .06, "goud", GOUD)
    for a in range(4):
        p.put(q, [(0, 0, 1.06)], yaw=a * PI / 2)
    p.prism(rrect(-1.93, 1.93, -1.93, 1.93, .18, 5), .10, .14, "glow", "#ffffff")
    return p


def straal():
    """A beam of light into the sky: a cone of 1 m high that the game stretches; soft at its edge (M_StadionStraal)."""
    p = Part()
    p.lathe([(.018, 0), (.09, 1.)], "straal", WHITE, 32)
    return p


def kaart():
    """One card of the picture that the long stand holds up: upright, seen from -y (the pitch). M_StadionKaart lifts it out of the lap of whoever sits there."""
    p = Part()
    x, z = np.meshgrid([-.31, .31], [0., .66], indexing="ij")
    P = np.stack([x, np.zeros_like(x), z], 2)
    return p.sheet(P, "kaart", WHITE, np.stack([x / .62 + .5, z / .66], 2), False)


def slinger():
    """A roll of paper that unrolls as it flies: a strip of 1 m along x, that M_StadionSlinger lays along its way."""
    p = Part()
    u, v = np.meshgrid(np.linspace(0, 1, 49), [0., 1.], indexing="ij")
    return p.sheet(np.stack([u, (v - .5) * .07, np.zeros_like(u)], 2), "slinger", WHITE, np.stack([u, v], 2), False)


def gras():
    """One square metre of short grass for close by: 230 blades of 4 to 7 cm. UV: how high on the blade, and a number of its own."""
    rng = np.random.default_rng(12)
    p = Part()
    n = 230
    k = int(math.ceil(math.sqrt(n)))
    at = np.stack(np.meshgrid(np.arange(k), np.arange(k)), 2).reshape(-1, 2)[:n * 2]
    at = (at + rng.random((len(at), 2))) / k - .5
    n = len(at)
    h, w, a = rng.uniform(.036, .066, n), rng.uniform(.0045, .0075, n), rng.uniform(0, 2 * PI, n)
    lean = rng.uniform(.10, .45, n) * h
    s, f = np.stack([np.cos(a), np.sin(a)], 1), np.stack([-np.sin(a), np.cos(a)], 1)
    V = np.zeros((n, 5, 3))
    for i, (side, up, out) in enumerate(((-1, 0, 0), (1, 0, 0), (-.72, .55, .32), (.72, .55, .32), (0, 1, 1))):
        V[:, i, :2] = at + s * (w * side)[:, None] + f * (lean * out)[:, None]
        V[:, i, 2] = h * up
    T = (np.arange(n)[:, None, None] * 5 + np.array([[0, 1, 3], [0, 3, 2], [2, 3, 4]])[None]).reshape(-1, 3)
    H = np.tile([0, 0, .55, .55, 1.], n)
    own = np.repeat(rng.random(n), 5)
    N = np.zeros((len(T), 3, 3))
    N[..., 2] = 1.
    p.add("gras", V.reshape(-1, 3), T, N, np.stack([H, own], 1)[T], WHITE)
    return p


def grotetrom():
    """The big drum of the supporters: as wide as a child is tall, leaning towards whoever beats it. He stands at +y. The skin is at the height of his hands."""
    p = Part()
    # a round foot and four stout legs
    p.lathe([(0, 0), (.74, 0), (.76, .02), (.76, .055), (.70, .075), (0, .075)], "gloss", BLACK, 48, hard=40)
    p.lathe([(.755, .016), (.768, .018), (.775, .036), (.768, .054), (.755, .056)], "gloss", GOUD, 48)
    lean = rotx(-.20)
    mid = np.array([0, 0, .40])
    for i in range(4):
        t = PI / 4 + i * PI / 2
        c, d = math.cos(t), math.sin(t)
        top = lean @ np.array([c * .60, d * .60, -.16]) + mid
        p.pipe(curve([(c * .62, d * .62, .06), (c * .70, d * .70, .13), tuple(top)], 8), .045, "gloss", SNOWY, 12)
        p.ball((c * .62, d * .62, .10), .07, "gloss", GOUD, 14, 10)
    q = Part()
    r, h, n = .70, .19, 24
    # the staves, black and white by turns, a little hollow
    for i in range(n):
        t0, t1 = 2 * PI * i / n, 2 * PI * (i + 1) / n
        z = np.linspace(-h, h, 7)
        a = np.array([[math.cos(t) * (r + .03 * (1 - (k / h) ** 2)), math.sin(t) * (r + .03 * (1 - (k / h) ** 2)), k] for t in np.linspace(t0, t1, 4) for k in z]).reshape(4, 7, 3)
        for u in range(3):
            for v in range(6):
                m = (a[u, v] + a[u + 1, v] + a[u + 1, v + 1] + a[u, v + 1]) / 4
                right, up = a[u, v] - a[u + 1, v], a[u, v + 1] - a[u, v]                 # to the right for whoever looks at it from outside, as in R_
                q.quad(m, right / np.linalg.norm(right), up / np.linalg.norm(up), np.linalg.norm(a[u + 1, v] - a[u, v]) * 1.004, np.linalg.norm(up) * 1.004, "gloss", col=BLACK if i % 2 else SNOWY)
    for z, s in ((h, 1), (-h, -1)):
        q.lathe([(r - .02, z - .045), (r + .045, z - .04), (r + .055, z), (r + .045, z + .035), (r - .02, z + .04), (r - .02, z - .045)], "gloss", GOUD, 48)
    for i in range(12):                                    # the rods that keep the skin tight
        t = 2 * PI * (i + .5) / 12
        c, d = math.cos(t), math.sin(t)
        q.cyl((c * (r + .062), d * (r + .062), -h + .01), (c * (r + .062), d * (r + .062), h - .01), .012, "gloss", GOUD, 8)
        for z in (-h * .55, h * .55):
            q.ball((c * (r + .062), d * (r + .062), z), .024, "gloss", GOUD, 10, 8)
    # the skin: white, a black band, a golden star with a black edge
    f = h + .030
    q.lathe([(r - .02, f - .008), (r * .80, f), (r * .5, f + .006), (0, f + .010)], "paint", "#f4f2ea", 48)
    q.lathe([(r * .80, f + .003), (r * .70, f + .0055)], "paint", BLACK, 48)
    q.lathe([(r - .02, -f), (0, -f)][::-1], "paint", "#f4f2ea", 48)
    s = Part()
    s.plate(ster(.35), (), f + .013, .010, "paint", BLACK)
    s.plate(ster(.27), (), f + .018, .010, "paint", GOUD)
    q.put(s, [(0, 0, 0)], R=rotz(PI))                     # one point away from him
    # two mallets in their clips, left and right
    for sx in (1, -1):
        x = sx * (r + .095)
        q.cyl((x, .30, .03), (x, -.22, .03), .016, "wood", "#c98d4f", 10, .013)
        q.ball((x, -.26, .03), .062, "fabric", "#d8242b" if sx > 0 else "#f2c21a", 16, 12)
        for y in (.12, -.08):
            q.box(min(x, sx * (r + .02)), max(x, sx * (r + .02)), y - .02, y + .02, -.005, .012, "gloss", BLACK, .004)
    p.put(q, [tuple(mid)], R=lean)
    return p


def tvpoot():
    """The stand of the television camera: three legs on wheels, a pillar with a wheel to turn. The head sits on it at 1.02 m."""
    p = Part()
    for i in range(3):
        t = PI / 2 + 2 * PI * i / 3
        c, d = math.cos(t), math.sin(t)
        p.pipe(curve([(c * .06, d * .06, .34), (c * .20, d * .20, .20), (c * .40, d * .40, .11)], 8), .034, "gloss", SNOWY, 10)
        p.cyl((c * .40 - d * .022, d * .40 + c * .022, .062), (c * .40 + d * .022, d * .40 - c * .022, .062), .062, "rubber", "#17181b", 18)
        p.cyl((c * .40 - d * .026, d * .40 + c * .026, .062), (c * .40 + d * .026, d * .40 - c * .026, .062), .028, "gloss", GOUD, 14)
    p.lathe([(0, .16), (.085, .16), (.085, .42), (.062, .46), (.062, .88), (.10, .92), (.10, .99), (0, .99)], "gloss", BLACK, 28, hard=40)
    for z in (.44, .90):
        p.lathe([(.055, z - .016), (.092, z - .014), (.100, z), (.092, z + .014), (.055, z + .016)], "gloss", GOUD, 28)
    return p


def tvcamera():
    """Its head, looking along +x, turning round the origin: a fat friendly camera with a hood, a red lamp that burns, a furry microphone and the star of the club."""
    p = Part()
    p.cyl((0, 0, -.03), (0, 0, .03), .07, "gloss", GOUD, 24)
    p.box(-.30, .20, -.125, .125, .03, .33, "gloss", BLACK, .045)
    p.box(-.26, .16, -.131, .131, .13, .23, "gloss", SNOWY, .012)
    p.box(-.36, -.29, -.09, .09, .10, .27, "rubber", "#17181b", .02)           # where one looks into it
    R = roty(PI / 2)
    q = Part()                                                                   # the lens
    q.lathe([(.088, 0), (.088, .10), (.104, .11), (.104, .20), (.130, .26), (.122, .26), (.096, .20), (0, .17)], "gloss", "#22252a", 32, hard=35)
    q.lathe([(.100, .117), (.108, .12), (.112, .135), (.108, .15), (.100, .153)], "gloss", GOUD, 32)
    q.lathe([(.0965, .1995), (.060, .232), (0, .242)], "gloss", "#27406e", 28)
    p.put(q, [(.19, 0, .18)], R=R)
    p.cyl((-.02, .06, .33), (-.02, .06, .385), .026, "glow", "#ff2413", 16)     # it is on
    p.ball((-.02, .06, .387), .026, "glow", "#ff2413", 14, 8)
    p.cyl((.06, -.06, .33), (.10, -.06, .43), .012, "gloss", CHROOM_, 8)
    m = Part()                                                                   # the microphone in its soft grey fur
    t = np.linspace(-PI / 2, PI / 2, 25)
    m.lathe(np.stack([np.cos(t) ** .7 * .062 + 1e-4, np.sin(t) * .15], 1), "fabric", "#8b9096", 24, hard=80)
    p.put(m, [(.16, -.06, .470)], R=R)
    rng = np.random.default_rng(5)
    for k in range(90):
        u, a = rng.uniform(-.93, .93), k * 2.399963
        w = (1 - u * u) ** .35 * .056
        p.ball((.16 + .145 * u, -.06 + w * math.cos(a), .470 + w * math.sin(a)), rng.uniform(.014, .021), "fabric", ("#8b9096", "#9da3a8", "#b4babf")[k % 3], 8, 6)
    for s in (1, -1):
        f = Part()
        upright(f, ster(.058), (), 0, .010, "gloss", GOUD)
        p.put(f, [(-.05, s * .131, .18)], R=rotz(PI) if s > 0 else np.eye(3))
    p.pipe(curve([(-.30, .10, .07), (-.42, .14, .02), (-.56, .15, .03)], 8), .013, "gloss", CHROOM_, 8)      # the handle
    p.pipe(np.array([(-.56, .15, .03), (-.64, .15, .035)]), .022, "rubber", "#17181b", 10)
    return p


CHROOM_ = "#e9edf0"


def vlagmast():
    """The tall flagpoles before the front (Tools/plek/stadion.py), with a star that is cut into the cloth instead of a blob of squares."""
    from mathutils import Vector
    from mathutils.geometry import delaunay_2d_cdt
    p = Part()
    p.lathe([(.34, 0), (.34, .3), (.12, .5), (0, .5)], "stone", "#a7abad", 20)
    p.cyl((0, 0, .4), (0, 0, 14.5), .085, "gloss", SNOWY, 12, r2=.05)
    p.ball((0, 0, 14.6), .15, "gloss", GOUD, 16, 10)
    w, h, n, m = 4.6, 2.8, 21, 12
    gold, dark = ster(.98, .5), ster(1.24, .53)
    P = [(w * i / n, h * j / m) for i in range(n + 1) for j in range(m + 1)]
    E = [(i * (m + 1) + j, i * (m + 1) + j + 1) for i in range(0, n + 1, 3) for j in range(m)]          # the seams of the stripes
    for s in (dark, gold):
        a = len(P)
        for q0, q1 in zip(s, np.roll(s, -1, 0)):
            P += [tuple(q0 + (q1 - q0) * t + (w / 2, h / 2)) for t in (0, 1 / 3, 2 / 3)]
        E += [(a + i, a + (i + 1) % 30) for i in range(30)]
    V, _, T, *_ = delaunay_2d_cdt([Vector(q) for q in P], E, [], 0, 1e-5)
    V, T = np.array([tuple(q) for q in V]), np.array([tuple(t) for t in T])

    def inside(s, q):
        q = q - (w / 2, h / 2)
        hit = False
        for a, b in zip(s, np.roll(s, -1, 0)):
            if (a[1] > q[1]) != (b[1] > q[1]) and q[0] < a[0] + (q[1] - a[1]) / (b[1] - a[1]) * (b[0] - a[0]):
                hit = not hit
        return hit
    mid = V[T].mean(1)
    col = [GOUD if inside(gold, q) else BLACK if inside(dark, q) or int(q[0] / w * 7) % 2 == 0 else SNOWY for q in mid]
    uv = np.stack([V[:, 0] / w, 1 - V[:, 1] / h], 1)
    pts = np.stack([.06 + V[:, 0], 0 * V[:, 0], 14.3 - h + V[:, 1]], 1)
    T = T[:, ::-1]
    p.add("doek", pts, T, np.broadcast_to(np.array([0, 1.0, 0]), (len(T), 3, 3)), uv[T], np.array([rgb(c) for c in col]))
    return p


def kassa():
    """The booth of Tools/plek/stadion.py with these footballs: the big one on its roof and five on the counter."""
    import stadion
    old, stadion.voetbal = stadion.voetbal, voetbal
    try:
        return stadion.kassa()
    finally:
        stadion.voetbal = old


ELDERS = ("VlagMast", "Kassa")                               # they take the place of SM_Plek<Name> (StadionBouw.py), so that everything the game knows about them stays true


def file_of(name):
    return ("SM_Plek" if name in ELDERS else "SM_Stadion") + name


MAKE = dict(Trom=grotetrom, TvPoot=tvpoot, TvCamera=tvcamera, Beker=beker, Tunnel=tunnel, Binnen=binnen, Keuze=keuzebord, HendelVoet=hendelvoet, Hendel=hendel, Halo=halo, Led10=lambda: ledlang(10.),
            Led11=lambda: ledlang(10.667), SjaalHek=sjaalhek, DraaiHek=draaihek, DraaiArm=draaiarm, DraaiBoog=poortboog, Bus=bus, Snack=snack, IJskraam=lambda: snack(True), LampBoog=lampboog,
            Sokkel=sokkel, Pop0=lambda: pop(0), Pop1=lambda: pop(1), Pop2=lambda: pop(2), Straal=straal, Kaart=kaart, Slinger=slinger, Gras=gras, VlagMast=vlagmast, Kassa=kassa)
import avond
import plein
import fans
MAKE.update(fans.MAKE)                                        # the supporters
MAKE.update(avond.MAKE)                                       # the things of the other evenings
MAKE.update(plein.MAKE)                                       # and of the square


def alle(parts, only=None):
    for name, make in MAKE.items():
        if only is None or name in only:
            parts[name] = make()


LOOSE = ("VlagMast", "Trom", "TvPoot", "TvCamera", "SjaalHek", "Halo", "Led10", "Led11", "Keuze", "Bus", "Pop0", "Pop2", "Straal", "Kaart", "Slinger", "Gras", "Beker", "Binnen", "Tunnel", "DraaiBoog") + tuple(avond.MAKE) + tuple(plein.MAKE) + tuple(fans.MAKE) + tuple(fans.PROEF)


def export(parts, loose=()):
    """As basis.export, but to Art/Stadion/Bouw/SM_Stadion<Name>.fbx. Unchanged parts keep their file."""
    if shell_check(parts, loose):
        raise SystemExit("SHELLS: faces turned inside out, no FBX written")
    ART.mkdir(parents=True, exist_ok=True)
    file = ART / "stats.json"
    stats = json.loads(file.read_text()) if file.exists() else {}
    for name in sorted(parts):
        p = parts[name].pack()
        ob = to_blender(p, file_of(name), basis.material)
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
        h = hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        old = stats.get(name, {}).get("digest")
        stats[name] = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        print("PART %-18s %8d tris  %s  %s" % (name, p.tris(), " ".join(sorted(p.mats)), stats[name]["box"]), flush=True)
        path = ART / (file_of(name) + ".fbx")
        if old != stats[name]["digest"] or not path.exists():
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
    file.write_text(json.dumps(stats, indent=1))


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    parts = Parts()
    if "--kijk" in args:                                     # pictures only: --kijk <folder> <Part:from:to[:lens]> ...
        i = args.index("--kijk")
        want = [a.split(":") for a in args[i + 2:]]
        MAKE.update(fans.PROEF)                              # only to look at
        alle(parts, {w[0] for w in want})
        obs = basis.export(parts, False, LOOSE)
        stage(-.02)
        bpy.context.scene.view_settings.exposure = -1.6
        for m in bpy.data.materials:                         # lamps for the pictures
            if m.name in ("lamp", "glow", "led", "keus") and m.use_nodes and m.node_tree.nodes.get("Principled BSDF"):
                b = m.node_tree.nodes["Principled BSDF"]
                b.inputs["Emission Color"].default_value = (1, .95, .85, 1)
                b.inputs["Emission Strength"].default_value = {"lamp": 6., "glow": 3.}.get(m.name, .6)
        for m in bpy.data.materials:                         # what is inside out is not there in the game: here it is bright pink
            out = m.use_nodes and next((n for n in m.node_tree.nodes if n.type == "OUTPUT_MATERIAL"), None)
            if out and out.inputs["Surface"].links:
                t, was = m.node_tree, out.inputs["Surface"].links[0].from_socket
                mix, geo, roze = t.nodes.new("ShaderNodeMixShader"), t.nodes.new("ShaderNodeNewGeometry"), t.nodes.new("ShaderNodeEmission")
                roze.inputs[0].default_value, roze.inputs[1].default_value = (1, 0, .6, 1), 6.
                t.links.new(geo.outputs["Backfacing"], mix.inputs[0]); t.links.new(was, mix.inputs[1]); t.links.new(roze.outputs[0], mix.inputs[2]); t.links.new(mix.outputs[0], out.inputs["Surface"])
        for j, w in enumerate(want):
            for n, o in obs.items():
                o.hide_render = n != w[0]
            v = [tuple(float(x) for x in s.split(",")) for s in w[1:3]]
            shoot(Path(args[i + 1]) / ("%s_%d.jpg" % (w[0], j)), v[0], v[1], float(w[3]) if len(w) > 3 else 35, (720, 450), 4)
    else:                                                    # names after -- make only those
        alle(parts, set(args) or None)
        export(parts, LOOSE)
