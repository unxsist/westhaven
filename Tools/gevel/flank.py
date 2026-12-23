"""What dresses a bare side wall: windows that sit ON the wall in a frame of their own (a room and somebody behind them), small balconies, ivy, a downpipe, a stair
for the cat, a garden of pots, and big paintings. The game chooses and places them (IslandFlank): x = 0 is the middle, z = 0 the lower edge, the wall is y = 0."""
import math
from bouw import *


def glad(pts, n=7, dicht=True):
    """A smooth line through these points."""
    P = np.array(pts, float)
    m = len(P)
    uit = []
    for i in range(m if dicht else m - 1):
        a, b, c, d = (P[(i + k) % m] if dicht else P[min(max(i + k, 0), m - 1)] for k in (-1, 0, 1, 2))
        for t in np.linspace(0, 1, n, endpoint=False):
            uit.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    if not dicht:
        uit.append(P[-1])
    return np.array(uit)


class Verf:
    """A painting on the wall: flat shapes, each one a hair in front of whatever it covers."""

    def __init__(s, p, diep=.005):
        s.p, s.d, s.al = p, diep, []

    def vlak(s, pts, col, zacht=True, n=7, op=True):
        from mathutils.geometry import tessellate_polygon
        from mathutils import Vector
        o = glad(pts, n) if zacht else np.array(pts, float)
        lo, hi = o.min(0), o.max(0)
        laag = 1 + max([k for a, b, k in s.al if (a < hi).all() and (b > lo).all()] + [0])
        s.al.append((lo, hi, laag))
        t = np.array(tessellate_polygon([[Vector((x, z, 0)) for x, z in o]]))
        q = o[t]
        k = (q[:, 1, 0] - q[:, 0, 0]) * (q[:, 2, 1] - q[:, 0, 1]) - (q[:, 1, 1] - q[:, 0, 1]) * (q[:, 2, 0] - q[:, 0, 0])
        if k.sum() > 0:                                    # it looks away from the wall
            t, k = t[:, ::-1], -k
        t = t[k < -1e-7]                                   # and no slivers that lie the other way round
        s.p.add("paint", np.column_stack([o[:, 0], np.full(len(o), .006 + s.d * laag), o[:, 1]]), t, np.broadcast_to(np.array([0, 1., 0]), (len(t), 3, 3)), None, rgb(col))

    def rond(s, x, z, r, col, rz=None, n=28, a=0.):
        t = np.linspace(0, 2 * PI, n, endpoint=False)
        rz = rz or r
        u, v = r * np.cos(t), rz * np.sin(t)
        s.vlak(np.column_stack([x + u * math.cos(a) - v * math.sin(a), z + u * math.sin(a) + v * math.cos(a)]), col, False)

    def lijn(s, pts, b, col, zacht=True, punt=False):
        """A stroke of the brush, b wide; punt: it ends in a point."""
        L = glad(pts, 8, False) if zacht else np.array(pts, float)
        d = np.gradient(L, axis=0)
        d /= np.linalg.norm(d, axis=1)[:, None].clip(1e-9)
        nn = np.column_stack([-d[:, 1], d[:, 0]])
        w = np.linspace(1, .12, len(L))[:, None] if punt else np.ones((len(L), 1))
        s.vlak(np.vstack([L + nn * w * b / 2, (L - nn * w * b / 2)[::-1]]), col, False)

    def oog(s, x, z, r, kijk=(.25, .1), wit="#ffffff", iris="#2a2230"):
        s.rond(x, z, r, wit), s.rond(x + r * kijk[0], z + r * kijk[1], r * .62, iris), s.rond(x + r * (kijk[0] + .22), z + r * (kijk[1] + .26), r * .2, "#ffffff")

    def ster(s, x, z, r, col, a=0.):
        s.vlak([(x + r * (1. if k % 2 == 0 else .45) * math.sin(k * PI / 5 + a), z + r * (1. if k % 2 == 0 else .45) * math.cos(k * PI / 5 + a)) for k in range(10)], col, False)

    def wolk(s, x, z, r, col="#ffffff"):
        for dx, dz, k in ((-1.0, .0, .55), (-.35, .28, .75), (.45, .18, .68), (1.05, -.02, .5)):
            s.rond(x + dx * r, z + dz * r, k * r, col)
        s.vlak(rect(x - 1.25 * r, x + 1.25 * r, z - .52 * r, z), col, False)


# ------------------------------------------------------------------ paintings
def walvis():
    """8 x 6.4: a whale who blows a sailing boat into the air."""
    p = Part()
    v = Verf(p)
    v.vlak([(2.2, 2.5), (3.0, 3.5), (2.5, 4.6), (3.2, 4.5), (3.7, 3.8), (3.95, 4.7), (3.98, 3.6), (3.3, 2.5), (2.9, 1.7)], "#1f5f9a")
    v.vlak([(-3.8, 1.5), (-3.7, 2.6), (-2.7, 3.5), (-1.0, 3.7), (.8, 3.3), (2.2, 2.9), (3.2, 2.9), (3.1, 2.0), (1.9, .9), (.2, .3), (-1.8, .15), (-3.2, .5)], "#2f86c8")
    v.vlak([(-3.72, 1.45), (-2.6, 1.55), (-.8, 1.25), (1.0, 1.1), (1.9, .95), (.2, .36), (-1.8, .21), (-3.15, .55)], "#e6f3f8")
    for k in range(6):
        v.lijn([(-2.9 + k * .62, .42 - .02 * k), (-2.75 + k * .64, .9), (-2.75 + k * .66, 1.35 - .05 * k)], .05, "#a9cfe0")
    v.vlak([(-.9, 1.3), (-.2, 1.5), (.5, .8), (.55, -.05), (-.1, .3)], "#1f6fae")
    v.lijn([(-3.7, 1.55), (-3.0, 1.42), (-2.4, 1.6), (-2.05, 1.95)], .07, "#17486f")
    v.oog(-2.1, 2.35, .2, (-.2, .1)), v.lijn([(-2.4, 2.66), (-2.1, 2.76), (-1.85, 2.66)], .06, "#17486f")
    for x, z, r in ((-1.0, 3.1, .13), (-.5, 2.95, .09), (-.75, 2.7, .07), (.4, 2.8, .12), (.8, 2.5, .08)):
        v.rond(x, z, r, "#5aa8dc")
    for s, h in ((-1, 5.0), (1, 5.05), (0, 5.2)):
        v.lijn([(-1.5, 3.6), (-1.5 + .1 * s, 4.4), (-1.5 + .55 * s, h), (-1.5 + 1.05 * s, h - .25)] if s else [(-1.5, 3.6), (-1.5, 4.4), (-1.5, h)], .16, "#8fd4f0")
    v.vlak([(-2.2, 5.45), (-.8, 5.45), (-1.05, 5.05), (-1.95, 5.05)], "#d8432e", False)
    v.vlak([(-1.55, 5.52), (-1.55, 6.45), (-.85, 5.6)], "#ffffff", False), v.vlak([(-1.62, 5.52), (-1.62, 6.3), (-2.1, 5.6)], "#ffd04a", False)
    for x, z in ((-3.1, 4.7), (.1, 4.9), (1.2, 4.3), (-3.6, 3.7)):
        v.vlak([(x, z + .24), (x + .11, z), (x, z - .12), (x - .11, z)], "#8fd4f0")
    return p


def giraf():
    """3.4 x 11: a giraffe with a long, long neck, eating the plant from somebody's window sill."""
    p = Part()
    v = Verf(p)
    G, B = "#f2b63c", "#b5692a"
    v.vlak([(-1.55, .0), (-1.6, 1.6), (-1.1, 2.6), (-.2, 3.0), (.35, 3.6), (.55, 6.0), (.5, 8.6), (1.15, 8.7), (1.3, 6.0), (1.35, 3.2), (1.3, 1.6), (1.35, .0), (.8, .0), (.7, 1.3), (-.7, 1.25), (-.9, .0)], G, True, 6)
    for x in (-1.24, 1.06):
        v.vlak(rect(x - .3, x + .32, 0, .24), "#6b3f1f", False)
    v.lijn([(-1.5, 2.3), (-1.75, 1.6), (-1.66, .9)], .09, B), v.rond(-1.66, .8, .16, "#6b3f1f")
    for x, z, r, a in ((-.9, 1.9, .3, .3), (-.2, 2.25, .26, .0), (.5, 2.4, .32, .5), (-.2, 1.6, .2, .2), (.95, 1.8, .24, .1), (.9, 3.2, .28, .3), (.75, 4.0, .22, .1), (1.05, 4.6, .24, .4), (.78, 5.3, .22, .0), (1.0, 6.0, .22, .5), (.74, 6.7, .2, .2), (.98, 7.3, .2, .1), (.75, 7.9, .17, .3)):
        v.vlak([(x + r * math.cos(t + a) * (1. + .16 * math.sin(t * 3)), z + r * 1.1 * math.sin(t + a)) for t in np.linspace(0, 2 * PI, 7, endpoint=False)], B, True, 4)
    v.lijn([(1.28, 3.3), (1.36, 6.0), (1.22, 8.8)], .14, B)
    v.vlak([(1.25, 9.35), (1.75, 9.75), (1.6, 9.2)], G), v.vlak([(.45, 9.4), (.1, 9.9), (.62, 9.75)], G)
    for x in (.62, 1.05):
        v.lijn([(x, 9.5), (x - .04, 10.1)], .11, G), v.rond(x - .04, 10.18, .13, "#6b3f1f")
    v.vlak([(1.25, 8.6), (1.4, 9.3), (1.0, 9.8), (.3, 9.65), (-.4, 9.1), (-1.05, 8.75), (-1.15, 8.3), (-.6, 8.1), (.3, 8.35)], G)
    v.vlak([(-.55, 9.0), (-1.05, 8.77), (-1.17, 8.3), (-.62, 8.1), (-.25, 8.45)], "#ffe2a0")
    v.rond(-.98, 8.6, .05, "#6b3f1f"), v.lijn([(-1.08, 8.35), (-.7, 8.3), (-.42, 8.45)], .05, "#6b3f1f")
    v.oog(.35, 9.15, .17, (-.3, .0)), v.lijn([(.12, 9.36), (.36, 9.44), (.56, 9.36)], .06, "#6b3f1f")
    v.lijn([(-1.05, 8.4), (-1.45, 8.75), (-1.6, 9.25)], .06, "#3f8a3a")
    for x, z, a in ((-1.4, 8.8, .6), (-1.62, 9.2, 2.2), (-1.5, 9.5, 1.2), (-1.25, 8.5, 2.6)):
        v.rond(x, z, .17, "#5cb04a", .08, 14, a)
    return p


def octopus():
    """8 x 7.6: an octopus with eight things at once."""
    p = Part()
    v = Verf(p)
    O, D = "#f0685a", "#c8443e"
    armen = (([(-1.0, 3.0), (-2.4, 2.6), (-3.2, 3.6), (-2.8, 4.6)], 0), ([(-1.0, 2.6), (-2.2, 1.6), (-3.4, 1.8), (-3.6, 2.5)], 1), ([(-.7, 2.3), (-1.4, 1.0), (-2.6, .5), (-3.2, .9)], 2), ([(-.3, 2.2), (-.5, 1.0), (-1.2, .35), (-.9, .05)], 3),
             ([(.3, 2.2), (.5, 1.0), (1.2, .4), (1.6, .7)], 4), ([(.7, 2.3), (1.5, 1.2), (2.6, .7), (3.3, 1.2)], 5), ([(1.0, 2.6), (2.3, 2.0), (3.3, 2.5), (3.3, 3.2)], 6), ([(1.0, 3.0), (2.3, 3.1), (2.9, 4.0), (2.6, 4.9)], 7))
    for L, k in armen:
        v.lijn(L, .72, O if k % 2 else D, True, True)
        q = glad(L, 8, False)
        for i in range(4, len(q) - 5, 4):
            v.rond(*q[i], .085 * (1.2 - i / len(q)), "#ffc4b4", n=12)
    v.vlak([(-1.35, 2.4), (-1.5, 3.8), (-1.75, 5.2), (-.9, 6.6), (.5, 6.75), (1.6, 5.7), (1.5, 4.0), (1.3, 2.4), (0., 2.0)], O)
    for x, z, r in ((-.9, 6.0, .22), (-.3, 6.35, .14), (.9, 5.9, .18), (1.1, 5.4, .1), (-1.3, 5.3, .13)):
        v.rond(x, z, r, "#ff8f80")
    v.oog(-.55, 4.5, .46, (.15, -.1)), v.oog(.6, 4.5, .46, (-.25, -.1))
    v.rond(-1.05, 3.7, .24, "#ff9d8c"), v.rond(1.05, 3.7, .24, "#ff9d8c")
    v.vlak([(-.55, 3.65), (0, 3.5), (.55, 3.65), (.32, 3.15), (0, 3.02), (-.32, 3.15)], "#8a2430"), v.vlak([(-.22, 3.14), (0, 3.26), (.22, 3.14), (0, 3.03)], "#ff8f9a")
    # what he holds: an ice cream, a balloon, a trumpet, a fish, a paint roller, an umbrella
    v.vlak([(-3.05, 4.7), (-2.55, 4.7), (-2.8, 3.9)], "#e0a04a", False), v.rond(-2.8, 4.95, .34, "#ffd6e4"), v.rond(-2.6, 5.35, .28, "#fff2c8"), v.rond(-2.68, 5.68, .09, "#d8332a")
    v.lijn([(-3.6, 2.5), (-3.7, 3.4), (-3.55, 5.2)], .035, "#ffffff"), v.rond(-3.5, 5.75, .46, "#4a90d8", .56), v.rond(-3.64, 5.95, .1, "#bfe0ff")
    v.vlak([(-3.9, .75), (-3.2, 1.05), (-3.1, .8), (-3.75, .2)], "#ffcf3a", False)
    v.lijn([(3.3, 1.1), (3.55, 1.5), (3.3, 1.9)], .08, "#8a939a", False), v.vlak(rect(2.85, 3.75, 1.85, 2.2), "#3fb0a0", False)
    v.lijn([(3.3, 2.9), (3.3, 4.2)], .07, "#5a3d28", False)
    v.vlak([(2.25, 4.2), (2.5, 4.9), (3.3, 5.25), (3.98, 4.9), (3.98, 4.2), (3.6, 4.35), (3.2, 4.2), (2.75, 4.35)], "#ffd04a"), v.vlak([(3.0, 4.28), (3.3, 5.24), (3.55, 4.3), (3.25, 4.2)], "#ffffff")
    v.vlak([(1.9, 5.2), (2.4, 5.55), (3.0, 5.45), (3.4, 5.7), (3.35, 5.1), (2.6, 4.9)], "#5aa8dc"), v.rond(2.18, 5.3, .05, "#14202a", n=10)
    return p


def ballon():
    """5.2 x 8.4: a balloon with a fox and a rabbit in the basket."""
    p = Part()
    v = Verf(p)
    v.wolk(-1.5, 2.6, .85, "#f4f8fc"), v.wolk(1.6, 6.2, .75, "#f4f8fc"), v.wolk(1.5, .7, .8, "#f4f8fc")
    K = ("#e8452e", "#ffd04a", "#3f8fd8", "#ffffff", "#3f8fd8", "#ffd04a", "#e8452e")
    for k, c in enumerate(K):                              # seven stripes that meet above and below
        a, b = -1 + 2 * k / 7, -1 + 2 * (k + 1) / 7
        def rand(u):
            return [(u * 2.25 * math.sin(t) * (1. if t < 2.0 else 1. - .30 * (t - 2.0)), 5.9 + 2.35 * math.cos(t)) for t in np.linspace(0.02, 2.62, 18)]
        v.vlak(np.array(rand(a) + rand(b)[::-1]), c, False, op=False)
    v.lijn([(-1.55, 6.9), (-1.2, 7.4), (-.7, 7.75)], .14, "#ffffff")
    for x in (-.62, -.2, .2, .62):
        v.lijn([(x * 1.35, 3.86), (x, 2.7)], .045, "#6b4a2a", False)
    v.vlak([(-.95, 3.35), (-.72, 2.95), (-.40, 2.9), (-.12, 2.6), (-.95, 2.5)], "#f08a34"), v.vlak([(-.98, 3.75), (-.72, 3.45), (-.98, 3.25)], "#f08a34", False), v.vlak([(-.35, 3.7), (-.62, 3.42), (-.38, 3.2)], "#f08a34", False)
    v.rond(-.66, 3.15, .36, "#f08a34", .32), v.rond(-.5, 3.02, .2, "#ffffff", .15), v.rond(-.42, 3.1, .05, "#201820", n=10), v.rond(-.78, 3.24, .045, "#201820", n=10), v.rond(-.54, 3.26, .045, "#201820", n=10)
    v.rond(.42, 3.65, .1, "#f4efe8", .4, a=.12), v.rond(.75, 3.65, .1, "#f4efe8", .4, a=-.2), v.rond(.56, 3.1, .33, "#f4efe8", .32), v.rond(.45, 3.16, .045, "#201820", n=10), v.rond(.7, 3.16, .045, "#201820", n=10), v.rond(.57, 3.04, .05, "#f28aa0", n=10)
    v.vlak([(-.95, 2.75), (.95, 2.75), (.78, 1.75), (-.78, 1.75)], "#c98a48", False)
    for z in (1.95, 2.2, 2.45):
        v.lijn([(-.84, z), (.84, z)], .05, "#a56a30", False)
    v.vlak(rect(-1.02, 1.02, 2.66, 2.84), "#8a5428", False)
    for x, c in ((-.7, "#e8452e"), (0, "#ffd04a"), (.7, "#3f8fd8")):
        v.vlak([(x - .2, 2.66), (x + .2, 2.66), (x, 2.34)], c, False)
    return p


def vos():
    """7.6 x 3.6: a fox asleep, curled around a house so small that it must be ours."""
    p = Part()
    v = Verf(p)
    F, W, D = "#ee7e30", "#fff4e6", "#7a3a1c"
    v.vlak([(-3.7, .1), (-3.6, 1.4), (-2.6, 2.6), (-.9, 3.1), (1.0, 2.9), (2.6, 2.1), (3.5, 1.0), (3.6, .1)], F)
    v.vlak([(3.65, .2), (3.75, 1.4), (2.9, 2.1), (1.6, 1.5), (.4, .95), (-.9, .75), (-1.6, .35), (-.6, .10), (.7, -.02), (2.1, -.05), (3.1, .02)], "#d8651e"), v.vlak([(-.9, .72), (-1.65, .38), (-.6, .06), (.1, .12), (.0, .5), (-.3, .78)], W)
    v.vlak([(-2.9, 2.35), (-2.75, 3.5), (-1.95, 2.75)], F, False), v.vlak([(-2.72, 2.6), (-2.62, 3.16), (-2.2, 2.75)], D, False)
    v.vlak([(-1.6, 2.65), (-.95, 3.45), (-.72, 2.45)], F, False), v.vlak([(-1.35, 2.68), (-1.0, 3.1), (-.9, 2.5)], D, False)
    v.vlak([(-3.35, 1.5), (-3.0, 2.5), (-1.9, 2.85), (-.75, 2.45), (-.45, 1.6), (-1.3, .95), (-2.15, .55), (-2.7, .75)], F)
    v.vlak([(-3.35, 1.45), (-2.8, 1.5), (-2.25, 1.1), (-1.5, 1.35), (-.5, 1.5), (-1.3, .92), (-2.15, .53), (-2.75, .73)], W)
    v.rond(-2.33, .72, .16, "#2a1c1c", .13)
    v.lijn([(-2.85, 1.72), (-2.6, 1.56), (-2.35, 1.7)], .07, D), v.lijn([(-1.7, 1.86), (-1.4, 1.72), (-1.12, 1.9)], .07, D)
    v.vlak(rect(1.0, 1.9, 1.9, 2.75), "#ffe9b8", False), v.vlak([(.85, 2.72), (2.05, 2.72), (1.45, 3.35)], "#c8443e", False), v.vlak(rect(1.35, 1.58, 1.9, 2.35), "#5a7ab0", False), v.vlak(rect(1.12, 1.28, 2.36, 2.56), "#ffb52e", False), v.vlak(rect(1.65, 1.8, 2.36, 2.56), "#ffb52e", False)
    for k, r in enumerate((.10, .14, .19)):
        v.rond(2.0 + .24 * k, 3.35 + .12 * k, r, "#f4f4f6", n=16)
    return p


def vogel():
    """4.6 x 6.6: a toucan on a branch, with a flower behind his ear."""
    p = Part()
    v = Verf(p)
    for x, z, a, c in ((-1.6, 1.0, .5, "#3f9a4a"), (-1.9, 1.9, 1.0, "#57b85a"), (1.6, .9, 2.5, "#3f9a4a"), (1.9, 1.7, 2.0, "#57b85a"), (-1.2, .5, .1, "#2f7f3e"), (1.2, .45, 3.0, "#2f7f3e")):
        v.rond(x, z, 1.0, c, .36, 24, a), v.lijn([(x - .8 * math.cos(a), z - .8 * math.sin(a)), (x + .8 * math.cos(a), z + .8 * math.sin(a))], .05, "#c8ecb0", False)
    v.lijn([(-2.2, 1.1), (-.6, 1.35), (1.0, 1.2), (2.25, 1.6)], .28, "#7a4a2a")
    v.vlak([(-.1, 1.8), (-.55, .2), (.0, -.0), (.5, .25), (.6, 1.8)], "#22222c")
    v.vlak([(-.75, 5.6), (-1.0, 4.6), (-1.05, 3.2), (-.7, 1.9), (.2, 1.4), (1.05, 1.9), (1.35, 3.2), (1.1, 4.8), (.55, 5.9), (-.15, 6.1)], "#2a2a36")
    v.vlak([(-.72, 5.3), (-.92, 4.4), (-.6, 3.6), (.05, 3.7), (.3, 4.6), (.1, 5.4)], "#fff2c0")
    v.vlak([(1.05, 4.0), (1.5, 2.9), (1.3, 1.7), (.7, 2.2), (.55, 3.4)], "#3a4a8a")
    v.vlak([(-.55, 5.75), (-1.5, 5.85), (-2.25, 5.2), (-2.3, 4.45), (-2.0, 4.6), (-1.5, 4.95), (-.6, 4.95)], "#ff9a2e"), v.vlak([(-2.05, 5.35), (-2.28, 4.75), (-2.3, 4.45), (-2.0, 4.6), (-1.75, 4.8)], "#d8332a"), v.lijn([(-.6, 5.3), (-1.4, 5.32), (-2.1, 4.8)], .05, "#a8432a")
    v.rond(-.22, 5.35, .3, "#58b8e8"), v.oog(-.22, 5.35, .19, (-.2, .05))
    for x in (-.05, .45):
        v.lijn([(x, 1.75), (x - .05, 1.42)], .13, "#4a8ac8", False)
    for k in range(6):
        v.rond(.62 + .25 * math.cos(k * PI / 3), 5.95 + .25 * math.sin(k * PI / 3), .19, "#f05a8a", n=14)
    v.rond(.62, 5.95, .14, "#ffd04a", n=14)
    return p


def raket():
    """4 x 9.6: up to the moon."""
    p = Part()
    v = Verf(p)
    v.rond(.75, 8.35, 1.15, "#ffe08a"), v.rond(.3, 8.6, .22, "#f0c860"), v.rond(1.15, 8.05, .3, "#f0c860"), v.rond(1.0, 8.95, .14, "#f0c860")
    v.lijn([(.35, 8.15), (.62, 7.95), (.9, 8.02)], .06, "#a8782a"), v.lijn([(.18, 8.38), (.34, 8.3), (.5, 8.4)], .05, "#a8782a"), v.lijn([(.8, 8.48), (.96, 8.4), (1.12, 8.5)], .05, "#a8782a")
    v.vlak([(-.5, 3.0), (-1.05, 1.9), (-.75, 1.0), (-.5, 1.4), (-.25, .1), (.0, 1.1), (.3, .3), (.45, 1.4), (.75, 1.1), (.75, 2.0), (.4, 3.0)], "#ff8a2e"), v.vlak([(-.35, 3.0), (-.6, 2.1), (-.2, 1.2), (.1, 1.7), (.4, 1.6), (.3, 3.0)], "#ffe08a")
    v.vlak([(-.75, 4.3), (-1.5, 3.3), (-1.4, 2.6), (-.5, 3.2)], "#e8362f"), v.vlak([(.65, 4.3), (1.4, 3.3), (1.3, 2.6), (.4, 3.2)], "#e8362f")
    v.vlak([(-.5, 2.95), (-.9, 4.2), (-.82, 5.6), (-.05, 7.1), (.72, 5.6), (.8, 4.2), (.4, 2.95)], "#f6f7fa")
    v.vlak([(-.70, 5.95), (-.42, 6.55), (-.05, 7.12), (.32, 6.55), (.6, 5.95), (-.05, 5.75)], "#e8362f")
    v.rond(-.05, 4.85, .5, "#2f64c0"), v.rond(-.05, 4.85, .39, "#bfe4ff"), v.rond(-.05, 4.75, .25, "#f1c7a5"), v.vlak([(-.31, 4.8), (-.2, 5.05), (.1, 5.05), (.21, 4.8), (-.05, 4.92)], "#6b3f1f"), v.rond(-.14, 4.74, .035, "#201820", n=8), v.rond(.05, 4.74, .035, "#201820", n=8), v.lijn([(-.14, 4.63), (-.05, 4.59), (.05, 4.63)], .03, "#a8433a")
    for z in (3.55, 3.85):
        v.lijn([(-.78, z), (.68, z)], .1, "#2f64c0", False)
    for x, z, r, c in ((-1.4, 8.7, .2, "#ffe08a"), (-1.1, 7.4, .14, "#ffffff"), (1.5, 6.6, .18, "#ffe08a"), (-1.6, 5.9, .13, "#ffffff"), (1.45, 5.0, .12, "#ffffff"), (-1.4, 9.4, .1, "#ffffff"), (-1.75, 4.6, .16, "#ffe08a")):
        v.ster(x, z, r, c, x)
    return p


def dino():
    """7.6 x 7: a dinosaur who waters the flowers on the window sills."""
    p = Part()
    v = Verf(p)
    G, L, D = "#58b368", "#bfe6a4", "#2f7f4a"
    for k, (x, z, a) in enumerate(((3.1, 1.2, -.3), (2.55, 1.9, -.4), (1.95, 2.55, -.5), (1.2, 3.1, -.6), (.35, 3.75, -.9), (-.15, 4.6, -1.2), (-.4, 5.45, -1.2), (-.6, 6.2, -.8))):
        s = .42 if k > 1 else .3
        v.vlak([(x + s * math.cos(a + 2.4), z + s * math.sin(a + 2.4)), (x + s * math.cos(a + PI / 2 - .05) * 1.4, z + s * math.sin(a + PI / 2 - .05) * 1.4), (x + s * math.cos(a), z + s * math.sin(a))], "#ff9a3a", False)
    v.vlak([(.9, .0), (.7, 1.2), (1.5, 1.8), (2.0, 1.0), (1.9, .0)], D), v.vlak([(-1.4, .0), (-1.5, 1.2), (-.7, 1.6), (-.4, .9), (-.4, .0)], D)
    v.vlak([(3.75, .6), (2.9, 1.5), (1.9, 2.4), (.6, 3.1), (-.2, 4.2), (-.45, 5.6), (-1.0, 6.5), (-2.0, 6.75), (-3.1, 6.35), (-3.6, 5.7), (-3.3, 5.2), (-2.2, 5.05), (-1.7, 4.6), (-1.9, 3.4), (-1.9, 1.9), (-1.0, .75), (.7, .55), (2.2, .75), (3.2, .5)], G)
    v.vlak([(-1.75, 4.2), (-1.85, 3.0), (-1.8, 1.95), (-1.0, .85), (.3, .7), (-.6, 1.6), (-1.0, 2.8), (-1.2, 4.0)], L)
    v.vlak([(.0, .0), (-.1, 1.0), (.5, 1.7), (1.2, 1.0), (1.1, .0)], G)
    for x in (.2, .55, .9):
        v.rond(x, .1, .12, "#f4f8e8", n=12)
    v.lijn([(-3.4, 5.55), (-2.6, 5.45), (-1.8, 5.8)], .08, D), v.rond(-3.3, 6.05, .06, D, n=10), v.rond(-1.75, 5.62, .2, "#8fd48a", n=16)
    v.oog(-2.2, 6.25, .24, (-.25, -.05))
    for x, z, r in ((.6, 2.4, .2), (1.2, 2.0, .15), (.2, 3.1, .15), (-.5, 5.0, .13), (1.8, 1.6, .13)):
        v.rond(x, z, r, D, n=16)
    v.lijn([(-1.3, 3.5), (-2.1, 3.2), (-2.75, 3.55)], .34, G), v.rond(-2.8, 3.58, .2, G, n=16)
    v.vlak([(-3.35, 3.9), (-2.45, 3.9), (-2.35, 3.05), (-3.45, 3.05)], "#4a90d8", False), v.lijn([(-3.4, 3.2), (-3.75, 3.55), (-3.85, 3.8)], .13, "#4a90d8"), v.lijn([(-2.4, 3.8), (-2.05, 3.6), (-2.35, 3.2)], .08, "#2f64b0")
    for k in range(5):
        v.vlak([(-3.75 + .1 * (k % 2), 2.95 - .55 * k + .16), (-3.68 + .1 * (k % 2), 2.95 - .55 * k), (-3.75 + .1 * (k % 2), 2.95 - .55 * k - .08), (-3.82 + .1 * (k % 2), 2.95 - .55 * k)], "#8fd4f0")
    for x, c in ((-3.55, "#f05a8a"), (-2.95, "#ffd04a"), (-2.35, "#e8452e")):
        v.lijn([(x, .0), (x, .55)], .06, "#3f8a3a", False)
        for t in range(5):
            v.rond(x + .15 * math.cos(t * 2 * PI / 5), .68 + .15 * math.sin(t * 2 * PI / 5), .11, c, n=10)
        v.rond(x, .68, .08, "#ffffff", n=10)
    return p


# ------------------------------------------------------------------ windows and what else hangs on a wall
def kader(p, b, h, d=.16, w=.13, col=STONE, mat="stone", hoog=0.):
    """The frame of stone around a window that lies on the wall."""
    for x in (-b / 2 - w, b / 2):
        p.box(x, x + w, 0, d, 0, h, mat, col, .015)
    if hoog:
        lijn(p, boog(-b / 2 - w / 2, b / 2 + w / 2, h, hoog + w / 2, 16), w, d, d, mat, col)
    else:
        p.box(-b / 2 - w - .04, b / 2 + w + .04, 0, d + .04, h, h + .18, mat, col, .015)


def raam_op(b, h, soort, col=STONE, frame=WHITE, luiken=None, bloem=None, seed=1, hoog=0., mat="stone", kans=1., d=.18, sill=True, extra=None):
    def maak():
        p, rng = Part(), np.random.default_rng(seed)
        raam(p, -b / 2, b / 2, 0, h, .02, frame, soort, hoog, None, None, rng, kans=kans)
        kader(p, b, h, d, .13, col, mat, hoog)
        if sill:
            p.box(-b / 2 - .2, b / 2 + .2, 0, d + .10, -.12, .0, mat, col, .018)
        if luiken:
            luik(p, -b / 2 - .13, b / 2 + .13, 0, h, luiken, min(.5, b * .46))
        if bloem:
            bloembak(p, -b / 2, b / 2, d + .02, d + .24, -.02, .19, rng, "#5a3d28", bloem, 1.)
        if extra:
            extra(p, rng)
        return p
    return maak


def plankje(p, rng):
    """A shelf with a cat on it, beside the window."""
    p.box(.72, 1.42, 0, .30, -.10, -.05, "wood", "#a8743f", .012)
    for x in (.82, 1.32):
        p.box(x - .02, x + .02, 0, .24, -.24, -.10, "wood", "#8a5a30", .006)
    kat(p, 1.07, .16, -.05, "#e8923a", 1.0)


def zwaaier(p, rng):
    mens(p, 0, .32, -.06, rng, True, 1.05)


def balkon_op(modern):
    """A door with a small balcony, everything on the wall."""
    def maak():
        p, rng = Part(), np.random.default_rng(24 if modern else 8)
        b, h, B, uit = 1.25, 2.3, 1.15, .95
        raam(p, -b / 2, b / 2, .10, h, .02, "#2f363c" if modern else WHITE, "strak" if modern else "stolp", 0, None, None, rng, kans=1.)
        kader(p, b, h, .17, .12, "#f4f1ea" if modern else STONE, "paint" if modern else "stone")
        p.box(-B, B, 0, uit, -.06, .10, "stone", "#e9ecee" if modern else STONE, .02)
        if modern:
            glashek(p, -B, B, 0, uit, .10)
        else:
            for x in (-B + .28, B - .28):
                p.sweep(curve([(x, .02, -.70), (x, .20, -.56), (x, uit * .72, -.08)], 8), rrect(-.06, .06, -.08, .08, .02, 1), "stone", STONE)
            hek(p, -B + .04, B - .04, uit - .05, .10, .95, IRON, sides=uit - .07)
            bloembak(p, -B + .12, B - .12, uit - .02, uit + .17, .62, .20, rng, "#7a4a2a", COLS[1], 1.)
        spullen(p, -B + .08, B - .08, .10, uit - .08, .10, rng, 1.4)
        return p
    return maak


def klimop(b, h, vol, seed):
    """Ivy on the wall: thick below, thinner and more ragged above and at its sides, with its stems."""
    def maak():
        p, rng = Part(), np.random.default_rng(seed)
        for k in range(5):
            x = rng.uniform(-b * .35, b * .35)
            L = [(x, .03, 0)]
            for z in np.arange(.5, h * .86, .5):
                x += rng.uniform(-.22, .22)
                L.append((x, .035, z))
            p.pipe(curve(L, 26), .022 - .002 * k, "wood", "#6b5138", 5)
        for z in np.arange(0, h, .5):                      # bunches of leaves, fewer near the edge
            t = z / h
            w = b / 2 * (1. - .55 * t * t) * (.86 + .14 * math.sin(z * 2.3 + seed))
            groen(p, (-w, .03, z), (w, .22 - .08 * t, z + .62), int(vol * w * 2 * 62 * (1. - .30 * t)), rng, .27, (("#2f6a2c", "#3f8436", "#5c9a38") if seed % 2 else ("#a8432a", "#c8642e", "#7a8a34")))
        return p
    return maak


def pijp(voet_):
    """A rain pipe, 3.1 m; the lowest one ends over a barrel."""
    def maak():
        p = Part()
        c = "#7d8a86"
        if not voet_:
            p.cyl((0, .09, 0), (0, .09, 3.1), .05, "steel", c, 12)
            p.cyl((0, .09, 2.98), (0, .09, 3.1), .062, "steel", c, 12)
        else:
            p.pipe(curve([(0, .09, 3.1), (0, .09, 1.5), (0, .12, 1.2), (0, .34, 1.02)], 12), .05, "steel", c, 12)
            p.lathe([(0, 0), (.27, 0), (.32, .3), (.33, .5), (.31, .74), (.28, .92), (.25, .92), (.25, .84), (0, .84)], "wood", "#9a6a3c", 20, (0, .36, 0))
            for z, r in ((.14, .300), (.50, .336), (.80, .305)):
                p.lathe([(r - .01, z - .03), (r + .008, z - .03), (r + .008, z + .03), (r - .01, z + .03)], "steel", "#5b6066", 20, (0, .36, 0))
            p.cyl((0, .36, .845), (0, .36, .86), .245, "gloss", "#3f6a80", 18)
        for z in (.55, 2.1):
            if not voet_ or z > 1.5:
                p.box(-.075, .075, 0, .15, z - .02, z + .02, "steel", "#5b6066", .004)
        return p
    return maak


def kattentrap():
    """6 m of little planks from the street to a cat's own window; one cat halfway, one on top."""
    p, rng = Part(), np.random.default_rng(3)
    n = 15
    for k in range(n):
        x, z = 1.15 * math.sin(k * .62), .45 + k * .36
        p.box(x - .26, x + .26, 0, .26, z - .035, z, "wood", ("#e8a24a", "#c9783a", "#f2c27a")[k % 3], .01)
        p.box(x - .02, x + .02, 0, .2, z - .14, z - .035, "wood", "#8a5a30", .004)
    x, z = 1.15 * math.sin(6 * .62), .45 + 6 * .36
    kat(p, x, .14, z, "#2a2a2e", 1.0)
    z = .45 + (n - 1) * .36 + .30
    x = 1.15 * math.sin((n - 1) * .62)
    q = Part()
    raam(q, -.36, .36, 0, .62, .02, "#e8452e", "strak", 0, None, None, None)
    kader(q, .72, .62, .16, .09, "#ffffff", "paint")
    q.box(-.5, .5, 0, .30, -.07, 0, "wood", "#c9783a", .012)
    kat(q, .12, .18, 0, "#e8923a", 1.05)
    p.put(q, [(x, 0, z)])
    return p


def pottentuin():
    """3 x 2.4: a garden of coloured pots on rails."""
    p, rng = Part(), np.random.default_rng(5)
    for j in range(4):
        z = .25 + j * .62
        p.box(-1.5, 1.5, 0, .05, z - .03, z + .03, "wood", "#a8743f", .008)
        for i in range(6):
            x = -1.25 + i * .5 + (.12 if j % 2 else -.06)
            c = ("#e8452e", "#ffd04a", "#3f8fd8", "#ffffff", "#f28ab0", "#3fb0a0", "#ff9a3a")[(i * 3 + j * 2) % 7]
            p.lathe([(0, 0), (.075, 0), (.11, .17), (.12, .19), (.10, .19), (0, .16)], "gloss", c, 12, (x, .14, z - .08))
            if rng.random() < .55:
                groen(p, (x - .16, .04, z + .06), (x + .16, .28, z + .36), 34, rng, .12)
            else:
                bloesem(p, (x - .13, .05, z + .10), (x + .13, .26, z + .30), 9, rng, COLS[rng.integers(0, 4)], 1.0)
                groen(p, (x - .12, .05, z + .06), (x + .12, .25, z + .2), 16, rng, .10)
    return p


def lampje():
    """A lamp on a curl of iron: it shines on the painting below it, or on the door of nobody."""
    p = Part()
    p.cyl((0, 0, 0), (0, .03, 0), .09, "paint", "#2a3036", 14)
    p.pipe(curve([(0, .02, 0), (0, .22, .16), (0, .50, .18), (0, .62, .02)], 14), .018, "paint", "#2a3036", 7)
    p.lathe([(.03, .04), (.10, .0), (.20, -.10), (.19, -.10), (.09, -.015), (0, .02)], "paint", "#2f6a5a", 20, (0, .62, 0))
    p.ball((0, .62, -.06), .06, "glow", rgb("#ffe0a8"), 12, 8)
    return p


def rond_():
    p, rng = Part(), np.random.default_rng(2)
    o = cirkel(0, .5, .5, 28)
    q = Part()
    ruit(p, -.36, .36, .14, .86, .02, "kamer")
    p.sweep([(x, .07, z) for x, z in o], rect(-.07, .07, -.09, .09), "stone", STONE, up=(0, 1, 0), loop=True)
    # the corners between the round frame and the square room behind it
    upright(p, cirkel(0, .5, .52, 28), [rect(-.35, .35, .15, .85)], .035, .03, "paint", "#3a3d44")
    for a in (0, PI / 2):
        p.box(*((-.022, .022, .03, .075, .06, .94) if a else (-.44, .44, .03, .075, .478, .522)), "paint", WHITE, 0)
    return p


def lijst():
    S = "#d9cfb8"
    R = dict(Raam1=raam_op(1.1, 1.7, "schuif", S, seed=3), Raam2=raam_op(1.1, 1.6, "stolp", S, luiken="#3f7a5a", bloem=COLS[0], seed=9), Raam3=raam_op(1.05, 1.45, "kruis", "#efe9dc", luiken="#3f6fa8", seed=14, hoog=.38),
             Raam4=raam_op(.95, 1.5, "roeden", S, "#8a3a2a", seed=5, extra=plankje), Raam5=raam_op(1.1, 1.6, "stolp", "#efe9dc", bloem=COLS[2], seed=1, kans=0., extra=zwaaier),
             Raam6=raam_op(1.9, 1.5, "strak", "#ffffff", "#2f363c", mat="paint", seed=6, d=.30, sill=False), Raam7=raam_op(.8, 2.1, "strak", "#ffc52e", "#2f363c", mat="paint", seed=12, d=.34, sill=False),
             Raam8=raam_op(1.5, 1.5, "stolp", "#3fb0a0", "#ffffff", mat="paint", seed=16, d=.26, sill=False, bloem=COLS[1]), RaamRond=rond_)
    A = dict(Balkon1=balkon_op(False), Balkon2=balkon_op(True), Klimop1=klimop(3., 4.2, 1., 1), Klimop2=klimop(2.2, 6.4, 1., 3), Klimop3=klimop(3.4, 5.2, 1., 2), Pijp=pijp(False), PijpTon=pijp(True), Katten=kattentrap, Potten=pottentuin, Lampje=lampje)
    M = dict(Walvis=walvis, Giraf=giraf, Octopus=octopus, Ballon=ballon, Vos=vos, Vogel=vogel, Maan=raket, Dino=dino)
    return [("Flank" + n, (lambda n=n, f=f: [("Flank" + n, f())])) for D in (R, A, M) for n, f in D.items()]
