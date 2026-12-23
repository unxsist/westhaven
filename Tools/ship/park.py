"""The park in the hollow middle of the ship with its inward balconies, and the boulevard with the stage at the stern."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *
import super as sup
import prom

Z = L.Z_PARK
W = "#f4f6f7"


def canyon(parts):
    """Balconies that look into the park and into the canyon at the stern."""
    rng = np.random.default_rng(61)
    t = parts["Park"]
    for side in (-1, 1):
        for k in range(8):
            for a, b in ((-36.0, 0.0), (0.0, 36.0)):
                sup.balconies(t, side, a, b, L.DECKS[k], sup.CAN_WALL, sup.CAN_EDGE, rng, .6, k)
        # flower boxes on the railings here and there, leaves that hang down
        for k in range(1, 7):
            for y in np.arange(-34.5, 35, 3.0):
                if rng.random() < .20:
                    x = side * (L.CANYON - .02)
                    z = L.DECKS[k] + 1.0
                    t.box(*sorted((x, x - side * .22)), y - .9, y + .9, z - .02, z + .20, "wood", "#f0c890", .02)
                    greenery(t, [(x - side * .11, y + rng.uniform(-.4, .4), z + .15)], rng, ("fern",), 1.15, 0, want=380)
        u = parts["Stern"]
        for k in range(8):
            sup.balconies(u, side, 120.1, L.stern_end(k) - .3, L.DECKS[k], 13.05, 11.56, rng, .6, k)
    # edge of the openings in the top deck, seen from below
    for s in (-1, 1):
        t.box(*sorted((s * 8.45, s * 9.2)), -36, 36, 42.2, 42.46, "paint", W, 0)
    # end walls: living green between tall windows
    for y, s in ((-36.0, 1), (36.0, -1)):
        r = (s, 0, 0)
        q = np.array([(9.1, y), (-9.1, y)])
        t.wall(q if s < 0 else q[::-1], Z, 38.3, "paint", "#e9eef0", closed=False, flip=True)
        for k in range(6):
            z = L.DECKS[k]
            for x in (-6.3, -2.1, 2.1, 6.3):
                if k == 0 and abs(x) < 3:
                    continue
                atlas.window(t, (x, y + s * .03, z + 1.45), r, 2.5, 2.1, rng.integers(0, 4), rng.random() < .85, rng, "hall")
                t.boxes([[x - 1.33, x + 1.33, *sorted((y, y + s * .10)), z + 1.45 + e, z + 1.45 + e + .08] for e in (-1.13, 1.05)] +
                        [[x + e, x + e + .08, *sorted((y, y + s * .10)), z + .4, z + 2.5] for e in (-1.33, 1.25)], "gloss", "#2f87c4" if s > 0 else "#e9eef0", .012)
        for x in (-8.3, -4.2, 4.2, 8.3) + ((0.,) if s > 0 else (0.,)):
            w = .55 if x else .8
            t.box(x - w, x + w, *sorted((y + s * .02, y + s * .16)), Z + (.1 if x else 4.2), 38.0, "bark", "#5c7a3a", .02)
            for z in np.arange(Z + (1.0 if x else 4.6), 37.5, 2.0):
                R = np.stack([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]], 1)
                q = Part().put(light_plant("fern", int(rng.integers(2, 4)), 300), [(0, 0, 0)], rng.uniform(0, 6))
                R = np.stack([[0.0, 0, -1.0 * s], [1.0, 0, 0], [0, 1.0 * s, 0]], 1)
                t.put(q, [(x + rng.uniform(-.2, .2), y + s * .12, z)], R=R, scale=rng.uniform(3.2, 4.2), tint={"flora": [[1.35, 1.42, 1.15]]})
    # ceiling under the closed ends
    for a, b in ((-36.0, -32.0), (32.0, 36.0)):
        t.plate(rect(-9.1, 9.1, a, b), (), 38.22, .02, "paint", W)
        for x in (-5, 0, 5):
            t.cyl((x, (a + b) / 2, 38.12), (x, (a + b) / 2, 38.2), .22, "glow", rgb("#ffe6bc"), 16)
    t.wall(np.array([(-9.1, -32.0), (9.1, -32.0)]), 38.2, 42.5, "paint", W, closed=False, flip=True)
    t.wall(np.array([(-9.1, 32.0), (9.1, 32.0)]), 38.2, 42.5, "paint", W, closed=False)


def ground(parts):
    t = parts["Park"]
    rng = np.random.default_rng(62)
    t.plate(rect(-9.1, 9.1, -36, 36), (), Z, 0, "stone", "#fff6e4")
    for s in (-1, 1):                                       # a band of blue mosaic that flows along both sides like a brook
        y = np.linspace(-35.9, 35.9, 120)
        x = s * (3.05 + .28 * np.sin(y * .42))
        t.sheet([np.column_stack([x - .16, y, np.full(120, Z + .006)]), np.column_stack([x + .16, y, np.full(120, Z + .006)])], "mosaic", "#2f9fd0", flip=False)
    # beds with a low wall of stone; soil, trees, ferns
    for i, (x, y, hx, hy) in enumerate(L.PARK_BEDS):
        r = min(hx, hy) * .62
        o = rrect(x - hx, x + hx, y - hy, y + hy, r, 6)
        k = rrect(x - hx + .28, x + hx - .28, y - hy + .28, y + hy - .28, r * .8, 6)
        t.plate(o, [k[::-1]], Z + .62, .62, "stone", "#f3eee2", under=False)
        t.wall(rrect(x - hx - .015, x + hx + .015, y - hy - .015, y + hy + .015, r, 6), Z + .06, Z + .13, "lamp", rgb("#ffe0a0"))
        t.plate(k, (), Z + .50, 0, "turf", "#e9ffd0")
        n = int(hx * hy * 1.5) + 2
        pts = []
        while len(pts) < n:
            p = (x + rng.uniform(-hx + .5, hx - .5), y + rng.uniform(-hy + .5, hy - .5))
            pts.append((p[0], p[1], Z + .5))
        for p in pts:
            greenery(t, [p], rng, (("fern", "calathea", "fern", "fern", "fern", "calathea", "pachira")[int(rng.integers(0, 7))],), 1.9, 0, want=420)
        if hx > 1.5:
            for k2, dy in enumerate((-hy * .5, hy * .5)):
                h = 6.2 + 1.6 * ((i + k2) % 3)
                t.put(palm(round(h, 1), (i + k2) % 3, 18, True, 2.4), [(x * (1.0 if x else 1) + (-.3 if x > 0 else .3), y + dy, Z + .45)], rng.uniform(0, 6))
            flowers(t, x, y, hx, hy, rng)
        else:
            t.put(palm(5.2, i % 3, 15, True, 1.9), [(x, y, Z + .45)], i)
    # fountain in the middle of the cross
    x, y, r = L.PARK_FOUNT
    t.lathe([(r, 0), (r, .50), (r - .05, .58), (r - .22, .58), (r - .26, .40), (0, .40)], "stone", "#f3eee2", 36, (x, y, Z))
    t.lathe([(r - .27, .46), (0, .46)], "darkglass", rgb("#49b5d8", .4), 36, (x, y, Z))
    t.lathe([(.22, .4), (.12, .8), (.12, 1.25), (.62, 1.42), (.66, 1.50), (.55, 1.48), (0, 1.40)], "stone", "#f3eee2", 28, (x, y, Z))
    for k in range(14):
        a = k / 14 * 2 * PI
        q = [(x + (.55 + .6 * u) * math.cos(a), y + (.55 + .6 * u) * math.sin(a), Z + 1.48 + .25 * u - 1.3 * u * u) for u in np.linspace(0, 1, 8)]
        t.pipe(q, .016, "lamp", rgb("#dff6ff"), 4)
    t.pipe([(x, y, Z + 1.4), (x, y, Z + 2.3)], .035, "lamp", rgb("#dff6ff"), 6)
    for k in range(8):
        a = k / 8 * 2 * PI
        t.ball((x + 1.05 * math.cos(a), y + 1.05 * math.sin(a), Z + .47), .06, "lamp", rgb("#7fe3ff"), 8, 5)
    # ways, benches, lamps, arrows to the lift
    for yy in (-27.5, 22.4, 30.2):
        pass
    for x, y, yaw in ((-8.4, -15.0, 0), (8.4, -15.0, PI), (-8.4, -1.8, 0), (8.4, -1.8, PI), (-8.4, 10.8, 0), (8.4, 10.8, PI), (-7.6, 23.6, 0), (7.6, 23.6, PI)):
        t.put(bench(1.8), [(x, y, Z)], yaw)
    for x, y in ((-2.9, -28.2), (2.9, -28.2), (-3.0, -15.6), (3.0, -15.6), (-3.0, -3.8), (3.0, -3.8), (-3.0, 11.2), (3.0, 11.2), (-2.6, 23.4), (2.6, 23.4)):
        t.put(lamppost(3.6, False), [(x, y, Z)], PI / 2 if x < 0 else -PI / 2)
    floor_sign(t, "p_lift", 0, -26.8, Z, -PI / 2, 1.4)
    floor_arrow(t, 0, -25.4, Z, -PI / 2, 1.2)
    for yy in (2.0, -7.6, -18.6):
        floor_arrow(t, 1.9, yy, Z, -PI / 2, 1.0)
    # little cafe tables beside the beds in the south
    for x in (-5.8, -2.9, 2.9, 5.8):
        t.put(table(.40), [(x * .9, 25.4, Z)])
        for a in (0, PI / 2 * 1.3, PI):
            t.put(chair(("#f4703c", "#35b6d4", "#57b947")[int(abs(x)) % 3]), [(x * .9 + .68 * math.cos(a), 25.4 + .68 * math.sin(a), Z)], a + PI)
    # lights across the park, at two heights; hanging gardens
    for y in np.arange(-33, 34, 5.5):
        garland(t, (-8.9, y, 30.1), (8.9, y + 2.0, 30.1), 1.5, .6, ("#ffdca0", "#fff0c8"), .055)
        garland(t, (-8.9, y + 2.5, 35.6), (8.9, y, 35.6), 1.6, .6, ("#ffdca0",), .055)
    # shafts of the lifts
    g = parts["DeckGlass"]
    for s in (-1, 1):
        prom.shaft(t, g, s * L.LIFT_X, L.LIFT_Y, Z, 46.3, 1)
    prom.shaft(t, g, 0, -29.7, Z, 46.3, -1)
    prom.shaft(parts["Stern"], g, L.CAN_S - 2.4, L.EDGE_S + 2.3, Z, 46.3, -1)
    for x, y, d, p in ((-L.LIFT_X, L.LIFT_Y, 1, t), (L.LIFT_X, L.LIFT_Y, 1, t), (0, -29.7, -1, t), (L.CAN_S - 2.4, L.EDGE_S + 2.3, -1, parts["Stern"])):
        p.plate(rrect(x - 1.75, x + 1.75, y - 1.75, y + 1.75, .35, 5), (), 46.62, .34, "gloss", W)
        p.wall(rrect(x - 1.77, x + 1.77, y - 1.77, y + 1.77, .36, 5), 46.36, 46.44, "glow", rgb("#7fdcff"))
        atlas.panel(p, "p_lift", (x, y + d * 1.68, 47.25), (d, 0, 0), h=1.15)
        for e in (-.5, .5):
            p.cyl((x + e, y + d * 1.60, 46.6), (x + e, y + d * 1.60, 47.0), .03, "steel", WHITE, 6)


def flowers(t, x, y, hx, hy, rng):
    f = Part()
    for k in range(6):                                       # petals that bend up and a yellow heart
        a = k * PI / 3
        q = lambda r, v, z: (r * math.cos(a + v), r * math.sin(a + v), z)
        f.add("fabric", [q(.015, 0, 0), q(.060, -.50, .040), q(.088, 0, .062), q(.060, .50, .040)], [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb(WHITE))
    h = circle(0, 0, .026, 6)
    f.add("leaf", np.r_[np.column_stack([h, np.full(6, .012)]), [(0, 0, .032)]], [(i, (i + 1) % 6, 6) for i in range(6)], None, None, rgb("#fdc92a"))
    for v in (0, PI / 2):
        c, w = math.cos(v) * .007, math.sin(v) * .007
        f.add("leaf", [(-c, -w, -.5), (c, w, -.5), (c, w, 0), (-c, -w, 0)], [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb("#5a8a3a"))
    cols = [rgb(c)[:3] for c in ("#ff8ab8", "#fdd02a", "#f7f5ee", "#e2506a", "#b99cf2")]
    n = int(hx * hy * 7)
    at = np.column_stack([x + rng.uniform(-hx + .45, hx - .45, n), y + rng.uniform(-hy + .45, hy - .45, n), np.full(n, Z + .92) + rng.uniform(-.14, .16, n)])
    c = np.array([cols[int(v)] for v in rng.integers(0, 5, n)])
    t.put(f, at, rng.uniform(0, 6, n), rng.uniform(1.0, 1.7, n), tint={"fabric": c})


# ------------------------------------------------------------------ the stern
def boulevard(parts):
    t, g = parts["Stern"], parts["DeckGlass"]
    rng = np.random.default_rng(63)
    ys = [177.0, 178.2, 179.4, 180.4, 181.3, 182.0, 182.5, 182.85]
    e = [(L.half(y, 21) - .10, y) for y in ys]
    o = [(-11.7, 119.9), (11.7, 119.9), (11.7, 176.9), (e[0][0], 176.9)] + e + [(-a, b) for a, b in e[::-1]] + [(-e[0][0], 176.9), (-11.7, 176.9)]
    t.plate(np.array(o), (), Z, 0, "teak", WHITE)
    # a compass rose in the planks, the way to the lift and the slide
    c = (0, 170.0)
    import sport
    t.plate(circle(*c, 3.4, 56), (), Z + .006, 0, "mosaic", "#14457f")
    t.plate(circle(*c, 3.2, 56), (), Z + .008, 0, "mosaic", "#f3ead2")
    for k in range(16):
        a = k * PI / 8
        r = 3.0 if k % 4 == 0 else 2.3 if k % 2 == 0 else 1.5
        d, n = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)])
        for s, col in ((1, "#e2262c" if k % 4 == 0 else "#2f87c4"), (-1, "#f58a1f" if k % 4 == 0 else "#8fd0ea")):
            P = np.array([c + d * r, c + (d * math.cos(.39) + n * s * math.sin(.39)) * .62, c])
            if area(P) < 0:
                P = P[::-1]
            t.add("mosaic", np.column_stack([P, np.full(3, Z + .010 + .0004 * (k % 4 == 0) + .0002 * (k % 2 == 0))]), [(0, 1, 2)], None, None, rgb(col))
    for x, y, yaw, nm in ((6.6, 141.8, -PI / 2, None), (7.2, 152.0, -PI / 2, "p_lift"), (0, 138.6, -PI / 2, "p_muziek"), (0, 164.2, PI / 2, "p_uitkijk")):
        if nm:
            floor_sign(t, nm, x, y, Z, yaw, 1.5)
        floor_arrow(t, x, y + (1.5 if yaw > 0 else -1.5), Z, yaw, 1.2)
    # bulwark at the back: low white wall, glass on it, a seat of wood below
    e2 = [(22.2, 176.9)] + [(min(a, 22.6), b) for a, b in e]
    for s in (-1, 1):
        q = [(s * (a + .02), b) for a, b in e2]
        t.wall(np.array(q)[::s], Z, Z + .45, "paint", W, closed=False, flip=True)
    for x0, ya, x1, yb, z, style, h in L.RAILS:
        if abs(z - Z) < .1 and min(ya, yb) > 170:
            rail(t, g, x0, ya, x1, yb, z, style, h)
    for x in np.arange(-15, 15.1, 5):
        t.put(bench(2.4), [(x, 180.9, Z)], PI / 2 if False else PI / 2) if abs(x) > 6 and abs(x) < 11 else None
    t.cyl((0, 182.75, Z), (0, 183.6, Z + 6.4), .06, "gloss", W, 10)
    flag(t, (0, 183.5, Z + 5.6))
    for s in (-1, 1):
        for y in (172.0,):
            x = s * 8.4
            t.lathe([(0, 0), (.2, 0), (.2, .04), (.06, .1), (.05, .92)], "paint", "#14457f", 14, (s * 4.4, 181.4, Z))
            p = Part()
            p.cyl((-.28, 0, 0), (.30, 0, 0), .075, "gloss", "#f4f7f8", 14, .10)
            p.cyl((-.40, 0, 0), (-.28, 0, 0), .045, "paint", "#20282f", 12)
            t.put(p, [(s * 4.4, 181.4, Z + 1.05)], R=rotz(PI / 2) @ roty(.08))
    for i, (x, y) in enumerate(L.PALMS_S):
        planter(t, x, y, Z, rng, 1.6, .75, 4.6 + .5 * (i % 3), True, True, i)
    for y in np.arange(148, 176, 6.5):
        garland(t, (-11.3, y, 26.6), (11.3, y, 26.6), 1.2, .6, ("#ffdca0", "#ff9ed0", "#9fe9ff", "#fff0a0"), .06)
    for y in (144, 160, 176):
        for s in (-1, 1):
            t.put(lamppost(3.8, True), [(s * 6.9, y, Z)], PI / 2) if y > 150 else None
    kiosks(t)
    stage(parts)
    # roof of the covered part and the beam above its front
    t.plate(rect(-11.6, 11.6, 119.9, 138), (), 38.24, .02, "paint", W)
    for y in np.arange(121.5, 138, 2.0):
        t.box(-11.4, 11.4, y - .09, y + .09, 37.9, 38.22, "wood", "#f0c890", .02)
    for x in (-9, -3, 3, 9):
        for y in np.arange(122.5, 138, 4.0):
            t.cyl((x, y, 38.08), (x, y, 38.2), .20, "glow", rgb("#ffe6bc"), 14)
    t.box(-11.6, 11.6, 137.6, 138.0, 37.6, 40.7, "paint", W, .05)
    atlas.panel(t, "s_podium", (0, 138.10, 39.5), (1, 0, 0), w=6.2)
    t.box(-11.5, 11.5, 138.0, 138.06, 37.7, 37.85, "glow", rgb("#ff9ed0"), .01)
    for s in (-1, 1):
        atlas.panel(t, "p_muziek", (s * 5.6, 138.10, 39.5), (1, 0, 0), h=1.8)


def flag(t, at):
    """The flag of the harbour at the stern: blue, white, blue with a yellow sun."""
    x, y, z = at
    n = 18
    u = np.linspace(0, 1, n)
    for k, c in enumerate(("#2f87c4", "#f7f5ee", "#14457f")):
        a, b = z - k * .55, z - (k + 1) * .55
        wav = lambda v, h: (x + .18 * np.sin(v * 7 + h) * v, y + .06 + v * 2.6, h - .12 * v)
        P = [[wav(v, h) for v in u] for h in (a, b)]
        t.sheet(P, "fabric", c, two=True)


def kiosks(t):
    for k, ((x0, x1, y0, y1), nm, col) in enumerate(zip(L.KIOSKS_S, ("s_sap", "s_pizza"), ("#1c86b8", "#c2341f"))):
        s = -1 if x0 > 0 else 1                             # the side of the counter
        xf = x0 if s < 0 else x1
        t.box(x0, x1, y0, y1, Z, Z + 1.0, "gloss", col, .08)
        for y in np.arange(y0 + .25, y1 - .1, .5):
            t.box(*sorted((xf, xf + s * .03)), y - .08, y + .08, Z + .1, Z + .92, "gloss", W, .01)
        t.box(x0 - .12, x1 + .12, y0 - .12, y1 + .12, Z + 1.0, Z + 1.07, "wood", "#f0c890", .02)
        xb = x1 if s < 0 else x0
        t.box(*sorted((xb, xb + s * .12)), y0 + .1, y1 - .1, Z + 1.07, Z + 2.8, "paint", "#fdf3df", .02)
        for x in (x0 + .12, x1 - .12):
            for y in (y0 + .12, y1 - .12):
                t.cyl((x, y, Z + 1), (x, y, Z + 2.85), .05, "steel", WHITE, 10)
        t.plate(rrect(x0 - .5, x1 + .5, y0 - .4, y1 + .4, .4, 5), (), Z + 3.05, .22, "gloss", W)
        t.wall(rrect(x0 - .52, x1 + .52, y0 - .42, y1 + .42, .41, 5), Z + 2.88, Z + 2.96, "glow", rgb("#ffd98a"))
        r = np.cross([s, 0, 0], [0, 0, 1.0])
        atlas.panel(t, nm, (xf + s * .55, (y0 + y1) / 2, Z + 3.42), r, w=3.0 if nm == "s_pizza" else 3.4)
        yy = np.arange(y0 + .6, y1 - .3, .62)
        for i, y in enumerate(yy):
            if nm == "s_sap":
                glass_drink(t, xf - s * .35, y, Z + 1.07, ("#f59a1c", "#8fd14f", "#e2506a", "#fbd34a")[i % 4], 1.6)
                t.lathe([(.14, 0), (.16, .02), (.17, .40), (.15, .43), (.0, .44)], "gloss", rgb(("#f59a1c", "#8fd14f", "#e2506a", "#fbd34a")[i % 4], .5), 14, (xb + s * .4, y, Z + 1.07))
            else:
                t.lathe([(0, 0), (.24, 0), (.25, .02), (.22, .03), (0, .025)], "wood", "#f0b860", 18, (xf - s * .4, y, Z + 1.08))
                t.plate(circle(xf - s * .4, y, .20, 18), (), Z + 1.112, 0, "gloss", "#d8401f")
                for j in range(6):
                    a = j * 1.05
                    t.lathe([(0, .012), (.035, .01), (.04, 0)][::-1], "gloss", "#fbe08a" if j % 2 else "#f7f1dc", 8, (xf - s * .4 + .12 * math.cos(a), y + .12 * math.sin(a), Z + 1.112))
        if nm == "s_pizza":                                  # the oven
            t.lathe([(.55, 0), (.55, .25), (.45, .6), (.2, .78), (0, .8)], "stone", "#d9b48c", 20, (xb + s * .75, (y0 + y1) / 2, Z + 1.07))
            t.ball((xb + s * 1.22, (y0 + y1) / 2, Z + 1.28), .16, "lamp", rgb("#ff8a2a"), 10, 6)


def stage(parts):
    t = parts["Stern"]
    x0, x1, y0, y1 = L.STAGE
    cy = (y0 + y1) / 2
    t.box(x0, x1, y0, y1, Z, Z + .46, "paint", "#20282f", .03)
    t.plate(rect(x0, x1, y0, y1), (), Z + .5, .05, "wood", "#f0c08a")
    t.box(x0, x1, y1 - .02, y1 + .03, Z + .30, Z + .38, "glow", rgb("#ff9ed0"), 0)
    t.box(x0 - .8, x1 + .8, y1 + .05, y1 + .4, Z, Z + .25, "wood", "#f0c08a", .03)
    # back wall with a screen, arches in all colours around it that get larger towards the front
    t.wall(np.array([(-11.7, 120.0), (11.7, 120.0)]), Z, 38.3, "paint", "#22344a", closed=False, flip=True)
    rng = np.random.default_rng(66)
    for k in range(6):
        z = L.DECKS[k] + 1.4
        for x in (-10.2, 10.2) + ((-6.9, 6.9, -3.4, 0, 3.4) if k > 3 else ()):
            atlas.window(t, (x, 120.03, z), (1, 0, 0), 2.1, 1.8, rng.integers(0, 4), rng.random() < .85, rng, "hall")
    t.box(-4.1, 4.1, 120.02, 120.25, Z + 1.3, Z + 6.5, "gloss", "#14191d", .06)
    atlas.sign(t, "v_film", (0, 120.27, Z + 3.9), (1, 0, 0), w=7.9, h=4.9, mat="screen")
    cols = ("#7a3fb4", "#2a86d8", "#3bb54a", "#fdd02a", "#f58a1f", "#e2262c")
    for k, c in enumerate(cols):
        r = 5.6 + .42 * k
        y = 121.0 + 1.25 * k
        a = np.linspace(-.12, PI + .12, 40)
        q = np.column_stack([r * 1.22 * np.cos(a), np.full(40, y), Z + .9 + r * 1.18 * np.sin(a)])
        q[:, 2] = np.maximum(q[:, 2], Z + .45)
        t.sweep(q, rrect(-.14, .14, -.40, .40, .06, 3), "gloss", rgb(c, .35), up=(0, 1, 0))
        t.pipe(q * [.975, 1, 1] + [0, .42, -.03], .05, "glow", rgb(tone(c, 1.5)[:3]), 6)
    # spots on a bar, loudspeakers, piano, drums, microphones
    t.cyl((-6.6, 127.0, Z + 6.6), (6.6, 127.0, Z + 6.6), .07, "steel", WHITE, 8)
    for k, x in enumerate(np.arange(-5.5, 5.6, 1.57)):
        p = Part()
        p.cyl((0, 0, 0), (.36, 0, 0), .11, "paint", "#20282f", 12, .15)
        p.cyl((.36, 0, 0), (.38, 0, 0), .135, "lamp", rgb(("#ff9ed0", "#9fe9ff", "#fff0a0", "#c9a0ff")[k % 4]), 14)
        t.put(p, [(x, 127.0, Z + 6.4)], R=rotz(-PI / 2 + x * .06) @ roty(.9))
    for s in (-1, 1):
        for k in range(3):
            t.box(s * 5.9 - .42, s * 5.9 + .42, 126.2, 127.0, Z + .5 + k * .82, Z + 1.28 + k * .82, "paint", "#1a2026", .04)
            t.cyl((s * 5.9, 127.0, Z + .9 + k * .82), (s * 5.9, 127.02, Z + .9 + k * .82), .30, "paint", "#3a4650", 20)
    drums(t, (2.6, 122.9, Z + .5))
    piano(t, (-3.1, 123.0, Z + .5))
    for x in (-1.0, 1.0):
        t.lathe([(0, 0), (.16, 0), (.15, .02), (.02, .03), (.015, 1.12)], "paint", "#20282f", 12, (x, 126.2, Z + .5))
        t.cyl((x, 126.2, Z + 1.6), (x, 126.34, Z + 1.68), .035, "steel", "#c9d0d4", 10, .045)
    # benches in front of it, in the colours of the arches
    for k, y in enumerate(L.BENCH_S):
        for s in (-1, 1):
            t.box(*sorted((s * 1.4, s * 6.2)), y - .28, y + .28, Z + .36, Z + .46, "gloss", cols[(k * 2 + (s > 0)) % 6], .04)
            for x in (2.0, 3.8, 5.6):
                t.box(s * x - .06, s * x + .06, y - .2, y + .2, Z, Z + .38, "paint", W, .02)


def drums(t, at):
    p = Part()
    p.cyl((0, -.25, .40), (0, .25, .40), .36, "gloss", "#e2262c", 28)
    p.cyl((0, .25, .40), (0, .262, .40), .33, "paint", W, 28)
    for x, y, z, r, h in ((-.36, -.1, .78, .17, .2), (.30, -.1, .78, .18, .22), (-.75, -.35, .36, .24, .42), (.62, -.55, .58, .19, .16)):
        p.cyl((x, y, z), (x, y, z + h), r, "gloss", "#e2262c", 20)
        p.cyl((x, y, z + h), (x, y, z + h + .01), r * .97, "paint", W, 20)
        p.lathe([(r * 1.02, h - .03), (r * 1.06, h - .01), (r * 1.02, h + .015)], "steel", WHITE, 20, (x, y, z))
    for x, y, z in ((-.85, .1, 1.22), (.85, .0, 1.28), (.95, -.6, .95)):
        p.cyl((x, y, 0), (x, y, z), .014, "steel", WHITE, 6)
        p.lathe([(.26, 0), (.08, .03), (.0, .05)], "steel", "#f2cf7a", 20, (x, y, z))
    p.put(stool("#20282f", .5), [(0, -.75, 0)])
    t.put(p, [at])


def piano(t, at):
    """White grand piano with the lid open."""
    p = Part()
    o = np.array([(-.75, .75), (.75, .75), (.75, -.1), (.62, -.55), (.2, -.8), (-.1, -1.05), (-.45, -1.15), (-.75, -.95)])
    p.plate(o, (), 1.0, .30, "gloss", W)
    for x, y in ((-.62, .6), (.62, .6), (-.4, -.9)):
        p.cyl((x, y, 0), (x, y, .72), .05, "gloss", W, 10)
    p.box(-.75, .75, .72, 1.02, .70, .78, "gloss", W, .02)
    p.box(-.70, .70, .76, .98, .78, .80, "gloss", "#fbfaf5", 0)
    for k in range(36):
        if k % 7 not in (2, 6):
            p.box(-.68 + k * .0385 + .025, -.68 + k * .0385 + .045, .76, .88, .80, .815, "gloss", "#14181c", 0)
    q = (o - [-.75, 0]) * [.95, 1] + [-.75, 0]
    R = roty(-.75)
    l = Part()
    l.plate(q - [-.75, 0], (), .03, .03, "gloss", W)
    p.put(l, [(-.75, 0, 1.0)], R=R)
    p.cyl((.45, -.1, 1.0), (.10, -.1, 1.78), .015, "gloss", "#f2cf7a", 6)
    p.put(stool("#e2262c", .5), [(0, 1.45, 0)])
    t.put(p, [at], .5)


DONE = {"cabins", "stage", "bench", "planter", "kiosk", "stern", "fountain", "liftglass", "lifttop", "front"}


def make(parts, origins):
    canyon(parts)
    ground(parts)
    boulevard(parts)
