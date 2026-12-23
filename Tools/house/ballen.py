"""The ball pit: a padded rim full of balls as big as his head. One stands beside the trampoline, one on the pool deck of the ship.
Origin: the middle of its floor. The balls that fly when he jumps in are single ones (Bal0..5), thrown by IslandBallen.cpp."""
import math
import numpy as np
from kit import lin, mix, shade
from plan import *

PI = math.pi
HALF, RIM, HIGH, FILL, R = 2.55, .36, .46, .40, .09           # half its size outside, the rim, how high; the balls lie up to FILL; one ball
GAP = 1.5                                                       # the way in, on the -x side
COLS = ("#e2262c", "#fdb515", "#1f7fd0", "#35a24a", "#f07818", "#8a4fc0")


def build(P):
    k = P.part("BallPit")
    s = HALF - RIM / 2
    k.box(-HALF + .02, HALF - .02, -HALF + .02, HALF - .02, -.06, .03, "Plain", "#2a5f9a", 0)
    # four padded walls in four colours, with round corners, a lower one where he walks in
    def pad(x0, x1, y0, y1, z1, c):
        k.cushion((x0 + x1) / 2, (y0 + y1) / 2, z1 / 2 - .02, x1 - x0, y1 - y0, z1 + .04, "Leather", c, .09, .012, piping="#f6f3ea")
    n = 3
    for i in range(n):
        a, b = -HALF + RIM + (2 * HALF - 2 * RIM) * i / n, -HALF + RIM + (2 * HALF - 2 * RIM) * (i + 1) / n
        pad(a, b, -HALF, -HALF + RIM, HIGH, COLS[(i * 2) % 6]); pad(a, b, HALF - RIM, HALF, HIGH, COLS[(i * 2 + 3) % 6]); pad(HALF - RIM, HALF, a, b, HIGH, COLS[(i * 2 + 1) % 6])
    for q in (-1, 1):
        pad(-HALF, -HALF + RIM, *sorted((q * GAP / 2, q * (HALF - RIM))), HIGH, COLS[2 if q < 0 else 0])
        for p in (-1, 1):                                       # soft towers on the corners, each with a ball on top
            x, y = p * s, q * s
            k.lathe([(.23, -.05), (.24, .02), (.24, HIGH + .22), (.2, HIGH + .27), (0, HIGH + .29)], "Leather", COLS[(p + 2 * q + 6) % 6], 36, x=x, y=y)
            k.ball(x, y, HIGH + .40, .15, mat="Gloss", col=COLS[(p + 2 * q + 9) % 6], n=26, m=14)
    pad(-HALF, -HALF + RIM, -GAP / 2, GAP / 2, .17, COLS[1])
    # the balls that lie still: close together, two layers of them are seen
    g = np.random.default_rng(22); W = HALF - RIM - .02; step = R * 1.93; rows = int(2 * W / (step * .87))
    for layer in range(2):
        for j in range(rows):
            y = -W + R + j * (2 * W - 2 * R) / (rows - 1); m = int((2 * W - 2 * R) / step) + 1 - (j % 2)
            for i in range(m):
                x = (i - (m - 1) / 2) * step + (layer * step / 2); 
                if abs(x) > W - R * .7:
                    continue
                k.ball(x + g.normal(0, .012), y + g.normal(0, .012), FILL - R + (.0 if layer == 0 else -.115) + g.uniform(-.03, .035), R, mat="Gloss", col=COLS[int(g.integers(6))], n=12, m=7)
    for i, c in enumerate(COLS):
        b = P.part("Bal%d" % i); b.ball(0, 0, 0, R, mat="Gloss", col=c, n=18, m=12)
    # the one in his garden
    x, y, z = PLACE
    P.slab(x - HALF, x + HALF, y - HALF, y + HALF, -.5, 0., "ball pit")
    walls(P.slab, x, y, 0.); P.soft(x - HALF + RIM, x + HALF - RIM, y - HALF + RIM, y + HALF - RIM, 0., "ballen")
    P.nook("ballenbak", x, y, 0., 0, 2.4)
    f = P.mesh("Garden")                                        # a rubber mat all round, so that it does not lie bare on the grass
    f.box(x - HALF - .5, x + HALF + .5, y - HALF - .5, y + HALF + .5, -.10, -.045, "Plain", "#3f6fae", .01)
    for i in range(10):
        a = -HALF - .25 + (2 * HALF + .5) * i / 9
        for u, v in ((a, -HALF - .25), (a, HALF + .25), (-HALF - .25, a), (HALF + .25, a)):
            f.lathe([(.09, -.046), (.09, -.0425), (0, -.0425)], "Plain", COLS[i % 6], 18, x=x + u, y=y + v)


PLACE = (28.9, 38., 0.)


def walls(slab, x, y, z):
    """What he bumps against: the rim; the low side he steps over."""
    H, r = HALF, RIM
    slab(x - H, x + H, y - H, y - H + r, z, z + HIGH, "rim"); slab(x - H, x + H, y + H - r, y + H, z, z + HIGH, "rim"); slab(x + H - r, x + H, y - H, y + H, z, z + HIGH, "rim")
    slab(x - H, x - H + r, y - H, y - GAP / 2, z, z + HIGH, "rim"); slab(x - H, x - H + r, y + GAP / 2, y + H, z, z + HIGH, "rim")
