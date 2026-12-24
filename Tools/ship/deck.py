"""The open top deck: floors, pools, railings, sun decks and everything to lie on."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *

Z = L.Z_TOP
POOLW, POOLF = "#7fd3ea", "#62c4e4"


def B(name):
    return next(b for b in L.BASINS if b["name"] == name)


def hole(b, e=0.):
    return rect(b["x0"] - e, b["x1"] + e, b["y0"] - e, b["y1"] + e)


def pool(t, b, rng, wall=POOLW, floor=POOLF, coping="#f3f1ea", ladders=True, pattern=True, lights=True, r=.02):
    """Tiles, coping, seat along the edge, lamps below the water."""
    x0, x1, y0, y1 = b["x0"], b["x1"], b["y0"], b["y1"]
    w, z0 = b["level"], b["level"] - b["depth"]
    ring = rect(x0, x1, y0, y1)[::-1]
    out = rrect(x0 - .5, x1 + .5, y0 - .5, y1 + .5, .18, 4)
    t.plate(out, [ring], Z + .045, .06, "stone", coping, under=False)
    t.wall(ring, w + .02, Z + .045, "stone", coping)
    t.wall(ring, w - .30, w + .02, "mosaic", "#2f7fc0")
    t.wall(ring, z0, w - .30, "mosaic", wall)
    t.plate(ring[::-1], (), z0, 0, "mosaic", floor)
    deep = b["depth"] > 1.2
    if deep:                                                # seat all around, and steps in two corners
        s = .42
        zb = w - .55
        inner = rect(x0 + s, x1 - s, y0 + s, y1 - s)[::-1]
        t.plate(ring[::-1], [inner], zb, .12, "mosaic", "#c9eef6")
        n = int(min(5, (zb - z0) / .34))
        for (cx, sx) in ((x0, 1), (x1, -1)):
            t.boxes([[min(cx, cx + sx * 1.7), max(cx, cx + sx * 1.7), y0, y0 + s + .34 * (k + 1), zb - .34 * (k + 1) - .34, zb - .34 * (k + 1)] for k in range(n)], "mosaic", "#e4f6fa", .02)
            t.boxes([[min(cx, cx + sx * 1.7), max(cx, cx + sx * 1.7), y0 + s + .34 * (k + 1) - .05, y0 + s + .34 * (k + 1) + .002, zb - .34 * (k + 1) - .02, zb - .34 * (k + 1) + .003] for k in range(n)], "mosaic", "#1b5fa8", 0)
    if pattern and deep:                                    # waves on the bottom
        W, D = x1 - x0, y1 - y0
        for k in range(int(D / 2.2)):
            y = y0 + 1.6 + 2.2 * k
            if y > y1 - 1.2:
                break
            xs = np.linspace(x0 + .6, x1 - .6, 41)
            a = .28 * np.sin((xs - x0) * 2 * PI / 3.2 + k)
            t.sheet([np.column_stack([xs, y + a - .16, np.full(41, z0 + .01)]), np.column_stack([xs, y + a + .16, np.full(41, z0 + .01)])], "mosaic", "#1f74bd" if k % 2 else "#e9f7fa", flip=True)
    if lights:
        zz = w - min(.9, b["depth"] * .6)
        for y in np.arange(y0 + 1.2, y1 - .5, 2.4):
            for x, s in ((x0, 1), (x1, -1)):
                t.cyl((x - s * .02, y, zz), (x + s * .03, y, zz), .13, "lamp", rgb("#8fe6ff"), 14)
                t.cyl((x - s * .02, y, zz), (x + s * .02, y, zz), .17, "steel", WHITE, 14)
    if ladders:
        for x, s in ((x0, 1), (x1, -1)):
            y = y1 - 1.6
            for e in (-.28, .28):
                q = curve([(x - s * .55, y + e, Z + .03), (x - s * .52, y + e, Z + .62), (x - s * .15, y + e, Z + .86), (x + s * .10, y + e, Z + .55), (x + s * .12, y + e, w - 1.1)], 16)
                t.pipe(q, .024, "steel", WHITE, 8)
            t.cyls([(x + s * .12, y - .28, w - .3 - .28 * k) for k in range(3)], [(x + s * .12, y + .28, w - .3 - .28 * k) for k in range(3)], .02, "steel", WHITE, 6)


def whirl(t, b):
    """Round tub with a seat, jets and a ring of light."""
    cx, cy = (b["x0"] + b["x1"]) / 2, (b["y0"] + b["y1"]) / 2
    w = b["level"]
    r = 1.7
    sq = lambda q, e=0.: rrect(cx - q, cx + q, cy - q, cy + q, (.62 + e) * q / r, 6)
    t.plate(sq(2.25), [sq(r)[::-1]], Z + .12, .13, "gloss", "#f4f7f8", under=False)
    t.wall(sq(r)[::-1], w - .16, Z + .12, "gloss", "#f4f7f8")
    t.wall(sq(2.28), Z + .0, Z + .05, "glow", rgb("#56d6ff"))
    t.plate(sq(r), [sq(1.15)[::-1]], w - .16, 0, "mosaic", "#bfeaf5")
    t.wall(sq(1.15)[::-1], w - .5, w - .16, "mosaic", "#2f7fc0")
    t.plate(sq(1.15), (), w - .5, 0, "mosaic", "#7fd3ea")
    a = np.arange(12) / 12 * 2 * PI
    q = np.stack([cx + 1.12 * np.cos(a), cy + 1.12 * np.sin(a), np.full(12, w - .32)], 1)
    t.cyls(q, q - np.stack([np.cos(a), np.sin(a), 0 * a], 1) * .04, .05, "lamp", rgb("#a6efff"), 8)
    for s in (-1, 1):
        t.box(cx + s * 2.0 - .12, cx + s * 2.0 + .12, cy - .3, cy + .3, Z + .12, Z + .17, "fabric", "#35b6d4", .03)


def teakfloor(t, outline, holes, z=Z, mat="teak", col="#ffffff"):
    t.plate(outline, holes, z, 0, mat, col)


def patch(t, outline, z, mat, col, border=None, w=.10):
    """Coloured floor with a border line."""
    o = np.asarray(outline, float)
    t.plate(o, (), z, 0, mat, col)
    if border:
        c = o.mean(0)
        k = 1 - w / np.abs(o - c).max(0)
        t.plate(o, [((o - c) * k + c)[::-1]], z + .004, 0, mat, border)


def floors(parts):
    n, m, s = parts["DeckN"], parts["DeckM"], parts["DeckS"]
    E = L.HB - .02
    hn = [hole(b) for b in L.BASINS if b["y1"] < -40 and b["y0"] > -90]
    teakfloor(n, rect(-E, E, -91.75, -32), hn)
    hm = [rect(-L.OPEN, L.OPEN, 4, 27.4), rect(-L.OPEN, -2.4, -32, -4), rect(2.4, L.OPEN, -32, -4), rect(-2.4, 2.4, -27.4, -4)]
    # the openings leave a bridge in the middle and a landing at both lifts
    o = np.array([(-E, -32), (-L.OPEN, -32), (-L.OPEN, -4), (L.OPEN, -4), (L.OPEN, -32), (E, -32), (E, 61), (-E, 61)], float)
    teakfloor(m, o, [rect(-L.OPEN, L.OPEN, 4, 27.4)] + [hole(B(k)) for k in ("duik", "plons2")])
    teakfloor(m, rect(-2.4, 2.4, -32, -27.4), ())
    y7 = L.stern_end(7)
    o = np.array([(-E, 61), (E, 61), (E, y7), (L.CAN_S, y7), (L.CAN_S, L.EDGE_S + 4.7), (L.CAN_S - 4.8, L.EDGE_S + 4.7), (L.CAN_S - 4.8, L.EDGE_S), (-L.CAN_S, L.EDGE_S), (-L.CAN_S, y7), (-E, y7)], float)
    teakfloor(s, o, [hole(B(k)) for k in ("plons3", "plons1", "plons4")])
    # thickness where one looks at the edge: openings and landings
    W = "#f3f5f6"
    for t, r, z0 in ((m, rect(-L.OPEN, L.OPEN, 4, 27.4)[::-1], 41.9), (m, np.array([(-L.OPEN, -32), (-2.4, -32), (-2.4, -27.4), (2.4, -27.4), (2.4, -32), (L.OPEN, -32), (L.OPEN, -4), (-L.OPEN, -4)], float)[::-1], 41.9)):      # one opening round the landing of the lift; three boxes left two boards hanging in it
        t.wall(r, z0, Z, "paint", W)
        t.wall(np.array(r), Z - .42, Z - .30, "glowpaint", rgb("#35b6d4", .4))
    for t, r in ((m, rect(-8.6, 8.6, 27.4, 34)), (m, rect(-2.4, 2.4, -34, -27.4)), (m, rect(-8.6, 8.6, -4, 4)), (s, rect(L.CAN_S - 4.8, L.CAN_S + .1, L.EDGE_S - 2, L.EDGE_S + 4.7))):
        t.plate(r, (), 42.45, .02, "paint", W)
    m.wall(np.array([(-L.OPEN, -4), (L.OPEN, -4), (L.OPEN, 4), (-L.OPEN, 4)]), 42.45, Z, "paint", W)
    s.wall(np.array([(L.CAN_S - 4.8, L.EDGE_S), (L.CAN_S, L.EDGE_S), (L.CAN_S, L.EDGE_S + 4.7), (L.CAN_S - 4.8, L.EDGE_S + 4.7)]), 42.45, Z, "paint", W)
    s.box(-L.CAN_S, L.CAN_S, L.EDGE_S - .3, L.EDGE_S, 40.6, Z, "paint", W, .03)
    s.box(-L.CAN_S, L.CAN_S, L.EDGE_S - .02, L.EDGE_S + .03, 42.4, 42.65, "glowpaint", rgb("#2f87c4", .5), .01)
    for sd in (-1, 1):
        s.wall(np.array([(sd * L.CAN_S, L.EDGE_S), (sd * L.CAN_S, y7)])[::sd], 42.4, Z, "paint", W, closed=False, flip=True)
        s.box(sd * L.CAN_S, sd * E, y7 - .15, y7, 42.2, Z + .02, "paint", W, .02)
    # the underside of the deck next to the openings, for who looks up from the park and the boulevard
        m.plate(rect(*sorted((sd * L.OPEN, sd * (L.OPEN + 3))), -32, 27.4), (), 42.40, 0, "paint", W, down=True)
        s.plate(rect(*sorted((sd * L.CAN_S, sd * (L.CAN_S + 3))), L.EDGE_S, y7 - .15), (), 42.42, 0, "paint", W, down=True)
    # running track along both sides: red with white lines and numbers
    for sd in (-1, 1):
        x0, x1 = sorted((sd * L.TRACK[0], sd * L.TRACK[1]))
        for t, a, b in ((m, -36.2, 61), (s, 61, 122)):
            if sd < 0 and t is m:
                pass
            t.plate(rect(x0, x1, a, b), (), Z + .008, 0, "rubber", "#c2452f")
            for x in (x0 + .05, (x0 + x1) / 2, x1 - .05):
                t.plate(rect(x - .035, x + .035, a, b), (), Z + .013, 0, "rubber", "#f5f5f2")
        for y in range(-30, 120, 15):
            t = m if y < 60 else s
            for i, x in enumerate(((x0 * 3 + x1) / 4, (x0 + x1 * 3) / 4)):
                floor_arrow(t, x, y + (2 if i else -2), Z + .004, PI / 2 if i else -PI / 2, 1.0, "#f5f5f2")
    # blue soft floor around the pools of the slides and under the tower
    s.plate(rrect(-17.2, 17.2, 87.6, 105.6, 2.2, 6), [hole(B(k), .48) for k in ("plons3", "plons1", "plons4")], Z + .006, 0, "rubber", "#2f9fc8")
    s.plate(rrect(-17.2, -9, 88.2, 90.2, .8, 4), (), Z + .010, 0, "rubber", "#f6c945")
    s.plate(rrect(8.6, 17.0, 62.4, 87.0, 1.6, 6), (), Z + .004, 0, "rubber", "#f0d9a8")
    s.plate(rrect(-3.6, 5.4, 61.6, 79.4, 1.2, 6), (), Z + .005, 0, "rubber", "#f4a23a")
    m.plate(rrect(3.6, 19.5, 40.6, 60.4, 1.0, 6), [hole(B("duik"), .48)], Z + .005, 0, "rubber", "#3d8fc9")
    m.plate(rrect(-3.2, 3.2, 40.6, 60.6, .8, 5), [hole(B("plons2"), .48)], Z + .006, 0, "rubber", "#e9544a")
    n.plate(rrect(-7.0, 7.0, -56, -45, 1.4, 6), [hole(B("pret"), .48)], Z + .006, 0, "rubber", "#f6c945")


def routes(parts):
    """Arrows and pictograms on the floor: he cannot read yet."""
    N, S, E, W = -PI / 2, PI / 2, 0., PI
    n, m, s = parts["DeckN"], parts["DeckM"], parts["DeckS"]
    z = Z
    f = [(m, "p_glijbaan", 2.4, 38.4, S), (m, "p_duiken", 5.4, 38.4, S), (m, "p_zwemmen", -3.0, 38.4, N), (m, "p_surf", -13.1, 38.9, S), (m, "p_reuzenrad", -9.6, 22.0, N),
         (m, "p_golf", 12.0, 28.6, N), (m, "p_uitkijk", -20.5, -17, W), (m, "p_park", 0, -35.4, S), (n, "p_zwemmen", 0, -57.4, N), (n, "p_brug", 0, -87.6, N), (n, "p_zwemmen", -1.9, -87.6, N),
         (n, "p_ijs", 0, -44.6, S), (s, "p_sport", 0, 105.9, S), (s, "p_klimmen", -2.4, 121.9, S), (s, "p_muziek", -6.5, 136.0, S), (s, "p_lift", 9.1, 136.6, S), (s, "p_glijbaan", -1.4, 62.4, S)]
    for t, nm, x, y, yaw in f:
        floor_sign(t, nm, x, y, z, yaw, 1.5)
    for t, x, y, yaw, c in ((m, 2.4, 40.0, S, "#f5f5f2"), (m, 5.4, 39.9, S, "#f5f5f2"), (m, -3.0, 36.6, N, "#f5f5f2"), (m, -18.3, -17, W, "#f5f5f2"), (n, 0, -89.6, N, "#f5f5f2"), (s, 0, 107.4, S, "#f5f5f2"),
                            (s, -6.5, 137.3, S, "#f5f5f2"), (s, 9.1, 138.2, S, "#f5f5f2"), (s, -1.4, 63.9, S, "#f5f5f2"), (m, 7.6, 60.2, N, "#f5f5f2")):
        floor_arrow(t, x, y, z, yaw, 1.3, c)
    # route along the long sides, from the lifts forward and back
    for sd in (-1, 1):
        for y in (30, 14, -2, -18, -34, -46, -58, -70):
            floor_arrow(m if y > -32 else n, sd * (10.8 if y > -33 else 11.3), y, z, N, .9, "#35b6d4")
        for y in (64, 72, 80, 88, 100):
            floor_arrow(s, sd * 18.4, y, z, S, .9, "#35b6d4")


def sundecks(parts):
    for s in (-1, 1):
        t = parts["DeckN"]
        x0, x1 = sorted((s * 15.2, s * (L.HB - .02)))
        t.plate(rrect(x0, x1, -82, -38, .12, 2), (), L.Z_SUN, 0, "teak", WHITE)
        t.plate(rect(x0 - .02, x1 + .02, -82.02, -37.98), (), 46.61, .01, "paint", "#eef2f4")
        t.wall(rect(x0 - .02, x1 + .02, -82.02, -37.98), 46.6, L.Z_SUN, "paint", "#f4f7f8")
        t.wall(rect(x0 - .05, x1 + .05, -82.05, -37.95), 46.74, 46.86, "glowpaint", rgb("#35b6d4", .7))
        # wooden ceiling with round lamps
        slats(t, x0 + .3, x1 - .3, -81.7, -38.3, 46.52, "wood", "#c08a56", .26, "y", .06, .10)
        for y in np.arange(-79, -39, 4.2):
            for x in (s * 17.4, s * 21.2):
                t.cyl((x, y, 46.50), (x, y, 46.60), .16, "glow", rgb("#ffe2ad"), 12)
        for y in L.SUN_COLS:
            t.lathe([(.22, 0), (.22, .12), (.13, .2), (.12, 3.2), (.2, 3.62)], "paint", "#f4f7f8", 14, (s * 15.6, y, Z))
            t.lathe([(.145, .5), (.145, .62)], "glow", rgb("#7fdcff"), 14, (s * 15.6, y, Z))
            t.lathe([(.2, 0), (.12, .25), (.12, 3.62)], "paint", "#f4f7f8", 10, (s * 23.9, y, Z))
        # light strip and slats that give shade on the pool side
        for y in (-82, -38):
            pass
    for st in L.STAIRS:
        if abs(abs(st[0]) - 17.5) < .1 and st[2] == Z:
            t = parts["DeckN"]
            steps(t, st)
            steprail(t, st)
            # closed sides below the flight
            x0, y0, z0, x1, y1, z1, hw = st[:7]
            for e in (-hw, hw):
                P = np.array([(x0 + e, y0, z0), (x1 + e, y1, z0), (x1 + e, y1, z1 - .1)])
                t.add("paint", P, [(0, 1, 2)], None, None, rgb("#eef2f4"))
                t.add("paint", P, [(0, 2, 1)], None, None, rgb("#eef2f4"))


def rails(parts):
    for x0, y0, x1, y1, z, style, h in L.RAILS:
        if z < 42.9 or (y1 < -92.5 and z < 43.1 and y0 < -92.5):
            continue                                            # the stern and the dome have their own
        rail(parts["Rails"], parts["DeckGlass"], x0, y0, x1, y1, z, style, h)
    t = parts["Rails"]
    for y in (-30, 34, 58, 92, 126):
        for s in (-1, 1):
            t.put(lifebuoy(), [(s * (L.HB - .24), y, Z + .70)], PI if s > 0 else 0)


def loungers(parts):
    t, far = parts["Lounges"], parts["ThingsN"]
    rng = np.random.default_rng(21)
    cols = ["#35b6d4", "#fbc41a", "#f4703c", "#e8468f", "#57b947"]
    at, yaw, par = [], [], []
    tw = {c: ([], []) for c in cols}
    for k, (x, y, n, axis, yw, z, step) in enumerate(L.LOUNGES):
        for i in range(n):
            p = (x, y + i * step, z) if axis == "y" else (x + i * step, y, z)
            at.append(p)
            yaw.append(yw)
            if rng.random() < .42:
                c = cols[int(rng.integers(0, 5))]
                tw[c][0].append(p)
                tw[c][1].append(yw)
        # parasols between the beds
        d = math.cos(yw)
        for i in range(1, n, 3):
            if z > 50 or abs(x) > 19.5 and z < 46 or (z < 44 and y < -100):
                continue
            px, py = x - d * .95, y + (i + .5) * step
            if z < 46 and abs(px) > 14.9 and y < -38:
                continue
            par.append((px, py, z, k))
    t.put(lounger(), at, yaw)
    for c in cols:
        if tw[c][0]:
            t.put(towel(c), tw[c][0], tw[c][1])
    pairs = [("#fbc41a", "#f6f4ec"), ("#35b6d4", "#f6f4ec"), ("#f4703c", "#f6f4ec")]
    for j, pr in enumerate(pairs):
        q = [p[:3] for p in par if p[3] % 3 == j]
        for part, sel in ((parts["ThingsN"], lambda y: y < -32), (parts["ThingsM"], lambda y: -32 <= y < 61), (parts["ThingsS"], lambda y: y >= 61)):
            qq = [p for p in q if sel(p[1])]
            if qq:
                part.put(parasol(*pr), qq, [.2 + .3 * i for i in range(len(qq))])


def bars(parts):
    """The juice bar under the screen and the two long bars under the sun decks."""
    t = parts["ThingsN"]
    x0, x1, y0, y1 = L.BAR_N
    z = Z
    # counter all around, in waves of blue; roof with a wooden edge; back wall with bottles
    t.plate(rrect(x0, x1, y0, y1, .5, 5), (), z + 1.12, .08, "stone", "#f5f3ee", "gloss", "#f4f7f8")
    t.wall(rrect(x0 + .22, x1 - .22, y0 + .22, y1 - .22, .4, 5), z, z + 1.06, "gloss", "#1c86b8")
    for k, c in enumerate(("#57d0ea", "#f2f8fa", "#0f5f96")):
        t.wall(rrect(x0 + .2, x1 - .2, y0 + .2, y1 - .2, .4, 5), z + .22 + .2 * k, z + .30 + .2 * k, "glowpaint", rgb(c, .6 if k == 0 else 0))
    t.wall(rrect(x0 + .16, x1 - .16, y0 + .16, y1 - .16, .4, 5), z + .02, z + .08, "glow", rgb("#57d6ff"))
    t.box(-2.6, 2.6, -40.15, -39.85, z + 1.1, z + 3.0, "wood", "#8a5b36", .02)
    rng = np.random.default_rng(7)
    fruit = ["#f59a1c", "#e2361f", "#8fd14f", "#fbd34a", "#a24fc0", "#ff7fae"]
    for s in (-1, 1):
        for k in range(3):
            zz = z + 1.45 + .48 * k
            yy = -40 + s * .30
            t.box(-2.5, 2.5, yy - .15, yy + .15, zz - .03, zz, "wood", "#c99a63", .008)
            t.box(-2.5, 2.5, yy - s * .13 - .01, yy - s * .13 + .01, zz + .30, zz + .34, "glow", rgb("#ffe0a0"), 0)
            for i, x in enumerate(np.arange(-2.35, 2.36, .168)):
                c = fruit[(i // 3 + k) % 6]
                t.lathe([(0, 0), (.05, 0), (.052, .17), (.02, .23), (.02, .28), (0, .28)], "gloss", rgb(c, .5), 8, (x, yy, zz))
    for s, yy in ((-1, y0 + .3), (1, y1 - .3)):
        for x in np.arange(-3.3, 3.4, 1.1):
            glass_drink(t, x, yy, z + 1.12, fruit[int(abs(x) * 3) % 6], 1.5)
            t.put(stool("#fbc41a" if int(x * 10) % 2 else "#35b6d4", .72), [(x + .25, yy + s * .75, z)])
        bowl = (0.55, yy, z + 1.12)
        t.lathe([(.05, 0), (.10, .01), (.22, .12), (.23, .13), (.2, .12), (0, .05)], "gloss", WHITE, 16, bowl)
        for k in range(9):
            a = k * 2.4
            t.ball((bowl[0] + .1 * math.cos(a) * (k > 0), bowl[1] + .1 * math.sin(a) * (k > 0), bowl[2] + .13 + .03 * (k % 3)), .065, "gloss", fruit[k % 5], 10, 6)
    t.plate(rrect(x0 - .35, x1 + .35, y0 - .45, y1 + .45, .7, 5), (), z + 3.4, .34, "paint", "#f4f7f8")
    t.wall(rrect(x0 - .38, x1 + .38, y0 - .48, y1 + .48, .7, 5), z + 3.10, z + 3.22, "glow", rgb("#ffb84a"))
    for x in (x0 + .35, x1 - .35):
        for y in (y0 + .35, y1 - .35):
            t.cyl((x, y, z + 1.1), (x, y, z + 3.1), .06, "steel", WHITE, 12)
    for s in (-1, 1):
        atlas.panel(t, "s_sap", (0, -40 + s * 2.72, z + 3.75), (s, 0, 0), h=.62)
    cone(t, (-4.9, -37.0, z), 1.5)
    # the screen: a frame of rounded steel on two legs, the film to the pool, the picture to the south
    t.box(-6.45, 6.45, -40.5, -39.5, 46.6, 54.6, "gloss", "#16222c", .14)
    for x in (-5.2, 5.2):
        t.box(x - .28, x + .28, -40.3, -39.7, Z, 46.8, "paint", "#f4f7f8", .08)
        t.box(x - .34, x + .34, -40.36, -39.64, Z, Z + .25, "paint", "#14457f", .04)
    atlas.sign(t, "v_film", (0, -40.53, 50.65), (-1, 0, 0), w=11.9, h=7.2, mat="screen")
    atlas.sign(t, "v_dek", (0, -39.47, 50.65), (1, 0, 0), w=11.9, h=7.2, mat="sign")
    t.wall(rrect(-6.5, 6.5, -40.55, -39.45, .14, 2), 54.62, 54.72, "glow", rgb("#57d6ff"))
    for s in (-1, 1):
        for k in range(4):
            t.box(s * 7.0 - .28, s * 7.0 + .28, -40.4, -39.8, 49.0 + k * .9, 49.8 + k * .9, "paint", "#20282f", .05)
        t.box(s * 6.4, s * 7.2, -40.1, -39.9, 49.2, 52.4, "steel", WHITE, 0)
    # bars under the sun decks
    for s in (-1, 1):
        x0, x1 = sorted((s * 19.8, s * 20.6))
        t.box(x0, x1, -64, -52, z, z + 1.08, "gloss", "#f07f2e" if s < 0 else "#e8468f", .05)
        t.box(x0 - .12, x1 + .12, -64.1, -51.9, z + 1.08, z + 1.15, "stone", "#f7f5f0", .02)
        t.boxes([[min(s * 19.78, s * 19.74), max(s * 19.78, s * 19.74), y, y + .06, z + .15, z + 1.0] for y in np.arange(-63.8, -52.1, .4)], "paint", "#f8d9b8" if s < 0 else "#fbd0e2", .01)
        t.box(min(s * 19.78, s * 19.70), max(s * 19.78, s * 19.70), -64, -52, z + .98, z + 1.04, "glow", rgb("#ffd27a"), 0)
        t.box(s * 23.2, s * 23.9, -64, -52, z, z + 1.0, "wood", "#9a6b42", .02)
        for y in np.arange(-63.2, -52, 1.5):
            t.put(stool("#f6f4ec", .72), [(s * 19.1, y, z)])
            glass_drink(t, s * 20.1, y + .5, z + 1.15, fruit[int(-y * 2) % 6], 1.5)
        for k, y in enumerate((-61.4, -58, -54.6)):
            t.lathe([(.16, 0), (.18, .02), (.19, .44), (.17, .48), (.05, .5), (.05, .55), (0, .55)], "gloss", rgb(fruit[k], .5), 16, (s * 23.5, y, z + 1.0))
        cone(t, (s * 20.1, -65.0, z), 1.35, ("#fff3cf", "#ff9fc4"))


def screens_of_water(parts):
    """Toys in the shallow pool: two mushrooms that rain, three coloured gates and spouting fish."""
    t = parts["ThingsN"]
    b = B("pret")
    w, z0 = b["level"], b["level"] - b["depth"]
    for x, c, d in ((-3.4, "#e2361f", "#fff6e8"), (3.4, "#1f8fd0", "#fff6e8")):
        y = -50.5
        t.lathe([(.30, 0), (.18, .25), (.13, 1.0), (.13, 2.5), (.2, 2.7)], "gloss", "#fff6e8", 16, (x, y, z0))
        t.lathe([(.15, 2.55), (.8, 2.45), (1.45, 2.38), (1.55, 2.48), (1.35, 2.9), (.85, 3.28), (.3, 3.45), (0, 3.48)], "gloss", rgb(c, .85), 28, (x, y, z0))
        for k in range(9):
            a, r = k * 2.4, 1.18 * ((k + .6) / 9) ** .5
            zz = 2.9 + .58 * (1 - (r / 1.4) ** 2)
            t.lathe([(0, .05), (.17, .03), (.19, 0)][::-1], "gloss", rgb(d, .6), 12, (x + r * math.cos(a), y + r * math.sin(a), z0 + zz + .02))
        # the rain
        a = np.arange(22) / 22 * 2 * PI
        q = np.stack([x + 1.5 * np.cos(a), y + 1.5 * np.sin(a), np.full(22, z0 + 2.4)], 1)
        t.cyls(q, q * [1, 1, 0] + [0, 0, w], .012, "lamp", rgb("#dff6ff"), 4, caps=False)
    for k, (y, c) in enumerate(((-53.4, "#fbc41a"), (-50.5, "#57b947"), (-47.6, "#f4703c"))):
        q = [(1.35 * math.cos(a), y, z0 + 1.35 * 1.5 * math.sin(a)) for a in np.linspace(0, PI, 17)]
        t.pipe(q, .10, "gloss", rgb(c, .8), 12)
        for a in np.linspace(.5, PI - .5, 7):
            p = np.array([1.28 * math.cos(a), y, z0 + 1.9 * math.sin(a)])
            t.cyl(p, p * [.3, 1, 0] + [0, 0, w], .009, "lamp", rgb("#dff6ff"), 4, caps=False)
    # stripes in the bottom: rings around the mushrooms
    for x in (-3.4, 3.4):
        for r, c in ((1.9, "#f6c945"), (1.55, "#f2fafc"), (1.2, "#f4703c")):
            t.plate(circle(x, -50.5, r, 36), (), z0 + .004 + (1.9 - r) * .01, 0, "mosaic", c)
    # a whale that blows, on the edge of the large pool
    q = B("groot")
    fish(t, (0, q["y0"] + 2.0, q["level"] - .25), PI / 2)


def fish(t, at, yaw):
    """A friendly whale half out of the water."""
    p = Part()
    u = np.linspace(0, 1, 15)
    r = np.array([.02, .42, .62, .74, .80, .82, .80, .75, .67, .57, .46, .35, .25, .15, .01])
    x = 1.1 - 2.6 * u
    z = .15 + .75 * np.clip(u - .62, 0, 1) ** 1.4 * 2
    a = np.arange(20) / 20 * 2 * PI
    P = np.stack([np.broadcast_to(x[:, None], (15, 20)), r[:, None] * np.cos(a)[None] * .95, z[:, None] + r[:, None] * np.sin(a)[None] * .85], 2)
    col = np.array([[rgb("#2f7fc4" if math.sin(a[(j) % 20] + .15) > -.35 else "#eaf4f8") for j in range(20)] for _ in range(14)])
    p.sheet(P, "gloss", col, closed_v=True)
    for s in (-1, 1):
        p.ball((.72, s * .52, .42), .075, "gloss", "#10151a", 10, 6)
        p.ball((.77, s * .55, .45), .025, "gloss", WHITE, 6, 4)
        p.sweep(curve([(.1, s * .72, .05), (-.15, s * 1.1, -.08), (-.45, s * 1.3, -.02)], 6), rrect(-.18, .18, -.04, .04, .03, 2), "gloss", "#2a72b4", up=(0, 0, 1), scale=np.linspace(1.1, .3, 7))
        p.sweep(curve([(-1.45, 0, .93), (-1.75, s * .35, 1.12), (-1.85, s * .75, 1.2)], 6), rrect(-.2, .2, -.04, .04, .03, 2), "gloss", "#2a72b4", up=(0, 0, 1), scale=np.linspace(1.1, .35, 7))
    for k in range(6):
        b = k * PI / 3
        q = [(.15 + .7 * v * math.cos(b), .7 * v * math.sin(b), .95 + 1.9 * v - 1.9 * v * v * 1.15) for v in np.linspace(0, 1, 8)]
        p.pipe(q, .02, "lamp", rgb("#dff6ff"), 5)
    t.put(p, [at], yaw, 1.15)


def green(parts):
    rng = np.random.default_rng(31)
    for i, (x, y) in enumerate(L.PALMS_T):
        t = parts["ThingsN" if y < -32 else "ThingsM" if y < 61 else "ThingsS"]
        planter(t, x, y, Z, rng, 1.6, .75, 4.4 + .5 * (i % 3), True, True, i)
    # lights over the pool, from palm to palm and along the sun decks
    t = parts["ThingsN"]
    for s in (-1, 1):
        for a, b in (((12.2, -86.2), (15.2, -78)), ):
            pass
        for y0, y1 in ((-81.5, -66), (-66, -48)):
            garland(t, (s * 15.3, y0, 48.1), (s * 15.3, y1, 48.1), .5)
    for y in (-81.5, -74, -66, -57, -48):
        garland(t, (-15.3, y, 48.1), (15.3, y, 48.1), 1.6, .75, ("#ffdca0", "#ffb3d2", "#a8ecff", "#fff0a8"), .06)
    for y in (-81.5, -74, -66, -57, -48):
        for s in (-1, 1):
            t.cyl((s * 15.3, y, 47), (s * 15.3, y, 48.15), .025, "steel", WHITE, 6)
    t = parts["ThingsM"]
    for y0, y1, s in ((-31, -4, 1), (4, 27, 1), (-31, -4, -1), (4, 27, -1)):
        n = 3
        for k in range(n):
            a, b = y0 + (y1 - y0) * k / n, y0 + (y1 - y0) * (k + 1) / n
            garland(t, (s * 8.75, a, 46.3), (s * 8.75, b, 46.3), .45, .6)
            t.cyl((s * 8.75, a, Z), (s * 8.75, a, 46.35), .035, "steel", WHITE, 8)
        t.cyl((s * 8.75, y1, Z), (s * 8.75, y1, 46.35), .035, "steel", WHITE, 8)
    for y in (-31, -22, -13, -4, 4, 11.7, 19.3, 27):
        garland(t, (-8.75, y, 46.3), (8.75, y, 46.3), .9, .7, ("#ffdca0", "#fff0c8"), .05)


def way(parts):
    """Totems, telescopes and the glass landing above the sea."""
    (x, y), (x2, y2) = L.TOTEMS
    totem(parts["ThingsM"], x, y, Z, PI / 2, ("p_lift", "p_glijbaan", "p_duiken", "p_zwemmen"))
    totem(parts["ThingsM"], x2, y2, Z, PI / 2, ("p_lift", "p_park", "p_zwemmen", "p_reuzenrad"))
    t = parts["ThingsM"]
    for x, y in L.TELES:
        s = -1 if x < 0 else 1
        t.lathe([(0, 0), (.2, 0), (.2, .04), (.06, .1), (.05, .92)], "paint", "#14457f", 14, (x, y, Z))
        p = Part()
        p.cyl((-.28, 0, 0), (.30, 0, 0), .075, "gloss", "#f4f7f8", 14, .10)
        p.cyl((-.40, 0, 0), (-.28, 0, 0), .045, "paint", "#20282f", 12)
        p.cyl((.30, 0, 0), (.34, 0, 0), .11, "steel", "#e8c26a", 14)
        t.put(p, [(x, y, Z + 1.05)], R=rotz(0 if s > 0 else PI) @ roty(.08))
        t.box(x - .30 * s - .16, x - .30 * s + .16, y - .3, y + .3, Z, Z + .16, "rubber", "#3c6f8f", .02)
    # the lookout: frame with struts below, a floor with a round window of glass in a yellow ring
    n = parts["DeckM"]
    W = "#f3f5f6"
    cx, cy = -27.6, -17.0
    n.plate(rect(-31, -L.HB + .03, -22, -12), [circle(cx, cy, 1.9, 40)[::-1]], Z, 0, "teak", WHITE)
    n.plate(rect(-31, -L.HB + .03, -22, -12), [circle(cx, cy, 1.9, 40)[::-1]], 42.3, .01, "paint", W)
    n.wall(rect(-31, -L.HB + .03, -22, -12), 42.3, Z, "plate", W)
    n.wall(circle(cx, cy, 1.9, 40)[::-1], 42.3, Z, "paint", W)
    n.plate(circle(cx, cy, 2.12, 40), [circle(cx, cy, 1.9, 40)[::-1]], Z + .012, 0, "rubber", "#fbc41a")
    n.lathe([(1.86, 42.5), (1.80, 42.5), (1.80, 42.56), (1.86, 42.56)][::-1], "glow", rgb("#7fe3ff"), 40, (cx, cy, 0))
    parts["DeckGlass"].plate(circle(cx, cy, 1.9, 40), (), Z - .02, 0, "glass", "#cfeefa")
    for a in (-1, 0, 1):
        n.sweep([(-24.2, cy + a * 4.6, 37.8), (-30.6, cy + a * 4.6, 42.2)], rrect(-.14, .14, -.2, .2, .05, 2), "paint", W)
    n.boxes([[cx - .06, cx + .06, cy - 1.85, cy + 1.85, 42.6, 42.9], [cx - 1.85, cx + 1.85, cy - .06, cy + .06, 42.6, 42.9]], "steel", WHITE, .01)


DONE = {"deck", "sun", "lounge", "rail", "sidebar", "bar", "screen", "totem", "planter"}


def make(parts, origins):
    rng = np.random.default_rng(5)
    floors(parts)
    n, m, s = parts["DeckN"], parts["DeckM"], parts["DeckS"]
    for b in L.BASINS:
        k = b["kind"]
        t = n if b["y1"] < -40 else m if b["y1"] < 61 else s
        if b["name"] == "koepel":
            continue
        if k == "whirl":
            whirl(t, b)
        elif k == "paddle":
            pool(t, b, rng, "#f6dc7a", "#8fdcec", ladders=False, lights=True)
        else:
            pool(t, b, rng)
    sundecks(parts)
    rails(parts)
    loungers(parts)
    bars(parts)
    screens_of_water(parts)
    green(parts)
    way(parts)
    routes(parts)
