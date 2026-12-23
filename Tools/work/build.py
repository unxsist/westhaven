"""The work machines, in Blender: an excavator, the bodies of a garbage truck, a tipper and a flat lorry (they stand on the
Scania of the fleet), a mobile crane, a plough, a bale wagon, and what they work with.
usage: blender -b --python build.py -- [fbx] [shots]
fbx: write Art/Work/*.fbx and stats.json. shots: photographs in work/speel/werk/shots/art.
Game axes, metres: +x is the nose, +y the right-hand side. Everything that turns is its own part with its pin at the origin.
The measures stand in Source/Eiland/IslandWork.h as well."""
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
YEL, ANTH, IRON, MID, HOSE, CHROME, SAND = "#f7b21a", "#2b2e32", "#3a3d41", "#6c7176", "#141517", "#d9dde0", "#d9b673"
GRN, LIME, WHT, SIGNAL = "#1f8a4c", "#b9d532", "#f3f5f4", "#ff5a14"
XZ = np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]])          # an outline in (x, z), thick along y
YZ = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])           # an outline in (y, z), thick along x


def inset(r, d):
    """The outline moved inwards by d (counter-clockwise outlines, not too sharp)."""
    r = np.asarray(r, float)
    e = unit(np.roll(r, -1, 0) - r)
    n = np.stack([-e[:, 1], e[:, 0]], 1)
    a, b = np.roll(n, 1, 0), n
    k = 1.0 + np.sum(a * b, 1)
    return r + (a + b) * (d / np.maximum(k, .35))[:, None]


def slab(part, out, y0, y1, mat="gloss", col=WHITE, bev=.03, R=XZ):
    """A plate with the side view `out` (x, z) from y0 to y1, its edges broken."""
    out = np.asarray(out, float)
    if area(out) < 0:
        out = out[::-1]
    w0, w1 = (-y1, -y0) if R is XZ else (y0, y1)
    p = Part()
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    bev = min(bev, (w1 - w0) * .4)
    ins = inset(out, bev) if bev else out
    t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in ins]]))
    q = ins[t]
    s = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
    t[s < 0] = t[s < 0][:, ::-1]
    t = t[np.abs(s) > 1e-9]
    n = len(out)
    p.add(mat, np.column_stack([ins, np.full(n, w1)]), t, None, None, col)
    p.add(mat, np.column_stack([ins, np.full(n, w0)]), t[:, ::-1], None, None, col)
    i = np.arange(n)
    j = (i + 1) % n
    rings = [(ins, w0), (out, w0 + bev), (out, w1 - bev), (ins, w1)] if bev else [(out, w0), (out, w1)]
    for (a, za), (b, zb) in zip(rings[:-1], rings[1:]):
        P = np.concatenate([np.column_stack([a, np.full(n, za)]), np.column_stack([b, np.full(n, zb)])])
        T = np.concatenate([np.stack([i, j, j + n], 1), np.stack([i, j + n, i + n], 1)])
        p.add(mat, P, T, None, None, col)
    part.put(p, R=R)
    return part


def rbox(part, x0, x1, y0, y1, z0, z1, r, mat="gloss", col=WHITE, n=4, top=True):
    """A box whose upright corners are round, with broken edges above and below."""
    pts = []
    r = min(r, (x1 - x0) * .49, (y1 - y0) * .49)
    for cx, cy, a0 in ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180), (x1 - r, y0 + r, 270)):
        for i in range(n + 1):
            a = math.radians(a0 + 90 * i / n)
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    slab(part, pts, z0, z1, mat, col, .03, R=np.eye(3))
    return part


def pin(part, x, z, y0, y1, r=.09, col=IRON):
    part.cyl((x, y0, z), (x, y1, z), r, "steel", col, 14)
    for y, s in ((y0, -1), (y1, 1)):
        part.cyl((x, y, z), (x, y + s * .03, z), r * 1.45, "steel", MID, 14)


def lampbox(part, x, y, z, dx=.06, s=.16, col="#fff3d0", back=False):
    part.box(x - .07, x + .03, y - s * .7, y + s * .7, z - s * .55, z + s * .55, "paint", ANTH, .015)
    a, b = (x + .03, x + .045) if not back else (x - .085, x - .07)
    part.box(a, b, y - s * .55, y + s * .55, z - s * .4, z + s * .4, "lamp", col, 0)


def beacon(part, x, y, z):
    part.cyl((x, y, z), (x, y, z + .05), .11, "paint", ANTH, 14)
    part.lathe([(.09, .05), (.09, .15), (.07, .2), (.001, .22)], "lamp", "#ff9a1c", 14, at=(x, y, z))


def hose(part, pts, r=.028, col=HOSE):
    """A hose through points, rounded."""
    pts = np.asarray(pts, float)
    t = np.linspace(0, len(pts) - 1, (len(pts) - 1) * 6 + 1)
    out = []
    for v in t:
        i = min(int(v), len(pts) - 2)
        f = v - i
        p0, p1, p2, p3 = pts[max(i - 1, 0)], pts[i], pts[i + 1], pts[min(i + 2, len(pts) - 1)]
        out.append(.5 * ((2 * p1) + (p2 - p0) * f + (2 * p0 - 5 * p1 + 4 * p2 - p3) * f * f + (3 * p1 - p0 - 3 * p2 + p3) * f ** 3))
    part.pipe(out, r, "rubber", col, 7)


def rail_(part, pts, r=.022, col=YEL):
    part.pipe(pts, r, "paint", col, 7)


def stripes(part, x, y0, y1, z0, z1, n=7, thick=.012, back=True):
    """A red and white warning board across the back."""
    part.box(x - thick, x, y0, y1, z0, z1, "paint", WHT, 0)
    w = (y1 - y0) / n
    for i in range(n):
        if i % 2 == 0:
            a = y0 + i * w
            part.box(x - thick * 1.6, x - thick, a, a + w, z0, z1, "glowpaint", "#e02a1e", 0)


def louvres(part, x0, x1, y, z0, z1, n, side, col=ANTH):
    for i in range(n):
        z = z0 + (z1 - z0) * (i + .5) / n
        part.box(x0, x1, y - .015, y + .03 if side > 0 else y + .015, z - .02, z + .02, "paint", col, 0)


def glasspane(part, a, b, c, d, col="#0f1a22"):
    """A dark pane through four corners, both sides."""
    P = np.array([a, b, c, d], float)
    T = np.array([(0, 1, 2), (0, 2, 3)])
    part.add("darkglass", P, T, None, None, col)
    part.add("darkglass", P, T[:, ::-1], None, None, col)


def cab(part, x0, x1, y0, y1, z0, z1, lean=.25, col=YEL, roof=WHT):
    """A cabin of posts and big panes: you see a seat and levers through it. The nose leans by `lean`."""
    o = [(x0, z0), (x1, z0), (x1 + .02, z0 + (z1 - z0) * .42), (x1 - lean, z1), (x0, z1)]
    h = z1 - z0
    # floor, sill, roof
    part.box(x0, x1, y0, y1, z0 - .06, z0 + .1, "paint", ANTH, .02)
    rbox(part, x0 - .04, x1 - lean + .1, y0 - .03, y1 + .03, z1 - .02, z1 + .12, .12, "gloss", roof)
    for s, y in ((-1, y0), (1, y1)):
        ya, yb = (y, y + .07) if s < 0 else (y - .07, y)
        for (ax, az), (bx, bz) in (((x1 - .05, z0), (x1 - .03, z0 + h * .42)), ((x1 - .03, z0 + h * .42), (x1 - lean - .05, z1)),
                                   ((x0 + .05, z0), (x0 + .05, z1)), ((x0 + (x1 - x0) * .46, z0), (x0 + (x1 - x0) * .46, z1))):
            part.cyl((ax, (ya + yb) / 2, az), (bx, (ya + yb) / 2, bz), .045, "gloss", col, 8)
        part.box(x0, x1 - .03, ya, yb, z0 + .08, z0 + h * .3, "gloss", col, .015)
        m = y + s * .004
        glasspane(part, (x0 + .05, m, z0 + h * .3), (x1 - .04, m, z0 + h * .3), (x1 - lean * .95 - .05, m, z1), (x0 + .05, m, z1))
    glasspane(part, (x1 - .01, y0 + .05, z0 + .1), (x1 - .01, y1 - .05, z0 + .1), (x1 + .0, y1 - .05, z0 + h * .42), (x1 + .0, y0 + .05, z0 + h * .42))
    glasspane(part, (x1 + .0, y0 + .05, z0 + h * .42), (x1 + .0, y1 - .05, z0 + h * .42), (x1 - lean, y1 - .05, z1), (x1 - lean, y0 + .05, z1))
    glasspane(part, (x0, y0 + .05, z0 + h * .35), (x0, y1 - .05, z0 + h * .35), (x0, y1 - .05, z1), (x0, y0 + .05, z1))
    part.box(x0 - .02, x0 + .04, y0, y1, z0, z0 + h * .35, "gloss", col, .015)
    # wiper, mirror, grab rail
    part.cyl((x1 + .03, y0 + .3, z0 + h * .42), (x1 - lean * .6 + .03, y0 + .55, z0 + h * .78), .012, "rubber", HOSE, 6)
    for s, y in ((-1, y0),):
        part.pipe([(x1 - .05, y, z0 + h * .75), (x1 + .18, y - .16, z0 + h * .8)], .014, "paint", HOSE, 6)
        part.box(x1 + .13, x1 + .2, y - .3, y - .1, z0 + h * .6, z0 + h * .84, "paint", HOSE, .02)
        part.pipe([(x0 + .5, y - .0, z0 + h * .3), (x0 + .5, y - .07, z0 + h * .36), (x0 + .5, y - .07, z0 + h * .72), (x0 + .5, y, z0 + h * .78)], .014, "steel", MID, 6)


def ram(name, barrel, rod, r=.11, col=YEL):
    """A hydraulic ram in two parts, each with its eye at the origin and lying along +x. `barrel`, `rod`: their lengths."""
    b = parts[name + "Barrel"]
    b.cyl((.1, 0, 0), (barrel, 0, 0), r, "gloss", col, 16)
    b.cyl((barrel, 0, 0), (barrel + .06, 0, 0), r * 1.12, "steel", MID, 16)
    b.cyl((.1, 0, 0), (.16, 0, 0), r * 1.08, "steel", MID, 16)
    b.cyl((0, -r * .9, 0), (0, r * .9, 0), r * .95, "steel", IRON, 14)
    b.pipe([(.25, 0, r), (.25, 0, r + .05), (barrel - .1, 0, r + .05), (barrel - .1, 0, r)], r * .16, "steel", MID, 6)
    d = parts[name + "Rod"]
    d.cyl((.1, 0, 0), (rod, 0, 0), r * .55, "steel", CHROME, 14)
    d.cyl((0, -r * .8, 0), (0, r * .8, 0), r * .9, "steel", IRON, 14)


# ================================================================== the excavator
def digger():
    b = parts["DiggerBase"]
    # between the tracks
    rbox(b, -1.0, 1.0, -.78, .78, .42, .86, .2, "paint", IRON)
    for s in (-1, 1):
        for x in (-.9, .9):
            slab(b, [(x - .32, .4), (x + .32, .4), (x + .22, .82), (x - .22, .82)], s * .55 if s > 0 else -1.12, 1.12 if s > 0 else -.55, "paint", IRON, .03)
    b.cyl((0, 0, .84), (0, 0, 1.02), .72, "steel", MID, 32)
    b.cyl((0, 0, .98), (0, 0, 1.06), .78, "paint", ANTH, 32)
    for s in (-1, 1):
        y = s * 1.3
        # the frame inside a track, the wheels it runs over, and steps
        out = [(-1.75, .3), (1.75, .3), (1.95, .5), (1.75, .72), (-1.75, .72), (-1.95, .5)]
        slab(b, out, y - .17, y + .17, "gloss", YEL, .03)
        slab(b, [(-.7, .7), (.7, .7), (.6, .82), (-.6, .82)], y - .22, y + .3 if s > 0 else y + .22, "gloss", YEL, .02)
        for x in (-2.0, 2.0):
            b.cyl((x, y - .13, .5), (x, y + .13, .5), .39, "steel", IRON, 22)
            b.cyl((x, y + s * .13, .5), (x, y + s * .21, .5), .23, "gloss", YEL, 18)
            b.cyl((x, y + s * .21, .5), (x, y + s * .24, .5), .1, "steel", MID, 12)
            for k in range(8):
                a = k * PI / 4
                b.cyl((x + .16 * math.cos(a), y + s * .2, .5 + .16 * math.sin(a)), (x + .16 * math.cos(a), y + s * .225, .5 + .16 * math.sin(a)), .022, "steel", MID, 6)
        for i in range(7):
            x = -1.38 + i * .46
            b.cyl((x, y - .2, .22), (x, y + .2, .22), .13, "steel", IRON, 14)
            b.cyl((x, y + s * .2, .22), (x, y + s * .23, .22), .06, "steel", MID, 10)
        for x in (-.7, .7):
            b.cyl((x, y - .14, .83), (x, y + .14, .83), .08, "steel", IRON, 12)
    # one link of a track: the plate with three ribs, its upper side is the inside
    t = parts["DiggerShoe"]
    t.box(-.088, .088, -.31, .31, -.028, .0, "steel", "#4a4642", .006)
    for x in (-.06, .0, .06):
        t.box(x - .011, x + .011, -.31, .31, -.062, -.026, "steel", "#6b6762", .004)
    for y in (-.1, .1):
        t.box(-.1, .1, y - .03, y + .03, .0, .06, "steel", "#34322f", .008)

    h = parts["DiggerHouse"]                 # origin: the middle of the turning ring, 1.05 above the ground
    slab(h, [(-1.95, .1), (1.45, .1), (1.45, .34), (-1.95, .34)], -1.24, 1.24, "paint", ANTH, .03)
    # engine bay with the round counterweight behind it
    pts = [(-2.55 + .42 - .42 * math.sin(a), 1.28 * math.sin((a - PI / 4) * 2) if False else 0) for a in (0,)]
    out = [(-1.75, -1.3)]
    for i in range(13):
        a = -PI / 2 + PI * i / 12
        out.append((-1.95 - .62 * math.cos(a), 1.3 * math.sin(a)))
    out += [(-1.75, 1.3)]
    slab(h, out, .16, 1.22, "gloss", ANTH, .07, R=np.eye(3))
    slab(h, inset(np.array(out)[::-1] if area(np.array(out)) < 0 else out, .05), 1.2, 1.34, "gloss", YEL, .05, R=np.eye(3))
    rbox(h, -1.8, -.35, -1.26, 1.26, .34, 1.42, .1, "gloss", YEL)
    rbox(h, -.4, .62, .34, 1.26, .34, 1.2, .1, "gloss", YEL)
    h.box(-1.65, -.5, -1.15, 1.15, 1.42, 1.5, "paint", ANTH, .03)
    for i in range(8):
        h.box(-1.55 + i * .13, -1.49 + i * .13, -.9, .9, 1.5, 1.52, "steel", "#1c1e20", 0)
    for s in (-1, 1):
        louvres(h, -1.6, -.75, s * 1.27, .6, 1.15, 7, s)
        h.box(-.68, -.42, s * 1.262 - .012, s * 1.262 + .012, .5, 1.3, "paint", "#e0a012", 0)
        h.box(-2.35, -1.95, s * 1.02 - .02, s * 1.02 + .02, .55, .62, "lamp", "#ff2a1a", 0)
    stripes(h, -2.565, -.62, .62, .4, .58, 7)
    h.cyl((-1.1, .75, 1.5), (-1.1, .75, 1.98), .07, "steel", "#4c4f52", 12)
    h.pipe([(-1.1, .75, 1.95), (-1.1, .75, 2.05), (-1.22, .75, 2.12)], .06, "steel", "#2a2b2d", 10)
    h.cyl((-.95, -.55, 1.5), (-.95, -.55, 1.72), .14, "paint", ANTH, 16)
    rail_(h, [(-.4, 1.18, 1.2), (-.4, 1.18, 1.62), (.5, 1.18, 1.62), (.5, 1.18, 1.2)])
    rail_(h, [(-1.7, 1.18, 1.42), (-1.7, 1.18, 1.82), (-.6, 1.18, 1.82), (-.6, 1.18, 1.42)])
    rail_(h, [(-1.7, -1.18, 1.42), (-1.7, -1.18, 1.82), (-.6, -1.18, 1.82), (-.6, -1.18, 1.42)])
    for i in range(3):
        h.box(.64 + i * .0, .9, .5, 1.2, .16 + i * .26, .2 + i * .26, "steel", IRON, .01)
    lampbox(h, .66, .8, .95)
    cab(h, -.3, 1.45, -1.26, -.28, .34, 1.98, .3)
    lampbox(h, 1.2, -1.08, 2.13), lampbox(h, 1.2, -.46, 2.13)
    beacon(h, .1, -.77, 2.1)
    # seat, levers and somebody's cap on the hook: seen through the panes
    h.box(.1, .55, -1.0, -.54, .55, .75, "fabric", "#26292c", .05)
    h.box(.08, .2, -1.0, -.54, .75, 1.35, "fabric", "#26292c", .05)
    # the foot of the boom: two cheeks, with the pin at (.55, .06, .62)
    for y in (-.22, .28):
        slab(h, [(-.1, .3), (1.2, .3), (1.2, .42), (.75, .8), (.4, .8)], y - .05, y + .05, "gloss", YEL, .02)
    pin(h, .55, .62, -.3, .4)
    pin(h, 1.08, .42, -.3, .4, .07)

    # the boom, bent in the middle: its tip at (5.3, 0, 0)
    b = parts["DiggerBoom"]
    up = [(-.16, .12), (.1, .24), (1.4, .86), (2.35, 1.16), (2.95, 1.14), (4.2, .62), (5.3, .17), (5.46, .05)]
    dn = [(5.42, -.12), (5.2, -.16), (4.1, .14), (2.95, .5), (2.4, .52), (1.5, .3), (.15, -.17), (-.12, -.14)]
    slab(b, up + dn, -.19, .19, "gloss", YEL, .035)
    for y in (-.205, .205):
        slab(b, [(1.0, .42), (2.2, .86), (2.2, .98), (1.0, .55)], y - .008, y + .008, "paint", ANTH, 0)
    b.cyl((0, -.21, 0), (0, .21, 0), .19, "steel", IRON, 18)
    for y in (-.2, .2):
        slab(b, [(1.95, .3), (2.35, .3), (2.5, .62), (1.9, .62)], y - .03, y + .03, "gloss", YEL, .01)      # the eyes of the two boom rams
        slab(b, [(2.5, 1.06), (2.95, 1.06), (2.82, 1.42), (2.62, 1.42)], y - .03 if y < 0 else y - .03, y + .03, "gloss", YEL, .01)
    pin(b, 2.15, .42, -.34, .34, .07)
    pin(b, 2.72, 1.33, -.25, .25, .06)
    pin(b, 5.3, 0, -.27, .27, .085)
    for y in (-.23, .23):
        slab(b, [(5.02, -.1), (5.42, -.14), (5.5, .04), (5.36, .16), (5.02, .24)], y - .03, y + .03, "gloss", YEL, .012)
    for y in (-.08, .0, .08):
        hose(b, [(.3, y, .42), (1.4, y, .98), (2.4, y, 1.26), (3.0, y, 1.24), (4.2, y, .74), (5.0, y, .42)], .025)
    for x, z in ((1.4, .9), (4.2, .66)):
        b.box(x - .04, x + .04, -.14, .14, z, z + .12, "steel", MID, .01)
    b.box(3.5, 3.62, -.3, -.19, .78, .92, "paint", ANTH, .02)
    b.box(3.62, 3.635, -.29, -.2, .79, .91, "lamp", "#fff3d0", 0)

    # the stick: hangs from the tip, the pin of the bucket at (2.8, 0, 0); behind the pin the lever of its ram
    s = parts["DiggerStick"]
    slab(s, [(-.75, .3), (-.2, .36), (.35, .34), (2.6, .14), (2.9, .1), (2.93, -.08), (2.6, -.13), (.2, -.17), (-.12, -.16), (-.86, .12)], -.155, .155, "gloss", YEL, .03)
    s.cyl((0, -.18, 0), (0, .18, 0), .16, "steel", IRON, 16)
    pin(s, -.74, .2, -.2, .2, .06)
    pin(s, .55, .46, -.17, .17, .055)
    for y in (-.13, .13):
        slab(s, [(.3, .28), (.85, .26), (.62, .54), (.48, .54)], y - .03, y + .03, "gloss", YEL, .01)
    pin(s, 2.8, 0, -.24, .24, .07)
    pin(s, 2.35, .04, -.2, .2, .05)
    for y in (-.05, .05):
        hose(s, [(-.3, y, .42), (.1, y, .44), (.5, y, .38)], .022)

    # the bucket: open towards +x when the stick hangs straight; its pin at the origin, its teeth at (1.35, 0, -.35)
    k = parts["DiggerBucket"]
    W = .78
    c = [(.02, .2), (.18, .1), (.2, -.62), (.32, -.98), (.58, -1.2), (.9, -1.22), (1.3, -1.0), (1.42, -.82)]
    # shell: the curve with a thickness, then two side plates
    cc = np.array([(-.1, .12), (-.12, -.62), (.06, -1.0), (.36, -1.22), (.7, -1.26), (1.36, -1.02)])
    inner = cc + np.array([(.06, -.02), (.06, .02), (.05, .05), (.03, .06), (.0, .06), (-.04, .05)])
    slab(k, np.concatenate([cc, inner[::-1]]), -W, W, "gloss", ANTH, .0)
    side = [(-.1, .12), (.12, .12), (.42, -.06), (1.1, -.62), (1.4, -.98), (1.36, -1.02), (.7, -1.26), (.36, -1.22), (.06, -1.0), (-.12, -.62)]
    for y in (-W, W):
        slab(k, side, y - .025, y + .025, "gloss", ANTH, .01)
    k.box(.02, .14, -W, W, .02, .14, "gloss", ANTH, .02)
    for i in range(5):
        y = -W + .08 + i * (2 * W - .16) / 4
        slab(k, [(1.28, -1.07), (1.38, -.96), (1.72, -.98), (1.74, -1.02)], y - .055, y + .055, "steel", "#b9bdc0", .012)
    for y in (-.2, .2):
        slab(k, [(-.14, .18), (.14, .18), (.2, -.1), (-.1, -.3), (-.34, .12), (-.3, .3), (-.2, .32)], y - .03, y + .03, "gloss", ANTH, .01)
    k.cyl((0, -.24, 0), (0, .24, 0), .11, "steel", MID, 14)
    pin(k, -.26, .22, -.25, .25, .05)
    # the sand in it
    l = parts["DiggerLoad"]
    g = np.zeros((9, 9, 3))
    for i in range(9):
        for j in range(9):
            u, v = i / 8, -1 + j / 4
            x = -.02 + u * 1.3
            base = .02 - 1.0 * u
            bump = .38 * math.sin(PI * min(1, max(0, u))) ** .7 * (1 - v * v) ** .5 if abs(v) < 1 else 0
            nx, nz = .62, .78
            g[i, j] = (x + nx * bump, v * (W - .04), base - .06 + nz * bump + .02 * math.sin(i * 2.3 + j * 1.7))
    l.sheet(g, "rock", SAND, None, True)
    l.sheet(g * [1, 1, 1] - [0, 0, .03], "rock", SAND, None, True, flip=True)
    for name in ("DiggerBucket", "DiggerLoad"):      # a backhoe digs towards the cab
        turned = Part().put(parts[name], scale=np.array([[-1.0, 1.0, 1.0]]))
        parts[name] = turned
    ram("Ram", 1.55, 1.62, .105, YEL)
    ram("RamS", 1.15, 1.25, .08, YEL)
    # the two links between bucket and ram
    q = parts["DiggerLink"]
    for y in (-.2, .2):
        slab(q, [(-.06, -.05), (.46, -.05), (.5, 0), (.46, .05), (-.06, .05)], y - .025, y + .025, "steel", IRON, .01)


# ================================================================== behind the cab of the Scania: garbage, tipper, flat
def garbage():
    b = parts["BinBody"]                     # hopper from .95 to -.35, the press box behind it to -3.3
    b.box(-3.4, .95, -.45, -.3, .78, 1.02, "steel", IRON, .02), b.box(-3.4, .95, .3, .45, .78, 1.02, "steel", IRON, .02)
    prof = [(-1.24, 1.0), (1.24, 1.0), (1.27, 1.3), (1.27, 3.1), (1.16, 3.42), (.85, 3.6), (-.85, 3.6), (-1.16, 3.42), (-1.27, 3.1), (-1.27, 1.3)]
    slab(b, prof, -3.3, -.45, "gloss", GRN, .05, R=YZ)
    for i in range(6):
        x = -3.1 + i * .5
        pr = [(y * 1.018, 1.0 + (z - 1.0) * 1.012) for y, z in prof]
        slab(b, pr, x - .05, x + .05, "gloss", "#19733f", .02, R=YZ)
    for s in (-1, 1):
        b.box(-3.15, -.5, s * 1.275 - .008, s * 1.275 + .008, 1.75, 2.0, "glowpaint", LIME, 0)
    # the hopper: walls only, so that he sees things fall in
    hp = [(-1.24, 1.0), (1.24, 1.0), (1.24, 3.3), (-1.24, 3.3)]
    for s in (-1, 1):
        slab(b, [(-.45, 1.0), (.62, 1.0), (.62, 3.3), (-.45, 3.45)], s * 1.22 - .035, s * 1.22 + .035, "gloss", GRN, .015)
        b.box(-.4, .56, s * 1.262 - .01, s * 1.262 + .01, 1.15, 2.6, "paint", "#19733f", 0)
        # the rails along which a bin goes up
        for x in (.68, .9):
            b.pipe([(x, s * 1.2, .95), (x, s * 1.2, 3.2), (x, s * 1.12, 3.55), (x, s * .9, 3.74)], .035, "steel", MID, 8)
    b.box(.55, .62, -1.24, 1.24, 1.0, 3.3, "gloss", GRN, .015)
    b.box(-.45, .6, -1.2, 1.2, 1.0, 1.5, "steel", "#26282a", .02)
    slab(b, [(-.45, 1.5), (.55, 1.5), (-.45, 2.5)], -1.18, 1.18, "steel", "#4a4d50", .01)
    for x in (.68, .9):
        b.cyl((x, -1.2, 3.2), (x, 1.2, 3.2), .03, "steel", MID, 8)
        b.cyl((x, -1.2, .95), (x, 1.2, .95), .04, "steel", MID, 8)
    for s in (-1, 1):
        b.box(-2.0, -.9, s * 1.16 - .1, s * 1.16 + .1, .5, .95, "paint", ANTH, .04)
        b.box(-3.35, -2.95, s * 1.2 - .02, s * 1.2 + .02, .55, 1.0, "rubber", HOSE, 0)
    beacon(b, -.2, .95, 3.42), beacon(b, -.2, -.95, 3.42)
    # the lid of the hopper: it slides back over the roof. Origin: its front edge
    l = parts["BinLid"]
    slab(l, [(-1.12, 0), (0, -.02), (0, .06), (-1.12, .1)], -1.2, 1.2, "gloss", LIME, .02)
    for y in (-.8, 0, .8):
        l.box(-1.05, -.06, y - .04, y + .04, .06, .12, "gloss", "#9db827", .01)
    # the tail: opens upwards about (-3.3, 0, 3.4)
    t = parts["BinTail"]
    slab(t, [(0, .05), (-.42, -.12), (-.86, -.8), (-.92, -1.7), (-.7, -2.38), (0, -2.4)], -1.24, 1.24, "gloss", GRN, .05)
    stripes(t, -.915, -1.1, 1.1, -1.95, -1.72, 11)
    t.box(-.94, -.9, -.9, .9, -1.45, -.95, "paint", WHT, .01)
    for s in (-1, 1):
        t.box(-.9, -.78, s * 1.05 - .1, s * 1.05 + .1, -2.3, -2.05, "paint", ANTH, .01)
        t.box(-.915, -.9, s * 1.05 - .08, s * 1.05 + .08, -2.27, -2.08, "lamp", "#ff2a1a", 0)
        pin(t, -.05, 0, s * 1.14 - .1, s * 1.14 + .1, .06)
    # a recycling flower on the white board: three arrows as a ring
    for k_ in range(3):
        a = k_ * 2 * PI / 3
        pts = [(-.955, .24 * math.cos(a + u), -1.2 + .17 * math.sin(a + u)) for u in np.linspace(.2, 1.5, 7)]
        t.pipe(pts, .035, "glowpaint", GRN, 6)
        e = a + 1.75
        t.cyl((-.955, .24 * math.cos(a + 1.45), -1.2 + .17 * math.sin(a + 1.45)), (-.955, .24 * math.cos(e), -1.2 + .17 * math.sin(e)), .07, "glowpaint", GRN, 8, r2=.005)
    # the arm: a carriage on the rails, a beam in two pieces, and the hand. All lie along +y, towards the bin
    c = parts["ArmSlide"]
    c.box(-.17, .17, -.12, .22, -.16, .16, "gloss", YEL, .03)
    for x in (-.13, .13):
        c.cyl((x, -.1, 0), (x, .0, 0), .07, "steel", IRON, 12)
    c = parts["ArmSleeve"]                   # it tips over with the beam that slides in it
    c.box(-.11, .11, -.5, .95, -.09, .09, "gloss", YEL, .02)
    hose(c, [(0, -.3, .1), (0, 0, .22), (0, .5, .14), (0, .9, .1)], .02)
    m = parts["ArmBeam"]
    m.box(-.08, .08, -1.0, .6, -.065, .065, "steel", CHROME, .012)
    g = parts["ArmHand"]                     # origin: the middle of what it holds, at the height of the grip
    g.box(-.42, .42, -.66, -.56, -.09, .09, "gloss", YEL, .02)
    g.box(-.09, .09, -.85, -.6, -.07, .07, "steel", MID, .01)
    f = parts["ArmFinger"]                   # origin: its hinge at the end of the palm; it closes about z
    slab(f, [(-.05, -.04), (.02, -.06), (.1, .3), (.12, .62), (.0, .9), (-.06, .88), (.04, .6), (.02, .32)], -.07, .07, "gloss", YEL, .015, R=np.eye(3))
    slab(f, [(-.0, .3), (.05, .3), (.06, .62), (.0, .62)], -.1, .1, "rubber", HOSE, .01, R=np.eye(3))
    # the bins
    for name, col, lid in (("Green", "#2f9e4f", "#23823f"), ("Blue", "#2f74d0", "#2360b0"), ("Orange", "#ff8a1f", "#e0700e")):
        b = parts["Bin" + name]
        for (z0, w0, d0), (z1, w1, d1) in (((.16, .62, .6), (1.18, .82, .8)),):
            lo = [(-d0 / 2, -w0 / 2), (d0 / 2, -w0 / 2), (d0 / 2, w0 / 2), (-d0 / 2, w0 / 2)]
            hi = [(-d1 / 2, -w1 / 2), (d1 / 2, -w1 / 2), (d1 / 2, w1 / 2), (-d1 / 2, w1 / 2)]
            P = np.array([(x, y, z0) for x, y in lo] + [(x, y, z1) for x, y in hi])
            T = []
            for i in range(4):
                j = (i + 1) % 4
                T += [(i, j, j + 4), (i, j + 4, i + 4)]
            b.add("paint", P, np.array(T + [(0, 2, 1), (0, 3, 2)]), None, None, col)
            Q = P * [.93, .93, 1] + [0, 0, .04]
            b.add("paint", Q, np.array([t_[::-1] for t_ in T] + [(0, 1, 2), (0, 2, 3)]), None, None, "#1c2a22")
        b.box(-.44, .44, -.45, .45, 1.14, 1.2, "paint", col, .02) if False else None
        for s in (-1, 1):
            b.box(-.43, .43, s * .42 - .025, s * .42 + .025, 1.12, 1.22, "paint", lid, .015)
            b.box(s * .41 - .025, s * .41 + .025, -.43, .43, 1.12, 1.22, "paint", lid, .015)
            b.cyl((-.3, s * .3, .13), (-.3, s * .38, .13), .13, "rubber", HOSE, 14)
            b.cyl((-.3, s * .38, .13), (-.3, s * .385, .13), .07, "steel", MID, 10)
            for x in (-.18, .0, .18):
                b.box(x - .02, x + .02, s * .345 - .02, s * .395 + .02, .3, 1.0, "paint", lid, .008)
        b.box(.22, .3, -.28, .28, .0, .2, "paint", lid, .02)
        b.cyl((-.3, -.3, .13), (-.3, .3, .13), .025, "steel", MID, 8)
        b.cyl((-.48, -.26, 1.12), (-.48, .26, 1.12), .025, "paint", lid, 8)
        c = parts["Cap" + name]              # its lid, hinged at (-.42, 0, 1.2)
        slab(c, [(0, .0), (.87, -.01), (.87, .05), (.45, .11), (.0, .07)], -.45, .45, "paint", lid, .02)
        c.box(.84, .9, -.16, .16, .0, .06, "paint", lid, .015)
    # what falls out of it
    for name, col in (("BagA", "#3a3f45"), ("BagB", "#4a86c5"), ("BagC", "#e9ecec")):
        g = parts[name]
        g.lathe([(.001, .0), (.2, .02), (.29, .15), (.27, .3), (.14, .42), (.05, .47), (.09, .56), (.001, .54)], "gloss", col, 12, hard=80)


def lorries():
    # under the bed; the hinge of the tipper at (-3.1, 0, 1.15)
    f = parts["LorryFrame"]
    for s in (-1, 1):
        f.box(-3.3, 1.0, s * .42 - .07, s * .42 + .07, .82, 1.06, "steel", IRON, .02)
        f.box(-3.35, -2.95, s * .95 - .28, s * .95 + .28, .45, .5, "paint", ANTH, .01)
        f.box(-3.36, -3.3, s * 1.0 - .18, s * 1.0 + .18, .62, .78, "paint", ANTH, .01)
        f.box(-3.375, -3.36, s * 1.0 - .16, s * 1.0 + .16, .64, .76, "lamp", "#ff2a1a", 0)
        f.box(-1.0, .5, s * 1.1 - .06, s * 1.1 + .06, .5, .82, "paint", ANTH, .03)
    stripes(f, -3.36, -.75, .75, .6, .78, 7)
    b = parts["TipBed"]                      # origin: the hinge. It reaches forward to x 4.15
    b.box(-.12, 4.1, -1.2, 1.2, .0, .12, "gloss", SIGNAL, .02)
    for s in (-1, 1):
        slab(b, [(-.1, .1), (4.1, .1), (4.1, 1.15), (.1, 1.15), (-.1, .9)], s * 1.2 - .04, s * 1.2 + .04, "gloss", SIGNAL, .02)
        b.box(-.05, 4.15, s * 1.24 - .06, s * 1.24 + .06, 1.1, 1.2, "gloss", "#e04a0a", .02)
        for i in range(6):
            x = .25 + i * .72
            b.box(x - .05, x + .05, s * 1.28 - .05, s * 1.28 + .05, .02, 1.12, "gloss", "#e04a0a", .015)
        b.box(.3, 3.9, s * 1.245 - .006, s * 1.245 + .006, .55, .72, "glowpaint", WHT, 0)
    slab(b, [(4.02, .1), (4.14, .1), (4.14, 1.45), (4.02, 1.45)], -1.24, 1.24, "gloss", SIGNAL, .02)
    slab(b, [(4.05, 1.42), (4.75, 1.62), (4.75, 1.68), (4.05, 1.5)], -1.15, 1.15, "gloss", SIGNAL, .015)   # the roof over the cab
    b.cyl((0, -.6, -.02), (0, .6, -.02), .07, "steel", IRON, 12)
    g = parts["TipGate"]                     # the flap at the back, hinged at its upper edge (-.12, 0, 1.0)
    g.box(-.06, .0, -1.17, 1.17, -.9, .02, "gloss", SIGNAL, .015)
    for y in (-.8, 0, .8):
        g.box(-.11, -.05, y - .05, y + .05, -.86, 0, "gloss", "#e04a0a", .01)
    s_ = parts["TipSand"]                    # full: 3.9 by 2.3, its floor at z 0, its top at about 1; scaled in height
    n, m = 15, 9
    P = np.zeros((n, m, 3))
    rng = np.random.default_rng(4)
    for i in range(n):
        for j in range(m):
            u, v = i / (n - 1), -1 + 2 * j / (m - 1)
            hgt = .62 + .42 * math.sin(PI * u) ** .8 * (1 - abs(v) ** 2.2) + .05 * rng.uniform(-1, 1)
            P[i, j] = (.1 + 3.85 * u, v * 1.15, hgt)
    s_.sheet(P, "rock", SAND, None, True)
    d = parts["FlatBed"]                     # in the axes of the lorry
    d.box(-3.4, .95, -1.22, 1.22, 1.06, 1.2, "wood", "#a9825a", .02)
    for s in (-1, 1):
        d.box(-3.42, .97, s * 1.25 - .04, s * 1.25 + .04, 1.0, 1.2, "gloss", BLUE, .015)
        for i in range(6):
            x = -3.1 + i * .75
            d.box(x - .05, x + .05, s * 1.29 - .02, s * 1.29 + .02, 1.04, 1.14, "steel", MID, .01)
    d.box(-3.46, -3.4, -1.26, 1.26, 1.0, 1.2, "gloss", BLUE, .015)
    slab(d, [(.9, 1.0), (1.0, 1.0), (1.0, 2.5), (.9, 2.5)], -1.2, 1.2, "gloss", BLUE, .02)
    for i in range(5):
        d.box(.885, .9, -1.0 + i * .42, -.75 + i * .42, 1.3, 2.35, "paint", ANTH, 0)


# ================================================================== the crane, on its own carrier with three axles
def crane():
    b = parts["CraneBase"]                   # wheels at x 2.9, -1.55, -3.0; deck at 1.42
    for s in (-1, 1):
        b.box(-4.4, 3.9, s * .46 - .09, s * .46 + .09, .78, 1.2, "steel", IRON, .02)
    slab(b, [(-4.5, 1.18), (2.35, 1.18), (2.35, 1.44), (-4.5, 1.44)], -1.28, 1.28, "gloss", YEL, .03)
    for i in range(9):
        b.box(-4.3 + i * .72, -3.75 + i * .72, -1.2, 1.2, 1.44, 1.455, "steel", MID, 0)
    # wheel arches and boxes between them
    for s in (-1, 1):
        for x0, x1 in ((-.6, 1.9),):
            b.box(x0, x1, s * 1.0 - .26, s * 1.0 + .26, .5, 1.18, "gloss", YEL, .03)
            for i in range(3):
                b.box(x0 + .1 + i * .8, x0 + .75 + i * .8, s * 1.262 - .01, s * 1.262 + .01, .58, 1.1, "paint", "#e0a012", 0)
                b.box(x0 + .38 + i * .8, x0 + .48 + i * .8, s * 1.275 - .01, s * 1.275 + .01, .82, .88, "steel", IRON, 0)
        for x in (2.9, -1.55, -3.0):
            a = np.linspace(math.radians(12), math.radians(168), 12)
            arc = [(x + .72 * math.cos(t), .52 + .72 * math.sin(t), ) for t in a]
            arc2 = [(x + .66 * math.cos(t), .52 + .66 * math.sin(t), ) for t in a]
            if x < 2:
                slab(b, arc + arc2[::-1], s * 1.05 - .24, s * 1.05 + .24, "paint", ANTH, 0)
    # outriggers: the boxes the legs slide out of, at x 2.05 and -4.15
    for x in (2.02, -4.1):
        b.box(x - .2, x + .2, -1.3, 1.3, .72, 1.06, "gloss", ANTH, .03)
        for s in (-1, 1):
            b.box(x - .22, x + .22, s * 1.3 - .03, s * 1.3 + .03, .7, 1.08, "glowpaint", "#e02a1e", .01)
    # low cabin in front, 2.35 to 4.55
    slab(b, [(2.3, .62), (4.5, .62), (4.62, .8), (4.62, 1.35), (4.5, 1.5), (2.3, 1.5)], -1.28, 1.28, "gloss", YEL, .05)
    slab(b, [(2.45, 1.48), (4.5, 1.48), (4.1, 2.5), (2.45, 2.5)], -1.16, 1.16, "darkglass", "#101b23", .04)
    for s in (-1, 1):
        for (ax, az), (bx, bz) in (((4.5, 1.48), (4.1, 2.5)), ((2.45, 1.48), (2.45, 2.5)), ((3.35, 1.48), (3.35, 2.5))):
            b.cyl((ax, s * 1.15, az), (bx, s * 1.15, bz), .055, "gloss", YEL, 8)
        b.box(2.5, 4.4, s * 1.17 - .03, s * 1.17 + .03, 1.46, 1.6, "gloss", YEL, .02)
        b.box(4.2, 4.34, s * 1.5 - .1, s * 1.5 + .1, 1.72, 2.2, "paint", HOSE, .03)
        b.pipe([(4.2, s * 1.16, 2.3), (4.3, s * 1.45, 2.25), (4.28, s * 1.5, 2.15)], .02, "paint", HOSE, 6)
        b.box(4.6, 4.64, s * .98 - .2, s * .98 + .2, .95, 1.2, "lamp", "#fff3d0", .01)
        b.box(4.6, 4.635, s * .62 - .1, s * .62 + .1, 1.0, 1.15, "lamp", "#ff9a1c", .01)
        b.box(3.0, 3.6, s * 1.29 - .01, s * 1.29 + .01, 1.66 - .9, 1.7 - .9, "steel", IRON, 0) if False else None
        b.box(-4.55, -4.5, s * 1.0 - .2, s * 1.0 + .2, 1.2, 1.4, "lamp", "#ff2a1a", 0)
    rbox(b, 2.4, 4.16, -1.2, 1.2, 2.48, 2.6, .12, "gloss", YEL)
    b.box(4.56, 4.7, -1.3, 1.3, .5, .8, "gloss", ANTH, .04)
    for i in range(9):
        if i % 2 == 0:
            b.box(4.7, 4.712, -1.26 + i * .28, -1.26 + (i + 1) * .28, .54, .76, "glowpaint", "#e02a1e", 0)
    b.box(4.62, 4.635, -.45, .45, 1.0, 1.3, "paint", ANTH, 0)
    beacon(b, 2.75, .9, 2.6), beacon(b, 2.75, -.9, 2.6)
    stripes(b, -4.5, -.75, .75, 1.22, 1.4, 7)
    b.cyl((-.9, 0, 1.42), (-.9, 0, 1.62), .82, "steel", MID, 32)
    b.cyl((2.12, .85, 1.4), (2.12, .85, 2.75), .075, "steel", "#4c4f52", 12)
    w = parts["CraneWheel"]                  # its axle along y, the outside towards +y
    tyre = [(.3, -.17), (.44, -.19), (.52, -.16), (.535, -.06), (.535, .06), (.52, .16), (.44, .19), (.3, .17)]
    T_ = Part().lathe(tyre, "rubber", "#1b1c1e", 28)
    for i in range(28):
        a = i * 2 * PI / 28
        T_.box(.5, .548, -.02, .02, -.17, .17, "rubber", "#1b1c1e", .006, R=None) if False else None
    T_.lathe([(.001, .06), (.12, .06), (.16, .1), (.26, .02), (.31, .12), (.32, .17)], "steel", "#c9ced2", 20)
    T_.lathe([(.32, -.17), (.3, -.1), (.001, -.1)][::-1], "steel", "#5a5d60", 20) if False else None
    for i in range(10):
        a = i * 2 * PI / 10
        T_.cyl((.2 * math.cos(a), .2 * math.sin(a), .06), (.2 * math.cos(a), .2 * math.sin(a), .11), .02, "steel", IRON, 6)
    w.put(T_, R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, -1.0, 0]]))
    for i in range(30):                      # the tread
        a = i * 2 * PI / 30
        for s in (-1, 1):
            bx = Part().box(-.022, .022, .02 if s > 0 else -.17, .17 if s > 0 else -.02, .515, .548, "rubber", "#232426", 0)
            w.put(bx, R=roty(a + (s * .05)))
    l = parts["CraneLeg"]                    # origin: the mouth of its box; it slides out along +y
    l.box(-.14, .14, -1.1, .12, -.12, .12, "gloss", YEL, .015)
    l.cyl((0, .0, -.18), (0, .0, .42), .12, "gloss", YEL, 14)
    k = parts["CraneFoot"]                   # origin: the middle of the leg; it goes down
    k.cyl((0, 0, -.55), (0, 0, .0), .07, "steel", CHROME, 12)
    k.cyl((0, 0, -.62), (0, 0, -.55), .3, "steel", IRON, 18)

    t = parts["CraneTurn"]                   # origin: the middle of the ring, 1.6 above the ground. The boom pin at (-1.05, 0, 1.2)
    slab(t, [(-1.5, .02), (1.0, .02), (1.0, .3), (-1.5, .3)], -1.12, 1.12, "gloss", YEL, .03)
    for y in (-.46, .46):
        slab(t, [(-1.35, .25), (.5, .25), (-.1, .55), (-.8, 1.42), (-1.3, 1.42)], y - .06, y + .06, "gloss", YEL, .025)
    pin(t, -1.05, 1.2, -.56, .56, .1)
    pin(t, .62, .42, -.2, .2, .08)
    for y in (-.2, .2):
        slab(t, [(.4, .28), (.86, .28), (.7, .55), (.52, .55)], y - .04, y + .04, "gloss", YEL, .015)
    rbox(t, -2.15, -1.35, -1.25, 1.25, .1, 1.05, .22, "gloss", ANTH)
    t.box(-2.16, -2.14, -.5, .5, .35, .75, "glowpaint", YEL, 0)
    rbox(t, -1.35, .1, .56, 1.2, .3, 1.15, .1, "gloss", YEL)
    louvres(t, -1.2, -.1, 1.21, .5, 1.0, 6, 1)
    t.cyl((-1.75, -.42, 1.28), (-1.75, .42, 1.28), .24, "steel", "#6d7a86", 20)
    for y in (-.45, .45):
        t.cyl((-1.75, y - .03, 1.28), (-1.75, y + .03, 1.28), .34, "gloss", YEL, 22)
    cab(t, -.75, .95, -1.28, -.52, .3, 1.75, .35, YEL, WHT)
    t.box(-.45, -.0, -1.1, -.7, .5, .68, "fabric", "#26292c", .05), t.box(-.5, -.38, -1.1, -.7, .68, 1.25, "fabric", "#26292c", .05)
    lampbox(t, .62, -.9, 1.92)
    # the boom in three pieces that slide out of each other. Each lies along +x, the pin of the first at the origin
    def section(name, x0, x1, w, h, col, head=False):
        p = parts[name]
        pr = [(-w, -h), (w, -h), (w * 1.02, h * .4), (w * .62, h), (-w * .62, h), (-w * 1.02, h * .4)]
        slab(p, pr, x0, x1, "gloss", col, .02, R=YZ)
        slab(p, [(y * 1.1, z * 1.1) for y, z in pr], x1 - .16, x1, "gloss", ANTH, .015, R=YZ)
        return p
    p = section("CraneBoom1", -.25, 5.0, .3, .36, YEL)
    p.cyl((0, -.34, 0), (0, .34, 0), .2, "steel", IRON, 18)
    for y in (-.22, .22):
        slab(p, [(2.0, -.34), (2.7, -.34), (2.5, -.62), (2.2, -.62)], y - .04, y + .04, "gloss", YEL, .015)
    pin(p, 2.35, -.5, -.3, .3, .07)
    for s in (-1, 1):
        p.box(1.0, 4.2, s * .31 - .006, s * .31 + .006, -.12, .1, "paint", ANTH, 0)
    p = section("CraneBoom2", -4.6, .42, .245, .3, "#ffc63a")
    p = section("CraneBoom3", -4.6, .5, .195, .245, YEL)
    for y in (-.2, .2):                      # the head with its two wheels: the ropes hang from (.95, 0, -.42)
        slab(p, [(.4, -.2), (.9, -.5), (1.05, -.42), (1.05, .05), (.9, .28), (.4, .22)], y - .025, y + .025, "gloss", YEL, .012)
    for x, z in ((.82, -.28), (.86, .1)):
        p.cyl((x, -.16, z), (x, .16, z), .17, "steel", "#6d7a86", 18)
        pin(p, x, z, -.23, .23, .035)
    p.box(.95, 1.06, -.06, .06, .25, .32, "lamp", "#ff2a1a", .01)
    h = parts["CraneHook"]                   # origin: where the ropes come in; the hook is .95 lower
    for y in (-.13, .13):
        slab(h, [(-.2, -.05), (.2, -.05), (.24, -.3), (.12, -.56), (-.12, -.56), (-.24, -.3)], y - .035, y + .035, "gloss", YEL, .015)
    h.box(-.16, .16, -.17, .17, -.5, -.12, "gloss", ANTH, .02)
    for i in range(3):
        h.box(-.2 + i * .14, -.12 + i * .14, -.172, .172, -.44, -.2, "glowpaint", YEL if i % 2 else HOSE, 0)
    h.cyl((0, 0, -.7), (0, 0, -.52), .05, "steel", MID, 10)
    h.pipe([(.0, 0, -.68)] + [(.0 + .15 * math.sin(a), 0, -.86 + .15 * math.cos(a)) for a in np.linspace(.1, 4.1, 14)], .045, "steel", IRON, 9)
    r = parts["Rope"]                        # one metre, hanging from the origin
    r.cyl((0, 0, -1), (0, 0, 0), .022, "steel", "#2c2f32", 6)
    sl = parts["Sling"]                      # one metre of yellow band
    sl.cyl((0, 0, -1), (0, 0, 0), .03, "fabric", "#ffd028", 6)


# ================================================================== behind the tractor
def farm():
    p = parts["Plough"]                      # origin: the middle of the rear axle of the tractor at the ground, behind is -x
    p.box(-1.25, -1.05, -.5, .5, .45, .6, "gloss", RED, .02)
    for y in (-.42, .42):
        p.box(-1.2, -.35, y - .04, y + .04, .46, .56, "steel", IRON, .01)
    p.pipe([(-1.15, 0, .55), (-1.15, 0, 1.05), (-.45, 0, .95)], .045, "steel", IRON, 8)
    slab(p, [(-1.22, .5), (-1.08, .5), (-1.12, 1.1), (-1.2, 1.1)], -.08, .08, "gloss", RED, .01)
    p.box(-1.75, -1.6, -2.4, 2.4, .62, .78, "gloss", RED, .02), p.box(-2.55, -2.4, -2.4, 2.4, .62, .78, "gloss", RED, .02)
    for y in (-1.6, -.5, .5, 1.6):
        p.box(-2.45, -1.15, y - .05, y + .05, .6, .74, "gloss", "#b81d24", .015)
    for i in range(8):
        y = -2.2 + i * .63
        x = -1.68 if i % 2 else -2.48
        slab(p, [(x - .05, .62), (x + .05, .62), (x + .12, .25), (x - .02, .0), (x - .1, .25)], y - .04, y + .04, "steel", IRON, .01)
        # the mouldboard: a curved plate that turns the earth over
        g = np.zeros((6, 7, 3))
        for a in range(6):
            for c in range(7):
                u, v = a / 5, c / 6
                g[a, c] = (x + .32 - .62 * v - .1 * u, y - .12 + .34 * v + .2 * v * u, -.1 + .42 * u - .06 * v)
        p.sheet(g, "steel", "#aeb4b8", None, True, two=True)
    for s in (-1, 1):
        p.cyl((-2.0, s * 2.5, .3), (-2.0, s * 2.62, .3), .3, "rubber", HOSE, 18)
        p.cyl((-2.0, s * 2.49, .3), (-2.0, s * 2.63, .3), .14, "gloss", RED, 14)
        p.box(-2.06, -1.94, s * 2.4 - .04, s * 2.4 + .1, .28, .75, "gloss", RED, .01)
    c = parts["Cart"]                        # origin: its axle at the ground; the drawbar pin at (3.6, 0, .55)
    for s in (-1, 1):
        c.box(-2.6, 2.4, s * .5 - .05, s * .5 + .05, .72, .9, "steel", IRON, .015)
        c.box(-2.7, 2.5, s * 1.18 - .05, s * 1.18 + .05, .88, 1.06, "gloss", GRN, .02)
        c.pipe([(2.3, s * .5, .8), (3.45, 0, .58), (3.6, 0, .55)], .06, "gloss", GRN, 8)
        for x in (-2.55, .0, 2.35):
            c.cyl((x, s * 1.18, 1.0), (x, s * 1.18, 1.75), .035, "steel", MID, 8)
        c.pipe([(-2.55, s * 1.18, 1.72), (2.35, s * 1.18, 1.72)], .03, "steel", MID, 8)
        c.box(-2.74, -2.7, s * .95 - .16, s * .95 + .16, .9, 1.03, "lamp", "#ff2a1a", 0)
    for i in range(10):
        c.box(-2.66 + i * .515, -2.17 + i * .515, -1.14, 1.14, .94, 1.0, "wood", "#b48a5c" if i % 2 else "#a67c50", .01)
    c.cyl((0, -.95, .45), (0, .95, .45), .06, "steel", IRON, 10)
    slab(c, [(2.42, .95), (2.5, .95), (2.5, 2.1), (2.42, 2.1)], -1.15, 1.15, "gloss", GRN, .015)
    w = parts["CartWheel"]
    T_ = Part().lathe([(.24, -.14), (.38, -.16), (.45, -.12), (.46, 0), (.45, .12), (.38, .16), (.24, .14)], "rubber", "#1b1c1e", 24)
    T_.lathe([(.001, .05), (.1, .05), (.2, .0), (.26, .1), (.27, .14)], "gloss", "#f4d21f", 18)
    w.put(T_, R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, -1.0, 0]]))
    b = parts["Bale"]                        # a round bale lying on its side, its middle at the origin, its axis along y
    B = Part()
    prof = [(.001, -.56), (.5, -.57), (.58, -.5), (.6, -.3), (.605, 0), (.6, .3), (.58, .5), (.5, .57), (.001, .56)]
    B.lathe(prof, "fabric", "#d9b24c", 26)
    for z in (-.36, -.12, .12, .36):
        B.lathe([(.598, z - .02), (.618, z), (.598, z + .02)], "fabric", "#f3efe2", 26)
    for s in (-1, 1):
        for r_ in (.16, .3, .44):
            B.pipe([(r_ * math.cos(a), r_ * math.sin(a), s * .57) for a in np.linspace(0, 2 * PI, 19)[:-1]], .016, "fabric", "#b98f33", 5, loop=True)
    b.put(B, R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, -1.0, 0]]))


    # one metre of ploughed land: three ridges along x that go on into the next metre, and a few clods
    f = parts["Furrow"]
    n, m = 9, 25
    g = np.zeros((n, m, 3))
    for i in range(n):
        for j in range(m):
            x, y = i / (n - 1), j / (m - 1)
            edge = min(1.0, 4 * min(x, 1 - x))
            r_ = .5 + .5 * math.cos(6 * PI * y)
            g[i, j] = (x - .5, y - .5, .005 + .15 * r_ ** .8 + .03 * edge * math.sin(17 * x + 5 * math.sin(9 * y)) * r_)
    f.sheet(g, "rock", "#7a4f2e", None, True)
    rnd = np.random.default_rng(5)
    for _ in range(7):
        x, y, q = rnd.uniform(-.42, .42), rnd.uniform(-.42, .42), rnd.uniform(.03, .065)
        f.box(x - q, x + q, y - q, y + q, .06, .1 + q * 1.5, "rock", "#5f3a20", q * .5)

    # the same metre before the plough has been there: what the harvest left, in four rows
    f = parts["Stubble"]
    rnd = np.random.default_rng(11)
    for row in range(4):
        for i in range(9):
            x, y = -.5 + (i + rnd.uniform(.2, .8)) / 9, -.375 + .25 * row + rnd.uniform(-.03, .03)
            for _ in range(1 + i % 2):
                a, h = rnd.uniform(0, 2 * PI), rnd.uniform(.09, .2)
                lean = h * rnd.uniform(.1, .5)
                f.cyl((x, y, -.02), (x + lean * math.cos(a), y + lean * math.sin(a), h), rnd.uniform(.009, .015), "fabric", "#e0bd62" if rnd.random() < .6 else "#c9a04a", 3)


# ================================================================== what he works with, and the site
def things():
    for name, col, dark in (("BoxRed", "#d8382c", "#b32a20"), ("BoxBlue", "#2f74d0", "#235cab"), ("BoxYellow", "#fbc41a", "#d9a410")):
        b = parts[name]                      # a short container, 3.0 by 2.44 by 2.5; the origin in its middle
        L, W, H = 1.5, 1.22, 1.25
        b.box(-L + .06, L - .06, -W + .07, W - .07, -H + .08, H - .05, "paint", dark, 0)
        for x in (-L, L - .12):
            for y in (-W, W - .12):
                b.box(x, x + .12, y, y + .12, -H, H, "gloss", col, .012)
        for z0, z1 in ((-H, -H + .16), (H - .12, H)):
            for s in (-1, 1):
                b.box(-L, L, s * (W - .06) - .06, s * (W - .06) + .06, z0, z1, "gloss", col, .012)
                b.box(s * (L - .06) - .06, s * (L - .06) + .06, -W, W, z0, z1, "gloss", col, .012)
        for i in range(13):
            x = -L + .22 + i * .213
            for s in (-1, 1):
                b.box(x - .05, x + .05, s * (W - .05) - .025, s * (W - .05) + .025, -H + .14, H - .1, "gloss", col, .012)
        for i in range(11):
            y = -W + .2 + i * .204
            b.box(-L + .02, -L + .07, y - .05, y + .05, -H + .14, H - .1, "gloss", col, .012)
        for i in range(12):
            x = -L + .25 + i * .228
            b.box(x - .05, x + .05, -W + .1, W - .1, H - .06, H - .02, "gloss", col, .01)
        for s in (-1, 1):                    # the doors
            b.box(L - .07, L - .02, s * .55 - .5, s * .55 + .5, -H + .18, H - .14, "gloss", col, .015)
            for y in (s * .3, s * .78):
                b.cyl((L, y, -H + .15), (L, y, H - .12), .022, "steel", CHROME, 8)
                b.box(L - .02, L + .03, y - .02, y + .18, -.35, -.3, "steel", CHROME, 0)
        for x in (-L + .06, L - .06):
            for y in (-W + .06, W - .06):
                b.box(x - .08, x + .08, y - .08, y + .08, H - .05, H + .02, "steel", IRON, .01)
    c = parts["Crate"]                       # 1.8 cube of planks, the origin in its middle
    c.box(-.82, .82, -.82, .82, -.82, .82, "wood", "#8a633a", 0)
    for ax in range(3):
        for s in (-1, 1):
            for k in range(5):
                o = -.72 + k * .36
                q = [0] * 6
                a, b_ = (ax + 1) % 3, (ax + 2) % 3
                q[2 * ax], q[2 * ax + 1] = s * .85 - .03, s * .85 + .03
                q[2 * a], q[2 * a + 1] = o - .165, o + .165
                q[2 * b_], q[2 * b_ + 1] = -.84, .84
                c.box(*q, "wood", ("#c89a63", "#bd8e57", "#d2a56d")[(k + ax) % 3], .012)
            for e in (-1, 1):
                q = [0] * 6
                a, b_ = (ax + 1) % 3, (ax + 2) % 3
                q[2 * ax], q[2 * ax + 1] = s * .885 - .02, s * .885 + .02
                q[2 * a], q[2 * a + 1] = -.9, .9
                q[2 * b_], q[2 * b_ + 1] = e * .8 - .1, e * .8 + .1
                c.box(*q, "wood", "#a9793f", .012)
    p = parts["Pipes"]                       # seven concrete pipes in a bundle along x, 3.6 long; the origin in its middle
    for row, n in ((0, 3), (1, 2)):
        for i in range(n):
            y, z = (i - (n - 1) / 2) * .66, -.31 + row * .57
            P_ = Part().lathe([(.2, -1.8), (.31, -1.8), (.31, 1.5), (.35, 1.52), (.35, 1.8), (.24, 1.8), (.2, 1.6), (.2, -1.8)][:-1], "concrete", "#c9c6bd", 20)
            P_.lathe([(.2, 1.6), (.2, -1.8)], "concrete", "#77746c", 20) if False else None
            inner = Part().lathe([(.2, -1.8), (.2, 1.6), (.24, 1.8)], "concrete", "#6b6861", 20)
            q = Part()
            for mt, l in inner.mats.items():
                for P0, T0, N0, U0, C0 in l:
                    q.add(mt, P0, T0[:, ::-1], -N0[:, ::-1], None, "#6b6861")
            p.put(P_, [(0, y, z)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
            p.put(q, [(0, y, z)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
    for x in (-1.1, 1.1):
        p.box(x - .07, x + .07, -1.02, 1.02, -.74, -.64, "wood", "#a9793f", .01)
        p.pipe([(x, -1.0, -.64), (x, -.98, -.2), (x, -.6, .34), (x, 0, .62), (x, .6, .34), (x, .98, -.2), (x, 1.0, -.64)], .02, "steel", IRON, 6)
    b = parts["Bell"]                        # a golden bell in a frame, 1.8 wide; the origin in its middle
    for s in (-1, 1):
        for x in (-.75, .75):
            b.cyl((x, s * .75, -.9), (x * .55, s * .5, .85), .07, "gloss", RED, 10)
        b.box(-.85, .85, s * .75 - .08, s * .75 + .08, -.95, -.8, "gloss", RED, .02)
        b.box(s * .75 - .08, s * .75 + .08, -.85, .85, -.95, -.8, "gloss", RED, .02)
    b.box(-.5, .5, -.6, .6, .8, .95, "gloss", RED, .03)
    b.lathe([(.5, -.55), (.52, -.5), (.43, -.3), (.36, .05), (.3, .35), (.16, .52), (.001, .56)], "gloss", "#ffcf2a", 26, hard=70)
    b.lathe([(.001, .5), (.12, .46), (.26, .3), (.32, .0), (.39, -.32), (.47, -.53), (.5, -.55)], "steel", "#8a6a12", 26, hard=70) if False else None
    b.ball((0, 0, -.6), .12, "steel", IRON, 12, 8)
    b.cyl((0, 0, .5), (0, 0, .82), .05, "steel", IRON, 10)
    # the pool that he digs the hole for: 8 by 5 inside, the rim .18 above the ground, the floor at -1.15
    p = parts["Pool"]
    X, Y, D = 4.0, 2.5, 1.15
    rimo, rimi = [], []
    for cx, cy, a0 in ((X - 1, Y - 1, 0), (-X + 1, Y - 1, 90), (-X + 1, -Y + 1, 180), (X - 1, -Y + 1, 270)):
        for i in range(7):
            a = math.radians(a0 + 15 * i)
            rimi.append((cx + math.cos(a), cy + math.sin(a)))
            rimo.append((cx + (cx > 0) * .0 + 1.75 * math.cos(a), cy + 1.75 * math.sin(a)))
    p.plate(rimo, [rimi], .18, .0, "paving", "#efe9dc")
    p.wall(rimo, -.5, .18, "paving", "#d8d0bf")
    p.plate(rimi, (), -D, 0, "mosaic", "#8fe0f0")
    p.wall(rimi[::-1], -D, .0, "mosaic", "#5fc7e6", flip=False)
    p.wall(rimi[::-1], .0, .18, "mosaic", "#1b74b8", flip=False)
    for s in (-.28, .28):                    # a ladder
        p.pipe([(-3.4 + s, Y + .5, .18), (-3.4 + s, Y + .45, .85), (-3.4 + s, Y + .05, .95), (-3.4 + s, Y - .12, .6), (-3.4 + s, Y - .12, -.9)], .03, "steel", CHROME, 8)
    for z in (-.1, -.4, -.7):
        p.cyl((-3.68, Y - .12, z), (-3.12, Y - .12, z), .025, "steel", CHROME, 8)
    # a slide at the short side, going in
    sl = [(X + 2.3, 0, 2.1), (X + 1.9, 0, 2.08), (X + 1.2, 0, 1.5), (X + .5, 0, .8), (X - .1, 0, .34), (X - .6, 0, .22)]
    t = np.linspace(0, len(sl) - 1, 26)
    S = np.array([[np.interp(v, range(len(sl)), [q_[k] for q_ in sl]) for k in range(3)] for v in t])
    prof = [(-.42, .32), (-.36, .06), (-.2, 0), (.2, 0), (.36, .06), (.42, .32), (.46, .32), (.4, .0), (.22, -.06), (-.22, -.06), (-.4, .0), (-.46, .32)]
    p.sweep(S, prof[::-1], "gloss", "#ff5aa0", True, up=(0, 0, 1))
    for y in (-.4, .4):
        p.cyl((X + 2.2, y, .1), (X + 2.2, y, 2.95), .04, "steel", CHROME, 8)
        p.cyl((X + 2.75, y, .1), (X + 2.3, y, 2.1), .035, "steel", CHROME, 8)
    for i in range(6):
        f = (i + .5) / 6
        p.cyl((X + 2.75 - .45 * f, -.4, .1 + 2.0 * f), (X + 2.75 - .45 * f, .4, .1 + 2.0 * f), .03, "steel", CHROME, 8)
    for x, y in ((-X + .3, -Y - .5), (X - 1.2, -Y - .5)):
        p.lathe([(.16, 0), (.2, .2), (.42, .24), (.42, .3), (.001, .3)], "gloss", "#ffd21f", 16, at=(x, y, .18))

    # ---- around the site
    f = parts["Fence"]                       # a building fence, 3.4 wide, standing on x from 0 to 3.4
    f.pipe([(.03, 0, .12), (.03, 0, 2.0), (3.37, 0, 2.0), (3.37, 0, .12)], .022, "steel", "#c3c8cc", 8)
    f.cyl((.03, 0, .2), (3.37, 0, .2), .018, "steel", "#c3c8cc", 6)
    for i in range(22):
        f.cyls([(.18 + i * .145, 0, .2)], [(.18 + i * .145, 0, 2.0)], .006, "steel", "#b5babe", 4, caps=False)
    for i in range(6):
        f.cyls([(.03, 0, .45 + i * .27)], [(3.37, 0, .45 + i * .27)], .006, "steel", "#b5babe", 4, caps=False)
    f.box(1.0, 2.4, -.02, -.005, 1.1, 1.75, "glowpaint", YEL, .0)
    for x in (.03, 3.37):
        f.box(x - .13, x + .13, -.34, .34, 0, .14, "concrete", "#8f8b84", .02)
    # a digger in black on the yellow board
    for q_ in ((1.25, 1.65, 1.2, 1.28), (1.35, 1.62, 1.28, 1.42), (1.4, 1.52, 1.42, 1.54)):
        f.box(q_[0], q_[1], -.03, -.02, q_[2], q_[3], "paint", HOSE, 0)
    f.cyl((1.6, -.025, 1.36), (1.88, -.025, 1.62), .02, "paint", HOSE, 4), f.cyl((1.88, -.025, 1.62), (2.08, -.025, 1.36), .018, "paint", HOSE, 4)
    f.box(2.0, 2.16, -.03, -.02, 1.22, 1.36, "paint", HOSE, 0)
    b = parts["Barrier"]                     # a red and white block of plastic, 1.2 long
    for i in range(3):
        slab(b, [(-.22, 0), (.22, 0), (.2, .12), (.1, .3), (.08, .78), (-.08, .78), (-.1, .3), (-.2, .12)], -.6 + i * .4, -.2 + i * .4, "gloss", (RED, WHT, RED)[i], .015)
    b2 = Part().merge(parts["Barrier"])
    parts["Barrier"] = Part().put(b2, yaw=PI / 2)
    k = parts["Cabin"]                       # the office of the foreman, 6 by 2.5
    k.box(-3, 3, -1.25, 1.25, .25, 2.85, "gloss", WHT, .04)
    for x in (-3, 2.9):
        for y in (-1.27, 1.17):
            k.box(x, x + .1, y, y + .1, .2, 2.9, "gloss", BLUE, .01)
    for z in (.2, 2.8):
        k.box(-3.02, 3.02, -1.28, 1.28, z, z + .12, "gloss", BLUE, .02)
    for x in (-2.0, .9):
        k.box(x - .6, x + .6, 1.25, 1.275, 1.2, 2.2, "paint", ANTH, .0), k.box(x - .54, x + .54, 1.27, 1.285, 1.26, 2.14, "darkglass", "#1a2a33", 0)
    k.box(-.75, .1, 1.25, 1.28, .35, 2.45, "gloss", BLUE, .01), k.box(-.1, -.05, 1.28, 1.33, 1.3, 1.4, "steel", CHROME, 0)
    for i in range(2):
        k.box(-.85, .2, 1.28 + (1 - i) * .3, 1.58 + (1 - i) * .3, 0, .13 + i * .13, "steel", MID, .01)
    for x in (-2.6, 2.6):
        k.box(x - .2, x + .2, -1.0, 1.0, 0, .22, "concrete", "#8f8b84", .02)
    k.box(1.9, 2.7, -1.1, -.4, 2.9, 3.25, "paint", "#d5d8da", .03)
    # the shed where the lorries go through: 16 long, open at both ends, 7 wide inside
    h = parts["Shed"]
    L, W, H = 8.0, 3.9, 4.9
    for i in range(5):
        x = -L + .2 + i * (2 * L - .4) / 4
        h.pipe([(x, -W, 0), (x, -W, H), (x, -W * .55, H + 1.25), (x, 0, H + 1.75), (x, W * .55, H + 1.25), (x, W, H), (x, W, 0)], .11, "gloss", BLUE, 8)
    for s in (-1, 1):                        # sheet walls with ribs
        h.box(-L, L, s * (W + .12) - .03, s * (W + .12) + .03, .15, H + .02, "gloss", "#dfe7ea", 0)
        for i in range(41):
            x = -L + .1 + (2 * L - .2) * i / 40
            for e in (-1, 1):
                h.box(x - .07, x + .07, s * (W + .12) + e * .05 - .02, s * (W + .12) + e * .05 + .02, .15, H, "gloss", "#eef3f5" if i % 8 else "#1f6fd0", .01)
        h.box(-L, L, s * (W + .12) - .1, s * (W + .12) + .1, 0, .5, "concrete", "#a9a59c", .02)
    roof = [(-W - .35, H - .12), (-W * .55, H + 1.3), (0, H + 1.84), (W * .55, H + 1.3), (W + .35, H - .12)]
    for (ya, za), (yb, zb) in zip(roof[:-1], roof[1:]):
        lon = math.hypot(yb - ya, zb - za)
        tilt = math.atan2(zb - za, yb - ya)
        q_ = Part().box(-L - .4, L + .4, 0, lon, 0, .07, "gloss", BLUE, 0)
        for i in range(43):
            x = -L - .3 + (2 * L + .6) * i / 42
            q_.box(x - .06, x + .06, .02, lon - .02, .07, .11, "gloss", "#2a7ee0", .01)
        h.put(q_, [(0, ya, za)], R=rotx(tilt))
    for e in (-1, 1):                        # gables with a round sign: a lorry comes out different
        g = [(-W, H - .5), (W, H - .5), (W, H), (W * .55, H + 1.3), (0, H + 1.8), (-W * .55, H + 1.3), (-W, H)]
        slab(h, g, e * L - .06, e * L + .06, "gloss", YEL, .01, R=YZ)
        for q_ in range(12):
            if q_ % 2 == 0:
                h.box(e * L - .075, e * L + .075, -W + q_ * .65, -W + (q_ + 1) * .65, H - .5, H - .22, "paint", HOSE, 0)
        for s in (-1, 1):
            h.box(e * L - .12, e * L + .12, s * W - .14, s * W + .14, 0, H, "gloss", YEL, .02)
            h.cyl((e * (L + .9), s * (W + .1), 0), (e * (L + .9), s * (W + .1), 1.0), .1, "gloss", YEL, 12)
    for i in range(3):
        h.box(-5.2 + i * 5, -4.2 + i * 5, -.1, .1, H + 1.0, H + 1.08, "lamp", "#fff3d0", 0)
    # the belt that brings the sand out of the shed back to the heap: from (0, 0, 2.4) up to (12.5, 0, 6.2)
    c = parts["Belt"]
    BX, BZ0, BZ1 = 12.5, 2.4, 6.2
    sl_ = (BZ1 - BZ0) / BX
    for s in (-1, 1):
        for dz in (-.28, .12):
            c.cyl((-.5, s * .48, BZ0 - .5 * sl_ + dz), (BX, s * .48, BZ1 + dz), .045, "gloss", YEL, 8)
        for i in range(13):
            x = -.3 + i * 1.04
            z = BZ0 + x * sl_
            c.cyl((x, s * .48, z - .28), (min(x + .52, BX), s * .48, z + .12 + .5 * sl_), .025, "gloss", YEL, 6)
            c.cyl((min(x + .52, BX), s * .48, z + .12 + .5 * sl_), (min(x + 1.04, BX), s * .48, z - .28 + 1.04 * sl_), .025, "gloss", YEL, 6)
    for i in range(22):
        x = -.4 + i * .6
        c.cyl((x, -.46, BZ0 + x * sl_ + .02), (x, .46, BZ0 + x * sl_ + .02), .07, "steel", IRON, 10)
    b_ = Part().box(0, math.hypot(BX + .6, (BX + .6) * sl_), -.42, .42, -.015, .015, "rubber", "#202224", 0)
    c.put(b_, [(-.6, 0, BZ0 - .6 * sl_ + .11)], R=roty(-math.atan(sl_)))
    for x in (4.6, 9.2):
        for s in (-1, 1):
            c.cyl((x, s * .48, BZ0 + x * sl_ - .25), (x + .0, s * 1.0, 0), .07, "gloss", ANTH, 10)
            c.box(x - .2, x + .2, s * 1.0 - .2, s * 1.0 + .2, 0, .06, "steel", IRON, .01)
        c.cyl((x, -.75, 1.6), (x, .75, 1.6), .04, "gloss", ANTH, 8)
    c.cyl((BX, -.5, BZ1), (BX, .5, BZ1), .2, "steel", IRON, 16)
    # a ring on the ground where he does best to stand, radius 1, and a stake with a flag for the corners of a hole
    r = parts["Ring"]
    a = np.linspace(0, 2 * PI, 49)
    P = np.stack([np.stack([rr_ * np.cos(a), rr_ * np.sin(a), np.full(49, .0)], 1) for rr_ in (.9, 1.0)], 0)
    r.sheet(P, "lamp", "#ffd21f", None, False)
    for i in range(4):
        t_ = Part().prism([(1.04, -.1), (1.24, 0), (1.04, .1)], -.002, .0, "lamp", "#ffd21f")
        r.put(t_, yaw=i * PI / 2 + PI / 4)
    s = parts["Stake"]
    s.cyl((0, 0, -.3), (0, 0, 1.1), .025, "wood", "#e0c08a", 8)
    s.sheet(np.array([[(0, 0, .75), (0, 0, 1.08)], [(.2, .04, .77), (.2, .04, 1.06)], [(.42, -.02, .8), (.42, -.02, 1.02)]], float), "glowpaint", SIGNAL, None, True, two=True)


def make():
    digger(); garbage(); lorries(); crane(); farm(); things()


def shots():
    obs = export("Work", parts, origins, fbx=False)
    for o in obs.values():
        o.location = (0, 3000, 0)
    stage(0.0)
    out = ROOT / "shots" / "art"
    def at(name, x, y, z, yaw=0., pitch=0.):
        o = place(obs[name], x, y, z, yaw, copy=True)
        if pitch:
            o.rotation_euler = (0, -pitch, -yaw)
        return o
    if "digger" in argv or len(argv) == 1:
        at("DiggerBase", 0, 0, 0)
        n = 46
        path = []
        R_, X_ = .5, 2.0
        per = 2 * PI * R_ + 4 * X_
        for s in (-1, 1):
            for i in range(n):
                d = per * i / n
                if d < 2 * X_: x, z, a = -X_ + d, 0.0, 0.
                elif d < 2 * X_ + PI * R_: t = (d - 2 * X_) / R_; x, z, a = X_ + R_ * math.sin(t), R_ - R_ * math.cos(t), t
                elif d < 4 * X_ + PI * R_: x, z, a = X_ - (d - 2 * X_ - PI * R_), 2 * R_, PI
                else: t = (d - 4 * X_ - PI * R_) / R_; x, z, a = -X_ - R_ * math.sin(t), R_ + R_ * math.cos(t), PI + t
                at("DiggerShoe", x, s * 1.3, z + .06 * math.cos(a), 0, a)
        at("DiggerHouse", 0, 0, 1.05)
        bx, bz, A = .55, 1.67, math.radians(38)
        o = at("DiggerBoom", bx, .05, bz, 0, A)
        sx, sz, B = bx + 5.3 * math.cos(A), bz + 5.3 * math.sin(A), math.radians(-75)
        at("DiggerStick", sx, .05, sz, 0, B)
        kx, kz = sx + 2.8 * math.cos(B), sz + 2.8 * math.sin(B)
        at("DiggerBucket", kx, .05, kz, 0, math.radians(10)); at("DiggerLoad", kx, .05, kz, 0, math.radians(10))
        shoot(out / "digger_a.png", (9.5, -8, 3.4), (1.6, 0, 2.0), 35, (1280, 720))
        shoot(out / "digger_b.png", (-6.5, -6, 3.6), (0, 0, 1.5), 35, (1280, 720))
    if "trucks" in argv or len(argv) == 1:
        Y = 60
        at("BinBody", 0, Y, 0); at("BinLid", .6, Y, 3.42); at("BinTail", -3.3, Y, 3.4)
        at("ArmSlide", .79, Y + 1.2, .95); at("ArmSleeve", .79, Y + 1.2, .95); at("ArmBeam", .79, Y + 2.3, .95); at("ArmHand", .79, Y + 3.6, .95); at("ArmFinger", .4, Y + 3.0, .95); at("ArmFinger", 1.18, Y + 3.0, .95).scale = (-1, 1, 1)
        at("BinGreen", .79, Y + 3.6, 0); at("CapGreen", .37, Y + 3.6, 1.2)
        at("BinBlue", 2.2, Y + 3.8, 0); at("CapBlue", 1.78, Y + 3.8, 1.2, 0, 1.2); at("BinOrange", 3.6, Y + 3.8, 0); at("CapOrange", 3.18, Y + 3.8, 1.2)
        for i, n_ in enumerate(("BagA", "BagB", "BagC")): at(n_, 4.6 + i * .7, Y + 3.8, 0)
        shoot(out / "garbage.png", (7.5, Y + 10, 3.6), (0, Y + 1.5, 1.6), 35, (1280, 720))
        shoot(out / "garbage_b.png", (-9, Y + 5, 3.2), (-1.5, Y, 2.0), 35, (1280, 720))
        Y = 90
        at("LorryFrame", 0, Y, 0); at("TipBed", -3.1, Y, 1.15, 0, .5); at("TipGate", -3.22, Y, 2.1); at("TipSand", -3.1, Y, 1.27, 0, .5)
        at("LorryFrame", 8, Y, 0); at("FlatBed", 8, Y, 0); at("BoxRed", 6.6, Y, 2.45)
        shoot(out / "lorries.png", (14, Y + 12, 5), (4, Y, 1.5), 35, (1280, 720))
    if "crane" in argv or len(argv) == 1:
        Y = 120
        at("CraneBase", 0, Y, 0)
        for x in (2.9, -1.55, -3.0):
            at("CraneWheel", x, Y + 1.06, .535); at("CraneWheel", x, Y - 1.06, .535, PI)
        for x in (2.02, -4.1):
            at("CraneLeg", x, Y + 2.3, .89); at("CraneFoot", x, Y + 2.3, .72); at("CraneLeg", x, Y - 2.3, .89, PI); at("CraneFoot", x, Y - 2.3, .72)
        a = math.radians(40)
        at("CraneTurn", -.9, Y, 1.6, 0)
        px, pz = -1.95, 2.8
        at("CraneBoom1", px, Y, pz, 0, a); at("CraneBoom2", px + 7 * math.cos(a), Y, pz + 7 * math.sin(a), 0, a); at("CraneBoom3", px + 9.2 * math.cos(a), Y, pz + 9.2 * math.sin(a), 0, a)
        tx, tz = px + 10.15 * math.cos(a) + .42 * math.sin(a), pz + 10.15 * math.sin(a) - .42 * math.cos(a)
        at("Rope", tx, Y, tz).scale = (1, 1, 3); at("CraneHook", tx, Y, tz - 3)
        at("BoxBlue", tx, Y, 1.3)
        shoot(out / "crane.png", (14, Y + 13, 5), (1, Y, 3.4), 30, (1280, 720))
        shoot(out / "crane_b.png", (-9, Y + 7, 4), (-1, Y, 2.0), 35, (1280, 720))
    if "things" in argv or len(argv) == 1:
        Y = 160
        at("Plough", 0, Y, 0); at("Cart", 7, Y, 0); at("CartWheel", 7, Y + 1.05, .46); at("CartWheel", 7, Y - 1.05, .46, PI); at("Bale", 7, Y, 1.6); at("Bale", 5.6, Y, 1.6)
        at("BoxRed", 12, Y, 1.25); at("Crate", 15.5, Y, .9); at("Pipes", 19, Y, .74); at("Bell", 22.5, Y, .95)
        shoot(out / "things_a.png", (5, Y + 14, 4.5), (6, Y, 1.0), 28, (1280, 720)); shoot(out / "things_b.png", (19, Y + 10, 3.5), (17.5, Y, 1.0), 32, (1280, 720))
        Y = 220
        at("Pool", 0, Y, 1.2); at("Cabin", 12, Y, 0); at("Fence", 17, Y, 0); at("Fence", 20.4, Y, 0); at("Barrier", 18, Y + 2, 0); at("Stake", 20, Y + 2, 0); at("Ring", 22, Y + 3, .02); at("Shed", 8, Y - 14, 0); at("Belt", 17, Y - 8, 0)
        shoot(out / "site.png", (6, Y + 17, 7), (8, Y - 4, 1.0), 28, (1280, 720)); shoot(out / "pool.png", (-5, Y + 8, 5.5), (1, Y, .8), 32, (1280, 720))


COW = Part()


def cow():
    """The head of a cow, looking along +x: only for its picture."""
    def egg(x, y, z, rx, ry, rz, colour, mat="fabric", tilt=0.):
        q = Part()
        q.lathe([(math.sin(a), -math.cos(a)) for a in np.linspace(.001, PI - .001, 15)], mat, colour, 26)
        c, s = math.cos(tilt), math.sin(tilt)
        COW.put(q, R=np.array([[1., 0, 0], [0, c, -s], [0, s, c]]) @ np.diag([rx, ry, rz]), at=((x, y, z),))
    WHITE, DARK, ROSE = "#f6f1e8", "#2b2422", "#f2a3a8"
    egg(0, 0, .1, .5, .5, .62, WHITE)
    egg(.3, 0, -.42, .42, .44, .34, ROSE)
    for s in (-1, 1):
        egg(.66, s * .17, -.36, .07, .07, .09, "#8f4a52")
        egg(.1, s * .33, .24, .41, .22, .36, DARK, tilt=s * .25)                    # the spots round the eyes
        egg(.44, s * .27, .2, .12, .11, .15, "#ffffff", "gloss"); egg(.535, s * .265, .2, .05, .065, .09, "#14100f", "gloss")
        egg(-.05, s * .74, .22, .09, .3, .15, DARK, tilt=-s * .3); egg(.02, s * .74, .21, .05, .21, .09, ROSE, tilt=-s * .3)
        COW.pipe([(-.05, s * .3, .6), (-.03, s * .5, .74), (-.0, s * .52, .95)], .075, "gloss", "#d9c9a3", 10)
        egg(0, s * .52, .95, .07, .07, .1, "#d9c9a3", "gloss")
    egg(.12, 0, .66, .2, .2, .13, DARK)
    COW.pipe([(.64, -.2, -.6), (.7, 0, -.645), (.64, .2, -.6)], .016, "gloss", "#8f4a52", 8)


def signs():
    """The little pictures on the screen, from the models themselves: shots/signs/<name>.png, see Tools/work/signs.py."""
    obs = export("Work", parts, origins, fbx=False)
    for o in obs.values():
        o.location = (0, 3000, 0)
    stage(-60.0)
    bpy.context.scene.render.film_transparent = True
    bpy.context.scene.view_settings.exposure = .25
    for name in ("ground", "Cube"):                     # Blender's own first cube stands in every new scene
        if bpy.data.objects.get(name):
            bpy.data.objects[name].hide_render = True
    live = []
    def at(name, x, y, z, yaw=0., pitch=0., scale=None):
        o = place(obs[name], x, y, z, yaw, copy=True)
        if pitch:
            o.rotation_euler = (0, -pitch, -yaw)
        if scale:
            o.scale = scale
        live.append(o)
        return o
    def take(name, eye, aim, lens=50):
        shoot(ROOT / "shots" / "signs" / f"{name}.png", eye, aim, lens, (320, 320), 40)
        for o in live:
            o.hide_render = True
        live.clear()
    def heap(x, y, r, h):
        n = 28
        g = np.zeros((10, n + 1, 3))
        for i in range(10):
            for j in range(n + 1):
                a, u = 2 * PI * j / n, i / 9
                w = r * u * (1 + .06 * math.sin(3 * a))
                g[i, j] = (x + w * math.cos(a), y + w * math.sin(a), h * (1 - u) ** .9 * (1 + .05 * math.sin(5 * a + 9 * u)))
        q = Part(); q.sheet(g[:, ::-1], "rock", SAND, None, True, two=True)
        live.append(to_blender(q, "heap", look.material))
    def digger(A=48, B=-70, curl=0., load=True, yaw=0.):
        c, s_ = math.cos, math.sin
        at("DiggerBase", 0, 0, 0)
        for s in (-1, 1):
            for i in range(46):
                per = 2 * PI * .5 + 8; d = per * i / 46
                if d < 4: x, z, a = -2 + d, 0.0, 0.
                elif d < 4 + PI * .5: t = (d - 4) / .5; x, z, a = 2 + .5 * s_(t), .5 - .5 * c(t), t
                elif d < 8 + PI * .5: x, z, a = 2 - (d - 4 - PI * .5), 1.0, PI
                else: t = (d - 8 - PI * .5) / .5; x, z, a = -2 - .5 * s_(t), .5 + .5 * c(t), PI + t
                at("DiggerShoe", x, s * 1.3, z + .06 * c(a), 0, a)
        at("DiggerHouse", 0, 0, 1.05)
        A, B = math.radians(A), math.radians(B)
        at("DiggerBoom", .55, .05, 1.67, 0, A)
        sx, sz = .55 + 5.3 * c(A), 1.67 + 5.3 * s_(A)
        at("DiggerStick", sx, .05, sz, 0, B)
        kx, kz = sx + 2.8 * c(B), sz + 2.8 * s_(B)
        at("DiggerBucket", kx, .05, kz, 0, curl)
        if load: at("DiggerLoad", kx, .05, kz, 0, curl)
        return kx, kz
    digger(); take("digger", (9.5, -11, 4.2), (1.9, 0, 2.6), 40)
    at("DiggerBucket", 0, 0, 2.2, 0, .12); at("DiggerLoad", 0, 0, 2.2, 0, .12); take("scoop", (-3.4, -4.4, 3.4), (-.65, 0, 1.75), 60)
    heap(0, 0, 3.4, 2.6); take("heap", (5, -7, 3.6), (0, 0, 1.0), 50)
    at("LorryFrame", 0, 0, 0); at("TipBed", -3.1, 0, 1.15); at("TipGate", -3.22, 0, 2.15); at("TipSand", -3.1, 0, 1.27); take("tipper", (-8.5, -9, 5.6), (-1.2, 0, 1.6), 62)
    at("Pool", 0, 0, 0)
    q = Part(); q.box(-3.95, 3.95, -2.45, 2.45, -.6, -.12, "gloss", "#35b4ee", 0); live.append(to_blender(q, "wet", look.material))
    take("pool", (8.5, -9.5, 8), (.5, 0, -.2), 47)
    at("BoxRed", 0, 0, 1.25); at("CraneHook", 0, 0, 4.6)
    for a in (-1, 1):
        for b in (-1, 1):
            at("Sling", 0, 0, 3.66, math.atan2(b * 1.05, a * 1.4) , 0, (1, 1, 1)).hide_render = True
            q = Part(); q.cyl((0, 0, 3.7), (a * 1.4, b * 1.1, 2.5), .045, "fabric", "#ffd028", 8); live.append(to_blender(q, "band", look.material))
    take("box", (7, -9.5, 4.6), (0, 0, 2.15), 52)
    at("Crate", 0, 0, .9); take("crate", (3.2, -4, 2.8), (0, 0, .85), 50)
    at("Pipes", 0, 0, .74); take("pipes", (3.6, -4.6, 3.0), (0, 0, .6), 48)
    at("BoxRed", 0, 0, 1.25); at("BoxBlue", 0, 0, 3.75); at("Bell", 0, 0, 5.95); take("tower", (8, -10.5, 4.8), (0, 0, 3.4), 46)
    at("Bell", 0, 0, .95); take("bell", (2.8, -3.6, 1.9), (0, 0, .9), 50)
    at("BoxBlue", 0, 0, 1.25); take("boxblue", (5, -7, 3.6), (0, 0, 1.2), 52)
    at("BinGreen", 0, 0, 0, .0); at("CapGreen", -.42, 0, 1.2, 0, .5); at("BagC", .12, .1, .86); take("bin", (2.6, -2.2, 2.0), (0, 0, .74), 55)
    at("BinBody", 0, 0, 0); at("BinLid", .6, 0, 3.42); at("BinTail", -3.3, 0, 3.4); take("garbage", (-9, -8, 4.4), (-1.3, 0, 1.8), 55)
    at("Plough", 0, 0, 0); take("plough", (-6.5, -5, 3.4), (-1.7, 0, .4), 55)
    for i in range(5):
        for j in range(4):
            at("Furrow", i - 2, j - 1.5, 0, PI if (i + j) % 2 else 0)
    take("field", (4.6, -5.2, 3.8), (0, 0, -.1), 50)
    at("Bale", 0, 0, .6); take("bale", (2.4, -2.6, 1.7), (0, 0, .55), 55)
    for x in (2.9, -1.55, -3.0):
        at("CraneWheel", x, 1.06, .535); at("CraneWheel", x, -1.06, .535, PI)
    at("CraneBase", 0, 0, 0); at("CraneTurn", -.9, 0, 1.6); a = math.radians(50)
    at("CraneBoom1", -1.95, 0, 2.8, 0, a); at("CraneBoom2", -1.95 + 5.6 * math.cos(a), 0, 2.8 + 5.6 * math.sin(a), 0, a); at("CraneBoom3", -1.95 + 6.2 * math.cos(a), 0, 2.8 + 6.2 * math.sin(a), 0, a)
    tx, tz = -1.95 + 7.15 * math.cos(a) + .42 * math.sin(a), 2.8 + 7.15 * math.sin(a) - .42 * math.cos(a)
    at("Rope", tx, 0, tz, 0, 0, (1, 1, 2)); at("CraneHook", tx, 0, tz - 2)
    take("crane", (11, -13, 5), (.2, 0, 3.9), 43)
    at("Cart", 0, 0, 0); at("CartWheel", 0, 1.05, .46); at("CartWheel", 0, -1.05, .46, PI)
    for k in range(6):
        at("Bale", 1.72 - 1.26 * (k // 2), .585 * (1 if k % 2 else -1), 1.605)
    take("cart", (-6.2, -7.2, 4.6), (.1, 0, 1.25), 55)
    cow()
    live.append(to_blender(COW, "cow", look.material)); take("cow", (4.6, -1.5, 1.0), (0, 0, .02), 62)
    at("LorryFrame", 0, 0, 0); at("FlatBed", 0, 0, 0); at("BoxRed", -1.2, 0, 2.45); take("flat", (-8.5, -9, 5.6), (-1.0, 0, 1.9), 58)


make()
if "signs" in argv:
    signs()
elif "shots" in argv:
    shots()
else:
    export("Work", parts, origins, fbx="fbx" in argv, inside=())
