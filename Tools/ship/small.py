"""What the game moves: the leaf of the sliding doors and the cabin of the lifts."""
import math
import numpy as np
import layout as L
from kit import *
import atlas


def make(parts, origins):
    # door leaf, 2.5 m wide along y, 3.5 m high, origin at the middle of its foot; looks the same from both sides
    t = parts["Door"]
    w, h = 1.25, 3.46
    t.box(-.05, .05, -w, -w + .11, 0, h, "gloss", "#2f9fd0", .02)
    t.box(-.05, .05, w - .11, w, 0, h, "gloss", "#2f9fd0", .02)
    t.box(-.05, .05, -w, w, 0, .30, "gloss", "#2f9fd0", .02)
    t.box(-.05, .05, -w, w, h - .13, h, "gloss", "#2f9fd0", .02)
    t.sheet([[(0, -w + .1, .28), (0, w - .1, .28)], [(0, -w + .1, h - .12), (0, w - .1, h - .12)]], "glass", "#dcf2fa", flip=False)
    for s in (-1, 1):
        t.box(*sorted((s * .004, s * .012)), -w + .1, w - .1, 1.02, 1.12, "gloss", "#f7f9fa", 0)
        t.box(*sorted((s * .004, s * .012)), -w + .1, w - .1, 1.18, 1.23, "gloss", "#fdc51c", 0)
        t.pipe([(s * .05, w - .25, .95), (s * .11, w - .25, .98), (s * .11, w - .25, 1.62), (s * .05, w - .25, 1.65)], .022, "steel", WHITE, 8)
    # lift: glass at two sides, open at the two others, light in floor and ceiling
    t = parts["Lift"]
    r, h = 1.22, 2.9
    t.plate(rrect(-r, r, -r, r, .12, 4), (), .0, .16, "rubber", "#2f87c4")
    t.wall(rrect(-r - .01, r + .01, -r - .01, r + .01, .12, 4), -.10, -.05, "lamp", rgb("#7fdcff"))
    c = circle(0, 0, .80, 36)
    t.plate(c, (), .006, 0, "paint", "#f7f9fa")
    t.plate(circle(0, 0, .70, 36), (), .008, 0, "rubber", "#14457f")
    for s in (-1, 1):                                         # up and down
        o = np.array([(-.22, .10), (.22, .10), (0, .46)]) * [1, s]
        t.plate(o if area(o) > 0 else o[::-1], (), .011, 0, "paint", "#fdc51c")
    for x in (-1, 1):
        for y in (-1, 1):
            t.box(x * (r - .06) - .05, x * (r - .06) + .05, y * (r - .06) - .05, y * (r - .06) + .05, 0, h, "gloss", "#f4f6f7", .02)
    t.plate(rrect(-r, r, -r, r, .12, 4), (), h + .16, .16, "gloss", "#f4f6f7")
    t.plate(circle(0, 0, .55, 28)[::-1], (), h - .012, 0, "lamp", rgb("#fff2d8"), under=False)
    n = len(circle(0, 0, .55, 28))
    for s in (-1, 1):
        y = s * (r - .05)
        t.sheet([[(-r + .1, y, .05), (r - .1, y, .05)], [(-r + .1, y, h), (r - .1, y, h)]], "glass", "#dcf2fa", flip=s > 0)
        t.pipe([(-r + .12, y - s * .08, .95), (r - .12, y - s * .08, .95)], .028, "steel", WHITE, 8)
        t.box(-r + .05, r - .05, y - .03, y + .03, .04, .14, "gloss", "#f4f6f7", .01)
    # panel with the knobs
    t.box(-.16, .16, r - .17, r - .10, .95, 1.75, "gloss", "#14457f", .02)
    for k, c in enumerate(("#fdc51c", "#57b947", "#ff8ab8", "#7fdcff")):
        t.cyl((0, r - .17, 1.12 + k * .15), (0, r - .20, 1.12 + k * .15), .05, "lamp", rgb(c), 14)


DONE = {"front"}
