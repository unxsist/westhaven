"""The one description of the rocket launch centre: the tower with its lift and arm, mission control
with the big red button and the suit room, the assembly hall with its gallery, and what stands outside.

Plain Python, no Blender: the mesh scripts (build.py) and the collision data (Source/Eiland/IslandSpace.inl)
both read from here. Game axes: x east, y south, z up, metres, yaw clockwise seen from above.
Local x and y are measured from the middle of the launch pad (RocketX, RocketY); z is the height above
the sea, like everywhere else on the island. Run `python3 layout.py` to write the .inl.
"""
import math
from pathlib import Path

PI = math.pi
N, S, E, W = -PI / 2, PI / 2, 0.0, PI

G = 3.0                       # the ground of the launch centre (Ground in IslandSim.h)
F = G + .05                   # the top of a floor that lies on the ground

# ------------------------------------------------------------------ the rocket and its tower
# The rocket stands on the pad (a block of 66 x 66 m, 9 m high, made by IslandPlaces.inl) with its foot at G + 15.5.
# He sits in the capsule 60 m above that foot (Spaceport::Carry): that is the floor of the arm.
ROCKET_R = 6.1
ARM_Z = G + 15.5 + 60.0       # 78.5
TOWER = (0.0, -41.0)          # middle of the tower, north of the pad
TOWER_HALF = 6.0
TOWER_TOP = 104.0             # the lattice ends above the tip of the rocket
ARM_HALF = 2.5
ARM_END = -ROCKET_R - .5      # the white room at the end of the arm closes against the capsule
HATCH = (0.0, ARM_END - 1.9, ARM_Z)

# ------------------------------------------------------------------ mission control
MC_X = (-30.0, 30.0)
MC_Y = (130.0, 162.0)         # the window wall faces north, onto the pad 130 m away
MC_ROOF = G + 8.0
WALL = .4
HALL_X0 = -12.0               # the suit room lies west of this wall, the control room east of it
TIERS = [(140.0, 146.0, F + .45), (146.0, 152.0, F + .9), (152.0, MC_Y[1] - WALL, F + 1.35)]
BUTTON_DESK = (4.0, 14.0, 134.4, 135.6, F + .9)
MC_DOOR = (16.4, 19.6)        # the main door, at the back, up a short flight of steps
SUIT_DOOR = (-24.0, -20.4)    # the suit room has its own door at ground level

# ------------------------------------------------------------------ the assembly hall
AH_X = (-60.0, 30.0)
AH_Y = (-228.0, -168.0)       # 90 x 60 m; the giant door faces south, towards the pad
AH_ROOF = G + 70.0
AH_DOOR = (-30.0, 0.0, G + 55.0)
PLATFORM = (-27.0, -3.0, -212.0, -188.0, F + 4.0)
GALLERY = (-59.0, 29.0, -227.0, -219.0, G + 40.05)
HALL_LIFT = (-55.0, -223.0)

# ------------------------------------------------------------------ outside
DISH = (-200.0, 200.0)
GARDEN = [(-95.0, 186.0, 1.6, 28.0), (-80.0, 186.0, 1.3, 22.0), (-65.0, 186.0, 1.1, 17.0)]   # x, y, half width, height

SLABS, STAIRS, BASINS, GLIDES, PIECES, DOORS, LAMPS, NOOKS = [], [], [], [], [], [], [], []


def slab(x0, x1, y0, y1, low, top, tag=""):
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    assert x1 - x0 > .01 and y1 - y0 > .01 and top > low, (x0, x1, y0, y1, low, top)
    SLABS.append((x0, x1, y0, y1, low, top, tag))


def rail(x0, y0, x1, y1, z, h=1.1):
    t = .08
    slab(min(x0, x1) - t, max(x0, x1) + t, min(y0, y1) - t, max(y0, y1) + t, z, z + h, "rail")


def stair(x0, y0, z0, x1, y1, z1, half_):
    STAIRS.append((x0, y0, z0, x1, y1, z1, half_))


def glide(name, line, speed, lift=False):
    GLIDES.append(dict(id=name, line=line, speed=speed, lift=lift))


def nook(name, x, y, z, yaw, reach=1.6):
    NOOKS.append((name, x, y, z, yaw, reach))


CANDELA = .2                  # the same scale as the ship: Cycles watts to the game's candela


def lamp(x, y, z, reach, rgb, power):
    LAMPS.append((x, y, z, reach) + tuple(rgb) + (round(power * CANDELA, 1),))


WARM, WHITE, COOL, RED = (1, .8, .58), (1, .95, .88), (.8, .9, 1), (1, .25, .18)


def wall_x(x0, x1, y, low, top, gaps=()):
    """A wall along x at y (thickness WALL, inwards from y), with door gaps (a, b, top of the opening)."""
    cuts = sorted(gaps)
    at = x0
    for a, b, high in cuts:
        if a - at > .05:
            slab(at, a, y, y + WALL, low, top, "wall")
        if top - high > .05:
            slab(a, b, y, y + WALL, high, top, "lintel")
        at = b
    if x1 - at > .05:
        slab(at, x1, y, y + WALL, low, top, "wall")


def wall_y(x, y0, y1, low, top, gaps=()):
    at = y0
    for a, b, high in sorted(gaps):
        if a - at > .05:
            slab(x, x + WALL, at, a, low, top, "wall")
        if top - high > .05:
            slab(x, x + WALL, a, b, high, top, "lintel")
        at = b
    if y1 - at > .05:
        slab(x, x + WALL, at, y1, low, top, "wall")


# ================================================================== the parts
def tower():
    x, y = TOWER
    h = TOWER_HALF
    slab(x - h, x + h, y - h, y + h, G - .4, F, "floor")
    # The lattice is closed up to the arm, with a door on the north side. He walks round inside to the lift.
    wall_x(x - h, x + h, y - h, F, ARM_Z - .6, [(x - 1.7, x + 1.7, F + 3.2)])
    slab(x - h, x + h, y + h - WALL, y + h, F, ARM_Z - .6, "wall")
    slab(x - h, x - h + WALL, y - h, y + h, F, ARM_Z - .6, "wall")
    slab(x + h - WALL, x + h, y - h, y + h, F, ARM_Z - .6, "wall")
    # At the top: a platform with a railing all round, open towards the arm.
    slab(x - h, x + h, y - h, y + h, ARM_Z - .6, ARM_Z, "deck")
    rail(x - h, y - h, x + h, y - h, ARM_Z)
    rail(x - h, y - h, x - h, y + h, ARM_Z)
    rail(x + h, y - h, x + h, y + h, ARM_Z)
    rail(x - h, y + h, x - ARM_HALF, y + h, ARM_Z)
    rail(x + ARM_HALF, y + h, x + h, y + h, ARM_Z)
    glide("torenlift", [(x, y, F), (x, y, ARM_Z)], 5.0, lift=True)
    nook("toren", x + 3.2, y - h - 3.0, G, S, 2.4)


def arm():
    x, y = TOWER
    y0 = y + TOWER_HALF
    slab(x - ARM_HALF, x + ARM_HALF, y0, ARM_END, ARM_Z - .6, ARM_Z, "arm")
    rail(x - ARM_HALF, y0, x - ARM_HALF, ARM_END, ARM_Z)
    rail(x + ARM_HALF, y0, x + ARM_HALF, ARM_END, ARM_Z)
    # The closed hatch of the white room: he opens it with the button, he cannot walk off the end.
    slab(x - ARM_HALF, x + ARM_HALF, ARM_END - .4, ARM_END, ARM_Z, ARM_Z + 2.6, "hatch")
    nook("luik", HATCH[0], HATCH[1], HATCH[2], S, 2.2)


def mission():
    x0, x1 = MC_X
    y0, y1 = MC_Y
    slab(x0, x1, y0, y1, G - .4, F, "floor")
    slab(x0, x1, y0, y1, MC_ROOF, MC_ROOF + .6, "roof")
    wall_x(x0, x1, y0, F, MC_ROOF)                                         # the window wall: glass from the sill up
    wall_x(x0, x1, y1 - WALL, F, MC_ROOF, [(SUIT_DOOR[0], SUIT_DOOR[1], F + 3.0), (MC_DOOR[0], MC_DOOR[1], TIERS[-1][2] + 3.0)])
    wall_y(x0, y0, y1, F, MC_ROOF)
    wall_y(x1 - WALL, y0, y1, F, MC_ROOF)
    wall_y(HALL_X0, y0 + WALL, y1 - WALL, F, MC_ROOF, [(131.0, 135.0, F + 3.0)])
    # The control room: an open floor before the window, then three tiers that step up to the back.
    for a, b, top in TIERS:
        slab(HALL_X0 + WALL, x1 - WALL, a, b, F, top, "tier")
        # A row of desks along the front of each tier, with aisles at both ends and in the middle.
        for d0, d1 in ((HALL_X0 + 2.2, 6.0), (12.0, x1 - 2.4)):
            slab(d0, d1, a + .6, a + 1.8, top, top + .85, "desk")
    bx0, bx1, by0, by1, top = BUTTON_DESK
    slab(bx0, bx1, by0, by1, F, top, "desk")
    nook("knop", (bx0 + bx1) / 2, by1 + 1.5, F, N, 2.2)
    nook("raam", -4.0, y0 + 2.4, F, N, 2.6)
    # Steps up to the main door at the back.
    mid = sum(MC_DOOR) / 2
    stair(mid, y1 + 6.0, G, mid, y1, TIERS[-1][2], 1.6)
    slab(mid - 1.6, mid + 1.6, y1, y1 + 3.0, G, G + .65, "understair")   # nobody walks in under the top steps
    # The suit room: lockers, a bench, and the white suits on their rack.
    slab(x0 + WALL, x0 + 1.2, 136.0, 158.0, F, F + 2.2, "lockers")
    slab(-22.0, -20.0, 140.0, 152.0, F, F + .45, "bench")
    slab(-28.0, -14.0, y0 + WALL, y0 + 1.4, F, F + 2.5, "rack")
    nook("pak", -21.0, y0 + 3.4, F, N, 2.2)
    nook("controle", mid, y1 + 8.5, G, N, 3.0)


def hall():
    x0, x1 = AH_X
    y0, y1 = AH_Y
    t = 1.0
    slab(x0, x1, y0, y1, G - .4, F, "floor")
    slab(x0, x1, y0, y1, AH_ROOF, AH_ROOF + 1.0, "roof")
    slab(x0, x0 + t, y0, y1, F, AH_ROOF, "wall")
    slab(x1 - t, x1, y0, y1, F, AH_ROOF, "wall")
    slab(x0, x1, y0, y0 + t, F, AH_ROOF, "wall")
    a, b, high = AH_DOOR
    slab(x0, a, y1 - t, y1, F, AH_ROOF, "wall")
    slab(b, x1, y1 - t, y1, F, AH_ROOF, "wall")
    slab(a, b, y1 - t, y1, high, AH_ROOF, "lintel")
    # The mobile launcher with the first stage on it; stairs up its south side.
    px0, px1, py0, py1, top = PLATFORM
    slab(px0, px1, py0, py1, F, top, "platform")
    cx, cy = (px0 + px1) / 2, (py0 + py1) / 2
    slab(cx - 4.5, cx + 4.5, cy - 4.5, cy + 4.5, top, top + 33.0, "stage")
    rail(px0, py0, px1, py0, top)
    rail(px0, py0, px0, py1, top)
    rail(px1, py0, px1, py1, top)
    rail(px0, py1, cx - 1.6, py1, top)
    rail(cx + 1.6, py1, px1, py1, top)
    stair(cx, py1 + 8.0, F, cx, py1, top, 1.4)
    for side in (-1.0, 1.0):
        slab(cx + side * 1.4, cx + side * 1.56, py1, py1 + 8.0, F, top + 1.1, "rail")   # the sides of the stairs
    # Two boosters lie on their cradles, waiting for their turn.
    for by in (-203.0, -194.0):
        slab(4.0, 24.0, by - 2.4, by + 2.4, F, F + 5.6, "booster")
    # The gallery along the north wall, high up under the crane.
    gx0, gx1, gy0, gy1, gz = GALLERY
    slab(gx0, gx1, gy0, gy1, gz - .5, gz, "gallery")
    rail(gx0, gy1, gx1, gy1, gz)
    lx, ly = HALL_LIFT
    glide("hallift", [(lx, ly, F), (lx, ly, gz)], 5.0, lift=True)
    nook("hal", -15.0, y1 + 10.0, G, N, 3.0)
    nook("galerij", -15.0, gy0 + 4.0, gz, S, 3.0)
    nook("lanceerplatform", cx + 6.0, py1 - 3.0, top, N, 2.6)


def outside():
    x, y = DISH
    slab(x - 4.0, x + 4.0, y - 4.0, y + 4.0, G, G + 6.0, "dish")
    for gx, gy, h, high in GARDEN:
        slab(gx - h, gx + h, gy - h, gy + h, G, G + high, "garden")
    nook("schotel", x + 9.0, y, G, W, 3.0)
    nook("raketten", -80.0, 178.0, G, S, 3.0)
    nook("start", -48.0, 12.0, G, W, 3.0)
    nook("lift", -41.0, 2.0, G, E, 3.0)            # the quick way into the rocket, at the foot of the pad (Spaceport::LiftX)


def lamps():
    for x in (-6.0, 8.0, 22.0):
        for y in (136.0, 150.0):
            lamp(x, y, MC_ROOF - .4, 14, COOL, 700)
    lamp(-21.0, 146.0, F + 3.2, 12, WARM, 500)              # under the lower ceiling of the suit room
    lamp(-21.0, 156.0, F + 3.2, 9, WHITE, 300)
    lamp(-21.0, 132.6, F + 2.6, 7, WARM, 220)               # the niches with the suits
    lamp(9.0, 135.0, F + 2.4, 6, RED, 120)                  # the glow of the button
    for x in (-45.0, -15.0, 15.0):
        for y in (-213.0, -183.0):
            lamp(x, y, AH_ROOF - 3.0, 45, WHITE, 6000)
    lamp(-15.0, -223.0, GALLERY[4] + 2.6, 16, WARM, 600)
    x, y = TOWER
    lamp(x, y + 3.0, ARM_Z + 3.0, 14, WHITE, 600)
    lamp(x, ARM_END - 2.0, ARM_Z + 2.4, 8, WHITE, 300)
    lamp(x, y, F + 2.8, 8, WARM, 300)


OUT = ["Tower", "Arm", "Mission", "MissionGlass", "Hall", "Dish", "Garden"]
IN = ["MissionInside", "HallInside"]


def pieces():
    for n in OUT:
        PIECES.append(("SM_Space" + n, False, 0, 0, 0, 0))
    for n in IN:
        PIECES.append(("SM_Space" + n, True, 0, 0, 0, 0))
    # What moves has its origin on its own axis.
    PIECES.append(("SM_SpaceDishTop", False, DISH[0], DISH[1], G + 6.0, 0))
    PIECES.append(("SM_SpaceCrane", True, -15.0, -198.0, AH_ROOF - 6.0, 0))
    PIECES.append(("SM_SpaceLift", False, TOWER[0], TOWER[1], F, N))
    PIECES.append(("SM_SpaceLift", True, HALL_LIFT[0], HALL_LIFT[1], F, E))


def doors():
    a, b, high = AH_DOOR
    DOORS.append(("SM_SpaceHallDoor", (a + b) / 2, AH_Y[1] - .5, F, 0.0, b - a, 2))
    for d in (SUIT_DOOR, MC_DOOR):
        DOORS.append(("SM_SpaceDoor", (d[0] + d[1]) / 2, MC_Y[1] - WALL / 2, F if d is SUIT_DOOR else TIERS[-1][2], math.pi / 2, d[1] - d[0], 1))


def build():
    if SLABS:
        return
    tower(); arm(); mission(); hall(); outside(); lamps(); pieces(); doors()


# ================================================================== writing the .inl
def num(v):
    s = "%.3f" % v
    s = s.rstrip("0")
    if s in ("-0.", "-.", "."):
        s = "0."
    return s


def write(path):
    out = ["// Made by Tools/space/layout.py. Do not edit: change the layout there and run it again.",
           "// The rocket launch centre. Local metres around the middle of the launch pad; z is the height above the sea.",
           "#pragma once", '#include "IslandInside.h"', "namespace island", "{", "namespace space_", "{"]
    for i, g in enumerate(GLIDES):
        out.append("inline constexpr Waypoint Line%d[]={%s};" % (i, ",".join("{%s,%s,%s}" % tuple(num(c) for c in w) for w in g["line"])))

    def table(kind, name, rows):
        out.append("inline constexpr %s %s[]={" % (kind, name))
        line = "    "
        for r in rows:
            cell = "{" + ",".join(r) + "},"
            if len(line) + len(cell) > 150:
                out.append(line)
                line = "    "
            line += cell
        out.append(line)
        out.append("};")
    flag = lambda b: "true" if b else "false"
    table("Slab", "Slabs", [[num((a + b) / 2), num((c + d) / 2), num((b - a) / 2), num((d - c) / 2), num(lo), num(hi)] for a, b, c, d, lo, hi, _ in SLABS])
    table("Stair", "Stairs", [[num(v) for v in s[:7]] for s in STAIRS])
    out.append("inline constexpr Basin Basins[]={{0.,0.,0.,0.,0.,0.}};")
    table("Glide", "Glides", [['"%s"' % g["id"], "Line%d" % i, str(len(g["line"])), num(g["speed"]), flag(g["lift"])] for i, g in enumerate(GLIDES)])
    table("Piece", "Pieces", [['"%s"' % p[0], flag(p[1])] + [num(v) for v in p[2:]] for p in PIECES])
    table("Door", "Doors", [['"%s"' % d[0]] + [num(v) for v in d[1:6]] + [str(d[6])] for d in DOORS])
    table("Lamp", "Lamps", [[num(v) for v in l] for l in LAMPS])
    table("Nook", "Nooks", [['"%s"' % n[0]] + [num(v) for v in n[1:]] for n in NOOKS])
    out.append("}")
    out.append('inline constexpr Inside SpaceInside{"ruimtevaart",RocketX,RocketY,0.,space_::Slabs,%d,space_::Stairs,%d,space_::Basins,0,space_::Glides,%d,'
               "space_::Pieces,%d,space_::Doors,%d,space_::Lamps,%d,space_::Nooks,%d};" %
               tuple(len(v) for v in (SLABS, STAIRS, GLIDES, PIECES, DOORS, LAMPS, NOOKS)))
    out.append("}")
    Path(path).write_text("\n".join(out) + "\n", encoding="ascii")
    print("SPACE_LAYOUT slabs %d stairs %d glides %d pieces %d doors %d lamps %d nooks %d" %
          tuple(len(v) for v in (SLABS, STAIRS, GLIDES, PIECES, DOORS, LAMPS, NOOKS)))


build()
if __name__ == "__main__":
    write(Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandSpace.inl")
