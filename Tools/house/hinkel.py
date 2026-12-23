"""The hopscotch on the roof terrace: ten loose plates (IslandHinkel.h says where they lie; the game lights them), numbers one to nine and a sun with a face."""
import math
import numpy as np
from kit import circle, rounded
COLS = ("#e8402f", "#f5821f", "#ffcf2e", "#53b848", "#1fa7a0", "#2f9be0", "#4a62d8", "#8a55c8", "#d9549f", "#ffc21c")
# numbers as strokes in a box of .6 by 1, u to the right, v up
SIGNS = {1: [[(.12, .76), (.36, 1), (.36, 0)]], 2: [[(.08, .74), (.13, .9), (.3, 1), (.47, .92), (.53, .76), (.46, .58), (.08, 0), (.55, 0)]],
         3: [[(.08, .88), (.2, .985), (.36, .985), (.5, .88), (.5, .68), (.38, .55), (.24, .53)], [(.38, .55), (.53, .42), (.55, .22), (.43, .05), (.26, 0), (.07, .1)]],
         4: [[(.42, 0), (.42, 1), (.04, .3), (.58, .3)]], 5: [[(.5, 1), (.14, 1), (.1, .56), (.28, .63), (.46, .55), (.55, .33), (.46, .1), (.28, 0), (.07, .09)]],
         6: [[(.46, .95), (.3, 1), (.16, .86), (.07, .55), (.07, .26), (.17, .06), (.31, 0), (.47, .08), (.54, .28), (.46, .48), (.3, .56), (.12, .42)]], 7: [[(.05, 1), (.55, 1), (.24, 0)]],
         8: [[(.3 + .2 * math.sin(a), .765 + .235 * math.cos(a)) for a in np.linspace(0, math.tau, 19)], [(.3 + .255 * math.sin(a), .27 + .27 * math.cos(a)) for a in np.linspace(0, math.tau, 21)]]}
SIGNS[9] = [[(.6 - u, 1 - v) for u, v in SIGNS[6][0]]]


def smooth(p, n=4):
    """Rounder corners for the bent numbers."""
    return p if len(p) < 5 else [tuple(np.array(a) + (np.array(b) - np.array(a)) * t) for a, b in zip(p, p[1:]) for t in np.linspace(0, 1, n, endpoint=False)] + [p[-1]]


def stroke(k, pts, w, z0, z1, mat, col):
    """A flat band with round ends along points on the floor."""
    p = np.asarray(pts, float)
    for a, b in zip(p, p[1:]):
        d = b - a; l = np.linalg.norm(d)
        if l > 1e-6:
            n = np.array([-d[1], d[0]]) / l * w / 2; k.prism([a - n, b - n, b + n, a + n], z0, z1, mat, col, bottom=False)
    for a in p:
        k.prism(circle(a[0], a[1], w / 2, 16), z0, z1, mat, col, bottom=False)


def build(P):
    h = .45
    for i in range(9):                                                                  # who comes from the glass room looks along +y: right is -x
        k = P.part("Hinkel%d" % i); k.prism(rounded(-h, h, -h, h, .10, 6), -.004, .009, "Satin", "#fbf8f0", b=.004, bottom=False)
        k.prism(rounded(-h + .045, h - .045, -h + .045, h - .045, .07, 6), .004, .014, "Gloss", COLS[i], b=.002, bottom=False)
        for s in SIGNS[i + 1]:
            stroke(k, [(-(u - .3) * .62, (v - .5) * .58) for u, v in s], .085, .010, .0165, "Plain", "#ffffff")
    k = P.part("Hinkel9"); n = 14
    for j in range(n):                                                                   # rays, long and short
        a = math.tau * j / n; r = .80 if j % 2 else .72; k.prism([(.56 * math.cos(a - .17), .56 * math.sin(a - .17)), (r * math.cos(a), r * math.sin(a)), (.56 * math.cos(a + .17), .56 * math.sin(a + .17))], -.004, .012, "Gloss", "#ff8a1c", b=.002, bottom=False)
    k.prism(circle(0, 0, .60, 48), -.004, .012, "Satin", "#fbf8f0", b=.003, bottom=False); k.prism(circle(0, 0, .565, 48), .004, .016, "Gloss", COLS[9], b=.002, bottom=False)
    for s in (-1, 1):
        k.prism([(s * .19 + .070 * math.cos(a), .10 + .105 * math.sin(a)) for a in np.linspace(0, math.tau, 24, endpoint=False)], .010, .0185, "Plain", "#20242c", bottom=False)
        k.prism(circle(s * .19 - .022, .145, .026, 12), .012, .0205, "Plain", "#ffffff", bottom=False); k.prism(circle(s * .33, -.06, .075, 20), .010, .018, "Plain", "#ff7d6a", bottom=False)
    stroke(k, [(.22 * math.sin(a), .02 - .25 * math.cos(a)) for a in np.linspace(-.95, .95, 15)], .045, .010, .0185, "Plain", "#8a3a10")
