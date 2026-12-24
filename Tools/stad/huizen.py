"""What stands on top of a shop: storeys of 3.3 m in six kinds and six endings, all 7.8 m wide and 8.6 m deep, the front
in y 0. The wall (slot gevel) is white here: the game gives every house a colour of its own out of the palette of
M_StadGevel. Rooms behind the windows: slot kamer, one picture per window (StadArt.py)."""
from gereed import *
from winkels import HALF, BACK

ST = 3.3
STONE = "#efe8d8"


def kamer(p, x0, x1, z0, z1, y):
    # the whole part of the coordinates is the number of the window, so every one gets another room
    global nr
    nr = (nr + 7) % 28
    p.quad(((x0 + x1) / 2, y, (z0 + z1) / 2), RIGHT, UP, x1 - x0, z1 - z0, "kamer", (0, 0, 1, 1), rgb((1.0, 1.0, 1.0), nr / 28.))


nr = 0


def raam(p, x0, x1, z0, z1, frame=WHITE, bars=1, transom=.68, sill=STONE, y=-.16, lintel=None, arch=False):
    """A window in its hole: frame, bars, sill and lintel."""
    w = .07
    h = z1 - z0
    kamer(p, x0, x1, z0, z1, y)
    for a, b in ((x0, x0 + w), (x1 - w, x1)):
        p.box(a, b, y, y + .09, z0, z1, "paint", frame, .01)
    for a, b in ((z0, z0 + w), (z1 - w, z1)):
        p.box(x0, x1, y, y + .09, a, b, "paint", frame, .01)
    for k in range(1, bars + 1):
        x = x0 + (x1 - x0) * k / (bars + 1)
        p.box(x - .03, x + .03, y, y + .08, z0, z1, "paint", frame, .006)
    if transom:
        z = z0 + h * transom
        p.box(x0, x1, y, y + .085, z - .035, z + .035, "paint", frame, .006)
    if sill:
        p.box(x0 - .10, x1 + .10, y, .11, z0 - .11, z0, "stone", sill, .015)
    if lintel:
        p.box(x0 - .12, x1 + .12, -.1, .05, z1, z1 + .20, "stone", lintel, .012)
        p.box((x0 + x1) / 2 - .10, (x0 + x1) / 2 + .10, -.1, .085, z1 - .02, z1 + .26, "stone", lintel, .012)


def muur(p, holes, h=ST, z=0.0, front=0.0, thick=.34):
    upright(p, rect(-HALF, HALF, z, z + h), [rect(*q) if len(q) == 4 else q for q in holes], front, thick, "gevel", WHITE)


def romp(p, h=ST, z=0.0, windows=True):
    """Side walls and back wall with a few windows."""
    p.box(-HALF, HALF, BACK, -.36, z, z + h, "gevel", WHITE, 0)
    if windows:
        for x in (-2.0, 1.2):
            p.quad((x, BACK - .012, z + 1.75), -RIGHT, UP, 1.2, 1.5, "kamer", (0, 0, 1, 1), rgb((1.0, 1.0, 1.0), .5))
            for a, b, c, d in ((x - .68, x + .68, z + .92, z + 1.0), (x - .68, x - .60, z + .96, z + 2.54), (x + .60, x + .68, z + .96, z + 2.54), (x - .68, x + .68, z + 2.50, z + 2.58)):
                p.box(a, b, BACK - .05, BACK, c, d, "paint", WHITE, 0)


def luiken(p, x0, x1, z0, z1, col):
    for s, x in ((-1, x0), (1, x1)):
        a, b = sorted((x + s * .07, x + s * .52))
        p.box(a, b, .0, .05, z0, z1, "paint", col, .01)
        for u, v in ((z0 + .10, (z0 + z1) / 2 - .05), ((z0 + z1) / 2 + .05, z1 - .10)):
            p.box(a + .07, b - .07, .05, .065, u, v, "paint", tone(col, 1.25), .008)


def hek(p, x0, x1, y, z, h=.95, col="#262c31", step=.13, sides=0.0):
    """An iron railing, with its two short sides back to the wall."""
    p.box(x0, x1, y - .025, y + .025, z + h - .05, z + h, "paint", col, .01)
    p.box(x0, x1, y - .02, y + .02, z + .06, z + .10, "paint", col, 0)
    x = np.arange(x0, x1 + .01, step)
    p.boxes(np.column_stack([x - .011, x + .011, np.full(len(x), y - .011), np.full(len(x), y + .011), np.full(len(x), z + .06), np.full(len(x), z + h - .03)]), "paint", col, 0)
    if sides:
        for x in (x0, x1):
            p.box(x - .02, x + .02, y - sides, y, z + h - .05, z + h, "paint", col, .01)
            q = np.arange(y - sides, y, step)
            p.boxes(np.column_stack([np.full(len(q), x - .011), np.full(len(q), x + .011), q - .011, q + .011, np.full(len(q), z + .02), np.full(len(q), z + h - .03)]), "paint", col, 0)


def lijst(p, z, out=.12, h=.16, col=STONE):
    p.box(-HALF, HALF, -.1, out, z, z + h, "stone", col, .02)


# ------------------------------------------------------------------ storeys
def boven1(rng):
    """Three tall windows with flowers."""
    p = Part()
    ws = [(-3.05, -1.75), (-.65, .65), (1.75, 3.05)]
    muur(p, [(a, b, .72, 2.74) for a, b in ws])
    romp(p)
    for k, (a, b) in enumerate(ws):
        raam(p, a, b, .72, 2.74, lintel=STONE)
        bloembak(p, a, b, .10, .30, .60, .18, rng, "#3a5a40" if k % 2 else "#5a3d28", ("#ff4f6f", "#ffffff", "#ff9a3f") if k % 2 else ("#e83a5a", "#ffd23f", "#c56be0"), .9)
    lijst(p, 0, .09, .14)
    return p


def boven2(rng):
    """Two wide windows between shutters."""
    p = Part()
    ws = [(-2.60, -1.10), (1.10, 2.60)]
    muur(p, [(a, b, .80, 2.60) for a, b in ws])
    romp(p)
    for a, b in ws:
        raam(p, a, b, .80, 2.60, bars=2, transom=.5)
        luiken(p, a, b, .76, 2.62, "#2f7f6f")
    p.cyl((3.72, .06, 0), (3.72, .06, ST), .05, "paint", "#4c565e", 8)
    lijst(p, 0, .07, .10)
    ell(p, (0, .04, 1.75), (.36, .05, .36), STONE, "stone", 20, 8)
    ell(p, (0, .07, 1.75), (.22, .05, .22), "#5c9fd0", "gloss", 16, 8)
    return p


def boven3(rng):
    """French doors on a balcony full of plants, a window on both sides."""
    p = Part()
    muur(p, [(-3.2, -2.1, .80, 2.60), (-1.15, 1.15, .12, 2.60), (2.1, 3.2, .80, 2.60)])
    romp(p)
    for a, b in ((-3.2, -2.1), (2.1, 3.2)):
        raam(p, a, b, .80, 2.60, lintel=STONE)
    raam(p, -1.15, 1.15, .12, 2.60, bars=3, transom=.80, sill=None, lintel=STONE)
    p.box(-1.75, 1.75, -.05, 1.05, -.06, .10, "stone", STONE, .02)
    for x in (-1.45, 1.45):
        p.sweep([(x, .02, -.62), (x, .30, -.46), (x, .80, -.08)], rrect(-.06, .06, -.07, .07, .02, 1), "stone", STONE)
    hek(p, -1.70, 1.70, 1.0, .10, .92, sides=.98)
    bloembak(p, -1.6, 1.6, 1.03, 1.22, .68, .20, rng, "#7a4a2a", ("#ff5f8f", "#ffffff", "#ffb02e", "#e8362f"), 1.1)
    p.put(chair("#ffcf2e"), [(-1.2, .55, .10)], .3)
    groen(p, (1.05, .25, .30), (1.55, .75, 1.35), 120, rng, .20)
    p.lathe([(0, 0), (.16, 0), (.21, .34), (.18, .34), (0, .28)], "gloss", "#d8703a", 14, (1.30, .50, .10))
    return p


def boven4(rng):
    """A bay window that leans out over the street."""
    p = Part()
    muur(p, [(-3.3, -2.3, .80, 2.60), (-1.45, 1.45, .30, 2.80), (2.3, 3.3, .80, 2.60)])
    romp(p)
    for a, b in ((-3.3, -2.3), (2.3, 3.3)):
        raam(p, a, b, .80, 2.60, lintel=STONE)
    o = np.array([(-1.55, .0), (-1.55, .02), (-.95, .80), (.95, .80), (1.55, .02), (1.55, .0)])
    for z0, z1, g in ((-.02, .14, .10), (2.80, 3.0, .12), (3.0, 3.10, .04)):
        q = np.array([(x * (1 + g / 1.5), y + (g if y > .1 else 0)) for x, y in o])
        p.plate(q, (), z1, z1 - z0, "paint", WHITE)
    side = [((-1.52, .03), (-.95, .78)), ((-.95, .78), (.95, .78)), ((.95, .78), (1.52, .03))]
    for (x0, y0), (x1, y1) in side:
        a, b = np.array([x0, y0, 0]), np.array([x1, y1, 0])
        d = unit(b - a)
        n = np.array([-d[1], d[0], 0])
        n = n if n[1] > 0 else -n
        L = np.linalg.norm(b - a)
        m = (a + b) / 2
        p.quad(m + [0, 0, 1.78] - n * .05, d, UP, L, 1.90, "kamer", (0, 0, 1, 1), rgb((1.0, 1.0, 1.0), .25 + .1 * (x0 > 0)))
        R = np.stack([d, n, UP], 1)
        q = Part()
        q.box(-L / 2, L / 2, -.06, .03, .14, .84, "paint", WHITE, .01)
        q.box(-L / 2 + .12, L / 2 - .12, .03, .045, .28, .72, "paint", "#dfe7ea", .01)
        for x in np.linspace(-L / 2, L / 2, 5 if L > 1.5 else 3):
            q.box(x - .035, x + .035, -.05, .045, .84, 2.80, "paint", WHITE, .008)
        q.box(-L / 2, L / 2, -.05, .04, 2.18, 2.25, "paint", WHITE, .008)
        p.put(q, [m], R=R)
    p.lathe([(.0, -.55), (.18, -.50), (.55, -.25), (.85, -.02), (0, -.02)], "stone", STONE, 14, (0, .02, 0), turn=(0, PI))
    return p


def boven5(rng):
    """New: wide glass, slats of wood and a glass balcony."""
    p = Part()
    muur(p, [(-3.35, 1.55, .15, 2.85)])
    romp(p)
    raam(p, -3.35, -.90, .15, 2.85, "#2c3238", 1, None, None)
    raam(p, -.90, 1.55, .15, 2.85, "#2c3238", 1, None, None)
    p.boxes([[x, x + .07, .0, .07, .06, 3.02] for x in np.arange(1.78, 3.80, .135)], "wood", "#c89058", .008)
    p.box(-3.6, 1.75, -.05, 1.30, -.12, .06, "paint", "#e9ecee", .02)
    p.box(-3.6, 1.75, 1.27, 1.31, .12, 1.02, "darkglass", rgb("#5f98a6"), 0)
    for x in (-3.6, 1.75):
        p.box(x - .02, x + .02, .02, 1.30, .12, 1.02, "darkglass", rgb("#5f98a6"), 0)
    p.box(-3.65, 1.80, 1.25, 1.33, 1.02, 1.07, "steel", "#cfd6da", .01)
    bloembak(p, -3.5, -1.6, .90, 1.22, .06, .42, rng, "#33393f", ("#ffffff", "#ffd23f"), 1.0)
    groen(p, (-3.5, .85, .60), (-1.7, 1.25, 1.45), 130, rng, .19)
    p.put(parasol("#f2a83a", "#fff6e2", 1.0, 2.1), [(.55, .70, .06)])
    p.put(chair("#ffffff"), [(1.2, .7, .06)], PI)
    return p


def boven6(rng):
    """A row of narrow windows with coloured panes in between."""
    p = Part()
    xs = np.linspace(-3.35, 3.35, 6)
    muur(p, [(a + .10, b - .10, .55, 2.85) for a, b in zip(xs, xs[1:])])
    romp(p)
    for k, (a, b) in enumerate(zip(xs, xs[1:])):
        raam(p, a + .10, b - .10, 1.15, 2.85, "#f4f6f7", 0, .72, None)
        p.box(a + .12, b - .12, -.16, -.05, .55, 1.15, "gloss", ("#e8a21e", "#3f9fc8", "#d8573a", "#3f9f6a", "#e8a21e")[k], .01)
    lijst(p, 0, .10, .18)
    p.box(-HALF, HALF, -.05, .16, 2.95, 3.05, "stone", STONE, .015)
    return p


# ------------------------------------------------------------------ endings
def dakvlak(p, z0, z1, over=.18, mat="dakpan", col=WHITE, y0=None):
    """A saddle roof with its ridge from the street to the back."""
    a, b = (-.30 if y0 is None else y0), BACK - .15
    for s in (-1, 1):
        n = unit([s * (z1 - z0), 0, HALF + .15])
        A = np.array([(s * (HALF + .15), a, z0 - .05), (0, a, z1), (0, b, z1), (s * (HALF + .15), b, z0 - .05)])
        B = A - n * .14
        P = np.vstack([A, B])
        T = [(0, 1, 2), (0, 2, 3), (4, 6, 5), (4, 7, 6), (0, 4, 5), (0, 5, 1), (1, 5, 6), (1, 6, 2), (2, 6, 7), (2, 7, 3), (3, 7, 4), (3, 4, 0)]
        q = P[np.array(T[0])]
        if np.cross(q[1] - q[0], q[2] - q[0]) @ n < 0:
            T = [t[::-1] for t in T]
        p.add(mat, P, T, None, None, rgb(col))
    p.cyl((0, a, z1), (0, b, z1), .12, mat, col, 8)
    # the wall at the back under the slopes
    upright(p, np.array([(-HALF, 0.0), (HALF, 0.0), (HALF, z0), (0, z1 - .12), (-HALF, z0)]), (), BACK + .2, .2, "gevel", WHITE)
    # and both side walls up to the tiles: a house at the end of a row showed a dark slit there
    for s in (-1, 1):
        p.box(*sorted((s * HALF, s * (HALF - .2))), BACK, -.36, 0, z0 - .02, "gevel", WHITE, 0)


def schoorsteen(p, x, y, z0, z1):
    p.box(x - .35, x + .35, y - .35, y + .35, z0, z1, "gevel", WHITE, 0)
    p.box(x - .42, x + .42, y - .42, y + .42, z1, z1 + .14, "stone", STONE, .02)
    for s in (-1, 1):
        p.cyl((x + s * .15, y, z1 + .14), (x + s * .15, y, z1 + .50), .10, "paint", "#b5552f", 10)


def gevelrand(p, line, w=.17, out=.08, col=STONE):
    """The stone edge along the outline of a gable."""
    q = np.array([(x, out - .13, z) for x, z in line])
    p.sweep(q, rrect(-w / 2 - .02, w / 2 + .02, -w * .5, w * .55, .03, 1), "stone", col, up=(0, 1, 0), hard=20)


def hijsbalk(p, z):
    p.box(-.09, .09, -.2, 1.05, z, z + .18, "wood", "#5a3a22", .015)
    p.cyl((0, .88, z), (0, .88, z - .28), .012, "steel", "#8c949a", 5)
    p.pipe(curve([(0, .88, z - .28), (.07, .88, z - .36), (.0, .88, z - .44), (-.06, .88, z - .38)], 8), .015, "steel", "#8c949a", 5)


def zolder(p, z0, z1, x=.55):
    raam(p, -x, x, z0, z1, bars=1, transom=.5, lintel=None)


def top1(rng):
    """A stepped gable."""
    p = Part()
    st = [(3.9, 0), (3.9, 1.15), (3.15, 1.15), (3.15, 1.95), (2.40, 1.95), (2.40, 2.75), (1.65, 2.75), (1.65, 3.55), (.95, 3.55), (.95, 4.35)]
    o = np.array([(-x, z) for x, z in st] + [(x, z) for x, z in st[::-1]])
    upright(p, o, (rect(-.62, .62, 1.0, 2.3), rect(-2.55, -1.75, .55, 1.45), rect(1.75, 2.55, .55, 1.45)), 0, .34, "gevel", WHITE)
    raam(p, -.62, .62, 1.0, 2.3)
    raam(p, -2.55, -1.75, .55, 1.45, bars=0, transom=.5)
    raam(p, 1.75, 2.55, .55, 1.45, bars=0, transom=.5)
    steps_ = [(3.9, 3.05, 1.15), (3.15, 2.30, 1.95), (2.40, 1.55, 2.75), (1.65, .85, 3.55)]
    for a, b, z in steps_:
        for s in (-1, 1):
            u, v = sorted((s * a, s * b))
            p.box(u - .05, v + .05, -.38, .07, z, z + .13, "stone", STONE, .015)
    p.box(-1.05, 1.05, -.38, .07, 4.35, 4.50, "stone", STONE, .02)
    p.ball((0, -.17, 4.72), .20, "gloss", GOLD, 14, 8)
    hijsbalk(p, 2.62)
    lijst(p, 0, .10, .14)
    dakvlak(p, .6, 3.9, y0=-.32)
    schoorsteen(p, 2.2, -5.5, .5, 3.3)
    return p


def krul(pts, n=26):
    q = curve([(x, z, 0) for x, z in pts], n)
    return [(a, b) for a, b, _ in q]


def top2(rng):
    """A bell gable: two sweeps up to a round head."""
    p = Part()
    half = krul([(3.9, .0), (3.86, .42), (3.30, .80), (2.35, 1.22), (1.85, 2.0), (1.72, 2.85)], 26)
    head = [(1.72, 2.95)] + [(1.45 * math.cos(a), 3.05 + .95 * math.sin(a)) for a in np.linspace(0, PI / 2, 10)]
    r = half + head
    o = np.array([(-x, z) for x, z in r] + [(x, z) for x, z in r[::-1][1:]])
    upright(p, o, (rect(-.62, .62, 1.05, 2.45),), 0, .34, "gevel", WHITE)
    raam(p, -.62, .62, 1.05, 2.45)
    gevelrand(p, [(-x, z) for x, z in r] + [(x, z) for x, z in r[::-1][1:]])
    for s in (-1, 1):
        ell(p, (s * 3.55, .02, .30), (.32, .12, .32), STONE, "stone", 16, 8)
        ell(p, (s * 1.35, .03, 1.75), (.26, .06, .40), STONE, "stone", 12, 8, roty(s * .3))
    p.lathe([(0, 0), (.16, 0), (.10, .10), (.20, .34), (.12, .52), (0, .60)], "stone", STONE, 14, (0, -.15, 4.02))
    hijsbalk(p, 2.72)
    lijst(p, 0, .10, .14)
    dakvlak(p, .25, 3.35, y0=-.32)
    schoorsteen(p, -2.0, -5.0, .5, 3.1)
    return p


def top3(rng):
    """A straight cornice and a roof terrace behind it."""
    p = Part()
    muur(p, [], .55)
    lijst(p, 0, .10, .14)
    p.boxes([[x, x + .16, .0, .22, .30, .58] for x in np.arange(-3.78, 3.7, .40)], "paint", STONE, .012)
    p.box(-HALF - .02, HALF + .02, -.4, .34, .58, .74, "paint", STONE, .03)
    p.box(-HALF - .02, HALF + .02, -.4, .44, .74, .86, "paint", STONE, .03)
    p.box(-HALF, HALF, BACK, -.40, 0, .30, "gevel", WHITE, 0)
    p.box(-HALF + .15, HALF - .15, BACK + .15, -.40, .30, .34, "teak", WHITE, 0)
    hek(p, -3.7, 3.7, -.55, .34, 1.0)
    p.put(parasol("#e8452e", "#fff6e2", 1.5, 2.45), [(-1.6, -2.4, .34)])
    p.put(table(.45), [(-1.6, -2.4, .34)])
    for a in (0, PI * .66, PI * 1.33):
        p.put(chair("#36a6c8"), [(-1.6 + .75 * math.cos(a), -2.4 + .75 * math.sin(a), .34)], a + PI)
    bloembak(p, 1.0, 3.5, -1.2, -.80, .34, .45, rng, "#6b4a30", ("#ff5f8f", "#ffffff", "#ffd23f", "#8a5be0"))
    groen(p, (1.2, -4.4, .5), (3.2, -2.9, 1.9), 260, rng, .24)
    p.box(1.1, 3.3, -4.5, -2.8, .34, .80, "wood", "#a87848", .03)
    garland(p, (-3.6, -.55, 2.6), (3.6, -4.8, 2.7), .5, .5, ("#ffdca0", "#ffb0d0", "#a8ecff"), .05)
    for x, y in ((-3.6, -.55), (3.6, -4.8)):
        p.cyl((x, y, .3), (x, y, 2.7), .03, "paint", "#262c31", 7)
    p.box(-3.4, -1.2, -7.6, -5.6, .34, 2.6, "gevel", WHITE, 0)
    p.box(-3.5, -1.1, -7.7, -5.5, 2.6, 2.72, "stone", STONE, .02)
    return p


def top4(rng):
    """A neck gable: a narrow tall middle with a crown between two curls."""
    p = Part()
    r = [(3.9, 0), (3.9, .55), (1.70, .55), (1.70, 3.35)]
    o = np.array([(-x, z) for x, z in r] + [(x, z) for x, z in r[::-1]])
    upright(p, o, (rect(-.62, .62, 1.0, 2.5),), 0, .34, "gevel", WHITE)
    raam(p, -.62, .62, 1.0, 2.5)
    for s in (-1, 1):
        c = krul([(3.75, .55), (3.62, .95), (2.75, 1.15), (2.15, 1.75), (1.95, 2.45), (1.72, 2.75)], 20)
        q = np.array([(s * x, z) for x, z in c] + [(s * 1.70, .55)])
        upright(p, q, (), .06, .28, "stone", STONE)
        ell(p, (s * 3.28, .10, .86), (.28, .10, .28), STONE, "stone", 16, 8)
        p.box(s * 3.9, s * 1.70, -.36, .08, .55, .66, "stone", STONE, .015)
        p.box(s * 1.72, s * 1.48, -.2, .07, .66, 3.25, "stone", STONE, .015)
    p.box(-1.95, 1.95, -.38, .20, 3.35, 3.52, "stone", STONE, .03)
    tri = np.array([(-1.90, 3.52), (1.90, 3.52), (0, 4.45)])
    upright(p, tri, (), .10, .44, "stone", STONE)
    ell(p, (0, .10, 3.86), (.26, .06, .26), "#3f86c8", "gloss", 16, 8)
    hijsbalk(p, 2.72)
    lijst(p, 0, .10, .14)
    dakvlak(p, .3, 3.2, y0=-.32, col=WHITE)
    schoorsteen(p, 2.1, -5.2, .4, 3.0)
    return p


def top5(rng):
    """A steep roof with dormers and a flat top."""
    p = Part()
    muur(p, [], .40)
    p.box(-HALF, HALF, BACK, -.36, 0, .40, "gevel", WHITE, 0)
    p.box(-HALF - .02, HALF + .02, -.5, .34, .34, .50, "paint", STONE, .03)
    z0, z1, d = .5, 3.0, .95
    a = np.array([(-HALF, .06), (HALF, .06), (HALF, BACK), (-HALF, BACK)])
    b = np.array([(-HALF + .10, -d), (HALF - .10, -d), (HALF - .10, BACK + d), (-HALF + .10, BACK + d)])
    A, B = np.column_stack([a, np.full(4, z0)]), np.column_stack([b, np.full(4, z1)])
    c = np.array([0, BACK / 2, 1.5])
    for k in range(4):
        q = np.array([A[k], A[(k + 1) % 4], B[(k + 1) % 4], B[k]])
        n = np.cross(q[1] - q[0], q[2] - q[0])
        T = [(0, 1, 2), (0, 2, 3)]
        if n @ (q.mean(0) - c) < 0:
            T = [t[::-1] for t in T]
        p.add("dakpan", q, T, None, None, rgb(WHITE))
    p.box(-HALF + .05, HALF - .05, BACK + d - .05, -d + .05, z1 - .05, z1 + .12, "stone", STONE, .03)
    for x in (-2.1, 2.1):
        raam(p, x - .52, x + .52, .92, 2.25, y=-.06, sill=STONE)
        for s in (-1, 1):
            p.box(x + s * .52, x + s * .66, -1.0, .06, .70, 2.36, "paint", WHITE, .012)
        q = np.array([(x - .86, 2.34), (x + .86, 2.34), (x, 2.90)])
        upright(p, q, (), .12, 1.2, "paint", WHITE)
        for s in (-1, 1):
            n = unit([s * .56, 0, .86])
            Q = np.array([(x + s * .92, .16, 2.32), (x, .16, 2.93), (x, -1.1, 2.93), (x + s * .92, -1.1, 2.32)]) + n * .02
            T = [(0, 1, 2), (0, 2, 3)]
            if np.cross(Q[1] - Q[0], Q[2] - Q[0]) @ n < 0:
                T = [t[::-1] for t in T]
            p.add("dakpan", Q, T, None, None, rgb(WHITE))
    raam(p, -.45, .45, 1.05, 2.05, y=-.30, sill=None)
    p.box(-.62, .62, -1.0, -.18, .95, 1.05, "paint", WHITE, .01)
    p.box(-.62, .62, -1.0, -.18, 2.05, 2.18, "paint", WHITE, .01)
    schoorsteen(p, -2.6, -4.6, 2.8, 4.1)
    hek(p, -3.2, 3.2, -1.05, 3.12, .5, "#262c31", .16)
    return p


def top6(rng):
    """A flat green roof with solar panels and a water tank on legs."""
    p = Part()
    muur(p, [], .75)
    p.box(-HALF, HALF, BACK, -.34, 0, .42, "gevel", WHITE, 0)
    for s in (-1, 1):
        p.box(s * HALF, s * (HALF - .25), BACK, -.1, .42, .75, "gevel", WHITE, 0)
    p.box(-HALF, HALF, BACK, BACK + .25, .42, .75, "gevel", WHITE, 0)
    p.box(-HALF, HALF, -.36, .06, .75, .84, "steel", "#dfe5e8", .015)
    p.box(-HALF + .25, HALF - .25, BACK + .25, -.34, .42, .52, "turf", "#8fc46a", 0)
    bloesem(p, (-3.4, -7.8, .55), (3.4, -.7, .62), 160, rng, ("#ff7fa8", "#ffe14a", "#ffffff", "#b78af0"), 1.6)
    for y in (-2.2, -3.9):
        for x in (-2.4, -.9):
            q = Part()
            q.box(-.72, .72, -.62, .62, 0, .05, "darkglass", rgb("#1f3f7a"), .008)
            q.boxes([[u - .008, u + .008, -.62, .62, .05, .056] for u in (-.36, 0, .36)] + [[-.72, .72, v - .008, v + .008, .05, .056] for v in (-.2, .2)], "steel", "#c9d4dc", 0)
            p.put(q, [(x, y, .95)], R=rotx(-.45))
            p.box(x - .6, x + .6, y - .45, y - .40, .5, 1.12, "steel", "#8c949a", 0)
    c = np.array([2.1, -5.4])
    for a in range(4):
        b = a * PI / 2 + PI / 4
        p.cyl((c[0] + .85 * math.cos(b), c[1] + .85 * math.sin(b), .5), (c[0] + .70 * math.cos(b), c[1] + .70 * math.sin(b), 2.2), .06, "paint", "#5a4636", 7)
    p.lathe([(0, 2.2), (1.0, 2.2), (1.0, 3.9), (1.08, 3.9), (.0, 4.65)], "wood", "#a8703f", 20, (c[0], c[1], 0))
    for z in (2.5, 3.0, 3.5):
        p.lathe([(1.0, z), (1.025, z), (1.025, z + .06), (1.0, z + .06)], "steel", "#4c565e", 20, (c[0], c[1], 0))
    return p


def hoek(rng):
    """The corner of a row: a stone post with a flower ball on it."""
    p = Part()
    p.box(-.62, .62, -.62, .62, 0, .5, "stone", "#a9a39a", .03)
    p.box(-.55, .55, -.55, .55, .5, 4.55, "stone", STONE, .03)
    for z in (1.0, 3.9):
        p.box(-.60, .60, -.60, .60, z, z + .12, "stone", "#fffaf0", .02)
    p.box(-.70, .70, -.70, .70, 4.55, 4.78, "stone", "#fffaf0", .03)
    p.lathe([(0, 0), (.30, 0), (.50, .42), (.44, .42), (0, .34)], "stone", "#d9d2c4", 18, (0, 0, 4.78))
    groen(p, (-.55, -.55, 5.05), (.55, .55, 6.0), 420, rng, .20)
    bloesem(p, (-.45, -.45, 5.4), (.45, .60, 6.0), 60, rng, ("#ff5f8f", "#ffffff", "#ffd23f"), 1.5)
    for s in (-1, 1):
        for q in ((s * .56, 0), (0, s * .56)):
            p.lathe([(0, 0), (.09, .02), (.11, .22), (.05, .34), (0, .36)], "glow", rgb("#ffe0a6"), 10, (q[0] * 1.18, q[1] * 1.18, 2.7))
            p.box(q[0] * 1.18 - .05, q[0] * 1.18 + .05, q[1] * 1.18 - .05, q[1] * 1.18 + .05, 2.62, 2.72, "paint", "#22282d", .01)
    return p


def ingang(rng):
    """The way into a tower: a deep canopy with lights, two glass doors and trees in tubs."""
    p = Part()
    p.box(-HALF, HALF, BACK, -1.3, 0, 4.7, "gevel", WHITE, 0)
    for s in (-1, 1):
        p.box(s * HALF, s * 3.1, -1.3, .02, 0, 4.7, "stone", STONE, .03)
        p.box(s * 3.12, s * 3.06, -1.0, -.1, .3, 3.9, "glow", rgb("#ffdca0"), 0)
        p.put(tub(.95, .85), [(s * 3.5, .85, 0)])
        p.cyl((s * 3.5, .85, .7), (s * 3.5, .85, 1.7), .05, "bark", "#8a6a4a", 8)
        groen(p, (s * 3.5 - .5, .35, 1.5), (s * 3.5 + .5, 1.35, 2.7), 420, rng, .2)
    p.box(-3.1, 3.1, -1.3, 1.6, 3.9, 4.25, "gloss", "#2c3a4a", .03)
    p.box(-HALF, HALF, -1.3, .04, 4.25, 4.7, "stone", STONE, .03)
    p.box(-3.1, 3.1, 1.58, 1.63, 3.98, 4.04, "lamp", rgb("#ffe6b8"), 0)
    for x in np.linspace(-2.6, 2.6, 6):
        for y in (-.6, .4, 1.2):
            p.cyl((x, y, 3.885), (x, y, 3.90), .07, "glow", rgb("#fff0d0"), 10)
    kamer(p, -3.1, 3.1, .06, 3.9, -1.26)
    for x in (-3.05, -1.55, 0, 1.55, 3.05):
        p.box(x - .04, x + .04, -1.28, -1.16, 0, 3.9, "steel", "#dfe5e8", .008)
    p.box(-3.1, 3.1, -1.28, -1.17, 2.55, 2.64, "steel", "#dfe5e8", .008)
    for x in (-.12, .12):
        p.cyl((x, -1.08, .9), (x, -1.08, 1.6), .02, "gloss", GOLD, 8)
    p.box(-1.7, 1.7, -1.2, .9, 0, .03, "fabric", "#a8242b", .01)
    p.box(-HALF, HALF, -1.3, .02, 0, .02, "stone", "#c9c2b6", 0)
    return p


def poort(rng):
    """A closed piece: a green wall with a big painting's frame of light."""
    p = Part()
    p.box(-HALF, HALF, BACK, -.05, 0, 4.7, "gevel", WHITE, 0)
    p.box(-HALF, HALF, -.05, .10, 4.45, 4.7, "stone", STONE, .03)
    p.box(-HALF, HALF, -.05, .06, 0, .35, "stone", "#a9a39a", .02)
    groen(p, (-3.4, -.05, .5), (3.4, .22, 4.2), 900, rng, .30)
    bloesem(p, (-3.2, .1, .8), (3.2, .30, 4.0), 90, rng, ("#ffffff", "#ff9ad0", "#ffd23f"), 1.8)
    return p


def alle(parts):
    global nr
    for k, f in enumerate((boven1, boven2, boven3, boven4, boven5, boven6)):
        nr = k * 5
        parts["Boven%d" % (k + 1)] = f(np.random.default_rng(100 + k))
    for k, f in enumerate((top1, top2, top3, top4, top5, top6)):
        nr = k * 3 + 1
        parts["Top%d" % (k + 1)] = f(np.random.default_rng(120 + k))
    parts["Hoek"], parts["Ingang"], parts["Groenwand"] = hoek(np.random.default_rng(5)), ingang(np.random.default_rng(6)), poort(np.random.default_rng(8))
