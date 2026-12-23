"""The one description of the cruise ship "ICOON VAN DE ZEE" and its quay.

Plain Python, no Blender: the mesh scripts and the collision data (Source/Eiland/IslandShip.inl)
both read from here. Game axes: x east, y south, z up, metres, yaw clockwise seen from above.
The bow points to -y. z 0 is the sea. Run `python3 layout.py` to write the .inl.
"""
import math
from pathlib import Path

PI = math.pi

# ------------------------------------------------------------------ main measures
LOA = 366.0                      # one metre more than the largest ship of 2026
BOW, STERN = -183.0, 183.0
HB = 24.25                       # half the beam
KEEL = -9.2
Z_PROM = 9.0                     # promenade inside
Z_BOAT = 13.4                    # floor of the recess with the lifeboats
Z_REC = 20.4                     # top of that recess
Z_PARK = 21.0                    # park, boulevard at the stern, helicopter deck
DH = 2.75                        # height of a cabin deck
Z_BRIDGE = 37.5
Z_TOP = 43.0
Z_SUN = 47.0
DECKS = [Z_PARK + DH * i for i in range(9)]      # 21 .. 43
QUAY = 28.0
ZQ = 3.03                        # paving, 3 cm above the land
X_REC = 20.0                     # inner wall of the lifeboat recess
CANYON = 9.0                     # half width of the park
CAN_S = 11.5                     # half width of the canyon at the stern
OPEN = 8.5                       # half width of the openings in the top deck
PARK_Y = (-36.0, 36.0)
STERN_Y0 = 120.0                 # north wall of the boulevard
EDGE_S = 138.0                   # the top deck stops here above the boulevard


def stern_end(k):
    """Where cabin deck k (0 at the bottom) ends: the stepped stern."""
    return 177.0 - 3.4 * k


# ------------------------------------------------------------------ shape of the hull
def _mix(a, b, t):
    return a + (b - a) * t


def _sm(a, b, v):
    t = min(1.0, max(0.0, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


def stem(z):
    """Foremost point of the hull at height z: a parabola with its nose just above the waterline."""
    d = z - 2.0
    return BOW + (0.0105 * d * d if d > 0 else 0.030 * d * d)


def half(y, z):
    """Half width of the hull at station y and height z."""
    z = max(KEEL, min(23.0, z))
    up = _sm(-6.0, 21.0, z)
    y0 = stem(z)
    if y <= y0:
        return 0.0
    length = _mix(100.0, 74.0, up)
    p = _mix(1.75, 2.5, up)
    q = _mix(1.55, 2.05, up)
    s = (y - y0) / length
    b = HB if s >= 1 else HB * max(0.0, 1.0 - (1.0 - s) ** p) ** (1.0 / q)
    # towards the stern the sides close a little, under water a lot
    if y > 118:
        t = (y - 118) / 65.0
        b *= 1.0 - _mix(0.40, 0.065, _sm(-9.0, 4.0, z)) * t ** 2.2
        # round corners of the transom
        c = STERN - y
        if c < 5.0:
            b -= 5.0 - math.sqrt(max(0.0, 25.0 - (5.0 - c) ** 2))
    # bilge
    bottom = keel(y)
    h = z - bottom
    if h < 3.4:
        b -= 3.4 - math.sqrt(max(0.0, 3.4 ** 2 - (3.4 - max(0.0, h)) ** 2))
    return max(0.0, b)


def keel(y):
    """The bottom rises towards the stern."""
    if y > 112:
        return KEEL + 8.0 * ((y - 112) / 71.0) ** 1.6
    return KEEL


# ------------------------------------------------------------------ collecting
SLABS, STAIRS, BASINS, GLIDES, PIECES, DOORS, LAMPS, NOOKS = [], [], [], [], [], [], [], []
SOFTS = []                       # what he bounces on: x0 x1 y0 y1 top, keep lift most, kind (IslandInside.h, Soft)
RAILS = []                       # (x0, y0, x1, y1, z, style) for the models
TAGS = {}


def slab(x0, x1, y0, y1, low, top, tag=""):
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    assert x1 - x0 > .01 and y1 - y0 > .01 and top > low, (x0, x1, y0, y1, low, top)
    SLABS.append((x0, x1, y0, y1, low, top, tag))


def both(x0, x1, y0, y1, low, top, tag=""):
    slab(x0, x1, y0, y1, low, top, tag)
    slab(-x1, -x0, y0, y1, low, top, tag)


def rail(x0, y0, x1, y1, z, style="glass", h=1.1, solid=True):
    """A railing. Straight ones along an axis get one thin slab."""
    RAILS.append((x0, y0, x1, y1, z, style, h))
    if solid:
        t = .08
        slab(min(x0, x1) - t, max(x0, x1) + t, min(y0, y1) - t, max(y0, y1) + t, z, z + h, "rail")


def rail2(x0, y0, x1, y1, z, style="glass", h=1.1):
    rail(x0, y0, x1, y1, z, style, h)
    rail(-x0, y0, -x1, y1, z, style, h)


def stair(x0, y0, z0, x1, y1, z1, half_, style="teak", fill=False):
    """A flight. `fill`: closed below, so that nobody walks underneath it."""
    STAIRS.append((x0, y0, z0, x1, y1, z1, half_, style, fill))
    if fill:
        n = max(2, int((z1 - z0) / .7))
        for i in range(1, n):
            a, b = i / n, (i + 1) / n
            top = z0 + (z1 - z0) * i / n - .05 - .4 * (z1 - z0) / math.hypot(x1 - x0, y1 - y0)
            if x0 == x1:
                slab(x0 - half_, x0 + half_, y0 + (y1 - y0) * a, y0 + (y1 - y0) * b, z0, top, "understair")
            else:
                slab(x0 + (x1 - x0) * a, x0 + (x1 - x0) * b, y0 - half_, y0 + half_, z0, top, "understair")


def basin(name, x0, x1, y0, y1, level, depth, **look):
    BASINS.append(dict(name=name, x0=x0, x1=x1, y0=y0, y1=y1, level=level, depth=depth, **look))


def glide(name, line, speed, lift=False, **look):
    GLIDES.append(dict(id=name, line=line, speed=speed, lift=lift, **look))


def nook(name, x, y, z, yaw, reach=1.6):
    NOOKS.append((name, x, y, z, yaw, reach))


# The game's lamps are point lights in candela against a sun of 10.2 lux (IslandHome.inl, IslandWeather.cpp). The powers below
# were tuned by eye in Cycles (shoot.py: watts = power * .9 against a sun of 3.6); this factor gives each lamp the same share of
# the sun in the game: about 2 to 4 lux on the floor under it, like the house. Measured in Unreal on 2026-12-15.
CANDELA = .2


def lamp(x, y, z, reach, rgb, power):
    LAMPS.append((x, y, z, reach) + tuple(rgb) + (round(power * CANDELA, 1),))


WARM, WHITE, CYAN, PINK, AMBER = (1, .78, .52), (1, .93, .82), (.35, .85, 1), (1, .35, .7), (1, .6, .25)


# ------------------------------------------------------------------ curves for the slides
def spline(points, step=1.5, up=False):
    """Catmull-Rom through the points, about `step` metres between samples, never going up (unless asked)."""
    p = [points[0]] + list(points) + [points[-1]]
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = p[i - 1], p[i], p[i + 1], p[i + 2]
        n = max(2, int(math.dist(b, c) / step + .5))
        for k in range(n):
            t = k / n
            out.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t
                                   + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in range(3)))
    out.append(tuple(points[-1]))
    for i in range(1, len(out)):
        if not up and out[i][2] > out[i - 1][2] - .02:
            out[i] = (out[i][0], out[i][1], out[i - 1][2] - .02)
    return out


def helix(cx, cy, r, a0, turns, z0, z1, n):
    return [(cx + r * math.cos(a0 + 2 * PI * turns * i / n), cy + r * math.sin(a0 + 2 * PI * turns * i / n),
             z0 + (z1 - z0) * i / n) for i in range(n + 1)]


# ================================================================== the engine room (machine.py), on the level of the quay
MACHINE = (-20.0, 23.4, 46.5, 82.5)      # x0, x1, y0, y1; from the paving up to the promenade
SHELLDOOR = (62.0, 67.0)                 # the hatch in her side
Z_SHELL = 6.6
ENGINES = [(-1.0, 54.8, 1), (-1.0, 74.2, -1)]      # middle of each engine, and which way its fires look


def machine_slabs():
    d0, d1 = SHELLDOOR
    slab(HB - 1.0, QUAY + .9, d0 - .1, d1 + .1, ZQ - .35, ZQ, "ramp")          # a deck is at least 4.4 m wide
    for y in (d0 - .14, d1 + .14):
        slab(HB + .1, QUAY + .1, y - .06, y + .06, ZQ, ZQ + 1.05, "shellrail")
    for x, y, s in ENGINES:
        slab(x - 11, x + 11, y - 2.7, y + 2.7, ZQ, ZQ + 4.4, "engine")
        slab(x + 11, x + 12.7, y - 2.3, y + 2.3, ZQ, ZQ + 4.3, "engine")
        slab(x - 11.4, x + 12.9, y + s * 3.7 - .08, y + s * 3.7 + .08, ZQ, ZQ + 1.05, "enginerail")
    slab(-17.8, -16.6, 61.7, 67.3, ZQ, ZQ + 1.1, "enginedesk")
    for y in (50.4, 78.6):
        slab(-18.6, -14.8, y - 1.9, y + 1.9, ZQ, ZQ + 5.2, "boiler")
    for x, y in BARRELS:
        slab(x - .42, x + .42, y - .42, y + .42, ZQ, ZQ + 1.05, "barrel")
    nook("machinekamer", 17.0, 64.5, ZQ, PI, 3.0)
    nook("machine", -15.4, 64.5, ZQ, PI, 1.5)
    for x, y, r, c, p in ((17.5, 64.5, 15, WHITE, 900), (6, 64.5, 15, WARM, 800), (-6, 64.5, 15, WARM, 800), (-15.5, 64.5, 13, CYAN, 600), (0, 49.4, 13, WARM, 600), (0, 79.6, 13, WARM, 600)):
        lamp(x, y, 7.7, r, c, p)


BARRELS = [(20.6, 49.0), (21.6, 49.7), (20.8, 50.3), (20.4, 80.2), (21.5, 79.6), (15.2, 47.6), (16.2, 47.5)]


# ================================================================== the solid ship
def hull_slabs():
    # Below the inside: one box in the middle, steps towards bow and stern.
    # Below the promenade lies the engine room, open to the quay through a door in her side.
    x0, x1, y0, y1 = MACHINE
    d0, d1 = SHELLDOOR
    slab(-HB, HB, -100, y0, KEEL, Z_PROM, "hull")
    slab(-HB, HB, y1, 130, KEEL, Z_PROM, "hull")
    slab(-HB, HB, y0, y1, KEEL, ZQ, "hull")
    slab(-HB, x0, y0, y1, ZQ, Z_PROM, "hull")
    slab(x1, HB, y0, d0, ZQ, Z_PROM, "hull")
    slab(x1, HB, d1, y1, ZQ, Z_PROM, "hull")
    slab(x1, HB, d0, d1, Z_SHELL, Z_PROM, "hull")
    ys = [-183, -181.5, -179, -175.5, -171, -165, -157, -147, -135, -118, -100]
    for a, b in zip(ys, ys[1:]):
        m = a + (b - a) * .55
        w = half(m, 2)
        if w > .4:
            slab(-w, w, a + (1.0 if a == -183 else 0), b, KEEL, Z_PROM, "hull")
        if b <= -137.9 or a >= -175:
            pass
    # the fore ship above it, up to the deck at 21 m
    ys = [-182, -179.5, -176.5, -172.5, -167, -160, -152, -143, -130, -115, -100]
    for a, b in zip(ys, ys[1:]):
        w = half(a + (b - a) * .55, 15)
        if w > .4:
            slab(-w, w, a, b, Z_PROM, 20.4, "hull")
    for a, b in ((130, 150), (150, 168), (168, 178), (178, 183)):
        w = half((a + b) / 2, 5)
        slab(-w, w, a, b, KEEL + 3, Z_PROM, "hull")
    for a, b in ((100, 150), (150, 170), (170, 178), (178, 183)):
        w = half((a + b) / 2, 15)
        slab(-w, w, a, b, Z_PROM, 20.4, "hull")


# rooms at the level of the promenade (x0, x1, y0, y1)
HALL = (-9.0, 9.0, -36.0, 36.0)
LOBBY = (9.0, 23.6, -27.0, -13.0)
TOYS = (9.0, 17.0, -10.5, 3.0)
ICE = (9.0, 17.0, 6.0, 19.5)
Z_SHOP = 13.0                    # ceiling of the shops and the lobby
HULLDOOR = (-21.5, -16.5)        # opening in the ship's side
ARCADE = (-20.5, -9.0, -23.4, -12.2)            # the arcade on the west side (speel.py, IslandSpeel.h)
HUT = (-23.9, -14.2, -5.6, -.3)                 # his cabin, with a window in the ship's side
HUTWAY = (-14.2, -9.0, -4.45, -1.45)            # and the way in from the promenade
SCOPE = (-16.4, -1.2)                           # the periscope in it, beside the way from the door to the window
HUTWIN = (-4.70, -1.20, 9.95, 12.25)            # y0, y1, z0, z1 of that window
CLAWS, BOOTH = (-19.45, -16.15), (-16.5, -12.9, -23.3, -21.55)
Z_HALL = 20.0                    # ceiling of the promenade


def promenade_slabs():
    # west: shop windows, closed, but for the arcade and his cabin
    a, h, w = ARCADE, HUT, HUTWAY
    slab(-HB, -9, -100, a[2], Z_PROM, Z_BOAT, "core")
    slab(-HB, a[0], a[2], a[3], Z_PROM, Z_BOAT, "core")
    slab(a[0], -9, a[2], a[3], Z_SHOP, Z_BOAT, "core")
    slab(-HB, -9, a[3], h[2], Z_PROM, Z_BOAT, "core")
    slab(-HB, h[0], h[2], h[3], Z_PROM, Z_BOAT, "core")
    slab(h[0], -9, h[2], h[3], Z_SHOP, Z_BOAT, "core")
    slab(h[1], -9, h[2], w[2], Z_PROM, Z_SHOP, "core")
    slab(h[1], -9, w[3], h[3], Z_PROM, Z_SHOP, "core")
    slab(-HB, -9, h[3], 100, Z_PROM, Z_BOAT, "core")
    slab(-X_REC, -9, -100, 100, Z_BOAT, Z_REC, "core")
    # north and south of the hall
    slab(-9, 9, -100, -43.4, Z_PROM, Z_REC, "core")
    for side in (-1, 1):                                # the stage of the theatre lies between these (toneel.py)
        slab(side * 6.15, side * 9, -43.4, -36, Z_PROM, Z_REC, "core")
        slab(side * 5.4, side * 6.3, -36, -34.9, Z_PROM, Z_PROM + 6.0, "theatre")
    slab(-6.15, 6.15, -43.4, -36, Z_PROM + 6.6, Z_REC, "core")
    slab(-6.15, 6.15, -43.4, -36, Z_PROM - .1, Z_PROM + .5, "stage")
    slab(-9, 9, 36, 100, Z_PROM, Z_REC, "core")
    # east: lobby, toy shop and ice cream shop are open, the rest is closed
    slab(9, HB, -100, -27, Z_PROM, Z_BOAT, "core")
    slab(9, HB, -13, -10.5, Z_PROM, Z_BOAT, "core")
    slab(17, HB, -10.5, 19.5, Z_PROM, Z_BOAT, "core")
    slab(9, 17, 3, 6, Z_PROM, Z_BOAT, "core")
    slab(9, HB, 19.5, 100, Z_PROM, Z_BOAT, "core")
    slab(9, HB, -27, -13, Z_SHOP, Z_BOAT, "core")
    slab(9, 17, -10.5, 3, Z_SHOP, Z_BOAT, "core")
    slab(9, 17, 6, 19.5, Z_SHOP, Z_BOAT, "core")
    slab(9, X_REC, -100, 100, Z_BOAT, Z_REC, "core")
    # the ship's side around the door
    slab(23.6, HB, -27, HULLDOOR[0], Z_PROM, Z_SHOP, "core")
    slab(23.6, HB, HULLDOOR[1], -13, Z_PROM, Z_SHOP, "core")
    slab(23.6, HB, HULLDOOR[0], HULLDOOR[1], 12.5, Z_SHOP, "core")
    # floor of the park, ceiling of the hall
    slab(-HB, HB, -100, 100, Z_HALL, Z_PARK, "core")
    slab(-HB, HB, 100, 150, 20.0, Z_PARK, "core")


# furniture of the promenade that is in the way: (kind, x, y, yaw)
CAROUSEL = (0.0, 14.5, 4.3)      # x, y, radius
SPHERE = (0.0, -16.5, 3.4, Z_PROM + 6.7)      # x, y, radius, height of the middle
LIFT_X, LIFT_Y = 5.4, 29.7
BENCHES_P = [(-6.2, -27.0, 0), (6.2, -31.0, PI), (-6.2, -4.5, 0), (6.4, -7.0, PI), (-6.4, 23.0, 0), (6.4, 4.5, PI)]
PLANTS_P = [(-7.6, -33.6), (7.6, -33.6), (-7.6, -12.0), (7.4, -11.8), (-7.6, 3.5), (7.5, 21.3), (-7.6, 27.0), (0, 33.8)]


def promenade_things():
    x, y, r = CAROUSEL
    slab(x - r * .78, x + r * .78, y - r * .78, y + r * .78, Z_PROM, Z_PROM + 5.2, "carousel")
    for bx, by, _ in BENCHES_P:
        slab(bx - .35, bx + .35, by - 1.1, by + 1.1, Z_PROM, Z_PROM + .8, "bench")
    for px, py in PLANTS_P:
        slab(px - .65, px + .65, py - .65, py + .65, Z_PROM, Z_PROM + 2.2, "planter")
    # counters
    slab(13.6, 14.6, 8.2, 17.3, Z_PROM, Z_PROM + 1.15, "counter_ice")
    slab(14.4, 15.4, -8.6, -4.6, Z_PROM, Z_PROM + 1.0, "counter_toys")
    for (a, b) in ((-9.6, -7.4), (.1, 2.1)):
        slab(10.6, 13.4, a + .4, b, Z_PROM, Z_PROM + 1.4, "shelf_toys")
    slab(11.2, 12.8, -3.6, -2.0, Z_PROM, Z_PROM + 1.1, "table_toys")
    # the arcade: two machines with a claw, the booth, the tower of light and the machine with chewing gum
    for y in CLAWS:
        slab(-20.35, -19.02, y - .70, y + .70, Z_PROM, Z_PROM + 2.5, "claw")
    x0, x1, y0, y1 = BOOTH
    slab(x0, x0 + .10, y0, y1, Z_PROM, Z_PROM + 2.35, "booth")
    slab(-13.35, x1, y0, y1, Z_PROM, Z_PROM + 2.35, "booth")
    slab(x0, x1, ARCADE[2], y0, Z_PROM, Z_PROM + 2.35, "booth")
    slab(-15.05, -14.15, -13.1, -12.2, Z_PROM, Z_PROM + 3.4, "lighttower")
    slab(-12.7, -9.9, -13.05, -12.2, Z_PROM, Z_PROM + 1.9, "cabinet")
    slab(-19.9, -16.2, -12.75, -12.2, Z_PROM, Z_PROM + 2.6, "prizewall")
    # his cabin: the two beds, one above the other, the wardrobe, the seat under the window, the table
    slab(-22.95, -20.75, -5.6, -4.45, Z_PROM, Z_PROM + .62, "bunk")
    slab(-22.95, -20.75, -5.6, -4.45, Z_PROM + 1.72, Z_PROM + 2.02, "bunk")
    slab(-23.9, -23.15, -4.75, -.3, Z_PROM, Z_PROM + .52, "seat")
    slab(-16.0, -14.2, -5.6, -5.0, Z_PROM, Z_PROM + 2.3, "wardrobe")
    slab(-19.6, -18.2, -1.05, -.3, Z_PROM, Z_PROM + .78, "desk")
    slab(SCOPE[0] - .15, SCOPE[0] + .15, SCOPE[1] - .15, SCOPE[1] + .15, Z_PROM + 2.05, Z_SHOP, "scope")
    slab(-15.24, -14.36, -.88, -.3, Z_PROM, Z_PROM + .44, "crate")
    # lobby: desk and the model of the ship
    slab(13.0, 19.0, -26.4, -25.4, Z_PROM, Z_PROM + 1.15, "desk")
    slab(13.4, 19.4, -14.9, -13.7, Z_PROM, Z_PROM + 2.0, "shipmodel")
    for yy in (-23.4, -16.6):
        slab(9.0, 9.6, yy - .35, yy + .35, Z_PROM, Z_SHOP, "column")
    # the steps of the theatre front
    slab(-6.0, 6.0, -36.0, -35.0, Z_PROM - .1, Z_PROM + .5, "stage")
    for k, d in enumerate((.72, .36)):
        slab(-1.9, 1.9, -35.0, -35.0 + d, Z_PROM - .1, Z_PROM + .165 * (k + 1), "stage")
    slab(2.95, 3.65, -41.05, -40.35, Z_PROM + .5, Z_PROM + 1.4, "hat")
    # glass sides of the two lifts
    for s in (-1, 1):
        for t in (-1.35, 1.35):
            slab(s * LIFT_X + t - .05, s * LIFT_X + t + .05, LIFT_Y - .6, LIFT_Y + 1.35, Z_PROM, Z_HALL, "liftglass")
        slab(s * LIFT_X - 1.35, s * LIFT_X + 1.35, LIFT_Y + 1.35, LIFT_Y + 1.45, Z_PROM, Z_HALL, "liftglass")


def cabin_slabs():
    # the two long blocks with cabins, with the park between them
    for s in (-1, 1):
        slab(s * CANYON, s * HB, -120, 112, Z_PARK, 38.2, "cabins")
        slab(s * CAN_S, s * HB, 112, stern_end(6), Z_PARK, 38.2, "cabins")
        slab(s * CAN_S, s * 23.6, stern_end(6), stern_end(4), Z_PARK, DECKS[5], "cabins")
        slab(s * CAN_S, s * 23.4, stern_end(4), stern_end(2), Z_PARK, DECKS[3], "cabins")
        slab(s * CAN_S, s * 23.0, stern_end(2), stern_end(0), Z_PARK, DECKS[1], "cabins")
    slab(-9, 9, -119.5, -36, Z_PARK, 38.2, "cabins")
    slab(-CANYON, CANYON, 36, 112, Z_PARK, 38.2, "cabins")
    slab(-CAN_S, CAN_S, 112, STERN_Y0, Z_PARK, 38.2, "cabins")


# ================================================================== the open top deck
def topdeck_slabs():
    L = 38.2
    slab(-HB, HB, -92, -32, L, Z_TOP, "deck")
    both(OPEN, HB, -32, 32, L, Z_TOP, "deck")
    slab(-OPEN, OPEN, -4, 4, 42.3, Z_TOP, "deck")
    slab(-HB, HB, 32, EDGE_S, L, Z_TOP, "deck")
    both(CAN_S, HB, EDGE_S, stern_end(7), L, Z_TOP, "deck")
    # landings of the lifts above the park and above the boulevard
    slab(-OPEN, OPEN, 27.4, 32, 42.6, Z_TOP, "deck")
    slab(-2.4, 2.4, -32, -27.4, 42.6, Z_TOP, "deck")
    slab(CAN_S - 4.8, CAN_S, EDGE_S, EDGE_S + 4.7, 42.6, Z_TOP, "deck")
    # the lookout that hangs above the sea
    slab(-31.0, -HB, -22, -12, 42.3, Z_TOP, "deck")
    # sun decks left and right of the large pool
    both(15.2, HB, -82, -38, 46.6, Z_SUN, "sun")


SUN_COLS = [-81.5, -74, -66, -57, -48, -38.5]


def topdeck_rails():
    z = Z_TOP
    x = HB - .12
    rail(x, -91.7, x, stern_end(7) - .1, z, "screen", 1.4)
    rail(-x, -91.7, -x, -22, z, "screen", 1.4)
    rail(-x, -12, -x, stern_end(7) - .1, z, "screen", 1.4)
    rail(-30.9, -22, -30.9, -12, z, "glass", 1.15)
    rail(-30.9, -21.9, -x, -21.9, z, "glass", 1.15)
    rail(-30.9, -12.1, -x, -12.1, z, "glass", 1.15)
    # around the two openings above the park
    rail2(OPEN + .1, -32, OPEN + .1, -4, z)
    rail2(OPEN + .1, 4, OPEN + .1, 27.4, z)
    rail(-OPEN, -4.1, OPEN, -4.1, z)
    rail(-OPEN, 4.1, OPEN, 4.1, z)
    rail(-OPEN, 27.5, OPEN, 27.5, z)
    rail(-OPEN, -32.1, -2.4, -32.1, z)
    rail(2.4, -32.1, OPEN, -32.1, z)
    rail2(2.35, -32, 2.35, -27.5, z)
    rail(-2.4, -27.45, 2.4, -27.45, z)
    # edge above the boulevard at the stern
    rail(-CAN_S, EDGE_S - .1, -7.6, EDGE_S - .1, z)
    rail(-5.4, EDGE_S - .1, CAN_S - 4.8, EDGE_S - .1, z)
    slab(-7.6, -5.4, EDGE_S, EDGE_S + .08, z, z + 1.1, "gate")          # the mouth of slide 5
    rail(CAN_S - 4.7, EDGE_S, CAN_S - 4.7, EDGE_S + 4.7, z)
    rail(CAN_S - 4.8, EDGE_S + 4.6, CAN_S, EDGE_S + 4.6, z)
    rail(CAN_S + .1, EDGE_S + 4.7, CAN_S + .1, stern_end(7), z)
    rail(-CAN_S - .1, EDGE_S, -CAN_S - .1, stern_end(7), z)
    rail2(CAN_S, stern_end(7) - .1, HB, stern_end(7) - .1, z)
    # sun decks
    z = Z_SUN
    for s in (-1, 1):
        rail(s * 15.3, -82, s * 15.3, -38, z)
        rail(s * x, -82, s * x, -38, z, "screen", 1.4)
        for yy in (-81.9, -38.1):
            rail(s * 15.2, yy, s * 16.15, yy, z)
            rail(s * 18.85, yy, s * HB, yy, z)
        for yy in SUN_COLS:
            slab(s * 15.6 - .2, s * 15.6 + .2, yy - .2, yy + .2, Z_TOP, 46.6, "column")
    for s in (-1, 1):
        stair(s * 17.5, -88.6, Z_TOP, s * 17.5, -82, Z_SUN, 1.3, "teak", True)
        stair(s * 17.5, -31.4, Z_TOP, s * 17.5, -38, Z_SUN, 1.3, "teak", True)
        for yy in ((-88.0, -82.0), (-38.0, -32.0)):      # sides of those stairs
            slab(s * 16.15 - .05, s * 16.15 + .05, yy[0], yy[1], Z_TOP, Z_TOP + 4.4, "stairside")
            slab(s * 18.85 - .05, s * 18.85 + .05, yy[0], yy[1], Z_TOP, Z_TOP + 4.4, "stairside")


def pools():
    w = Z_TOP - .12
    basin("groot", -4.5, 4.5, -80, -60, w, 2.2, kind="pool")
    basin("pret", -6, 6, -55, -46, w, .5, kind="paddle")
    for i, (x, y) in enumerate(((-9.7, -77), (9.7, -77), (-9.7, -63), (9.7, -63))):
        basin("bubbel%d" % i, x - 1.7, x + 1.7, y - 1.7, y + 1.7, w, .5, kind="whirl")
    basin("koepel", -7, 7, -111, -101, w, 4.3, kind="deep")
    basin("duik", 4.2, 19.2, 41.5, 53.5, w, 4.6, kind="deep")
    basin("plons2", -2.6, 2.6, 41.5, 50.5, w, 1.7, kind="splash")       # steep slide
    basin("plons3", -3.6, 3.6, 95.5, 104, w, 1.7, kind="splash")        # wide slide
    basin("plons1", 5.6, 15.0, 91, 98.5, w, 1.7, kind="splash")         # twisting slide
    basin("plons4", -16.5, -7.2, 91, 98.5, w, 1.7, kind="splash")       # tube


# ---- the tower of the slides: landings A (north) and B (south), four flights
TOWER_A, TOWER_B = (64.0, 68.6), (74.0, 78.6)
TOWER_L = [43.0, 46.25, 49.5, 52.75, 56.0]
TOP_Y0 = 60.5


def tower():
    w = 2.8
    slab(-w, w, TOWER_A[0], TOWER_A[1], 49.2, 49.5, "tower")
    slab(-6.0, 6.0, TOP_Y0, TOWER_A[1], 55.65, 56.0, "tower")
    slab(-w, w, TOWER_B[0], TOWER_B[1], 45.95, 46.25, "tower")
    slab(-w, w, TOWER_B[0], TOWER_B[1], 52.45, 52.75, "tower")
    a, b = TOWER_A[1], TOWER_B[0]
    stair(-1.4, a, 43.0, -1.4, b, 46.25, 1.25, "steel", True)
    stair(1.4, b, 46.25, 1.4, a, 49.5, 1.25, "steel")
    stair(-1.4, a, 49.5, -1.4, b, 52.75, 1.25, "steel")
    stair(1.4, b, 52.75, 1.4, a, 56.0, 1.25, "steel")
    # sides and middle of the flights: from the deck to the top
    for x in (-2.75, 2.75):
        slab(x - .05, x + .05, a, b, 46.4, 57.1, "towerside")
    slab(-.06, .06, a + .1, b - .1, 43, 57.1, "towerside")
    slab(-2.8, -2.7, a, b, 43, 46.4, "towerside")
    slab(2.7, 2.8, a, b, 43, 46.4, "towerside")
    for z in (46.25, 52.75):
        rail2(w - .05, TOWER_B[0], w - .05, TOWER_B[1], z, "bars")
    rail(-w, TOWER_B[1] - .05, w, TOWER_B[1] - .05, 46.25, "bars")
    rail2(2.15, TOWER_B[1] - .05, w, TOWER_B[1] - .05, 52.75, "bars")
    z = 49.5
    rail2(w - .05, TOWER_A[0], w - .05, TOWER_A[1], z, "bars")
    rail(-w, TOWER_A[0] + .05, w, TOWER_A[0] + .05, z, "bars")
    z = 56.0
    rail2(.95, TOP_Y0 + .05, 6, TOP_Y0 + .05, z, "bars")
    rail(5.95, TOP_Y0, 5.95, 64.9, z, "bars")
    rail(5.95, 67.1, 5.95, TOWER_A[1], z, "bars")
    rail(-5.95, TOP_Y0, -5.95, 64.9, z, "bars")
    rail(-5.95, 67.1, -5.95, TOWER_A[1], z, "bars")
    rail(-6, TOWER_A[1] - .05, -.1, TOWER_A[1] - .05, z, "bars")
    rail(2.75, TOWER_A[1] - .05, 6, TOWER_A[1] - .05, z, "bars")
    for x in (-5.7, 5.7):
        for y in (TOP_Y0 + .3, TOWER_A[1] - .3):
            slab(x - .2, x + .2, y - .2, y + .2, Z_TOP, 55.65, "column")
    glide("lift_6", [(4.0, 62.6, 43.0), (4.0, 62.6, 56.0)], 4.0, True, look="steel")
    # the mouths of the slides: a gate at the edge, so that nobody walks past the start; the slide takes him 1.15 m before it
    for s in (-1, 1):
        slab(s * 6.0, s * 6.08, 64.9, 67.1, 56.0, 57.1, "gate")
    slab(-.95, .95, TOP_Y0 - .08, TOP_Y0, 56.0, 57.1, "gate")
    slab(-2.15, 2.15, TOWER_B[1], TOWER_B[1] + .08, 52.75, 53.85, "gate")


def slides():
    # 1: the long one. Yellow, open, two and a half turns above the sun beds on the east side.
    cx, cy, r = 12.3, 78.6, 5.4
    turn = helix(cx, cy, r, -PI / 2, 2.25, 54.6, 45.6, 18)
    line = spline([(6.1, 66.0, 56.15), (8.2, 66.3, 55.8), (10.4, 69.2, 55.2)] + turn[1:] +
                  [(cx + r - .6, 81.8, 45.0), (15.0, 85.6, 44.4), (11.4, 88.6, 43.85), (10.3, 91.6, 43.42)], 1.4)
    glide("glijbaan_1", line, 8.5, look="yellow", radius=.95)
    # 2: almost straight down, red.
    line = spline([(0, TOP_Y0 + .1, 56.15), (0, 59.3, 55.75), (0, 58.2, 54.6), (0, 56.6, 52.2), (0, 54.9, 49.4), (0, 53.5, 47.0),
                   (0, 52.2, 45.1), (0, 50.9, 43.95), (0, 49.4, 43.45), (0, 48.2, 43.36)], 1.2)
    glide("glijbaan_2", line, 15.0, look="red", radius=.8)
    # 3: wide, in all the colours of the rainbow, with three long waves.
    pts = []
    for i in range(0, 15):
        t = i / 14
        pts.append((0, 78.5 + 18.6 * t, 52.9 - 9.45 * t - .42 * math.sin(t * 6 * PI) * (1 - t * .6)))
    glide("glijbaan_3", spline(pts, 1.3), 9.0, look="rainbow", radius=1.95)
    # 4: the tube. Out over the edge of the ship, forty metres above the sea, and back.
    line = spline([(-6.1, 66.0, 56.15), (-9.5, 65.9, 55.5), (-15.0, 65.3, 54.6), (-21.5, 65.2, 53.6), (-27.5, 66.6, 52.7),
                   (-31.0, 71.0, 51.9), (-31.8, 76.5, 51.1), (-30.2, 81.8, 50.2), (-25.8, 85.0, 49.2), (-20.0, 85.0, 48.1),
                   (-14.2, 83.2, 46.9), (-9.0, 81.6, 45.9), (-6.4, 84.2, 45.1), (-7.6, 88.0, 44.3), (-9.6, 91.6, 43.42)], 1.5)
    glide("glijbaan_4", line, 9.5, look="tube", radius=1.12)
    # 5: the dry spiral down to the boulevard at the stern.
    cx, cy, r = -5.0, 145.0, 4.6
    turn = helix(cx, cy, r, -PI * .75, 3.0, 41.9, 23.2, 24)
    line = spline([(-6.5, EDGE_S - .1, 43.15), (-6.9, 139.6, 42.8)] + turn[1:] +
                  [(-5.4, 139.4, 22.6), (-1.2, 139.7, 22.1), (2.2, 142.4, 21.75), (3.2, 146.0, 21.5), (3.3, 149.5, 21.35)], 1.5)
    glide("glijbaan_5", line, 10.0, look="spiral", radius=1.05)
    slab(12.0, 12.6, 78.3, 78.9, Z_TOP, 56.8, "mast")          # the columns in the middle of both spirals
    slab(-5.3, -4.7, 144.7, 145.3, Z_PARK, 42.6, "mast")


def lifts():
    for i, s in ((1, -1), (2, 1)):
        glide("lift_%d" % i, [(s * LIFT_X, LIFT_Y, Z_PROM), (s * LIFT_X, LIFT_Y, Z_TOP)], 6.5, True, look="glass")
    glide("lift_3", [(0, -29.7, Z_PARK), (0, -29.7, Z_TOP)], 5.5, True, look="glass")
    glide("lift_4", [(0, -122.6, Z_PARK), (0, -122.6, Z_BRIDGE)], 5.0, True, look="inside")
    glide("lift_5", [(CAN_S - 2.4, EDGE_S + 2.3, Z_PARK), (CAN_S - 2.4, EDGE_S + 2.3, Z_TOP)], 5.5, True, look="glass")
    # sides of the shafts on the top deck, open towards the deck
    for x, y, d in ((-LIFT_X, LIFT_Y, 1), (LIFT_X, LIFT_Y, 1), (0, -29.7, -1), (CAN_S - 2.4, EDGE_S + 2.3, -1)):
        for t in (-1.35, 1.35):
            slab(x + t - .05, x + t + .05, y - 1.35 if d > 0 else y - .6, y + .6 if d > 0 else y + 1.35, Z_TOP, Z_TOP + 3.2, "liftglass")
        slab(x - 1.35, x + 1.35, y - d * 1.4 - .05, y - d * 1.4 + .05, Z_TOP, Z_TOP + 3.2, "liftglass")
        slab(x - 1.5, x + 1.5, y - 1.5, y + 1.5, Z_TOP + 3.2, Z_TOP + 3.5, "lifttop")


# ---- diving
DIVE = dict(p3=(5.6, 10.2, 51.4, 58.0, 46.0), p6=(14.8, 19.4, 51.0, 58.0, 49.0), p10=(4.4, 9.0, 49.6, 58.0, 53.0))


def diving():
    for k in ("p3", "p6", "p10"):
        x0, x1, y0, y1, z = DIVE[k]
        slab(x0, x1, y0, y1, z - .35, z, "dive")
    stair(7.6, 62.8, 43, 7.6, 58.0, 46, 1.25, "steel", True)
    stair(10.2, 56.7, 46, 14.8, 56.7, 49, 1.25, "steel")
    stair(14.8, 53.9, 49, 9.0, 53.9, 53, 1.25, "steel")
    z = 46.0
    rail(5.65, 51.4, 5.65, 58, z, "bars")
    rail(10.15, 51.4, 10.15, 55.4, z, "bars")
    rail(5.6, 57.95, 6.3, 57.95, z, "bars")
    rail(8.9, 57.95, 10.2, 57.95, z, "bars")
    z = 49.0
    rail(19.35, 51, 19.35, 58, z, "bars")
    rail(14.8, 57.95, 19.4, 57.95, z, "bars")
    rail(14.85, 51, 14.85, 52.6, z, "bars")
    z = 53.0
    rail(4.45, 49.6, 4.45, 58, z, "bars")
    rail(8.95, 49.6, 8.95, 52.6, z, "bars")
    rail(8.95, 55.2, 8.95, 58, z, "bars")
    rail(4.4, 57.95, 9.0, 57.95, z, "bars")
    # the sides of the flights between the platforms
    slab(10.2, 14.8, 57.95, 58.05, 46.0, 50.2, "stairside")
    slab(10.2, 14.8, 55.28, 55.38, 46.0, 54.0, "stairside")
    slab(9.0, 14.8, 52.58, 52.66, 49.0, 54.2, "stairside")
    slab(9.0, 10.2, 55.28, 55.38, 51.0, 54.2, "stairside")
    slab(6.33, 6.37, 58.1, 62.4, 43.0, 47.1, "stairside")
    slab(8.83, 8.87, 58.1, 62.4, 43.0, 47.1, "stairside")
    for x, y in ((12.5, 57.2), (19.0, 57.4), (4.8, 57.4)):
        slab(x - .3, x + .3, y - .3, y + .3, Z_TOP, 45.6 if x < 14 else 48.6, "column")


# ---- things on the top deck
COURT = (-12.5, 12.5, 107.0, 121.0)
CASING = (-7.0, 7.0, 124.0, 134.0, 52.0)
WHEEL = (-14.0, 13.0, 8.2, 53.2)         # x, y, radius to the gondolas, height of the axis
GONDOLAS = 8
SURF = (-18.6, -7.6, 42.0, 57.0)
TRACK = (19.6, 23.4)                     # the red running track along both sides
GOLF = (9.8, 19.0, 4.5, 26.5)
BAR_N = (-4.2, 4.2, -42.2, -37.8)        # juice bar under the large screen
BARS = [(-22.6, -19.4, -64.0, -52.0), (19.4, 22.6, -64.0, -52.0)]        # under the sun decks
ICEBAR = (13.0, 17.6, 101.5, 104.5)
CHESS = (14.4, 112.5, 4.0)
TT = [(-16.2, 109.0), (-16.2, 113.5), (-16.2, 118.0)]
TELES = [(-29.9, -20.4), (-29.9, -13.6), (23.2, 0.0), (23.2, -26.0)]

# rows of sun loungers: (x, y of the first, count, step along, yaw of the head, z)
LOUNGES = []


def lounge_row(x0, y0, n, axis, yaw, z, step=1.15, solid=True):
    """n loungers next to each other from x0,y0 along `axis` ('x' or 'y'); yaw is where the feet point."""
    LOUNGES.append((x0, y0, n, axis, yaw, z, step))
    if not solid:
        return
    L = (n - 1) * step
    if axis == "y":
        slab(x0 - 1.0, x0 + 1.0, y0 - .4, y0 + L + .4, z, z + .75, "lounge")
    else:
        slab(x0 - .4, x0 + L + .4, y0 - 1.0, y0 + 1.0, z, z + .75, "lounge")


def deck_things():
    for x in (-3.4, 3.4):           # the stalks of the two mushrooms in the shallow pool
        slab(x - .15, x + .15, -50.65, -50.35, 42.3, 45.2, "toy")
    # court with a net around it; ways in at the two north corners and in the middle of the south side
    x0, x1, y0, y1 = COURT
    for s in (-1, 1):
        rail(s * x1, y0 + 2.6, s * x1, y1, Z_TOP, "net", 3.6)
        rail(s * 2.4, y0, s * x1, y0, Z_TOP, "net", 3.6)
    rail(x0, y1, x1, y1, Z_TOP, "net", 3.6)
    for s in (-1, 1):       # goals: posts and the back
        slab(s * 11.9, s * 12.0, 112, 116, Z_TOP, Z_TOP + 2.1, "goal")
    # casing with the climbing wall, and the funnels on it
    x0, x1, y0, y1, z = CASING
    slab(x0, x1, y0, y1, Z_TOP, z, "casing")
    both(1.5, 6.5, 125.5, 133, z, 66, "funnel")
    # surf machine
    slab(SURF[0], SURF[1], SURF[2] + 9.0, SURF[3], Z_TOP, Z_TOP + 2.6, "surf")
    slab(SURF[0], SURF[1], SURF[2] + 4.2, SURF[2] + 9.0, Z_TOP, Z_TOP + 1.2, "surf")
    slab(SURF[0], SURF[1], SURF[2], SURF[2] + 4.2, Z_TOP, Z_TOP + .9, "surf")
    # bar under the screen
    slab(BAR_N[0], BAR_N[1], BAR_N[2], BAR_N[3], Z_TOP, Z_TOP + 3.4, "bar")
    slab(-6.4, 6.4, -40.6, -39.4, 46.6, 54.6, "screen")
    for x0, x1, y0, y1 in BARS:
        pass
    slab(19.8, 20.6, -64, -52, Z_TOP, Z_TOP + 1.15, "sidebar")
    slab(-20.6, -19.8, -64, -52, Z_TOP, Z_TOP + 1.15, "sidebar")
    x0, x1, y0, y1 = ICEBAR
    slab(x0, x1, y0, y1, Z_TOP, Z_TOP + 2.9, "icebar")
    # ferris wheel: the feet
    x, y, r, z = WHEEL
    for s in (-1, 1):
        slab(x + s * 2.55 - .3, x + s * 2.55 + .3, y - 4.6, y - 3.8, Z_TOP, Z_TOP + 2.6, "wheel")
        slab(x + s * 2.55 - .3, x + s * 2.55 + .3, y + 3.8, y + 4.6, Z_TOP, Z_TOP + 2.6, "wheel")
        for yy in (-4.2, 4.2):
            rail(x + s * 2.9, y + min(yy, 0) - (5.2 if yy < 0 else -1.6), x + s * 2.9, y + max(yy, 0) + (5.2 if yy > 0 else -1.6), Z_TOP, "bars", 1.0)
    # mini golf windmill
    slab(13.6, 15.4, 14.6, 16.4, Z_TOP, Z_TOP + 3.6, "mill")
    # chess pieces are light: no slabs. Table tennis:
    for x, y in TT:
        slab(x - .8, x + .8, y - 1.4, y + 1.4, Z_TOP, Z_TOP + .8, "tt")
    # sun loungers around the pools
    z = Z_TOP
    for s in (-1, 1):
        lounge_row(s * 13.3, -81.5, 4, "y", PI if s > 0 else 0, z)
        lounge_row(s * 13.3, -73.6, 6, "y", PI if s > 0 else 0, z)
        lounge_row(s * 13.3, -60.0, 5, "y", PI if s > 0 else 0, z)
        lounge_row(s * 10.2, -53.4, 6, "y", PI if s > 0 else 0, z)
        lounge_row(s * 6.8, -72.6, 5, "y", PI if s > 0 else 0, z)
        # on the sun decks, two rows with the feet to the pool
        for yy in (-79.6, -69.0, -58.4, -47.8):
            lounge_row(s * 17.4, yy, 6, "y", PI if s > 0 else 0, Z_SUN)
            lounge_row(s * 21.6, yy, 6, "y", PI if s > 0 else 0, Z_SUN)
    for yy in (-31.0, 24.0):
        lounge_row(-13.6, yy, 5, "y", PI, z)
    lounge_row(13.4, -30.4, 7, "y", 0, z)
    lounge_row(13.4, -16.0, 9, "y", 0, z)
    lounge_row(-13.6, -22.0, 5, "y", PI, z)
    lounge_row(16.6, 64.6, 7, "y", PI, z)
    lounge_row(16.9, 75.0, 8, "y", PI, z)
    # planters with palms on the open deck
    for p in PALMS_T:
        slab(p[0] - .8, p[0] + .8, p[1] - .8, p[1] + .8, Z_TOP, Z_TOP + 1.0, "planter")
    for x, y in TOTEMS:
        slab(x - .3, x + .3, y - .3, y + .3, Z_TOP, Z_TOP + 3.6, "totem")


PALMS_T = [(-7.0, -88.0), (7.0, -88.0), (-12.2, -86.2), (12.2, -86.2), (-12.6, -44.0), (12.6, -44.0), (-11.0, -34.6), (11.0, -34.6),
           (-10.6, 34.0), (10.6, 34.0), (-17.6, 38.4), (17.6, 38.4), (-18.0, 61.2), (-18.0, 102.5), (-6.4, 101.5), (7.4, 101.5),
           (-15.0, 127.0), (15.0, 127.0), (-15.0, 133.0), (15.0, 133.0)]
TOTEMS = [(3.4, 36.2), (-3.4, -35.0)]


# ================================================================== the glass dome and the bridge
DOME = dict(cy=-113.6, rx=23.4, ry=22.8, rz=17.2, p=2.35)
DOME_BACK = -92.0
DOME_DOOR = (-2.5, 2.5)


def dome_half(y, z):
    """Half width of the dome at station y, height z: round at the front, a straight vault behind the middle."""
    d = DOME
    u = max(0., d["cy"] - y) / d["ry"]
    v = max(0., z - Z_TOP) / d["rz"]
    s = 1 - u ** d["p"] - v ** d["p"]
    return d["rx"] * s ** (1 / d["p"]) if s > 0 else 0.


def dome_slabs():
    slab(-HB, HB, -114.3, -92, 38.2, Z_TOP, "deck")
    h0, h1 = 13.4, 16.6
    ya, yb = -124.2, -114.3
    slab(-h0, h0, -137.0, -114.3, 42.3, Z_TOP, "deck")
    both(h1, HB, -129.0, -114.3, 42.3, Z_TOP, "deck")
    both(h0 - 2, 20.4, -134.0, ya, 42.3, Z_TOP, "deck")
    for s in (-1, 1):
        stair(s * 15, ya, Z_BRIDGE, s * 15, yb, Z_TOP, 1.5, "teak")
        rail(s * h0, ya, s * h0, yb, Z_TOP)
        rail(s * h1, ya, s * h1, yb, Z_TOP)
        rail(s * h0, ya, s * h1, ya, Z_TOP)
    # the shell, in four steps
    cy = DOME["cy"]
    for lo, hi in ((Z_TOP, 48.5), (48.5, 53.5), (53.5, 57.2)):
        zm = lo + (hi - lo) * .55
        n = 7 if lo == Z_TOP else 5 if lo < 50 else 3
        ry = DOME["ry"] * (1 - ((zm - Z_TOP) / DOME["rz"]) ** DOME["p"]) ** (1 / DOME["p"])
        prev = None
        for i in range(n):
            a = cy - ry + (ry * .92) * (1 - math.cos(PI / 2 * i / n))
            b = cy - ry + (ry * .92) * (1 - math.cos(PI / 2 * (i + 1) / n))
            w = dome_half(b, zm)
            both(w - .35, w + .35, a, b, lo, hi, "domeglass")
            inner = prev if prev is not None else 0.
            if w - inner > .4:
                if inner > .3:
                    both(inner, w, a - .3, a + .3, lo, hi, "domeglass")
                else:
                    slab(-w, w, a - .3, a + .3, lo, hi, "domeglass")
            prev = w
        # the middle
        w = DOME["rx"] * (1 - ((zm - Z_TOP) / DOME["rz"]) ** DOME["p"]) ** (1 / DOME["p"])
        both(w - .35, w + .35, cy - ry * .08, DOME_BACK, lo, hi, "domeglass")
    slab(-15, 15, cy - 14, DOME_BACK, 57.6, 60.2, "domeglass")
    both(15, 20, cy - 12, DOME_BACK, 55.2, 57.0, "domeglass")
    slab(-15, 15, cy - 19, cy - 14, 55.2, 57.0, "domeglass")
    # the back wall, with the way in
    d0, d1 = DOME_DOOR
    for s in (-1, 1):
        slab(s * d1, s * HB, DOME_BACK - .25, DOME_BACK + .25, Z_TOP, 56, "domeback")
    slab(d0, d1, DOME_BACK - .25, DOME_BACK + .25, 46.6, 56, "domeback")
    slab(-15, 15, DOME_BACK - .25, DOME_BACK + .25, 56, 60.2, "domeback")
    # rocks with the waterfall, plants
    slab(-6.6, 6.6, -117.4, -112.4, Z_TOP, 50.6, "rock")
    both(6.6, 9.4, -116.6, -113.2, Z_TOP, 46.4, "rock")
    for x, y, r in DOME_BEDS:
        slab(x - r, x + r, y - r, y + r, Z_TOP, Z_TOP + .9, "bed")
    for s in (-1, 1):
        lounge_row(s * 11.8, -110.0, 4, "y", PI if s > 0 else 0, Z_TOP)
        lounge_row(s * 11.8, -103.4, 3, "y", PI if s > 0 else 0, Z_TOP)


DOME_BEDS = [(-17.5, -101.0, 1.4), (17.5, -101.0, 1.4), (-19.8, -110.5, 1.3), (19.8, -110.5, 1.3), (-10.2, -96.4, 1.3), (10.2, -96.4, 1.3),
             (-8.0, -128.4, 1.5), (8.0, -128.4, 1.5), (0, -130.8, 1.5), (-19.0, -120.5, 1.2), (19.0, -120.5, 1.2)]

BRIDGE_FRONT = [(-30, -24, -135.2), (-24, -12, -137.6), (-12, 12, -139.0), (12, 24, -137.6), (24, 30, -135.2)]
WING = 30.0


def bridge_y(x):
    """The curved window front of the bridge."""
    return -139.3 + 4.2 * (abs(x) / WING) ** 2.2


def bridge_slabs():
    z = Z_BRIDGE
    slab(-HB, HB, -139, -126, 36.8, z, "bridge")
    both(HB, WING, -135.6, -128.6, 36.8, z, "bridge")
    both(12.0, 18.0, -126, -119.0, 36.8, z, "bridge")
    slab(-2.6, 2.6, -126, -119.5, 36.8, z, "bridge")
    top = 42.3
    for x0, x1, y in BRIDGE_FRONT:
        slab(x0, x1, y - .5, y, z, top, "bridgeglass")
    for s in (-1, 1):
        slab(s * 12, s * 12.3, -139.5, -137.4, z, top, "bridgeglass")      # they close the whole step between two panes
        slab(s * 24, s * 24.3, -138.1, -135.2, z, top, "bridgeglass")
        slab(s * WING, s * (WING + .3), -135.6, -128.4, z, top, "bridgeglass")
        slab(s * HB, s * WING, -128.6, -128.2, z, top, "bridgeglass")
        # back wall with the openings to the stairs, and solid behind it
        slab(s * 16.6, s * HB, -128.6, -114.3, z, top, "bridgewall")
        slab(s * 2.6, s * 13.4, -126, -114.3, z, top, "bridgewall")
    slab(-13.4, 13.4, -119.5, -114.3, z, top, "bridgewall")
    # roof of the wings
    both(HB, WING + .4, -136, -128.2, top, 42.9, "bridgewall")
    # what is below the bridge and in front of the cabins, around the hall of the helicopter deck
    for a, b, y in ((6.5, 13.5, -137.6), (13.5, 17, -136.0), (17, 20, -134.4), (20, 22.5, -132.0), (22.5, HB, -129.6)):
        both(a, b, y, -120, Z_PARK, 36.8, "cabins")
    slab(-6.5, 6.5, -138.5, -124.6, 25.4, 36.8, "cabins")
    slab(-6.5, -1.6, -124.6, -119.5, 25.4, 36.8, "cabins")
    slab(1.6, 6.5, -124.6, -119.5, 25.4, 36.8, "cabins")
    slab(-HB, HB, -120, -119, 36.8, 38.2, "cabins")
    # consoles
    slab(-7.5, -2.0, -136.6, -135.5, z, z + 1.1, "console")
    slab(2.0, 7.5, -136.6, -135.5, z, z + 1.1, "console")
    slab(-1.1, 1.1, -136.4, -135.5, z, z + 1.1, "helm")
    both(9.6, 14.6, -135.8, -134.8, z, z + 1.1, "console")
    both(26.6, 29.4, -134.6, -133.9, z, z + 1.1, "console")
    slab(-3.1, 3.1, -129.6, -128.6, z, z + 1.0, "chart")
    both(19.4, 22.6, -128.5, -126.6, z, z + 1.0, "sofa")
    for s in (-1, 1):
        slab(s * 4.4 - .4, s * 4.4 + .4, -133.2, -132.4, z, z + 1.2, "chair")


HELI = (0.0, -155.0, 12.0)


def foredeck_slabs():
    z = Z_PARK
    # steps of the deck, following the hull
    ys = [-177, -174, -170.5, -166.8, -162.5, -157, -150, -143, -136]
    for a, b in zip(ys, ys[1:]):
        w = min(half(a, 21), half(b, 21)) - .25
        slab(-w, w, a, -136, 20.0, z, "foredeck")        # each step reaches back, so that every slab is large enough to stand on
        n = max(1, int((b - a) / 2.2))
        for i in range(n):
            ya, yb = a + (b - a) * i / n, a + (b - a) * (i + 1) / n
            wa = half(ya, 21) - .35
            wb = half(yb, 21) - .35
            both(min(wa, w) - .05, max(wb, w), ya, yb, z, z + 1.15, "bulwark")
    slab(-half(-177, 21), half(-177, 21), -177.4, -177, z, z + 1.15, "bulwark")
    # front of the superstructure, with the door of the small hall
    for s in (-1, 1):
        slab(s * 2.5, s * 9.0, -139.0, -138.5, z, 25.4, "front")
        for a, b, y in ((9, 13.5, -138.6), (13.5, 17, -137.0), (17, 20, -135.4), (20, 23, -133.0)):     # it is round
            slab(s * a, s * b, y, y + 1.2, z, 25.4, "front")
        slab(s * 6.0, s * 6.5, -138.5, -119.5, z, 25.4, "front")
    slab(-2.5, 2.5, -139.0, -138.5, 24.7, 25.4, "front")
    slab(-6.5, 6.5, -119.7, -119.3, z, 25.4, "front")
    w = half(-138.5, 21) - .25
    slab(-w, w, -138.5, -118, 20.0, z, "foredeck")
    both(half(-136, 21) - .4, HB + .1, -136.2, -129.4, z, z + 1.15, "bulwark")
    for x in (-4.6, 4.6):
        slab(x - .5, x + .5, -134, -127, z, z + .6, "helibench")


# ================================================================== the boulevard at the stern
STAGE = (-6.5, 6.5, 120.6, 127.4)


def stern_slabs():
    z = Z_PARK
    for a, b in ((118, 160), (160, 172), (172, 178.2)):
        w = half(b, 21) - .3
        slab(-w, w, a, b, 20.0, z, "stern")
    slab(-17.5, 17.5, 172, 182.6, 20.0, z, "stern")
    slab(STAGE[0], STAGE[1], STAGE[2], STAGE[3], z, z + .5, "stage")
    rail(-17.6, 182.4, 17.6, 182.4, z, "screen", 1.2)
    for s in (-1, 1):
        rail(s * 17.6, 178.3, s * 17.6, 182.4, z, "screen", 1.2)
        rail(s * 17.6, 178.3, s * 22.2, 178.3, z, "screen", 1.2)
        rail(s * 22.2, 176.8, s * 22.2, 178.3, z, "screen", 1.2)
    for y in BENCH_S:
        both(1.4, 6.2, y - .3, y + .3, z, z + .5, "bench")
    for x, y in PALMS_S:
        slab(x - .8, x + .8, y - .8, y + .8, z, z + 1.0, "planter")
    for x0, x1, y0, y1 in KIOSKS_S:
        slab(x0, x1, y0, y1, z, z + 3.0, "kiosk")


BENCH_S = [131.0, 133.2, 135.4]
PALMS_S = [(-9.6, 156), (9.6, 156), (-9.6, 165), (9.6, 165), (-12.5, 179.8), (12.5, 179.8), (-9.6, 174), (9.6, 174)]
KIOSKS_S = [(9.0, 11.5, 146.5, 152.5), (-11.5, -9.0, 158.0, 163.0)]


# ================================================================== the park between the cabins
PARK_BEDS = [(-5.6, -22, 1.9, 4.6), (5.6, -22, 1.9, 4.6), (-5.6, -9, 1.9, 4.0), (5.6, -9, 1.9, 4.0), (-5.6, 4.5, 1.9, 4.4), (5.6, 4.5, 1.9, 4.4),
             (-5.6, 17, 1.9, 4.2), (5.6, 17, 1.9, 4.2), (0, -14, 1.1, 2.6), (0, 10.5, 1.1, 3.4)]
PARK_FOUNT = (0.0, -2.0, 1.6)


def park_slabs():
    z = Z_PARK
    for x, y, hx, hy in PARK_BEDS:
        slab(x - hx, x + hx, y - hy, y + hy, z, z + .65, "bed")
    x, y, r = PARK_FOUNT
    slab(x - r, x + r, y - r, y + r, z, z + .6, "fountain")
    for s in (-1, 1):       # shafts of the promenade lifts go through the park
        slab(s * LIFT_X - 1.45, s * LIFT_X + 1.45, LIFT_Y - 1.45, LIFT_Y + 1.45, z, Z_TOP - .5, "liftglass")


# ================================================================== quay, terminal and gangway
TERMINAL = (51.0, 76.0, -42.0, 70.0)
GANG_X, GANG_HALF = 34.0, 1.8
GANG_Y = (10.0, -13.0)           # bottom, top
LAND = (HB, 36.6, -24.6, -13.0)        # landing in front of the door
SHELTERS = [(58.0, -147.0, "bus"), (70.0, -147.0, "bus"), (64.0, -124.0, "taxi")]       # centre of the roof, the bench is at the north side
CARTS = [(47.6, -60.0)]          # the little train with suitcases, along y
MASTS = [(47.0, y) for y in (-84, -79, -74, -69)] + [(80.5, y) for y in (-30, -15, 0, 15, 30, 45, 60)]


def terminal_top(y):
    """The roof of the terminal is one slow wave."""
    return 15.9 + 1.5 * math.cos(2 * PI * (y - 14) / 116)


# ------------------------------------------------------------------ the roof of the terminal: a lagoon to play on (dak.py draws it)
ROOF = (46.5, 78.0, -45.0, 73.0)          # x0 x1 y0 y1
KWALLEN = [(54.6, 9.0), (60.6, 2.4), (55.4, -5.4), (61.4, -12.6), (55.6, -19.4)]       # the jellyfish that throw him up, from the dragon to the beach
KWAL_R, KWAL_UP = 1.75, .42               # how wide, and how far their crown lies above the roof
KWALLIFT = (44.95, -6.0)                  # the lift that goes up from the quay: in from the west, out on the roof
DRAAK = (50.0, 27.0)                      # the head of the sea dragon: he walks in at the back and slides down her tongue
DRAAK_HUMPS = [(57.6, 30.6, 2.5, .95, .50), (65.0, 35.4, 2.1, .78, .62)]               # x y radius thickness and which way the loops of her body stand
DRAAK_TAIL = (71.6, 40.6)
BUBBLES = [(74.6, y) for y in (-33.0, -21.0, -9.0, 3.0, 15.0, 27.0, 50.0, 62.0)]       # the domes of glass over the hall
DAKPALMS = [(51.0, -38.6), (71.4, -38.8), (66.0, -31.4), (50.6, 66.8)]
DAKBEDDEN = [(56.0, -40.6), (56.0, -38.2), (62.6, -40.8), (62.6, -38.4)]                # loungers, the feet to the ship
DAKSCHERM = [(57.3, -39.4), (63.9, -39.6)]                                              # and the parasols between them
KASTEEL = (68.6, -35.2)                   # the sand castle
TONGPALEN = []                            # what carries the tongue: (x, y, top), filled by dak()
RIM = .62                                 # the edge of foam round it


def dak():
    """The wave itself is the floor: slopes that follow it to a centimetre, on blocks that stay just below them."""
    x0, x1, y0, y1 = ROOF
    n, z = 24, terminal_top
    ys = [y0 + (y1 - y0) * i / n for i in range(n + 1)]
    for a, b in zip(ys, ys[1:]):
        slab(x0, x1, a, b, 13.0, min(z(a), z(b)) - .03, "terminalroof")
        stair((x0 + x1) / 2, a, z(a), (x0 + x1) / 2, b, z(b), (x1 - x0) / 2, "dak")
    # the edge: open where the lift arrives and where the tongue leaves
    lift, tongue = KWALLIFT[1], DRAAK[1]
    gaps = {0: [(lift - 1.35, lift + 1.35), (tongue - 1.45, tongue + 1.45)], 1: []}
    for k, x in enumerate((x0, x1 - .35)):
        cut = sorted(set(ys) | {v for g in gaps[k] for v in g})
        for a, b in zip(cut, cut[1:]):
            if b - a > .02 and not any(g0 - .01 <= a and b <= g1 + .01 for g0, g1 in gaps[k]):
                slab(x, x + .35, a, b, 13.0, max(z(a), z(b)) + RIM, "dakrand")
    for y in (y0, y1 - .35):
        slab(x0, x1, y, y + .35, 13.0, z(y) + RIM, "dakrand")
    # the lift: glass at both sides, open to the quay and to the roof; upstairs closed on the side of the ship
    x, y = KWALLIFT
    top = z(y)
    slab(x - 1.25, x0 + .1, y - 1.3, y + 1.3, top - .3, top, "liftvloer")
    for h in (ZQ, top):
        for t in (-1.35, 1.35):
            slab(x - 1.3, x + 1.3, y + t - .05, y + t + .05, h, h + 3.1, "liftglass")
    slab(x - 1.40, x - 1.30, y - 1.4, y + 1.4, top, top + 3.1, "liftglass")
    glide("lift_7", [(x, y, ZQ), (x, y, top)], 5.0, True, look="kwal")
    for (x, y), k in zip(KWALLEN, range(9)):
        h = KWAL_R * .90
        slab(x - h, x + h, y - h, y + h, z(y) - .6, z(y) + KWAL_UP, "kwal")
        SOFTS.append((x - h, x + h, y - h, y + h, z(y) + KWAL_UP, .86, 2.2, 12.6, 0))
    # the dragon: her cheeks beside the way through her mouth, the legs of her loops, her tail
    x, y = DRAAK
    for s in (-1, 1):
        slab(x - 2.5, x + 1.5, *sorted((y + s * 1.62, y + s * 2.75)), z(y) - .4, z(y) + 4.0, "draak")
    slab(x - 2.1, x + 1.3, y - 1.62, y + 1.62, z(y) + 3.62, z(y) + 4.6, "draak")
    for hx, hy, r, thick, a in DRAAK_HUMPS:
        for s in (-1, 1):
            cx, cy, h = hx + s * r * math.cos(a), hy + s * r * math.sin(a), thick * .84
            slab(cx - h, cx + h, cy - h, cy + h, z(cy) - .5, z(cy) + r * .75, "draak")
    x, y = DRAAK_TAIL
    slab(x - .62, x + .62, y - .62, y + .62, z(y) - .5, z(y) + 3.4, "draak")
    for x, y in BUBBLES:
        slab(x - 1.05, x + 1.05, y - 1.05, y + 1.05, z(y) - .3, z(y) + .72, "luchtbel")
    for x, y in DAKPALMS:
        slab(x - .32, x + .32, y - .32, y + .32, z(y) - .4, z(y) + 3.2, "dakpalm")
    # her tongue: out over the quay, along the front of the hall, and at the end round to the ship
    x, y = DRAAK
    top = z(y)
    line = [(x + .3, y, top + .16), (x - 1.6, y, top + .02), (x - 3.4, y + .05, top - .34), (x - 4.9, y + .75, top - .85), (x - 5.75, y + 2.6, top - 1.45),
            (x - 5.9, y + 5.4, top - 2.35), (x - 5.35, y + 9.0, top - 3.75), (x - 4.75, y + 13.0, top - 5.35), (x - 4.85, y + 17.0, top - 6.85), (x - 5.55, y + 21.0, top - 8.25),
            (x - 5.75, y + 25.0, top - 9.75), (x - 5.45, y + 28.8, top - 11.15), (x - 5.9, y + 32.2, top - 12.2), (x - 7.7, y + 34.6, top - 12.95), (x - 10.4, y + 35.3, top - 13.45), (x - 12.4, y + 35.1, top - 13.68)]
    line = spline(line, 1.4)
    glide("draaktong", line, 9.5, look="tongue", radius=1.05)
    for py in (33.5, 41.0, 49.0, 56.5):
        q = min(line, key=lambda w: abs(w[1] - py))
        TONGPALEN.append((q[0], q[1], q[2] - .30))
        slab(q[0] - .2, q[0] + .2, q[1] - .2, q[1] + .2, ZQ, q[2] - .5, "tongpaal")
    for x, y in DAKBEDDEN:
        slab(x - .95, x + .95, y - .31, y + .31, z(y) - .2, z(y) + .40, "strandbed")
    for x, y in DAKSCHERM:
        slab(x - .12, x + .12, y - .12, y + .12, z(y) - .2, z(y) + 1.6, "strandscherm")
    x, y = KASTEEL
    slab(x - .95, x + .95, y - .95, y + .95, z(y) - .2, z(y) + .55, "zandkasteel")


# ------------------------------------------------------------------ the hall of the terminal and the belt of the suitcases (koffer.py draws it)
HAL = (51.0, 65.0, -28.5, 24.0, 12.4)     # x0 x1 y0 y1 and the ceiling
HALDEUR = (11.5, 16.5)                    # the opening in the glass, the door of the ship twice
HELIX = (60.2, -23.0, 4.2)                # where the belt winds up round the mountain of suitcases
BUIS_Y, BUIS_Z = -18.8, 10.45             # the tube of glass over the quay: where it goes through the front, and the middle of the hole
BUISPALEN = [43.6, 49.2]
SCAN = (56.0, 2.6)                        # the middle of the scanner
SCHERM = (4.0, 3.0)                       # how big its screens are
SCHERMEN = [(58.4, 2.6, 6.1), (56.0, -7.0, 7.9)]                    # beside the belt, looking to the quay; over the belt, looking to him
STEMPEL = (56.0, -11.6, 8.6)              # the gate of the stamp, and how high it hangs
BALIE = (61.4, 14.0)
HALBANKEN = [(53.0, 21.0, PI / 2), (53.0, -8.0, 0.0), (53.0, -12.0, 0.0)]
HALPALMEN = [(52.4, 9.6), (52.4, 18.4), (63.6, 6.6), (63.6, 21.6), (52.6, -26.6), (63.8, -13.2)]
HALKOFFERS = [(58.6, 10.4, .4, 0), (59.6, 9.2, 1.9, 3), (62.2, 8.6, -.5, 1), (52.7, 6.6, 1.2, 4), (52.8, 3.6, 1.7, 2), (62.8, -2.0, .3, 5), (62.4, -4.0, 1.2, 0)]


def hal():
    """The hall is cut out of the block of the terminal; the belt he rides on, from the arch to the landing before the door of the ship."""
    x0, x1, y0, y1 = TERMINAL
    a, b, c, d, top = HAL
    slab(x0, x1, d, y1, ZQ, 13.0, "terminal")
    slab(x0, x1, y0, c, ZQ, 13.0, "terminal")
    slab(b, x1, c, d, ZQ, 13.0, "terminal")
    slab(a, b, c, d, top, 13.0, "hal")
    d0, d1 = HALDEUR
    h0, h1 = BUIS_Y - 1.5, BUIS_Y + 1.5
    for p, q, lo in ((c, h0, ZQ), (h1, d0, ZQ), (d1, d, ZQ), (d0, d1, ZQ + 3.5)):
        slab(a - .1, a + .1, p, q, lo, top, "halglas")
    slab(a - .1, a + .1, h0, h1, ZQ, BUIS_Z - 1.3, "halglas")
    DOORS.append(("SM_ShipDoor", a - .02, 15.25, ZQ, 0.0, 2.45, 1))
    DOORS.append(("SM_ShipDoor", a - .02, 12.75, ZQ, PI, 2.45, 1))
    # the ride
    cx, cy, r = HELIX
    turn = [(cx + r * math.cos(PI + 1.5 * PI * i / 18), cy + r * math.sin(PI + 1.5 * PI * i / 18), 5.85 + 3.70 * i / 18) for i in range(19)]
    line = [(56.0, 9.0, 3.55), (56.0, 6.0, 3.55), (56.0, 2.0, 3.55), (56.0, -3.0, 3.60), (56.0, -7.0, 3.75), (56.0, -12.0, 4.35), (56.0, -17.5, 5.10)] + turn + \
           [(56.5, BUIS_Y, 9.72), (51.0, BUIS_Y, 9.80), (45.0, BUIS_Y, 9.76), (40.0, BUIS_Y, 9.62), (37.0, BUIS_Y, 9.45), (35.0, BUIS_Y, 9.28)]
    line = spline(line, 1.3, True)
    glide("koffers", line, 4.4, look="belt", radius=.8)
    # the cheeks of the belt keep him out where it runs past; higher up the block under it does
    for s in (-1, 1):
        slab(*sorted((56.0 + s * .76, 56.0 + s * 1.36)), -7.2, 7.8, ZQ, ZQ + 1.1, "band")
        slab(*sorted((56.0 + s * 1.05, 56.0 + s * 1.45)), 7.8, 9.0, ZQ, ZQ + 2.6, "poort")
    slab(55.24, 56.76, -7.2, 7.6, ZQ, ZQ + .46, "band")
    ys = [-7.2, -9.4, -11.6, -13.8, -16.0, -18.2, -20.4, -23.0]
    for p, q in zip(ys, ys[1:]):
        z = min(w[2] for w in line if w[0] < 56.3 and q - 1 <= w[1] <= p + 1)
        if z - .35 > ZQ + .25:
            slab(54.8, 57.2, q, p, ZQ, z - .35, "band")
    slab(cx - 2.0, cx + 2.0, cy - 1.9, cy + 1.9, ZQ, 8.4, "berg")
    for i in range(3, 18, 3):                                # its legs outside the mountain
        w = turn[i]
        slab(w[0] - .25, w[0] + .25, w[1] - .25, w[1] + .25, ZQ, w[2] - .6, "band")
    x, y = BALIE
    slab(x - .75, x + .65, y - 3.2, y + 3.2, ZQ, ZQ + 1.0, "balie")
    for s in (-1, 1):
        slab(x + 1.6, x + 1.9, y + s * 2.0 - .15, y + s * 2.0 + .15, ZQ, ZQ + 5.4, "balie")
        slab(56.0 + s * 1.5 - .17, 56.0 + s * 1.5 + .17, STEMPEL[1] - .17, STEMPEL[1] + .17, ZQ, STEMPEL[2] + .6, "poort")
        slab(56.0 + s * 2.35 - .14, 56.0 + s * 2.35 + .14, -7.35, -7.05, ZQ, 9.5, "poort")
        slab(58.5, 58.75, SCAN[1] + s * 1.2 - .13, SCAN[1] + s * 1.2 + .13, ZQ, ZQ + 1.6, "poort")
    slab(58.4, 58.8, SCAN[1] - 2.2, SCAN[1] + 2.2, 4.45, 7.8, "poort")
    for bx, by, yaw in HALBANKEN:
        w, l = (.3, 1.1) if abs(math.cos(yaw)) > .5 else (1.1, .3)
        slab(bx - w, bx + w, by - l, by + l, ZQ, ZQ + .45, "halbank")
    for bx, by in HALPALMEN:
        slab(bx - .62, bx + .62, by - .62, by + .62, ZQ, ZQ + .75, "halpalm")
    for bx, by, yaw, kind in HALKOFFERS:
        slab(bx - .45, bx + .45, by - .45, by + .45, ZQ, ZQ + .42, "halkoffer")
    for x in BUISPALEN:
        slab(x - .25, x + .25, BUIS_Y - .25, BUIS_Y + .25, ZQ, 8.6, "buispaal")


# The land beyond both ends of the quay, at x 28, as the island had it on 2026-12-15: flat at 3.0, then down into the harbour.
SLOPE = [(196.0, 3.0), (196.5, 2.78), (197.0, 2.71), (197.5, 2.59), (198.0, 2.44), (198.5, 2.25), (199.0, 2.03), (199.5, 1.77), (200.0, 1.49),
         (200.5, 1.18), (201.0, 0.85), (201.5, 0.50), (202.0, 0.13), (202.5, -0.25), (203.0, -0.65), (203.5, -1.05)]
QRAIL = (28.0, 28.16)            # the railing along the edge of the quay
# Below the railing's end the land goes on down under water, along the edge of the dredged berth. As at any real quay a toe of big rocks
# lies there, 1.1 m above the slope: no underwater cliff for divers or the walker. A swimmer floats over it (his feet hang 1 m deep).
# The land at x 28 per side (north -1, south +1), sampled on 2026-12-15.
TOE = {-1: [(203.0, -0.65), (204.0, -1.46), (205.0, -2.27), (206.0, -3.08), (207.0, -3.86), (208.0, -4.60), (209.0, -5.28), (210.0, -5.88),
            (211.0, -6.39), (212.0, -6.82), (213.0, -7.13), (214.0, -7.34), (215.0, -7.43), (216.0, -7.41), (217.0, -7.4)],
       1: [(203.0, -0.83), (204.0, -1.70), (205.0, -2.60), (206.0, -3.51), (207.0, -4.41), (208.0, -5.28), (209.0, -6.10), (210.0, -6.87),
           (211.0, -7.57), (212.0, -8.18), (213.0, -8.69), (214.0, -9.10), (215.0, -9.39), (216.0, -9.56), (217.0, -9.7)]}
TOE_X = (27.45, 28.6)


def ground_at(y):
    """Height of the floor at the edge of the quay."""
    d = abs(y)
    if d <= 190:
        return ZQ
    if d <= SLOPE[0][0]:
        return 3.0
    for (a, za), (b, zb) in zip(SLOPE, SLOPE[1:]):
        if d <= b:
            return za + (zb - za) * (d - a) / (b - a)
    return SLOPE[-1][1]


PARKING = (44.0, 74.0, -108.0, -90.0)     # kept clear: 30 x 18 m
BOLLARDS = [-182 + 20 * i for i in range(19)]
PALMS_Q = [(41.5, y) for y in range(-76, 182, 12) if not -30 < y < 24] + [(47.0, y) for y in (-30, -14, 2, 18)]
QBENCH = [(43.5, y) for y in range(-70, 176, 24) if not -34 < y < 26]


def quay_slabs():
    slab(QUAY, 85, -190, 190, -12, ZQ, "quay")
    x0, x1, y0, y1 = TERMINAL
    dak()
    hal()
    for x, y, _ in SHELTERS:
        slab(x - 4.4, x + 4.4, y - 1.3, y - 1.1, ZQ, ZQ + 2.5, "shelter")
        slab(x - 4.7, x + 4.7, y - 1.5, y + 1.7, ZQ + 2.6, ZQ + 2.8, "shelter")
    for x, y in CARTS:
        slab(x - .9, x + .9, y - 5.6, y + 5.6, ZQ, ZQ + 1.3, "cart")
    for x, y in MASTS:
        slab(x - .2, x + .2, y - .2, y + .2, ZQ, 12, "mast")
    # ramp: the sides and what is below it
    stair(GANG_X, GANG_Y[0], ZQ, GANG_X, GANG_Y[1], Z_PROM, GANG_HALF, "ramp", True)
    for s in (-1, 1):
        slab(GANG_X + s * 1.85 - .06, GANG_X + s * 1.85 + .06, GANG_Y[1], GANG_Y[0] - .2, ZQ, 12.4, "gangglass")
    a, b, c, d = LAND
    slab(a, b, c, d, 8.5, Z_PROM, "landing")
    slab(a, b, c - .1, c + .05, Z_PROM, 12.9, "gangglass")
    slab(b - .05, b + .1, c, BUIS_Y - 1.25, Z_PROM, 12.9, "gangglass")                  # between them the tube of the suitcases comes in
    slab(b - .05, b + .1, BUIS_Y + 1.25, d, Z_PROM, 12.9, "gangglass")
    slab(a, GANG_X - 1.8, d - .05, d + .1, Z_PROM, 12.9, "gangglass")
    slab(GANG_X + 1.8, b + .1, d - .05, d + .1, Z_PROM, 12.9, "gangglass")
    slab(a, b + .3, c - .3, d + .3, 12.9, 13.2, "gangroof")
    for x, y in ((29.6, -23.4), (29.6, -14.4), (35.6, -23.4), (35.6, -14.4)):
        slab(x - .35, x + .35, y - .35, y + .35, ZQ, 8.5, "column")
    # railing along the edge, also down the slope of the land at both ends until the water
    slab(*QRAIL, -196, SHELLDOOR[0] - .1, 2.5, ZQ + 1.1, "quayrail")
    slab(*QRAIL, SHELLDOOR[1] + .1, 196, 2.5, ZQ + 1.1, "quayrail")
    for sg in (-1, 1):
        for (a_, za), (b_, zb) in zip(SLOPE, SLOPE[1:]):
            slab(*QRAIL, sg * a_, sg * b_, min(za, zb) - .4, max(za, zb) + 1.1, "quayrail")
        for (a_, za), (b_, zb) in zip(TOE[sg], TOE[sg][1:]):
            slab(*TOE_X, sg * a_, sg * b_, -12, max(za, zb) + 1.1, "toe")
    for y in BOLLARDS:
        slab(28.9, 29.7, y - .4, y + .4, ZQ, ZQ + .7, "bollard")
    for x, y in PALMS_Q:
        slab(x - .9, x + .9, y - .9, y + .9, ZQ, ZQ + 1.0, "planter")
    for x, y in QBENCH:
        slab(x - .3, x + .3, y - 1.1, y + 1.1, ZQ, ZQ + .8, "bench")


def boats_slabs():
    for s in (-1, 1):
        slab(s * 22.0, s * 27.0, -88.5, -24.8, 14.2, 19.6, "boats")
        slab(s * 22.0, s * 27.0, -13.6, 88.5, 14.2, 19.6, "boats")


BOATS_Y = [-80, -60, -40, -4, 16, 36, 56, 76]


# ================================================================== doors, nooks, lamps, pieces
def doors():
    z = Z_PROM
    DOORS.append(("SM_ShipDoor", 23.95, -17.75, z, 0.0, 2.45, 1))
    DOORS.append(("SM_ShipDoor", 23.95, -20.25, z, PI, 2.45, 1))
    for y, z in ((DOME_BACK, Z_TOP), (-138.75, Z_PARK)):
        # own +y points to -x with a quarter turn, to +x with three quarters
        DOORS.append(("SM_ShipDoor", -1.25, y, z, PI / 2, 2.45, 1))
        DOORS.append(("SM_ShipDoor", 1.25, y, z, -PI / 2, 2.45, 1))


def nooks():
    N, S, E, W = -PI / 2, PI / 2, 0.0, PI
    nook("kade", 38.5, 14.5, ZQ, W, 3.0)
    nook("loopplank", GANG_X, GANG_Y[0] + 1.2, ZQ, N, 2.0)
    nook("parkeren", 59.0, -99.0, ZQ, W, 5.0)
    nook("entree", 20.5, -19.0, Z_PROM, W, 2.5)
    nook("promenade", 0, -1.5, Z_PROM, S, 3.0)
    nook("ijswinkel", 12.4, 12.8, Z_PROM, E, 2.0)
    nook("speelgoed", 12.2, -5.6, Z_PROM, E, 1.8)
    nook("theater", 0, -33.4, Z_PROM, N, 2.9)
    for y in CLAWS:
        nook("grijper", -18.42, y + .3, Z_PROM, W, 1.35)
    for x in (-12.05, -10.55):
        nook("speelkast", x, -13.75, Z_PROM, S, .85)               # IslandKast.h
    for s, y, dy in ((-1, -32.75, 1.2), (-1, -26.792, 1.6), (-1, -8.918, 0), (-1, 2.998, -1.2), (-1, 8.956, 0), (-1, 14.914, 0), (-1, 20.872, 0), (-1, 26.83, -1.5), (-1, 32.788, 0), (1, -32.9, 1.6), (1, 22.6, 1.0), (1, 32.7, 0)):
        nook("etalage", s * 7.9, y + dy, Z_PROM, W if s < 0 else E, 1.5)       # Koor::At, a step beside the plants and the benches
    nook("fotohokje", -15.45, -21.7, Z_PROM, N, 1.25)
    nook("bed", -21.8, -3.75, Z_PROM, N, 1.3)
    nook("periscoop", SCOPE[0], SCOPE[1] - .75, Z_PROM, S, 1.15)
    nook("kussens", -20.2, -3.75, Z_PROM, N, 1.05)
    nook("draaimolen", 0, 19.6, Z_PROM, N, 1.8)
    nook("park", 0, 1.8, Z_PARK, N, 2.5)
    nook("topdek", 0, 34.6, Z_TOP, S, 2.5)
    nook("zwembad", 6.4, -79.0, Z_TOP, W, 2.2)
    nook("bubbelbad", -9.7, -74.2, Z_TOP, N, 1.6)
    nook("sapbar", 0, -44.2, Z_TOP, S, 1.6)
    nook("sportveld", 0, 114, Z_TOP, W, 4.0)
    nook("klimmuur", 0, 122.6, Z_TOP, S, 1.4)
    nook("surfen", -13.1, 40.6, Z_TOP, S, 1.4)
    nook("minigolf", 12.2, 25.4, Z_TOP, N, 2.0)
    nook("schaken", CHESS[0], CHESS[1], Z_TOP, S, 2.4)
    nook("reuzenrad", -9.6, 13.0, Z_TOP, W, 1.8)
    nook("duiktoren_3", 7.9, 52.3, 46, N, 1.3)
    nook("duiktoren_6", 17.1, 51.9, 49, N, 1.3)
    nook("duiktoren_10", 6.7, 50.5, 53, N, 1.3)
    nook("koepel", 0, -98.4, Z_TOP, N, 3.0)
    nook("brug", 0, -131.6, Z_BRIDGE, N, 2.0)
    nook("stuurwiel", 0, -134.7, Z_BRIDGE, N, 1.0)
    nook("scheepshoorn", -4.8, -134.7, Z_BRIDGE, N, 1.2)
    nook("kapitein", 4.6, -130.9, Z_BRIDGE, S, 1.5)
    nook("helidek", HELI[0], HELI[1], Z_PARK, S, 4.0)
    nook("achterdek", 0, 170.0, Z_PARK, S, 4.0)
    nook("podium", 0, 124.6, Z_PARK + .5, S, 2.5)
    nook("uitkijk", -28.6, -17.0, Z_TOP, -2.726, 2.2)
    nook("feestknop", 0, 130.35, CASING[4], S, 1.5)


def lamps():
    for y in (-30, -8, 4, 24):
        lamp(-5.5, y, 18.2, 22, WARM, 900)
        lamp(5.5, y, 18.2, 22, WARM, 900)
    lamp(SPHERE[0], SPHERE[1], SPHERE[3], 16, CYAN, 700)
    lamp(CAROUSEL[0], CAROUSEL[1], Z_PROM + 4.2, 12, AMBER, 500)
    lamp(16.5, -20, 12.4, 16, WHITE, 500)
    lamp(-15.0, -20.4, 11.5, 13, PINK, 520)
    lamp(-15.0, -14.9, 11.5, 13, CYAN, 520)
    lamp(-19.2, -2.95, 11.6, 10, WARM, 330)
    lamp(-11.8, -2.95, 11.6, 6, WARM, 150)
    lamp(-19.0, -1.1, 11.3, 4, AMBER, 70)
    lamp(12.5, 12.8, 12.4, 12, WHITE, 350)
    lamp(12.5, -3.8, 12.4, 12, WARM, 350)
    for x in (-16, 0, 16):
        lamp(x, -131, 41.4, 17, (.80, .9, 1), 520)
    for x in (-5.5, 5.5):                                    # behind the chart table, or he stands there as a black shape in its shadow
        lamp(x, -125.8, 41.2, 12, WARM, 420)
    lamp(0, -129, 24.8, 12, WHITE, 300)
    for x, y in ((-14, -104), (14, -104), (0, -124)):
        lamp(x, y, 54, 32, WARM, 2200)
    lamp(0, -106, 40.0, 14, CYAN, 900)
    lamp(0, -70, 41.3, 16, CYAN, 900)
    lamp(0, -50.5, 44.6, 12, CYAN, 300)
    lamp(11.7, 47.5, 39.6, 14, CYAN, 900)
    for x, y in ((-12, -82), (12, -82), (-12, -50), (12, -50)):
        lamp(x, y, 47.6, 22, WARM, 900)
    for x, y in ((-13, -24), (13, -24), (-13, 26), (13, 20)):
        lamp(x, y, 47.4, 20, WARM, 700)
    lamp(0, 38, 47.2, 18, WARM, 700)
    lamp(0, 64, 60.2, 20, WHITE, 1200)
    lamp(11, 84, 47, 20, AMBER, 900)
    lamp(-12, 84, 47, 20, PINK, 900)
    lamp(0, 100, 48, 18, CYAN, 700)
    for x in (-10, 10):
        lamp(x, 114, 50.5, 24, WHITE, 2200)
    lamp(0, 2, 26, 26, WARM, 900)
    lamp(0, -18, 26, 26, WARM, 900)
    lamp(0, 126, 27, 22, (1, .55, .9), 1400)
    lamp(0, 150, 27, 26, WARM, 1200)
    lamp(0, 172, 26, 22, WARM, 900)
    lamp(0, -155, 26, 26, (.7, 1, .8), 700)
    lamp(40, 14, 8.6, 22, WARM, 900)
    lamp(40, -50, 8.6, 24, WARM, 900)
    lamp(40, 60, 8.6, 24, WARM, 900)
    lamp(59, -99, 9.0, 28, WHITE, 1600)
    lamp(52.5, 27.0, 19.8, 15, WARM, 700)
    lamp(60.5, 14.0, 8.6, 15, WARM, 620)
    lamp(58.5, 1.0, 8.8, 14, WHITE, 520)
    lamp(55.0, -14.0, 9.4, 14, WARM, 560)
    lamp(62.5, -18.0, 10.6, 15, CYAN, 520)
    lamp(58.0, -5.0, 19.6, 22, CYAN, 900)
    lamp(60.0, -36.0, 20.0, 18, WARM, 700)
    lamp(30.5, -19, 12.2, 12, WHITE, 350)


OUT = ["HullBow", "HullMid", "HullStern", "Letters", "SideEA", "SideEB", "SideEC", "SideED", "SideWA", "SideWB", "SideWC", "SideWD",
       "Park", "Stern", "Boats", "DeckN", "DeckM", "DeckS", "ThingsN", "ThingsM", "ThingsS", "Slides", "SlideTower", "SlideGlass", "Dome", "DomeGlass",
       "DomeInside", "BridgeGlass", "Funnel", "WheelBase", "Rails", "DeckGlass", "Quay", "QuaySea", "QuayThings", "Terminal", "TerminalZee", "TerminalWereld", "TerminalGlass", "TerminalDak", "TerminalDraak", "TerminalLantaarn", "TerminalHal", "Gangway", "GangwayGlass", "Fore"]
IN = ["Promenade", "Toneel", "Speelhal", "Hut", "HutGlas", "Shops", "ShopGlass", "Carousel", "Bridge", "HeliHall", "Lounges", "Machine"]


def pieces():
    for n in OUT:
        PIECES.append(("SM_Ship" + n, False, 0, 0, 0, 0))
    for n in IN:
        PIECES.append(("SM_Ship" + n, True, 0, 0, 0, 0))
    # what moves has its origin on its own axis
    for x, y, z in SCHERMEN:
        PIECES.append(("SM_ShipRontgen2", False, x, y, z, 0 if x > 57 else PI / 2 * 3))
    PIECES.append(("SM_ShipStempel", False, STEMPEL[0], STEMPEL[1], STEMPEL[2] - 1.6, 0))
    for i, (x, y) in enumerate(KWALLEN):
        PIECES.append(("SM_ShipTerminalKwal%d" % i, False, x, y, terminal_top(y), 0))
    PIECES.append(("SM_ShipCarouselTop", True, CAROUSEL[0], CAROUSEL[1], Z_PROM, 0))
    x, y, r, z = WHEEL
    PIECES.append(("SM_ShipWheel", False, x, y, z, 0))
    for i in range(GONDOLAS):
        a = 2 * PI * i / GONDOLAS
        PIECES.append(("SM_ShipGondola", False, x, y + r * math.sin(a), z + r * math.cos(a), 0))
    for g in GLIDES:
        if g["lift"]:
            w = g["line"][0]
            yaw = {"lift_1": -PI / 2, "lift_2": -PI / 2, "lift_3": PI / 2, "lift_4": -PI / 2, "lift_5": PI / 2, "lift_6": 0, "lift_7": 0}[g["id"]]
            PIECES.append(("SM_ShipLiftKwal" if g["id"] == "lift_7" else "SM_ShipLift", g["id"] == "lift_4", w[0], w[1], w[2], yaw))


BALLPIT = (-20.6, 8.0, Z_TOP)      # the middle of the ball pit on the pool deck; the model is SM_BallPit of the house (Tools/house/ballen.py)


def ballpit():
    """The same walls as walls() in Tools/house/ballen.py: a rim of .46, open on the -x side; here it is turned round, open to the middle of the deck."""
    x, y, z = BALLPIT
    H, r, h, gap = 2.55, .36, .46, 1.5
    for box in ((x - H, x + H, y - H, y - H + r), (x - H, x + H, y + H - r, y + H), (x - H, x - H + r, y - H, y + H), (x + H - r, x + H, y - H, y - gap / 2), (x + H - r, x + H, y + gap / 2, y + H)):
        slab(*box, z, z + h, "ballrim")
    SOFTS.append((x - H + r, x + H - r, y - H + r, y + H - r, z, .3, .4, 5.4, 4))
    NOOKS.append(("ballenbak", x, y, z, 0., 2.4))


def deckgames():
    """The mats under the climbing wall throw him up again; the red button on the roof (sport.py, party())."""
    SOFTS.append((-6.4, 6.4, 121.35, 123.70, Z_TOP, .42, 1.4, 7.0, 3))
    slab(-.42, .42, 130.88, 131.72, CASING[4], CASING[4] + .92, "knop")
    # the terminal: her lift on the quay, the head of the dragon, the jellyfish in the middle
    NOOKS.append(("bagage", 56.0, 10.6, ZQ, -PI / 2, 1.8))
    for x, y, yaw in ((54.6, -43.2, PI / 2), (62.4, -43.2, PI / 2), (70.4, -43.2, PI / 2), (49.8, -34.6, 0.)):      # the great aquarium: anywhere along the glass
        NOOKS.append(("zeeraam", x, y, ZQ, yaw, 4.0))
    for y in (28.0, 35.0, 42.0, 49.0, 56.0, 64.0):                                       # the little world: anywhere along the long window
        NOOKS.append(("wereld", 49.7, y, ZQ, 0., 3.8))
    NOOKS.append(("incheck", BALIE[0] - 1.9, BALIE[1], ZQ, 0., 2.0))
    NOOKS.append(("kwallift", KWALLIFT[0] - 2.4, KWALLIFT[1], ZQ, 0., 1.8))
    NOOKS.append(("zeedraak", DRAAK[0] + 3.4, DRAAK[1], terminal_top(DRAAK[1]), PI, 2.0))
    NOOKS.append(("kwallen", KWALLEN[2][0] - 3.6, KWALLEN[2][1], terminal_top(KWALLEN[2][1]), 0., 2.2))


def build():
    if SLABS:
        return
    hull_slabs(); promenade_slabs(); promenade_things(); cabin_slabs(); topdeck_slabs(); topdeck_rails(); pools(); tower(); slides()
    lifts(); diving(); deck_things(); dome_slabs(); bridge_slabs(); foredeck_slabs(); stern_slabs(); park_slabs(); quay_slabs()
    boats_slabs(); doors(); nooks(); lamps(); machine_slabs(); ballpit(); deckgames(); pieces()


# ================================================================== writing the .inl
def num(v):
    s = "%.3f" % v
    s = s.rstrip("0")
    if s in ("-0.", "-.", "."):
        s = "0."
    return s


def write(path):
    out = ["// Made by Tools/ship/layout.py. Do not edit: change the layout there and run it again.",
           "// The cruise ship \"ICOON VAN DE ZEE\" at her quay. Local metres around the middle of the ship.", "#pragma once",
           '#include "IslandInside.h"', "namespace island", "{", "namespace ship_", "{"]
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
    table("Basin", "Basins", [[num((b["x0"] + b["x1"]) / 2), num((b["y0"] + b["y1"]) / 2), num((b["x1"] - b["x0"]) / 2),
                               num((b["y1"] - b["y0"]) / 2), num(b["level"]), num(b["depth"])] for b in BASINS])
    table("Glide", "Glides", [['"%s"' % g["id"], "Line%d" % i, str(len(g["line"])), num(g["speed"]), flag(g["lift"])] for i, g in enumerate(GLIDES)])
    table("Piece", "Pieces", [['"%s"' % p[0], flag(p[1])] + [num(v) for v in p[2:]] for p in PIECES])
    table("Door", "Doors", [['"%s"' % d[0]] + [num(v) for v in d[1:6]] + [str(d[6])] for d in DOORS])
    table("Lamp", "Lamps", [[num(v) for v in l] for l in LAMPS])
    table("Nook", "Nooks", [['"%s"' % n[0]] + [num(v) for v in n[1:]] for n in NOOKS])
    table("Soft", "Softs", [[num((a + b) / 2), num((c + d) / 2), num((b - a) / 2), num((d - c) / 2), num(top), num(keep), num(lift), num(most), str(kind)] for a, b, c, d, top, keep, lift, most, kind in SOFTS])
    out.append("}")
    out.append('inline constexpr Inside ShipInside{"schip",LinerX,LinerY,0.,ship_::Slabs,%d,ship_::Stairs,%d,ship_::Basins,%d,ship_::Glides,%d,'
               "ship_::Pieces,%d,ship_::Doors,%d,ship_::Lamps,%d,ship_::Nooks,%d,nullptr,0,ship_::Softs,%d};" %
               tuple(len(v) for v in (SLABS, STAIRS, BASINS, GLIDES, PIECES, DOORS, LAMPS, NOOKS, SOFTS)))
    out.append("}")
    Path(path).write_text("\n".join(out) + "\n", encoding="ascii")
    print("SHIP_LAYOUT slabs %d stairs %d basins %d glides %d pieces %d doors %d lamps %d nooks %d" %
          tuple(len(v) for v in (SLABS, STAIRS, BASINS, GLIDES, PIECES, DOORS, LAMPS, NOOKS)))


build()
if __name__ == "__main__":
    write(Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandShip.inl")
