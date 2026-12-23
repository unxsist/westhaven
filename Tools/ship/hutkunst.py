"""What makes his cabin his: a painted sea with animals round the walls, drawings stuck on them, bunting, lanterns, a shelf for what he won, a crate with toys.
And the hungry penguins: the waste bins of the promenade, whose heads open for whoever comes near (IslandSpeelShow.cpp).
All pictures on one wall are cut out of one sheet (hull.cut_out), so nothing flickers. a: metres to the right as he sees the wall, v: metres above the floor."""
import math
import numpy as np
import layout as L
import mural
from hull import cut_out
from kit import *

Z = L.Z_PROM
H = L.Z_SHOP
RAIL = 1.20                      # the top of the wainscot
SEA = ("#fffaf0", "#9bdcf2", "#4fb3e4", "#2b86cc")
CRAYON = ["#e8473f", "#f58a1f", "#ffd02e", "#43b757", "#2f8fe0", "#8a56d0"]


def poly(*p):
    return np.array(p, float)


def crest(s, l, a, o):
    return a * (1 - np.abs(np.sin(math.pi * (s + o) / l))) ** .8


def sea(a0, a1, z=1.52, o=0.):
    """Four lines of waves, from the highest to the lowest."""
    s = np.linspace(a0 - .05, a1 + .05, int((a1 - a0) / .035) + 2)
    out = []
    for k, (up, l, a, d) in enumerate(((.05, 1.25, .17, .0), (.0, 1.25, .17, .0), (-.10, .95, .14, .45), (-.205, 1.1, .12, .2))):
        top = z + up + crest(s, l, a, d + o)
        out.append((np.concatenate([np.column_stack([s, top]), [(a1 + .05, RAIL - .1), (a0 - .05, RAIL - .1)]]), SEA[k], None))
    return out


def cloud(a, v, k=1., col="#ffffff"):
    return [(mural.disc(a + x * k, v + y * k, r * k, n=20), col, None) for x, y, r in ((-.34, 0, .15), (-.12, .09, .21), (.14, .06, .19), (.34, -.01, .14))] + [(poly((a - .36 * k, v - .15 * k), (a + .36 * k, v - .15 * k), (a + .36 * k, v), (a - .36 * k, v)), col, None)]


def gull(a, v, k=1., col="#5b6e86"):
    t = np.linspace(0, 1, 8)
    up = np.concatenate([np.column_stack([-.22 + .22 * t, .07 * np.sin(t * math.pi) + .02 * t]), np.column_stack([.22 * t, .07 * np.sin(t * math.pi) + .02 * (1 - t)])[1:]])
    low = up - [0, .026]; low[0] = up[0]; low[-1] = up[-1]
    return [(np.concatenate([up, low[::-1][1:-1]]) * k + [a, v], col, None)]


def boat(a, v, col, sail, k=1., flip=1):
    s = [(poly((-.02, .10), (.02, .10), (.02, .74), (-.02, .74)), "#8a5a30", None), (poly((.05, .18), (.40, .18), (.05, .70)), sail, None), (poly((-.05, .18), (-.30, .18), (-.05, .58)), "#ffffff", None),
         (poly((.02, .74), (.02, .84), (.18, .79)), "#ffd02e", None), (mural.curve([(-.42, .12, 1), (.48, .12, 1), (.33, -.08), (-.28, -.08)]), col, None), (poly((-.40, .06), (.44, .06), (.47, .12), (-.42, .12)), "#ffffff", None)]
    return [(p * [flip * k, k] + [a, v], c, w) for p, c, w in s]


def submarine(a, v, k=1.):
    s = [(poly((-.14, .16), (.16, .16), (.12, .36), (-.10, .36)), "#f0a51e", None), (poly((.0, .34), (.045, .34), (.045, .56), (.0, .56)), "#8a93a0", None), (poly((.0, .52), (.15, .52), (.15, .58), (.0, .58)), "#8a93a0", None),
         (poly((-.52, -.17), (-.46, -.17), (-.46, .17), (-.52, .17)), "#c2410c", None), (mural.disc(0, 0, .50, .21, n=36), "#ffc928", None), (mural.disc(.0, -.10, .40, .055, n=26), "#f0a51e", None)]
    for x in (-.24, .0, .24):
        s += [(mural.disc(x, .03, .082, n=18), "#ffffff", None), (mural.disc(x, .03, .058, n=16), "#5cc4ee", None)]
    return [(p * k + [a, v], c, w) for p, c, w in s]


def balloon(a, v, k=1.):
    s = [(poly((-.10, -.50), (.10, -.50), (.08, -.66), (-.08, -.66)), "#a56a34", None), (poly((-.17, -.24), (-.15, -.24), (-.075, -.5), (-.095, -.5)), "#7a4e28", None), (poly((.17, -.24), (.15, -.24), (.075, -.5), (.095, -.5)), "#7a4e28", None)]
    out = mural.curve([(0, .46), (.30, .36), (.42, .08), (.30, -.18), (.12, -.34), (-.12, -.34), (-.30, -.18), (-.42, .08), (-.30, .36)])
    s.append((out, "#e8473f", None)); k0 = len(s) - 1
    for x0, x1, c in ((-.30, -.12, "#ffd02e"), (.12, .30, "#ffd02e"), (-.12, .12, "#2f8fe0")):
        s.append((poly((x0, -.5), (x1, -.5), (x1, .5), (x0, .5)), c, k0))
    return [(p * k + [a, v], c, w) for p, c, w in s]


def lighthouse(a, v, k=1.):
    beam = "#ffe9a0"
    s = [(poly((.05, 1.92), (1.35, 2.22), (1.35, 1.72)), beam, None), (poly((-.05, 1.92), (-1.25, 2.22), (-1.25, 1.72)), beam, None)]
    tower = poly((-.27, 0), (.27, 0), (.16, 1.72), (-.16, 1.72))
    s.append((tower, "#fffdf6", None)); k0 = len(s) - 1
    for z in (.02, .70, 1.38):
        s.append((poly((-.5, z), (.5, z), (.5, z + .34), (-.5, z + .34)), "#e8473f", k0))
    s += [(poly((-.24, 1.70), (.24, 1.70), (.24, 1.77), (-.24, 1.77)), "#34506e", None), (poly((-.13, 1.77), (.13, 1.77), (.13, 2.03), (-.13, 2.03)), "#ffd45a", None),
          (mural.curve([(-.19, 2.03, 1), (.19, 2.03, 1), (.09, 2.16), (0, 2.24, 1), (-.09, 2.16)]), "#e8473f", None), (mural.disc(0, .98, .062, n=16), "#34506e", None),
          (mural.curve([(-.08, 0, 1), (.08, 0, 1), (.08, .20), (0, .29), (-.08, .20)]), "#34506e", None)]
    s = s[:2] + [(p, c, None if w is None else w) for p, c, w in s[2:]]
    return [(p * k + [a, v], c, w) for p, c, w in s]


def sun(a, v, r):
    out = []
    n = 14
    for i in range(n):
        t = 2 * math.pi * i / n
        d, e = np.array([math.cos(t), math.sin(t)]), np.array([-math.sin(t), math.cos(t)])
        out.append((np.array([d * r * 1.12 - e * r * .15, d * r * (1.62 if i % 2 else 1.42), d * r * 1.12 + e * r * .15]), "#ffc23a", None))
    return [(p + [a, v], c, w) for p, c, w in out] + [(mural.disc(a, v, r, n=44), "#ff9d2e", None), (mural.disc(a, v, r * .86, n=40), "#ffcf4a", None)]


def happy(a, v, r, kind=0, face=None):
    """A round face: 0 smiles, 1 tongue, 2 surprised, 3 with sun glasses."""
    out = [(mural.disc(a, v, r, n=36), face, None)] if face else []
    for s in (-1, 1):
        if kind == 3:
            out.append((rrect(a + s * r * .40 - r * .31, a + s * r * .40 + r * .31, v + r * .02, v + r * .44, r * .14, 4), mural.INK, None))
        else:
            out.append((mural.disc(a + s * r * .36, v + r * .22, r * .13, r * (.20 if kind != 2 else .24), n=16), mural.INK, None))
    if s and kind == 3:
        out.append((poly((a - r * .3, v + r * .32), (a + r * .3, v + r * .32), (a + r * .3, v + r * .42), (a - r * .3, v + r * .42)), mural.INK, None))
    if kind == 2:
        out.append((mural.disc(a, v - r * .40, r * .20, r * .27, n=20), "#7a1f2e", None))
    else:
        t = np.linspace(math.pi, 2 * math.pi, 18)
        out.append((np.column_stack([a + r * .58 * np.cos(t), v - r * .12 + r * .56 * np.sin(t)]), "#7a1f2e", None))
        if kind == 1:
            out.append((mural.disc(a + r * .10, v - r * .60, r * .22, r * .30, n=18), "#ff6f86", None))
    for s in (-1, 1):
        out.append((mural.disc(a + s * r * .68, v - r * .16, r * .14, r * .10, n=12), "#ff9a7a", None))
    return out


def paper(a, v, k, turn, inside, tape="#ffd02e"):
    """A drawing of his, stuck to the wall. Its things in a sheet of 1 x .72 around the middle."""
    s = [(poly((-.5, -.36), (.5, -.36), (.5, .36), (-.5, .36)), "#fffefa", None)] + [(p, c, 0 if w is None else w) for p, c, w in inside]
    s += [(poly((-.12, .30), (.12, .32), (.115, .42), (-.125, .40)), tape, None)]
    return mural.place(s, a, v, k, turn)


def figure(a, v, h, coat, hair="#3a2618"):
    """Somebody as a child draws them."""
    st = lambda p, q, w=.014: mural.ribbon(np.linspace(p, q, 4), w * 2)
    return [(st((a, v + .42 * h), (a - .13 * h, v)), "#2a4f9c", None), (st((a, v + .42 * h), (a + .13 * h, v)), "#2a4f9c", None), (st((a, v + .66 * h), (a - .24 * h, v + .46 * h)), "#c98a5a", None), (st((a, v + .66 * h), (a + .24 * h, v + .46 * h)), "#c98a5a", None),
            (poly((a - .12 * h, v + .36 * h), (a + .12 * h, v + .36 * h), (a + .08 * h, v + .72 * h), (a - .08 * h, v + .72 * h)), coat, None), (mural.disc(a, v + .87 * h, .15 * h, n=18), hair, None), (mural.disc(a, v + .84 * h, .13 * h, n=18), "#d99a6a", None),
            (mural.disc(a - .05 * h, v + .87 * h, .018 * h + .004, n=8), "#2a1a14", None), (mural.disc(a + .05 * h, v + .87 * h, .018 * h + .004, n=8), "#2a1a14", None)]


def heart(a, v, r, col="#e8473f"):
    t = np.linspace(0, 2 * math.pi, 30)[:-1]
    return [(np.column_stack([a + r * 16 * np.sin(t) ** 3 / 17, v + r * (13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)) / 17]), col, None)]


def drawings():
    """Three: the two of them hand in hand; the ship with a sun; a rainbow over his house."""
    grass = lambda c, v: (poly((-.5, -.36), (.5, -.36), (.5, v), (.2, v + .02), (-.1, v - .01), (-.5, v + .02)), c, None)
    one = [grass("#7fce5a", -.24)] + figure(-.14, -.27, .50, "#2f8fe0") + figure(.12, -.27, .34, "#e8473f") + heart(.02, .18, .085) + [(mural.disc(.38, .23, .075, n=16), "#ffcf4a", None)]
    two = [(poly((-.5, -.36), (.5, -.36), (.5, -.17), (-.5, -.17)), "#4fb3e4", None), (poly((-.38, -.06), (.40, -.06), (.31, -.24), (-.30, -.24)), "#2a4f9c", None), (poly((-.26, -.06), (.24, -.06), (.24, .05), (-.26, .05)), "#fbe3b0", None),
           (poly((-.18, .05), (.12, .05), (.12, .14), (-.18, .14)), "#ffffff", None), (poly((-.10, .14), (.02, .14), (.02, .29), (-.10, .29)), "#e8473f", None), (mural.disc(.37, .23, .09, n=18), "#ffcf4a", None)]
    two += [(mural.disc(x, -.15, .024, n=10), "#ffffff", None) for x in (-.22, -.08, .06, .20)] + [(poly((-.2, .06), (-.13, .06), (-.13, .12), (-.2, .12)), "#4fb3e4", None), (poly((-.02, .06), (.05, .06), (.05, .12), (-.02, .12)), "#4fb3e4", None)]
    three = [grass("#7fce5a", -.22)]
    for i, c in enumerate(CRAYON):
        t = np.linspace(0, math.pi, 26); r0, r1 = .44 - .042 * i, .44 - .042 * (i + 1)
        three.append((np.concatenate([np.column_stack([r0 * np.cos(t), -.22 + r0 * 1.12 * np.sin(t)]), np.column_stack([r1 * np.cos(t), -.22 + r1 * 1.12 * np.sin(t)])[::-1]]), c, None))
    three += [(poly((-.12, -.24), (.12, -.24), (.12, -.06), (-.12, -.06)), "#fbe3b0", None), (poly((-.16, -.06), (.16, -.06), (0, .08)), "#e8473f", None), (poly((-.035, -.24), (.035, -.24), (.035, -.12), (-.035, -.12)), "#8a5a30", None)]
    return one, two, three


def group(*lists):
    """Puts lists of shapes behind each other; `within` counts from the start of its own list."""
    out = [(None, None, None)]
    for l in lists:
        n = len(out)
        out += [(p, c, None if w is None else w + n) for p, c, w in l]
    return out


def on_wall(t, lists, a0, a1, v0, v1, world, out, mat="paint"):
    """All of it on one wall between a0..a1 and v0..v1. world(a, v) gives the place, `out` where the wall looks."""
    s = group(*lists)
    s[0] = (poly((a0, v0), (a1, v0), (a1, v1), (a0, v1)), None, None)
    faces = [np.asarray(p, float) if area(p) > 0 else np.asarray(p, float)[::-1] for p, _, _ in s]
    V, T, on = cut_out(faces, [], [c for _, c, _ in s], [w for _, _, w in s])
    P = np.array([world(a, v) for a, v in V], float)
    N = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    good = np.linalg.norm(N, axis=1) > 1e-8
    T, on, N = T[good], on[good], N[good]
    if (N @ np.asarray(out, float)).sum() < 0:
        T = T[:, ::-1]
    table = np.array([rgb(c) if c else (0, 0, 0, 0) for _, c, _ in s])
    t.add(mat, P, T, np.broadcast_to(np.asarray(out, float), (len(T), 3, 3)), V[T], table[on])


def both_sides(t, shapes, at, right, up=(0, 0, 1), mat="paint", gap=.0016):
    """A flat thing that hangs: the picture on both sides."""
    r, u = unit(right), unit(up); o = np.cross(r, u); at = np.asarray(at, float)
    for i, (p, c, _) in enumerate(shapes):
        p = np.asarray(p, float); p = p if area(p) > 0 else p[::-1]
        q = Part(); q.plate(p, (), 0, 0, mat, c)
        for l in q.mats.values():
            for piece in l:
                W, T = np.asarray(piece[0], float), np.asarray(piece[1])
                for s in (1, -1):
                    P = at + W[:, :1] * r + W[:, 1:2] * u + o * s * gap * (i + 1)
                    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]).sum(0) @ o * s
                    t.add(mat, P, T if n > 0 else T[:, ::-1], None, None, rgb(c))


def lantern(t, x, y, z, s):
    """A ship's lamp of brass on the wall at y that looks towards s."""
    t.lathe([(.0001, .0), (.075, .0), (.075, .02), (.0001, .02)], "steel", "#d9a53e", 18, (x, y + s * .01, z + .15))
    t.cyl((x, y, z + .17), (x, y + s * .13, z + .17), .012, "steel", "#d9a53e", 8); t.cyl((x, y + s * .13, z + .17), (x, y + s * .13, z + .12), .010, "steel", "#d9a53e", 8)
    p = Part()
    p.lathe([(.0001, .13), (.03, .125), (.085, .075), (.09, .06), (.0001, .06)][::-1], "steel", "#d9a53e", 20); p.lathe([(.0001, -.10), (.085, -.10), (.085, -.075), (.0001, -.075)], "steel", "#d9a53e", 20)
    p.lathe([(.0001, -.075), (.050, -.07), (.066, -.02), (.062, .03), (.045, .06), (.0001, .06)], "lamp", rgb("#ffc873"), 18)
    for k in range(4):
        a = k * math.pi / 2 + .4; p.cyl((.078 * math.cos(a), .078 * math.sin(a), -.08), (.078 * math.cos(a), .078 * math.sin(a), .065), .006, "steel", "#d9a53e", 6)
    t.put(p, [(x, y + s * .13, z)])


def bunting(t, x, y0, y1, z, sag=.26, n=9, o=0):
    s = np.linspace(0, 1, 40)
    path = [(x, y0 + (y1 - y0) * u, z - sag * 4 * u * (1 - u)) for u in s]
    t.pipe(path, .006, "paint", "#fff4dc", 5)
    for k in range(n):
        u0, u1 = (k + .12) / n, (k + .88) / n; f = lambda u: (y0 + (y1 - y0) * u, z - sag * 4 * u * (1 - u))
        (ya, za), (yb, zb) = f(u0), f(u1)
        P = np.array([(x, ya, za), (x, yb, zb), (x + .012 * math.sin(k * 2.), (ya + yb) / 2, (za + zb) / 2 - .24)]); col = rgb(CRAYON[(k + o) % 6])
        t.add("fabric", P, [(0, 1, 2)], None, None, col); t.add("fabric", P, [(0, 2, 1)], None, None, col)


def cabin(t, parts, egg):
    x0, x1, y0, y1 = L.HUT
    a, b = L.HUTWAY[2], L.HUTWAY[3]
    e = .004
    one, two, three = drawings()
    # north, the wall of the beds and the shelf
    N = [cloud(-20.4, 3.30, .9), cloud(-15.0, 3.05, 1.15), gull(-19.35, 2.95), gull(-18.9, 3.18, .8), mural.place(mural.whale(), -16.60, 2.93, .155, .20), boat(-15.35, 1.63, "#e8473f", "#ffd02e", .95),
         boat(-20.35, 1.55, "#43b757", "#f58a1f", .7, -1), [(mural.drop(-15.95 + .13 * i, 3.52 + .07 * (i % 2), .05), "#9bdcf2", None) for i in range(3)], sea(x0, x1, o=.3)]
    on_wall(t, N, x0, x1, RAIL, H - Z - .04, lambda u, v: (u, y0 + e, Z + v), (0, 1, 0))
    # south, the wall of the desk: the sun goes down in the sea
    S = [sun(17.22, 2.00, .50), happy(17.22, 2.08, .43, 0), cloud(19.0, 3.28, 1.1), cloud(15.2, 3.25, .8), gull(16.2, 3.10), gull(18.0, 3.02, .8), balloon(21.35, 3.00, .95), boat(17.72, 1.60, "#2f8fe0", "#e8473f", .62), submarine(22.75, 1.98, .85), sea(-x1, -x0, o=.7),
         mural.place(mural.fish("#f58a1f", "#fff6e6", "#e0601a"), 20.75, 1.33, .055), mural.place(mural.fish("#ffd23c", "#ffffff", "#f0a92a"), 14.75, 1.32, .05, 0., True)]
    on_wall(t, S, -x1, -x0, RAIL, H - Z - .04, lambda u, v: (-u, y1 - e, Z + v), (0, -1, 0))
    # the way in: on his right a lighthouse that shows the way, on his left what lives in the sea
    W = [lighthouse(-11.65, 1.40, .86), gull(-12.75, 2.55), gull(-10.35, 2.75, .8), cloud(-13.1, 3.25, .9), cloud(-10.3, 3.35, .8), boat(-13.05, 1.60, "#8a56d0", "#ffd02e", .9), sea(x1, -9.3, o=.1)]
    on_wall(t, W, x1 + .02, -9.32, RAIL, H - Z - .04, lambda u, v: (u, a + e, Z + v), (0, 1, 0))
    U = [mural.place(mural.turtle(), 10.35, 2.62, .115, .12, True), mural.place(mural.fish("#e8468f", "#ffd4e6", "#b82c6c"), 13.35, 2.95, .10), mural.place(mural.fish("#ffd23c", "#ffffff", "#f0a92a"), 12.35, 3.12, .085),
         mural.place(mural.star(), 10.0, 1.62, .15, .2), [(mural.disc(11.3 + .11 * i, 2.98 + .13 * (i % 3), .025 + .012 * (i % 2), n=14), "#9bdcf2", None) for i in range(4)], sea(9.3, -x1, .1 + 1.42, .5)]
    on_wall(t, U, 9.32, -x1 - .02, RAIL, H - Z - .04, lambda u, v: (-u, b - e, Z + v), (0, -1, 0))
    for lo, hi in ((y0, a), (b, y1)):
        on_wall(t, [sea(lo, hi, o=.6)], lo + .01, hi - .01, RAIL, H - Z - .04, lambda u, v: (x1 - e, u, Z + v), (-1, 0, 0))
    # his drawings over the desk, on paper that stands away from the wall a little
    for (d, x, v, k, turn, c) in ((one, -20.80, 2.12, .50, .06, "#43b757"), (two, -21.42, 1.92, .46, -.09, "#e8473f"), (three, -20.86, 1.62, .44, .03, "#2f8fe0")):
        on_wall(t, [mural.place(paper(0, 0, 1., 0, d, c), 0, 0, k, turn)], -.4, .4, -.4, .4, lambda u, v_: (x - u, y1 - .016, Z + v + v_), (0, -1, 0))
    # the shelf with a rail of rope: here sits what he won in the arcade (IslandSpeelShow.cpp puts it there)
    t.box(-18.10, -16.10, y0, y0 + .30, Z + 1.78, Z + 1.82, "wood", "#e2a964", .01)
    for x in (-17.9, -16.3):
        t.box(x - .02, x + .02, y0, y0 + .24, Z + 1.60, Z + 1.78, "wood", "#c98a4c", .01)
    for x in (-18.06, -17.1, -16.14):
        t.cyl((x, y0 + .28, Z + 1.82), (x, y0 + .28, Z + 1.93), .011, "steel", "#f2cf7a", 8)
    t.pipe([(-18.06 + 1.92 * u, y0 + .28, Z + 1.92 - .022 * abs(math.sin(u * 2 * math.pi))) for u in np.linspace(0, 1, 33)], .009, "fabric", "#f4e3bd", 6)
    # lanterns
    for x, y, s in ((-14.50, y1, -1), (-18.25, y0, 1), (-12.85, a, 1), (-11.55, b, -1)):
        lantern(t, x, y, Z + (2.62 if x > -14 else 2.42), s)
    # flags across, under the beams
    for i, (x, lo, hi) in enumerate(((-20.2, y0, y1), (-17.6, y0, y1), (-10.35, a, b))):
        bunting(t, x, lo, hi, H - .30, .30 if i < 2 else .16, 13 if i < 2 else 8, i * 2)
    # stars on the ceiling that keep a little light
    rng = np.random.default_rng(12)
    for k in range(46):
        x, y = rng.uniform(x0 + .3, x1 - .2), rng.uniform(y0 + .3, y1 - .3); r = rng.uniform(.03, .075)
        q = np.array([(r * (1 if i % 2 == 0 else .45) * math.cos(i * math.pi / 5), r * (1 if i % 2 == 0 else .45) * math.sin(i * math.pi / 5)) for i in range(10)])[::-1]
        P = np.column_stack([q + [x, y], np.full(10, H - .046)]); P = np.vstack([P, [(x, y, H - .046)]])
        t.add("glowpaint", P, [(10, (i + 1) % 10, i) for i in range(10)], None, None, rgb("#ffe58a", .55)); t.add("glowpaint", P, [(10, i, (i + 1) % 10) for i in range(10)], None, None, rgb("#ffe58a", .55))
    # fish of paper on threads before the window
    for k, (x, y, z, c) in enumerate(((-22.55, -3.9, 2.95, 0), (-22.75, -3.35, 3.18, 1), (-22.45, -2.75, 2.98, 2), (-22.7, -2.2, 3.22, 3), (-22.5, -1.65, 3.0, 4))):
        col = (("#f58a1f", "#fff6e6", "#e0601a"), ("#ffd23c", "#ffffff", "#f0a92a"), ("#e8468f", "#ffd4e6", "#b82c6c"), ("#7a4fc0", "#e2d2ff", "#5a3496"), ("#35b36a", "#e6ffd9", "#1f8a4c"))[c]
        s = [(p * .062, q, w) for p, q, w in mural.fish(*col)]
        both_sides(t, [v for v in s if v[2] is None], (x, y, Z + z), (.25 * (-1) ** k, 1, 0)); t.cyl((x, y, Z + z + .07), (x, y, H - .1), .0025, "paint", "#e9edf0", 4)
    # a crate with toys beside the way in, a bucket with shells, his slippers and a book by the bed, his bag on the wall
    cx, cy = -14.80, -.60
    for s in (-1, 1):
        for k in range(3):
            t.box(cx - .42, cx + .42, cy + s * .26 - .014, cy + s * .26 + .014, Z + .03 + k * .135, Z + .15 + k * .135, "wood", "#d99f5c", .008); t.box(cx + s * .42 - .014, cx + s * .42 + .014, cy - .26, cy + .26, Z + .03 + k * .135, Z + .15 + k * .135, "wood", "#d99f5c", .008)
    t.box(cx - .41, cx + .41, cy - .25, cy + .25, Z + .02, Z + .24, "fabric", "#7a4a24", 0)
    egg(t, (cx - .20, cy, Z + .40), (.165, .165, .165), "gloss", "#ffffff", 22, 12)
    for k in range(6):
        q = Part(); q.lathe([(.166 * math.cos(v), .166 * math.sin(v)) for v in np.linspace(-math.pi / 2, math.pi / 2, 13)], "gloss", ("#e8473f", "#ffd02e", "#2f8fe0")[k % 3], 5, turn=(k * math.pi / 3 - .27, k * math.pi / 3 + .27)); t.put(q, [(cx - .20, cy, Z + .40)], R=rotx(.5) @ roty(.4))
    for k, (dx, dy, dz, w, s) in enumerate(((.10, -.08, .24, .3, 1.35), (.27, .07, .24, -2.2, 1.35))):
        p = Part(); p.merge(parts[("Knuffel3", "Knuffel6")[k]]); t.put(p, [(cx + dx, cy + dy, Z + dz)], w, s)
    t.lathe([(.0001, 0), (.085, 0), (.115, .19), (.122, .19), (.122, .205), (.105, .205), (.08, .12), (.0001, .12)], "gloss", "#ffd02e", 22, (-23.30, -4.98 + .1, Z)); 
    q = Part(); q.pipe([(.115 * math.cos(v), 0, .20 + .10 * math.sin(v)) for v in np.linspace(0, math.pi, 14)], .007, "gloss", "#e8473f", 6); t.put(q, [(-23.30, -4.88, Z)], .5)
    for k, (dx, dy, c) in enumerate(((.03, .02, "#ff9ac0"), (-.04, .03, "#fff2d8"), (.0, -.045, "#ffb35a"))):
        egg(t, (-23.30 + dx, -4.88 + dy, Z + .15), (.045, .034, .03), "gloss", c, 10, 6)
    for s in (-1, 1):
        egg(t, (-20.45, -4.70 + s * .085, Z + .03), (.115, .048, .030), "fabric", "#e8473f", 14, 7); egg(t, (-20.41, -4.70 + s * .085, Z + .055), (.060, .05, .035), "fabric", "#ffd02e", 12, 6)
    t.box(-23.70, -23.40, -2.35, -1.95, Z + .54, Z + .565, "paint", "#2f8fe0", .006); t.box(-23.69, -23.41, -2.34, -1.96, Z + .565, Z + .582, "paint", "#fffaf0", .004)
    on_wall(t, [[(p * .28, c, w) for p, c, w in boat(0, -.32, "#e8473f", "#ffd02e", .9)]], -.13, .13, -.18, .18, lambda u, v: (-23.55 - v, -2.15 - u, Z + .5835), (0, 0, 1))
    x = -11.85                                                                # his bag on the third hook
    t.cyl((x, b - .02, Z + 1.74), (x, b - .12, Z + 1.76), .012, "steel", "#f2cf7a", 6)
    t.box(x - .17, x + .17, b - .22, b - .04, Z + 1.16, Z + 1.60, "fabric", "#e8473f", .075); t.box(x - .175, x + .175, b - .232, b - .05, Z + 1.44, Z + 1.61, "fabric", "#c9352f", .06); t.box(x - .125, x + .125, b - .262, b - .20, Z + 1.19, Z + 1.40, "fabric", "#ffd02e", .028)
    t.pipe([(x + .05 * math.cos(v), b - .11, Z + 1.62 + .12 * math.sin(v)) for v in np.linspace(0, math.pi, 10)], .012, "fabric", "#b52a26", 6)
    q = Part(); q.plate(np.array([(.05 * (1 if i % 2 == 0 else .45) * math.cos(i * math.pi / 5 + math.pi / 2), .05 * (1 if i % 2 == 0 else .45) * math.sin(i * math.pi / 5 + math.pi / 2)) for i in range(10)]), (), 0, 0, "fabric", "#ffffff")
    t.put(q, [(x, b - .264, Z + 1.295)], R=np.array([[1., 0, 0], [0, 0, -1], [0, 1, 0]]))


def booth_side(t):
    """The side of the photo booth that looks out over the promenade: a strip with four silly pictures."""
    x, y0, y1 = L.BOOTH[1] + .004, L.ARCADE[2], L.BOOTH[3]
    m = -(y0 + y1) / 2
    strip = [(rrect(-.36, .36, -1.02, 1.02, .05, 4), "#2a2140", None)]
    for k, (c, kind) in enumerate((("#ff62a8", 0), ("#37c4ee", 1), ("#7bdc6a", 2), ("#9a6cf0", 3))):
        v = .765 - .51 * k
        strip.append((rrect(-.25, .25, v - .225, v + .225, .03, 3), c, None)); strip += happy(0, v, .185, kind, "#ffd23a")
    for s in (-1, 1):
        for k in range(14):
            strip.append((rrect(s * .305 - .022, s * .305 + .022, -.96 + k * .1475 - .032, -.96 + k * .1475 + .032, .01, 2), "#fff7e6", None))
    stars = [(np.array([(r * (1 if i % 2 == 0 else .45) * math.cos(i * math.pi / 5 + w), r * (1 if i % 2 == 0 else .45) * math.sin(i * math.pi / 5 + w)) for i in range(10)]) + [m + u, v], c, None)
             for u, v, r, w, c in ((-.66, 1.85, .16, .3, "#ff4f8e"), (.68, .45, .17, .9, "#2f8fe0"), (-.62, .42, .11, 1.2, "#ffffff"), (.64, 1.98, .12, .1, "#ffffff"), (.66, 1.22, .09, .5, "#ff4f8e"), (-.68, 1.12, .09, .8, "#2f8fe0"))]
    on_wall(t, [stars, mural.place(strip, m, 1.18, 1., -.10)], m - .88, m + .88, .04, 2.32, lambda u, v: (x, -u, Z + v), (1, 0, 0), "gloss")


def booth_back(t):
    """Inside the booth, the long wall beside him: a sun that bursts, strips of pictures stuck on it askew, faces and stars. It was one bare pale wall in half his picture."""
    x0, x1 = L.BOOTH[0] + .10, -13.352
    y = L.ARCADE[2] + .083
    cx, cv = -14.35, .62
    rays = []
    for k in range(26):
        w0, w1 = k * math.pi / 13, (k + .5) * math.pi / 13
        rays.append((poly((cx, cv), (cx + 5 * math.cos(w0), cv + 5 * math.sin(w0)), (cx + 5 * math.cos(w1), cv + 5 * math.sin(w1))), "#ffc22e", None))
    lists = [[(poly((x0 - .1, -.1), (x1 + .1, -.1), (x1 + .1, 2.5), (x0 - .1, 2.5)), "#ff8f3a", None)], rays]

    def strip(a, v, turn, cols, kinds, size):
        one = [(rrect(-.36, .36, -1.02, 1.02, .05, 4), "#fffaf0", None)]
        for k, (c, kind) in enumerate(zip(cols, kinds)):
            h = .765 - .51 * k
            one.append((rrect(-.29, .29, h - .225, h + .225, .02, 3), c, None)); one += happy(0, h, .185, kind, "#ffd9b8" if k % 2 else "#ffd23a")
        lists.append(mural.place(one, a, v, size, turn))
    strip(-14.02, 1.42, .13, ("#37c4ee", "#ff62a8", "#7bdc6a", "#9a6cf0"), (1, 3, 0, 2), .72)
    strip(-14.72, 1.28, -.16, ("#ff62a8", "#7bdc6a", "#37c4ee", "#ff9a26"), (3, 2, 1, 0), .62)
    strip(-15.95, 1.42, .09, ("#9a6cf0", "#37c4ee", "#ffd02e", "#ff62a8"), (0, 1, 3, 2), .58)
    lists.append(happy(-15.24, 1.86, .27, 3, "#ffe14d"))
    for u, v, r, w, c in ((-14.42, 2.05, .13, .3, "#ffffff"), (-13.62, .56, .15, .9, "#ff4f8e"), (-14.44, .42, .12, 1.2, "#2f8fe0"), (-15.35, 1.34, .11, .1, "#ff4f8e"), (-16.25, .62, .12, .5, "#ffffff"), (-15.62, 2.12, .09, .8, "#2f8fe0"), (-13.56, 2.13, .10, .2, "#ff4f8e")):
        lists.append([(np.array([(r * (1 if i % 2 == 0 else .45) * math.cos(i * math.pi / 5 + w), r * (1 if i % 2 == 0 else .45) * math.sin(i * math.pi / 5 + w)) for i in range(10)]) + [u, v], c, None)])
    on_wall(t, lists, x0 + .001, x1, .012, 2.318, lambda u, v: (u, y, Z + v), (0, 1, 0), "paint")


# ================================================================== the hungry penguins
HINGE = (-.235, .66)


def penguin(body, head, egg):
    """The body stands on z 0 and looks along +x. The head turns round its own origin, which lies on the axis at the height of the hinge; it opens about y at x = HINGE[0]."""
    BLUE, WHITE_, BEAK, RED = "#2f78c4", "#fdfcf6", "#ff9a26", "#8a1f30"
    body.lathe([(.0001, .0), (.25, 0), (.30, .06), (.325, .24), (.315, .45), (.285, .62), (.272, .66), (.255, .655), (.245, .50), (.0001, .46)], "gloss", BLUE, 32)
    body.lathe([(.252, .652), (.243, .50), (.0001, .465)], "paint", RED, 28); body.lathe([(.0001, .468), (.243, .503), (.252, .655)][::-1], "paint", RED, 28)
    egg(body, (.080, 0, .325), (.285, .268, .285), "gloss", WHITE_, 28, 16)
    for s in (-1, 1):
        egg(body, (.21, s * .125, .028), (.15, .085, .040), "gloss", BEAK, 16, 8)
        egg(body, (-.01, s * .335, .37), (.085, .040, .20), "gloss", "#245f9e", 16, 10, R=rotx(-s * .28))
    n = 10
    for k in range(n):                                                        # a scarf of two colours
        body.lathe([(.292 + .036 * math.cos(v), .60 + .040 * math.sin(v)) for v in np.linspace(0, 2 * math.pi, 11)], "fabric", ("#e8473f", "#ffe07a")[k % 2], 4, turn=(k * 2 * math.pi / n, (k + 1) * 2 * math.pi / n))
    for k in range(4):
        body.box(.315 - .006 * k, .345 - .006 * k, .11, .19, .575 - .075 * (k + 1), .575 - .075 * k, "fabric", ("#e8473f", "#ffe07a")[k % 2], .006)
    egg(body, (.31, 0, .655), (.125, .10, .028), "gloss", BEAK, 18, 8)
    # the head: a dome, a white face, large eyes, the upper half of the beak, a woollen hat with a bobble
    head.lathe([(.280, .0), (.284, .06), (.272, .14), (.235, .225), (.165, .285), (.08, .312), (.0001, .318)], "gloss", BLUE, 32); head.lathe([(.0001, .004), (.279, .001)][::-1], "paint", RED, 28)
    for s in (-1, 1):
        egg(head, (.155, s * .085, .125), (.135, .118, .105), "gloss", WHITE_, 20, 12)
        egg(head, (.268, s * .078, .150), (.028, .044, .056), "gloss", "#1a2233", 16, 10); egg(head, (.291, s * .078 + .012, .170), (.010, .014, .016), "gloss", "#ffffff", 10, 6)
        egg(head, (.225, s * .178, .075), (.030, .040, .026), "gloss", "#ff9aa6", 12, 7)
    egg(head, (.31, 0, .045), (.135, .098, .046), "gloss", BEAK, 20, 10)
    head.lathe([(.262, .185), (.275, .20), (.275, .235), (.250, .25)], "fabric", "#ffffff", 28); head.lathe([(.252, .235), (.215, .325), (.13, .395), (.0001, .415)], "fabric", "#ffc928", 28); egg(head, (0, 0, .445), (.062, .062, .062), "fabric", "#ffffff", 16, 10)
