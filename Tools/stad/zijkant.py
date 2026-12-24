"""What hangs on the side walls of the houses, piece by piece: y 0 is the wall, y points into the street, x runs along the wall, z 0 is the
floor of the storey (3.3 m high). Every piece is at most 2.3 m wide, so that they fit wherever a neighbour leaves a bit of wall free
(IslandCityWalls.cpp puts them there). Zij1..Zij10 on a storey, Laag1..Laag5 on the ground, Reclame painted on the plaster: Verf1..Verf8."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
import huizen
from huizen import hek, luiken, STONE
from woningen import klimroos, lampje, kat
from beelden import fiets
from achter import achterdeur, pijp, pot, kleren

HALF = 1.15
BLUES = "#3f8fd0"
LEAVES = ("#2f6b2a", "#4a8a34", "#6aa845")


def venster(p, x0, x1, z0, z1, frame=WHITE, bars=1):
    """As in achter.py, with posts that end under the lintel: two faces in one plane flicker."""
    huizen.kamer(p, x0, x1, z0, z1, .02)
    w = .09
    for a, b in ((x0 - w, x0 + .02), (x1 - .02, x1 + w)):
        p.box(a, b, 0, .085, z0 - .02, z1 - .02, "paint", frame, .01)
    p.box(x0 - w - .02, x1 + w + .02, 0, .10, z1 - .02, z1 + w, "paint", frame, .01)
    p.box(x0 - w - .06, x1 + w + .06, 0, .17, z0 - .11, z0, "stone", STONE, .012)
    for k in range(1, bars + 1):
        x = x0 + (x1 - x0) * k / (bars + 1)
        p.box(x - .03, x + .03, .01, .07, z0, z1, "paint", frame, .006)
    p.box(x0, x1, .01, .075, z0 + (z1 - z0) * .66 - .03, z0 + (z1 - z0) * .66 + .03, "paint", frame, .006)


def bij(p, x, y, z, r, h, rng, cols):
    """A pot with flowers that stands there."""
    q = Part()
    pot(q, 0, 0, r, h, rng, cols)
    p.put(q, [(x, y, z)])


def klimop(p, high, rng):
    """Ivy: many small tufts in a wandering edge, so that no hole and no straight side shows."""
    nz = max(3, int(high / .42))
    for j in range(nz + 1):
        z = high * j / nz
        for i in range(6):
            x = -1.0 + .40 * i + rng.uniform(-.09, .09)
            if i in (0, 5) and rng.random() < .30:
                continue
            groen(p, (x - .30, .0, z - .30), (x + .30, .20 + .07 * rng.random(), z + .30), 26, rng, .20, LEAVES)


def raam(p, x0=-.55, x1=.55, z0=.96, z1=2.54, frame=WHITE, bars=1):
    venster(p, x0, x1, z0, z1, frame, bars)


def zij1(rng):
    """Shutters and a box full of geraniums."""
    p = Part()
    raam(p)
    luiken(p, -.55, .55, .96, 2.54, "#4f9e8a")
    bloembak(p, -.60, .60, .04, .30, .66, .22, rng, "#7a4a2a", (RED, PINK, "#ffffff"))
    return p


def zij2(rng):
    """A window with a cat on the sill, and a red blanket hung out to air at one side."""
    p = Part()
    raam(p, frame="#fff6e0")
    p.box(-.72, .72, 0, .34, .84, .94, "stone", STONE, .015)
    kat(p, .22, .20, .94, "#e8923a", 1.15)
    bij(p, -.40, .17, .94, .10, .17, rng, (YELLOW, "#ffffff"))
    luiken(p, -.55, .55, .96, 2.54, "#c9563c")
    return p


def zij3(rng):
    """A small balcony with a door behind it and the washing over the rail."""
    p = Part()
    raam(p, -.48, .48, .20, 2.44, bars=1)
    p.box(-1.05, 1.05, 0, .92, -.02, .12, "stone", STONE, .02)
    hek(p, -1.0, 1.0, .87, .12, .92, "#2f5f7f", .13, .84)
    for x in (-.85, .85):
        p.pipe([(x, .02, -.55), (x, .68, -.03)], .03, "paint", "#2f5f7f", 6)
    kleren(p, -1.02, 1.02, .97, .98, rng)
    bij(p, .74, .40, .12, .14, .24, rng, (RED, "#ffffff"))
    return p


def zij4(rng):
    """A round window like that of a ship, in a wreath of roses."""
    p = Part()
    t = np.linspace(0, 2 * PI, 33)[:-1]
    out, inn = [(0.74 * math.cos(a), 1.75 + .74 * math.sin(a)) for a in t], [(0.60 * math.cos(a), 1.75 + .60 * math.sin(a)) for a in t]
    upright(p, out, [inn], .10, .10, "paint", WHITE)
    huizen.kamer(p, -.42, .42, 1.33, 2.17, .02)
    upright(p, [(.62 * math.cos(a), 1.75 + .62 * math.sin(a)) for a in t], (), .018, .016, "gloss", "#7fb8d8")
    p.box(-.03, .03, .02, .08, 1.15, 2.35, "paint", WHITE, .006)
    p.box(-.60, .60, .02, .08, 1.72, 1.78, "paint", WHITE, .006)
    for a in np.linspace(0, 2 * PI, 15)[:-1]:
        x, z = .88 * math.cos(a), 1.75 + .88 * math.sin(a)
        groen(p, (x - .17, .01, z - .17), (x + .17, .17, z + .17), 26, rng, .12)
        bloesem(p, (x - .15, .08, z - .15), (x + .15, .20, z + .15), 3, rng, (PINK, "#ffffff", RED), 1.6)
    return p


def zij5(rng):
    """A striped awning, below it a shelf with pots and a watering can."""
    p = Part()
    raam(p)
    n = 7
    for k in range(n):
        a, b = -.78 + 1.56 * k / n, -.78 + 1.56 * (k + 1) / n
        P = [(a, .02, 2.98), (b, .02, 2.98), (b, .66, 2.52), (a, .66, 2.52), (b, .66, 2.38), (a, .66, 2.38)]
        p.add("fabric", P, [(0, 3, 2), (0, 2, 1), (3, 5, 4), (3, 4, 2), (3, 4, 5), (3, 2, 4), (0, 2, 3), (0, 1, 2)], None, None, rgb(WHITE if k % 2 else "#e8503a"))
    p.box(-.80, .80, 0, .32, .70, .75, "wood", "#a8743e", .012)
    for x in (-.60, .60):
        p.box(x - .03, x + .03, 0, .28, .52, .70, "wood", "#8a5a2e", .008)
    for k, x in enumerate((-.58, -.20, .55)):
        q = Part()
        pot(q, 0, 0, .10, .17, rng, ((PINK, "#ffffff"), (YELLOW,), ("#8a5be0", "#ffffff"))[k])
        p.put(q, [(x, .17, .75)])
    p.lathe([(0, 0), (.09, 0), (.08, .17), (0, .17)], "gloss", "#3aa0a8", 14, (.20, .17, .75), hard=30)
    p.pipe([(.28, .17, .80), (.42, .17, .95)], .016, "gloss", "#3aa0a8", 6)
    return p


def zij6(rng):
    """The loft of a warehouse: two green doors, the beam above them and a crate that hangs there for ever."""
    p = Part()
    p.box(-.78, .78, 0, .05, .30, 2.55, "paint", "#efe3c8", .012)
    for s in (-1, 1):
        a, b = (-.70, -.02) if s < 0 else (.02, .70)
        p.box(a, b, .04, .10, .38, 2.47, "wood", "#2f7a58", .012)
        for z in (.75, 2.05):
            p.box(a + .04, b - .04, .10, .125, z, z + .10, "steel", "#33393e", .004)
    p.box(-.10, .10, -.1, 1.25, 2.86, 3.06, "wood", "#7a4e2c", .02)
    p.lathe([(0, -.05), (.10, -.05), (.10, .05), (0, .05)], "steel", "#33393e", 12, (0, 1.12, 2.76), hard=30)
    p.pipe([(0, 1.12, 2.72), (0, 1.12, 1.62)], .014, "fabric", "#d9c79a", 5)
    p.box(-.30, .30, .82, 1.42, 1.02, 1.56, "wood", "#c08a4c", .015)
    for z in (1.10, 1.42):
        p.box(-.31, .31, .81, 1.43, z, z + .06, "wood", "#8f6232", .006)
    for k, c in enumerate((YELLOW, "#ff8a3d", YELLOW, RED, "#ff8a3d")):
        p.ball((-.20 + .10 * k, 1.12 + .10 * (k % 2) - .05, 1.60), .09, "gloss", c, 12, 8)
    return p


def zij7(rng):
    """Roses that climbed up past a small window with a lamp."""
    p = Part()
    raam(p, -.36, .36, 1.20, 2.36, "#fff6e0", 1)
    klimroos(p, -.78, 0, 2.7, rng, (PINK, "#ffffff"), 1, 1.5)
    lampje(p, .78, 1.7)
    return p


def zij8(rng):
    """Ivy, a whole storey of it: more of them over each other make a green wall."""
    p = Part()
    klimop(p, 3.3, rng)
    return p


def zij9(rng):
    """A bird house like a little castle, a starling on it, and a thin pipe with a gutter head."""
    p = Part()
    pijp(p, -.85, -.15, 3.3)
    p.box(-1.02, -.68, .0, .26, 2.72, 3.0, "paint", "#8b949b", .01)
    p.box(-.05, .65, .02, .40, 1.50, 2.12, "paint", "#fff3d8", .012)
    for x in (-.05, .65):
        p.box(x - .11, x + .11, .08, .34, 1.50, 2.36, "paint", "#ef8fb0", .012)
        p.lathe([(.17, 0), (.0, .36)], "paint", BLUES, 12, (x, .21, 2.36), hard=30)
    p.lathe([(.44, 0), (.0, .42)], "paint", BLUES, 4, (.30, .21, 2.12), hard=20)
    for x, z in ((.12, 1.72), (.46, 1.72), (.29, 1.97)):
        p.ball((x, .40, z), .07, "paint", "#262c31", 12, 8)
        p.pipe([(x, .38, z - .11), (x, .50, z - .11)], .012, "wood", "#8a5a2e", 5)
    ell(p, (.46, .50, 1.70), (.055, .09, .06), "#2b3a55", "gloss", 10, 7)
    p.ball((.46, .56, 1.77), .042, "gloss", "#2b3a55", 10, 7)
    p.lathe([(.014, 0), (0, .06)], "gloss", YELLOW, 6, (.46, .60, 1.755))
    return p


def zij10(rng):
    """Two narrow windows side by side with a painted sun between them and the cornice."""
    p = Part()
    for x in (-.55, .55):
        raam(p, x - .32, x + .32, .96, 2.30, WHITE, 0)
    p.box(-1.05, 1.05, 0, .26, .78, .86, "stone", STONE, .012)
    bloembak(p, -.98, .98, .05, .27, .86, .18, rng, "#ffffff", ("#8a5be0", YELLOW, "#ffffff"))
    t = np.linspace(-.05, PI + .05, 22)
    upright(p, [(.30 * math.cos(a), 2.60 + .30 * math.sin(a)) for a in t], (), .045, .04, "paint", YELLOW)
    for a in np.linspace(.12, PI - .12, 7):
        c, s = math.cos(a), math.sin(a)
        upright(p, [(.36 * c + .05 * s, 2.60 + .36 * s - .05 * c), (.58 * c, 2.60 + .58 * s), (.36 * c - .05 * s, 2.60 + .36 * s + .05 * c)], (), .04, .035, "paint", "#ff9a2a")
    return p


def laag1(rng):
    """On the pavement: a window, under it a bench with a cushion."""
    p = Part()
    raam(p, -.70, .70, 1.25, 2.95, WHITE, 2)
    luiken(p, -.70, .70, 1.25, 2.95, "#3f7fae")
    p.box(-.80, .80, .06, .44, .42, .47, "wood", "#c08a4c", .012)
    for x in (-.68, .68):
        p.box(x - .04, x + .04, .08, .42, 0, .42, "wood", "#8a5a2e", .01)
    ell(p, (-.48, .24, .54), (.22, .17, .08), RED, "fabric", 14, 8)
    return p


def laag2(rng):
    """A door with a lamp and two big pots."""
    p = Part()
    achterdeur(p, 0, .02, "#2f7fae", 1.0, 2.2, True)
    lampje(p, .86, 2.1)
    for x in (-.86, .90):
        q = Part()
        pot(q, 0, 0, .19, .36, rng, (RED, "#ffffff") if x < 0 else (YELLOW, "#8a5be0"))
        p.put(q, [(x, .26, 0)])
    return p


def laag3(rng):
    """Roses from the ground up."""
    p = Part()
    klimroos(p, -.80, 0, 3.6, rng, (RED, PINK), 1, 1.5)
    klimroos(p, .90, 0, 1.9, rng, ("#ffffff", PINK), -1, .12)
    raam(p, -.40, .40, 1.45, 2.75, "#fff6e0", 1)
    return p


def laag4(rng):
    """Ivy from the ground up: goes on into Zij8."""
    p = Part()
    klimop(p, 4.6, rng)
    return p


def laag5(rng):
    """Somebody's bicycle against the wall, a letter box, a small high window."""
    p = Part()
    raam(p, -.45, .45, 2.05, 2.95, WHITE, 1)
    q = fiets(YELLOW, .92, True)
    p.put(q, [(0, .30, 0)])
    p.box(.86, 1.12, .02, .22, 1.05, 1.42, "gloss", RED, .015)
    p.box(.90, 1.08, .22, .235, 1.30, 1.34, "paint", "#20261f", 0)
    return p


# ---- Painted on the plaster, as shops did a hundred years ago: flat shapes, 2.2 m wide and 3 m high; they grow with the wall.
def vel(p, pts, col, y=.012):
    upright(p, pts, (), y, .010, "paint", col)


def rond(cx, cz, rx, rz=None, n=26, a0=0., a1=2 * PI):
    rz = rz or rx
    return [(cx + rx * math.cos(a), cz + rz * math.sin(a)) for a in np.linspace(a0, a1, n + 1)[:-1 if a1 - a0 > 6 else None]]


def lijstje(p, ground, edge):
    vel(p, [(-1.12, 0), (1.12, 0), (1.12, 3.0), (-1.12, 3.0)], edge, .010)
    vel(p, [(-1.03, .09), (1.03, .09), (1.03, 2.91), (-1.03, 2.91)], ground, .014)


def verf(k, rng):
    p = Part()
    if k == 0:       # an ice cream
        lijstje(p, "#bfe6ee", "#e8503a")
        vel(p, [(-.42, 1.35), (0, .30), (.42, 1.35)], "#d99a4e", .020)
        for j, (x, z, c) in enumerate(((-.28, 1.55, PINK), (.28, 1.55, "#8a5a3a"), (0, 1.98, "#8fd07a"))):
            vel(p, rond(x, z, .36), c, .023 + .003 * j)
        vel(p, rond(0, 2.42, .11), RED, .034)
    elif k == 1:     # a whale that blows
        lijstje(p, "#ffe9b8", "#2f6fae")
        vel(p, rond(-.05, 1.10, .82, .46, 26, 0, PI) + [(-.87, 1.10), (-.60, .72), (.50, .72)], "#2f6fae", .020)
        vel(p, [(.60, 1.15), (.98, 1.72), (.72, 1.62), (.55, 1.85), (.42, 1.30)], "#2f6fae", .021)
        vel(p, rond(-.50, 1.15, .06), "#ffffff", .026)
        for s in (-1, 1):
            vel(p, [(-.12, 1.58), (-.12 + s * .16, 2.10), (-.12 + s * .46, 2.22), (-.12 + s * .30, 2.34), (-.12, 2.05)][:: 1 if s < 0 else -1], "#7fc4e8", .022)
    elif k == 2:     # a balloon
        lijstje(p, "#8fd0f0", "#ffd23f")
        vel(p, rond(0, 1.95, .72, .76), RED, .020)
        vel(p, rond(0, 1.95, .40, .76), YELLOW, .023)
        vel(p, rond(0, 1.95, .14, .76), "#ffffff", .026)
        vel(p, [(-.24, .62), (.24, .62), (.20, .30), (-.20, .30)], "#8a5a2e", .022)
        for s in (-1, 1):
            vel(p, sorted([(s * .22, .62), (s * .25, .62), (s * .40, 1.32), (s * .37, 1.32)], key=lambda q: math.atan2(q[1] - .97, q[0] - s * .31)), "#5a3a20", .021)
    elif k == 3:     # an orange cut in two
        lijstje(p, "#2f8f7a", "#fff3d8")
        vel(p, rond(0, 1.62, .82), "#ff8a1f", .020)
        vel(p, rond(0, 1.62, .72), "#ffe2a0", .023)
        for a in np.linspace(0, 2 * PI, 10)[:-1]:
            vel(p, [(.08 * math.cos(a + .35), 1.62 + .08 * math.sin(a + .35))] + rond(0, 1.62, .64, None, 6, a + .08, a + .62), "#ff9f2f", .026)
        vel(p, [(.10, 2.42), (.62, 2.72), (.42, 2.32)], "#7fc45a", .024)
    elif k == 4:     # a red locomotive
        lijstje(p, "#fff3d8", "#3f8f5a")
        vel(p, [(-.80, .92), (.80, .92), (.80, 1.30), (-.80, 1.30)], "#d8352a", .020)
        vel(p, [(.18, 1.30), (.80, 1.30), (.80, 2.00), (.18, 2.00)], "#d8352a", .021)
        vel(p, [(.30, 1.46), (.68, 1.46), (.68, 1.84), (.30, 1.84)], "#bfe6ee", .026)
        vel(p, [(.08, 2.00), (.90, 2.00), (.90, 2.12), (.08, 2.12)], "#262c31", .024)
        vel(p, rond(-.30, 1.42, .44, .28, 20, 0, PI), "#d8352a", .019)
        vel(p, [(-.62, 1.60), (-.42, 1.60), (-.34, 2.02), (-.70, 2.02)], "#262c31", .022)
        for x in (-.52, .02, .54):
            vel(p, rond(x, .82, .24), "#262c31", .027)
            vel(p, rond(x, .82, .12), YELLOW, .031)
        for j, (x, z, r) in enumerate(((-.42, 2.22, .14), (-.20, 2.40, .18), (.10, 2.56, .21))):
            vel(p, rond(x, z, r), "#c9bfa8", .017 + .002 * j)
    elif k == 5:     # a fish with a hat
        lijstje(p, "#f4a6b8", "#5a3f8f")
        vel(p, rond(-.08, 1.35, .68, .44), "#3f8fd0", .020)
        vel(p, [(.50, 1.35), (.98, 1.78), (.90, 1.35), (.98, .92)], "#2f6fae", .019)
        for x in (-.12, .14):
            vel(p, rond(x, 1.35, .10, .40), "#ffffff", .023)
        vel(p, rond(-.46, 1.48, .11), "#ffffff", .025)
        vel(p, rond(-.48, 1.48, .055), "#262c31", .028)
        vel(p, [(-.72, 1.74), (-.10, 1.88), (-.12, 1.97), (-.74, 1.83)], "#262c31", .026)
        vel(p, [(-.62, 1.84), (-.22, 1.93), (-.30, 2.36), (-.70, 2.27)], "#262c31", .025)
    elif k == 6:     # sun and waves
        lijstje(p, "#ff9f5a", "#fff3d8")
        vel(p, rond(0, 1.62, .56), YELLOW, .018)
        for a in np.linspace(0, PI, 9):
            c, s = math.cos(a), math.sin(a)
            vel(p, [(.64 * c + .06 * s, 1.62 + .64 * s - .06 * c), (.96 * c, 1.62 + .96 * s), (.64 * c - .06 * s, 1.62 + .64 * s + .06 * c)], YELLOW, .018)
        for j, c in enumerate(("#2f8fae", "#3fb0c8", "#8fdce8")):
            top = [(x, 1.42 - .38 * j + .09 * math.sin(x * 7 + j * 1.7)) for x in np.linspace(1.03, -1.03, 27)]
            vel(p, [(-1.03, .09), (1.03, .09)] + top, c, .021 + .003 * j)
    else:            # a stack of cheeses and a mouse
        lijstje(p, "#cfe8c0", "#c9563c")
        for j, (w, c) in enumerate(((.80, "#ffc93c"), (.62, "#ffdc6a"), (.42, "#ffc93c"))):
            z = .42 + .50 * j
            vel(p, [(-w, z), (w, z), (w, z + .44), (-w, z + .44)], c, .020)
            for x, r in ((-.5 * w, .08), (.1 * w, .11), (.62 * w, .07)):
                vel(p, rond(x, z + .22, r), "#e0a020", .023)
        vel(p, rond(0, 2.12, .30, .22), "#8b949b", .022)
        for x in (-.20, .02):
            vel(p, rond(x, 2.36, .12), "#8b949b", .021)
            vel(p, rond(x, 2.36, .07), PINK, .025)
        vel(p, rond(-.18, 2.14, .035), "#262c31", .027)
        vel(p, rond(-.31, 2.08, .04), PINK, .027)
    return p


def alle(parts):
    for k, f in enumerate((zij1, zij2, zij3, zij4, zij5, zij6, zij7, zij8, zij9, zij10)):
        huizen.nr = k * 3 + 1
        parts["Zij%d" % (k + 1)] = f(np.random.default_rng(910 + k))
    for k, f in enumerate((laag1, laag2, laag3, laag4, laag5)):
        huizen.nr = k * 3 + 2
        parts["Laag%d" % (k + 1)] = f(np.random.default_rng(930 + k))
    for k in range(8):
        parts["Verf%d" % (k + 1)] = verf(k, np.random.default_rng(950 + k))


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        names = ["Zij%d" % (k + 1) for k in range(10)] + ["Laag%d" % (k + 1) for k in range(5)] + ["Verf%d" % (k + 1) for k in range(8)]
        wall = Part().box(-1.4, 1.4, -.3, 0, 0, 5.2, "gevel", "#b98a5e", 0)
        for k, n in enumerate(names):
            for q in (wall, ps[n]):
                ob = to_blender(q.pack(), "a%d%s" % (k, "w" if q is wall else "p"), material)
                ob.location = (k % 8 * 2.8, 0, 10.4 - 5.2 * (k // 8))
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "zij1.jpg", (9.8, 30, 8.2), (9.8, 0, 7.6), 44, (1900, 1340), 24)
