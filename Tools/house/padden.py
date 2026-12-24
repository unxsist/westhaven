"""The singing toadstools beside the garden path: eight of them, a ladder of notes from low to high in the colours of the rainbow. He jumps on one and it throws him up with its
own note; whoever goes along the row plays a tune (IslandPaddoShow.cpp). After dark their dots and the light under their hats show the way to the tree house.
Each stands on its origin and looks along +x, with a face."""
import math
import numpy as np
from kit import lin, shade
from plan import *

PI, TAU = math.pi, 2 * math.pi
COLS = ["#e6392e", "#ff8a1f", "#ffc928", "#5fbf3f", "#18b3a6", "#2f8df0", "#7a55d8", "#ee4f9c"]
FIRST, LAST = (5.2, 31.2), (-9.4, 35.7)                    # beside the stepping stones, on the side of the house
GRASS = -.08


def place(i):
    """x, y, how high, how wide his hat."""
    t = i / 7
    s = .34 * (-1) ** i
    return FIRST[0] + (LAST[0] - FIRST[0]) * t + s * .29, FIRST[1] + (LAST[1] - FIRST[1]) * t + s, .60 + .045 * i, .60 - .012 * i


def toadstool(k, col, h, R, seed):
    g = np.random.default_rng(40 + seed)
    r = .19 + .010 * seed
    top, low = h, h - .30
    # stem: chubby below, a frill under the hat
    k.lathe([(0, 0), (r * 1.25, 0), (r * 1.34, .05), (r * 1.22, .14), (r * 1.0, low - .10), (r * .96, low + .03)], "Satin", "#fff3de", 40, 50)
    k.lathe([(r * .96, low - .10), (r * 1.42, low - .155), (r * 1.46, low - .14), (r * 1.02, low - .05)], "Satin", "#ffe3bd", 40, 50)
    # hat: broad and nearly flat on top, for he stands on it
    a = np.linspace(0, PI / 2, 15)
    dome = [(R * math.cos(v) ** .60, low + (top - low) * math.sin(v) ** .92) for v in a]
    dome[-1] = (0, top)
    k.lathe([(R * .93, low - .045), (R * .99, low - .03)] + dome, "Lak", col, 56, 60)
    k.lathe([(R * .93, low - .045), (r * 1.0, low + .02), (r * .9, low + .03)][::-1], "Strip", (1., .80, .52), 56, 30)       # the light under the hat
    for i in range(18):                                       # gills
        v = TAU * i / 18
        with k.at(0, 0, 0, v):
            k.box(r * 1.05, R * .90, -.006, .006, low - .052, low - .01, "Satin", "#ffe9c8", .002)

    def on(rr, v, s):                                        # a dot that lies on the hat
        i = max(1, next((n for n in range(len(dome)) if dome[n][0] <= rr), len(dome) - 1))
        p, q = dome[i - 1], dome[i]
        f = (p[0] - rr) / max(1e-6, p[0] - q[0])
        z = p[1] + (q[1] - p[1]) * f
        with k.at(rr * math.cos(v), rr * math.sin(v), z, v):
            if rr < R * .55:
                k.ball(0, 0, 0, s, s, .016, mat="Lamp", col=(1., .93, .78), n=18, m=8)
            else:
                k.ball(0, 0, 0, .030, s, s, mat="Lamp", col=(1., .93, .78), n=18, m=8)
    for i in range(5):
        on(R * .90, TAU * (i + 1) / 6 + g.uniform(-.08, .08), .050 + .012 * (i % 2))
    for i in range(4):
        on(R * .46, TAU * i / 4 + .4 + g.uniform(-.2, .2), .062 - .010 * (i % 2))
    # the face, on the front of the hat: two big eyes, red cheeks and a smile. He sees it from above, so it stands high
    def skin(v, z):                                          # how far out the hat is at that height
        q = np.array(dome)
        return float(np.interp(z, q[:, 1], q[:, 0])) * 1.0
    z = low + .105
    for s in (-1, 1):
        v = s * .19
        f = skin(v, z) - .006
        k.ball(f * math.cos(v), f * math.sin(v), z, .022, .040, .056, mat="Gloss", col="#1b1714", n=20, m=12, yaw=v)
        k.ball((f + .019) * math.cos(v - .02), (f + .019) * math.sin(v - .02), z + .024, .008, .013, .016, mat="Satin", col="#ffffff", n=10, m=7)
        w = s * .40
        f = skin(w, z - .045) - .004
        k.ball(f * math.cos(w), f * math.sin(w), z - .045, .010, .040, .024, mat="Satin", col="#ffd3c4", n=16, m=8, yaw=w)
    m = []
    for v in np.linspace(-.115, .115, 11):
        q = z - .038 - .030 * math.cos(v / .115 * PI / 2)
        f = skin(v, q) + .004
        m.append((f * math.cos(v), f * math.sin(v), q))
    k.tube(m, .0085, "Gloss", "#1b1714", 8)


def build(P):
    for i, col in enumerate(COLS):
        x, y, h, R = place(i)
        toadstool(P.part("Paddo%d" % i), col, h, R, i)
        z = GRASS + h
        P.slab(x - .40, x + .40, y - .40, y + .40, -.5, z, "toadstool")
        P.soft(x - .52, x + .52, y - .52, y + .52, z, "paddo")
    P.lamp(-2.4, 33.0, .9, 8., 34., (1., .74, .46))
    P.lamp(4.0, 31.6, .9, 7., 26., (1., .74, .46))
