"""The promenade inside the ship: lobby, shops, ice cream, toys, theatre, carousel, the sphere of light and the glass lifts."""
import functools
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *

Z = L.Z_PROM
C = L.Z_HALL
W = "#f4f6f7"
CREAM = "#f6f0e2"
GOLD = "#f2cf7a"


def E_(s, y):
    """Right-hand direction for someone who looks at a wall on side s (+1 is the east wall, its face looks to -x)."""
    return (0, s, 0) if s > 0 else (0, -1, 0)


def R_in(s):
    """Right for a face that looks to the middle of the hall: n = (-s,0,0), right = n x up."""
    return np.cross([-s, 0, 0], [0, 0, 1.0])


def floor(parts):
    t = parts["Promenade"]
    x0, x1, y0, y1 = L.HALL
    z = Z
    t.plate(rect(x0, x1, y0, y1), (), z, 0, "stone", "#f3ead8")
    for (a, b, c, d), col in ((L.LOBBY, "#eef1f2"), (L.TOYS, "#fbe6a6"), (L.ICE, "#fbdbe6")):
        t.plate(rect(a, b + (.3 if b > 20 else 0), c, d), (), z, 0, "stone" if b > 20 else "rubber" if col == "#fbe6a6" else "mosaic", col)
    # two ribbons of waves through the whole hall and a round carpet under the sphere and the carousel
    ys = np.linspace(y0 + .6, y1 - .6, 150)
    for k, (c, w, o, m) in enumerate((("#2f87c4", .62, 0, 1), ("#8fd0ea", .22, .62, 1), ("#e2b65a", .10, .95, 1))):
        for s in (-1, 1):
            cx = s * (5.1 + .55 * np.sin(ys * .42)) + s * o
            t.sheet([np.column_stack([cx - w / 2, ys, np.full(150, z + .006 + k * .001)]), np.column_stack([cx + w / 2, ys, np.full(150, z + .006 + k * .001)])], "mosaic", c, flip=True)
    for (x, y, r), cols in (((0, -16.5, 4.4), ("#14457f", "#2f87c4", "#8fd0ea", "#f5fafb")), ((0, 14.5, 5.3), ("#b02a36", "#f2cf7a", "#f7efe0", "#b02a36"))):
        for k, c in enumerate(cols):
            t.plate(circle(x, y, r - .28 * k * (1 if k < 3 else 1.6), 56), (), z + .010 + k * .002, 0, "mosaic", c)
    # the way: from the door to the hall, then to the lifts
    path = [(20.5, -21.6, PI), (16.5, -21.6, PI), (12.0, -21.6, PI), (7.6, -20.6, PI)] + [(2.6, y, PI / 2) for y in (-9.0, -5.0, 4.0)] + [(6.9, 10.0, PI / 2), (6.9, 16.0, PI / 2), (5.4, 23.2, PI / 2), (5.4, 26.6, PI / 2), (-5.4, 26.6, PI / 2)]
    for x, y, a in path:
        floor_arrow(t, x, y, z + .006, a, 1.4, "#f5f5f2", "mosaic")
    floor_sign(t, "p_lift", 5.4, 24.9, z + .008, PI / 2, 1.4)
    floor_sign(t, "p_lift", -5.4, 24.9, z + .008, PI / 2, 1.4)
    floor_sign(t, "p_ijs", 8.2, 12.8, z + .008, 0, 1.4)
    floor_sign(t, "p_speelgoed", 8.2, -3.8, z + .008, 0, 1.4)
    floor_sign(t, "p_lift", 14.2, -21.6, z + .008, PI, 1.4)
    floor_sign(t, "p_theater", 0, -30.4, z + .008, -PI / 2, 1.4)


def shopfront(t, g, s, y0, y1, pic, name, col, seedv=0, awn=True):
    """A closed shop: window with a lit picture set back, glass, awning and the sign."""
    x = s * 9.0
    r = R_in(s)
    w = y1 - y0
    yc = (y0 + y1) / 2
    d = s                                           # into the wall
    a, b = sorted((x, x + d * .65))
    z = Z
    # frame
    t.box(a, b, y0, y0 + .22, z, z + 3.75, "gloss", col, .04)
    t.box(a, b, y1 - .22, y1, z, z + 3.75, "gloss", col, .04)
    t.box(a, b, y0, y1, z, z + .42, "gloss", col, .04)
    t.box(a, b, y0, y1, z + 3.1, z + 4.05, "gloss", col, .05)
    ww = w - .44
    pw = min(ww, 3.0)
    # the pictures stand side by side, mirrored, so that the room runs on
    n = max(1, int(round(ww / 2.7)))
    for i in range(n):
        uv = atlas.shop_uv(pic)
        if i % 2:
            uv = uv[[2, 1, 0, 3]]
        atlas.pictures(t, [(x + d * .62, y0 + .22 + ww * (i + .5) / n, z + 1.76)], r, (0, 0, 1), ww / n, 2.70, [uv], [rgb(WHITE)], "shop")
    for i in range(1, n):
        y = y0 + .22 + ww * i / n
        t.box(*sorted((x + d * .02, x + d * .10)), y - .035, y + .035, z + .42, z + 3.1, "gloss", col, .01)
    P = np.array([(x + d * .06, y0 + .2, z + .42), (x + d * .06, y1 - .2, z + .42), (x + d * .06, y1 - .2, z + 3.1), (x + d * .06, y0 + .2, z + 3.1)])
    T = np.array([(0, 1, 2), (0, 2, 3)])
    f = np.cross(P[1] - P[0], P[2] - P[0])
    g.add("glass", P, T if f[0] * -d > 0 else T[:, ::-1], None, None, rgb("#e9f5f8"))
    # things in the window, in front of the picture
    rng = np.random.default_rng(int(abs(yc) * 10) + 3)
    t.box(*sorted((x + d * .12, x + d * .6)), y0 + .22, y1 - .22, z + .42, z + .50, "wood", "#f0c890", .01)
    for y in np.arange(y0 + .6, y1 - .5, .62):
        c = CHEER[int(rng.integers(0, 6))]
        p = (x + d * .32, y, z + .50)
        k = pic
        if k == 0:
            for j in range(int(rng.integers(2, 5))):
                t.box(p[0] - .11, p[0] + .11, y - .16, y + .16, p[2] + j * .05, p[2] + j * .05 + .045, "paint", CHEER[int(rng.integers(0, 6))], .006)
        elif k == 1:
            t.lathe([(0, 0), (.12, 0), (.12, .02), (.02, .04), (.02, .22), (.09, .25), (.12, .42), (.08, .60), (0, .61)], "fabric", c, 12, p)
        elif k == 2:
            t.lathe([(0, 0), (.15, 0), (.15, .02), (.03, .04), (.03, .14), (.20, .16), (.20, .18), (.15, .18), (.15, .27), (.0, .29)], "gloss", ("#fff3e0", "#f7c6d6", "#8a5638")[int(rng.integers(0, 3))], 18, p)
            t.ball((p[0], y, p[2] + .31), .03, "gloss", "#d8242b", 8, 6)
        else:
            t.box(p[0] - .12, p[0] + .12, y - .14, y + .14, p[2], p[2] + .24, "gloss", c, .015)
            t.box(p[0] - .125, p[0] + .125, y - .025, y + .025, p[2], p[2] + .245, "gloss", "#f7f3e8", .004)
    for y in np.arange(y0 + .8, y1 - .5, 1.3):
        t.cyl((x + d * .35, y, z + 3.06), (x + d * .35, y, z + 3.1), .08, "lamp", rgb("#fff0d0"), 12)
    if awn:
        n = int(w / .42)
        ys = np.linspace(y0 + .05, y1 - .05, n + 1)
        P = [[(x - d * o, y, zz) for y in ys] for o, zz in ((-.02, z + 3.12), (.95, z + 2.86), (.97, z + 2.70))]
        t.sheet(P, "fabric", np.array([[rgb(col if j % 2 else "#fbf6ea") for j in range(n)] for _ in range(2)]), smooth=False, two=True)
    atlas.panel(t, name, (x - d * .12, yc, z + 3.62), r, h=.62, col=col)
    t.box(*sorted((x - d * .05, x - d * .10)), yc - 1.9, yc + 1.9, z + 4.0, z + 4.05, "glow", rgb("#ffe3ae"), 0)


def pilaster(t, s, y, z0=Z, z1=C - .5, w=.62):
    x = s * 9.0
    t.box(*sorted((x + s * .1, x - s * .28)), y - w / 2, y + w / 2, z0, z1, "paint", CREAM, .05)
    t.box(*sorted((x + s * .1, x - s * .36)), y - w / 2 - .06, y + w / 2 + .06, z0, z0 + .34, "stone", "#cdbb9c", .03)
    t.box(*sorted((x - s * .28, x - s * .31)), y - .05, y + .05, z0 + .5, z1 - .2, "lamp", rgb("#ffe6bc"), 0)


def walls(parts):
    t, g, sh = parts["Promenade"], parts["ShopGlass"], parts["Shops"]
    x0, x1, y0, y1 = L.HALL
    rng = np.random.default_rng(12)
    # above the shops: two galleries with rails, windows behind them, everywhere the same rhythm
    for s in (-1, 1):
        x = s * 9.0
        for (z0, z1, nm) in ((13.05, 16.55, 0), (16.55, 20.0, 1)):
            t.box(*sorted((x + s * .1, x - s * 1.15)), y0, y1, z0, z0 + .32, "paint", CREAM, .04)
            t.box(*sorted((x - s * 1.14, x - s * 1.19)), y0, y1, z0 + .08, z0 + .20, "lamp", rgb("#7fdcff" if nm == 0 else "#ffd9a0"), .01)
            rail(t, g, x - s * 1.05, y0 + .1, x - s * 1.05, y1 - .1, z0 + .32, "glass", 1.05)
            t.sheet([[(x, y0, z0 + .3), (x, y1, z0 + .3)], [(x, y0, z1), (x, y1, z1)]], "paint", "#efe4cf", flip=s < 0)
            for k, y in enumerate(np.arange(y0 + 1.75, y1, 3.0)):
                if abs((y - y0) % 6) < .4:
                    pass
                if nm == 0:
                    uv = atlas.hall_uv(k % 4)
                    a = rng.uniform(0, .6)
                    w_ = uv[2] - uv[0]
                    uv = np.array([uv[0] + a * w_, uv[1], uv[0] + (a + .4) * w_, uv[3]])
                else:
                    uv = atlas.cabin_uv(rng.integers(0, 32))
                atlas.pictures(t, [(x - s * .03, y, z0 + 1.75)], R_in(s), (0, 0, 1), 2.35, 2.5, [uv], [rgb("#fff2dc")], "shop")
                t.boxes([[*sorted((x - s * .01, x - s * .09)), y - 1.25, y + 1.25, z0 + 1.75 + e, z0 + 1.75 + e + .09] for e in (-1.34, 1.25)], "wood", "#f0c890", .012)
                t.boxes([[*sorted((x - s * .01, x - s * .09)), y + e, y + e + .09, z0 + .45, z0 + 3.05] for e in (-1.28, 1.19)], "wood", "#f0c890", .012)
            for y in np.arange(y0 + 3.2, y1 - 1, 6.0):          # plants in the gallery
                t.box(*sorted((x - s * .95, x - s * .65)), y - .7, y + .7, z0 + .32, z0 + .80, "gloss", W, .03)
                greenery(t, [(x - s * .80, y - .35, z0 + .76), (x - s * .80, y + .35, z0 + .76)], rng, ("fern",), 1.1, .1, True)
        for y in np.arange(y0 + .25, y1, 6.0 - .0417):
            if s > 0 and (L.LOBBY[2] + .5 < y < L.LOBBY[3] - .5 or L.TOYS[2] + .5 < y < L.TOYS[3] - .5 or L.ICE[2] + .5 < y < L.ICE[3] - .5):
                pilaster(t, s, y, 13.0)
            else:
                pilaster(t, s, y)
    # the west side: six shops; the east: what is left beside the three open rooms
    names = (("s_boeken", 0, "#1f6a5c"), ("s_kleding", 1, "#22303c"), ("s_cadeau", 1, "#6a3fa0"), ("s_bakker", 2, "#b5713c"), ("s_snoep", 2, "#e8609a"), ("s_boeken", 0, "#1f6a5c"),
             ("s_pizza", 2, "#b02a20"), ("s_cadeau", 1, "#6a3fa0"), ("s_snoep", 2, "#e8609a"), ("s_kleding", 1, "#22303c"), ("s_bakker", 2, "#b5713c"), ("s_pizza", 2, "#b02a20"))
    for k in range(12):
        if k in (2, 3, 5):                                  # the arcade and his cabin are open (speel.py)
            continue
        a = y0 + .6 + k * 5.958
        shopfront(sh, g, -1, a, a + 5.3, names[k][1], names[k][0], names[k][2])
    for (a, b, k) in ((-35.4, -30.4, 3), (-29.9, -27.2, 4), (20.0, 25.2, 1), (30.0, 35.4, 0)):
        if b - a > 3:
            shopfront(sh, g, 1, a, b, names[k][1], names[k][0], names[k][2])
        else:
            t.box(9.0, 9.3, a, b, Z, 13.1, "paint", "#efe4cf", 0)
            atlas.panel(t, "v_poster1", (8.95, (a + b) / 2, Z + 2.2), R_in(1), h=2.2)
    t.box(9.0, 9.3, 25.2, 30.0, Z, 13.1, "paint", "#efe4cf", 0)
    atlas.panel(t, "v_dek", (8.95, 27.6, Z + 2.3), R_in(1), w=4.2)
    for a, b in ((-13.0, -10.5), (3.0, 6.0)):               # piers between the rooms
        t.box(8.9, 9.6, a, b, Z, 13.1, "paint", CREAM, .05)
    atlas.panel(t, "v_poster0", (8.86, -11.75, Z + 2.2), R_in(1), h=2.3)
    atlas.panel(t, "p_lift", (8.86, 4.5, Z + 2.6), R_in(1), h=1.5)
    for x in (-9, 9):
        pass
    # ceiling: white beams with a painted sky that glows between them
    ya = np.arange(y0, y1 + .1, 6.0)
    for k in range(12):
        uv = atlas.signs()["v_lucht"]
        u0, v0, u1, v1 = uv[:4]
        if k % 2:
            u0, u1 = u1, u0
        c = np.array([0, (ya[k] + ya[k + 1]) / 2, C - .06])
        # looks down: the reader lies on his back
        P = np.array([(-6.6, ya[k] + .25, C - .06), (-6.6, ya[k + 1] - .25, C - .06), (6.6, ya[k + 1] - .25, C - .06), (6.6, ya[k] + .25, C - .06)])
        U = np.array([(u0, v0), (u1, v0), (u1, v1), (u0, v1)])
        T = np.array([(0, 1, 2), (0, 2, 3)])
        f = np.cross(P[1] - P[0], P[2] - P[0])
        T = T if f[2] < 0 else T[:, ::-1]
        t.add("screen", P, T, None, U[T], rgb("#d8d8d8"))
    for y in ya:
        t.box(-9, 9, y - .28, y + .28, C - .55, C, "paint", CREAM, .06)
    for s in (-1, 1):
        t.box(*sorted((s * 6.5, s * 9)), y0, y1, C - .42, C, "paint", CREAM, .05)
        t.box(*sorted((s * 6.45, s * 6.52)), y0, y1, C - .36, C - .26, "lamp", rgb("#ffe3ae"), 0)
    # garlands and hanging balloons
    for y in np.arange(-33, 34, 6.0):
        garland(t, (-7.9, y, 17.6), (7.9, y, 17.6), 1.1, .62, ("#ffe3ae",), .05) if abs(y + 16.5) > 3.6 else None
    for k, (x, y, z, c) in enumerate(((-4.6, -27.5, 16.6, "#e2262c"), (4.8, -25.0, 15.6, "#fdc51c"), (-4.4, -4.0, 16.8, "#35b6d4"), (4.5, 1.0, 15.9, "#57b947"), (-4.8, 25.0, 16.4, "#e8468f"), (3.9, 22.4, 16.9, "#f27a35"))):
        balloon(t, (x, y, z), c)


def balloon(t, at, col):
    """Hot-air balloon, 2 m, hung on a wire; lit from inside."""
    x, y, z = at
    prof = [(.16, -.72), (.42, -.42), (.74, -.05), (.86, .35), (.80, .74), (.55, 1.05), (.25, 1.2), (0, 1.24)]
    n = 16
    a = np.arange(n + 1) / n * 2 * PI
    P = [[(r * math.cos(v), r * math.sin(v), h) for v in a] for r, h in prof]
    c = np.array([[rgb(col if (j // 2) % 2 else "#fbf6ea", .55) for j in range(n)] for _ in range(len(prof) - 1)])
    p = Part()
    p.sheet(P, "glowpaint", c, flip=True)
    p.lathe([(.16, -.72), (.14, -.72), (.0, -.5)], "lamp", rgb("#ffe0a0"), 12, hard=80)
    p.boxes([[-.17, .17, -.17, .17, -1.25, -.98]], "wood", "#e8b878", .02)
    for q in ((-.15, -.15), (.15, -.15), (-.15, .15), (.15, .15)):
        p.cyl((q[0], q[1], -1.0), (q[0] * .9, q[1] * .9, -.70), .008, "paint", "#5b4636", 4)
    t.put(p, [at], x)
    t.cyl((x, y, z + 1.22), (x, y, C - .1), .008, "steel", WHITE, 4, caps=False)


def lobby(parts):
    t, g = parts["Promenade"], parts["ShopGlass"]
    x0, x1, y0, y1 = L.LOBBY
    x1 = 23.6
    h = L.Z_SHOP
    for y, fl in ((y0, False), (y1, True)):
        t.wall(np.array([(x0, y), (x1 + .4, y)]), Z, h, "paint", "#e4f0f6", closed=False, flip=not fl)
    for a, b in ((y0, L.HULLDOOR[0]), (L.HULLDOOR[1], y1)):
        t.wall(np.array([(x1, a), (x1, b)]), Z, h, "paint", "#e4f0f6", closed=False, flip=True)
    t.wall(np.array([(x1, L.HULLDOOR[0]), (x1, L.HULLDOOR[1])]), 12.5, h, "paint", "#e4f0f6", closed=False, flip=True)
    t.plate(rect(x0 - .1, x1, y0, y1), (), h, .01, "paint", W)
    t.box(8.75, 9.35, y0, y1, 12.95, 13.45, "gloss", "#14457f", .05)
    atlas.panel(t, "s_balie", (7.70, -20.0, 13.95), R_in(1), w=4.6)
    # wooden ceiling with rings of light
    slats(t, x0 + .2, x1 - .1, y0 + .1, y1 - .1, h - .22, "wood", "#f0c890", .30, "y", .07, .16)
    for x in (12.2, 16.4, 20.6):
        a = np.arange(40) / 40 * 2 * PI
        for r, c in ((1.5, "#fff0d4"), (1.0, "#a8e6ff")):
            t.pipe(np.stack([x + r * np.cos(a), -20 + r * np.sin(a), np.full(40, h - .34)], 1), .045, "lamp", rgb(c), 6, True)
    # wall of water-blue tiles behind the desk, the name of the ship in front of it
    t.box(10.6, 21.4, y0, y0 + .12, Z, Z + 3.5, "mosaic", "#3fa7cf", .02)
    for k in range(5):
        xs = np.linspace(10.7, 21.3, 60)
        zz = Z + .55 + .42 * k + .12 * np.sin(xs * 1.6 + k)
        t.sheet([np.column_stack([xs, np.full(60, y0 + .125), zz]), np.column_stack([xs, np.full(60, y0 + .125), zz + .06 + .03 * k])], "glowpaint", rgb(("#eaf7fb", "#8fd0ea")[k % 2], .6), flip=False)
        t.sheet([np.column_stack([xs, np.full(60, y0 + .126), zz]), np.column_stack([xs, np.full(60, y0 + .126), zz + .06 + .03 * k])], "glowpaint", rgb(("#eaf7fb", "#8fd0ea")[k % 2], .6), flip=True)
    write_on(t, "ICOON VAN DE ZEE", (16, y0 + .13, Z + 2.75), (1, 0, 0), (0, 0, 1), .62, .05, "lamp", rgb("#fff3d8"), atlas.FONT, "CENTER", 1.05)
    # desk
    t.plate(rrect(13.0, 19.0, -26.4, -25.4, .42, 6), (), Z + 1.15, .08, "stone", "#f7f3ea", "stone", "#f7f3ea")
    t.wall(rrect(13.1, 18.9, -26.3, -25.5, .38, 6), Z + .1, Z + 1.08, "wood", "#f0c890")
    t.wall(rrect(13.14, 18.86, -26.26, -25.54, .36, 6), Z, Z + .1, "lamp", rgb("#7fdcff"))
    for k in range(3):
        t.box(13.9 + 1.9 * k, 14.5 + 1.9 * k, -26.05, -26.0, Z + 1.2, Z + 1.6, "gloss", "#16222c", .02)
        t.box(14.17 + 1.9 * k, 14.23 + 1.9 * k, -26.04, -26.0, Z + 1.15, Z + 1.22, "steel", WHITE, 0)
    t.lathe([(0, 1.15), (.07, 1.15), (.07, 1.17), (.0, 1.23)], "steel", GOLD, 14, (15.2, -25.75, Z))
    t.lathe([(.05, 1.15), (.11, 1.17), (.14, 1.34), (.12, 1.34), (.09, 1.2)], "gloss", "#35b6d4", 14, (18.4, -25.8, Z))
    for k in range(7):
        t.ball((18.4 + .08 * math.cos(k * 2.4), -25.8 + .08 * math.sin(k * 2.4), Z + 1.45 + .03 * (k % 3)), .05, "gloss", ("#ff8ab8", "#fdd02a", "#f7f5ee")[k % 3], 8, 6)
    # the map of the ship, large, and the sofa below the film
    atlas.panel(t, "v_dek", (11.4, y1 - .06, Z + 2.2), (-1, 0, 0), w=3.6)
    model(t, (16.4, -14.3, Z))
    atlas.panel(t, "p_kade", (x1 - .06, -24.2, Z + 2.2), R_in(1), h=1.5)
    for y in (-23.4, -16.6):
        t.lathe([(0, 0), (.40, 0), (.40, .25), (.30, .35), (.30, 3.6), (.42, 4.0)], "stone", "#f7efe0", 22, (9.3, y, Z))
        t.lathe([(.31, .5), (.31, .56)], "lamp", rgb("#ffe0a0"), 22, (9.3, y, Z))
    # frame of the door in the hull
    a, b = L.HULLDOOR
    for y in (a, b):
        t.box(23.45, 24.3, y - .12, y + .12, Z, 12.6, "gloss", "#fdc51c", .04)
    t.box(23.45, 24.3, a - .12, b + .12, 12.4, 12.7, "gloss", "#fdc51c", .04)
    t.plate(rect(23.5, 24.4, a, b), (), Z + .01, 0, "steel", WHITE)


def model(t, at):
    """The ship itself, 5.6 m long, in a glass-free show case on a plinth."""
    x, y, z = at
    t.box(x - 3.0, x + 3.0, y - .6, y + .6, z, z + .72, "wood", "#e0b27c", .04)
    t.box(x - 3.05, x + 3.05, y - .65, y + .65, z + .72, z + .80, "stone", W, .02)
    t.box(x - 2.9, x + 2.9, y - .5, y + .5, z + .80, z + .81, "glass" if False else "mosaic", "#2f9fd0", 0)
    s = 5.5 / L.LOA
    p = Part()
    ys = np.concatenate([np.linspace(0, 1, 15) ** 2 * 100 - 183, np.arange(-70, 175, 25), [178, 182.9]])
    zs = [0, 7.6, 14, 21]
    cols = ["#8fc6dd", "#f4f6f7", "#f4f6f7"]
    for m in (-1, 1):
        for i in range(3):
            P = np.array([[(m * L.half(max(yy, L.stem(zz)), zz), max(yy, L.stem(zz)), zz) for yy in ys] for zz in zs[i:i + 2]])
            p.sheet(P, "gloss", cols[i], flip=m > 0)
    o = [(L.half(yy, 21) - .1, yy) for yy in ys] + [(-L.half(yy, 21) + .1, yy) for yy in ys[::-1]]
    p.plate(np.array(o[1:-1]), (), 21, 0, "gloss", "#3d7f74")
    for m in (-1, 1):
        for k in range(8):
            e = L.stern_end(k)
            p.box(m * 11.5, m * 23.6, -128, e, 21 + 2.75 * k + .9, 21 + 2.75 * k + 2.75, "gloss", "#f4f6f7", 0)
            p.box(m * 11.5, m * 22.6, -128, e, 21 + 2.75 * k, 21 + 2.75 * k + .9, "lamp" if k % 2 else "darkglass", "#ffe0a0" if k % 2 else "#2a3a48", 0)
        for yb in range(-80, 81, 20):
            p.ball((m * 25, yb, 16), 3.2, "gloss", "#f47a1c", 8, 6)
    p.box(-11.5, 11.5, -128, 120, 21, 42.9, "gloss", "#e9eef0", 0)
    p.box(-24, 24, -92, 138, 43, 43.6, "wood", "#f0c890", 0)
    p.box(-30, 30, -137, -129, 37.5, 42.5, "darkglass", "#2a3a48", 0)
    t_ = np.linspace(0, PI / 2, 8)
    p.lathe(np.column_stack([22.5 * np.cos(t_) ** .85 + .01, 43 + 17 * np.sin(t_) ** .85]), "gloss", "#a9def0", 24, (0, -113, 0))
    p.box(-4.6, 4.6, -80, -60, 43.6, 44.2, "gloss", "#35b6d4", 0)
    p.box(-12, 12, 107, 121, 43.6, 44.0, "gloss", "#e8742c", 0)
    p.box(-7, 7, 124, 134, 43, 52, "gloss", "#f4f6f7", 0)
    for m in (-1, 1):
        p.box(m * 2, m * 6, 126, 133, 52, 66, "gloss", "#1c6fae", .5)
    G = {q["id"]: q for q in L.GLIDES}
    for k, c in ((1, "#fdc51c"), (2, "#e2262c"), (3, "#3bb54a"), (4, "#7a3fb4")):
        p.pipe(np.array(G["glijbaan_%d" % k]["line"])[::2], 1.5, "gloss", c, 6)
    a = np.arange(20) / 20 * 2 * PI
    p.pipe(np.stack([np.full(20, -14), 13 + 8.2 * np.sin(a), 53.2 + 8.2 * np.cos(a)], 1), .6, "gloss", "#e8468f", 5, True)
    # bow to the left for who stands in the lobby and looks at the wall
    t.put(p, [(x, y, z + .82)], R=rotz(PI / 2) * s)


def toys(parts):
    t = parts["Shops"]
    x0, x1, y0, y1 = L.TOYS
    h = L.Z_SHOP
    room(t, x0, x1, y0, y1, h, "#fff1c9", "#f7c64a")
    atlas.panel(t, "s_speelgoed", (8.72, (y0 + y1) / 2, 13.02 - .35), R_in(1), w=5.0)
    rng = np.random.default_rng(44)
    cols = ["#e2262c", "#fdc51c", "#2a86d8", "#3bb54a", "#e8468f", "#f58a1f", "#7a3fb4"]
    # shelves along the back wall and the two sides
    def shelf(a, b, face):
        """a,b: ends; face: the way it looks."""
        a, b, n = np.array([*a, 0.0]), np.array([*b, 0.0]), np.array([*face, 0.0])
        L_ = np.linalg.norm(b - a)
        d = (b - a) / L_
        R = np.stack([d, n, [0, 0, 1.0]], 1)
        p = Part()
        p.box(0, L_, 0, .04, 0, 2.6, "paint", "#fff7e0", 0)
        for k in range(5):
            p.box(0, L_, .0, .42, .12 + k * .58, .17 + k * .58, "wood", "#f5cf98", .01)
        for x in np.arange(0, L_ + .01, L_ / max(1, round(L_ / 1.4))):
            p.box(x - .025, x + .025, 0, .42, 0, 2.6, "wood", "#f5cf98", .01)
        for k in range(4):
            x = .22
            while x < L_ - .2:
                c = cols[int(rng.integers(0, 7))]
                toy(p, (x, .22, .17 + k * .58), int(rng.integers(0, 8)), c, rng)
                x += rng.uniform(.30, .42)
        t.put(p, [(a[0], a[1], Z)], R=R)
    shelf((x1, y1 - .1), (x1, y0 + .1), (-1, 0))
    for a, b in ((-9.2, -7.4), (.5, 2.1)):                    # islands
        yc = (a + b) / 2
        t.box(10.6, 13.4, a, b, Z, Z + .5, "gloss", "#2a86d8", .06)
        t.box(10.9, 13.1, a + .25, b - .25, Z + .5, Z + .95, "gloss", "#e2262c", .06)
        for x in np.arange(10.8, 13.4, .42):
            for s in (-1, 1):
                toy(t, (x, yc + s * .74, Z + .5), int(rng.integers(0, 8)), cols[int(rng.integers(0, 7))], rng)
        for x in np.arange(11.1, 13.1, .5):
            toy(t, (x, yc, Z + .95), int(rng.integers(0, 3)), cols[int(rng.integers(0, 7))], rng, 1.5)
    teddy(t, (15.9, 1.7, Z), 1.75, PI + .5, "#c98a4e")
    teddy(t, (9.9, -9.5, Z), 1.35, .9, "#f0e2cc")
    # table with blocks and a wooden train
    t.lathe([(0, .52), (.78, .52), (.80, .55), (.80, .58), (.78, .60), (0, .60)], "gloss", "#57b947", 28, (12, -2.8, Z))
    t.cyl((12, -2.8, Z), (12, -2.8, Z + .52), .12, "gloss", "#fdc51c", 14)
    a = np.arange(40) / 40 * 2 * PI
    t.pipe(np.stack([12 + .6 * np.cos(a), -2.8 + .6 * np.sin(a), np.full(40, Z + .605)], 1), .02, "wood", "#f5cf98", 5, True)
    for k in range(5):
        b = k * .34
        p = Part()
        p.box(-.07, .07, -.05, .05, .03, .12, "gloss", cols[k], .01)
        if k == 0:
            p.box(-.07, 0, -.045, .045, .12, .2, "gloss", cols[3], .01)
            p.cyl((.045, 0, .12), (.045, 0, .19), .02, "gloss", "#22303c", 8)
        for w in (-.045, .045):
            p.cyl((w, -.055, .03), (w, .055, .03), .028, "wood", "#f5cf98", 10)
        t.put(p, [(12 + .6 * math.cos(b), -2.8 + .6 * math.sin(b), Z + .61)], b - PI / 2 if False else b + PI / 2 + PI)
    for k in range(7):
        t.box(11.8 + (k % 3) * .13, 11.92 + (k % 3) * .13, -2.9, -2.78, Z + .60 + (k // 3) * .12, Z + .72 + (k // 3) * .12, "gloss", cols[k], .012)
    # a rainbow on the wall behind the shelves and clouds of paint
    for k, c in enumerate(("#e2262c", "#f58a1f", "#fdd02a", "#3bb54a", "#2a86d8", "#7a3fb4")):
        a = np.linspace(0, PI, 30)
        P = [[(x1 - .02, -3.75 + r * math.cos(v), Z + 2.32 + r * .60 * math.sin(v)) for v in a] for r in (3.0 - .24 * k, 2.78 - .24 * k)]
        t.sheet(P, "paint", c, flip=False)
    for y, zz in ((-9.0, 3.3), (1.6, 3.2), (-6.9, 3.5), (-.6, 3.55)):
        for j, (dy, r) in enumerate(((0, .42), (.42, .3), (-.42, .3))):
            c_ = circle(0, 0, r, 20)
            P = np.column_stack([np.full(20, x1 - .018 - .004 * j), y + dy + c_[:, 0], Z + zz + c_[:, 1]])
            T = np.array([(0, i, i + 1) for i in range(1, 19)])
            f = np.cross(P[1] - P[0], P[2] - P[0])
            t.add("paint", P, T if f[0] < 0 else T[:, ::-1], None, None, rgb("#ffffff"))
    # counter with the till
    t.box(14.4, 15.4, -8.6, -4.6, Z, Z + .92, "gloss", "#f58a1f", .07)
    t.box(14.3, 15.5, -8.7, -4.5, Z + .92, Z + 1.0, "wood", "#f5cf98", .02)
    t.box(14.7, 15.1, -6.9, -6.4, Z + 1.0, Z + 1.18, "gloss", W, .03)
    teddy(t, (14.9, -5.2, Z + 1.0), .42, PI, "#e8468f")
    # a garland of paper boats and lamps like clouds
    for x, y in ((11.2, -6.6), (13.6, -1.0), (12.0, 1.2), (14.2, -4.0)):
        for dx, dy, r in ((0, 0, .34), (.3, .1, .24), (-.3, -.06, .26), (.1, -.25, .22)):
            t.ball((x + dx, y + dy, h - .55), r, "lamp", rgb("#fff4dc"), 14, 8)
        t.cyl((x, y, h - .4), (x, y, h), .01, "steel", WHITE, 4)


def room(t, x0, x1, y0, y1, h, wall, base):
    """Three walls and a ceiling of a shop that is open to the west."""
    t.wall(np.array([(x0, y1), (x1, y1)]), Z, h, "paint", wall, closed=False, flip=False)
    t.wall(np.array([(x1, y0), (x1, y1)]), Z, h, "paint", wall, closed=False, flip=True)
    t.wall(np.array([(x0, y0), (x1, y0)]), Z, h, "paint", wall, closed=False, flip=True)
    t.plate(rect(x0 - .1, x1, y0, y1), (), h, .01, "paint", W)
    t.box(8.7, 9.4, y0, y1, 12.25, 13.4, "gloss", base, .06)
    for y, s in ((y0, 1), (y1, -1)):
        t.box(8.7, 9.4, *sorted((y - s * .02, y + s * .45)), Z, 13.2, "gloss", base, .06)
        t.box(8.66, 8.71, *sorted((y + s * .36, y + s * .41)), Z + .1, 12.2, "lamp", rgb("#fff0cf"), 0)
    t.box(8.66, 8.71, y0 + .45, y1 - .45, 12.28, 12.34, "lamp", rgb("#fff0cf"), 0)


def toy(p, at, k, c, rng, s=1.0):
    x, y, z = at
    if k == 0:
        teddy(p, at, .34 * s, PI / 2 + rng.uniform(-.4, .4), ("#c98a4e", "#f0e2cc", "#8a5a36", c)[int(rng.integers(0, 4))])
    elif k == 1:
        p.ball((x, y, z + .13 * s), .13 * s, "gloss", c, 14, 8)
        p.lathe([(.131 * s, -.02 * s), (.131 * s, .02 * s)], "gloss", W, 14, (x, y, z + .13 * s))
    elif k == 2:                                             # boat
        p.sweep([(x - .16 * s, y, z + .07 * s), (x - .1 * s, y, z + .06 * s), (x + .08 * s, y, z + .06 * s), (x + .17 * s, y, z + .09 * s)], rrect(-.07 * s, .07 * s, -.06 * s, .03 * s, .03 * s, 2), "gloss", c, scale=[.8, 1, 1, .2])
        p.cyl((x, y, z + .09 * s), (x, y, z + .36 * s), .006 * s, "wood", "#f5cf98", 5)
        P = np.array([(x + .01, y, z + .12 * s), (x + .13 * s, y, z + .13 * s), (x + .01, y, z + .35 * s)])
        p.add("fabric", P, [(0, 1, 2), (0, 2, 1)], None, None, rgb(W))
    elif k == 3:                                             # car
        p.box(x - .15 * s, x + .15 * s, y - .07 * s, y + .07 * s, z + .035 * s, z + .10 * s, "gloss", c, .02)
        p.box(x - .08 * s, x + .07 * s, y - .06 * s, y + .06 * s, z + .10 * s, z + .16 * s, "darkglass", "#22303c", .02)
        p.box(x - .07 * s, x + .06 * s, y - .058 * s, y + .058 * s, z + .155 * s, z + .17 * s, "gloss", c, .006)
        for a in (-.09, .09):
            p.cyl((x + a * s, y - .078 * s, z + .037 * s), (x + a * s, y + .078 * s, z + .037 * s), .037 * s, "paint", "#1a2026", 12)
    elif k == 4:                                             # rings on a stick
        for j in range(5):
            r = (.12 - .016 * j) * s
            p.lathe([(0, 0), (r, 0), (r * 1.12, .025 * s), (r, .05 * s), (0, .05 * s)], "gloss", ("#e2262c", "#f58a1f", "#fdd02a", "#3bb54a", "#2a86d8")[j], 14, (x, y, z + .052 * s * j), hard=80)
        p.ball((x, y, z + .29 * s), .035 * s, "gloss", "#e2262c", 8, 6)
    elif k == 5:                                             # blocks
        for j, (dx, dz) in enumerate(((-.07, 0), (.07, 0), (0, .13))):
            p.box(x + dx * s - .062 * s, x + dx * s + .062 * s, y - .062 * s, y + .062 * s, z + dz * s, z + dz * s + .124 * s, "gloss", ("#e2262c", "#2a86d8", "#fdd02a")[j], .012)
    elif k == 6:                                             # duck
        p.ball((x, y, z + .085 * s), .09 * s, "gloss", "#fdd02a", 12, 8)
        p.ball((x + .05 * s, y, z + .20 * s), .06 * s, "gloss", "#fdd02a", 12, 8)
        p.cyl((x + .10 * s, y, z + .195 * s), (x + .145 * s, y, z + .19 * s), .025 * s, "gloss", "#f27a35", 8, .012 * s)
        for e in (-.03, .03):
            p.ball((x + .095 * s, y + e * s, z + .215 * s), .010 * s, "gloss", "#14181c", 6, 4)
    else:                                                    # box with a window
        p.box(x - .14 * s, x + .14 * s, y - .10 * s, y + .10 * s, z, z + .34 * s, "gloss", c, .01)
        p.box(x - .10 * s, x + .10 * s, y + .10 * s, y + .105 * s, z + .05 * s, z + .24 * s, "gloss", W, 0)
        p.ball((x, y + .11 * s, z + .14 * s), .05 * s, "gloss", "#fdd02a" if c != "#fdc51c" else "#e2262c", 10, 6)


def teddy(t, at, s, yaw, col):
    """Sitting bear of height s, looking along +x before the turn."""
    p = Part()
    m = "fabric"
    light_ = tone(col, 1.35)
    p.ball((0, 0, .30), .24, m, col, 16, 10)
    p.ball((.12, 0, .29), .165, m, light_, 14, 8)
    p.ball((.02, 0, .68), .21, m, col, 18, 12)
    p.ball((.17, 0, .63), .095, m, light_, 12, 8)
    p.ball((.255, 0, .665), .032, "gloss", "#20160f", 8, 6)
    for e in (-1, 1):
        p.ball((0, e * .165, .84), .078, m, col, 12, 8)
        p.ball((.035, e * .165, .845), .05, m, light_, 10, 6)
        p.ball((.185, e * .085, .735), .024, "gloss", "#14181c", 8, 6)
        p.sweep(curve([(.0, e * .18, .44), (.10, e * .30, .36), (.22, e * .30, .26)], 6), circle(0, 0, .075, 10), m, col, hard=80, scale=[1, 1.05, 1.05, 1.0, 1.0, 1.0, .9])
        p.ball((.23, e * .30, .25), .075, m, col, 10, 6)
        p.sweep(curve([(.05, e * .14, .10), (.22, e * .20, .09), (.36, e * .23, .10)], 6), circle(0, 0, .095, 10), m, col, hard=80)
        p.ball((.38, e * .235, .115), .105, m, col, 12, 8)
        p.ball((.45, e * .24, .125), .065, m, light_, 10, 6)
    p.lathe([(.16, .475), (.185, .50), (.16, .525)], "fabric", "#e2262c" if col != "#e8468f" else "#fdd02a", 16)
    t.put(p, [at], yaw, s / .92)


def icecream(parts):
    t = parts["Shops"]
    x0, x1, y0, y1 = L.ICE
    h = L.Z_SHOP
    room(t, x0, x1, y0, y1, h, "#ffe9ef", "#f17fa8")
    atlas.panel(t, "s_ijs", (8.72, (y0 + y1) / 2, 13.02 - .35), R_in(1), w=5.0)
    n = int((y1 - y0) / .5)
    for k in range(n):                                       # candy stripes on the back wall
        y = y0 + (y1 - y0) * k / n
        if k % 2:
            t.box(x1 - .012, x1, y, y + (y1 - y0) / n, Z, h, "paint", "#fbc3d4", 0)
    atlas.panel(t, "v_menu", (x1 - .08, 12.75, Z + 2.5), R_in(1), w=3.9, mat="screen")
    for y in (8.4, 17.1):
        atlas.panel(t, "p_ijs", (x1 - .08, y, Z + 2.5), R_in(1), h=1.2)
    # the counter: round corners, tubs of ice under a rail of glass
    cy0, cy1 = 8.2, 17.3
    t.plate(rrect(13.6, 14.6, cy0, cy1, .35, 6), (), Z + .93, .05, "stone", "#fffaf2", "gloss", W)
    t.wall(rrect(13.65, 14.55, cy0 + .05, cy1 - .05, .32, 6), Z + .12, Z + .90, "gloss", "#f17fa8")
    t.wall(rrect(13.72, 14.48, cy0 + .12, cy1 - .12, .3, 6), Z, Z + .12, "lamp", rgb("#ffd0e0"))
    for k, y in enumerate(np.arange(cy0 + .5, cy1 - .3, .55)):
        t.ball((13.66, y, Z + .52), .10, "gloss", ("#fff3cf", "#ff9fc4", "#8fe0c0", "#7a4a2e", "#ffb14a", "#b99cf2")[k % 6], 10, 8)
    flav = ["#fff3cf", "#ff9fc4", "#8fe0c0", "#7a4a2e", "#ffb14a", "#b99cf2", "#f2f5f6", "#e2506a", "#a8d86a", "#6fc7ee"]
    for k in range(14):
        y = cy0 + .75 + k * .56
        t.box(13.72, 14.38, y - .25, y + .25, Z + .93, Z + 1.0, "steel", WHITE, .012)
        rng = np.random.default_rng(k)
        for j in range(7):
            t.ball((13.86 + .13 * (j % 4) + .03 * (j // 4), y - .10 + .2 * (j // 4) * .8 + rng.uniform(-.03, .03), Z + 1.02 + .03 * rng.random()), .115, "gloss", tone(flav[k % 10], rng.uniform(.94, 1.06)), 9, 6)
    for y in (cy0 + .25, 12.75, cy1 - .25):
        t.cyl((13.66, y, Z + .95), (13.66, y, Z + 1.38), .016, "steel", WHITE, 6)
    t.cyl((13.66, cy0 + .25, Z + 1.38), (13.66, cy1 - .25, Z + 1.38), .02, "steel", WHITE, 8)
    P = np.array([(13.64, cy0 + .25, Z + .98), (13.64, cy1 - .25, Z + .98), (13.64, cy1 - .25, Z + 1.36), (13.64, cy0 + .25, Z + 1.36)])
    parts["ShopGlass"].add("glass", P, [(0, 2, 1), (0, 3, 2)], None, None, rgb("#f3fbfd"))
    # stacks of cones, cups and sprinkles at the back
    t.box(x1 - .55, x1, y0 + .8, y1 - .8, Z, Z + .92, "gloss", W, .03)
    t.box(x1 - .6, x1, y0 + .7, y1 - .7, Z + .92, Z + .98, "wood", "#f5cf98", .012)
    for k, y in enumerate(np.arange(y0 + 1.1, y1 - .9, .42)):
        c = flav[(k * 3) % 10]
        if k % 3 == 0:
            for j in range(6):
                t.lathe([(.015, 0), (.075, .18), (.082, .18)], "wood", "#eeb766", 10, (x1 - .3, y, Z + .98 + j * .045))
        else:
            t.lathe([(0, 0), (.10, 0), (.10, .26), (.09, .28), (.09, .31), (0, .31)], "gloss", c, 14, (x1 - .3, y, Z + .98))
    cone(t, (10.3, 7.2, Z), 1.95, ("#ff9fc4", "#fff3cf", "#7a4a2e", "#8fe0c0"))
    cone(t, (10.3, 18.3, Z), 1.95, ("#8fe0c0", "#ffb14a", "#fff3cf", "#ff9fc4"))
    for x in (11.0, 13.8):
        for y in np.arange(7.6, 19, 2.6):
            t.ball((x, y, h - .75), .24, "lamp", rgb(("#fff0d8", "#ffd3e2", "#d8fff0")[int(x + y * 2) % 3]), 14, 10)
            t.cyl((x, y, h - .5), (x, y, h), .012, "steel", WHITE, 4)


def theatre(parts):
    """The front of the theatre at the north end: red curtain, gold, bulbs."""
    t = parts["Promenade"]
    y = -35.0
    for x0, x1, z0 in ((-9, -5.5, Z), (-5.5, 5.5, Z + 5.85), (5.5, 9, Z)):        # open in the middle: the stage (toneel.py)
        t.wall(np.array([(x0, -36), (x1, -36)]), z0, C, "paint", "#5a1620", closed=False, flip=True)
    # steps and stage floor
    t.box(-6.0, 6.0, -36, y, Z, Z + .5, "wood", "#e0a86a", .04)
    for k in range(2):
        t.box(-6.0, 6.0, y + .0, y + .02 + .0, Z + .22 + .0, Z + .26, "lamp", rgb("#ffd98a"), 0) if k == 0 else None
    # curtain in folds
    xs = np.linspace(-5.4, 5.4, 220)
    # two steps up to it
    for k, d in enumerate((.72, .36)):
        t.box(-1.9, 1.9, -35.0, -35.0 + d, Z, Z + .165 * (k + 1), "wood", "#e0a86a", .02)
        t.box(-1.9, 1.9, -35.0 + d - .02, -35.0 + d + .006, Z + .165 * (k + 1) - .05, Z + .165 * (k + 1) - .015, "lamp", rgb("#ffd98a"), 0)
    # the short curtain above; the big one opens (Doek)
    for (z0, z1, yy, amp, fr) in ((Z + 4.5, Z + 5.75, -35.30, .07, 3.1),):
        wav = yy + amp * np.sin(xs * fr * 2) + amp * .4 * np.sin(xs * fr * 3.7)
        hem = z0 + (0 if z0 < Z + 2 else .35 * np.abs(np.sin(xs * .87)))
        t.sheet([np.column_stack([xs, wav, hem * np.ones(220)]), np.column_stack([xs, wav * .98 + yy * .02, np.full(220, z1)])], "fabric", "#c21f2e", flip=True)
        if z0 > Z + 2:
            t.sheet([np.column_stack([xs, wav + .02, hem - .12]), np.column_stack([xs, wav + .02, hem + .02])], "steel", GOLD, flip=True)
    # gilded frame
    for s in (-1, 1):
        t.box(s * 5.4, s * 6.3, -35.9, -34.9, Z, Z + 6.0, "paint", "#8a1a28", .06)
        for k in range(3):
            t.lathe([(.10, 0), (.10, 5.6)], "steel", GOLD, 12, (s * (5.6 + .25 * k), -34.9, Z + .3))
        t.box(s * 5.35, s * 6.4, -35.95, -34.8, Z, Z + .32, "steel", GOLD, .04)
        atlas.panel(t, "v_poster%d" % (0 if s < 0 else 2), (s * 7.7, -35.9, Z + 2.5), (1, 0, 0), h=3.0, col=GOLD)
        for k in range(9):
            t.ball((s * 7.7 + (-1.15 if k % 2 else 1.15), -35.80, Z + 1.1 + (k // 2) * .75), .05, "lamp", rgb("#ffe2a0"), 8, 6)
    # marquee above it
    t.plate(np.array([(-6.8, -36), (6.8, -36), (6.2, -33.9), (2.2, -33.3), (-2.2, -33.3), (-6.2, -33.9)])[::-1], (), Z + 7.4, 1.5, "gloss", "#8a1a28")
    line_ = [(-6.8, -36), (-6.2, -33.9), (-2.2, -33.3), (2.2, -33.3), (6.2, -33.9), (6.8, -36)]
    for z in (Z + 5.95, Z + 7.35):
        for a, b in zip(line_, line_[1:]):
            a, b = np.array(a), np.array(b)
            n = max(2, int(np.linalg.norm(b - a) / .3))
            q = a + (b - a) * np.linspace(0, 1, n)[:, None]
            q = np.column_stack([q + [0, .06], np.full(n, z)])
            t.cyl(q[0], q[-1], .06, "steel", GOLD, 8)
            t.put(lampbulb(), q + [0, .05, 0])
    atlas.sign(t, "s_theater", (0, -33.28, Z + 6.65), (1, 0, 0), w=4.35, mat="sign")
    q = np.linspace(-5.6, 5.6, 14)
    for x in q:
        t.put(lampbulb(), [(x, -34.6, Z + 5.86)])
    # rope stands
    for s in (-1, 1):
        for yy in (-33.6, -31.8):
            t.lathe([(0, 0), (.16, 0), (.15, .03), (.03, .06), (.025, .92), (.05, .95), (0, 1.02)], "steel", GOLD, 12, (s * 3.4, yy, Z))
        t.pipe(curve([(s * 3.4, -33.6, Z + .88), (s * 3.4, -32.7, Z + .62), (s * 3.4, -31.8, Z + .88)], 10), .03, "fabric", "#c21f2e", 8)


@functools.lru_cache(None)
def lampbulb():
    p = Part()
    p.ball((0, 0, 0), .055, "lamp", rgb("#ffe2a0"), 8, 6)
    return p


def sphere(parts):
    """The pearl: a ball of 700 tiles that shine in all colours, above the middle of the hall."""
    t = parts["Promenade"]
    x, y, r, z = L.SPHERE
    c = np.array([x, y, z])
    t.ball(c, r * .93, "darkglass", "#0d1c30", 40, 24)
    n = 760
    i = np.arange(n) + .5
    ph = np.arccos(1 - 2 * i / n)
    th = PI * (1 + 5 ** .5) * i
    N = np.stack([np.cos(th) * np.sin(ph), np.sin(th) * np.sin(ph), np.cos(ph)], 1)
    for k in range(n):
        d = N[k]
        h = unit(np.cross(d, [.31, .47, .82]))
        e = np.cross(d, h)
        a = np.arange(6) / 6 * 2 * PI
        s = .205 + .03 * math.sin(k * .37)
        q = c + d * r + (np.cos(a)[:, None] * h + np.sin(a)[:, None] * e) * s
        b = c + d * (r - .07) + (np.cos(a)[:, None] * h + np.sin(a)[:, None] * e) * s * .8
        w = .5 + .5 * math.sin(d[2] * 3.2 + math.atan2(d[1], d[0]) * 1.0)
        u = .5 + .5 * math.sin(d[0] * 2.6 - d[2] * 2.0 + 1.0)
        col = np.array([.25 + .75 * u, .35 + .50 * w, .75 + .25 * (1 - u), 1.0])
        col = np.clip(col, 0, 1)
        T = np.array([(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 5)])
        f = np.cross(q[1] - q[0], q[2] - q[0])
        if f @ d < 0:
            T = T[:, ::-1]
        t.add("lamp" if k % 3 else "gloss", q, T, None, None, col if k % 3 else rgb("#eaf4fa"))
        S = np.array([(j, (j + 1) % 6, 6 + (j + 1) % 6) for j in range(6)] + [(j, 6 + (j + 1) % 6, 6 + j) for j in range(6)])
        V = np.vstack([b, q])
        f = np.cross(V[S[0, 1]] - V[S[0, 0]], V[S[0, 2]] - V[S[0, 0]])
        if f @ (V[0] - (c + d * r)) < 0:
            S = S[:, ::-1]
        t.add("gloss", V, S, None, None, rgb("#9fb6c4"))
    # rings around it and the arms that carry it
    for k, (tilt, rr) in enumerate(((.35, r + .55), (-.42, r + .85))):
        a = np.arange(90) / 90 * 2 * PI
        q = np.stack([rr * np.cos(a), rr * np.sin(a), 0 * a], 1) @ rotx(tilt).T
        t.pipe(c + q, .07, "gloss", W, 8, True)
        t.pipe(c + q * .985, .03, "lamp", rgb("#8fe3ff" if k else "#ffd98a"), 5, True)
    for s in (-1, 1):
        t.sweep(curve([c + [s * 2.6, 0, 2.2], c + [s * 4.4, 0, 2.9], c + [s * 8.4, 0, 1.1]], 12), rrect(-.12, .12, -.18, .18, .06, 3), "gloss", W)
    t.cyl(c + [0, 0, r * .92], (x, y, C), .09, "gloss", W, 12)


def horse(col, saddle):
    """Wooden carousel horse in full jump, nose to +x, its pole through the saddle."""
    p = Part()
    m = "gloss"
    p.sweep(curve([(-.52, 0, 1.02), (-.36, 0, 1.06), (-.05, 0, 1.0), (.25, 0, 1.03), (.42, 0, 1.12)], 12), circle(0, 0, .19, 14, .205), m, col, hard=80,
            scale=[.55, .85, 1.02, 1.0, .95, .92, .92, .94, .98, 1.0, .98, .9, .72])
    p.sweep(curve([(.34, 0, 1.12), (.50, 0, 1.34), (.60, 0, 1.56), (.66, 0, 1.66)], 9), circle(0, 0, .10, 12, .15), m, col, hard=80, scale=[1.25, 1.12, 1.0, .9, .85, .8, .78, .78, .75, .7])
    p.sweep([(.58, 0, 1.70), (.68, 0, 1.69), (.82, 0, 1.60), (.94, 0, 1.49), (.98, 0, 1.45)], circle(0, 0, .085, 12, .10), m, col, hard=80, scale=[.75, 1.1, .95, .72, .45])
    for e in (-1, 1):
        p.cyl((.60, e * .06, 1.74), (.59, e * .075, 1.88), .032, m, col, 7, .004)
        p.ball((.74, e * .078, 1.67), .018, "gloss", "#14181c", 8, 6)
        # legs: front ones pulled up, back ones stretched
        p.sweep(curve([(.34, e * .11, 1.0), (.58, e * .12, .88), (.60, e * .12, .66), (.46, e * .12, .58)], 9), circle(0, 0, .06, 8), m, col, hard=80, scale=np.linspace(1.35, .62, 10))
        p.sweep(curve([(-.42, e * .11, .98), (-.58, e * .12, .80), (-.72, e * .12, .62), (-.92, e * .12, .52)], 9), circle(0, 0, .065, 8), m, col, hard=80, scale=np.linspace(1.45, .6, 10))
        p.ball((.45, e * .12, .57), .055, m, "#2a3036", 8, 6)
        p.ball((-.95, e * .12, .50), .055, m, "#2a3036", 8, 6)
        p.pipe(curve([(.92, e * .05, 1.50), (.72, e * .13, 1.52), (.40, e * .16, 1.42), (.10, e * .14, 1.30)], 9), .012, "fabric", saddle, 5)
    mane = "#f7f0dc" if col != "#f7f2e8" else "#e2b65a"
    for k in range(9):
        u = k / 8
        a = np.array([.60 - .30 * u, 0, 1.76 - .50 * u])
        p.sweep([a, a + [-.10, .05, -.02], a + [-.16, .09, -.15]], circle(0, 0, .045, 6), m, mane, hard=80, scale=[1, .9, .25])
        p.sweep([a, a + [-.10, -.03, -.01], a + [-.18, -.05, -.12]], circle(0, 0, .045, 6), m, mane, hard=80, scale=[1, .9, .25])
    p.sweep(curve([(-.54, 0, 1.08), (-.74, 0, 1.10), (-.86, 0, .92), (-.92, 0, .70)], 9), circle(0, 0, .07, 8), m, mane, hard=80, scale=[.6, .9, 1.1, 1.2, 1.2, 1.1, .95, .7, .4, .1])
    p.sweep(curve([(-.22, 0, 1.215), (-.05, 0, 1.18), (.15, 0, 1.225)], 6), rrect(-.21, .21, -.04, .04, .03, 2), m, saddle, scale=[.8, 1, 1, 1, 1, .95, .8])
    for e in (-1, 1):
        p.box(-.14, .12, e * .195 - .02, e * .195 + .02, .92, 1.16, m, saddle, .015)
        p.box(-.13, .11, e * .215 - .004, e * .215 + .004, .94, .98, "steel", GOLD, 0)
        p.ball((.28, e * .165, 1.16), .035, "lamp", rgb("#ffd98a"), 8, 6)
    p.cyl((0, 0, .30), (0, 0, 3.25), .022, "steel", GOLD, 10)
    return p


def carousel(parts):
    b, t = parts["Carousel"], parts["CarouselTop"]
    x, y, R = L.CAROUSEL
    # what stands still: the step around it, the sign
    b.lathe([(0, 0), (R + .15, 0), (R + .15, .07), (R - .05, .10), (0, .10)], "wood", "#e8b878", 60, (x, y, Z))
    b.lathe([(R + .155, .015), (R + .155, .06)], "lamp", rgb("#ffd98a"), 60, (x, y, Z))
    # what turns
    t.lathe([(0, .12), (R - .10, .12), (R - .10, .26), (R - .16, .30), (0, .30)], "wood", "#f3cf9b", 60)
    t.lathe([(R - .095, .15), (R - .095, .23)], "gloss", "#b02a36", 60)
    t.plate(circle(0, 0, R - .3, 60), (), .305, 0, "wood", "#f3cf9b")
    for r, c in ((R - .3, "#b02a36"), (R - .5, "#f7efe0"), (1.75, "#2a6fb0")):
        t.plate(circle(0, 0, r, 60), [circle(0, 0, r - .14, 60)[::-1]], .308, 0, "paint", c)
    # the drum in the middle with mirrors
    n = 12
    for k in range(n):
        a = (k + .5) / n * 2 * PI
        d, e = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
        w = 1.15 * math.tan(PI / n) * 2
        M = np.stack([e, d, [0, 0, 1.0]], 1)
        p = Part()
        p.box(-w / 2, w / 2, -.03, .0, .30, 3.4, "gloss", "#f7efe0" if k % 2 else "#b02a36", 0)
        p.quad((0, .006, 1.9), (-1, 0, 0), (0, 0, 1), w - .16, 1.7, "darkglass", (0, 0, 1, 1), rgb("#9fc4d6"))
        p.boxes([[-w / 2 + .05, -w / 2 + .08, 0, .02, 1.02, 2.78], [w / 2 - .08, w / 2 - .05, 0, .02, 1.02, 2.78], [-w / 2 + .05, w / 2 - .05, 0, .02, 1.0, 1.04], [-w / 2 + .05, w / 2 - .05, 0, .02, 2.76, 2.80]], "steel", GOLD, 0)
        t.put(p, [d * 1.15], R=M)
        t.put(lampbulb(), [d * 1.19 + [0, 0, 3.0], d * 1.19 + [0, 0, .75]])
    # roof: striped tent with a scalloped gold edge, bulbs, flag
    m = 32
    a = np.arange(m + 1) / m * 2 * PI
    prof = [(R + .10, 3.70), (R - .6, 3.95), (2.6, 4.55), (1.2, 5.20), (.45, 5.62), (.0, 5.72)]
    P = [[(r * math.cos(v), r * math.sin(v), h) for v in a] for r, h in prof]
    col = np.array([[rgb(("#c8283a", "#fbf3e0")[j % 2], .25) for j in range(m)] for _ in range(len(prof) - 1)])
    t.sheet(P, "glowpaint", col, flip=True, two=True)
    edge = []
    for rr, zz in ((R + .12, 3.78), (R + .16, 3.42), (R + .10, 3.22)):
        edge.append([(rr * math.cos(v), rr * math.sin(v), zz) for v in a])
    t.sheet(edge, "glowpaint", np.array([[rgb(("#fbf3e0", "#2a6fb0")[j % 2], .3) for j in range(m)] for _ in range(2)]), two=True)
    t.put(lampbulb(), np.stack([(R + .20) * np.cos(a[:-1]), (R + .20) * np.sin(a[:-1]), np.full(m, 3.62)], 1))
    t.put(lampbulb(), np.stack([(R + .16) * np.cos(a[:-1] + PI / m), (R + .16) * np.sin(a[:-1] + PI / m), np.full(m, 3.26)], 1))
    for k in range(16):
        v = k * PI / 8
        q = [(r * math.cos(v), r * math.sin(v), h - .06) for r, h in prof[:4]]
        t.put(lampbulb(), np.array([np.array(q[0]) * (1 - u) + np.array(q[1]) * u for u in (.5,)] + [np.array(q[1]) * (1 - u) + np.array(q[2]) * u for u in (0., .33, .66, 1.)]) - [0, 0, .02])
        t.cyl((1.1 * math.cos(v), 1.1 * math.sin(v), 3.3), (R * math.cos(v), R * math.sin(v), 3.45), .03, "wood", "#e8b878", 6)
    t.lathe([(R + .0, 3.42), (R + .05, 3.45), (R + .0, 3.48)], "steel", GOLD, 60)
    t.ball((0, 0, 5.80), .16, "steel", GOLD, 14, 10)
    t.cyl((0, 0, 5.8), (0, 0, 6.5), .02, "steel", GOLD, 6)
    P = np.array([(0, 0, 6.5), (0, 0, 6.15), (.55, 0, 6.32)])
    t.add("fabric", P, [(0, 1, 2), (0, 2, 1)], None, None, rgb("#fdc51c"))
    cols = (("#f7f2e8", "#c8283a"), ("#8a5a36", "#2a6fb0"), ("#f3c7d4", "#7a3fb4"), ("#39434a", "#fdc51c"), ("#e8b878", "#3bb54a"))
    import deck
    for k in range(10):
        v = k * PI / 5
        h = .22 * math.sin(k * 2.2)
        pos = (3.35 * math.cos(v), 3.35 * math.sin(v), .02 + h)
        if k in (3, 8):
            q = Part()
            deck.fish(q, (0, 0, 0), 0)
            s = Part().put(q, [(0, 0, 0)], 0, .58)
            t.put(s, [(pos[0], pos[1], .78 + h)], v - PI / 2 if False else v + PI / 2)
            t.cyl((pos[0], pos[1], .3), (pos[0], pos[1], 3.45), .022, "steel", GOLD, 10)
        else:
            t.put(horse(*cols[k % 5]), [pos], v + PI / 2)
    for k in range(5):
        v = k * 2 * PI / 5 + .3
        t.put(horse(*cols[(k + 2) % 5]), [(2.1 * math.cos(v), 2.1 * math.sin(v), .05 + .15 * math.cos(k * 2))], v + PI / 2, .82)


def lifts(parts):
    """Shafts of the two lifts inside the hall."""
    t, g = parts["Promenade"], parts["ShopGlass"]
    for s in (-1, 1):
        shaft(t, g, s * L.LIFT_X, L.LIFT_Y, Z, C, -1)
        atlas.panel(t, "p_lift", (s * L.LIFT_X, L.LIFT_Y - 1.52, Z + 3.7), (-1, 0, 0), h=.95)
    # the south wall: the ship with all that can be done on it
    t.wall(np.array([(-9, 36), (9, 36)]), Z, C, "paint", "#dcebf2", closed=False)
    atlas.panel(t, "v_dek", (0, 35.9, Z + 5.4), (-1, 0, 0), w=13.0, mat="screen", col="#14457f")
    for k, nm in enumerate(("p_zwemmen", "p_glijbaan", "p_duiken", "p_sport", "p_reuzenrad", "p_golf", "p_surf")):
        atlas.panel(t, nm, (4.5 - 1.5 * k, 35.9, Z + 2.2), (-1, 0, 0), h=1.1)


def shaft(t, g, x, y, z0, z1, open_=-1, both_=False, step=2.75, top=False):
    """Glass shaft, 2.8 m square. open_: the side without glass (-1 north, 1 south)."""
    r = 1.42
    for a in (-r, r):
        for b in (-r, r):
            t.box(x + a - .07, x + a + .07, y + b - .07, y + b + .07, z0, z1, "gloss", W, .02)
            t.box(x + a * .93 - .012, x + a * .93 + .012, y + b * .93 - .012, y + b * .93 + .012, z0 + .1, z1 - .1, "lamp", rgb("#8fe3ff"), 0)
    for z in np.arange(z0 + step, z1, step):
        t.boxes([[x - r, x + r, y - r - .05, y - r + .05, z - .06, z + .06], [x - r, x + r, y + r - .05, y + r + .05, z - .06, z + .06],
                 [x - r - .05, x - r + .05, y - r, y + r, z - .06, z + .06], [x + r - .05, x + r + .05, y - r, y + r, z - .06, z + .06]], "gloss", W, .015)
    for a, s in ((-r, -1), (r, 1)):
        g.sheet([[(x + a, y - r, z0), (x + a, y + r, z0)], [(x + a, y - r, z1), (x + a, y + r, z1)]], "glass", "#dcf2fa", flip=s < 0)
    b = -open_ * r
    g.sheet([[(x - r, y + b, z0), (x + r, y + b, z0)], [(x - r, y + b, z1), (x + r, y + b, z1)]], "glass", "#dcf2fa", flip=b > 0)
    f = open_ * r                                            # above the opening
    h = z0 + 3.1
    if z1 - h > .5:
        g.sheet([[(x - r, y + f, h), (x + r, y + f, h)], [(x - r, y + f, z1), (x + r, y + f, z1)]], "glass", "#dcf2fa", flip=f > 0)
        t.box(x - r, x + r, y + f - .08, y + f + .08, h - .12, h + .12, "gloss", "#1f6fd0", .03)


def furniture(parts):
    t = parts["Promenade"]
    rng = np.random.default_rng(8)
    for x, y, yaw in L.BENCHES_P:
        t.put(bench(2.1), [(x, y, Z)], yaw)
    for k, (x, y) in enumerate(L.PLANTS_P):
        t.put(tub(1.3, .7, True, W, "#f0c890"), [(x, y, Z)])
        a = np.arange(4) / 4 * 2 * PI
        t.put(palm(2.3, k % 3, 12, True, 1.35), [(x, y, Z + .6)], k)
        greenery(t, np.column_stack([x + .34 * np.cos(a), y + .34 * np.sin(a), np.full(4, Z + .6)]), rng, ("fern", "calathea"), 1.0, .12, True)
    for y in (-24.5, -8.2, 7.0, 21.8):
        for s in (-1,):
            t.put(lamppost(3.2, True), [(s * 6.9, y, Z)], PI / 2)
    # the waste bins are hungry penguins: hutkunst.penguin, IslandSpeelShow.cpp


DONE = {"core", "carousel", "bench", "counter_ice", "counter_toys", "shelf_toys", "table_toys", "desk", "shipmodel", "theatre", "liftglass", "lifttop"}


def make(parts, origins):
    floor(parts)
    walls(parts)
    lobby(parts)
    toys(parts)
    icecream(parts)
    theatre(parts)
    sphere(parts)
    carousel(parts)
    lifts(parts)
    furniture(parts)
