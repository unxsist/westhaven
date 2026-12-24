"""The plan of the launch centre by the sea (round six): measures that the models (lanceer.py, vlucht.py, lanceerhal.py) and the game (IslandSpace.inl) share.
Local x (east) and y (south) from the middle of the launch pad (RocketX, RocketY); z is the height above the sea, the ground lies at 3.
python3 lanceerplan.py writes Source/Eiland/IslandSpace.inl. What moves (rocket, arm, crane, boosters) is in IslandRocket.cpp with the same numbers."""
import math
from pathlib import Path
PI = math.pi
N, S, E, W = -PI / 2, PI / 2, 0.0, PI
G = 3.0
F = G + .05
DECK = G + 6.0                                   # the platform: Spaceport::Deck
TABLE = G + 15.5                                 # where the engines stand: Spaceport::Table
SEAT = TABLE + 60.0                              # the arm with the hatch: Spaceport::Seat
PAD = (-30.0, 30.0, -38.0, 26.0)                 # the platform
TRENCH = (-7.0, 30.0, 7.0)                       # x from, to, half its width; open towards the sea
RAMP = (10.0, -5.0)                              # the floor of the trench climbs from here to here
STAIRS = (-42.0, -30.0, 4.0)                     # from the avenue up to the platform
TOWER = (0.0, -24.0, 5.0)                        # middle, half its width
TOWER_TOP = 94.0
SHAFT = (24 * math.cos(.36), -24 + 24 * math.sin(.36), 4.2)     # where the new nose comes up
RING = 5.0
LEGS = (8.3, 9.4, 1.3)                           # the four legs of the table
GATE = -46.0                                     # Spaceport::LiftX
HATCH = (0.0, -6.2)
# mission control, as it was: the crew sits at the same desks
MC_X, MC_Y, MC_ROOF, WALL, HALL_X0 = (-30.0, 30.0), (130.0, 162.0), G + 8.0, .4, -12.0
TIERS = [(140.0, 146.0, F + .45), (146.0, 152.0, F + .9), (152.0, MC_Y[1] - WALL, F + 1.35)]
BUTTON_DESK = (4.0, 14.0, 134.4, 135.6, F + .9)
MC_DOOR, SUIT_DOOR, WEST_DOOR = (16.4, 19.6), (-24.0, -20.4), (143.0, 147.0)
ROOF_STAIR = (32.0, 160.0, 139.0, 1.4)           # outside, up to the terrace on the roof: x, y from, y to, half its width
TERRACE = MC_ROOF + .6
# the assembly hall
AH_X, AH_Y, AH_ROOF = (-60.0, 30.0), (-228.0, -168.0), G + 70.0
AH_DOOR = (-30.0, 0.0, G + 55.0)
PLATFORM = (-27.0, -3.0, -212.0, -188.0, F + 4.0)
GALLERY = (-59.0, 29.0, -227.0, -219.0, G + 40.05)
HALL_LIFT = (-55.0, -223.0)
SLIDE_AT = (22.0, -222.0)                        # the great slide from the gallery: the middle of its spiral
COLOURS = [(-46.0, -176.0), (-41.5, -176.0), (-37.0, -176.0), (2.5, -176.0), (7.0, -176.0)]      # the floor plates that give the rocket another coat
SPARE = (4.0, 24.0, (-203.0, -194.0))            # two boosters on their cradles
# outside
TANKS = [(88.0, -62.0, 8.5), (88.0, -92.0, 8.5)]                   # great balls
LONG = [(112.0 + 9.0 * k, -108.0, -64.0) for k in range(3)]        # lying tanks: x, y from, to
WATER = (-44.0, -58.0)                                             # the water tower that is a whale
MASTS = [(-50.0, 40.0), (52.0, 44.0), (52.0, -66.0)]
CIRCLES = [(112.0, 205.0), (112.0, 285.0)]                         # Spaceport::PadX, PadY
CIRCLE_R, CIRCLE_FOOT = 17.0, (-1.8, -4.6)        # the shore runs away under them: how far down their sides go
APRON = (92.0, 100.0, 189.6, 200.0)                                # from the end of the path to the first circle
WALKWAY = (109.0, 115.0, 221.7, 268.3)                             # over the water from the one to the other
LEGS_AT = (233.4, 245.0, 256.6)
SEA_STEPS = (87.9, 95.1, 285.0, 2.2, -.75, G + .014, 20)           # x of the foot, of the top, middle y, half its width, height of the foot, of the top, how many
BALL_STEPS, BALL_OUT = 10, .85                                                    # the winding steps round the great balls, in straight bits
OVER = (52.0, 54.4)                                                # x from, to: here he steps over the pipes
CUSHION = (-88.0, 58.0, 17.0, 2.4)                                 # Spaceport::LandX, LandY
DISH = (-200.0, 200.0)
GARDEN = [(-216.0, 172.0, 1.7, 26.0), (-196.0, 166.0, 1.3, 20.0), (-178.0, 174.0, 1.9, 31.0), (-160.0, 166.0, 1.1, 15.0), (-142.0, 173.0, 1.5, 23.0)]
BOARD = (-120.0, -34.0)

SLABS, STAIRS_, GLIDES, PIECES, DOORS, LAMPS, NOOKS = [], [], [], [], [], [], []


def ball_deck(x, y, r):
    """The place at the waist of a great ball, at the end of its steps."""
    a = PI * .15
    return x + (r + 1.45) * math.cos(a), y + (r + 1.45) * math.sin(a) + 1.0


def slab(x0, x1, y0, y1, low, top, tag=""):
    x0, x1, y0, y1 = min(x0, x1), max(x0, x1), min(y0, y1), max(y0, y1)
    assert x1 - x0 > .01 and y1 - y0 > .01 and top > low, (x0, x1, y0, y1, low, top)
    SLABS.append((x0, x1, y0, y1, low, top, tag))


def rail(x0, y0, x1, y1, z, h=1.1, t=.08):
    slab(min(x0, x1) - t, max(x0, x1) + t, min(y0, y1) - t, max(y0, y1) + t, z, z + h, "rail")


def ring(x, y, r, low, top, thick=.4, n=16, tag="ring"):
    """A round wall of upright blocks."""
    for k in range(n):
        a = 2 * PI * (k + .5) / n
        w = PI * r / n
        cx, cy = x + r * math.cos(a), y + r * math.sin(a)
        hx, hy = abs(math.sin(a)) * w + abs(math.cos(a)) * thick / 2, abs(math.cos(a)) * w + abs(math.sin(a)) * thick / 2
        slab(cx - hx, cx + hx, cy - hy, cy + hy, low, top, tag)


def disc(x, y, r, low, top, n=7, tag="disc"):
    """A round floor or post of strips."""
    for k in range(n):
        y0, y1 = -r + 2 * r * k / n, -r + 2 * r * (k + 1) / n
        w = math.sqrt(max(0, r * r - ((y0 + y1) / 2) ** 2))
        if w > .05:
            slab(x - w, x + w, y + y0, y + y1, low, top, tag)


def wall_x(x0, x1, y, low, top, gaps=(), t=WALL):
    at = x0
    for a, b, high in sorted(gaps):
        if a - at > .05:
            slab(at, a, y, y + t, low, top, "wall")
        if top - high > .05:
            slab(a, b, y, y + t, high, top, "lintel")
        at = b
    if x1 - at > .05:
        slab(at, x1, y, y + t, low, top, "wall")


def wall_y(x, y0, y1, low, top, gaps=(), t=WALL):
    at = y0
    for a, b, high in sorted(gaps):
        if a - at > .05:
            slab(x, x + t, at, a, low, top, "wall")
        if top - high > .05:
            slab(x, x + t, a, b, high, top, "lintel")
        at = b
    if y1 - at > .05:
        slab(x, x + t, at, y1, low, top, "wall")


CANDELA = .2
WARM, WHITE, COOL, RED = (1, .8, .58), (1, .95, .88), (.8, .9, 1), (1, .25, .18)


def lamp(x, y, z, reach, rgb, power):
    LAMPS.append((x, y, z, reach) + tuple(rgb) + (round(power * CANDELA, 1),))


def nook(name, x, y, z, yaw, reach=1.6):
    NOOKS.append((name, x, y, z, yaw, reach))


def pad():
    x0, x1, y0, y1 = PAD
    t0, t1, h = TRENCH
    slab(x0, x1, y0, -h, 1.0, DECK, "platform")
    slab(x0, x1, h, y1, 1.0, DECK, "platform")
    slab(x0, RAMP[1], -h, h, 1.0, DECK, "platform")
    slab(RAMP[1] - .1, t1, -h, h, 1.0, F, "trench")
    STAIRS_.append((RAMP[0], 0.0, F, RAMP[1], 0.0, DECK, h - .05))
    STAIRS_.append((STAIRS[0], 0.0, G, STAIRS[1], 0.0, DECK, STAIRS[2]))
    for k in (1, 2, 3):                                                  # closed under the steps, as far as he could get stuck
        a, b = STAIRS[0] + 12 * k / 4, STAIRS[0] + 12 * (k + 1) / 4
        slab(a, b, -STAIRS[2], STAIRS[2], 1.0, G + 6 * k / 4 - .1, "understair")
    for q in (-1, 1):                                                    # the sides of the stairs
        slab(STAIRS[0], STAIRS[1], q * STAIRS[2] - .25, q * STAIRS[2] + .25, G, G + 1.2, "side")
        slab(STAIRS[0] + 4, STAIRS[1], q * STAIRS[2] - .25, q * STAIRS[2] + .25, G, G + 3.6, "side")
        slab(STAIRS[0] + 8, STAIRS[1], q * STAIRS[2] - .25, q * STAIRS[2] + .25, G, G + 6.0, "side")
        rail(STAIRS[1], q * STAIRS[2], STAIRS[1], y0 if q < 0 else y1, DECK)
    rail(x0, y0, x1, y0, DECK)
    rail(x0, y1, x1, y1, DECK)
    for q in (-1, 1):
        rail(x1, q * h, x1, y0 if q < 0 else y1, DECK)
        rail(RAMP[0] - 6.0, q * h, x1, q * h, DECK)                      # along the trench; beside the ramp it is low enough to step off
    # the launch table on its legs: a frame with a hole for the engines
    lx, ly, r = LEGS
    for sx in (-1, 1):
        for sy in (-1, 1):
            slab(sx * lx - r, sx * lx + r, sy * ly - r, sy * ly + r, DECK, TABLE - 1.9, "leg")
    a, b = TABLE - 1.9, TABLE - .9
    slab(-10.5, 10.5, -11.2, -4.7, a, b, "table")
    slab(-10.5, 10.5, 4.7, 11.2, a, b, "table")
    slab(-10.5, -9.1, -4.7, 4.7, a, b, "table")
    slab(9.1, 10.5, -4.7, 4.7, a, b, "table")
    # the shaft of the new nose, with a fence round it
    sx, sy, r = SHAFT
    for q in (-1, 1):
        rail(sx - RING, sy + q * RING, sx + RING, sy + q * RING, DECK, 1.15, .14)
        rail(sx + q * RING, sy - RING, sx + q * RING, sy + RING, DECK, 1.15, .14)


def tower():
    x, y, h = TOWER
    top = SEAT - .6
    # A lattice, closed up to the arm by mesh; the door is on the west, where the stairs come up.
    wall_y(x - h, y - h, y + h, DECK, top, [(y - 1.8, y + 1.8, DECK + 3.2)])
    slab(x + h - WALL, x + h, y - h, y + h, DECK, top, "wall")
    slab(x - h, x + h, y - h, y - h + WALL, DECK, top, "wall")
    slab(x - h, x + h, y + h - WALL, y + h, DECK, top, "wall")
    slab(x - h, x + h, y - h, y + h, top, SEAT, "deck")
    rail(x - h, y - h, x + h, y - h, SEAT)
    rail(x - h, y - h, x - h, y + h, SEAT)
    rail(x + h, y - h, x + h, y + h, SEAT)
    rail(x - h, y + h, x - 1.6, y + h, SEAT)
    rail(x + 1.6, y + h, x + h, y + h, SEAT)
    for sx in (-1, 1):
        for sy in (-1, 1):
            slab(x + sx * h - .45, x + sx * h + .45, y + sy * h - .45, y + sy * h + .45, SEAT, TOWER_TOP, "post")
    slab(x - h, x + h, y - h, y + h, TOWER_TOP, TOWER_TOP + .8, "roof")
    GLIDES.append(dict(id="torenlift", line=[(x + 1.0, y, DECK + .05), (x + 1.0, y, SEAT)], speed=7.0, lift=True))
    nook("toren", x - h - 2.6, y, DECK, E, 2.4)
    nook("luik", HATCH[0], HATCH[1], SEAT, S, 2.2)


def mission():
    x0, x1 = MC_X
    y0, y1 = MC_Y
    slab(x0, x1, y0, y1, G - .4, F, "floor")
    slab(x0, x1, y0, y1, MC_ROOF, TERRACE, "roof")
    wall_x(x0, x1, y0, F, MC_ROOF)
    wall_x(x0, x1, y1 - WALL, F, MC_ROOF, [(SUIT_DOOR[0], SUIT_DOOR[1], F + 3.0), (MC_DOOR[0], MC_DOOR[1], TIERS[-1][2] + 3.0)])
    wall_y(x0, y0, y1, F, MC_ROOF, [(WEST_DOOR[0], WEST_DOOR[1], F + 3.0)])
    wall_y(x1 - WALL, y0, y1, F, MC_ROOF)
    wall_y(HALL_X0, y0 + WALL, y1 - WALL, F, MC_ROOF, [(131.0, 135.0, F + 3.0)])
    for a, b, top in TIERS:
        slab(HALL_X0 + WALL, x1 - WALL, a, b, F, top, "tier")
        for d0, d1 in ((HALL_X0 + 2.2, 6.0), (12.0, x1 - 2.4)):
            slab(d0, d1, a + .6, a + 1.8, top, top + .85, "desk")
            k = 0
            while d0 + .5 + 1.6 * k < d1 - .8 - 1e-6:                       # the chairs of who sits there
                cx = d0 + 1.0 + 1.6 * k
                slab(cx - .26, cx + .26, a + 2.18, a + 2.70, top, top + .50, "chair")
                k += 1
    bx0, bx1, by0, by1, top = BUTTON_DESK
    slab(bx0, bx1, by0, by1, F, top, "desk")
    nook("vluchtkoek", HALL_X0 + WALL + 1.6, 138.6, F, W, 1.5)
    nook("knop", (bx0 + bx1) / 2, by1 + 1.5, F, N, 2.2)
    nook("raam", -4.0, y0 + 2.4, F, N, 2.6)
    nook("rookkleur", 21.0, y0 + 3.2, F, N, 2.4)                         # the desk that gives the smoke a colour
    slab(17.5, 24.5, y0 + 1.0, y0 + 2.1, F, F + 1.0, "desk")
    slab(HALL_X0 + WALL, HALL_X0 + WALL + .75, 135.55, 139.45, F, F + 1.0, "bar")
    mid = sum(MC_DOOR) / 2
    STAIRS_.append((mid, y1 + 6.0, G, mid, y1, TIERS[-1][2], 1.6))
    slab(mid - 1.6, mid + 1.6, y1, y1 + 3.0, G, G + .65, "understair")
    # the suit room: lockers with an aisle to the west door between them, benches, the rack with the white suits
    slab(x0 + WALL, x0 + 1.2, 133.4, 141.6, F, F + 2.2, "lockers")
    slab(x0 + WALL, x0 + 1.2, 148.4, 158.0, F, F + 2.2, "lockers")
    slab(-22.0, -20.0, 148.0, 156.0, F, F + .45, "bench")
    slab(-28.0, -14.0, y0 + WALL, y0 + 1.4, F, F + 2.5, "rack")
    nook("pak", -21.0, y0 + 3.4, F, N, 2.2)
    nook("controle", mid, y1 + 8.5, G, N, 3.0)
    # the terrace on the roof: railings, a stand of three rows that looks at the rocket, the telescope
    sx, sy0, sy1, sh = ROOF_STAIR
    STAIRS_.append((sx, sy0, G, sx, sy1, TERRACE, sh))
    slab(x1, sx + sh, sy1 - 3.0, sy1, TERRACE - .4, TERRACE, "landing")
    STAIRS_.append(((x1 + sx + sh) / 2, sy1, TERRACE, (x1 + sx + sh) / 2, sy1 - 2.6, TERRACE, (sx + sh - x1) / 2))     # a floor this narrow only counts as a stair, here one without a slope
    rail(sx + sh, sy1 - 3.0, sx + sh, sy1, TERRACE)
    rail(x1, sy1 - 3.0, sx + sh, sy1 - 3.0, TERRACE)
    for k in (1, 2, 3):
        a, b = sy0 + (sy1 - sy0) * k / 4, sy0 + (sy1 - sy0) * (k + 1) / 4
        slab(sx - sh, sx + sh, a, b, G, G + (TERRACE - G) * k / 4 - .1, "understair")
    for k in range(12):                                                   # the railings on both sides of the stair, which climb with it
        a, b = sy0 + (sy1 - sy0) * k / 12, sy0 + (sy1 - sy0) * (k + 1) / 12
        for q in (-1, 1):
            slab(sx + q * sh - .05, sx + q * sh + .05, a, b, G + (TERRACE - G) * k / 12, G + (TERRACE - G) * (k + 1) / 12 + .95, "rail")
    rail(x0, y0, x1, y0, TERRACE)
    rail(x0, y1, x1, y1, TERRACE)
    rail(x0, y0, x0, y1, TERRACE)
    rail(x1, sy1, x1, y1, TERRACE)
    rail(x1, y0, x1, sy1 - 3.0, TERRACE)
    for k in range(3):
        slab(-24.0, 14.0, 146.0 + 2.2 * k, 152.6, TERRACE, TERRACE + .45 * (k + 1) - .40, "stand")
    STAIRS_.append((-5.0, 145.6, TERRACE, -5.0, 152.2, TERRACE + 1.35, 19.0))
    slab(-24.0, 14.0, 152.2, 156.8, TERRACE, TERRACE + 1.35, "stand")
    nook("dakkijker", 22.0, y0 + 2.0, TERRACE, N, 2.2)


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
    px0, px1, py0, py1, top = PLATFORM
    slab(px0, px1, py0, py1, F, top, "platform")
    cx, cy = (px0 + px1) / 2, (py0 + py1) / 2
    disc(cx, cy, 3.7, top, top + 44.0, 5, "stage")
    rail(px0, py0, px1, py0, top)
    rail(px0, py0, px0, py1, top)
    rail(px1, py0, px1, py1, top)
    rail(px0, py1, cx - 1.6, py1, top)
    rail(cx + 1.6, py1, px1, py1, top)
    STAIRS_.append((cx, py1 + 8.0, F, cx, py1, top, 1.4))
    for q in (-1, 1):
        slab(cx + q * 1.4, cx + q * 1.56, py1, py1 + 8.0, F, top + 1.1, "rail")
    sx0, sx1, ys = SPARE
    for by in ys:
        slab(sx0, sx1, by - 2.4, by + 2.4, F, F + 5.6, "booster")
    gx0, gx1, gy0, gy1, gz = GALLERY
    slab(gx0, gx1, gy0, gy1, gz - .5, gz, "gallery")
    rail(gx0, gy1, SLIDE_AT[0] - 1.2, gy1, gz)
    rail(SLIDE_AT[0] + 1.2, gy1, gx1, gy1, gz)
    lx, ly = HALL_LIFT
    GLIDES.append(dict(id="hallift", line=[(lx, ly, F), (lx, ly, gz)], speed=7.0, lift=True))
    # The great slide: from the gallery in a spiral down to the floor, three and a half times round.
    cx2, r = SLIDE_AT[0], 6.0
    cy2 = gy1 + 1.2 + r
    line = [(cx2, gy1 - .6, gz + .1), (cx2, gy1 + .6, gz - .1)]
    n, turns = 64, 3.0
    z0, z1 = gz - .5, F + 1.0
    for k in range(n + 1):
        u = k / n
        a = -PI / 2 + 2 * PI * turns * u
        line.append((cx2 + r * math.cos(a), cy2 + r * math.sin(a), z0 + (z1 - z0) * u))
    x_, y_, z_ = line[-1]
    line += [(x_ + 3.0, y_, z_ - .55), (x_ + 5.0 - .6, y_ + .4, F + .25)]
    globals()["SLIDE"] = line
    tube(line, .80, F)
    slab(cx2 - .42, cx2 + .42, cy2 - .42, cy2 + .42, F, gz + 1.5, "pole")
    GLIDES.append(dict(id="raketglijbaan", line=line, speed=11.0, lift=False))
    nook("hal", -15.0, y1 + 10.0, G, N, 3.0)
    nook("galerij", -15.0, gy0 + 4.0, gz, S, 3.0)
    nook("lanceerplatform", cx + 6.0, py1 - 3.0, top, N, 2.6)
    for k in range(4):                                                     # benches, engines on their trolleys, barrels, pots of paint
        slab(-56.9, -55.1, -214.6 + 9.0 * k, -209.4 + 9.0 * k, F, F + .95, "bench")
    for ex, ey in ((10.0, -187.0), (15.0, -187.0), (-50.0, -176.6)):
        slab(ex - 1.1, ex + 1.1, ey - 1.1, ey + 1.1, F, F + 3.3, "engine")
    slab(-36.5, -33.3, -224.5, -221.3, F, F + 1.04, "barrels")
    for qx, qy in COLOURS:
        slab(qx + 1.5, qx + 2.3, qy - 1.8, qy - 1.0, F, F + .9, "paint")
    for i, (qx, qy) in enumerate(COLOURS):
        nook("raketverf%d" % i, qx, qy, F, N, 1.5)


PAW, SUN, MOON = (-185.0, 92.0), (-185.0, -108.0), (104.0, 58.0)   # pictures of tulips in the lawn (FIslandBuilder::RocketGarden has the same numbers)
STAND = (-221.6, -234.4, -34.0, 23.0, 3.6)       # the stand for whoever comes to watch: x of its front, of its back, middle y, half its width, height


def tube(line, half, floor, skip=2, end=1.0):
    """What an open slide is made of: a floor under its line all the way, closed to the ground where he would walk through it. The last bit stays free."""
    pts = [tuple(p) for p in line]
    far = [0.0]
    for a, b in zip(pts, pts[1:]):
        far.append(far[-1] + math.dist(a, b))
    for k in range(skip, len(pts) - 1):
        a, b = pts[k], pts[k + 1]
        if far[-1] - far[k + 1] < end:
            continue
        x, y, z = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2, min(a[2], b[2]) - .06
        d = math.dist(a[:2], b[:2]) or 1.0
        c, s = abs(b[0] - a[0]) / d, abs(b[1] - a[1]) / d
        hx, hy = d / 2 * c + half * s, d / 2 * s + half * c
        low = z - .30 if z - .30 > floor + .55 else floor
        if z > low + .02:
            slab(x - hx, x + hx, y - hy, y + hy, low, z, "slide")


def lying(path, r, z0, z1, tag="pipe"):
    """A pipe over the ground: upright boxes along its line."""
    for (xa, ya), (xb, yb) in zip(path, path[1:]):
        n = max(1, int(math.dist((xa, ya), (xb, yb)) / 1.2)) if xa != xb and ya != yb else 1
        for k in range(n):
            x0, x1 = xa + (xb - xa) * k / n, xa + (xb - xa) * (k + 1) / n
            y0, y1 = ya + (yb - ya) * k / n, ya + (yb - ya) * (k + 1) / n
            slab(min(x0, x1) - r, max(x0, x1) + r, min(y0, y1) - r, max(y0, y1) + r, z0, z1, tag)


def round_(x, y, r, low, top, n, tag):
    """A great round floor: strips over equal angles, so that they follow the edge everywhere."""
    for s in (-1, 1):
        for k in range(n):
            a, b = PI / 2 * k / n, PI / 2 * (k + 1) / n
            w = r * math.cos((a + b) / 2)
            slab(x - w, x + w, y + s * r * math.sin(a), y + s * r * math.sin(b), low, top, tag)


def carries(x, y, r, low, top, n, tag):
    """A great round floor he can STAND on: a slab only carries him when it reaches 2.2 m to every side (Game::Floor, Furnish), so no strips but
    rectangles over each other, all round one middle, their corners just as far outside the circle as the notches between them lie inside. Returns how far it reaches along x."""
    lo = math.asin(2.25 / r)
    step = (PI / 2 - 2 * lo) / (n - 1)
    r2 = r * (1 + math.sin(step) / 4)
    for k in range(n):
        a = lo + step * k
        slab(x - r2 * math.cos(a), x + r2 * math.cos(a), y - r2 * math.sin(a), y + r2 * math.sin(a), low, top, tag)
    return r2 * math.cos(lo)


def landen():
    """The landing circles stand on the beach and in the sea: floors he walks and drives on, a walkway between them, steps out of the water."""
    top = G + .014
    for (x, y), foot in zip(CIRCLES, CIRCLE_FOOT):
        reach = carries(x, y, CIRCLE_R, foot, top, 26, "landing")
    x0, x1, y0, y1 = APRON
    slab(x0, x1, y0, y1, -1.6, top, "landing")
    x0, x1, y0, y1 = WALKWAY
    slab(x0, x1, y0 - .4, y1 + .4, G - .6, top, "walkway")
    for x in (x0, x1):
        rail(x, y0, x, y1, G)
    for y in LEGS_AT:
        for x in ((x0 + x1) / 2 - 2.1, (x0 + x1) / 2 + 2.1):
            slab(x - .58, x + .58, y - .58, y + .58, -4.6, G - .6, "leg")
        slab(x0 + .25, x1 - .25, y - .7, y + .7, G - .98, G - .6, "leg")
    xa, xb, y, w, za, zb, n = SEA_STEPS
    low = -.30                                                              # the sand lies there
    edge = CIRCLES[1][0] - reach                                            # the slope runs a finger past the edge of the floor: only then he steps over it (UnderStair)
    STAIRS_.append((xa + (xb - xa) * (low - za) / (zb - za), y, low, edge + .02, y, zb, w))
    for k in range(4, n, 2):                                                # closed under the steps
        a = xa + (xb - xa) * k / n
        slab(a, a + (xb - xa) * 2 / n, y - w, y + w, za - 1.6, za + (zb - za) * k / n - .12, "steps")


def outside():
    a, b, y, h, high = STAND
    STAIRS_.append((a, y, G, b, y, G + high, h))
    for k in range(2, 8):
        slab(b, a - 1.6 * k, y - h, y + h, G, G + .45 * k - .15, "stand")
    slab(b - 4.6, b, y - h, y + h, G, G + high, "stand")
    rail(b - 4.6, y - h, b - 4.6, y + h, G + high)
    rail(b - 4.6, y - h, b, y - h, G + high)
    rail(b - 4.6, y + h, b, y + h, G + high)
    for py in (y - h + 1.0, y - 7.4, y + 7.4, y + h - 1.0):
        slab(b - 4.4, b - 3.8, py - .3, py + .3, G + high, G + high + 6.0, "post")
    for x, y, r in TANKS:
        cz = G + r + 2.2
        round_(x, y, r * .80, G, G + 2 * r + 2.5, 3, "tank")
        round_(x, y, r * .93, cz - r * .36, cz + r * .36, 4, "tank")
        for k in range(8):                                                # its legs
            a = PI / 8 + k * PI / 4
            lx, ly = x + r * .99 * math.cos(a), y + r * .99 * math.sin(a)
            slab(lx - .24, lx + .24, ly - .24, ly + .24, G, cz - r * .36, "leg")      # a round leg of .34: its square corners would stand on the steps
        P = [(x + (r + BALL_OUT) * math.cos(a), y + (r + BALL_OUT) * math.sin(a)) for a in [-PI * .55 + PI * .70 * k / BALL_STEPS for k in range(BALL_STEPS + 1)]]
        for k in range(BALL_STEPS):                                       # the steps that wind up round it, to a place at its waist
            z0, z1 = G + (cz + .2 - G) * k / BALL_STEPS, G + (cz + .2 - G) * (k + 1) / BALL_STEPS
            STAIRS_.append((P[k][0], P[k][1], z0, P[k + 1][0], P[k + 1][1], z1, .62))
        bx, by = ball_deck(x, y, r)
        slab(bx - 1.3, bx + 1.3, by - 1.3, by + 1.3, cz - .05, cz + .2, "lookout")
        rail(bx + 1.3, by - 1.3, bx + 1.3, by + 1.3, cz + .2)
        rail(bx - .9, by + 1.3, bx + 1.3, by + 1.3, cz + .2)
    # the pipes from the tanks to the platform, with one place where he steps over them, and the thick one from the whale
    lying([(81.0, -56.0), (81.0, -29.2), (31.0, -29.2)], 1.35, G, G + 1.36)
    a, b = OVER
    STAIRS_.append(((a + b) / 2, -24.4, G, (a + b) / 2, -27.4, G + 1.62, (b - a) / 2))
    STAIRS_.append(((a + b) / 2, -34.0, G, (a + b) / 2, -31.0, G + 1.62, (b - a) / 2))
    slab(a, b, -31.0, -27.4, G + 1.40, G + 1.62, "over")
    for q in (a, b):
        rail(q, -31.0, q, -27.4, G + 1.62, .95)
    for d0, d1 in ((4.0, 2.9), (2.9, 1.9)):                                 # closed under the steps, everywhere lower than the slope
        for s in (-1, 1):
            slab(a, b, -29.2 + s * d0, -29.2 + s * d1, G, G + 1.62 * (4.8 - d0) / 3.0 - .06, "over")
    x, y = WATER
    lying([(x + .9, y), (x + 9, y), (x + 12.0, y + 3), (x + 13.2, y + 14), (x + 13.2, y + 21.5)], .5, G, G + 1.5)
    for x, a, b in LONG:
        slab(x - 2.6, x + 2.6, a, b, G, G + 6.6, "tank")
    x, y = WATER
    for q in range(6):
        a = q * PI / 3
        slab(x + 6.5 * math.cos(a) - .5, x + 6.5 * math.cos(a) + .5, y + 6.5 * math.sin(a) - .5, y + 6.5 * math.sin(a) + .5, G, G + 30.0, "leg")
    slab(x - 1.1, x + 1.1, y - 1.1, y + 1.1, G, G + 30.0, "leg")
    for x, y in MASTS:
        slab(x - 1.6, x + 1.6, y - 1.6, y + 1.6, G, G + 24.0, "mast")
    x, y, r, h = CUSHION
    disc(x, y, r - 1.2, G, G + h, 7, "cushion")                           # its outermost edge is the end of the slope below
    for k in range(3):                                                    # the soft tubes round it, under the slope that he climbs up on any side
        c, top, most = r + .5 + .55 * k, 1.5 - .55 * k, r + .4 + h - (1.5 - .55 * k) - .06     # most: so far out the slope is still higher than this step
        for q in range(32):
            a = 2 * PI * (q + .5) / 32
            u, v, w = abs(math.cos(a)), abs(math.sin(a)), PI * c / 32
            x0, x1, y0, y1 = c * u - v * w - u * .45, c * u + v * w + u * .45, c * v - u * w - v * .45, c * v + u * w + v * .45
            over = 0.0
            while math.hypot(x1 - over, y1 - over) > most:                 # on the slanting sides the corner of a square block sticks out
                over += .01
            x1, y1 = max(x1 - over, x0 + .1), max(y1 - over, y0 + .1)
            i, j = math.copysign(1, math.cos(a)), math.copysign(1, math.sin(a))
            slab(x + i * x0, x + i * x1, y + j * y0, y + j * y1, G, G + top, "step")
    for t in (.7, 3.6):                                                   # the two blowers that keep it full (lanceer.py, kussen)
        bx, by = x + (r + 4.6) * math.cos(t), y + (r + 4.6) * math.sin(t)
        slab(bx - .62, bx + .62, by - .58, by + .58, G, G + 1.1, "blower")
    n, foot, top = 16, r + 2.3, r + .4
    for k in range(n):
        c, d = math.cos(2 * PI * k / n), math.sin(2 * PI * k / n)
        STAIRS_.append((x + foot * c, y + foot * d, G + .5, x + top * c, y + top * d, G + h, foot * math.tan(PI / n), 4.0))
    slab(-11.4, -8.7, 21.95, 23.0, G + 6.0, G + 7.9, "post")               # the cabinet at the edge of the mount
    for x in (-52.0, -38.0):                                              # what lies before the front of the assembly hall
        slab(x - .9, x + .9, -165.4, -164.4, G, G + .85, "post")
    landen()
    x, y = DISH
    disc(x, y, 5.0, G, G + 6.0, 5, "dish")
    for gx, gy, h, high in GARDEN:
        disc(gx, gy, h + 1.2, G, G + .5, 3, "foot")
        slab(gx - h, gx + h, gy - h, gy + h, G, G + high, "garden")
    nook("schotel", x + 9.0, y, G, W, 3.0)
    nook("raketten", -178.0, 186.0, G, N, 3.0)
    nook("start", -58.0, 9.0, G, W, 3.0)
    # the stand with the hats of the rocket (muts.py): he stands before it and sees the rocket behind it
    hx, hy, way = -66.0, 30.0, -.4266
    nook("raketmuts", hx - 2.75 * math.cos(way), hy - 2.75 * math.sin(way), G, way, 2.0)
    place = lambda u, v: (hx + u * math.cos(way) - v * math.sin(way), hy + u * math.sin(way) + v * math.cos(way))
    slab(hx - .72, hx + .72, hy - .72, hy + .72, G, G + 3.7, "muts")
    for (u, v), h, high in [((-1.32, 0), .30, .85), ((1.45, 1.45), .14, 5.0), ((1.45, -1.45), .14, 5.0)] + [((1.62 * math.cos(a), 1.62 * math.sin(a)), .19, 1.5) for a in [PI + s * (.92 + .62 * k) for k in range(3) for s in (-1, 1)]]:
        qx, qy = place(u, v)
        slab(qx - h, qx + h, qy - h, qy + h, G, G + high, "muts")
    nook("lift", GATE, 0.0, G, E, 3.0)
    for q in (-1, 1):
        slab(GATE - .8, GATE + .8, q * 5.6 - .8, q * 5.6 + .8, G, G + 8.0, "gate")
    nook("kussen", CUSHION[0], CUSHION[1], G + CUSHION[3], N, 3.0)


def lamps():
    for x in (-6.0, 8.0, 22.0):
        for y in (136.0, 150.0):
            lamp(x, y, MC_ROOF - .4, 14, COOL, 560)
    lamp(-21.0, 146.0, F + 3.2, 12, WARM, 500)
    lamp(-21.0, 156.0, F + 3.2, 9, WHITE, 300)
    lamp(-21.0, 132.6, F + 2.6, 7, WARM, 220)
    lamp(9.0, 135.0, F + 2.4, 6, RED, 120)
    for x in (-45.0, -15.0, 15.0):
        for y in (-213.0, -183.0):
            lamp(x, y, AH_ROOF - 3.0, 45, WHITE, 6000)
    lamp(-15.0, -223.0, GALLERY[4] + 2.6, 16, WARM, 600)
    x, y, h = TOWER
    lamp(x, y + 2.0, SEAT + 3.0, 14, WHITE, 600)
    lamp(x, -7.6, SEAT + 2.4, 8, WHITE, 300)
    lamp(x, y, DECK + 2.8, 8, WARM, 300)


OUT = ["LanceerBerg", "LanceerTafel", "LanceerToren", "LanceerPoort", "LanceerHuis", "LanceerHuisGlas", "LanceerHal", "LanceerTanks", "LanceerWalvis", "LanceerMast", "LanceerSchotel", "LanceerTuin", "LanceerCirkels", "LanceerTribune"]
IN = ["LanceerZaal", "LanceerPakken", "LanceerHalBinnen", "LanceerGlijbaan"]


def pieces():
    for n in OUT:
        PIECES.append(("SM_Werf" + n, False, 0, 0, 0, 0))
    for n in IN:
        PIECES.append(("SM_Werf" + n, True, 0, 0, 0, 0))
    PIECES.append(("SM_WerfLanceerKraan", True, -15.0, -198.0, AH_ROOF - 6.0, 0))
    PIECES.append(("SM_WerfLanceerLift", False, TOWER[0] + 1.0, TOWER[1], DECK + .05, PI))
    PIECES.append(("SM_WerfLanceerLift", True, HALL_LIFT[0], HALL_LIFT[1], F, 0))


def doors():
    a, b, high = AH_DOOR
    DOORS.append(("SM_WerfLanceerHalDeur", (a + b) / 2, AH_Y[1] - .5, F, 0.0, b - a, 2))
    for d in (SUIT_DOOR, MC_DOOR):
        DOORS.append(("SM_WerfLanceerDeur", (d[0] + d[1]) / 2, MC_Y[1] - WALL / 2, F if d is SUIT_DOOR else TIERS[-1][2], PI / 2, d[1] - d[0], 1))
    DOORS.append(("SM_WerfLanceerDeur", MC_X[0] + WALL / 2, sum(WEST_DOOR) / 2, F, 0.0, WEST_DOOR[1] - WEST_DOOR[0], 1))


def num(v):
    s = ("%.3f" % v).rstrip("0")
    return "0." if s in ("-0.", "-.", ".") else s


def write(path):
    out = ["// Made by Tools/werf/lanceerplan.py. Do not edit: change the plan there and run it again.",
           "// The launch centre by the sea. Local metres around the middle of the launch pad; z is the height above the sea.",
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
        out.extend([line, "};"])
    flag = lambda b: "true" if b else "false"
    table("Slab", "Slabs", [[num((a + b) / 2), num((c + d) / 2), num((b - a) / 2), num((d - c) / 2), num(lo), num(hi)] for a, b, c, d, lo, hi, _ in SLABS])
    table("Stair", "Stairs", [[num(v) for v in s] for s in STAIRS_])
    out.append("inline constexpr Basin Basins[]={{0.,0.,0.,0.,0.,0.}};")
    table("Glide", "Glides", [['"%s"' % g["id"], "Line%d" % i, str(len(g["line"])), num(g["speed"]), flag(g["lift"])] for i, g in enumerate(GLIDES)])
    table("Piece", "Pieces", [['"%s"' % p[0], flag(p[1])] + [num(v) for v in p[2:]] for p in PIECES])
    table("Door", "Doors", [['"%s"' % d[0]] + [num(v) for v in d[1:6]] + [str(d[6])] for d in DOORS])
    table("Lamp", "Lamps", [[num(v) for v in l] for l in LAMPS])
    table("Nook", "Nooks", [['"%s"' % n[0]] + [num(v) for v in n[1:]] for n in NOOKS])
    out.append("}")
    out.append('inline constexpr Inside SpaceInside{"ruimtevaart",RocketX,RocketY,0.,space_::Slabs,%d,space_::Stairs,%d,space_::Basins,0,space_::Glides,%d,'
               "space_::Pieces,%d,space_::Doors,%d,space_::Lamps,%d,space_::Nooks,%d};" % tuple(len(v) for v in (SLABS, STAIRS_, GLIDES, PIECES, DOORS, LAMPS, NOOKS)))
    out.append("}")
    Path(path).write_text("\n".join(out) + "\n", encoding="ascii")
    print("LANCEERPLAN slabs %d stairs %d glides %d pieces %d doors %d lamps %d nooks %d" % tuple(len(v) for v in (SLABS, STAIRS_, GLIDES, PIECES, DOORS, LAMPS, NOOKS)))


pad(); tower(); mission(); hall(); outside(); lamps(); pieces(); doors()
if __name__ == "__main__":
    write(Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandSpace.inl")
