"""The plan of the space station and the moon: numbers that the models (ruimte.py, maan.py) and the game (IslandRuimte.inl) share.
Metres from the middle of the station (x east, y south, z up), and from the middle of the walking ground of the moon. python3 ruimteplan.py writes IslandRuimte.inl."""
import math
from pathlib import Path
import numpy as np
WALL = .5
# rooms: balls (middle, inner radius) and tubes (from, to, inner radius)
BALLS = dict(hal=(0, 0, 0, 6.6), koepel=(-28, 0, -1.5, 6.2), tuin=(29, 0, 1.0, 7.2), speel=(0, 25, 0, 6.4), kajuit=(0, -22, 0, 5.2))
TUBES = [(-24, 0, 0, 24, 0, 0, 3.2), (0, -19, 0, 0, 21, 0, 3.0)]
# doors to the outside: tubes that go through the wall, with a skin of light in them
DOORS = [(0, -25.5, 0, 0, -32, 0, 1.75), (0, 0, 5.2, 0, 0, 10.4, 1.75), (0, 30, 0, 0, 35.5, 0, 1.75)]
# solid boxes: middle, half sizes. The long truss with its wings, its struts, the ground of the garden, the table and the bunks.
BOXES = [(0, 0, 17, 60, 1.1, 1.1), (-45, 11.5, 17, 12, 9.5, .14), (-45, -11.5, 17, 12, 9.5, .14), (45, 11.5, 17, 12, 9.5, .14), (45, -11.5, 17, 12, 9.5, .14),
         (-14, 0, 9.9, .35, .35, 6.6), (14, 0, 9.9, .35, .35, 6.6), (29, 0, -5.0, 6.5, 6.5, 1.6), (0, 0, -7.4, 1.75, 1.75, .7), (0, 0, -11.1, 1.1, 1.1, 3.0)]
# what floats: kind, x, y, z, radius
THINGS = [("Ball", 0, 24, 1.5, .55), ("Ball", 2, 27, -1, .42), ("Bear", -1.8, 23, -.6, .46), ("Banana", 1.4, 22.5, 1.8, .34), ("Cube", -2.4, 26.5, 1.4, .36), ("Cube", 2.6, 24.2, .6, .36),
          ("Star", 0, 27.6, 2.4, .40), ("Water", 27.4, 1.6, 2.6, .52), ("Water", 30.6, -2.2, 1.0, .40), ("Water", 29.5, 2.8, .2, .30), ("Duck", 31.4, .8, 3.4, .30),
          ("Book", 1.2, -21, 1.2, .30), ("Bear", -1.4, -22.6, -.8, .46), ("Banana", -.4, -20.4, 1.9, .34), ("Helper", 20, 30, 4, 1.15), ("Helper", -22, -26, -6, 1.15)]
SLEDGE = (0., -39., 0.)
# the moon: craters (x, y, radius, depth)
ROUND, EDGE = 420., 185.
CRATERS = [(-52, 38, 26, 6.5), (46, 30, 17, 4.6), (38, -48, 23, 5.8), (-40, -46, 14, 3.8), (-96, -14, 19, 5.2), (4, 78, 15, 4.0), (92, -8, 21, 5.6), (-20, -98, 24, 6.0), (70, 92, 27, 7.0),
           (-104, 82, 22, 5.6), (-118, -92, 26, 6.4), (112, -92, 24, 6.0), (18, 26, 5, 1.3), (-18, 14, 4, 1.1), (-22, -20, 6, 1.5), (24, -18, 4.5, 1.2), (-6, 42, 6, 1.5), (62, -14, 6, 1.6),
           (-70, -4, 7, 1.8), (20, -74, 7, 1.8), (138, 40, 20, 5.0), (-146, 30, 18, 4.6), (28, 142, 21, 5.2), (52, -140, 19, 5.0), (-62, 128, 17, 4.4)]
HOLES = [(-52, 38), (-44, 33), (-59, 31), (-61, 42), (-46, 47), (-54, 51), (-38, 41), (-66, 36), (-51, 25), (-40, 25), (-57, 60)]


def ground(x, y):
    """The height of the moon's ground, seen from its middle. x, y: arrays."""
    x, y = np.asarray(x, float), np.asarray(y, float)
    r2 = x * x + y * y
    z = np.sqrt(np.maximum(ROUND ** 2 - r2, 1.)) - ROUND
    z = z + .55 * np.sin(x / 13.1 + 1.) * np.cos(y / 16.7) + .22 * np.sin(x / 5.3 + y / 7.9) * np.cos(y / 6.1 - .7)
    for a, b, r, d in CRATERS:
        q = np.hypot(x - a, y - b) / r
        bowl = np.where(q < 1., -d * (1. - q * q) ** 1.35 if True else 0., 0.) if np.ndim(q) else (-d * (1 - q * q) ** 1.35 if q < 1 else 0.)
        z = z + bowl + d * .30 * np.exp(-((q - 1.06) / .20) ** 2)
    for a, b in HOLES:                                              # the mouth of every mouse hole: a dip with a little rim
        q = np.hypot(x - a, y - b) / 1.05
        z = z - .45 * np.maximum(0., 1 - q * q) + .13 * np.exp(-((q - 1.18) / .22) ** 2)
    return z


def ground_(x, y):
    with np.errstate(invalid="ignore"):
        return np.nan_to_num(ground(x, y))


if __name__ == "__main__":
    f = lambda v: "%g" % v
    row = lambda t: "{" + ",".join(f(v) for v in t) + "}"
    out = ["// Made by Tools/werf/ruimteplan.py. Do not edit: change the plan there and run it again.", "namespace island::ruimte_", "{",
           "inline constexpr double Wall=%g;" % WALL,
           "inline constexpr double Balls[][4]={%s};" % ",".join(row(b) for b in BALLS.values()),
           "inline constexpr double Tubes[][7]={%s};" % ",".join(row(t) for t in TUBES),
           "inline constexpr double Doors[][7]={%s};" % ",".join(row(t) for t in DOORS),
           "inline constexpr double Boxes[][6]={%s};" % ",".join(row(t) for t in BOXES),
           "struct Home { int kind; double x,y,z,r; };",
           "inline constexpr Home Homes[]={%s};" % ",".join("{%d,%s}" % ("Ball Bear Banana Water Book Cube Star Duck Helper".split().index(t[0]), ",".join(f(v) for v in t[1:])) for t in THINGS),
           "inline constexpr double SledgeAt[3]={%s};" % ",".join(f(v) for v in SLEDGE),
           "inline constexpr double Craters[][4]={%s};" % ",".join(row(t) for t in CRATERS),
           "inline constexpr double Holes[][2]={%s};" % ",".join(row(t) for t in HOLES),
           "// For the test: the same ground in both languages.",
           "inline constexpr double Probe[][3]={%s};" % ",".join(row((x, y, round(float(ground_(np.array([x]), np.array([y]))[0]), 5))) for x, y in ((0, 0), (12, -7), (-52, 38), (-30, 38), (46, 47), (100, 60), (-150, -40), (18, 27), (-44, 33.4), (-59, 32.2))), "}", ""]
    p = Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandRuimte.inl"
    p.write_text("\n".join(out), encoding="utf8")
    print(p, "written")
