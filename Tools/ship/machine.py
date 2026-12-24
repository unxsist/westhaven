"""The engine room, on the level of the quay: a hatch in her side, two big engines with a wide aisle between them, coloured pipes, copper boilers,
dials and the desk with the great lever. What moves is made here once and set in its place by IslandThuis.inl: SM_ShipZuiger (a piston),
SM_ShipVliegwiel, SM_ShipHendel, SM_ShipWijzer."""
import math
import functools
import numpy as np
import layout as L
from kit import *
import atlas
import bridge
from props import floor_arrow

X0, X1, Y0, Y1 = L.MACHINE
D0, D1 = L.SHELLDOOR
Z, C = L.ZQ, 8.92
MID = (D0 + D1) / 2
W = "#f3f5f6"
CYL = [-9.1 + 2.6 * i for i in range(8)]
RAINBOW = ["#e2262c", "#f27a1a", "#fdc51c", "#35a84a", "#12a0a0", "#1f6fd0", "#6f3fa8", "#e8468f"]
NAVY2, TEAL2 = "#14305c", "#1c8f9e"
DONE = {"hull", "engine", "enginedesk", "enginerail", "boiler", "barrel", "ramp", "shellrail"}


def gear(p, at, r, mat, col, right, up, depth=.10, teeth=10, hole=.34):
    """A cog wheel flat on a wall."""
    right, up = unit(right), unit(up)
    out = np.cross(up, right)
    a = []
    for i in range(teeth):
        for u, k in ((-.30, .80), (-.17, 1.), (.17, 1.), (.30, .80)):
            b = 2 * PI * (i + u) / teeth
            a.append((r * k * math.cos(b), r * k * math.sin(b)))
    q = Part().plate(np.array(a), [circle(0, 0, r * hole, 20)[::-1]], depth, depth, mat, col)
    p.put(q, [at], R=np.stack([right, up, out], 1) * [1, 1, 1])


def valve(p, at, r, col, axis):
    """A hand wheel on a pipe."""
    d = unit(axis)
    R = along((0, 0, 0), d)
    q = Part()
    a = np.arange(18) / 18 * 2 * PI
    q.pipe(np.stack([r * np.cos(a), r * np.sin(a), 0 * a + .16], 1), r * .13, "gloss", col, 7, True)
    for k in range(4):
        b = k * PI / 4
        q.cyl((r * math.cos(b), r * math.sin(b), .16), (-r * math.cos(b), -r * math.sin(b), .16), r * .07, "gloss", col, 6)
    q.cyl((0, 0, 0), (0, 0, .2), r * .16, "steel", WHITE, 10)
    p.put(q, [at], R=R)


@functools.lru_cache(None)
def engine(number, col, dark):
    """Twenty-two metres of engine along x, its fires on the side of +y."""
    p = Part()
    p.box(-11, 11, -2.7, 2.7, 0, .34, "gloss", NAVY2, .06)
    for i in range(37):                                          # yellow and black along the foot
        x = -10.8 + i * .6
        p.box(x, x + .3, 2.69, 2.72, .06, .28, "paint", "#fdc51c", 0)
    p.box(-10.6, 10.6, -2.3, 2.3, .34, 2.35, "gloss", col, .16)
    p.box(-10.75, 10.75, -2.42, 2.42, 2.28, 2.5, "gloss", W, .05)
    p.box(-10.3, 10.3, -1.55, 1.75, 2.5, 3.25, "gloss", dark, .12)
    for i, x in enumerate(CYL):
        # the cylinder, with the ring the piston goes through
        p.lathe([(1.02, 3.2), (1.02, 3.36), (.86, 3.42), (.86, 3.98), (.98, 4.04), (.98, 4.22), (.70, 4.28), (.66, 4.20), (.66, 3.6)], "gloss", W, 24, (x, .1, 0))
        p.lathe([(.875, 3.56), (.895, 3.6), (.895, 3.8), (.875, 3.84)], "gloss", RAINBOW[i], 24, (x, .1, 0))
        for k in range(8):
            b = PI / 8 + k * PI / 4
            p.cyl((x + .84 * math.cos(b), .1 + .84 * math.sin(b), 4.2), (x + .84 * math.cos(b), .1 + .84 * math.sin(b), 4.31), .06, "steel", WHITE, 6)
        # its fire door: a round window with flames behind it
        p.lathe([(.66, 0), (.66, .07), (.52, .10), (.47, .05)], "steel", "#dfe6ea", 24, at=(0, 0, 0)) if False else None
        door = Part()
        door.lathe([(.68, 0), (.68, .06), (.60, .11), (.49, .11), (.46, .03)], "steel", "#e8edf0", 26)
        door.lathe([(.47, .02), (.001, .02)][::-1], "glow", rgb("#ff7a1c"), 26)
        for k, (h, c) in enumerate(((.40, "#ffb02a"), (.30, "#ffe27a"))):
            fl = np.array([(-.34 + .10 * k, -.30), (.34 - .10 * k, -.30), (.27 - .07 * k, .02), (.15, -.10 + .05 * k), (.04, h), (-.12, .0), (-.24 + .05 * k, .12)])
            door.plate(fl, (), .03 + .008 * k, 0, "lamp", c)
        for k in range(6):
            b = k * PI / 3 + PI / 6
            door.cyl((.58 * math.cos(b), .58 * math.sin(b), .08), (.58 * math.cos(b), .58 * math.sin(b), .15), .045, "steel", WHITE, 6)
        door.box(-.80, -.62, -.12, .12, .0, .12, "gloss", "#fdc51c", .02)
        p.put(door, [(x, 2.3, 1.34)], R=np.stack([[-1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]], 1))
        # pipes to it
        p.pipe([(x - .55, 1.55, 2.9), (x - .55, 2.12, 2.95), (x - .55, 2.12, 3.6), (x - .55, .72, 3.75)], .055, "steel", "#f2b27a", 7)
        p.pipe([(x + .55, 1.55, 2.9), (x + .55, 2.05, 2.95), (x + .55, 2.05, 3.5), (x + .55, .72, 3.62)], .045, "gloss", RAINBOW[(i + 3) % 8], 7)
        # and to the exhaust at the back
        p.pipe(curve3([(x, -.7, 3.7), (x, -1.4, 3.8), (x, -1.9, 4.3), (x + .1, -1.95, 4.75)]), .24, "steel", "#cfd6da", 12)
    p.pipe([(-10.2, -1.95, 4.85), (10.6, -1.95, 4.85)], .44, "steel", "#dfe5e8", 20)
    for x in np.arange(-9.8, 10.4, 1.3):
        p.cyl((x - .05, -1.95, 4.85), (x + .05, -1.95, 4.85), .53, "steel", WHITE, 20)
    # long pipes along the front, with their wheels
    for z, y, r, c in ((.62, 2.46, .085, "#fdc51c"), (2.62, 2.06, .11, "#35a84a"), (2.86, 2.02, .08, "#e2262c")):
        p.pipe([(-10.4, y, z), (10.4, y, z)], r, "gloss", c, 10)
        for x in np.arange(-10, 10.4, 2.6):
            p.cyl((x - .04, y, z), (x + .04, y, z), r * 1.45, "steel", WHITE, 10)
    for x in (-7.8, -2.6, 2.6, 7.8):
        valve(p, (x, 2.16, 2.62), .24, "#e2262c", (0, 1, .15))
    # the ends: a big number, a ladder
    for s in (-1, 1):
        x = s * 10.62
        write_on(p, number, (x + s * .02, -.0 + 0, 1.0), (0, -s, 0), (0, 0, 1), 1.25, .04, "gloss", W, FONT)
    for y in (-1.95, -1.45):
        p.cyl((-10.85, y, .3), (-10.85, y, 3.6), .03, "steel", "#fdc51c", 8)
    for z in np.arange(.6, 3.5, .34):
        p.cyl((-10.85, -1.95, z), (-10.85, -1.45, z), .022, "steel", "#fdc51c", 6)
    # the frame round the fly wheel
    for y in (-2.25, 2.25):
        p.box(10.9, 12.7, y - .09, y + .09, 0, 1.0, "gloss", "#fdc51c", .03)
    a = np.linspace(PI * .02, PI * .98, 21)
    for x in (11.05, 12.55):
        p.pipe(np.stack([0 * a + x, 2.25 * np.cos(a), 2.0 + 2.25 * np.sin(a)], 1), .07, "gloss", "#fdc51c", 8)
        for y in (-2.25, 2.25):
            p.cyl((x, y, 1.0), (x, y, 2.05), .07, "gloss", "#fdc51c", 8)
    for k in range(1, 6):
        b = PI * k / 6
        p.cyl((11.05, 2.25 * math.cos(b), 2.0 + 2.25 * math.sin(b)), (12.55, 2.25 * math.cos(b), 2.0 + 2.25 * math.sin(b)), .045, "gloss", "#fdc51c", 7)
    p.cyl((10.4, 0, 2.0), (12.75, 0, 2.0), .22, "steel", WHITE, 16)
    p.box(12.55, 12.95, -.45, .45, 0, 2.35, "gloss", NAVY2, .06)
    return p


def curve3(pts, n=5):
    q = np.asarray(pts, float)
    p = np.vstack([q[:1] * 2 - q[1:2], q, q[-1:] * 2 - q[-2:-1]])
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = p[i - 1:i + 3]
        for t in np.arange(0, 1, 1 / n):
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [q[-1]])


FONT = next(iter(sorted((Path(__file__).resolve().parents[2] / "Art" / "Fonts").glob("*ExtraBold*.ttf"))), None) if (Path := __import__("pathlib").Path) else None


def moving(parts, origins):
    p = parts["Zuiger"]                                             # origin: where it leaves its cylinder
    p.lathe([(.0, .62), (.40, .62), (.52, .56), (.56, .44), (.56, .10), (.50, .04)][::-1], "gloss", "#fdc51c", 24)
    p.lathe([(.565, .20), (.58, .22), (.58, .32), (.565, .34)], "gloss", "#e2262c", 24)
    p.lathe([(.44, -1.2), (.44, .06)], "steel", "#eef2f4", 22)
    p.lathe([(.0, .72), (.10, .72), (.14, .66), (.14, .60)][::-1], "steel", WHITE, 10)
    w = parts["Vliegwiel"]                                          # axle along x
    q = Part()
    n = 48
    q.lathe([(1.62, -.34), (1.92, -.34), (1.96, -.28), (1.96, .28), (1.92, .34), (1.62, .34), (1.58, .26), (1.58, -.26), (1.62, -.34)], "gloss", W, n)
    q.lathe([(0, -.42), (.42, -.42), (.46, -.34), (.46, .34), (.42, .42), (0, .42)], "gloss", "#fdc51c", 24)
    for k in range(8):
        b = 2 * PI * k / 8
        d = np.array([math.cos(b), math.sin(b), 0])
        q.cyl(d * .40, d * 1.62, .19, "gloss", RAINBOW[k], 12, .13)
        q.box(-.16, .16, -.10, .10, -.355, .355, "gloss", RAINBOW[k], .02) if False else None
        c = Part().lathe([(.0, .36), (.13, .36), (.15, .34), (.15, .30)][::-1], "gloss", RAINBOW[k], 14)
        for s in (1, -1):
            q.put(c, [d * 1.77], R=np.diag([1., 1., 1.]) if s > 0 else rotx(PI))
    w.put(q, R=roty(PI / 2))
    h = parts["Hendel"]                                             # origin on the axle; stands straight up at half power, leans along x
    h.cyl((0, 0, 0), (0, 0, .92), .055, "steel", "#eef2f4", 12)
    h.ball((0, 0, 1.0), .17, "lamp", rgb("#f0281e"), 18, 12)
    h.cyl((0, -.16, 0), (0, .16, 0), .10, "steel", "#f2cf7a", 14)
    h.box(-.03, .03, -.10, .10, .55, .62, "gloss", "#fdc51c", .01)
    y = parts["Wijzer"]                                             # a hand of a dial on the wall that looks along +x; points up
    y.plate(np.array([(-.035, -.14), (.035, -.14), (.012, .56), (-.012, .56)]), (), .03, .02, "gloss", "#e2262c")
    y.lathe([(0, .07), (.05, .07), (.07, .05), (.07, 0)][::-1], "gloss", NAVY2, 14)
    V = np.stack([[0, 1.0, 0], [0, 0, 1.0], [1.0, 0, 0]], 1)
    parts["Wijzer"] = Part().put(y, R=V)


def shell(t):
    """Floor, walls, ribs, ceiling, lights and pipes."""
    t.plate(rect(X0, 24.2, Y0, Y1), (), Z + .004, 0, "plate", "#9fb2bd")
    # the way through the middle, green between yellow lines
    t.box(-14.6, 23.3, 60.4, 68.6, Z, Z + .014, "rubber", "#2f8f76", 0)
    for y in (60.4, 68.6):
        t.box(-14.6, 23.3, y - .09, y + .09, Z, Z + .02, "paint", "#fdc51c", 0)
    for x in (18.5, 8.5, -1.5, -10.5):
        floor_arrow(t, x, MID, Z + .016, PI, 1.7)
    # (They look inwards: until 24 December they looked out, and from inside one saw the sea through the side of the ship.)
    for (a, b), flip in ((((X0, Y0), (X1, Y0)), True), (((X0, Y1), (X1, Y1)), False), (((X0, Y0), (X0, Y1)), False)):
        t.wall(np.array([a, b]), Z, Z + 1.5, "paint", TEAL2, closed=False, flip=flip)
        t.wall(np.array([a, b]), Z + 1.5, C, "plate", "#e9eef0", closed=False, flip=flip)
    for y0, y1, z0 in ((Y0, D0, Z), (D1, Y1, Z), (D0, D1, L.Z_SHELL)):
        t.wall(np.array([(X1, y0), (X1, y1)]), z0, max(z0, Z + 1.5), "paint", TEAL2, closed=False, flip=True) if z0 < Z + 1.5 else None
        t.wall(np.array([(X1, y0), (X1, y1)]), max(z0, Z + 1.5), C, "plate", "#e9eef0", closed=False, flip=True)
    # a white line where the colours meet, and the ribs of the ship
    for y, s in ((Y0, 1), (Y1, -1)):
        t.box(X0, X1, *sorted((y, y + s * .05)), Z + 1.46, Z + 1.56, "gloss", W, 0)
        for x in np.arange(X0 + .6, X1, 2.4):
            t.box(x - .09, x + .09, *sorted((y, y + s * .26)), Z, C, "gloss", W, .02)
            t.box(x - .16, x + .16, *sorted((y + s * .22, y + s * .30)), Z, C, "gloss", W, .02)
            t.cyl((x, y + s * .28, C - .02), (x, y + s * .28, C - .02 + .01), .01, "steel", WHITE, 4)
    for x, s in ((X0, 1), (X1, -1)):
        for y in np.arange(Y0 + 1.6, Y1, 2.4):
            if s < 0 and D0 - .4 < y < D1 + .4:
                continue
            t.box(*sorted((x, x + s * .26)), y - .09, y + .09, Z, C, "gloss", W, .02)
            t.box(*sorted((x + s * .22, x + s * .30)), y - .16, y + .16, Z, C, "gloss", W, .02)
    t.plate(rect(X0, X1, Y0, Y1), (), C, .01, "paint", "#24506e")
    for y in np.arange(Y0 + 1.6, Y1, 2.4):
        t.box(X0, X1, y - .07, y + .07, C - .42, C, "gloss", "#2f6d92", .02)
        t.box(X0, X1, y - .17, y + .17, C - .46, C - .40, "gloss", "#2f6d92", .02)
    for y in (57.6, 63.1, 65.9, 71.4, 49.3, 79.7):
        for x in np.arange(X0 + 2.2, X1 - 1, 4.4):
            t.box(x - 1.3, x + 1.3, y - .16, y + .16, C - .60, C - .52, "gloss", W, .02)
            t.box(x - 1.25, x + 1.25, y - .12, y + .12, C - .63, C - .59, "lamp", rgb("#fff0d2"), 0)
    # pipes under the ceiling in every colour
    for k, (y, z, r) in enumerate(((60.6, 7.85, .24), (61.25, 7.95, .15), (68.4, 7.85, .24), (67.75, 7.95, .15), (58.9, 7.75, .32), (70.1, 7.75, .32))):
        c = RAINBOW[(0, 2, 5, 3, 4, 1)[k]]
        t.pipe([(X0 + .1, y, z), (X1 - .1, y, z)], r, "gloss", c, 16)
        for x in np.arange(X0 + 1.2, X1, 3.0):
            t.cyl((x - .06, y, z), (x + .06, y, z), r * 1.32, "steel", WHITE, 16)
            t.cyl((x, y, z), (x, y, C - .4), .03, "steel", WHITE, 6)
    for y, s in ((58.9, -1), (70.1, 1)):                            # down into the engines
        for x in (-8.8, -3.6, 1.6, 6.8):
            t.pipe(curve3([(x, y, 7.75), (x, y + s * 1.2, 7.7), (x, y + s * 2.0, 7.2), (x, y + s * 2.2, 6.2)]), .17, "gloss", RAINBOW[4 if s < 0 else 1], 12)
            t.lathe([(.34, 6.12), (.34, 6.24), (.17, 6.3)], "steel", WHITE, 14, (x, y + s * 2.2, 0))
            t.cyl((x, y + s * 2.2, 5.2), (x, y + s * 2.2, 6.2), .17, "gloss", RAINBOW[4 if s < 0 else 1], 12)


def things(t):
    for (x, y, s), (n, c, d) in zip(L.ENGINES, (("1", "#d8242b", "#a5161d"), ("2", "#1f6fd0", "#154f9c"))):
        t.put(engine(n, c, d), [(x, y, Z)], 0.0 if s > 0 else 0.0, np.array([[1., float(s), 1.]]))
        # the railing along the aisle
        yy = y + s * 3.7
        a, b = x - 11.4, x + 12.9
        for h, r in ((1.02, .04), (.68, .025), (.36, .025)):
            t.pipe([(a, yy, Z + h), (b, yy, Z + h)], r, "gloss", "#fdc51c", 8)
        q = np.array([(v, yy, Z) for v in np.linspace(a, b, 15)])
        t.cyls(q, q + [0, 0, 1.02], .032, "gloss", "#fdc51c", 8)
    # copper boilers in the corners
    for y, s in ((50.4, 1), (78.6, -1)):
        o = (-16.7, y, Z)
        t.lathe([(1.5, 0), (1.5, .35), (1.86, .5), (1.9, .7), (1.9, 3.7), (1.72, 4.35), (1.1, 4.85), (.42, 5.0), (.42, 5.5), (.42, C - Z)], "steel", "#f09a62", 40, o)
        for z in (.8, 1.9, 3.0, 3.65):
            t.lathe([(1.90, z - .09), (1.95, z - .07), (1.95, z + .07), (1.90, z + .09)], "steel", "#ffd9a0", 40, o)
            a = np.arange(26) / 26 * 2 * PI
            q = np.stack([o[0] + 1.94 * np.cos(a), y + 1.94 * np.sin(a), 0 * a + Z + z], 1)
            t.cyls(q, q + np.stack([.05 * np.cos(a), .05 * np.sin(a), 0 * a], 1), .035, "steel", "#ffe2b4", 6)
        fire = Part()
        fire.lathe([(.80, -.1), (.80, .10), (.70, .16), (.58, .16), (.54, .05)], "steel", "#e8edf0", 28)
        fire.lathe([(.55, .04), (.001, .04)], "glow", rgb("#ff8a24"), 28)
        fire.plate(np.array([(-.36, -.38), (.36, -.38), (.30, .0), (.16, -.12), (.03, .42), (-.12, .02), (-.27, .16)]), (), .05, 0, "lamp", "#ffd25a")
        t.put(fire, [(o[0] + 1.86, y, Z + 1.35)], R=np.stack([[0, 1.0, 0], [0, 0, 1.0], [1.0, 0, 0]], 1))
    # barrels in three colours
    for k, (x, y) in enumerate(L.BARRELS):
        c = RAINBOW[(0, 2, 5)[k % 3]]
        t.lathe([(.0, 0), (.37, 0), (.39, .03), (.39, .30), (.415, .34), (.39, .38), (.39, .64), (.415, .68), (.39, .72), (.39, .98), (.37, 1.0), (.35, .97), (0, .97)], "gloss", c, 24, (x, y, Z))
        t.cyl((x + .16, y, Z + .97), (x + .16, y, Z + 1.0), .06, "steel", WHITE, 10)
    # spanners from small to big on the wall, orange on their board
    for y, s in ((Y0 + .30, 1), (Y1 - .30, -1)):
        t.box(-9.4, 9.4, *sorted((y, y + s * .06)), Z + 1.9, Z + 4.4, "gloss", NAVY2, .02)
        for i in range(9):
            x, k = (-8.2 + i * 2.05) * s, .55 + .085 * i
            y1 = y + s * .10
            o = Part().box(-.09, .09, -.62, .62, 0, .07, "steel", "#f27a1a", .02)
            for e in (-1, 1):
                b = np.linspace(-PI * .33, PI * 1.33, 15) + (0 if e > 0 else PI)
                b = np.linspace(e * PI / 2 + PI * .20, e * PI / 2 + PI * 1.80, 15)
                ring = np.vstack([np.stack([.24 * np.cos(b), e * .72 + .24 * np.sin(b)], 1), np.stack([.115 * np.cos(b[::-1]), e * .72 + .115 * np.sin(b[::-1])], 1)])
                o.plate(ring if area(ring) > 0 else ring[::-1], (), .07, .07, "steel", "#f27a1a")
            t.put(o, [(x, y1, Z + 3.15)], scale=np.array([[k * 1.15] * 3]), R=np.stack([[-s * 1.0, 0, 0], [0, 0, 1.0], [0, s * 1.0, 0]], 1))
    # the desk, the dials and the picture above it
    t.put(bridge.console(5.6, 1.1, 1.08, ("v_motor", "v_schip", "v_motor")), [(-17.2, MID, Z)], -PI / 2)
    t.lathe([(0, 0), (.44, 0), (.44, .06), (.24, .16), (.20, .78), (.30, .90), (.30, 1.0), (0, 1.0)], "gloss", "#fdc51c", 24, (-16.2, MID, Z))
    for k in range(5):
        y, r = MID + (k - 2) * 2.05, .80 if k != 2 else .98
        o = Part()
        o.lathe([(r, .02), (0, .02)], "gloss", W, 40)
        o.lathe([(r, 0), (r * 1.10, 0), (r * 1.10, .10), (r * 1.02, .13), (r, .04)], "steel", "#f2cf7a", 40)
        for a, b, c in ((-.75, -.1, "#35a84a"), (-.1, .42, "#fdc51c"), (.42, .75, "#e2262c")):
            u = np.linspace(PI * (.5 - a), PI * (.5 - b), 12)
            q = np.vstack([np.stack([r * .92 * np.cos(u), r * .92 * np.sin(u)], 1), np.stack([r * .72 * np.cos(u[::-1]), r * .72 * np.sin(u[::-1])], 1)])
            o.plate(q if area(q) > 0 else q[::-1], (), .024, 0, "gloss", c)
        for a in np.linspace(-.75, .75, 11):
            u = PI * (.5 - a)
            d, n = np.array([math.cos(u), math.sin(u)]), np.array([-math.sin(u), math.cos(u)]) * .014
            o.plate(np.array([d * r * .60 - n, d * r * .70 - n, d * r * .70 + n, d * r * .60 + n])[::-1 if area(np.array([d * r * .60 - n, d * r * .70 - n, d * r * .70 + n, d * r * .60 + n])) < 0 else 1], (), .025, 0, "paint", "#20303c")
        t.put(o, [(X0 + .32, y, Z + 3.0)], R=np.stack([[0, 1.0, 0], [0, 0, 1.0], [1.0, 0, 0]], 1))
    t.box(X0 + .02, X0 + .32, MID - 5.5, MID + 5.5, Z + 1.75, Z + 4.25, "gloss", NAVY2, .05)
    atlas.panel(t, "v_schip", (X0 + .34, MID, Z + 4.95), (0, -1, 0), h=1.0, mat="screen")
    for s in (-1, 1):
        gear(t, (X0 + .10, MID + s * 3.6, Z + 4.95), .55, "gloss", "#fdc51c", (0, -1, 0), (0, 0, 1))


def outside(t, q):
    """The hatch in her side, seen from the quay: a yellow frame, the door folded up over it, a gang board with rails and a cog wheel above."""
    x = L.HB
    for y0, y1, z0, z1 in ((D0 - .30, D0, Z - .1, L.Z_SHELL + .30), (D1, D1 + .30, Z - .1, L.Z_SHELL + .30), (D0 - .30, D1 + .30, L.Z_SHELL, L.Z_SHELL + .30)):
        t.box(X1 - .02, x + .14, y0, y1, z0, z1, "gloss", "#fdc51c", .04)
        n = max(1, int(round(max(y1 - y0, z1 - z0) / .6)))
        for i in range(n):                                          # black bars across the yellow
            if y1 - y0 > 1:
                a = y0 + (y1 - y0) * (i + .1) / n
                t.box(x + .13, x + .155, a, a + .28, z0 + .03, z1 - .03, "paint", "#1d2429", 0)
            else:
                a = z0 + (z1 - z0) * (i + .1) / n
                t.box(x + .13, x + .155, y0 + .03, y1 - .03, a, a + .28, "paint", "#1d2429", 0)
    # the door hangs out like an awning
    a, b = np.array([x + .10, L.Z_SHELL + .36]), np.array([x + 3.3, L.Z_SHELL + 1.25])
    d = unit(np.r_[b - a]); n = np.array([-d[1], d[0]])
    for lo, hi, mat, c in ((0., .10, "gloss", "#eef3f5"), (.10, .24, "gloss", "#1f6fd0")):
        P = np.array([[(p[0], yy, p[1]) for p in (a + n * lo, b + n * lo, b + n * hi, a + n * hi, a + n * lo)] for yy in (D0 - .1, D1 + .1)])
        t.sheet(P, mat, c, smooth=False, two=True)
        for yy, f in ((D0 - .1, False), (D1 + .1, True)):
            V = np.array([(p[0], yy, p[1]) for p in (a + n * lo, b + n * lo, b + n * hi, a + n * hi)])
            T = np.array([[0, 1, 2], [0, 2, 3]])
            t.add(mat, V, T if f else T[:, ::-1], None, None, rgb(c))
    for yy in (D0 + .15, D1 - .15):
        t.cyl((x + .05, yy, L.Z_SHELL - .9), (x + 2.3, yy, L.Z_SHELL + .95), .055, "steel", "#eef2f4", 10)
        t.cyl((x + .05, yy, L.Z_SHELL - .9), (x + 1.2, yy, L.Z_SHELL + .02), .085, "gloss", "#fdc51c", 10)
    t.box(x + .5, x + 2.9, MID - 1.9, MID + 1.9, L.Z_SHELL + .42, L.Z_SHELL + .47, "lamp", rgb("#fff0d2"), 0)
    # the rails the hatch rolls on, beside the opening
    for zz in (Z - .06, L.Z_SHELL + .16):
        t.box(x + .16, x + .22, D0 - .1, D1 + 5.6, zz, zz + .09, "steel", "#dfe6ea", .01)
    # the gang board: it belongs to the quay, because she sails away without it
    q.box(x + .02, L.QUAY + .55, D0 - .02, D1 + .02, Z - .30, Z + .012, "plate", "#c9d3d8", .01)
    t.box(X1, x + .01, D0 - .02, D1 + .02, Z - .30, Z + .012, "plate", "#c9d3d8", .01)
    for yy in (D0 + .10, D1 - .10):
        q.box(x + .02, L.QUAY + .55, yy - .09, yy + .09, Z, Z + .022, "paint", "#fdc51c", 0)
    floor_arrow(q, 26.2, MID, Z + .016, PI, 1.7)
    for yy in (D0 - .14, D1 + .14):
        for h, r in ((1.04, .04), (.70, .024), (.36, .024)):
            q.pipe([(x + .42, yy, Z + h), (L.QUAY + .10, yy, Z + h)], r, "gloss", "#fdc51c", 8)
        v = np.array([(k, yy, Z - .2) for k in np.linspace(x + .46, L.QUAY + .08, 4)])
        q.cyls(v, v + [0, 0, 1.24], .035, "gloss", "#fdc51c", 8)
    # what is in here: a cog wheel, as big as a man, between two small ones
    for y, z, r, c in ((MID, 8.95, .95, "#fdc51c"),):
        gear(t, (x + .02, y, z), r, "gloss", c, (0, -1, 0), (0, 0, 1), .14, 12)
        gear(t, (x + .02, y, z), r * .30, "glowpaint", rgb("#e2262c", .4), (0, -1, 0), (0, 0, 1), .16, 8, .4)
    # arrows on the paving from the promenade of the quay
    for k in range(3):
        floor_arrow(q, 31.6 + 2.6 * k, MID, Z + .008, PI, 1.8, "#f5f5f2")


def hatch(h):
    """The door that rolls shut before the opening when she sails. Origin: the middle of the opening on the hull, on the level of the gang board."""
    w, top = (D1 - D0) / 2 + .16, L.Z_SHELL - Z + .10
    h.box(.24, .34, -w, w, .02, top, "plate", "#2f87c4", .02)
    for y0, y1, z0, z1 in ((-w, w, .02, .26), (-w, w, top - .24, top), (-w, -w + .24, .02, top), (w - .24, w, .02, top), (-w, w, top / 2 - .10, top / 2 + .10)):
        h.box(.33, .40, y0, y1, z0, z1, "gloss", "#f3f6f7", .02)
    for s in (-1, 1):                                              # rivets along the frame, wheels on the rail above
        ys = np.linspace(-w + .12, w - .12, 17)
        for yy in ys:
            h.ball((.402, yy, .14), .030, "steel", "#c9d3d8", 8, 4) if s < 0 else h.ball((.402, yy, top - .12), .030, "steel", "#c9d3d8", 8, 4)
        for zz in np.linspace(.42, top - .42, 9):
            h.ball((.402, s * (w - .12), zz), .030, "steel", "#c9d3d8", 8, 4)
        for zz in (.02, top - .02):
            h.cyl((.17, s * (w - .7), zz), (.31, s * (w - .7), zz), .13, "gloss", "#fdc51c", 18)
        # a round window with a ring of brass in each half
        c = Part().lathe([(.52, -.02), (.52, .07), (.44, .10), (.38, .06), (.38, -.02)], "steel", "#f2cf7a", 30)
        c.lathe([(0, .012), (.39, .012)], "gloss", "#12324a", 30)
        h.put(c, [(.345, s * w * .5, top * .74)], R=roty(PI / 2))
    # the wheel it is locked with
    g = Part().lathe([(.36, .10), (.42, .10), (.42, .16), (.36, .16), (.36, .10)], "gloss", "#e2262c", 26)
    g.lathe([(0, 0), (.09, 0), (.09, .19), (0, .19)], "steel", "#eef2f4", 14)
    for k in range(4):
        b = PI * k / 2
        g.cyl((0, 0, .13), (.38 * math.cos(b), .38 * math.sin(b), .13), .030, "gloss", "#e2262c", 8)
    h.put(g, [(.345, 0, top * .27)], R=roty(PI / 2))


def make(parts, origins):
    moving(parts, origins)
    hatch(parts["Luik"])
    m = parts["Machine"]
    shell(m)
    things(m)
    outside(parts["HullMid"], parts["Quay"])
    print("ENGINE ROOM %d triangles" % m.tris())
