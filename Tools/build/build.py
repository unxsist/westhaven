"""What is in the toy box, in Blender: ramps, track, the loop, dominoes, blocks, the box itself, and the pictures of the row.
usage: blender -b --python build.py -- [fbx] [icons] [shots]
fbx: write Art/Build/SM_Build*.fbx and stats.json (imported by Tools/ImportBuild.py). icons: a render of every thing into
Art/Raw/Bouw/*.png, from which Tools/BuildBouw.py makes the sheet. shots: two photographs, to look at.
Game axes in metres: forward is +x, right is +y. Measures from Source/Eiland/IslandBuild.h."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / "rail"), str(HERE.parent / "ship")]
import bpy
import look
# The textures of the ship live with the project, also when this runs in a work folder.
for base in (HERE.parents[1], *HERE.parents):
    if (base / "Art" / "Ship" / "textures").exists():
        look.TEX = base / "Art" / "Ship" / "textures"
        break
from maker import *

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
LONG, HALF, EDGE, HIGH, DECK = 8.0, 2.4, .25, .5, .1
BEND, TURN = 12.0, math.pi / 4
LR, LANE, LLONG, LHALF = 8.0, 2.5, 13.0, 2.1
parts, origins = Parts(), {}
TRACK, RAIL, CAP, LINE = "#ff8420", "#2468d8", "#f6f8fb", "#fff2c8"
RED, YELLOW, BLUE, GREEN, PINK = "#e2352c", "#ffc91f", "#2474e0", "#2fb457", "#ef4f9c"
WOOD, PLY = "#d8a860", "#e9c98c"


def arrow(p, x, y, size, z, col, mat="paint", thick=.012):
    """A wide V that points forward."""
    w, d, t = size * .5, size * .42, size * .30
    for s in (1, -1):
        o = [(x + d * .5, y), (x + d * .5 - t, y), (x - d * .5 - t, y + s * w), (x - d * .5, y + s * w)]
        p.plate(o if area(np.array(o)) > 0 else o[::-1], (), z, thick, mat, col)


def star(p, at, r, col, axis, mat="gloss", thick=.05):
    """A star on a wall that looks along +y or -y."""
    o = []
    for i in range(10):
        a, q = math.pi / 2 + i * math.pi / 5, r if i % 2 == 0 else r * .45
        o.append((math.cos(a) * q, math.sin(a) * q))
    flat1 = Part()
    flat1.plate(np.array(o), (), thick, thick, mat, col)
    R = rotx(-math.pi / 2) if axis > 0 else rotx(math.pi / 2)
    p.put(flat1, [at], R=R)


# ================================================================== ramps
def ramp(name, run, rise, half, side, deckcol, arrows, trim):
    t = parts[name]
    pitch, hyp = math.atan2(rise, run), math.hypot(run, rise)
    R = roty(-pitch)
    top = Part()
    # planks across, with a bright edge on both sides
    n = max(6, int(hyp / .5))
    for i in range(n):
        top.box(hyp * i / n + .006, hyp * (i + 1) / n - .006, -half + .12, half - .12, -.09, 0, "wood", deckcol if i % 2 else PLY, .012)
    for s in (-1, 1):
        k = max(4, int(hyp / .8))
        for i in range(k):
            top.box(hyp * i / k, hyp * (i + 1) / k, s * half, s * (half - .13), -.12, .015, "gloss", trim if i % 2 else CAP, .01)
    for i in range(arrows):
        arrow(top, hyp * (i + .62) / (arrows + .1), 0, half * 1.05, .014, RED)
    t.put(top, [(-run / 2, 0, 0)], R=R)
    # sides: a closed wedge of panels, and a skirt that goes into uneven ground
    for s in (-1, 1):
        y = s * (half - .07)
        o = [(-run / 2 + .25, -.7), (run / 2 - .02, -.7), (run / 2 - .02, rise - .13), (-run / 2 + .25, -.05)]
        w = Part()
        w.plate(np.array(o), (), .05, .05, "gloss", side)
        t.put(w, [(0, y - .025 if s > 0 else y + .025, 0)], R=rotx(math.pi / 2))
        star(t, (run * .28, s * (half - .03), rise * .34), min(1.15, rise * .25), YELLOW, s, thick=.03)
    t.box(run / 2 - .1, run / 2 - .02, -half + .1, half - .1, -.7, rise - .1, "gloss", side, .01)
    for i in range(max(2, int(rise / .55))):
        z = .25 + i * .55
        if z < rise - .3:
            t.box(run / 2 - .03, run / 2 + .02, -half + .2, half - .2, z, z + .16, "gloss", CAP if i % 2 else trim, .01)


# ================================================================== track
def profile():
    """Deck and edges, (right, up) with the surface at zero."""
    deck = [(-HALF - EDGE, -.9), (HALF + EDGE, -.9), (HALF + EDGE, 0), (-HALF - EDGE, 0)]
    return deck


def kerb(p, path, side, **kw):
    a, b = HALF, HALF + EDGE
    body = [(a, -.02), (b + .02, -.02), (b + .02, HIGH - .07), (a + .04, HIGH - .07)]
    cap = [(a + .01, HIGH - .08), (b + .05, HIGH - .08), (b + .05, HIGH - .02), (b - .01, HIGH), (a + .06, HIGH), (a + .01, HIGH - .03)]
    for prof, col in ((body, RAIL), (cap, CAP)):
        q = [(x * side, z) for x, z in prof]
        if side < 0:
            q = q[::-1]
        p.sweep(path, q, "gloss", col, up=(0, 0, 1), **kw)


def surface(p, path, width, z0=-.9):
    p.sweep(path, [(-width, z0), (width, z0), (width, 0), (-width, 0)], "gloss", TRACK, up=(0, 0, 1))


def line(p, path, y, w, col=LINE, z=.012):
    p.sweep(path, [(y - w, 0), (y + w, 0), (y + w, z), (y - w, z)], "paint", col, up=(0, 0, 1))


def track():
    t = parts["Track"]
    path = [(-LONG / 2, 0, DECK), (LONG / 2, 0, DECK)]
    surface(t, path, HALF + EDGE)
    for s in (-1, 1):
        kerb(t, path, s)
        line(t, path, s * (HALF - .28), .06)
    for x in (-2, 2):
        arrow(t, x, 0, 1.5, DECK + .013, LINE)
    # the dovetail that clicks into the next one, and dark joints
    for x in (-LONG / 2, LONG / 2):
        t.box(x - .035, x + .035, -HALF, HALF, DECK - .02, DECK + .008, "paint", "#b8520c", 0)


def bend():
    t = parts["Bend"]
    n = 18
    a = np.linspace(-TURN / 2, TURN / 2, n + 1)
    path = np.stack([BEND * np.sin(a), BEND - BEND * np.cos(a), np.full(n + 1, DECK)], 1)
    surface(t, path, HALF + EDGE)
    for s in (-1, 1):
        kerb(t, path, s)
        line(t, path, s * (HALF - .28), .06)
    for k in (-.25, .25):
        q = k * TURN
        one = Part()
        arrow(one, 0, 0, 1.5, 0, LINE)
        t.put(one, [(BEND * math.sin(q), BEND - BEND * math.cos(q), DECK + .013)], q)
    for k in (-1, 1):
        q = k * TURN / 2
        one = Part().box(-.035, .035, -HALF, HALF, DECK - .02, DECK + .008, "paint", "#b8520c", 0)
        t.put(one, [(BEND * math.sin(q), BEND - BEND * math.cos(q), 0)], q)


def ease(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def loop():
    t = parts["Loop"]
    n = 88
    a = np.linspace(0, 2 * PI, n + 1)
    P = np.stack([LR * np.sin(a), LANE * (1 - 2 * ease(a / (2 * PI))), DECK + LR * (1 - np.cos(a))], 1)
    up = np.stack([-np.sin(a), np.zeros(n + 1), np.cos(a)], 1)
    right = np.tile([0.0, 1.0, 0.0], (n + 1, 1))
    fr = (right, up)
    for lo, hi in zip(range(0, n, 8), range(8, n + 1, 8)):                       # two tones, so that he sees it turn
        s = slice(lo, hi + 1)
        t.sweep(P[s], [(-LHALF - .2, -.2), (LHALF + .2, -.2), (LHALF + .2, 0), (-LHALF - .2, 0)], "gloss", TRACK if (lo // 8) % 2 == 0 else "#ffa11c", frames=(right[s], up[s]), caps=False)
    for s in (-1, 1):
        for prof, col in (([(LHALF, -.02), (LHALF + .24, -.02), (LHALF + .24, .33), (LHALF + .03, .33)], RAIL), ([(LHALF - .01, .32), (LHALF + .27, .32), (LHALF + .27, .4), (LHALF - .01, .4)], CAP)):
            q = [(x * s, z) for x, z in prof]
            t.sweep(P, q if s > 0 else q[::-1], "gloss", col, frames=fr)
        q = [(s * (LHALF - .3) - .06, 0), (s * (LHALF - .3) + .06, 0), (s * (LHALF - .3) + .06, .014), (s * (LHALF - .3) - .06, .014)]
        t.sweep(P, q, "paint", LINE, frames=fr)
        # ribs under it, and a string of lamps that burn after dark
        for i in range(4, n - 3, 4):
            c, r, u = P[i], right[i], up[i]
            t.cyl(c - u * .28 - r * (LHALF + .2), c - u * .28 + r * (LHALF + .2), .07, "gloss", RAIL, 8) if s > 0 else None
            if i % 8 == 0:
                t.ball(c + r * s * (LHALF + .33) + u * .12, .13, "glow", "#ffe27a", 8, 5)
    # way in and way out
    for s in (-1, 1):
        path = [(-s * LLONG, s * LANE, DECK), (s * .6, s * LANE, DECK)] if s > 0 else [(-.6, s * LANE, DECK), (LLONG, s * LANE, DECK)]
        surface(t, path, LHALF + .2)
        x0, x1 = (-LLONG, -1.0) if s > 0 else (1.0, LLONG)
        for q in (-1, 1):
            prof = [(q * x, z) for x, z in ((LHALF, -.02), (LHALF + .24, -.02), (LHALF + .24, .33), (LHALF + .03, .33))]
            cap = [(q * x, z) for x, z in ((LHALF - .01, .32), (LHALF + .27, .32), (LHALF + .27, .4), (LHALF - .01, .4))]
            for pr, col in ((prof, RAIL), (cap, CAP)):
                t.sweep([(x0, s * LANE, DECK), (x1, s * LANE, DECK)], pr if q > 0 else pr[::-1], "gloss", col, up=(0, 0, 1))
        for k in range(4):
            one = Part()
            arrow(one, 0, 0, 1.5, 0, LINE)
            t.put(one, [(-s * (3.2 + k * 2.6), s * LANE, DECK + .013)], 0 if s > 0 else 0)
    # four legs that carry it, with a band across at the height of its middle
    for s in (-1, 1):
        y = s * (LANE + LHALF + .75)
        for x in (-5.4, 5.4):
            t.cyl((x * 1.28, y + s * .5, -.8), (x * .99, y, LR * .98), .17, "gloss", RED, 12)
            t.cyl((x * .99, y, LR * .98), (0, y, LR * 2 + .55), .17, "gloss", RED, 12)
            t.box(x * 1.28 - .5, x * 1.28 + .5, y + s * .5 - .5, y + s * .5 + .5, -.8, .12, "gloss", YELLOW, .04)
        t.cyl((-5.5, y, LR * .98), (5.5, y, LR * .98), .12, "gloss", YELLOW, 10)
        t.ball((0, y, LR * 2 + .55), .34, "gloss", YELLOW, 14, 8)
        for x in (-5.35, 5.35):
            t.ball((x, y, LR * .98), .26, "gloss", YELLOW, 12, 7)
        star(t, (0, y + s * .12, LR * .98), 1.05, YELLOW, s, "glowpaint")
    t.cyl((0, -(LANE + LHALF + .75), LR * 2 + .55), (0, LANE + LHALF + .75, LR * 2 + .55), .15, "gloss", RED, 10)


# ================================================================== small things
def boost():
    t = parts["Boost"]
    t.box(-1.6, 1.6, -1.25, 1.25, -.05, .035, "gloss", "#3a2f9e", .02)
    for s in (-1, 1):
        t.box(-1.6, 1.6, s * 1.25, s * 1.1, -.05, .06, "gloss", YELLOW, .015)
        for k in range(5):
            t.ball((-1.35 + k * .675, s * 1.175, .065), .06, "lamp", "#fff0a0", 8, 4)
    for k in range(3):
        arrow(t, -.85 + k * .95, 0, 1.75, .05, "#28f0ff", "lamp", .016)


def jump():
    t = parts["Jump"]
    h, r = .45, 1.6
    ring = rrect(-r, r, -r, r, .5, 8)
    hole = rrect(-r + .42, r - .42, -r + .42, r - .42, .35, 8)
    t.plate(ring, [hole[::-1]], h, .12, "fabric", BLUE)
    t.plate(rrect(-r + .4, r - .4, -r + .4, r - .4, .34, 8), (), h - .05, .02, "fabric", "#2b2f36")
    star(t, (0, 0, 0), .01, YELLOW, 1)
    one = Part()
    o = []
    for i in range(10):
        a, q = i * math.pi / 5, .62 if i % 2 == 0 else .28
        o.append((math.cos(a) * q, math.sin(a) * q))
    t.plate(np.array(o), (), h - .035, .012, "gloss", YELLOW)
    path = np.array([(x, y, h - .16) for x, y in rrect(-r + .12, r - .12, -r + .12, r - .12, .45, 8)])
    t.pipe(path, .07, "gloss", RED, 10, loop=True)
    for x in (-1, 1):
        for y in (-1, 1):
            t.cyl((x * 1.2, y * 1.2, -.4), (x * 1.2, y * 1.2, h - .14), .065, "gloss", RED, 10)
            t.box(x * 1.2 - .14, x * 1.2 + .14, y * 1.2 - .14, y * 1.2 + .14, -.4, .05, "rubber", "#22262c", .02)


def seesaw():
    p = parts["Plank"]
    for i in range(6):
        p.box(-2.7 + i * .9 + .005, -1.8 + i * .9 - .005, -.5, .5, 0, .14, "gloss", (RED, YELLOW)[i % 2], .02)
    for s in (-1, 1):
        p.pipe([(s * 2.1, -.28, .13), (s * 2.1, -.28, .42), (s * 2.1, .28, .42), (s * 2.1, .28, .13)], .035, "gloss", BLUE, 8)
    f = parts["Foot"]
    f.cyl((0, -.42, .31), (0, .42, .31), .30, "gloss", BLUE, 28)
    for s in (-1, 1):
        f.cyl((0, s * .42, .31), (0, s * .52, .31), .31, "gloss", YELLOW, 28)
    f.box(-.55, .55, -.5, .5, -.3, .05, "gloss", GREEN, .02)


def domino():
    for name, col in (("Red", RED), ("Yellow", YELLOW), ("Green", GREEN), ("Blue", BLUE), ("Pink", PINK)):
        d = parts["Domino" + name]
        d.box(-.17, .17, -.6, .6, 0, 2.4, "gloss", col, .05)
        dots = {"Red": (1, 4), "Yellow": (2, 5), "Green": (3, 3), "Blue": (4, 1), "Pink": (5, 2)}[name]
        grid = {1: [(0, 0)], 2: [(-1, -1), (1, 1)], 3: [(-1, -1), (0, 0), (1, 1)], 4: [(-1, -1), (1, 1), (-1, 1), (1, -1)], 5: [(-1, -1), (1, 1), (-1, 1), (1, -1), (0, 0)]}
        for s in (-1, 1):
            d.box(s * .17, s * .176, -.5, .5, 1.175, 1.225, "gloss", CAP, 0)
            for half, n in zip((.6, 1.8), dots):
                for a, b in grid[n]:
                    d.cyl((s * .165, a * .3, half + b * .32), (s * .178, a * .3, half + b * .32), .115, "gloss", CAP, 16)


def brick():
    for name, col, soft in (("Red", RED, "#f2665d"), ("Yellow", YELLOW, "#ffdf6e"), ("Blue", BLUE, "#5c9cf0"), ("Green", GREEN, "#66cf83")):
        b = parts["Brick" + name]
        b.box(-.6, .6, -.3, .3, 0, .6, "gloss", col, .04)
        for s in (-1, 1):
            b.box(-.5, .5, s * .3, s * .306, .1, .5, "gloss", soft, 0)
            star(b, (0, s * .305, .3), .17, CAP, s, "gloss", .006)
            b.box(s * .6, s * .606, -.2, .2, .1, .5, "gloss", soft, 0)


def arch():
    t = parts["Arch"]
    w, h = 3.5, 4.6
    for s in (-1, 1):
        for k in range(6):
            t.cyl((0, s * w, -.6 if k == 0 else k * .72 - .0), (0, s * w, (k + 1) * .72), .24, "gloss", RED if k % 2 else CAP, 20)
        t.lathe([(.55, -.5), (.55, .12), (.42, .22), (.0, .22)], "gloss", BLUE, 24, (0, s * w, 0))
        t.ball((0, s * w, h + .28), .32, "gloss", YELLOW, 16, 9)
        # flags
        for x, c in ((-.0, GREEN),):
            t.cyl((x, s * w, h + .4), (x, s * w, h + 1.9), .035, "steel", "#d5dade", 8)
            n = 10
            P = np.array([[(x - i * .12, s * w + .06 * math.sin(i * .9), h + 1.85 - j * .7 + (.14 if j else -.14) * i / n) for j in range(2)] for i in range(n + 1)])
            t.sheet(P, "fabric", c, two=True)
    nx, nz, side = 20, 4, .35
    for i in range(nx):
        for k in range(nz):
            t.box(-.09, .09, -w + i * side, -w + (i + 1) * side, h - 1.4 + k * side, h - 1.4 + (k + 1) * side, "gloss", "#15181d" if (i + k) % 2 else CAP, 0)
    for z in (h - 1.46, h + .0):
        t.box(-.13, .13, -w, w, z, z + .07, "gloss", YELLOW, .01)


def rockets():
    t = parts["Rockets"]
    t.box(-.42, .42, -.42, .42, 0, .42, "gloss", "#6a35b8", .03)
    for s in (-1, 1):
        star(t, (0, s * .42, .21), .16, YELLOW, s, "gloss", .015)
        t.box(s * .42, s * .43, -.3, .3, .12, .3, "gloss", YELLOW, 0)
    for (x, y), c, z in (((-.22, -.2), RED, .95), ((.2, -.22), YELLOW, 1.15), ((0, .02), BLUE, 1.45), ((-.2, .22), GREEN, 1.1), ((.22, .2), PINK, .98)):
        t.cyl((x, y, .36), (x, y, z), .085, "gloss", c, 14)
        t.cyl((x, y, z - .28), (x, y, z - .2), .09, "gloss", CAP, 14)
        t.cyl((x, y, z), (x, y, z + .22), .11, "gloss", CAP if c != YELLOW else RED, 14, r2=.004)


def toybox():
    """The box itself: wide open, with everything sticking out of it."""
    t = parts["Box"]
    w, d, h = 1.5, 1.0, 1.0
    t.box(-d, d, -w, w, 0, .12, "gloss", BLUE, .03)
    for s in (-1, 1):
        t.box(s * d, s * (d - .12), -w, w, .05, h, "gloss", BLUE, .03)
        t.box(-d, d, s * w, s * (w - .12), .05, h, "gloss", BLUE, .03)
        t.box(s * (d + .03), s * (d - .15), -w - .03, w + .03, h - .12, h + .03, "gloss", YELLOW, .03)
        t.box(-d - .03, d + .03, s * (w + .03), s * (w - .15), h - .12, h + .03, "gloss", YELLOW, .03)
        star(t, (0, s * w, .48), .3, YELLOW, s, "gloss", .03)
    one = Part()
    o = []
    for i in range(10):
        a, q = math.pi / 2 + i * math.pi / 5, .36 if i % 2 == 0 else .16
        o.append((math.cos(a) * q, math.sin(a) * q))
    one.plate(np.array(o), (), .04, .04, "gloss", YELLOW)
    front = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])
    t.put(one, [(d, 0, .46)], R=front)
    # its lid, thrown back
    lid = Part()
    lid.box(0, 2 * d, -w, w, 0, .14, "gloss", "#3f8af0", .04)
    lid.box(.25, 2 * d - .25, -w + .25, w - .25, -.02, 0, "gloss", "#8cc0ff", 0)
    t.put(lid, [(-d, 0, h)], R=roty(math.radians(-112)))
    t.box(-.8, .8, -1.3, 1.3, .1, .78, "fabric", "#24406e", 0)
    # what is in it
    t.put(parts["DominoYellow"], [(.1, -.95, .55)], R=rotx(.25) @ roty(.12), scale=.5)
    t.put(parts["DominoPink"], [(-.15, -.45, .6)], R=rotx(-.1), scale=.5)
    t.put(parts["BrickRed"], [(.35, .05, .78)], yaw=.9, scale=.75)
    t.put(parts["BrickGreen"], [(.25, .25, 1.18)], yaw=.2, scale=.6)
    t.lathe([(.0, 0), (.28, .1), (.43, .3), (.5, .5), (.43, .72), (.28, .9), (0, 1.0)], "gloss", "#ff5a36", 20, (0, .95, .68))
    for k in range(3):
        a = k * 2 * PI / 3
        t.lathe([(.0, -.005), (.285, .095), (.437, .3), (.507, .5), (.437, .72), (.285, .905), (0, 1.005)], "gloss", CAP, 4, (0, .95, .68), turn=(a, a + .62))


def make():
    ramp("Ramp", 6.0, 1.6, 1.75, BLUE, "#d9b06c", 2, RED)
    ramp("High", 15.0, 5.0, 3.2, RED, "#d9b06c", 4, BLUE)
    track(); bend(); loop(); boost(); jump(); seesaw(); domino(); brick(); arch(); rockets(); toybox()


# ================================================================== pictures
def ready(name):
    """One of the toys that were there already."""
    root = next(b / "Art" / "Ready" for b in HERE.parents if (b / "Art" / "Ready" / ("SM_%s.fbx" % name)).exists())
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(root / ("SM_%s.fbx" % name)))
    new = [o for o in bpy.data.objects if o not in before and o.type == "MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    for o in new:
        o.select_set(True)
        for m in o.data.materials:
            c = m.name.split(".")[0].split("_")[-1]
            if len(c) == 6:
                m.use_nodes = True
                b = m.node_tree.nodes.get("Principled BSDF")
                lin = [pow(int(c[i:i + 2], 16) / 255., 2.2) for i in (0, 2, 4)]
                for l in list(b.inputs["Base Color"].links):
                    m.node_tree.links.remove(l)
                b.inputs["Base Color"].default_value = (*lin, 1)
                b.inputs["Roughness"].default_value = .35
    bpy.context.view_layer.objects.active = new[0]
    if len(new) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return o


def icons():
    obs = export("Build", parts, origins, fbx=False)
    old = {n: ready(n) for n in ("Crate", "Barrel", "Tyre", "Bale", "BeachBall", "Pin")}
    for o in bpy.data.objects:
        if o.type == "MESH":
            o.hide_render = True
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.render.film_transparent = True
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.exposure = 0
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (.86, .93, 1, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = .75
    for e, r in ((2.6, (48, 0, 150)), (.8, (60, 0, 20))):
        sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
        sun.data.energy = e
        sun.data.angle = .2
        sun.rotation_euler = [math.radians(v) for v in r]
        sc.collection.objects.link(sun)
    cam = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.lens = 60
    sc.render.resolution_x = sc.render.resolution_y = 360
    sc.cycles.samples = 48
    sc.cycles.use_denoising = True
    out = next(b for b in HERE.parents if (b / "Source").exists()) / "Art" / "Raw" / "Bouw"
    out.mkdir(parents=True, exist_ok=True)

    def photo(name, things, look_from=(-1.0, .9, .62), tight=1.0):
        """things: (object, x, y, z, yaw, scale[, pitch]). The camera goes as far back as they ask."""
        made = []
        lo, hi = np.full(3, 1e9), np.full(3, -1e9)
        from mathutils import Euler
        pts = []
        for th in things:
            ob, x, y, z, yaw, size = th[:6]
            c = place(ob, x, y, z, yaw, copy=True)
            c.hide_render = False
            c.scale = (size,) * 3
            if len(th) > 6:
                c.rotation_euler = Euler((0, -th[6], -yaw), "XYZ")
            made.append(c)
        bpy.context.view_layer.update()
        for c in made:
            for k in c.bound_box:
                pts.append(c.matrix_world @ Vector(k))
        centre = sum(pts, Vector()) / len(pts)
        lo = Vector([min(p[i] for p in pts) for i in range(3)])
        hi = Vector([max(p[i] for p in pts) for i in range(3)])
        centre = (lo + hi) / 2
        d = Vector((look_from[0], -look_from[1], look_from[2])).normalized()
        q = (-d).to_track_quat("-Z", "Y")
        inv = q.to_matrix().inverted()
        half = math.tan(cam.data.angle / 2) * .94 * tight
        back = max(max(abs((inv @ (p - centre)).x), abs((inv @ (p - centre)).y)) / half + (inv @ (p - centre)).z for p in pts)
        cam.location = centre + d * back
        cam.rotation_euler = q.to_euler()
        cam.data.clip_end = 500
        sc.render.filepath = str(out / (name + ".png"))
        bpy.ops.render.render(write_still=True)
        for c in made:
            bpy.data.objects.remove(c)
        print("ICON", name, flush=True)

    o = obs
    photo("Domino", [(o["DominoRed"], 0, 0, 0, 0, .7), (o["DominoYellow"], 1.0, 0, 0, 0, .7), (o["DominoGreen"], 2.0, 0, 0, 0, .7), (o["DominoBlue"], 3.0, 0, 0, 0, .7)], (-.75, .95, .45))
    photo("Ramp", [(o["Ramp"], 0, 0, 0, 0, 1)], (-1, .85, .5))
    photo("High", [(o["High"], 0, 0, 0, 0, 1)], (-.7, 1.1, .42))
    photo("Crate", [(old["Crate"], 0, 0, 0, .0, 1)])
    photo("Barrel", [(old["Barrel"], 0, 0, 0, 0, 1)], (-1, .9, .5))
    photo("Tyre", [(old["Tyre"], 0, 0, 0, 0, 1), (old["Tyre"], .12, .08, .26, 0, 1)], (-1, .9, .6))
    photo("Bale", [(old["Bale"], 0, 0, 0, 0, 1)], (-.7, 1, .55))
    photo("Beach", [(old["BeachBall"], 0, 0, 0, .4, 1)], (-1, .9, .5))
    photo("Giant", [(old["BeachBall"], 0, 0, 0, .4, 3), (old["Crate"], -1.9, 1.5, 0, .3, .9)], (-1, .9, .35))
    photo("Pins", [(old["Pin"], r * .9, (k - r * .5) * 1.05, 0, 0, 1.15) for r in range(4) for k in range(r + 1)], (-1, .25, .42))
    photo("Track", [(o["Track"], 0, 0, 0, 0, 1)], (-.8, .8, .62))
    photo("Bend", [(o["Bend"], 0, 0, 0, 0, 1)], (-.35, -.7, 1.0))
    photo("Loop", [(o["Loop"], 0, 0, 0, 0, 1)], (-.55, 1.1, .3))
    photo("Boost", [(o["Boost"], 0, 0, 0, 0, 1)], (-.8, .7, .8))
    photo("Jump", [(o["Jump"], 0, 0, 0, 0, 1)], (-.8, .8, .62))
    tilt = -math.asin(.64 / 2.7)
    photo("Seesaw", [(o["Plank"], 0, 0, .62, 0, 1, tilt), (o["Foot"], 0, 0, 0, 0, 1)], (-.3, 1, .4))
    bricks = [o["BrickRed"], o["BrickYellow"], o["BrickBlue"], o["BrickGreen"]]
    photo("Tower", [(bricks[(r + k * 2) % 4], (.303 if k else -.303) if r % 2 else 0, 0 if r % 2 else (.303 if k else -.303), r * .6, PI / 2 if r % 2 else 0, 1) for r in range(8) for k in range(2)], (-1, .75, .35))
    photo("Wall", [(bricks[(r + k) % 4], 0, (k - (3 - (r & 1)) * .5) * 1.205, r * .6, PI / 2, 1) for r in range(5) for k in range(4 - (r & 1))], (-1, .45, .35))
    photo("Arch", [(o["Arch"], 0, 0, 0, 0, 1)], (-1, .42, .25))
    photo("Rockets", [(o["Rockets"], 0, 0, 0, .4, 1)], (-1, .5, .45))
    photo("Box", [(o["Box"], 0, 0, 0, 0, 1)], (1, .55, .62))


def shots():
    obs = export("Build", parts, origins, fbx=False)
    for ob in bpy.data.objects:
        if ob.name.startswith("SM_Build"):
            ob.location = (0, 3000, 0)
    stage(-.02)
    place(obs["Loop"], 0, 0, 0)
    for k in range(2):
        place(obs["Track"], -17 - 8 * k, LANE, 0, copy=True)
    place(obs["Boost"], -17, LANE, DECK)
    place(obs["Bend"], 13 + BEND * math.sin(TURN / 2), -LANE + BEND * (1 - math.cos(TURN / 2)), 0, TURN / 2)
    place(obs["High"], -12, 16, 0)
    place(obs["Ramp"], 8, 16, 0)
    place(obs["Arch"], -33, LANE, 0)
    place(obs["Jump"], 14, 14, 0)
    place(obs["Rockets"], 11, 12, 0)
    place(obs["Box"], 0, 24, 0, PI / 2)
    cols = ["Red", "Yellow", "Green", "Blue", "Pink"]
    for k in range(14):
        place(obs["Domino" + cols[k % 5]], -12 + k * 1.02, 22, 0, 0, copy=True).scale = (.7,) * 3
    for r in range(8):
        for k in range(2):
            place(obs["Brick" + ["Red", "Yellow", "Blue", "Green"][(r + k * 2) % 4]], 8 + ((.303 if k else -.303) if r % 2 else 0), 23 + (0 if r % 2 else (.303 if k else -.303)), r * .6, PI / 2 if r % 2 else 0, copy=True)
    out = next(b for b in HERE.parents if (b / "Source").exists()) / "shots" / "blender"
    shoot(out / "track.png", (-34, 26, 11), (-4, 2, 5), 28, samples=20)
    shoot(out / "toys.png", (-3, 33, 4), (1, 20, 1.4), 32, samples=20)


make()
if "fbx" in argv:
    export("Build", parts, origins, fbx=True)
if "icons" in argv:
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob)
    icons()
if "shots" in argv:
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob)
    shots()
if not argv:
    export("Build", parts, origins, fbx=False)
