"""The plan of the castle: every measure that both the model (kasteel.py) and the game (IslandCastle.inl) need.
Metres around the middle of the yard: x east, y south, z above the yard. Plain python: python3 burcht.py writes IslandCastle.inl."""
import math
from pathlib import Path
PI = math.pi
HERE = Path(__file__).resolve().parent

SIDE, THICK, HIGH = 33.0, 3.0, 9.0                          # middle of the walls, how thick, how high
CORNERS = ((-33, -33, 5.5, 17, 0), (33, -33, 5.5, 21, 1), (33, 33, 5.5, 15, 0), (-33, 33, 5.5, 19, 1))   # x, y, radius, height, roof
GATE = 7.3                                                   # middle of the two towers beside the gate
LEVEL, DEEP = -.6, 1.5                                       # the water of the moat, and how deep
BANK0, BANK1 = 44.5, 50.0                                    # where the bank begins to rise and where it is as high as the yard
KEEP = (-11.0, 11.0, 3.0, 25.0, 20.0)                        # x0 x1 y0 y1 top
HALL, CEIL = .45, 12.0
TOWER = (-20.0, 16.0, 5.0, 30.0)                             # x, y, radius, top
IN, OUT = 5.1, 8.1                                           # the stair round it
MID = (IN + OUT) / 2
DOOR0, DOOR1 = 330, 390                                    # where it is level, beside the roof of the keep


def rise(turn):
    """Height of the winding stair after `turn` degrees (0: east, beside the keep; clockwise from above)."""
    line = ((0, 4.0), (DOOR0, 20.0), (DOOR1, 20.0), (585, 30.0), (606, 30.0))
    for (a, z), (b, w) in zip(line, line[1:]):
        if turn <= b:
            return z + (w - z) * (turn - a) / (b - a)
    return 30.0


def spot(turn, r=MID):
    a = math.radians(turn)
    return TOWER[0] + r * math.cos(a), TOWER[1] + r * math.sin(a)


# The slide: from the top of the tower past the dragon, over the yard and the wall, along the moat and round the corner tower into the water beside the bridge.
SLIDE = [(-14.6, 19.9, 30), (-11.6, 21.6, 29.4), (-7.0, 21.2, 28.3), (-3.8, 17.0, 27.0), (-3.4, 10.4, 25.6), (-4.6, 3.4, 24.2), (-8.6, -3.6, 22.6), (-16, -7.4, 20.3), (-25, -9.0, 17.8), (-33, -10.6, 15.6),
         (-39.4, -14.2, 13.4), (-42.6, -20.4, 11.3), (-42.9, -28, 8.9), (-42.0, -36, 6.4), (-37.2, -41.6, 4.2), (-30, -42.9, 2.4), (-24.2, -41.7, 1.0), (-19, -40.2, .05)]


def smooth(q, n):
    """Catmull-Rom through the points, n pieces per point."""
    p = [tuple(2 * a - b for a, b in zip(q[0], q[1]))] + list(q) + [tuple(2 * a - b for a, b in zip(q[-1], q[-2]))]
    out = []
    for i in range(1, len(p) - 2):
        for k in range(n):
            t = k / n
            out.append(tuple(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) for a, b, c, d in zip(*p[i - 1:i + 3])))
    out.append(tuple(map(float, q[-1])))
    return out


slabs, stairs, basins, pieces, lamps, nooks = [], [], [], [], [], []


def slab(x0, x1, y0, y1, low, top):
    slabs.append(((x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, low, top))


def plan():
    s, t = SIDE, THICK / 2
    # ---- the yard, the bridge
    slab(-31.6, 31.6, -31.6, 31.6, -.5, .06)
    slab(-4.6, 4.6, -36.6, -31.6, -2.6, .06)        # down to the bottom of the moat: under a thin sill he swam into a hollow where nobody could see him
    slab(-3.2, 3.2, -52.5, -36.6, -.45, .06)
    slab(-3.2, 3.2, -52.2, -44.4, -2.6, .06)       # its foot in the bank: between the side walls was a pocket under the deck where he could stand unseen in the water
    for q in (-1, 1):
        slab(min(q * 3.2, q * 3.7), max(q * 3.2, q * 3.7), -52.2, -45.6, -2.4, .95)
    # ---- walls, towers, gate
    for q in (-1, 1):
        slab(q * s - t, q * s + t, -s, s, -2.6, HIGH)
        slab(min(q * 4.9, q * s), max(q * 4.9, q * s), -s - t, -s + t, -2.6, HIGH)
        slab(q * GATE - 2.7, q * GATE + 2.7, -34 - 2.7, -34 + 2.7, -2.6, 14)
        slab(min(q * 3.7, q * 5.2), max(q * 3.7, q * 5.2), -36.4, -31.6, -2.6, 6.2)
    slab(-s, s, s - t, s + t, -2.6, HIGH)
    # their foot, drawn 70 cm thicker up to just above the water: hollow it was a slit he could stand in, out of sight
    foot = -.54
    slab(-s, s, s + t, s + t + .7, -2.6, foot)
    for q in (-1, 1):
        slab(min(q * (s + t), q * (s + t + .7)), max(q * (s + t), q * (s + t + .7)), -s, s, -2.6, foot)
        slab(min(q * 10, q * s), max(q * 10, q * s), -s - t - .7, -s - t, -2.6, foot)
        for a, b in ((2.3, 3.2), (1.15, 3.6)):                          # and of the towers beside the gate
            slab(q * GATE - a, q * GATE + a, -34 - b, -34, -2.6, foot)
    slab(-5, 5, -36.4, -31.6, 6.2, 12.6)
    for x, y, r, h, _ in CORNERS:
        slab(x - r * .8, x + r * .8, y - r * .8, y + r * .8, -2.6, h + 1)
        # their round foot, drawn wider than that core: behind its thin outline were two pockets of 3.5 m2 he could hop into and not swim out of
        for a, b in ((4.8, 4.13), (5.2, 3.68), (5.55, 3.11), (5.87, 2.46), (6.12, 1.61)):
            slab(x - a, x + a, y - b, y + b, -2.6, foot)
            slab(x - b, x + b, y - a, y + a, -2.6, foot)
    # ---- the keep: a hall with a throne, and a flat roof
    x0, x1, y0, y1, top = KEEP
    w = 1.6
    slab(-5, 5, y0 - 2.8, y0 + 4, -.5, .15)
    slab(-5, 5, y0 - 1.6, y0 + 4, -.5, .30)
    slab(x0, x1, y0, y1, -.6, HALL)
    slab(x0, x1, y0, y1, CEIL, top)
    slab(x0, x0 + w, y0, y1, HALL, CEIL)
    slab(x1 - w, x1, y0, y1, HALL, CEIL)
    slab(x0, x1, y1 - w, y1, HALL, CEIL)
    slab(x0, -3, y0, y0 + w, HALL, CEIL)
    slab(3, x1, y0, y0 + w, HALL, CEIL)
    slab(-3, 3, y0, y0 + w, 6.6, CEIL)
    for q in (-1, 1):
        for y in (8, 12.6, 17.2):
            slab(q * 5.6 - .45, q * 5.6 + .45, y - .45, y + .45, HALL, CEIL)
        slab(min(q * 7.0, q * 8.6), max(q * 7.0, q * 8.6), 7.0, 16.6, HALL, HALL + .9)
    slab(-5.0, 5.0, 17.9, y1 - w, HALL, .75)
    slab(-4.4, 4.4, 18.8, y1 - w, HALL, 1.05)
    slab(-.95, .95, 22.5, 23.4, 1.05, 4.6)
    # the edge of the roof, open where the stair comes by
    for a, b, c, d in ((x0, x1, y0, y0 + .5), (x0, x1, y1 - .5, y1), (x1 - .5, x1, y0, y1), (x0, x0 + .5, y0, 12.1), (x0, x0 + .5, 19.9, y1)):
        slab(a, b, c, d, top, top + 1.0)
    slab(-13.3, -8.8, 12.0, 20.0, 19.4, top)                              # the landing: wide enough to count as a floor (more than 4.4 m), into the roof
    # ---- the high tower, as near to round as boxes get
    tx, ty, r, top = TOWER
    for a, b in ((4.7, 1.8), (4.3, 2.6), (3.55, 3.55), (2.6, 4.3), (1.8, 4.7)):
        slab(tx - a, tx + a, ty - b, ty + b, -.5, top - .4)
    slab(tx - 4.2, tx + 5, ty - 5, ty + 5, top - .4, top)
    slab(tx - 3.0, tx + 4.4, ty - 6.7, ty, top - .4, top)
    slab(tx, tx + 6.7, ty - 3.6, ty + 3.6, top - .4, top)
    slab(tx - 3.2, tx + 4.0, ty, ty + 6.7, top - .4, top)
    slab(tx - 4.1, tx + 3.0, ty - 7.9, ty - 3, top - .4, top)
    for a in range(-63, 168, 9):
        if abs(a - 36) < 10:
            continue
        x, y = spot(a, 7.0)
        slab(x - .55, x + .55, y - .55, y + .55, top - .4, top + 1.1)
    slab(tx - .55, tx + .55, ty - .55, ty + .55, top, top + .85)          # the foot of the flagpole
    # the stair: straight beside the keep, then round and round
    x = spot(0)[0]
    stairs.append((x, 5.6, .06, x, 16.0, 4.0, 1.42, 0))
    stairs.append((x, 15.4, 4.0, x, 16.0, 4.0, 1.42, 0))
    for q in (-1, 1):                                        # the walls beside the straight flight
        for k in range(5):
            y = 6.2 + k * 1.96
            slab(x + q * 1.62 - .12, x + q * 1.62 + .12, y, y + 1.96, 0, 1.0 + 3.94 * (y + 1 - 5.6) / 10.4)
    slab(tx - 4.6, tx + 3.0, ty - 8.4, ty - 7.9, TOWER[3] - .4, TOWER[3] + 1.1)        # beside the end of the stair
    slab(tx + 2.8, tx + 3.3, ty - 8.4, ty - 6.2, TOWER[3] - .4, TOWER[3] + 1.1)
    for k in range(4):                                       # what fills it below
        y = 7.6 + k * 2.1
        slab(x - 1.5, x + 1.5, y, y + 2.1 + (0 if k < 3 else .2), -.4, .06 + 3.94 * (y - 5.6) / 10.4 - .03)
    for i in range(606 // 6):
        a, b = i * 6, i * 6 + 6
        stairs.append((*spot(a), rise(a), *spot(b), rise(b), 1.46, .36))
    # ---- the well, the market
    slab(-15.6, -12.4, -11.6, -8.4, 0, 1.0)
    for y in (-22.0, -14.6, -7.2):
        slab(25.0, 27.4, y - 1.9, y + 1.9, 0, 1.0)
    slab(8.4, 12.2, -28.0, -25.6, 0, 1.0)
    # ---- the dragon sleeps on the roof, curled round the star; his tail leaves a gap in the north west
    for k in range(-4, 10):
        a = math.radians(k * 18)
        x, y, h = DRAGON[0] + 3.75 * math.cos(a), DRAGON[1] + 3.75 * math.sin(a), 1.0 if k < 7 and k > -3 else .8
        slab(x - h, x + h, y - h, y + h, 20, 21.7 if h == 1 else 21.3)
    x, y = DRAGON[0] - 5.35, DRAGON[1] + 1.35
    slab(x - .95, x + .95, y - .7, y + .7, 20, 21.2)                      # his head
    # ---- the moat: deep, and a shallow edge on the outside
    a, b, c = SIDE + THICK / 2, BANK0, BANK0 + 1.5
    for lo, hi, d in ((a, b, DEEP), (b, c, .93)):
        m, h = (lo + hi) / 2, (hi - lo) / 2
        basins.extend([(0, -m, hi, h, LEVEL, d), (0, m, hi, h, LEVEL, d), (-m, 0, h, lo, LEVEL, d), (m, 0, h, lo, LEVEL, d)])
    # ---- what he can do
    nooks.extend([("poort", 0, -55, 0, PI / 2, 1.5), ("troon", 0, 21.0, 1.05, -PI / 2, 1.7), ("kasteelvlag", TOWER[0] + 1.6, TOWER[1], 30, PI, 1.9), ("kasteelput", -11.4, -10, .06, PI, 1.8), ("draak", -8.2, 14.6, 20, 0, 1.5),
                  ("telescoop", TOWER[0] + 5.0 * math.cos(math.radians(-34)), TOWER[1] + 5.0 * math.sin(math.radians(-34)), 30, math.radians(-34), 1.3)])
    # ---- lamps in the hall and on the walls
    warm = (1, .72, .42)
    lamps.extend([(0, 8.5, 7.6, 15, *warm, 110), (0, 15.5, 7.6, 15, *warm, 110), (0, 21.0, 6.5, 11, 1, .8, .55, 70), (-7.8, 12, 5, 9, *warm, 45), (7.8, 12, 5, 9, *warm, 45)])


DRAGON = (1.6, 12.2)                                         # the middle of his curl on the roof; the star hangs in it
PIECES = [("SM_PlekKPoort", 0, 0, -34, 0, 0), ("SM_PlekKBurcht", 0, 0, 0, 0, 0), ("SM_PlekKZaal", 1, 0, 0, 0, 0), ("SM_PlekKHoog", 0, TOWER[0], TOWER[1], 0, 0),
          ("SM_PlekKGlij", 0, 0, 0, 0, 0), ("SM_PlekKPlein", 0, 0, 0, 0, 0), ("SM_PlekKBrug", 0, 0, 0, 0, 0)]


def num(v):
    s = "%.4g" % v if abs(v) < 1000 else "%.2f" % v
    s = "%.3f" % v
    s = s.rstrip("0")
    return "0." if s in ("-0.", "0.") else s


def write(path):
    plan()
    out = ["// Made by Tools/plek/burcht.py. Do not edit: change the plan there and run it again.",
           "// The castle in the bay. Local metres around the middle of the yard; z is the height above it.", "#pragma once", '#include "IslandInside.h"', "namespace island", "{", "namespace castle_", "{"]

    def table(kind, name, rows, f):
        out.append("inline constexpr %s %s[]={" % (kind, name))
        line = "    "
        for r in rows:
            q = "{" + f(r) + "},"
            if len(line) + len(q) > 160:
                out.append(line)
                line = "    "
            line += q
        out.extend([line, "};"])
    f = lambda r: ",".join(num(v) for v in r)
    table("Waypoint", "Slide", smooth(SLIDE, 5), f)
    table("Slab", "Slabs", slabs, f)
    table("Stair", "Stairs", stairs, f)
    table("Basin", "Basins", basins, f)
    table("Glide", "Glides", [0], lambda r: '"torenglijbaan",Slide,%d,10.5,false' % (len(SLIDE) * 5 - 4))
    table("Piece", "Pieces", PIECES, lambda r: '"%s",%s,%s' % (r[0], "true" if r[1] else "false", f(r[2:])))
    table("Lamp", "Lamps", lamps, f)
    table("Nook", "Nooks", nooks, lambda r: '"%s",%s' % (r[0], f(r[1:])))
    tx, ty, r, top = TOWER
    out.append("// The winding stair: the middle, the two edges he can walk between, and from which turn (degrees) to which height it goes.")
    out.append("inline constexpr Winding Windings[]={{%s,{0.,%d.,%d.,585.},{4.,20.,20.,30.},%d.,%d.}};" % (f((tx, ty, IN, OUT)), DOOR0, DOOR1, DOOR0 - 2, DOOR1 + 2))
    out.append("inline constexpr double DragonX=%s,DragonY=%s,Roof=20.,Water=%s,TowerX=%s,TowerY=%s,TowerTop=%s;" % tuple(num(v) for v in (*DRAGON, LEVEL, tx, ty, top)))
    out.append("}")
    out.append('inline constexpr Inside CastleInside{"kasteel",CastleX,CastleY,CastleZ,castle_::Slabs,%d,castle_::Stairs,%d,castle_::Basins,%d,castle_::Glides,1,castle_::Pieces,%d,nullptr,0,castle_::Lamps,%d,castle_::Nooks,%d,castle_::Windings,1};'
               % (len(slabs), len(stairs), len(basins), len(PIECES), len(lamps), len(nooks)))
    out.append("}")
    Path(path).write_text("\n".join(out) + "\n")
    print("PLAN %d slabs, %d stairs, %d pools -> %s" % (len(slabs), len(stairs), len(basins), path))


if __name__ == "__main__":
    write(HERE.parents[1] / "Source/Eiland/IslandCastle.inl")
