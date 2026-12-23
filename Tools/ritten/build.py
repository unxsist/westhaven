"""Our own additions to the rides, in Blender: everything that turns a plain van into the ice cream van of Westhaven.
usage: blender -b --factory-startup --python build.py -- [fbx] [shots]
fbx: write Art/Ride/*.fbx and stats.json (imported by Tools/ImportRide.py). shots: photographs in shots/ride.
Game axes, metres: +x is the nose, +y the right-hand side, z up from the ground between the axles.
The van is the Sprinter at the size it has in the game: roof at 2.13, sides at .80."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "rail"))
from maker import *
import look
if not look.TEX.exists():
    for up in HERE.parents:
        if (up / "Art" / "Ship" / "textures").exists():
            look.TEX = up / "Art" / "Ship" / "textures"
            break

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
parts, origins = Parts(), {}
ROOF, SIDE = 2.13, .80
PINK, MINT, VANILLA, CHOC, WAFER, CREAM = "#ff8fb8", "#8fe3c8", "#fff0c4", "#6b3d25", "#e0a052", "#fffaf0"
RED, YELLOW, BLUE, GREEN, STEEL = "#f0383c", "#ffcd28", "#2f9be8", "#45c26a", "#d5dade"
SPRINKLES = (RED, YELLOW, BLUE, GREEN, CREAM)


def scoop(part, x, y, z, r, col, seed):
    """A ball of ice cream with the ragged skirt that a scoop leaves, and sprinkles on top."""
    part.ball((x, y, z), r, "gloss", col, 28, 16)
    n = 14
    for k in range(n):
        a = 2 * PI * (k + .37 * math.sin(k * 2.4 + seed)) / n
        s = r * (.20 + .07 * math.sin(k * 3.7 + seed))
        part.ball((x + math.cos(a) * r * .93, y + math.sin(a) * r * .93, z - r * (.42 + .05 * math.cos(k * 5.1))), s, "gloss", col, 12, 7)
    for k in range(26):
        a, b = k * 2.39996 + seed, math.acos(1 - 1.15 * (k + .5) / 26)
        v = np.array([math.cos(a) * math.sin(b), math.sin(a) * math.sin(b), math.cos(b)])
        side = unit(np.cross(v, [math.cos(k * 1.7), math.sin(k * 1.7), .3]))
        c = np.array([x, y, z]) + v * r * 1.005
        part.cyl(tuple(c - side * r * .075), tuple(c + side * r * .075), r * .026, "gloss", SPRINKLES[k % 5], 6)


def cone():
    """The sign on the roof: a wafer cone with three scoops and a cherry, as high as a grown-up. It nods on its spring."""
    p = parts["Cone"]
    p.cyl((0, 0, 0), (0, 0, .10), .30, "gloss", CREAM, 28)
    p.cyl((0, 0, .10), (0, 0, .20), .11, "steel", STEEL, 16)
    p.lathe([(.07, .20), (.40, 1.02), (.44, 1.02), (.44, 1.12), (.36, 1.12), (.36, 1.04)], "gloss", WAFER, 32)
    for k in range(12):                                             # the pattern of a wafer: two sets of ribs that cross
        for s in (-1, 1):
            path = []
            for j in range(9):
                t = j / 8
                a = 2 * PI * k / 12 + s * t * 1.05
                r = .078 + (.398 - .078) * t
                path.append((math.cos(a) * r, math.sin(a) * r, .215 + .79 * t))
            p.pipe(path, .010, "gloss", "#c98436", 5)
    scoop(p, .17, .10, 1.30, .30, PINK, .4); scoop(p, -.16, -.13, 1.33, .30, VANILLA, 1.9); scoop(p, .01, .02, 1.70, .29, MINT, 3.1)
    p.ball((.02, .02, 2.03), .085, "gloss", RED, 18, 10)
    p.pipe([(.02, .02, 2.10), (.05, .03, 2.17), (.12, .03, 2.22)], .008, "gloss", "#3d7a35", 6)
    # A wafer stick on one side.
    p.cyls(np.array([(-.12, .16, 1.62)]), np.array([(-.34, .40, 2.12)]), .045, "gloss", WAFER, 14)


def hatch():
    """The right-hand side: an open hatch with a counter, a striped awning, and pictures of what there is."""
    p = parts["Hatch"]
    x0, x1, y = -1.55, .15, SIDE
    p.box(x0, x1, y - .02, y + .035, 1.02, 1.10, "steel", STEEL, .008)
    p.box(x0 - .06, x1 + .06, y + .0, y + .30, 1.00, 1.045, "gloss", CREAM, .012)                    # the counter
    for x in (x0 + .12, x1 - .12):
        p.pipe([(x, y + .02, .82), (x, y + .24, .99)], .014, "steel", STEEL, 8)
    for x in (x0, x1 - .05): p.box(x, x + .05, y - .02, y + .035, 1.10, 1.86, "steel", STEEL, .008)
    p.box(x0, x1, y - .02, y + .035, 1.82, 1.88, "steel", STEEL, .008)
    p.box(x0 + .05, x1 - .05, y - .015, y + .004, 1.10, 1.82, "gloss", "#5a3324", .002)              # the dark inside
    # Tubs of ice cream along the counter, and a tray of cones above them.
    for k, col in enumerate((PINK, MINT, VANILLA, CHOC, "#b48be0", "#ffb04a")):
        x = x0 + .20 + k * .255
        p.cyl((x, y + .10, 1.045), (x, y + .10, 1.13), .095, "steel", STEEL, 18, .105)
        p.ball((x, y + .10, 1.125), .088, "gloss", col, 16, 8)
    # The awning: eight stripes, sagging a little, with round scallops along the edge.
    n = 10
    for k in range(n):
        a, b = x0 - .08 + (x1 - x0 + .16) * k / n, x0 - .08 + (x1 - x0 + .16) * (k + 1) / n
        col = PINK if k % 2 == 0 else CREAM
        rows = []
        for j in range(7):
            t = j / 6
            rows.append([(a, y + .03 + .66 * t, 1.98 - .30 * t - .045 * math.sin(PI * t)), (b, y + .03 + .66 * t, 1.98 - .30 * t - .045 * math.sin(PI * t))])
        p.sheet(np.array(rows), "fabric", col, two=True)
        m, r = (a + b) / 2, (b - a) / 2
        # Real plates with a front and a back: a sheet that ends in a point has no direction there and turns black.
        edge = [(m - r, 1.69), (m - r, 1.665)] + [(m - r * math.cos(PI * j / 10), 1.665 - r * .95 * math.sin(PI * j / 10)) for j in range(1, 10)] + [(m + r, 1.665), (m + r, 1.69)]
        frill = Part(); frill.prism(np.array(edge), 0., .010, "fabric", col)
        p.put(frill, ((0, y + .695, 0),), R=np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]]))
    for x in (x0 - .05, x1 + .05): p.pipe([(x, y + .02, 1.50), (x, y + .66, 1.69)], .012, "steel", STEEL, 8)


def lolly(p, x, z, y, s, kind):
    """A picture of an ice cream, half as thick as it is wide. `s`: +1 on the right-hand side, -1 on the left."""
    out = lambda d: y + s * d
    if kind == 0:                                                   # a rocket lolly in three colours
        for k, col in enumerate((RED, YELLOW, BLUE)): p.box(x - .075, x + .075, *sorted((out(0), out(.035))), z + .10 * k, z + .10 * (k + 1), "gloss", col, .006)
        p.ball((x, out(.018), z + .30), .072, "gloss", BLUE, 14, 8); p.box(x - .016, x + .016, *sorted((out(.008), out(.026))), z - .14, z, "gloss", WAFER, .003)
    elif kind == 1:                                                 # a cone
        p.cyl((x, out(.03), z - .14), (x, out(.03), z + .13), .012, "gloss", WAFER, 14, .085)
        p.ball((x, out(.035), z + .19), .098, "gloss", PINK, 16, 9); p.ball((x, out(.035), z + .32), .075, "gloss", VANILLA, 16, 9)
    else:                                                           # chocolate on a stick
        p.box(x - .08, x + .08, *sorted((out(0), out(.045))), z, z + .26, "gloss", CHOC, .02); p.box(x - .016, x + .016, *sorted((out(.012), out(.030))), z - .14, z, "gloss", WAFER, .003)


def dress():
    """What sits on the outside: a band of drops along the roof, sprinkles on both sides, and the pictures."""
    p = parts["Dress"]
    for s in (-1, 1):
        y = s * (SIDE - .055)
        n = 26                                                      # melted ice running down from the roof
        for k in range(n):
            x = -2.35 + 4.0 * k / (n - 1)
            long = .10 + .09 * (.5 + .5 * math.sin(k * 2.17 + s)) + (.07 if k % 5 == 2 else 0)
            p.cyl((x, y, ROOF - .13), (x, y + s * .035, ROOF - .13 - long), .083, "gloss", PINK, 12)
            p.ball((x, y + s * .035, ROOF - .13 - long), .083, "gloss", PINK, 12, 7)
        for k in range(34):                                         # sprinkles low on the doors
            u, v = (k * .618034) % 1., (k * .754877) % 1.
            x, z = -2.3 + 3.2 * u, .78 + .20 * v
            a = k * 1.9
            c, d = np.array([x, s * (SIDE + .012), z]), np.array([math.cos(a), 0, math.sin(a)]) * .042
            p.cyl(tuple(c - d), tuple(c + d), .013, "gloss", SPRINKLES[k % 5], 7)
    for k, x in enumerate((-2.12, -1.86)): lolly(p, x, 1.32, SIDE, 1, k)
    for k, x in enumerate((-2.0, -1.55, -1.1, -.65, -.2)): lolly(p, x, 1.34, -SIDE, -1, k % 3)
    # A string of coloured lamps round the roof.
    for s in (-1, 1):
        for k in range(17):
            x = -2.3 + 3.8 * k / 16
            p.ball((x, s * .70, ROOF + .035 - .02 * math.sin(k * PI / 4) ** 2), .032, "glow", SPRINKLES[k % 4], 10, 6)


def make():
    cone(); hatch(); dress()
    hall.make(parts); extra.make(parts); sub.make(parts); boats.make(parts); crane.make(parts)


def shots():
    obs = export("Ride", parts, origins, fbx=False)
    for o in obs.values(): o.location = (0, 3000, 0)
    stage(0.0)
    van = Parts(); q = van["Van"]                                   # a plain block with the measures of the van, for scale only
    q.box(-2.6, 1.6, -SIDE, SIDE, .35, ROOF, "gloss", CREAM, .12); q.box(1.5, 2.55, -SIDE, SIDE, .35, 1.25, "gloss", CREAM, .12)
    dummy = export("Proof", van, {}, fbx=False)["Van"]; place(dummy, 0, 0, 0)
    place(obs["Cone"], -.55, 0, ROOF); place(obs["Hatch"], 0, 0, 0); place(obs["Dress"], 0, 0, 0)
    out = ROOT / "shots" / "ride"; out.mkdir(parents=True, exist_ok=True)
    shoot(out / "ijs_a.png", (5.2, 6.4, 2.6), (-.4, 0, 1.6), 40, (1280, 720))
    shoot(out / "ijs_b.png", (-4.6, -6.4, 2.8), (-.6, 0, 1.6), 40, (1280, 720))
    shoot(out / "ijs_c.png", (-.6, 4.2, 1.7), (-.7, 0, 1.5), 34, (1280, 720))


sys.path.insert(0, str(Path(__file__).resolve().parent))
import hall, extra, sub, boats, crane
make()
if "fbx" in argv: export("Ride", parts, origins)
if "shots" in argv: shots()
if "extra" in argv:
    stage(0.0)
    extra.shots(export("Ride", parts, origins, fbx=False), ROOT / "shots" / "ride")
if "hall" in argv:
    stage(-1.2, water=True)
    hall.shots(export("Ride", parts, origins, fbx=False), ROOT / "shots" / "ride")
if "sub" in argv:
    stage(-1.12)
    sub.shots(export("Ride", parts, origins, fbx=False), ROOT / "shots" / "ride")
if "boats" in argv:
    stage(0., water=True)
    boats.shots(export("Ride", parts, origins, fbx=False), ROOT / "shots" / "ride")
if "crane" in argv:
    stage(0.)
    crane.shots(export("Ride", parts, origins, fbx=False), ROOT / "shots" / "ride")
