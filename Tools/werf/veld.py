"""The paint on the ground of the airfield: the runways with their numbers, the taxiway, the stands. Sheets a centimetre above the floor in the paint that wears
through (slot lijn<floor>). Two runways: VerfBaan0 round (-187,0), VerfBaan1 round (462,0); VerfTaxi and VerfPlaat in the same frame as VerfBaan1."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
loose("VerfBaan0", "VerfBaan1", "VerfTaxi", "VerfPlaat")
WHITE, YELLOW, RED, INK_ = "#f4f4ee", "#f6b817", "#d8301f", "#17191c"
E = PI / 2                           # read by whoever looks east; -E: west


def pijl(p, x, y, z, heading, size, mat, col):
    """An arrow head (chevron) that points along `heading`."""
    c, s = math.cos(heading), math.sin(heading)
    for k in (-1, 1):
        a, b = np.array([0, 0]), np.array([-1.0, k * .9]) * size
        w = .20 * size
        o = np.array([a, a + [-w * 1.5, 0], b + [-w * 1.5, 0], b])
        flatten(p, np.column_stack([x + o[:, 0] * c - o[:, 1] * s, y + o[:, 0] * s + o[:, 1] * c]), z, mat, col)


def baan(half, slot, exits=()):
    """A runway along x with its middle at 0: 38 m wide, `half` long to each side."""
    p = Part()
    z = .012
    for s in (-1, 1):
        strook(p, -half, half, s * 17.3 - .45, s * 17.3 + .45, z, slot, WHITE)
        for i in range(12):                                             # piano keys: six on each side of the middle
            y = (i - 5.5) * 2.55 + (.55 if i > 5 else -.55)
            a = s * (half - 3.5)
            strook(p, min(a, a - s * 22), max(a, a - s * 22), y - .85, y + .85, z, slot, WHITE)
        cijfers(p, "09" if s < 0 else "27", s * (half - 36), 0, z, 13.0, slot, WHITE, E if s < 0 else -E, 1.25)
        for i in (-1, 1):                                               # where to put it down
            strook(p, min(s * (half - 92), s * (half - 70)), max(s * (half - 92), s * (half - 70)), i * 7.5 - 2.2, i * 7.5 + 2.2, z, slot, WHITE)
            for k in range(3):
                strook(p, min(s * (half - 58), s * (half - 47)), max(s * (half - 58), s * (half - 47)), i * (6.6 + k * 2.6) - .7, i * (6.6 + k * 2.6) + .7, z, slot, WHITE) if half > 140 else None
    x = np.arange(-half + 48, half - 47, 20.0)
    for a in x:
        strook(p, a, a + 11, -.42, .42, z, slot, WHITE)
    for s in (-1, 1):                                                   # chevrons on the last metres
        for k in range(1):
            pijl(p, s * (half - 1.2), 0, z, 0 if s < 0 else PI, 1.6, slot, YELLOW)
    return p


def boog(a, b, c, r):
    """From a round the corner b to c."""
    a, b, c = map(lambda v: np.asarray(v, float), (a, b, c))
    u, v = unit(a - b), unit(c - b)
    ang = math.acos(np.clip(u @ v, -1, 1))
    cut = r / math.tan(ang / 2)
    p0, p1 = b + u * cut, b + v * cut
    m = b + unit(u + v) * r / math.sin(ang / 2)
    t0 = math.atan2(*(p0 - m)[::-1])
    dt = math.remainder(math.atan2(*(p1 - m)[::-1]) - t0, 2 * PI)
    t = t0 + dt * np.linspace(0, 1, 15)
    return np.vstack([a, np.column_stack([m[0] + r * np.cos(t), m[1] + r * np.sin(t)]), c])


O = 462.0                            # what the taxiway and the apron are measured from
TURN, STAND_X, STAND_Y = 572.0 - O, 496.57 - O, -57.3


def taxi():
    p = Part()
    z, m = .012, "lijntaxi"
    lijn(p, [(-124, -27), (124, -27)], .32, z, m, YELLOW)
    lijn(p, boog((TURN - 22, -27), (TURN, -27), (TURN, -19.6), 7.3), .30, z, m, YELLOW)
    for s in (-1, 1):
        lijn(p, [(-124, -27 + s * 7.9), (124, -27 + s * 7.9)], .18, z, m, YELLOW) if s < 0 else None
        lijn(p, [(-124, -27 + s * 8.0 - s * .55), (124, -27 + s * 8.0 - s * .55)], .18, z, m, YELLOW) if s < 0 else None
    # the line where a plane waits for the runway: two whole ones and two broken ones, with a red board before it
    for x0, x1 in ((-124, TURN - 9), (TURN + 9, 124)):
        lijn(p, [(x0, -19.35), (x1, -19.35)], .20, z, m, WHITE)
    for k, dash in ((0, None), (1, None), (2, (.9, .9)), (3, (.9, .9))):
        lijn(p, [(TURN - 8.4, -21.6 + k * .55), (TURN + 8.4, -21.6 + k * .55)], .26, z, m, YELLOW, dash)
    strook(p, TURN - 6.6, TURN - 1.4, -25.6, -22.9, z, m, RED)
    cijfers(p, "09-27", TURN - 4.0, -24.2, z + .004, 1.75, m, WHITE, PI, 1.1)
    strook(p, TURN + 1.4, TURN + 4.4, -25.6, -22.9, z, m, INK_)
    cijfers(p, "A", TURN + 2.9, -24.2, z + .004, 1.9, m, YELLOW, PI, 1.1)
    for x in (-100, -52, 0, 62):
        pijl(p, x, -27, z + .003, 0, 1.5, m, YELLOW)
    # into the stand
    lijn(p, boog((STAND_X + 24, -27), (STAND_X, -27), (STAND_X, -35.6), 8.3), .30, z, m, YELLOW)
    lijn(p, boog((STAND_X - 24, -27), (STAND_X, -27), (STAND_X, -35.6), 8.3), .22, z, m, YELLOW, (1.2, 1.0))
    return p


def taxi0():
    """The taxiway of the first runway, round (-187,-27): 218 m long, with a way onto the runway at both ends."""
    p = Part()
    z, m = .012, "lijntaxi"
    lijn(p, [(-109, 0), (109, 0)], .32, z, m, YELLOW)
    for k in (-7.9, -7.35):
        lijn(p, [(-109, k), (109, k)], .18, z, m, YELLOW)
    for x in (-92, 92):
        s = 1 if x > 0 else -1
        lijn(p, boog((x - s * 22, 0), (x, 0), (x, 7.4), 7.3), .30, z, m, YELLOW)
        for k, dash in ((0, None), (1, None), (2, (.9, .9)), (3, (.9, .9))):
            lijn(p, [(x - 8.4, 5.4 + k * .55), (x + 8.4, 5.4 + k * .55)], .26, z, m, YELLOW, dash)
        strook(p, x - 6.6, x - 1.4, 1.4, 4.1, z, m, RED)
        cijfers(p, "09-27", x - 4.0, 2.8, z + .004, 1.75, m, WHITE, PI, 1.1)
    for x in (-60, -20, 20, 60):
        pijl(p, x, 0, z + .003, 0, 1.5, m, YELLOW)
    return p


def plaat():
    p = Part()
    z, m = .012, "lijnplaat"
    x, y = STAND_X, STAND_Y
    # the stand of the plane: the line it rolls in on, where each wheel stops, a red edge nothing may cross, and hatching under the bridge
    lijn(p, [(x, -35.5), (x, y - 16.5)], .30, z, m, YELLOW)
    lijn(p, [(x, -35.5), (x, y - 8.2)], .52, z - .004, m, INK_)
    for k in (-1.2, 0, 1.2):
        strook(p, x - 1.5, x + 1.5, y - 8.72 + k - .14, y - 8.72 + k + .14, z + .002, m, YELLOW if k else WHITE)
    cijfers(p, "1", x + 3.6, y - 8.6, z, 3.4, m, YELLOW, 0, 1.15)
    o = np.array([(-15.5, -37.4), (15.5, -37.4), (15.5, -58), (6.0, -75.5), (-6.0, -75.5), (-15.5, -66)]) + [x, 0]
    lijn(p, o, .30, z, m, RED, None, True)
    lijn(p, o * [1, 1] + [.0, .0], .30, z + .002, m, WHITE, (1.6, 3.2), True)
    b0, b1 = x - 21.6, x - 7.4                                          # below the bridge
    for k in np.arange(b0, b1 - 1.0, 1.7):
        flatten(p, [(k, -61.4), (k + .55, -61.4), (k + 3.0, -66.4), (k + 2.45, -66.4)], z, m, RED)
    lijn(p, [(b0, -61.3), (b1 + 1.6, -61.3), (b1 + 1.6, -66.5), (b0, -66.5)], .24, z, m, RED, None, True)
    # where the carts drive: a street of their own with a broken middle, and a zebra to the plane
    for yy in (-36.6, -43.3):
        lijn(p, [(-64, yy), (x - 17, yy)], .15, z, m, WHITE)
        lijn(p, [(x + 17, yy), (72, yy)], .15, z, m, WHITE) if yy > -40 else None
        lijn(p, [(x - 17, yy), (x + 17, yy)], .15, z, m, WHITE, (1.0, 1.0))
    lijn(p, [(-64, -39.8), (72, -39.8)], .13, z, m, WHITE, (2.4, 2.4))
    for k in range(8):
        strook(p, -28 + k * 1.0, -27.45 + k * 1.0, -43.2, -36.7, z + .002, m, WHITE)
    cijfers(p, "BAGAGE", -14, -41.6, z, 1.5, m, WHITE, E, 1.5)
    cijfers(p, "STOP", x - 19.5, -38.1, z, 1.3, m, WHITE, E, 1.7)
    strook(p, x - 17.6, x - 17.1, -43.1, -39.9, z, m, WHITE)
    # parking places for carts and steps, west of the hall
    for k in range(6):
        lijn(p, [(-86 + k * 3.4, -52), (-86 + k * 3.4, -46)], .14, z, m, WHITE)
    lijn(p, [(-86, -52), (-86 + 5 * 3.4, -52)], .14, z, m, WHITE)
    # footprints of light blue: the way to the plane, for whoever cannot read
    way = np.array([(-22.0, -50.6), (-14, -49.6), (-4, -48.6)])
    # behind the deck: the round of the fuel lorry
    lijn(p, [(74, -49.5), (125, -49.5)], .16, z, m, YELLOW, (2.0, 2.0))
    lijn(p, [(84, -70.8), (127, -70.8)], .16, z, m, YELLOW, (2.0, 2.0))
    for k in np.arange(92, 112, 2.0):
        flatten(p, [(k, -74.4), (k + .6, -74.4), (k + 1.8, -76.4), (k + 1.2, -76.4)], z, m, YELLOW)
    lijn(p, [(91, -74.2), (113, -74.2), (113, -76.6), (91, -76.6)], .2, z, m, YELLOW, None, True)
    # the scales: feet and paws walk towards them
    return p


def stand2():
    """The stand of the big business jet and of the jumbo (south side), round (546,55)."""
    p = Part()
    z, m = .012, "lijnplaat"
    a = PI + .34
    d = np.array([math.cos(a), math.sin(a)])
    at = np.array([505 - 546.0, 36 - 55.0])
    lijn(p, [at - d * 9, at + d * 22], .30, z, m, YELLOW)
    cijfers(p, "2", *(at - d * 14 + [0, 3.0]), z, 3.0, m, YELLOW, a + PI / 2, 1.15)
    j = np.array([562 - 546.0, 56 - 55.0])
    b = PI + .45
    e = np.array([math.cos(b), math.sin(b)])
    lijn(p, [j - e * 20, j + e * 34], .34, z, m, YELLOW)
    cijfers(p, "3", *(j - e * 26), z, 3.6, m, YELLOW, b + PI / 2, 1.15)
    n = np.array([-e[1], e[0]])
    for k in (-1, 0, 1):
        strook(p, *(sorted((j + e * 14)[0] + np.array([-1.6, 1.6]))), *(sorted((j + e * 14)[1] + k * 1.4 + np.array([-.16, .16]))), z + .002, m, WHITE)
    lijn(p, [(-64, -34.6), (64, -34.6), (64, 34.6), (-64, 34.6)], .24, z, m, RED, None, True)
    return p


loose("VerfStand2", "VerfTaxi0")


def foto(obs, out, put):
    for n, col, y0, y1 in (("a", "#3b3c40", -19, 19), ("b", "#46474b", -35.5, -19), ("c", "#8b8980", -80, -35.5)):
        to_blender(Part().box(-170, 170, y0, y1, -.2, 0, "stone", col, 0), "grond" + n, material)
    for n in ("VerfBaan1", "VerfTaxi", "VerfPlaat"):
        put(n, 0, 0, .01)
    stage(0)
    beeld(out / "v1.png", (34, 60, 120), (34, -25, 0), 24, (1500, 900))
    beeld(out / "v2.png", (-175, 4, 14), (-100, 0, 0), 28)
    beeld(out / "v3.png", (-10, -40, 9), (40, -58, 0), 26)
    beeld(out / "v4.png", (96, -40, 9), (112, -18, 0), 26)


if __name__ == "__main__":
    go(dict(VerfBaan0=lambda: baan(125, "lijnbaan0"), VerfBaan1=lambda: baan(160, "lijnbaan1"), VerfTaxi=taxi, VerfTaxi0=taxi0, VerfPlaat=plaat, VerfStand2=stand2), foto)
