"""The launch centre and the trip to space, in Blender. usage: blender -b --python build.py -- [fbx] [shots] [night]
fbx: write Art/Space/*.fbx and stats.json. shots: photographs in work/rail/shots.
The buildings use the local metres of layout.py (around the middle of the pad, z above the sea); the space station,
the capsule, its parachutes and the astronaut have their own origin in their middle or at their feet."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent / "rail"))
from maker import *
from atlas import sign
import importlib.util
_spec = importlib.util.spec_from_file_location("space_layout", Path(__file__).resolve().parent / "layout.py")
L = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(L)

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
parts, origins = Parts(), {}
G, F = L.G, L.F
STEELRED, PANEL, ROOFC = "#c4442f", "#c9d0d6", "#8c9196"


def lattice(part, x0, x1, y0, y1, z0, z1, col, step=6.0, r=.22):
    """A square tower of steel: corner columns, rings and crossed braces on every face."""
    cs = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    for x, y in cs:
        part.cyl((x, y, z0), (x, y, z1), r * 1.6, "steel", col, 8)
    n = int((z1 - z0) / step)
    for i in range(n + 1):
        z = z0 + i * step
        for k in range(4):
            a, b = cs[k], cs[(k + 1) % 4]
            part.cyl((a[0], a[1], z), (b[0], b[1], z), r, "steel", col, 6)
            if i < n:
                part.cyl((a[0], a[1], z), (b[0], b[1], z + step), r * .8, "steel", col, 6)
                part.cyl((b[0], b[1], z), (a[0], a[1], z + step), r * .8, "steel", col, 6)


def tower():
    t = parts["Tower"]
    x, y = L.TOWER
    h = L.TOWER_HALF
    lattice(t, x - h + .3, x + h - .3, y - h + .3, y + h - .3, G, L.TOWER_TOP, STEELRED)
    # closed lower floors and the lift shaft
    t.box(x - h, x + h, y - h, y + h, G - .4, F, "concrete", "#a9a49b", .05)
    for s in (-1, 1):
        t.box(x - 1.6 + s * 1.65, x + 1.6 + s * 1.65 if s < 0 else x + 1.6 + 1.65, y - 1.2, y + 1.2, F, L.ARM_Z, "steel", "#8a8f94", 0) if False else None
    t.box(x - 1.7, x + 1.7, y + 1.5, y + 1.7, F, L.ARM_Z + 3.0, "steel", "#7d8388", 0)
    for z in np.arange(F + 6, L.ARM_Z, 6.0):
        t.box(x - h + .1, x + h - .1, y - h + .1, y + h - .1, z - .12, z, "plate", "#7d8388", .02)
    # the platform at the top, railings, a roof over the lift and a lightning mast
    t.box(x - h, x + h, y - h, y + h, L.ARM_Z - .6, L.ARM_Z, "plate", "#9aa0a5", .03)
    for (a, b) in (((x - h, y - h), (x + h, y - h)), ((x - h, y - h), (x - h, y + h)), ((x + h, y - h), (x + h, y + h)),
                   ((x - h, y + h), (x - L.ARM_HALF, y + h)), ((x + L.ARM_HALF, y + h), (x + h, y + h))):
        t.cyl((a[0], a[1], L.ARM_Z + 1.1), (b[0], b[1], L.ARM_Z + 1.1), .05, "paint", YELLOW, 8)
        t.cyl((a[0], a[1], L.ARM_Z + .55), (b[0], b[1], L.ARM_Z + .55), .04, "paint", YELLOW, 8)
    t.box(x - 2.6, x + 2.6, y - 2.6, y + 2.6, L.ARM_Z + 3.4, L.ARM_Z + 3.7, "plate", "#dfe3e6", .04)
    for sx in (-1, 1):
        for sy in (-1, 1):
            t.cyl((x + sx * 2.4, y + sy * 2.4, L.ARM_Z), (x + sx * 2.4, y + sy * 2.4, L.ARM_Z + 3.4), .08, "steel", DARK, 6)
    t.cyl((x, y, L.TOWER_TOP), (x, y, L.TOWER_TOP + 14), .25, "steel", "#bfc4c8", 8, r2=.06)
    t.box(x - h - .02, x + h + .02, y - h - .02, y - h + .02, L.TOWER_TOP - 9, L.TOWER_TOP - 3, "paint", WHITE, 0)
    write_on(t, "WESTHAVEN", (x, y - h - .06, L.TOWER_TOP - 6), (-1, 0, 0), (0, 0, 1), 1.6, col=NAVY)
    for z in (30, 60, L.TOWER_TOP):
        t.ball((x + h, y - h, z), .25, "glowpaint", "#ff2a1a", 8, 4)


def arm():
    a = parts["Arm"]
    x, y = L.TOWER
    y0, y1 = y + L.TOWER_HALF, L.ARM_END
    a.box(x - L.ARM_HALF, x + L.ARM_HALF, y0, y1, L.ARM_Z - .6, L.ARM_Z, "plate", "#9aa0a5", .03)
    for s in (-1, 1):
        xx = x + s * L.ARM_HALF
        a.cyl((xx, y0, L.ARM_Z - 1.8), (xx, y1, L.ARM_Z - 1.8), .18, "steel", STEELRED, 8)
        a.cyl((xx, y0, L.ARM_Z + 1.1), (xx, y1 + 3.5, L.ARM_Z + 1.1), .06, "paint", YELLOW, 8)
        for yy in np.arange(y0, y1, 2.5):
            a.cyl((xx, yy, L.ARM_Z - 1.8), (xx, yy, L.ARM_Z + 1.1), .06, "steel", STEELRED, 6)
            a.cyl((xx, yy, L.ARM_Z - 1.8), (xx, yy + 2.5, L.ARM_Z - .6), .05, "steel", STEELRED, 6)
    # the white room at the end, against the capsule, with a window on each side
    wy0, wy1 = y1 - .4, y1 + 3.6
    for s in (-1, 1):
        a.box(x + s * L.ARM_HALF - .1, x + s * L.ARM_HALF + .1, -wy1 if False else wy1 * 0 + y1 - 3.4, y1, L.ARM_Z, L.ARM_Z + 2.9, "paint", WHITE, .04)
        a.box(x + s * L.ARM_HALF - .12, x + s * L.ARM_HALF + .12, y1 - 2.6, y1 - 1.0, L.ARM_Z + 1.2, L.ARM_Z + 2.2, "darkglass", "#1d2833", 0)
    a.box(x - L.ARM_HALF, x + L.ARM_HALF, y1 - 3.4, y1, L.ARM_Z + 2.9, L.ARM_Z + 3.15, "paint", WHITE, .04)
    a.box(x - L.ARM_HALF, x + L.ARM_HALF, y1 - .4, y1, L.ARM_Z, L.ARM_Z + 2.6, "paint", "#d9dde0", .03)
    a.box(x - .8, x + .8, y1 - .42, y1 - .38, L.ARM_Z + .2, L.ARM_Z + 2.1, "paint", "#5a6066", .02)
    a.cyl((x, y1 - .45, L.ARM_Z + 1.15), (x, y1 - .5, L.ARM_Z + 1.15), .3, "glowpaint", "#38c06a", 16)


def walls(part, x0, x1, y0, y1, mat, col, skip=None):
    """The walls of layout.py inside this rectangle, with their thickness, so they are there from inside too.
    skip(slab) leaves one out (or returns a narrower one)."""
    L.build()
    for sx0, sx1, sy0, sy1, low, high, tag in L.SLABS:
        if tag not in ("wall", "lintel") or not (x0 - .01 <= sx0 and sx1 <= x1 + .01 and y0 - .01 <= sy0 and sy1 <= y1 + .01):
            continue
        b = skip((sx0, sx1, sy0, sy1, low, high)) if skip else (sx0, sx1, sy0, sy1, low, high)
        if b:
            part.box(*b, mat, col, .03)


PICTURES = ("v_radar", "v_kaart", "v_motor", "v_lucht", "v_radar", "v_motor", "v_kaart")


def screen(part, p, right, w, h, i):
    """A monitor picture (graphs, a map, a radar; from the ship's sheet of signs), lit day and night."""
    name = PICTURES[i % len(PICTURES)]
    u0, v0, u1, v1, aspect = sign_sheet()[name]
    k = (w / h) / aspect                       # crop the picture to the shape of the screen
    if k < 1:
        m, d = (u0 + u1) / 2, (u1 - u0) * k / 2
        u0, u1 = m - d, m + d
    else:
        m, d = (v0 + v1) / 2, (v1 - v0) / k / 2
        v0, v1 = m - d, m + d
    part.quad(p, right, (0, 0, 1), w, h, "screen", (u0, v0, u1, v1), WHITE)


def sign_sheet():
    import atlas
    return atlas.signs()


def mission():
    m, inn, gl = parts["Mission"], parts["MissionInside"], parts["MissionGlass"]
    x0, x1 = L.MC_X
    y0, y1 = L.MC_Y
    top = L.MC_ROOF
    # the shell: white panels, and towards the pad a band of real windows over the control room
    walls(m, x0, x1, y0, y1, "paint", PANEL,
          lambda b: (b[0], L.HALL_X0, b[2], b[3], b[4], b[5]) if b[2] < y0 + .01 and b[3] < y0 + 1 else b)
    m.box(L.HALL_X0, x1, y0 - .05, y0 + .4, top - .2, top, "paint", PANEL, .02)
    m.box(x0 - .3, x1 + .3, y0 - .3, y1 + .3, top, top + .8, "paint", "#1f4fa0", .06)
    # a concrete foot round the outside of the walls: never over the floors inside, nor across the suit room door
    sd = L.SUIT_DOOR
    for b in ((x0 - .05, x0 + .38, y0 - .05, y1 + .05), (x1 - .38, x1 + .05, y0 + .35, y1 + .05),
              (x0 + .38, L.HALL_X0, y0 - .05, y0 + .38),
              (x0 + .38, sd[0], y1 - .38, y1 + .05), (sd[1], x1 - .38, y1 - .38, y1 + .05)):
        m.box(*b, F, F + .9, "concrete", "#8f969c", .02)
    m.box(x0 - 2.5, x1 + 2.5, y0 - 3.0, y0, top + .6, top + .9, "plate", "#e9ecee", .05)
    m.box(L.HALL_X0, x1, y0 - .05, y0 + .4, F, F + .95, "paint", "#d8dde0", .03)
    for xx in np.arange(L.HALL_X0, x1 + .1, 4.2):
        m.box(xx - .12, xx + .12, y0 - .1, y0 + .1, F + .95, top, "paint", WHITE, .02)
    gl.box(L.HALL_X0, x1, y0 + .05, y0 + .1, F + .95, top - .2, "glass", "#cfe6f0", 0)
    for xx in np.arange(x0 + 2, x1, 3.0):
        m.box(xx - .02, xx + .02, y1 - .02, y1 + .02, F, top, "paint", "#d3d8dc", 0)
    for d in (L.MC_DOOR, L.SUIT_DOOR):
        high = (F if d is L.SUIT_DOOR else L.TIERS[-1][2]) + 3.0
        for a, b in ((d[0] - .3, d[0]), (d[1], d[1] + .3)):
            m.box(a, b, y1 - .02, y1 + .25, F, high + .3, "paint", DARK, .03)
        m.box(d[0] - .3, d[1] + .3, y1 - .02, y1 + .25, high, high + .3, "paint", DARK, .03)
    m.box(L.MC_DOOR[0] - 1, L.MC_DOOR[1] + 1, y1, y1 + 3.0, L.TIERS[-1][2] + 3.4, L.TIERS[-1][2] + 3.6, "plate", WHITE, .04)
    write_on(m, "VLUCHTLEIDING", ((x0 + x1) / 2, y1 + .08, top - 1.4), (1, 0, 0), (0, 0, 1), 1.4, col=NAVY)
    write_on(m, "VLUCHTLEIDING", ((L.HALL_X0 + x1) / 2, y0 - 3.05, top + .75), (1, 0, 0), (0, 0, 1), .9, col=NAVY) if False else None
    mid = sum(L.MC_DOOR) / 2
    for i in range(6):
        z = G + (i + 1) * (L.TIERS[-1][2] - G) / 6
        m.box(mid - 1.6, mid + 1.6, y1 + 6 - (i + 1), y1 + 6 - i, G, z, "concrete", "#bdb8af", .01)
    for s in (-1, 1):
        m.cyl((mid + s * 1.75, y1 + 6, G + 1.0), (mid + s * 1.75, y1, L.TIERS[-1][2] + 1.0), .05, "steel", "#c8ccd0", 8)
    for xx in (-20, 20):
        m.cyl((xx, y0 + 10, top + .8), (xx, y0 + 10, top + 6), .08, "steel", "#c8ccd0", 6)
    m.lathe([(0, 0), (1.6, .5), (2.2, 1.2)], "paint", WHITE, 20, at=(0, y0 + 20, top + .8))
    # inside: floor, the tiers with desks and screens, the big wall of screens, the flight director and his button
    inn.box(L.HALL_X0, x1, y0 + .4, y1 - .4, F - .01, F, "fabric", "#3b4652", 0)
    inn.box(x0, L.HALL_X0, y0 + .4, y1 - .4, F - .01, F, "paving", "#d8d4cc", 0)
    inn.box(x0 + .4, x1 - .4, y0 + .4, y1 - .4, top - .3, top - .25, "paint", "#eef0f1", 0)
    for a, b, z in L.TIERS:
        inn.box(L.HALL_X0 + .4, x1 - .4, a, b, F, z, "fabric", "#3b4652", .01)
        inn.box(L.HALL_X0 + .4, x1 - .4, a - .02, a + .02, F, z, "paint", "#6d7a87", 0)
        for d0, d1 in ((L.HALL_X0 + 2.2, 6.0), (12.0, x1 - 2.4)):
            inn.box(d0, d1, a + .6, a + 1.8, z, z + .8, "paint", "#5b6470", .04)
            inn.box(d0, d1, a + .55, a + 1.85, z + .8, z + .85, "plate", "#d9dde0", .02)
            for k, xx in enumerate(np.arange(d0 + .5, d1 - .8, 1.6)):
                # the housing stands at the far side of the desk; the picture faces the chair (+y)
                inn.box(xx, xx + 1.1, a + .84, a + .9, z + .9, z + 1.6, "steel", "#202326", .02)
                inn.box(xx + .5, xx + .6, a + .78, a + .86, z + .85, z + .95, "steel", "#202326", 0)
                screen(inn, (xx + .55, a + .905, z + 1.25), (1, 0, 0), 1.0, .62, k + int(a))
                inn.box(xx + .1, xx + .7, a + 1.3, a + 1.5, z + .85, z + .88, "steel", "#303336", 0)
                inn.box(xx + .2, xx + .8, a + 2.2, a + 2.8, z, z + .48, "fabric", "#22272c", .05)
                inn.box(xx + .2, xx + .8, a + 2.7, a + 2.85, z + .48, z + 1.2, "fabric", "#22272c", .05)
    inn.box(x1 - .55, x1 - .4, y0 + 2, y1 - 6, F + 1.2, top - .8, "steel", "#16191c", .02)
    for i in range(4):
        for j in range(2):
            yy, zz = y0 + 2.3 + i * 5.9, F + 1.4 + j * 2.9
            inn.box(x1 - .57, x1 - .55, yy, yy + 5.5, zz, zz + 2.6, "paint", "#0d1620", 0)
            if not (j == 1 and i in (1, 2)):           # the live countdown and height go there (IslandRailway.inl)
                screen(inn, (x1 - .575, yy + 2.75, zz + 1.3), (0, 1, 0), 5.3, 2.45, i * 2 + j)
    bx0, bx1, by0, by1, bz = L.BUTTON_DESK
    inn.box(bx0, bx1, by0, by1, F, bz, "paint", "#2b3440", .05)
    inn.box(bx0 - .05, bx1 + .05, by0 - .05, by1 + .05, bz, bz + .06, "plate", "#d9dde0", .02)
    bxm = (bx0 + bx1) / 2
    inn.cyl((bxm, by1 - .55, bz + .06), (bxm, by1 - .55, bz + .2), .5, "paint", YELLOW, 24)
    inn.cyl((bxm, by1 - .55, bz + .2), (bxm, by1 - .55, bz + .32), .38, "paint", DARK, 24)
    inn.lathe([(.36, 0), (.38, .08), (.34, .18), (.2, .24), (0, .26)], "glowpaint", "#ff1d10", 24, at=(bxm, by1 - .55, bz + .32))
    for k, xx in enumerate((bx0 + .7, bx1 - 1.9)):
        inn.box(xx, xx + 1.2, by0 + .14, by0 + .2, bz + .1, bz + .9, "steel", "#202326", .02)
        screen(inn, (xx + .6, by0 + .205, bz + .5), (1, 0, 0), 1.1, .7, k + 3)
    # the suit room: a lower ceiling with lamps in it, the suits hanging in lit niches along the north wall,
    # lockers, a bench, and a mirror with bulbs round it
    sx0, sx1 = x0 + .4, L.HALL_X0 - .2
    inn.box(sx0, sx1, y0 + .4, y1 - .4, F + 3.4, F + 3.62, "plate", "#eef0f1", .02)
    for xx in np.arange(sx0 + 2.5, sx1 - 1, 4.0):
        for yy in np.arange(y0 + 6, y1 - 2, 6.0):
            inn.box(xx - .6, xx + .6, yy - .3, yy + .3, F + 3.37, F + 3.4, "lamp", rgb("#fff4e0"), 0)
    # a light tiled floor, the blue rug in front of the suits with a yellow ring where he puts one on,
    # benches either side of it and two lit pictures on the end walls
    inn.box(sx0, sx1, y0 + .4, y1 - .4, F, F + .006, "plate", "#cfd6dc", 0)
    for xx in np.arange(sx0 + 1.2, sx1, 1.2):
        inn.box(xx - .012, xx + .012, y0 + .4, y1 - .4, F + .006, F + .008, "paint", "#9aa5ae", 0)
    for yy in np.arange(y0 + 1.6, y1 - .4, 1.2):
        inn.box(sx0, sx1, yy - .012, yy + .012, F + .006, F + .008, "paint", "#9aa5ae", 0)
    inn.box(sx0, sx1, y0 + 1.7, y0 + 4.6, F + .008, F + .02, "fabric", "#2f5d8a", 0)
    kx, ky = next(((n[1], n[2]) for n in L.NOOKS if n[0] == "pak"), (-21.0, 133.4))
    inn.cyl((kx, ky, F + .02), (kx, ky, F + .028), .95, "paint", YELLOW, 28)
    inn.cyl((kx, ky, F + .028), (kx, ky, F + .034), .78, "fabric", "#2f5d8a", 28)
    for b0, b1 in ((sx0 + .8, kx - 2.2), (kx + 2.2, sx1 - .8)):
        inn.box(b0, b1, y0 + 5.4, y0 + 5.9, F + .4, F + .48, "wood", "#b98d5f", .02)
        for xx in (b0 + .4, b1 - .4):
            inn.box(xx - .1, xx + .1, y0 + 5.5, y0 + 5.8, F, F + .4, "steel", DARK, 0)
    inn.box(x0 + .4, x0 + .46, y0 + 2.2, y0 + 6.2, F + .7, F + 3.0, "paint", "#2b3440", .01)
    screen(inn, (x0 + .465, y0 + 4.2, F + 1.85), (0, -1, 0), 3.8, 2.1, 3)
    inn.box(sx1 - .06, sx1, y0 + 2.2, y0 + 8.2, F + .7, F + 3.0, "paint", "#2b3440", .01)
    screen(inn, (sx1 - .065, y0 + 5.2, F + 1.85), (0, 1, 0), 5.8, 2.1, 1)
    n = 7
    w = (sx1 - sx0 - .6) / n
    for i in range(n + 1):
        xx = sx0 + .3 + i * w
        inn.box(xx - .05, xx + .05, y0 + .4, y0 + 1.55, F, F + 2.9, "paint", "#e8ecef", .02)
    inn.box(sx0 + .25, sx1 - .25, y0 + .4, y0 + .5, F, F + 2.9, "paint", "#2f6f9e", 0)
    inn.box(sx0 + .25, sx1 - .25, y0 + .4, y0 + 1.6, F + 2.9, F + 3.05, "paint", "#e8ecef", .02)
    inn.box(sx0 + .25, sx1 - .25, y0 + .4, y0 + 1.6, F, F + .18, "paint", "#3a4048", .01)
    for i in range(n):
        xx = sx0 + .3 + (i + .5) * w
        inn.box(xx - w / 2 + .1, xx + w / 2 - .1, y0 + 1.2, y0 + 1.4, F + 2.84, F + 2.88, "lamp", rgb("#fff1d8"), 0)
        inn.cyl((xx, y0 + .5, F + 2.6), (xx, y0 + 1.0, F + 2.6), .03, "steel", "#c8ccd0", 6)
        inn.cyl((xx, y0 + 1.0, F + 2.6), (xx, y0 + 1.0, F + 2.42), .025, "steel", "#c8ccd0", 6)
        # the suit itself is the real one of the cast, hung here by the game (HangSuits in IslandCast.cpp)
        inn.box(xx - .25, xx + .25, y0 + 1.5, y0 + 1.56, F + 2.95, F + 3.0, "paint", ("#d8242b", "#1f6fd0", "#35a84a", "#fbc41a")[i % 4], 0)
    inn.box(x0 + .4, x0 + 1.2, 146, 158, F, F + 2.2, "paint", "#3f8fc8", .03)
    for yy in np.arange(146.2, 158, .9):
        inn.box(x0 + 1.2, x0 + 1.22, yy, yy + .8, F + .1, F + 2.1, "paint", "#2f6f9e", .01)
        inn.box(x0 + 1.22, x0 + 1.25, yy + .62, yy + .7, F + 1.0, F + 1.2, "steel", "#c8ccd0", 0)
    mx, my0, my1 = x0 + .4, 137.0, 144.5
    inn.box(mx, mx + .08, my0 - .15, my1 + .15, F + .55, F + 2.75, "paint", "#2b3440", .02)
    inn.quad((mx + .085, (my0 + my1) / 2, F + 1.65), (0, -1, 0), (0, 0, 1), my1 - my0, 2.0, "darkglass", rgb("#9fb4c4"))
    for yy in np.arange(my0, my1 + .01, .5):
        for zz in (F + .58, F + 2.72):
            inn.ball((mx + .1, yy, zz), .06, "lamp", rgb("#fff0cc"), 8, 4)
    for zz in np.arange(F + .58, F + 2.73, .43):
        for yy in (my0 - .08, my1 + .08):
            inn.ball((mx + .1, yy, zz), .06, "lamp", rgb("#fff0cc"), 8, 4)
    inn.box(mx + 1.4, mx + 1.9, my0 + .5, my1 - .5, F + .4, F + .48, "wood", "#b98d5f", .02)
    for yy in (my0 + .8, my1 - .8):
        inn.box(mx + 1.5, mx + 1.8, yy - .1, yy + .1, F, F + .4, "steel", DARK, 0)
    inn.box(-22, -20, 140, 152, F + .35, F + .45, "wood", "#b98d5f", .03)
    for yy in (141, 151):
        inn.box(-21.6, -20.4, yy - .2, yy + .2, F, F + .35, "steel", DARK, 0)
    inn.box(L.HALL_X0 - .1, L.HALL_X0 - .05, 140, 146, F + .4, F + 2.6, "glass", "#e8f0f4", 0)


def suit(part, x, y, z, s=1.0, wave=False, yaw=0.0):
    """A white space suit, standing: boots, legs, body with the pack, arms, the helmet with its gold visor."""
    p = Part()
    W = "#f2f2ee"
    for sy in (-1, 1):
        p.cyl((0, sy * .14, 0), (0, sy * .14, .12), .12, "rubber", "#d9d9d4", 10)
        p.cyl((0, sy * .14, .1), (0, sy * .14, .85), .11, "fabric", W, 10)
    p.cyl((0, 0, .8), (0, 0, 1.45), .26, "fabric", W, 14)
    p.box(-.38, -.2, -.24, .24, .85, 1.5, "plate", "#e6e6e2", .06)
    p.box(.2, .27, -.12, .12, 1.15, 1.35, "paint", "#3a7bd5", .02)
    p.cyl((0, -.3, 1.38), (0, -.36, 1.38) if not wave else (0, -.36, 1.38), .1, "fabric", W, 10)
    p.cyl((0, .3, 1.38), (0, .36, 1.38), .1, "fabric", W, 10)
    p.cyl((0, -.33, 1.36), (.05, -.38, .85), .085, "fabric", W, 10)
    if wave:
        p.cyl((0, .33, 1.36), (.05, .55, 1.85), .085, "fabric", W, 10)
        p.ball((.05, .57, 1.9), .09, "rubber", "#d9d9d4", 10, 5)
    else:
        p.cyl((0, .33, 1.36), (.05, .38, .85), .085, "fabric", W, 10)
    p.ball((0, 0, 1.7), .21, "fabric", W, 16, 8)
    p.ball((.06, 0, 1.71), .17, "gloss", "#c99a2e", 14, 7)
    part.put(p, at=[(x, y, z)], yaw=yaw, scale=s)


def hall():
    h, inn = parts["Hall"], parts["HallInside"]
    x0, x1 = L.AH_X
    y0, y1 = L.AH_Y
    top = L.AH_ROOF
    walls(h, x0, x1, y0, y1, "plate", "#bcc5cc")
    a, b, high = L.AH_DOOR
    # a broad blue band at the foot and a red one under the roof, so it is not a white block from afar;
    # the blue one stops at the sides of the giant door
    for z0, z1, mat, col in ((F, F + 9, "plate", "#2f5d8a"), (top - 4, top - 2.5, "paint", "#c4442f")):
        h.box(x0 - .1, x1 + .1, y0 - .1, y0, z0, z1, mat, col, .03)
        h.box(x0 - .1, x0, y0, y1 + .1, z0, z1, mat, col, .03)
        h.box(x1, x1 + .1, y0, y1 + .1, z0, z1, mat, col, .03)
        for c0, c1 in (((x0, a), (b, x1)) if z0 < high else ((x0, x1),)):
            h.box(c0, c1, y1, y1 + .1, z0, z1, mat, col, .03)
    h.box(x0 - .5, x1 + .5, y0 - .5, y1 + .5, top, top + 1.4, "paint", "#c8ccce", .1)
    for xx in np.arange(x0, x1 + .1, 6.0):
        for yy in (y0 - .15, y1 + .15):
            if yy > y0 and a - .3 < xx < b + .3:
                continue                      # not in front of the giant door
            h.box(xx - .3, xx + .3, yy - .15, yy + .15, F, top, "paint", "#cfd3d6", .03)
    for yy in np.arange(y0, y1 + .1, 6.0):
        for xx in (x0 - .15, x1 + .15):
            h.box(xx - .15, xx + .15, yy - .3, yy + .3, F, top, "paint", "#cfd3d6", .03)
    h.box(a - 1.2, b + 1.2, y1 - .2, y1 + .4, high, high + 1.4, "paint", "#2b3440", .05)
    for s in (a - .6, b + .6):
        h.box(s - .6, s + .6, y1 - .2, y1 + .4, F, high, "paint", "#2b3440", .05)
    # a flag and the name, big enough to read from the beach
    fx = x0 + 14
    for i, c in enumerate(("#d8242b", "#f4f6f7", "#1f4fa0")):
        h.box(fx - 9, fx + 9, y1 + .3, y1 + .35, top - 16 - i * 4, top - 12 - i * 4, "paint", c, 0)
    write_on(h, "WESTHAVEN", ((b + x1) / 2 + 2, y1 + .4, top - 10), (-1, 0, 0), (0, 0, 1), 5.5, col=NAVY) if False else None
    write_on(h, "RAKETBASIS", ((b + x1) / 2 + 1, y1 + .4, top - 22), (1, 0, 0), (0, 0, 1), 4.2, col=NAVY)
    # inside the walls: steel columns every 6 m, a blue band at the foot, a red one high up,
    # and the flag with the name on the back wall behind the rocket
    wi = 1.0                              # the hall walls are a metre thick (layout.py)
    col_ = "#d4d8db"
    for xx in np.arange(x0 + 6, x1 - 1, 6.0):
        inn.box(xx - .3, xx + .3, y0 + wi, y0 + wi + .5, F, top - .5, "paint", col_, .03)
        if not (a - .8 < xx < b + .8):
            inn.box(xx - .3, xx + .3, y1 - wi - .5, y1 - wi, F, top - .5, "paint", col_, .03)
    for yy in np.arange(y0 + 6, y1 - 1, 6.0):
        inn.box(x0 + wi, x0 + wi + .5, yy - .3, yy + .3, F, top - .5, "paint", col_, .03)
        inn.box(x1 - wi - .5, x1 - wi, yy - .3, yy + .3, F, top - .5, "paint", col_, .03)
    for z0, z1, colr in ((F, F + 3.2, "#2f5d8a"), (top - 7, top - 5.8, "#c4442f")):
        inn.box(x0 + wi, x1 - wi, y0 + wi, y0 + wi + .03, z0, z1, "paint", colr, 0)
        inn.box(x0 + wi, x0 + wi + .03, y0 + wi, y1 - wi, z0, z1, "paint", colr, 0)
        inn.box(x1 - wi - .03, x1 - wi, y0 + wi, y1 - wi, z0, z1, "paint", colr, 0)
        for c0, c1 in (((x0 + wi, a), (b, x1 - wi)) if z0 < high else ((x0 + wi, x1 - wi),)):
            inn.box(c0, c1, y1 - wi - .03, y1 - wi, z0, z1, "paint", colr, 0)
    for i, c in enumerate(("#d8242b", "#f4f6f7", "#1f4fa0")):
        inn.box(x0 + 8, x0 + 26, y0 + wi, y0 + wi + .05, top - 22 - i * 4, top - 18 - i * 4, "paint", c, 0)
    write_on(inn, "WESTHAVEN", (12.0, y0 + wi + .05, top - 20), (1, 0, 0), (0, 0, 1), 5.0, col=NAVY)
    # so the walls are not plain: a row of high windows all round (sky by day, a soft glow at night), dark glass in the
    # same places outside, pipes along the side walls, catwalks with railings, and a big painted 1 on the east wall
    wz0, wz1 = top - 17, top - 11
    SKYP = rgb("#bcd9ee")
    free_front = lambda c: not (a - 3 < c < b + 3) and not (x0 + 3 < c < x0 + 25)     # the giant door, the flag outside
    for c in np.arange(y0 + 3, y1 - 2, 6.0):                      # side walls, between the columns
        for xs, sg in ((x0 + wi, 1), (x1 - wi, -1)):
            inn.box(min(xs, xs + sg * .04), max(xs, xs + sg * .04), c - 2.5, c + 2.5, wz0 - .2, wz1 + .2, "paint", "#2b3440", 0)
            inn.box(min(xs + sg * .04, xs + sg * .06), max(xs + sg * .04, xs + sg * .06), c - 2.35, c + 2.35, wz0, wz1, "glowpaint", SKYP, 0)
            inn.box(min(xs + sg * .06, xs + sg * .1), max(xs + sg * .06, xs + sg * .1), c - .06, c + .06, wz0, wz1, "paint", "#2b3440", 0)
        h.box(x0 - .06, x0, c - 2.35, c + 2.35, wz0, wz1, "darkglass", "#2a3a48", 0)
        h.box(x1, x1 + .06, c - 2.35, c + 2.35, wz0, wz1, "darkglass", "#2a3a48", 0)
    for c in np.arange(x0 + 9, x1 - 2, 6.0):                      # back wall, and the front where it is free
        inn.box(c - 2.5, c + 2.5, y0 + wi, y0 + wi + .04, wz0 - .2, wz1 + .2, "paint", "#2b3440", 0)
        inn.box(c - 2.35, c + 2.35, y0 + wi + .04, y0 + wi + .06, wz0, wz1, "glowpaint", SKYP, 0)
        inn.box(c - .06, c + .06, y0 + wi + .06, y0 + wi + .1, wz0, wz1, "paint", "#2b3440", 0)
        h.box(c - 2.35, c + 2.35, y0 - .06, y0, wz0, wz1, "darkglass", "#2a3a48", 0)
        if free_front(c):
            h.box(c - 2.35, c + 2.35, y1, y1 + .06, wz0, wz1, "darkglass", "#2a3a48", 0)
    # three pipes along each side wall, in front of the columns, on brackets
    for xs, sg in ((x0 + wi, 1), (x1 - wi, -1)):
        for k, (zz, colp) in enumerate(((F + 5.6, YELLOW), (F + 6.2, "#1f6fd0"), (F + 6.8, "#e8ecef"))):
            px_ = xs + sg * (.8 + .25 * k)
            inn.cyl((px_, y0 + wi + .5, zz), (px_, y1 - wi - .5, zz), .14, "paint", colp, 10)
        for c in np.arange(y0 + 6, y1 - 1, 6.0):
            inn.box(min(xs, xs + sg * 1.45), max(xs, xs + sg * 1.45), c - .08, c + .08, F + 5.3, F + 5.42, "steel", DARK, 0)
    for xx in (-27.0, -24.0):                                    # two pipes up the back wall, between the flag and the name
        inn.cyl((xx, y0 + wi + .6, F), (xx, y0 + wi + .6, top - 8), .22, "paint", "#c4442f" if xx < -25 else "#e8ecef", 10)
    # catwalks along both side walls, 24 m up, with a yellow railing and a strut at every column
    cz = G + 24.0
    for xs, sg in ((x0 + wi + .5, 1), (x1 - wi - .5, -1)):
        ya = (L.HALL_LIFT[1] + 3.0) if sg > 0 else y0 + wi
        xr = xs + sg * 1.3
        inn.box(min(xs, xr), max(xs, xr), ya, y1 - wi, cz - .2, cz, "plate", "#8a9096", .02)
        for yy in np.arange(ya + .2, y1 - wi, 2.0):
            inn.cyl((xr - sg * .05, yy, cz), (xr - sg * .05, yy, cz + 1.1), .035, "paint", YELLOW, 6)
        for zz in (cz + .55, cz + 1.1):
            inn.cyl((xr - sg * .05, ya, zz), (xr - sg * .05, y1 - wi, zz), .04, "paint", YELLOW, 6)
        for yy in np.arange(y0 + 6, y1 - 1, 6.0):
            if yy > ya:
                inn.cyl((xs, yy, cz - 2.4), (xr - sg * .1, yy, cz - .2), .07, "steel", DARK, 6)
    # the big 1: a yellow disc with the number on the east wall, in front of the columns
    ex = x1 - wi - .52
    inn.cyl((ex, -198.0, 33.9), (ex - .04, -198.0, 33.9), 7.2, "paint", YELLOW, 48)
    write_on(inn, "1", (ex - .05, -198.0, 30.0), (0, 1, 0), (0, 0, 1), 11.0, col=NAVY)
    # inside: the floor, the platform and the rocket in pieces, the boosters, the gallery, the lift tower
    inn.box(x0 + 1, x1 - 1, y0 + 1, y1 - 1, F - .02, F, "concrete", "#b9b6b0", 0)
    for xx in np.arange(x0 + 6, x1 - 1, 12.0):
        inn.box(xx - .1, xx + .1, y0 + 1, y1 - 1, F, F + .01, "paint", YELLOW, 0)
    px0, px1, py0, py1, pz = L.PLATFORM
    inn.box(px0, px1, py0, py1, F, pz, "steel", "#5a6066", .1)
    for xx in np.arange(px0 + 1, px1, 3.0):
        inn.box(xx - .4, xx + .4, py1 - .02, py1 + .02, F + .3, pz - .3, "steel", "#40454a", 0)
    cx, cy = (px0 + px1) / 2, (py0 + py1) / 2
    rocket(inn, cx, cy, pz + 2.6, 30.4, name="WESTHAVEN")
    for yy in (-203.0, -194.0):
        inn.cyl((4, yy, F + 3.0), (24, yy, F + 3.0), 2.4, "gloss", WHITE, 20)
        inn.cyl((24, yy, F + 3.0), (27, yy, F + 3.0), 2.4, "gloss", WHITE, 20, r2=.4)
        inn.cyl((3.2, yy, F + 3.0), (4, yy, F + 3.0), 1.6, "steel", DARK, 16)
        for xx in (7, 20):
            inn.box(xx - .5, xx + .5, yy - 2.2, yy + 2.2, F, F + 1.4, "paint", YELLOW, .03)
    gx0, gx1, gy0, gy1, gz = L.GALLERY
    inn.box(gx0, gx1, gy0, gy1, gz - .5, gz, "plate", "#8a9096", .03)
    for xx in np.arange(gx0, gx1, 2.0):
        inn.cyl((xx, gy1, gz), (xx, gy1, gz + 1.1), .04, "paint", YELLOW, 6)
    inn.cyl((gx0, gy1, gz + 1.1), (gx1, gy1, gz + 1.1), .05, "paint", YELLOW, 8)
    for xx in np.arange(gx0 + 6, gx1, 12.0):
        inn.cyl((xx, gy1 - .4, gz - .5), (xx, y0 + 1, gz - 6), .15, "steel", DARK, 6)
    lx, ly = L.HALL_LIFT
    lattice(inn, lx - 2.2, lx + 2.2, ly - 2.2, ly + 2.2, F, gz + 3.0, "#8a9096", 4.0, .12)
    # the hook of the crane holds the second stage high up
    rocket(inn, -15.0, -198.0, top - 42.0, 18.0, upper=True)
    for s in (-1, 1):
        inn.cyl((-15 + s * 1.5, -198, top - 24.0), (-15, -198, top - 6.5), .04, "steel", DARK, 6)
    for xx in (-45, -15, 15):
        for yy in (-213, -183):
            inn.box(xx - 1.2, xx + 1.2, yy - .3, yy + .3, top - 3.2, top - 3.0, "lamp", "#fff6e2", 0)
    # high-bay lamps under the roof in rows
    for xx in np.arange(x0 + 8, x1 - 4, 12.0):
        for yy in (-218.0, -198.0, -178.0):
            inn.cyl((xx, yy, top - 1.0), (xx, yy, top - 2.2), .08, "steel", DARK, 6)
            inn.cyl((xx, yy, top - 2.2), (xx, yy, top - 2.9), .3, "paint", "#3a4048", 14, r2=.75)
            inn.cyl((xx, yy, top - 2.88), (xx, yy, top - 2.92), .68, "lamp", rgb("#fff6e2"), 14)
    # scaffolding round the rocket: two steel towers with work decks on three sides; the side to the door is open
    sx0, sx1, sy0, sy1 = cx - 6.6, cx + 6.6, cy - 6.6, cy + 3.0
    for ax, ay in ((sx0, sy0), (sx1, sy0), (sx0, sy1), (sx1, sy1)):
        lattice(inn, ax - .7, ax + .7, ay - .7, ay + .7, pz, pz + 30.0, "#d8a21c", 3.0, .07)
    for h in (pz + 8.0, pz + 15.5, pz + 23.0):
        inn.box(sx0, sx1, sy0 - .7, sy0 + 2.0, h - .15, h, "plate", "#8a9096", .02)
        inn.box(sx0 - .7, sx0 + 2.0, sy0, sy1 + .7, h - .15, h, "plate", "#8a9096", .02)
        inn.box(sx1 - 2.0, sx1 + .7, sy0, sy1 + .7, h - .15, h, "plate", "#8a9096", .02)
        for a, b in (((sx0 - .7, sy0 - .7), (sx1 + .7, sy0 - .7)), ((sx0 - .7, sy0 - .7), (sx0 - .7, sy1 + .7)), ((sx1 + .7, sy0 - .7), (sx1 + .7, sy1 + .7))):
            for dz in (.55, 1.1):
                inn.cyl((a[0], a[1], h + dz), (b[0], b[1], h + dz), .04, "paint", YELLOW, 6)
    # hazard stripes round the platform, a walkway, and a yellow ring at the door
    for xx in np.arange(px0 - 1.0, px1 + 1.0, .8):
        for yy in (py0 - 1.0, py1 + .2):
            inn.box(xx, xx + .4, yy, yy + .8, F, F + .012, "paint", YELLOW, 0)
            inn.box(xx + .4, xx + .8, yy, yy + .8, F, F + .012, "paint", "#1a1b1d", 0)
    for yy in np.arange(py0 - 1.0, py1 + 1.0, .8):
        for xx in (px0 - 1.0, px1 + .2):
            inn.box(xx, xx + .8, yy, yy + .4, F, F + .012, "paint", YELLOW, 0)
            inn.box(xx, xx + .8, yy + .4, yy + .8, F, F + .012, "paint", "#1a1b1d", 0)
    inn.box(x0 + 2, x1 - 2, y1 - 6.0, y1 - 4.0, F, F + .01, "paint", "#2f6fb0", 0)
    for xx in np.arange(x0 + 4, x1 - 2, 4.0):
        inn.box(xx, xx + 1.6, y1 - 5.15, y1 - 4.85, F + .01, F + .014, "paint", WHITE, 0)
    # crates and a tool cart by the wall
    for i, (xx, yy) in enumerate(((x1 - 6, y0 + 4), (x1 - 8.5, y0 + 4), (x1 - 6, y0 + 6.5), (x0 + 5, y1 - 10))):
        inn.box(xx - 1.1, xx + 1.1, yy - 1.1, yy + 1.1, F, F + 1.8 + .4 * (i % 2), "wood", "#a37b4f", .04)
    c = parts["Crane"]
    c.box(-1.5, 1.5, -29, 29, -1.0, 1.4, "paint", YELLOW, .08)
    c.box(-2.5, 2.5, -3, 3, -2.2, -1.0, "paint", "#2b3440", .05)
    c.cyl((0, 0, -2.2), (0, 0, -18.0), .05, "steel", DARK, 6)
    c.box(-.6, .6, -.6, .6, -18.6, -18.0, "paint", YELLOW, .05)


def rocket(part, x, y, z, high, upper=False, name=None):
    """A stage of the big rocket: white with black rolls, engines below or the capsule on top; cable runs,
    hatches and a grey ring where the stages meet; the name down its side towards +y."""
    r = 4.4 if not upper else 3.6
    part.cyl((x, y, z), (x, y, z + high), r, "gloss", WHITE, 32)
    for k in range(1, 5):
        zz = z + high * k / 5
        part.cyl((x, y, zz - .6), (x, y, zz), r + .02, "paint", "#1a1b1d", 32)
    part.cyl((x, y, z + high - 1.4), (x, y, z + high - .9), r + .03, "steel", "#8a9096", 32)
    for a in (.35, 2.6):
        cx, cy = x + (r + .08) * math.cos(a), y + (r + .08) * math.sin(a)
        part.put(Part().box(-.1, .14, -.22, .22, 1.2, high - 1.6, "paint", "#5d6670", .02), at=[(cx, cy, z)], yaw=a)
        for zz in np.arange(z + 3.0, z + high - 2, 5.5):
            part.put(Part().box(-.05, .22, -.3, .3, 0, .5, "paint", "#3a4048", .02), at=[(cx, cy, zz)], yaw=a)
    for zz in (z + high * .3, z + high * .62):
        part.box(x - .45, x + .45, y + r - .05, y + r + .05, zz, zz + .9, "paint", "#d9dde0", .02)
        part.box(x - .5, x + .5, y + r - .06, y + r + .04, zz - .05, zz + .95, "paint", "#3a4048", .01)
    if name:
        write_on(part, name, (x, y + r + .03, z + high * .5), (0, 0, -1), (1, 0, 0), 1.7, col=NAVY)
    if upper:
        part.cyl((x, y, z + high), (x, y, z + high + 6), r, "gloss", WHITE, 32, r2=1.2)
        part.cyl((x, y, z + high + 6), (x, y, z + high + 7.2), 1.2, "paint", RED, 16, r2=.2)
        part.cyl((x, y, z - 2.5), (x, y, z), 1.6, "steel", DARK, 16, r2=2.4)
    else:
        part.cyl((x, y, z - .4), (x, y, z + .2), r * .82, "steel", "#2e3134", 24)
        for a in range(5):
            ang = a * 2 * PI / 5
            ex, ey = x + 2.2 * math.cos(ang), y + 2.2 * math.sin(ang)
            part.cyl((ex, ey, z - .2), (ex, ey, z - .7), .45, "steel", "#55595e", 12)
            part.cyl((ex, ey, z - .7), (ex, ey, z - 2.6), .55, "steel", "#3a3d40", 18, r2=1.15)
            part.cyl((ex, ey, z - 2.6), (ex, ey, z - 2.7), 1.15, "steel", "#8a6a3a", 18)
        part.box(x - r, x + r, y - .1, y + .1, z + high - 3, z + high, "paint", RED, 0)


def outside():
    d = parts["Dish"]
    x, y = L.DISH
    d.box(x - 4, x + 4, y - 4, y + 4, G - .2, G + 1.0, "concrete", "#b9b4aa", .08)
    d.cyl((x, y, G + 1.0), (x, y, G + 6.0), 2.2, "paint", WHITE, 24, r2=1.6)
    t = parts["DishTop"]
    origins["DishTop"] = (x, y, G + 6.0)
    for s in (-1, 1):
        t.box(x - .5, x + .5, y + s * 4.6 - .3, y + s * 4.6 + .3, G + 6.0, G + 11.0, "paint", WHITE, .05)
    t.box(x - 1.5, x + 1.5, y - 5, y + 5, G + 6.0, G + 6.6, "paint", WHITE, .05)
    prof = [(.01, 0), (3, .45), (6, 1.8), (8.5, 3.6), (8.7, 3.75)]
    dish = Part().lathe(prof, "paint", "#f0f1ef", 36, at=(0, 0, 0))
    dish.lathe([(8.7, 3.6), (6, 1.65), (3, .3), (.01, -.15)], "paint", "#c7cbcd", 36, at=(0, 0, 0))
    dish.cyl((0, 0, 0), (0, 0, 6.5), .18, "steel", "#8a8f94", 8)
    dish.ball((0, 0, 6.6), .5, "paint", WHITE, 12, 6)
    for a in range(4):
        ang = a * PI / 2
        dish.cyl((7.5 * math.cos(ang), 7.5 * math.sin(ang), 3.0), (0, 0, 6.4), .07, "steel", "#8a8f94", 6)
    R = np.array([[1, 0, 0], [0, math.cos(.9), -math.sin(.9)], [0, math.sin(.9), math.cos(.9)]])
    t.put(dish, at=[(x, y, G + 10.5)], R=R)
    g = parts["Garden"]
    for k, (gx, gy, hw, high) in enumerate(L.GARDEN):
        r = hw * .8
        col = (WHITE, "#e9e2cf", WHITE)[k]
        g.box(gx - hw - .6, gx + hw + .6, gy - hw - .6, gy + hw + .6, G - .1, G + .4, "concrete", "#b9b4aa", .05)
        g.cyl((gx, gy, G + .4), (gx, gy, G + high * .78), r, "gloss", col, 20)
        g.cyl((gx, gy, G + high * .78), (gx, gy, G + high), r, "gloss", col, 20, r2=.05)
        g.cyl((gx, gy, G + high * .5), (gx, gy, G + high * .52), r + .01, "paint", (RED, "#1f4fa0", "#1a1b1d")[k], 20)
        for a in range(4):
            ang = a * PI / 2 + .4
            fin = Part().box(0, hw * 1.5, -.04, .04, 0, high * .14, "paint", (RED, "#1f4fa0", "#1a1b1d")[k], .02)
            g.put(fin, at=[(gx + r * .9 * math.cos(ang), gy + r * .9 * math.sin(ang), G + .4)], yaw=ang)
    for i, x2 in enumerate((-120, -110, -100)):
        g.cyl((x2, 205, G), (x2, 205, G + 14), .08, "steel", "#d0d4d8", 8)
        g.box(x2 + .1, x2 + 4.5, 204.98, 205.02, G + 11, G + 13.8, "fabric", ("#d8242b", "#f4f6f7", "#1f4fa0")[i], 0)
    # the lift cars: an open cage that goes up and down with him
    lc = parts["Lift"]
    lc.box(-1.4, 1.4, -1.4, 1.4, -.12, 0, "plate", "#9aa0a5", .02)
    for sx in (-1, 1):
        for sy in (-1, 1):
            lc.cyl((sx * 1.35, sy * 1.35, 0), (sx * 1.35, sy * 1.35, 2.6), .05, "paint", YELLOW, 6)
    lc.box(-1.4, 1.4, -1.4, 1.4, 2.6, 2.72, "plate", "#9aa0a5", .02)
    for sy in (-1, 1):
        lc.cyl((-1.35, sy * 1.35, 1.1), (1.35, sy * 1.35, 1.1), .04, "paint", YELLOW, 6)
    lc.cyl((1.35, -1.35, 1.1), (1.35, 1.35, 1.1), .04, "paint", YELLOW, 6)
    # the doors: the great one of the hall goes up, the others slide
    hd = parts["HallDoor"]
    a, b, high = L.AH_DOOR
    w = b - a
    hd.box(-w / 2, w / 2, -.4, .4, 0, high - F, "plate", "#c3c8cc", .05)
    for zz in np.arange(2, high - F, 4.0):
        hd.box(-w / 2, w / 2, -.46, .46, zz, zz + .3, "paint", "#9aa0a5", .02)
    dr = parts["Door"]
    dr.box(-.06, .06, -1.6, 1.6, 0, 3.0, "darkglass", "#2a3a48", .02)
    dr.box(-.08, .08, -1.65, 1.65, 3.0, 3.12, "paint", "#5a6066", .02)


def space():
    """What is up there: the space station, the capsule, its parachutes and an astronaut who waves."""
    s = parts["Station"]
    W = "#eceeef"
    s.cyl((-22, 0, 0), (22, 0, 0), 3.0, "plate", W, 28)
    for xx in (-22, -11, 0, 11, 22):
        s.cyl((xx - .3, 0, 0), (xx + .3, 0, 0), 3.15, "paint", "#c9ccce", 28)
    s.cyl((0, -12, 0), (0, 12, 0), 2.6, "plate", W, 24)
    s.ball((0, 0, 0), 3.6, "plate", W, 24, 12)
    s.cyl((22, 0, 0), (28, 0, 0), 1.6, "steel", "#9aa0a5", 20)
    s.cyl((28, 0, 0), (28.4, 0, 0), 2.2, "paint", YELLOW, 20)
    # the truss: an open steel lattice along y, so the earth shows through it
    for xx in (-1.5, 1.5):
        for zz in (3.0, 6.0):
            s.cyl((xx, -45, zz), (xx, 45, zz), .16, "steel", "#c9ccd0", 8)
    ring = [(-1.5, 3.0), (1.5, 3.0), (1.5, 6.0), (-1.5, 6.0)]
    for yy in np.arange(-45, 45.1, 3.0):
        for k in range(4):
            a, b = ring[k], ring[(k + 1) % 4]
            s.cyl((a[0], yy, a[1]), (b[0], yy, b[1]), .1, "steel", "#aab0b5", 6)
            if yy < 44.9:
                s.cyl((a[0], yy, a[1]), (b[0], yy + 3, b[1]), .07, "steel", "#aab0b5", 6)
    for sy in (-1, 1):
        # at both ends the solar wings stand up and hang down from the truss, blue cells in a gold frame
        y0, y1 = sorted((sy * 31.0, sy * 45.0))
        for z0, z1 in ((6.5, 22.0), (-13.0, 2.5)):
            s.box(-.12, .12, y0, y1, z0, z1, "gloss", "#1f3f8f", 0)
            for zz in (z0, z1):
                s.box(-.16, .16, y0, y1, zz - .12, zz + .12, "steel", "#c9a24a", 0)
            for yy in (y0, y1):
                s.box(-.16, .16, yy - .12, yy + .12, z0, z1, "steel", "#c9a24a", 0)
            for zz in np.arange(z0 + 1.94, z1 - .5, 1.94):
                s.box(-.14, .14, y0, y1, zz - .03, zz + .03, "steel", "#9fb2d8", 0)
            s.box(-.14, .14, (y0 + y1) / 2 - .03, (y0 + y1) / 2 + .03, z0, z1, "steel", "#9fb2d8", 0)
            s.cyl((0, (y0 + y1) / 2, 6.0 if z0 > 3 else 3.0), (0, (y0 + y1) / 2, z0 if z0 > 3 else z1), .18, "steel", "#aab0b5", 8)
        s.box(-6, 6, sy * 14 - 1.5, sy * 14 + 1.5, -6, -.5, "plate", WHITE, .05)
    for xx in (-16, -6, 6, 16):
        s.cyl((xx, -3.05, .6), (xx, -3.2, .6), .5, "glass", "#9fd0e6", 12)
        s.cyl((xx, -3.0, .6), (xx, -3.05, .6), .62, "glowpaint", "#ffe9b0", 12)
    s.box(-4, 4, 2.8, 3.2, -2.0, 2.0, "paint", "#1f4fa0", 0)
    write_on(s, "WESTHAVEN", (-14, -3.05, -1.1), (-1, 0, 0), (0, 0, 1), .9, col=NAVY)
    c = parts["Capsule"]
    c.lathe([(2.0, 0), (2.05, .15), (1.9, .4), (1.2, 2.4), (.55, 3.0), (0, 3.05)], "gloss", WHITE, 28)
    c.lathe([(.01, -.1), (1.6, -.05), (2.0, 0)], "paint", "#6b5a48", 28)          # the heat shield: smooth and tan, not a rock
    c.cyl((0, 0, 2.9), (0, 0, 3.4), .45, "steel", "#9aa0a5", 16)
    for a in (0.6, 2.2, 3.9):
        c.cyl((1.6 * math.cos(a), 1.6 * math.sin(a), 1.4), (1.68 * math.cos(a), 1.68 * math.sin(a), 1.45), .28, "darkglass", "#1a2530", 12)
    c.box(1.45, 1.75, -.55, .55, .5, 1.5, "paint", "#5a6066", .03)
    c.box(-.08, .08, -1.9, -1.7, .6, 1.2, "paint", RED, 0)
    ch = parts["Chutes"]
    for k, a in enumerate((0, 2.1, 4.2)):
        cx, cy = 6.5 * math.cos(a), 6.5 * math.sin(a)
        canopy = Part().lathe([(.01, 4.5), (2.5, 4.2), (4.2, 3.1), (5.0, 1.6), (5.0, 1.4)], "fabric", (RED, WHITE, RED)[k], 24)
        canopy.lathe([(5.0, 1.45), (4.9, 1.55), (4.1, 3.0), (2.4, 4.05), (.01, 4.35)], "fabric", "#f0e6dc", 24)
        ch.put(canopy, at=[(cx, cy, 22)])
        for b in range(6):
            ang = b * PI / 3
            ch.cyl((cx + 4.9 * math.cos(ang), cy + 4.9 * math.sin(ang), 23.4), (0, 0, 3.4), .02, "steel", "#dddddd", 4)
    a = parts["Astronaut"]
    suit(a, 0, 0, 0, 1.6, wave=True)


def make():
    tower(); arm(); mission(); hall(); outside(); space()


def shots(night=False):
    obs = export("Space", parts, origins, fbx=False)
    stage(G, 3000, night=night)
    for name, ob in obs.items():
        if name in ("Station", "Capsule", "Chutes", "Astronaut"):
            ob.location = (0, 0, -100)
    place(obs["DishTop"], *L.DISH, G + 6.0)
    place(obs["Lift"], L.TOWER[0], L.TOWER[1], F)
    place(obs["HallDoor"], -15, L.AH_Y[1] - .5, F + 30)
    if not L.LAMPS:
        L.build()
    for i, q in enumerate(L.LAMPS):
        li = bpy.data.lights.new("lamp%d" % i, "POINT")
        li.energy, li.color, li.shadow_soft_size = q[7] / L.CANDELA, q[4:7], .3
        lo = bpy.data.objects.new("lamp%d" % i, li)
        lo.location = (q[0], -q[1], q[2])
        bpy.context.scene.collection.objects.link(lo)
    out = ROOT / "work" / "rail" / "shots"
    tag = "night" if night else "day"
    inside = "inside" in argv
    if not inside:
        shoot(out / ("space_centre_%s.png" % tag), (-170, 260, 40), (-10, -40, 30), 30)
        shoot(out / ("space_tower_%s.png" % tag), (-28, -60, 82), (0, -10, 76), 26)
    shoot(out / ("space_control_%s.png" % tag), (26, 159, F + 3.6), (-4, 133, F + 1.8), 18)
    shoot(out / ("space_chair_%s.png" % tag), (.8, 148.6, 3.95 + 1.2), (.8, 138, 4.3), 22)
    shoot(out / ("space_suits_%s.png" % tag), (-15.5, 141, F + 1.7), (-24, 131, F + 1.3), 20)
    shoot(out / ("space_hall_%s.png" % tag), (22, -172, 12), (-20, -205, 22), 20)
    if inside:
        return
    place(obs["Station"], 0, 0, 500)
    place(obs["Capsule"], 30, 8, 498)
    place(obs["Astronaut"], 12, -18, 503, 2.4)
    shoot(out / ("space_station_%s.png" % tag), (60, -70, 520), (0, 0, 500), 30)


make()
if "shots" in argv:
    shots("night" in argv)
else:
    export("Space", parts, origins, fbx="fbx" in argv, inside=("MissionInside", "HallInside"))
