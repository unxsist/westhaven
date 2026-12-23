"""What stood on the island as a bare box or cylinder and is seen every day: the posts of the jetties, a small lantern, flags in the
wind, piles of painted tyres and two arches of air to drive under. z 0 of a post is the deck it stands beside."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *

TAR, OAK, ROPE = "#4a3524", "#a8794c", "#e6d3a4"


def touw(p, r, z, n=3, col=ROPE):
    """A rope laid round a post."""
    a = np.linspace(0, 2 * PI * n, 22 * n + 1)
    p.pipe(np.column_stack([(r + .022) * np.cos(a), (r + .022) * np.sin(a), z + .052 * a / (2 * PI)]), .027, "fabric", col, 6)


def lantaarn(p, z, s=1.0, x=0.0, y=0.0):
    """An old ship's lantern: a foot, a glass that glows, four bars, a hat with a ring."""
    at = (x, y, z)
    dark = "#2b3a45"
    p.lathe([(0, 0), (.13 * s, 0), (.13 * s, .035 * s), (.10 * s, .05 * s), (0, .05 * s)], "paint", dark, 16, at, hard=30)
    p.lathe([(0, .05 * s), (.085 * s, .05 * s), (.105 * s, .16 * s), (.085 * s, .27 * s), (0, .27 * s)], "glow", rgb("#ffdf9f"), 14, at)
    for k in range(4):
        a = PI / 4 + k * PI / 2
        c, d = math.cos(a), math.sin(a)
        p.pipe([(x + .10 * s * c, y + .10 * s * d, z + .04 * s), (x + .118 * s * c, y + .118 * s * d, z + .16 * s), (x + .10 * s * c, y + .10 * s * d, z + .28 * s)], .009 * s, "paint", dark, 5)
    p.lathe([(0, .27 * s), (.135 * s, .27 * s), (.14 * s, .29 * s), (.05 * s, .37 * s), (.035 * s, .41 * s), (0, .42 * s)], "paint", dark, 16, at, hard=30)
    b = np.linspace(0, 2 * PI, 13)
    p.pipe(np.column_stack([x + .045 * s * np.cos(b), np.full(13, y), z + .45 * s + .045 * s * np.sin(b)]), .008 * s, "steel", GOLD, 5)


def meerpaal(kind):
    """A post beside a jetty: tarred below, oak above, a white rim, a round head and a rope."""
    p = Part()
    r = .26
    p.lathe([(0, -4.0), (r * 1.04, -4.0), (r * 1.04, -.25), (r, -.22), (r, .62)], "wood", TAR, 18, hard=40)
    p.lathe([(r + .004, -.20), (r + .012, -.18), (r + .012, .60), (r + .004, .62)], "wood", OAK, 18, hard=40)
    p.lathe([(r + .012, .60), (r + .045, .61), (r + .045, .72), (r + .012, .73)], "paint", WHITE, 18, hard=40)
    p.lathe([(r + .012, .73), (r - .005, .84), (r * .72, .93), (r * .35, .975), (0, .985)], "wood", tone(OAK, 1.1), 18, hard=60)
    touw(p, r + .012, .18)
    if kind == 1:
        # the end of the rope hangs down in a loop
        p.pipe(curve([(r + .03, .06, .30), (r + .10, .10, .05), (r + .06, .02, -.25), (r + .02, -.08, .02), (r + .03, -.10, .24)], 16), .025, "fabric", ROPE, 6)
    if kind == 2:
        lantaarn(p, .97, 1.55)
    if kind == 3:
        # a ring for who falls in, towards the walk
        a = np.linspace(0, 2 * PI, 33)
        for k in range(8):
            b = np.linspace(a[k * 4], a[k * 4 + 4], 7)
            p.pipe(np.column_stack([.27 * np.cos(b), np.full(7, r + .085), .40 + .27 * np.sin(b)]), .07, "gloss", RED if k % 2 else WHITE, 10)
        p.box(-.03, .03, r - .02, r + .10, .64, .69, "wood", OAK, .01)
    return p


def lampje():
    """A lantern on a post of 1.25 m: along the planks to the cave."""
    p = Part()
    p.lathe([(0, -.2), (.075, -.2), (.065, 1.20), (.085, 1.22), (.085, 1.26), (0, 1.26)], "wood", OAK, 12, hard=40)
    p.pipe([(-.01, 0, 1.02), (.15, 0, 1.10)], .016, "paint", "#2b3a45", 6)
    touw(p, .068, .82, 2)
    lantaarn(p, 1.26, 1.1)
    return p


def vlag(c0, c1, seed):
    """A flag of 2.3 x 1.3 m in the wind on a pole of 6 m."""
    p = Part()
    p.lathe([(0, 0), (.16, 0), (.16, .08), (.075, .12), (.055, 5.95), (0, 5.95)], "paint", WHITE, 12, hard=40)
    p.ball((0, 0, 6.02), .11, "gloss", GOLD, 14, 8)
    n, m = 22, 7
    s, t = np.linspace(0, 1, n), np.linspace(0, 1, m)
    for side in (1, -1):
        rows = []
        for v in t:
            x = .06 + 2.25 * s
            y = .26 * np.sin(s * 7.2 + v * 1.1 + seed) * s ** .75 + side * .006
            z = 5.72 - 1.30 * v - .22 * s ** 1.6 - .05 * np.sin(s * 7.2 + seed) * s
            rows.append(np.column_stack([x, y, z]))
        R = np.array(rows)
        for a, b, c in ((0, 2, c0), (2, 4, c1), (4, 6, c0)):
            p.sheet([[tuple(q) for q in R[i]] for i in range(a, b + 1)], "fabric", c, flip=side < 0)
    return p


def banden(seed):
    """Three piles of tyres in bright colours, four high."""
    p, rng = Part(), np.random.default_rng(60 + seed)
    cols = [RED, YELLOW, "#3f8fd0", "#5fbf6a", "#ffffff", "#ff8a3d"]
    n = seed
    prof = [(.30, .02), (.36, .0), (.50, .0), (.545, .04), (.55, .11), (.545, .18), (.50, .22), (.36, .22), (.30, .20), (.27, .11), (.30, .02)]
    for x, y, h in ((-.60, -.30, 4), (.55, -.34, 3), (.0, .68, 4)):
        for k in range(h):
            dx, dy = rng.normal(0, .025, 2)
            p.lathe(prof, "rubber", cols[n % 6] if k % 2 == 0 else "#2a2d31", 22, (x + dx, y + dy, k * .225), hard=35)
            n += 1
    return p


def boog(text, wide, high, c0, c1, plate):
    """An arch of air: a fat tube in stripes, feet with sand bags, letters on a plate between the legs, a star on top. `wide` between the legs."""
    p = Part()
    r, X = .85, wide / 2 + .85
    pts = [(-X, 0, z) for z in np.linspace(0, high - 2.6, 8)]
    pts += [(-X + 2.6 * (1 - math.cos(a)), 0, high - 2.6 + 2.6 * math.sin(a)) for a in np.linspace(.12, PI / 2, 9)]
    pts += [(x, 0, high) for x in np.linspace(-X + 2.6, X - 2.6, 13)[1:-1]]
    pts += [(X - 2.6 * (1 - math.cos(a)), 0, high - 2.6 + 2.6 * math.sin(a)) for a in np.linspace(PI / 2, .12, 9)]
    pts += [(X, 0, z) for z in np.linspace(high - 2.6, 0, 8)]
    P = np.array(pts, float)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
    n = int(L[-1] / 1.05)
    s = np.linspace(0, L[-1], n * 6 + 1)
    Q = np.column_stack([np.interp(s, L, P[:, k]) for k in range(3)])
    T = unit(np.gradient(Q, axis=0))
    a = np.linspace(0, 2 * PI, 25)
    for k in range(n):
        rows = []
        for j in range(7):
            i = k * 6 + j
            f = r * (.90 + .10 * math.sin(PI * j / 6) ** .5)                 # every stripe is a roll of its own
            side = np.cross(T[i], [0, 1.0, 0])
            rows.append([tuple(Q[i] + f * (math.cos(b) * side + math.sin(b) * np.array([0, 1.0, 0]))) for b in a])
        p.sheet(rows, "gloss", c0 if k % 2 else c1)
    for x in (-X, X):
        for y in (-1.0, 1.0):
            ell(p, (x, y * 1.05, .20), (.62, .34, .22), "#3f8fd0", "fabric", 14, 8)
        p.lathe([(0, 0), (1.0, 0), (1.02, .22), (.80, .30), (0, .30)], "gloss", plate, 28, (x, 0, 0), hard=30)
    w = wide * .5 - .35
    for y, sgn in ((r + .10, 1), (-r - .10, -1)):
        q = Part()
        q.plate(rrect(-w, w, -.95, .95, .5, 6), (), 0, .16, "gloss", plate, None, WHITE)
        R = STAND if sgn > 0 else np.array([[-1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]])
        p.put(q, [(0, y, high)], R=R)
        words(p, text, 0, y + sgn * .012, high, 1.95, WHITE, .10, "glowpaint", .75, w * 1.8, UP, RIGHT * sgn)
    t = np.arange(10) * PI / 5 + PI / 2
    for sgn in (1, -1):
        q = Part()
        q.plate(np.column_stack([np.where(np.arange(10) % 2, .52, 1.2) * np.cos(t), np.where(np.arange(10) % 2, .52, 1.2) * np.sin(t)]), (), 0, .16, "gloss", "#ffc62e")
        R = STAND if sgn > 0 else np.array([[-1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]])
        p.put(q, [(0, sgn * .16, high + 1.75)], R=R)
    return p


def alle(parts):
    for k in (1, 2, 3):
        parts["Meerpaal%d" % k] = meerpaal(k)
    parts["Lantaarntje"] = lampje()
    for k, (a, b) in enumerate(((RED, WHITE), ("#3f8fd0", YELLOW), (YELLOW, "#ff8a3d"), ("#5fbf6a", WHITE))):
        parts["Vlag%d" % k] = vlag(a, b, k * 1.7)
    for k in range(3):
        parts["Banden%d" % k] = banden(k)
    parts["BoogSprong"] = boog("MEGASPRONG", 19.6, 8.6, "#3f6fe0", "#ffd23f", "#e8362f")
    parts["BoogBoem"] = boog("BOEM!", 13.0, 8.4, "#e8362f", "#fff6e2", "#3f6fe0")


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        for k, n in enumerate(("Meerpaal1", "Meerpaal2", "Meerpaal3", "Lantaarntje", "Banden0", "Vlag0", "Vlag1")):
            ob = to_blender(ps[n].pack(), n, material)
            ob.location = (k * 1.9 - (0 if k < 4 else -.6), 0, 0)
        for k, n in enumerate(("BoogSprong", "BoogBoem")):
            ob = to_blender(ps[n].pack(), n, material)
            ob.location = (60 + k * 26, 0, 0)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "vrolijk1.jpg", (5, 9, 1.9), (5, 0, 1.4), 24, (1100, 560), 16)
        shoot(out / "vrolijk2.jpg", (72, 34, 3), (72, 0, 4.6), 28, (1100, 420), 16)
