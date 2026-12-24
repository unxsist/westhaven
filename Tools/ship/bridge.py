"""The captain's bridge, wide windows from wing to wing, and the small hall behind the helicopter deck."""
import functools
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *

Z = L.Z_BRIDGE
C = 42.2                         # ceiling
W = "#f4f6f7"


def front(x, z):
    """The glass leans forward: 60 cm further out at the top."""
    return L.bridge_y(x) - .10 - .62 * max(0., min(1., (z - 38.35) / 3.2))


def outside(parts):
    t, g = parts["Fore"], parts["BridgeGlass"]
    xs = np.linspace(-L.WING, L.WING, 37)
    X = L.WING
    back = -128.4
    P = lambda z, e=0.: np.array([(x * (1 + e / X), front(x, z) - e, z) for x in xs])
    rows = [(36.75, "#14457f", .16), (36.95, W, .16), (38.30, W, .14)]
    # parapet below the glass and the visor above it
    t.sheet([P(36.75, .16), P(36.95, .16)], "glowpaint", rgb("#2f87c4", .5), flip=True)
    t.sheet([P(36.95, .16), P(38.33, .14)], "plate", W, flip=True)
    t.sheet([P(38.33, .14), P(38.33, -.12)], "paint", W, flip=True)
    t.sheet([P(38.33, -.12), P(37.5, -.12)], "paint", "#3a4854", flip=True)
    t.sheet([P(C, -.10), P(41.55, -.10)], "paint", "#dfe6ea", flip=True)          # from the glass to the ceiling, inside
    t.sheet([P(41.55, -.10), P(41.55, .20), P(41.75, .55), P(42.55, .62), P(42.94, .35)], "plate", W, flip=True)
    q = P(42.2, .62)
    t.pipe(q, .045, "glow", rgb("#7fdcff"), 5)
    for s in (-1, 1):
        x = s * X
        y0, y1 = front(X, 38), back
        a, b = sorted((x + s * .16, x - s * .1))
        t.box(a, b, y0, y1, 36.75, 38.33, "plate", W, .03)
        t.box(sorted((x + s * .6, x - s * .1))[0], sorted((x + s * .6, x - s * .1))[1], y0 - .75, y1 + .2, 41.55, 42.94, "plate", W, .06)
        t.box(sorted((s * L.HB, x + s * .6))[0], sorted((s * L.HB, x + s * .6))[1], y1 - .1, y1 + .16, 36.75, 42.94, "plate", W, .03)
        # below the wing, with a window in the floor of the wing look: a lamp and a port light
        t.plate(np.array([(s * (L.HB - 1), -128.3), (x + s * .16, -128.3), (x + s * .16, front(X, 36.9) - .16)] + [(xx * s, front(xx, 36.9) - .16) for xx in np.linspace(29, 24, 4)] + [(s * (L.HB - 1), -133)]), (), 36.76, .02, "plate", W)
        t.sweep([(s * 24.0, -128.7, 34.0), (s * 29.0, -129.0, 36.7)], rrect(-.2, .2, -.2, .2, .06, 2), "plate", W)
        t.box(sorted((x + s * .16, x + s * .45))[0], sorted((x + s * .16, x + s * .45))[1], -131.2, -130.6, 37.2, 37.7, "paint", "#20282f", .05)
        t.ball((x + s * .46, -130.9, 37.45), .17, "lamp", rgb("#ff3b30" if s < 0 else "#35e06a"), 10, 6)
    import super as sup
    q = [(x, front(x, 36.9) - .16) for x in np.linspace(-24.2, 24.2, 31)]
    t.plate(np.array(q + [(x, sup.front_y(x, 36.8) + .25) for x in np.linspace(24.0, -24.0, 31)]), (), 36.77, .02, "plate", W)
    # mullions and panes
    n = 36
    xm = np.linspace(-X, X, n + 1)
    lo = np.array([(x, front(x, 38.35), 38.33) for x in xm])
    hi = np.array([(x, front(x, 41.6), 41.6) for x in xm])
    t.cyls(lo, hi, .055, "gloss", "#2a3640", 8)
    g.sheet([lo, hi], "glass", "#bfe0ea", smooth=False, flip=False)
    for s in (-1, 1):
        ys = np.linspace(front(X, 40) + .1, back, 5)
        a = np.array([(s * (X - .02), y, 38.33) for y in ys])
        b = np.array([(s * (X + .25), y, 41.6) for y in ys])
        t.cyls(a, b, .055, "gloss", "#2a3640", 8)
        g.sheet([a, b], "glass", "#bfe0ea", smooth=False, flip=s < 0)
    # wipers
    for x in xm[2:-2:3]:
        t.cyl((x + .8, front(x, 41.5) - .12, 41.45), (x + .35, front(x, 39.6) - .12, 39.7), .018, "paint", "#1a2026", 5)
    # the shell: floor, ceiling and back wall, always there, so that nobody looks through the ship from afar
    o = [(x, front(x, 37.6) + .05) for x in xs] + [(X, back), (L.HB, back), (L.HB - .02, -126), (18, -126), (18, -114.3), (12, -114.3), (12, -126), (2.6, -126), (2.6, -119.5), (-2.6, -119.5), (-2.6, -126),
                                                    (-12, -126), (-12, -114.3), (-18, -114.3), (-18, -126), (-L.HB + .02, -126), (-L.HB, back), (-X, back)]
    t.plate(np.array(o), (), Z, 0, "fabric", "#6fa3c4")
    oc = [(x, front(x, 41.6) + .05) for x in xs] + [(X + .2, back), (-X - .2, back)]
    t.plate(np.array(oc), (), C, .01, "paint", "#eef2f4")
    # ceiling above the passages to the stairs: the floor of the dome hangs at 42.3, the stairs go up through it (that floor is only there from above)
    t.plate(rect(-16.6, 16.6, back, back + 2.4), (), C, .01, "paint", "#eef2f4")
    t.plate(rect(-2.6, 2.6, back + 2.4, -119.5), (), C, .01, "paint", "#eef2f4")
    for s in (-1, 1):
        a, b = sorted((s * 16.6, s * L.HB))
        t.wall(np.array([(s * 16.6, back), (s * (X), back)])[::s], Z, C, "paint", "#dfe6ea", closed=False)
        t.wall(np.array([(s * 2.6, back + 2.4), (s * 13.4, back + 2.4)])[::s], Z, C, "paint", "#dfe6ea", closed=False)
        t.wall(np.array([(s * 13.4, -126), (s * 13.4, -114.3)])[::s], Z, C + .8, "paint", "#dfe6ea", closed=False)
        t.wall(np.array([(s * 16.6, -114.3), (s * 16.6, back)])[::s], Z, C + .8, "paint", "#dfe6ea", closed=False)
        t.wall(np.array([(s * 13.4, -114.3), (s * 16.6, -114.3)])[::s], Z, C + .8, "paint", "#dfe6ea", closed=False)
        t.wall(np.array([(s * 2.6, -119.5), (s * 2.6, -126)])[::s], Z, C, "paint", "#dfe6ea", closed=False)
        t.plate(rect(*sorted((s * 13.4, s * 16.6)), -126.1, -124.2), (), C + .02, .01, "paint", "#eef2f4")
    t.wall(np.array([(-2.6, -119.5), (2.6, -119.5)]), Z, C, "paint", "#dfe6ea", closed=False)


def console(w, d=1.0, h=1.08, screens=()):
    """Desk of the bridge: the one who works at it looks along -y and stands at +y."""
    p = Part()
    side = np.array([(d / 2, 0), (d / 2 - .12, .62), (d / 2, .74), (d / 2 - .06, .80), (-d / 2 + .30, h - .06), (-d / 2 + .22, h + .34), (-d / 2, h + .30), (-d / 2, 0)])
    P = np.array([(x, y) for y, x in side])
    body = [[(-w / 2, y, z) for y, z in side], [(w / 2, y, z) for y, z in side]]
    p.sheet(np.array(body), "paint", "#e6ebee", smooth=False, closed_v=True, flip=True)
    for s in (-1, 1):
        n = len(side)
        V = np.array([(s * w / 2, y, z) for y, z in side])
        from mathutils.geometry import tessellate_polygon
        from mathutils import Vector
        T = np.array(tessellate_polygon([[Vector((y, z, 0)) for y, z in side]]))
        f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])[:, 0] * s
        T[f < 0] = T[f < 0][:, ::-1]
        p.add("paint", V, T, None, None, rgb("#cfd8dd"))
    p.box(-w / 2 - .01, w / 2 + .01, d / 2 - .10, d / 2 + .035, .70, .80, "wood", "#f0c890", .025)
    p.box(-w / 2 + .1, w / 2 - .1, d / 2 - .13, d / 2 - .10, .12, .16, "glow", rgb("#7fdcff"), 0)
    # sloping desk with screens, a row of buttons in front of them
    a, b = np.array([0, d / 2 - .06, .80]), np.array([0, -d / 2 + .30, h - .06])
    up = unit(b - a)
    L_ = np.linalg.norm(b - a)
    out = np.cross(up, [1.0, 0, 0])
    n = len(screens)
    for i, nm in enumerate(screens):
        x = -w / 2 + w * (i + .5) / n
        ww = w / n * .86
        c = a + up * L_ * .60 + np.array([x, 0, 0])
        hh = min(L_ * .62, ww / atlas.signs()[nm][4])
        ww = min(ww, hh * atlas.signs()[nm][4])
        atlas.sign(p, nm, c + out * .012, (1, 0, 0), w=ww, h=hh, up=up, mat="screen")
        R = np.stack([[1.0, 0, 0], up, out], 1)
        fr = Part()
        fr.boxes([[-ww / 2 - .04, ww / 2 + .04, -hh / 2 - .04, hh / 2 + .04, -.03, .008]], "paint", "#14191d", .01)
        p.put(fr, [c], R=R)
    rng = np.random.default_rng(int(w * 100) + n)
    bt = Part()
    bt.boxes([[-.022, .022, -.018, .018, 0, .02]], "gloss", WHITE, .006)
    R = np.stack([[1.0, 0, 0], up, out], 1)
    cols = ["#35e06a", "#ff5a4a", "#ffd24a", "#f2f5f6", "#4ab4ff"]
    for r in range(2):
        for x in np.arange(-w / 2 + .15, w / 2 - .1, .085):
            if rng.random() < .75:
                c = a + up * (.035 + .05 * r) + [x, 0, 0]
                k = cols[int(rng.integers(0, 5))]
                one = Part()
                one.boxes([[-.022, .022, -.016, .016, 0, .018]], "lamp" if rng.random() < .35 else "gloss", k, 0)
                p.put(one, [c], R=R)
    return p


@functools.lru_cache(None)
def captainchair():
    """Looks along +x."""
    p = Part()
    p.lathe([(0, 0), (.36, 0), (.36, .04), (.08, .12), (.07, .55)], "steel", WHITE, 18)
    p.box(-.30, .32, -.31, .31, .52, .70, "fabric", "#233c5c", .07)
    p.sweep(curve([(-.26, 0, .62), (-.34, 0, 1.0), (-.40, 0, 1.42)], 6), rrect(-.29, .29, -.08, .08, .06, 3), "fabric", "#233c5c", up=(1, 0, 0), scale=[1, 1, .92, .9, .88, .8, .7])
    p.box(-.43, -.29, -.17, .17, 1.36, 1.62, "fabric", "#233c5c", .06)
    for s in (-1, 1):
        p.box(-.24, .20, s * .40 - .05, s * .40 + .05, .84, .91, "fabric", "#16222c", .03)
        p.box(-.10, -.04, s * .40 - .03, s * .40 + .03, .56, .86, "steel", WHITE, .01)
        p.box(.12, .20, s * .40 - .035, s * .40 + .035, .91, .96, "gloss", "#e2262c" if s > 0 else "#35e06a", .01)
    p.boxes([[.30, .325, -.28, .28, .60, .63]], "gloss", "#f6c945", .005)
    return p


def steering(t, x, y, z):
    """A real ship's wheel with eight spokes, at the height of a child."""
    p = Part()
    n = 48
    a = np.arange(n) / n * 2 * PI
    # wheel in the plane x-z, axle along y
    p.pipe(np.stack([.46 * np.cos(a), 0 * a, .46 * np.sin(a)], 1), .04, "wood", "#f0b878", 10, True)
    p.pipe(np.stack([.46 * np.cos(a), 0 * a + .035, .46 * np.sin(a)], 1), .012, "steel", "#f2cf7a", 6, True)
    for k in range(8):
        b = k * PI / 4
        d = np.array([math.cos(b), 0, math.sin(b)])
        p.cyl(d * .08, d * .46, .022, "wood", "#f0b878", 10, .028)
        q = [(0, .030), (.05, .022), (.12, .036), (.19, .024), (.21, .0)]
        for (h0, r0), (h1, r1) in zip(q, q[1:]):
            p.cyls([d * (.48 + h0)], [d * (.48 + h1)], r0, "wood", "#f0b878", 10, max(.002, r1))
    p.cyl((0, -.10, 0), (0, .07, 0), .11, "steel", "#f2cf7a", 20)
    p.ball((0, .07, 0), .06, "steel", "#f2cf7a", 12, 8)
    t.put(p, [(x, y, z)], 0, 1.0)


def inside(parts):
    t = parts["Bridge"]
    z = Z
    R = rotz(0)
    for s in (-1, 1):
        t.put(console(5.5, 1.1, 1.08, ("v_motor", "v_kaart", "v_radar") if s < 0 else ("v_radar", "v_schip", "v_kaart")), [(s * 4.75, -136.05, z)])
        t.put(console(5.0, 1.0, 1.08, ("v_kaart", "v_motor", "v_schip")), [(s * 12.1, -135.3, z)])
        t.put(console(2.8, .7, 1.05, ("v_motor", "v_radar")), [(s * 28.0, -134.25, z)])
    # the helm in the middle: a round desk with the wheel in front of it
    t.lathe([(.0, 0), (1.06, 0), (1.06, .06), (.98, .12), (.94, .86), (1.02, .98), (1.0, 1.05), (.0, 1.08)], "paint", "#e6ebee", 28, (0, -135.95, z), squash=.52)
    t.lathe([(1.035, .96), (1.06, 1.0), (1.035, 1.04)], "wood", "#f0c890", 28, (0, -135.95, z), squash=.52)
    t.lathe([(.985, .16), (.985, .22)], "glow", rgb("#7fdcff"), 28, (0, -135.95, z), squash=.52)
    steering(parts["Stuurwiel"], 0, -135.26, z + .88)      # turns: IslandThuis.cpp
    t.cyl((0, -135.5, z + .88), (0, -135.2, z + .88), .05, "steel", WHITE, 12)
    # compass on top
    t.lathe([(0, 1.06), (.20, 1.06), (.22, 1.10), (.20, 1.16), (.13, 1.22), (0, 1.25)], "steel", "#f2cf7a", 20, (0, -136.0, z))
    # the horn: a fat red button on a yellow foot
    bx, by = -4.8, -135.62
    t.lathe([(0, .80), (.24, .80), (.24, .86), (.18, .90), (0, .90)], "gloss", "#fdc51c", 24, (bx, by, z))
    t.lathe([(0, .90), (.135, .90), (.15, .94), (.14, 1.0), (.09, 1.04), (0, 1.05)], "lamp", rgb("#f0281e"), 22, (bx, by, z))
    atlas.panel(t, "p_muziek", (bx, -136.5, z + 1.72), (1, 0, 0), h=.42)
    t.cyl((bx, -136.52, z + 1.2), (bx, -136.52, z + 1.5), .02, "steel", WHITE, 6)
    # levers of the engines beside the helm
    for s in (-1, 1):
        for k in (0, 1):
            x = s * (1.55 + .18 * k)
            t.box(x - .06, x + .06, -135.9, -135.6, z + .86, z + 1.02, "paint", "#20282f", .02) if abs(x) > 2 else None
    for s in (-1, 1):
        t.put(captainchair(), [(s * 4.4, -132.8, z)], -PI / 2)
        t.lathe([(0, 0), (.62, 0), (.62, .015)], "steel", WHITE, 26, (s * 4.4, -132.8, z))
    # chart table with the map of the island and a lamp, a globe beside it
    t.box(-3.1, 3.1, -129.6, -128.6, z, z + .92, "wood", "#d9a878", .04)
    t.box(-3.2, 3.2, -129.7, -128.5, z + .92, z + 1.0, "wood", "#f0c890", .02)
    atlas.sign(t, "v_kaart", (-1.1, -129.1, z + 1.008), (1, 0, 0), h=.92, up=(0, -1, 0), mat="sign")
    for k in range(5):
        t.boxes([[-2.9 + 1.2 * k, -1.8 + 1.2 * k, -128.59, -128.57, z + .12 + .0, z + .80]], "wood", "#f0c890", .01)
        t.box(-2.5 + 1.2 * k, -2.2 + 1.2 * k, -128.58, -128.53, z + .62, z + .66, "steel", "#f2cf7a", .01)
    t.lathe([(0, 1.0), (.14, 1.0), (.12, 1.03), (.03, 1.07), (.03, 1.12)], "steel", "#f2cf7a", 16, (1.4, -129.1, z))
    t.ball((1.4, -129.1, z + 1.34), .23, "gloss", "#2a86c8", 24, 14)
    for a, b, r in ((.4, .5, .13), (1.6, .1, .15), (3.1, .4, .12), (4.4, -.2, .14), (5.3, .6, .10)):
        d = np.array([math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b)])
        t.ball(np.array([1.4, -129.1, z + 1.34]) + d * .135, r * .80, "gloss", "#57b947", 10, 8)
    t.cyl((2.5, -129.1, z + 1.0), (2.5, -129.1, z + 1.45), .02, "steel", "#f2cf7a", 8)
    t.lathe([(.17, 1.42), (.10, 1.60)], "glow", rgb("#ffe0a0"), 16, (2.5, -129.1, z))
    # benches to watch from, with the boys' view; cushions
    for s in (-1, 1):
        t.box(s * 19.4, s * 22.6, -128.5, -127.6, z, z + .46, "wood", "#d9a878", .04)
        t.box(s * 19.45, s * 22.55, -128.5, -127.62, z + .44, z + .60, "fabric", "#35b6d4", .06)
        t.box(s * 19.45, s * 22.55, -127.75, -127.55, z + .55, z + 1.12, "fabric", "#35b6d4", .06)
        t.box(s * 19.8, s * 20.3, -127.95, -127.75, z + .62, z + 1.0, "fabric", "#fdc51c", .07)
        t.box(s * 21.6, s * 22.1, -127.95, -127.75, z + .62, z + 1.0, "fabric", "#f27a35", .07)
    # back wall in wood with pictures
    y = L.Z_BRIDGE
    for s in (-1, 1):
        for x in np.arange(2.8, 13.2, .42):
            t.box(s * x, s * (x + .36), -126.06, -126.0, z + .1, z + 4.5, "wood", "#f3d2a2", .01)
        for x in np.arange(16.9, 24.0, .42):
            t.box(s * x, s * (x + .36), -128.50, -128.42, z + .1, z + 4.5, "wood", "#f3d2a2", .01)
        atlas.panel(t, "v_schip" if s > 0 else "v_lucht", (s * 7.6, -126.12, z + 2.4), (-1, 0, 0), w=4.2, mat="screen" if s > 0 else "sign")
        t.box(s * 13.2, s * 13.5, -126.3, -125.9, z, C, "gloss", "#14457f", .04)
        t.box(s * 16.5, s * 16.8, -126.3 - 2.3, -125.9 - 2.3, z, C, "gloss", "#14457f", .04)
        atlas.panel(t, "p_zwemmen", (s * 18.0, -128.6, z + 2.1), (-1, 0, 0), h=1.1)
        floor_arrow(t, s * 15, -127.2, z, PI / 2, 1.3, "#7fdcff", "fabric")
        floor_sign(t, "p_zwemmen", s * 15, -129.4, z, PI / 2, 1.3)
        for k, x in enumerate((4.0, 11.6)):
            t.put(lifebuoy(), [(s * x if k else s * 11.9, -126.10, z + 2.2)], -PI / 2) if k else None
    atlas.panel(t, "s_brug", (0, -126.2, z + 4.05), (-1, 0, 0), w=3.6)
    t.box(-2.6, 2.6, -126.15, -125.9, z + 3.6, C, "gloss", "#14457f", .03)
    # frame of the lift
    for s in (-1, 1):
        t.box(s * 1.55, s * 2.6, -121.6, -121.4, z, C, "gloss", W, .03)
        t.box(s * 1.5, s * 1.62, -121.66, -121.36, z, z + 3.0, "glow", rgb("#7fdcff"), 0)
    t.box(-1.6, 1.6, -121.6, -121.4, z + 3.0, C, "gloss", W, .03)
    atlas.panel(t, "p_lift", (0, -121.68, z + 3.6), (-1, 0, 0), h=.8)
    atlas.panel(t, "p_heli", (1.95, -121.68, z + 3.6), (-1, 0, 0), h=.8)
    floor_sign(t, "p_heli", 0, -124.0, z, PI / 2, 1.3)
    # ceiling: rings of light above the helm, strips along the windows, air grilles
    for r, c in ((2.6, "#dff4ff"), (1.7, "#8fdcff")):
        a = np.arange(48) / 48 * 2 * PI
        t.pipe(np.stack([r * 1.5 * np.cos(a), -132.6 + r * np.sin(a), np.full(48, C - .10)], 1), .05, "lamp", rgb(c), 6, True)
        t.pipe(np.stack([r * 1.5 * np.cos(a), -132.6 + r * np.sin(a), np.full(48, C - .04)], 1), .10, "paint", W, 6, True)
    for s in (-1, 1):
        for x in np.arange(7.5, 29, 3.2):
            t.box(s * x - .9, s * x + .9, -131.9, -131.75, C - .05, C, "lamp", rgb("#e8f4fa"), .01)
        for x in (9, 18, 26):
            t.boxes([[s * x - .5, s * x + .5, -134.4 + k * .09, -134.36 + k * .09, C - .02, C] for k in range(6)], "paint", "#b9c4ca", 0)
    # screens that hang above the windows
    for k, (x, nm) in enumerate(((-9.0, "v_motor"), (-5.6, "v_kaart"), (5.6, "v_radar"), (9.0, "v_schip"))):
        c = np.array([x, L.bridge_y(x) + .55, C - .55])
        up = unit([0, -.25, 1.0])
        atlas.sign(t, nm, c, (1, 0, 0), h=.72, up=up, mat="screen")
        w = .72 * atlas.signs()[nm][4]
        b = Part()
        b.boxes([[-w / 2 - .05, w / 2 + .05, -.08, -.012, -.41, .41]], "paint", "#14191d", .02)
        t.put(b, [c], R=np.stack([[1.0, 0, 0], np.cross(up, [1.0, 0, 0]), up], 1))
        t.cyl(c + [0, -.1, .3], (x, c[1] - .1, C), .025, "steel", WHITE, 6)
    for s in (-1, 1):                                    # binoculars on the sill
        x = s * 16.4
        for e in (-.05, .05):
            t.cyl((x + e, L.bridge_y(16.4) + .25, z + .92), (x + e * 1.6, L.bridge_y(16.4) + .02, z + .92), .035, "paint", "#20282f", 10, .05)


def helihall(parts):
    t = parts["HeliHall"]
    z, c = L.Z_PARK, 25.35
    x0, x1, y0, y1 = -6.0, 6.0, -138.5, -119.7
    t.plate(rect(x0, x1, y0, y1), (), z + .004, 0, "stone", "#e9edee")
    t.plate(rect(-1.2, 1.2, y0 + .3, -124.2), (), z + .010, 0, "rubber", "#2d6f5f")
    for s in (-1, 1):
        t.plate(rect(*sorted((s * 1.2, s * 1.35)), y0 + .3, -124.2), (), z + .011, 0, "rubber", "#fdc51c")
        t.wall(np.array([(s * x1, y0), (s * x1, y1)])[::-s], z, c, "paint", "#eef2f4", closed=False)
        t.box(s * 5.9, s * 6.0, y0, y1, z, z + 1.1, "gloss", "#2d7f6c", .02)
        t.box(s * 5.88, s * 5.95, y0, y1, z + 1.1, z + 1.18, "glow", rgb("#9fffd6"), 0)
        for x in (1.6, 4.0):
            t.box(*sorted((s * x, s * (x + 2.2))), y1 - .05, y1, z, c, "paint", "#eef2f4", 0)
    t.plate(rect(x0, x1, y0, y1), (), c, .01, "paint", W)
    t.wall(np.array([(x1, y1), (x0, y1)]), z, c, "paint", "#eef2f4", closed=False, flip=True)
    for s in (-1, 1):
        t.wall(np.array([(s * 2.5, y0), (s * 6.0, y0)])[::-s], z, c, "paint", "#eef2f4", closed=False)
    for y in np.arange(y0 + 1.5, -124, 2.6):
        t.box(-2.2, 2.2, y - .08, y + .08, c - .06, c, "lamp", rgb("#f4fbff"), .01)
    # lift front
    for s in (-1, 1):
        t.box(s * 1.45, s * 5.9, -121.5, -121.3, z, c, "gloss", "#dfe7ea", .03)
        t.box(s * 1.40, s * 1.52, -121.56, -121.26, z, z + 3.0, "glow", rgb("#7fdcff"), 0)
    t.box(-1.5, 1.5, -121.5, -121.3, z + 3.0, c, "gloss", "#dfe7ea", .03)
    atlas.panel(t, "p_lift", (0, -121.58, z + 3.6), (-1, 0, 0), h=.8)
    atlas.panel(t, "p_brug", (-3.4, -121.58, z + 2.3), (-1, 0, 0), h=1.5)
    floor_sign(t, "p_brug", 0, -125.4, z, PI / 2, 1.4)
    floor_arrow(t, 0, -124.0, z, PI / 2, 1.3)
    floor_sign(t, "p_heli", 0, -135.6, z, -PI / 2, 1.5)
    # benches, orange vests and helmets on hooks, windsock on the wall
    for s in (-1, 1):
        x = s * 4.6
        t.box(x - .5, x + .5, -134, -127, z + .12, z + .5, "gloss", "#f2f5f6", .04)
        t.box(x - .5, x + .5, -133.95, -127.05, z + .48, z + .60, "fabric", "#2d7f6c", .05)
        t.box(x - .4, x + .4, -133.9, -127.1, z, z + .12, "glow", rgb("#9fffd6"), 0)
        for k, y in enumerate(np.arange(-133.4, -127.2, 1.2)):
            xx = s * 5.92
            t.box(*sorted((xx, xx - s * .12)), y - .04, y + .04, z + 2.0, z + 2.08, "steel", WHITE, .01)
            v = Part()
            v.box(-.07, .07, -.23, .23, .0, .62, "fabric", "#f58a1f", .05)
            v.boxes([[-.075, .075, -.235, .235, .12, .18], [-.075, .075, -.235, .235, .34, .40]], "glowpaint", rgb("#f5f6d8", .6), .02)
            t.put(v, [(xx - s * .16, y, z + 1.36)])
            t.ball((xx - s * .20, y, z + 2.22), .16, "gloss", ("#f2f5f6", "#e2262c", "#fdc51c")[k % 3], 16, 10)
            t.box(*sorted((xx - s * .30, xx - s * .37)), y - .11, y + .11, z + 2.16, z + 2.27, "darkglass", "#16222c", .03)


DONE = {"bridge", "bridgeglass", "bridgewall", "console", "helm", "chart", "sofa", "chair", "helibench"}


def make(parts, origins):
    origins["Stuurwiel"] = (0, -135.26, Z + .88)
    outside(parts)
    inside(parts)
    helihall(parts)
