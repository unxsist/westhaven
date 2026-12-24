"""The container ship De Dikke Dolfijn after schipplan.py: Schip (hull, decks, holds, gear), SchipHuis (house, stairs, funnel, mast), SchipGlas, SchipBrug (inside the bridge),
SchipDeur (a sliding door). x east, y south, z above the sea; the bow points to -y."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import schipplan as S
from kade import streep, rond, dier, boogje, SUN, SEA, CREAM3, BLACKISH
loose("Schip", "SchipHuis", "SchipGlas", "SchipBrug")
DECK, HATCH, FORE, HX, UPZ, ROOF = S.DECK, S.HATCH, S.FORE, S.HX, S.UP, S.ROOF
RUG, BUIK, KIEL, DEKGROEN, WIT = "#2f77a8", "#e4edf1", "#8f3a2c", "#4d7d70", "#f4f5f2"


def romp(p):
    ys = np.r_[np.linspace(S.BOW, -80, 14), np.linspace(-78.6, S.BREAK - .3, 7), S.BREAK + .8, np.linspace(-67, -50, 9), np.arange(-44, 84, 8.0), np.linspace(84, S.STERN, 9)]
    low = [-6, -4.8, -3.0, -1.4, -.2, .55, .72, 1.55]
    rows, cols = [], []
    for y in ys:
        t = S.top(y)
        z = low + [1.55 + (t - 1.55) * k / 5 for k in range(1, 6)]
        rows.append(z)
    Z = np.array(rows)
    for s in (-1, 1):
        P = np.array([[(s * S.half(y, z), y, z) for z in r] for y, r in zip(ys, Z)])
        C = np.zeros((len(ys) - 1, Z.shape[1] - 1, 4), F)
        for j in range(Z.shape[1] - 1):
            C[:, j] = rgb(KIEL if j < 5 else "#ffffff" if j == 5 else BUIK if j == 6 else RUG)
        p.sheet(P, "lakroest", C, None, True, flip=s < 0)
        # inside of the bulwark and its rail
        k = [i for i in range(len(ys))]
        dk = [DECK if y > S.BREAK else FORE for y in ys]
        Q = np.array([[(s * max(.02, S.half(y, z) - .12), y, z) for z in (d, S.top(y))] for y, d in zip(ys, dk)])
        a = [i for i in k if ys[i] < S.BREAK]
        b = [i for i in k if ys[i] > S.BREAK]
        for part in (a, b):
            if s > 0 and part is b:
                for u in ([i for i in b if ys[i] <= S.GANG[0] + 1], [i for i in b if ys[i] >= S.GANG[1] - 1]):
                    p.sheet(Q[u], "lak", WIT, None, True, flip=s > 0)
            else:
                p.sheet(Q[part], "lak", WIT, None, True, flip=s > 0)
            line = np.array([(s * max(.02, S.half(ys[i], S.top(ys[i])) - .06), ys[i], S.top(ys[i])) for i in part])
            p.sweep(line, [(-.11, -.03), (.11, -.03), (.11, .05), (-.11, .05)], "lak", RUG, up=UP)
        for y in np.arange(-66, 96, 2.4):                                # stays of the bulwark
            if s > 0 and S.GANG[0] - .4 < y < S.GANG[1] + .4:
                continue
            x = S.half(y, DECK + .5) - .12
            p.boxes([[min(s * x, s * (x - .32)), max(s * x, s * (x - .32)), y - .015, y + .015, DECK, DECK + .72]], "lak", WIT, 0)
        for y in (-60, -34, -8, 34, 62, 92):                             # holes for the ropes, freeing ports
            x = S.half(y, DECK + .4)
            p.box(s * x - .03, s * x + .03, y - .55, y + .55, DECK + .08, DECK + .34, "rubber", BLACKISH, .01)
    # transom
    z = Z[-1]
    P = np.array([[(-S.half(S.STERN, q), S.STERN, q) for q in z], [(S.half(S.STERN, q), S.STERN, q) for q in z]])
    C = np.zeros((1, len(z) - 1, 4), F)
    for j in range(len(z) - 1):
        C[:, j] = rgb(KIEL if j < 5 else "#ffffff" if j == 5 else BUIK if j == 6 else RUG)
    p.sheet(P, "lakroest", C, None, False, flip=False, two=True)
    # the gap for the gangway: a light patch with stripes
    for k in range(6):
        y = S.GANG[0] + .1 + k * .45
        p.box(11.00, 11.06, y, y + .22, DECK - .16, DECK - .02, "laknieuw", SUN, 0)


def op_romp(p, outline, s, off, col, mat="laknieuw"):
    """A flat shape in the plane (y, z), laid on the skin of the hull."""
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    o = np.asarray(outline, float)
    t = np.array(tessellate_polygon([[Vector((a, b, 0)) for a, b in o]]))
    P = np.array([(s * (S.half(y, z) + off), y, z) for y, z in o])
    n = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]])
    t = t[np.linalg.norm(n, axis=1) > 1e-9]
    n = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]])
    bad = n[:, 0] * s < 0
    t[bad] = t[bad][:, ::-1]
    p.add(mat, P, t, None, None, col)


def ring(p, y, z, r0, r1, s, off, col, sy=1., n=28):
    a = np.linspace(0, 2 * PI, n + 1)
    m = 4
    P = np.array([[(0, y + sy * r * math.cos(q), z + r * math.sin(q)) for q in a] for r in np.linspace(max(r0, .001), r1, m)])
    P[..., 0] = np.array([[s * (S.half(v[1], v[2]) + off) for v in row] for row in P])
    p.sheet(P, "laknieuw", col, None, True, flip=s < 0)


def gezicht(p):
    """The bow is the head of a dolphin."""
    for s in (-1, 1):
        ring(p, -80.6, 4.15, 0, 1.05, s, .030, "#ffffff")
        ring(p, -80.9, 4.15, 0, .62, s, .042, "#1c2126")
        ring(p, -81.15, 4.42, 0, .20, s, .054, "#ffffff")
        a = np.linspace(PI * 1.06, PI * 1.62, 22)
        q = np.column_stack([-81.2 + 8.6 * np.cos(a), 4.1 + 2.55 * np.sin(a)])
        q = q[q[:, 0] > -90.2]
        d = unit(np.gradient(q, axis=0))
        n = np.column_stack([-d[:, 1], d[:, 0]]) * .13
        op_romp(p, np.r_[q + n, (q - n)[::-1]], s, .035, "#17324a")
        ring(p, -76.6, 2.55, 0, .55, s, .030, "#ff9fae", 1.25)
        V, T = lettering("DIKKE DOLFIJN", 1.5, .02, FONT, "CENTER", 1.05, 2)
        y = V[:, 0] - (V[:, 0].max() + V[:, 0].min()) / 2
        P = np.column_stack([V[:, 0] * 0, -57.0 + (y if s < 0 else -y) * (1 if True else 1), 2.35 + V[:, 1]])
        P[:, 0] = [s * (S.half(b, c) + .012 + d_) for b, c, d_ in zip(P[:, 1], P[:, 2], V[:, 2] - V[:, 2].min())]
        t = T.copy()
        n = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]])
        face = np.abs(n[:, 0]) > 1e-6
        t = t[face]
        n = n[face]
        t[n[:, 0] * s < 0] = t[n[:, 0] * s < 0][:, ::-1]
        p.add("laknieuw", P, t, None, None, WIT)


def dekken(p):
    ys = np.linspace(S.BREAK, S.STERN, 60)
    o = [(S.half(y, DECK) - .1, y) for y in ys] + [(-S.half(y, DECK) + .1, y) for y in ys[::-1]]
    holes = [rect(-HX, HX, a, b) for a, b in S.HOLDS]
    p.plate(o, holes, DECK, 0, "lak", DEKGROEN)
    ys = np.linspace(S.BOW, S.BREAK, 24)
    p.plate([(max(.03, S.half(y, FORE) - .1), y) for y in ys] + [(-max(.03, S.half(y, FORE) - .1), y) for y in ys[::-1]], (), FORE, 0, "lak", DEKGROEN)
    r = S.half(S.BREAK, FORE)
    p.box(-r + .1, r - .1, S.BREAK - .06, S.BREAK + .06, DECK, FORE - .001, "lak", WIT, 0)
    p.box(-r + .1, r - .1, S.BREAK - .09, S.BREAK + .09, FORE - .16, FORE + .01, "lak", RUG, .01)
    for x in (-3.4, 3.4):                                                # doors under the forecastle
        p.box(x - .5, x + .5, S.BREAK + .06, S.BREAK + .12, DECK + .25, DECK + 2.15, "lak", SUN, .04)
        p.cyl((x - .3, S.BREAK + .14, DECK + 1.2), (x + .3, S.BREAK + .14, DECK + 1.2), .02, "steel", ALU, 8)
    for q in (-1, 1):                                                    # stairs to the forecastle
        n = 15
        y0, y1 = S.HOLDS[0][0] + .9, S.BREAK - .1
        for k in range(n):
            y = y0 + (y1 - y0) * (k + .5) / n
            z = DECK + (FORE - DECK) * (k + 1) / n
            p.box(q * 9.7 - .82, q * 9.7 + .82, y - .21, y + .21, z - .04, z, "traanplaat", "#ffffff", 0)
        for e in (-.85, .85):
            x = q * 9.7 + e
            if abs(x) > 10.3:
                continue
            p.cyl((x, y0, DECK + 1.0), (x, y1, FORE + 1.0), .025, "lak", SUN, 8)
            for k in range(5):
                t = k / 4
                p.cyl((x, y0 + (y1 - y0) * t, DECK + (FORE - DECK) * t), (x, y0 + (y1 - y0) * t, DECK + (FORE - DECK) * t + 1.0), .022, "lak", SUN, 8)
            p.sweep([(x, y0, DECK - .02), (x, y1, FORE - .02)], [(-.03, -.12), (.03, -.12), (.03, .06), (-.03, .06)], "lak", WIT, up=UP)
    # hatches: a coaming and covers with ribs; on the open stretch a great target to put things on
    for a, b in ((S.HOLDS[0][1], S.HOLDS[1][0]), (S.HOLDS[1][1], 74)):
        p.box(-HX, HX, a, b, DECK - .02, HATCH - .14, "lak", "#5b6a72", .02)
        n = int(round((b - a) / 6.9))
        for k in range(n):
            y0, y1 = a + (b - a) * k / n, a + (b - a) * (k + 1) / n
            p.box(-HX - .06, HX + .06, y0 + .04, y1 - .04, HATCH - .16, HATCH, "lakroest", "#b4532f" if (k % 2) else "#a94c2b", .03)
            for x in (-HX + .5, HX - .5):
                p.box(x - .16, x + .16, y0 + .35, y0 + .55, HATCH, HATCH + .05, "steel", "#6d767c", .01)
                p.box(x - .16, x + .16, y1 - .55, y1 - .35, HATCH, HATCH + .05, "steel", "#6d767c", .01)
        for y in np.arange(a + 1, b, 2.3):
            for q in (-1, 1):
                p.box(q * HX - .03, q * (HX + .16), y - .03, y + .03, DECK, HATCH - .2, "lak", "#5b6a72", 0) if False else None
    c = np.array([0, 46.0])
    for r0, r1, col in ((5.6, 6.2, "#ffffff"), (3.2, 3.8, "#ffffff"), (.001, 1.3, SUN)):
        a = np.linspace(0, 2 * PI, 49)
        P = np.array([[(c[0] + r * math.cos(t), c[1] + r * math.sin(t), HATCH + .006) for t in a] for r in (r0, r1)])
        p.sheet(P, "laknieuw", col, None, False, flip=False)
    # holds: walls with frames, a floor, guides for the boxes, stairs
    for a, b in S.HOLDS:
        p.box(-HX, HX, a, b, S.FLOOR - .1, S.FLOOR, "lakroest", "#7d6a5c", 0)
        for q in (-1, 1):
            x = q * (HX - .14)
            p.box(min(x, q * (HX + .14)), max(x, q * (HX + .14)), a - .14, b + .14, S.FLOOR, HATCH - .02, "lakroest", "#8b9399", .0)
            for y in np.arange(a + 1.2, b, 2.3):
                p.box(min(x, x - q * .22), max(x, x - q * .22), y - .05, y + .05, S.FLOOR, HATCH - .2, "lakroest", "#79838a", 0)
        for y, q in ((a, 1), (b, -1)):
            p.box(-HX, HX, y - .14, y + .14, S.FLOOR, HATCH - .02, "lakroest", "#8b9399", 0)
            for k in range(-2, 5):                                       # guides
                x = (k - .5) * 2.55
                p.box(x - .05, x + .05, y + q * .14, y + q * .62, S.FLOOR, HATCH + .3, "lak", SUN, .01)
        p.box(-HX - .2, HX + .2, a - .2, a + .16, HATCH - .06, HATCH, "lak", SUN, .02)
        p.box(-HX - .2, HX + .2, b - .16, b + .2, HATCH - .06, HATCH, "lak", SUN, .02)
        for q in (-1, 1):
            p.box(q * HX - .18, q * HX + .18, a, b, HATCH - .06, HATCH, "lak", SUN, .02)
        L = trap(p, 0, S.FLOOR, HATCH, 1.2, (b - a - 2.6) / math.ceil((HATCH - S.FLOOR) / .185), at=(-7.65, a + 1.0, 0), yaw=PI / 2)
        p.box(-8.36, -7.03, b - 1.62, b - .1, HATCH - .12, HATCH, "traanplaat", "#ffffff", 0)
    for x, y, d in ((10.1, 13.6, -1), (-10.1, 13.6, 1), (10.1, 72.0, -1)):  # steps to the hatches
        for k in range(5):
            u = x + d * (k + .5) * .38
            p.box(u - .20, u + .20, y - .78, y + .78, DECK, DECK + (HATCH - DECK) * (k + 1) / 5, "traanplaat", SUN if k == 4 else "#ffffff", 0)
    # the gangway
    q = Part()
    ln = math.hypot(2.8, DECK - 3.09)
    q.box(-ln / 2, ln / 2, -.80, .80, -.06, 0, "traanplaat", "#ffffff", 0)
    for k in range(7):
        q.box(-ln / 2 + .2 + k * .4, -ln / 2 + .26 + k * .4, -.78, .78, 0, .03, "lak", SUN, 0)
    for e in (-.8, .8):
        reling(q, [(-ln / 2, e, 0), (ln / 2, e, 0)], .95, 1.3, "lak", SUN, kick=False)
    p.put(q, [((13.55 + 10.75) / 2, 9.0, (DECK + 3.09) / 2)], R=roty(math.atan2(DECK - 3.09, 2.8)))


def tuig(p):
    # forecastle: windlass, bollards, anchors, a mast with a lamp, a bell he sees shining
    for q in (-1, 1):
        c = Part().lathe([(.10, -.55), (.75, -.55), (.75, -.48), (.42, -.44), (.42, .44), (.75, .48), (.75, .55), (.10, .55)], "lak", "#3f6b8c", 24)
        p.put(c, [(q * 2.0, -78.5, FORE + .85)], R=roty(PI / 2))
        for k in range(7):
            a = np.linspace(0, 2 * PI, 19)[:-1]
            p.pipe(np.column_stack([a * 0 + q * 2.0 - .36 + k * .12, -78.5 + .47 * np.cos(a), FORE + .85 + .47 * np.sin(a)]), .055, "touw", "#ffffff", 7, True)
        p.box(q * 2.0 - .8, q * 2.0 - .68, -79.1, -77.9, FORE, FORE + .9, "lak", "#3f6b8c", .03)
        p.box(q * 2.0 + .68, q * 2.0 + .8, -79.1, -77.9, FORE, FORE + .9, "lak", "#3f6b8c", .03)
        # anchor in its pocket
        y, z = -86.6, 4.4
        x = S.half(y, z)
        g = Part()
        g.box(-.10, .10, -.12, .12, -1.0, .9, "steel", "#4a5359", .03)
        g.pipe([(0, -.95, -.35), (0, -.72, -.92), (0, 0, -1.12), (0, .72, -.92), (0, .95, -.35)], .13, "steel", "#4a5359", 10)
        for e in (-1, 1):
            g.sweep([(0, e * .95, -.62), (0, e * 1.0, -.02)], rrect(-.12, .12, -.24, .24, .05), "steel", "#4a5359", up=(1, 0, 0), scale=np.array([1, .25]))
        g.pipe([(0, .22 * math.cos(a), 1.08 + .22 * math.sin(a)) for a in np.linspace(0, 2 * PI, 15)[:-1]], .05, "steel", "#4a5359", 8, True)
        p.put(g, [(q * (x + .16), y, z)], R=roty(q * .30))
        for y in (-73.5, -84.0, -66.5 + 0, 91.0, 96.0):
            zz = FORE if y < S.BREAK else DECK
            x = S.half(y, zz) - 1.0
            p.box(q * x - .28, q * x + .28, y - .75, y + .75, zz, zz + .08, "lak", "#3a4147", .02)
            for e in (-.42, .42):
                p.lathe([(.16, .08), (.16, .55), (.21, .58), (.21, .64), (.001, .66)], "lak", "#3a4147", 16, (q * x, y + e, zz))
    p.lathe([(.22, 0), (.18, .2), (.09, 8.2)], "lak", WIT, 16, (0, -86, FORE))
    p.box(-.9, .9, -86.05, -85.95, FORE + 6.6, FORE + 6.7, "lak", WIT, .01)
    p.box(-.16, .16, -86.3, -86.1, FORE + 7.4, FORE + 7.7, "bordlicht", "#fff3d2", .03)
    p.lathe([(.001, .42), (.10, .40), (.14, .28), (.17, .08), (.24, 0), (.22, 0), (.15, .10), (.001, .30)], "goud", "#ffffff", 22, (0, -83.6, FORE + 1.1))
    p.pipe([(-.45, -83.6, FORE), (-.45, -83.6, FORE + 1.55), (0, -83.6, FORE + 1.68), (.45, -83.6, FORE + 1.55), (.45, -83.6, FORE)], .045, "lak", WIT, 8)
    # ropes to the quay: bow, stern, and two that hold it in the middle
    for y0, y1, z0 in ((-84.0, -101.6, FORE + .4), (-73.5, -50.4, FORE + .4), (91.0, 77.6, DECK + .4), (96.0, 103.2, DECK + .4)):
        x0 = S.half(y0, z0) - .9
        t = np.linspace(0, 1, 18)
        pts = np.column_stack([x0 + (14.6 - x0) * t, y0 + (y1 - y0) * t, z0 + (3.62 - z0) * t - 4 * .55 * t * (1 - t) + .55 * np.exp(-((t * abs(14.6 - x0) - .9) / .8) ** 2)])
        p.pipe(pts, .055, "touw", "#ffffff", 8)
    for y in np.arange(-46, 74, 12):                                     # vents and hydrants along the sides
        if 4 < y < 18:
            continue
        for q in (-1, 1):
            p.lathe([(.13, 0), (.13, .7)], "lak", WIT, 12, (q * 9.1, y + 2.0, DECK))
            p.put(Part().lathe([(.13, 0), (.15, .1), (.24, .28), (.22, .28), (.12, .1)], "lak", SUN, 14), [(q * 9.1, y + 2.0, DECK + .72)], R=roty(q * .9))
    for q, y in ((-1, 30), (1, 30), (-1, -30), (1, -30)):
        c = Part()
        a = np.linspace(0, 2 * PI, 25)
        for k in range(4):                                               # life buoys
            c.pipe([(0, .30 * math.cos(t), .30 * math.sin(t)) for t in np.linspace(k * PI / 2, k * PI / 2 + PI / 2, 8)], .075, "laknieuw", "#ff5a2a" if k % 2 else "#ffffff", 9)
        p.put(c, [(q * 10.62, y, DECK + .62)])


def huis():
    p = Part()
    y0, y1, w = S.HOUSE
    z4 = UPZ[4]
    p.box(-w, w, y0, y1, DECK, z4 - .1, "lak", WIT, .05)
    for k in range(5):
        z = UPZ[k]
        if k:
            p.box(-w - .05, w + .05, y0 - .05, y1 + .05, z - .16, z - .04, "lak", RUG, .02)
        if k == 4:
            continue
        for x in np.arange(-7.2, 7.3, 1.8):                              # windows in front and behind
            for y, o in ((y0, -1), (y1, 1)):
                if k == 0 and o < 0 and abs(x) < 1:
                    continue
                p.box(x - .42, x + .42, y + o * .0, y + o * .03, z + 1.0, z + 1.85, "lak", "#c9d2d6", .05)
                p.box(x - .34, x + .34, y + o * .03, y + o * .045, z + 1.08, z + 1.77, "raam" if False else ("glowpaint" if (int(x * 7) + k * 3) % 4 == 0 else "darkglass"), rgb("#ffd890", .8) if (int(x * 7) + k * 3) % 4 == 0 else "#9cc6d2", .03)
        for y in (78.4, 81.2, 86.2, 88.4):
            for q in (-1, 1):
                a = np.linspace(0, 2 * PI, 21)[:-1]
                p.pipe(np.column_stack([a * 0 + q * w, y + .30 * np.cos(a), z + 1.45 + .30 * np.sin(a)]), .04, "goud", "#ffffff", 7, True)
                p.put(Part().lathe([(.28, 0), (.001, .012)], "darkglass", "#9cc6d2", 18), [(q * w, y, z + 1.45)], R=roty(q * PI / 2))
    # doors on the main deck
    for q in (-1, 1):
        p.box(q * w, q * (w + .05), 86.9, 87.9, DECK + .15, DECK + 2.1, "lak", RUG, .03)
        p.put(Part().lathe([(.19, 0), (.001, .012)], "darkglass", "#9cc6d2", 18), [(q * (w + .05), 87.4, DECK + 1.6)], R=roty(q * PI / 2))
    p.box(-.55, .55, y0 - .06, y0, DECK + .15, DECK + 2.15, "lak", RUG, .03)
    # bridge deck with its wings
    p.box(-w, w, 78, y1, z4 - .12, z4, "lak", DEKGROEN, .02)
    p.box(-11.4, 11.4, 74.4, 78, z4 - .25, z4, "lak", DEKGROEN, .03)
    p.box(-11.4, -w, 78, 84, z4 - .25, z4, "lak", DEKGROEN, .03)
    p.box(-11.42, 11.42, 74.38, 74.5, z4 - .32, z4 + .02, "lak", RUG, .02)
    for q in (-1, 1):
        for x in (6.5, 10.6):
            p.sweep([(q * x, 74.8, z4 - .25), (q * (min(x, w) - .3), 76.1, z4 - 1.7)], rrect(-.09, .09, -.09, .09, .02), "lak", WIT, up=(1, 0, 0))
        # the wings end in a closed breastwork with a red and a green lamp
        p.box(q * 11.36, q * 11.44, 74.4, 78.0 if q > 0 else 84.0, z4, z4 + 1.05, "lak", WIT, .01)
        p.box(q * 11.44, q * 11.60, 75.6, 76.1, z4 + .55, z4 + .95, "bordlicht", "#35e06a" if q > 0 else "#ff3a2a", .03)
    p.box(-11.4, 11.4, 74.36, 74.44, z4, z4 + 1.05, "lak", WIT, .01)
    p.box(-11.4, 11.4, 74.33, 74.47, z4 + 1.03, z4 + 1.10, "teak", "#b98a5a", .02)
    q = Part()
    words(q, "DIKKE DOLFIJN", 0, 0, 0, .74, RUG, .03, "laknieuw", 0)
    p.put(q, [(0, 74.35, z4 + .52)], PI)
    reling(p, [(-w + .04, 84.0, z4), (-w + .04, 89.96, z4), (w - .04, 89.96, z4), (w - .04, 78.4, z4)], 1.05, 1.5, "lak", WIT)
    reling(p, [(-w, 84.0, z4), (-11.4, 84.0, z4)], 1.05, 1.4, "lak", WIT)
    # the zigzag
    for k in range(4):
        a, b = (78.2, 83.0) if k % 2 == 0 else (83.0, 78.2)
        n = math.ceil((UPZ[k + 1] - UPZ[k]) / .185)
        trap(p, 0, UPZ[k], UPZ[k + 1], S.SW * 2 - .08, abs(b - a) / n, rail=SUN, col=WIT, at=(S.LANES[k % 2], a, 0), yaw=PI / 2 if b > a else -PI / 2)
        if k < 3:
            c, d = (83.0, 84.7) if k % 2 == 0 else (76.5, 78.2)
            p.box(w, S.SOUT, c, d, UPZ[k + 1] - .10, UPZ[k + 1], "traanplaat", "#ffffff", .01)
            e = [(S.SOUT, c, UPZ[k + 1]), (S.SOUT, d, UPZ[k + 1]), (w, d, UPZ[k + 1])] if k % 2 == 0 else [(S.SOUT, d, UPZ[k + 1]), (S.SOUT, c, UPZ[k + 1]), (w, c, UPZ[k + 1])]
            reling(p, e, 1.05, 1.2, "lak", SUN)
            p.box(w - .02, S.SOUT, c + .1, c + .2, UPZ[k + 1] - .24, UPZ[k + 1] - .1, "lak", WIT, .01)
            p.cyl((S.SOUT - .1, (c + d) / 2, UPZ[k + 1] - .1), (w, (c + d) / 2, UPZ[k + 1] - 1.2), .05, "lak", WIT, 8)
    reling(p, [(sum(S.LANES) / 2, 78.0, z4), (11.4, 78.0, z4)], 1.05, 1.2, "lak", SUN)
    # the locker under the first flight and its landing: doors to the quay and to the stern, a lifebuoy on it
    mid, r, t = sum(S.LANES) / 2, S.SOUT - .04, UPZ[1] - .26
    p.box(mid + .02, r, 81.90, 83.05, DECK, DECK + 1.75, "lak", RUG, .04)
    p.box(w, r, 83.05, 84.65, DECK, t, "lak", RUG, .04)
    p.box(mid - .02, r + .04, 81.86, 83.05, DECK + 1.75, DECK + 1.81, "lak", WIT, .02)
    p.box(w, r + .03, 83.02, 84.68, t, t + .05, "lak", WIT, .02)
    for c, d, h in ((81.98, 82.98, 1.62), (83.12, 83.83, 1.95), (83.87, 84.58, 1.95)):       # doors to the quay
        p.box(r, r + .035, c, d, DECK + .12, DECK + h, "lak", WIT, .02)
        p.box(r + .035, r + .07, d - .16, d - .11, DECK + .85, DECK + 1.10, "goud", "#ffffff", .015)
    for c, d in ((w + .10, (w + r) / 2 - .02), ((w + r) / 2 + .02, r - .10)):               # and to the stern
        p.box(c, d, 84.65, 84.685, DECK + .12, DECK + 1.95, "lak", WIT, .02)
    a = np.linspace(0, 2 * PI, 25)[:-1]
    for i in range(8):                                                                     # red and white by turns
        q = a[i * 3:i * 3 + 4] if i < 7 else np.append(a[21:], 2 * PI)
        p.pipe(np.column_stack([q * 0 + r + .10, 83.85 + .30 * np.cos(q), DECK + 1.42 + .30 * np.sin(q)]), .065, "lak", "#e23b2e" if i % 2 else WIT, 8, False)
    # the bridge itself: frame, roof
    a, b, r = S.ROOM
    sill, lint = z4 + .95, z4 + 2.15
    for y, o in ((a, -1), (b, 1)):
        p.box(-r, r, y - .08, y + .08, z4, sill, "lak", WIT, .01)
        p.box(-r, r, y - .08, y + .08, lint, ROOF, "lak", WIT, .01)
        for x in np.linspace(-r, r, 11):
            p.box(x - .06, x + .06, y - .07, y + .07, sill, lint, "lak", WIT, .01)
    for q in (-1, 1):
        for c, d in ((a, S.DOOR[0]), (S.DOOR[1], b)):
            p.box(q * r - .08, q * r + .08, c, d, z4, sill, "lak", WIT, .01)
            p.box(q * r - .08, q * r + .08, c, d, lint, ROOF, "lak", WIT, .01)
            for y in np.linspace(c, d, max(2, int((d - c) / 1.5) + 1)):
                p.box(q * r - .07, q * r + .07, y - .06, y + .06, sill, lint, "lak", WIT, .01)
        p.box(q * r - .08, q * r + .08, *S.DOOR, lint, ROOF, "lak", WIT, .01)
    p.box(-r - .5, r + .5, a - .5, b + .5, ROOF, ROOF + .2, "lak", RUG, .05)
    p.box(-r + .05, r - .05, a + .05, b - .05, ROOF - .03, ROOF, "lak", WIT, 0)
    reling(p, [(-r - .3, a - .3, ROOF + .2), (r + .3, a - .3, ROOF + .2), (r + .3, b + .3, ROOF + .2), (-r - .3, b + .3, ROOF + .2)], .9, 1.8, "lak", WIT, kick=False, loop=True)
    # mast: a tripod with a radar arm, horns, lamps
    for x, y in ((0, 80.4), (-.9, 82.0), (.9, 82.0)):
        p.cyl((x, y, ROOF + .2), (0, 81.0, 24.6), .11, "lak", WIT, 12)
    p.box(-2.2, 2.2, 80.95, 81.05, 22.6, 22.72, "lak", WIT, .02)
    p.box(-.7, .7, 80.4, 81.6, 21.0, 21.1, "traanplaat", "#ffffff", .01)
    p.box(-1.5, 1.5, 80.35, 80.6, 21.35, 21.55, "lak", WIT, .05)
    p.cyl((0, 80.47, 21.1), (0, 80.47, 21.4), .10, "lak", "#3a4147", 12)
    for x in (-1.6, 1.6):
        g = Part().lathe([(.05, 0), (.06, .5), (.10, .75), (.20, .95), (.19, .95), (.08, .7)], "goud", "#ffffff", 18)
        p.put(g, [(x, 80.9, 22.95)], R=rotx(PI / 2))
        p.ball((x * 1.3, 81.0, 22.9), .12, "bordlicht", "#fff3d2", 12, 7)
    p.ball((0, 81.0, 24.8), .16, "knipper", "#ff3a2a", 12, 8)
    for x in (-3.4, 3.6):
        p.ball((x, 82.0, ROOF + 1.0), .62, "lak", WIT, 20, 10)
        p.cyl((x, 82.0, ROOF + .2), (x, 82.0, ROOF + .6), .16, "lak", WIT, 12)
    # funnel: a fat tail fin with a jumping dolphin on both sides
    o = rrect(-2.1, 2.1, 86.0, 89.4, .9, 7)
    P = np.array([[(x, y + (z - z4) * .12, z) for x, y in np.r_[o, o[:1]]] for z in (z4, 18.4, 18.4, 20.6, 20.6, 21.6)])
    for k, c in ((0, RUG), (2, SUN), (4, RUG)):
        p.sheet(P[k:k + 2], "lak", c, None, True, flip=True)
    p.plate([(x, y + (21.6 - z4) * .12) for x, y in o], (), 21.45, 0, "rubber", BLACKISH)
    for x in (-.8, .8):
        p.lathe([(.42, 0), (.42, 1.0), (.36, 1.0), (.36, .2)], "steel", "#5d666c", 20, (x, 88.4, 21.4))
    for q in (-1, 1):
        g = Part()
        body = kromme([(-1.35, -.35), (-.9, .28), (-.1, .62), (.55, .45), (1.05, -.05), (1.45, -.10), (1.30, -.32), (.95, -.38), (.45, .02), (-.2, .10), (-.8, -.22)])
        from kade import vlak
        vlak(g, body, 0, WIT)
        vlak(g, [(-.15, .55), (.20, 1.02), (.28, .52)], 0, WIT)
        vlak(g, [(-1.25, -.25), (-1.72, -.12), (-1.50, -.42), (-1.62, -.82), (-1.12, -.48)], 0, WIT)
        rond(g, .92, .10, .06, .06, .006, "#17324a")
        p.put(g, [(q * 2.115, 88.25, 19.45)], R=np.array([[0, q, 0], [-1.0 if q > 0 else 1.0, 0, 0], [0, 0, 1.0]]), scale=.95)
    # the lifeboat in its davits at the side of the sea
    g = Part()
    L = np.linspace(-1, 1, 13)
    sec = [(.0, -1.0), (.55, -.85), (.92, -.35), (1.0, .05), (.90, .50), (.55, .85), (.0, .95)]
    P = np.array([[(x * 1.25 * max(.06, 1 - abs(t) ** 3.2), t * 3.4, z * 1.15 * max(.25, 1 - abs(t) ** 4 * .8)) for x, z in sec + [(-x, z) for x, z in sec[-2:0:-1]] + [sec[0]]] for t in L])
    g.sheet(P, "laknieuw", "#ff6a1f", None, True, flip=False)
    g.box(-.55, .55, 1.2, 2.2, .85, 1.35, "laknieuw", "#ff6a1f", .10)
    for t in (-1.6, -.6, .4):
        for e in (-1, 1):
            g.box(e * 1.10, e * 1.24, t - .28, t + .28, .22, .48, "darkglass", "#9cc6d2", .02)
    p.put(g, [(-10.05, 80.6, UPZ[1] + 1.9)])
    for y in (78.2, 83.0):
        p.pipe([(-w, y, UPZ[1] + .1), (-w - .5, y, UPZ[1] + 3.4), (-w - 1.5, y, UPZ[1] + 3.9)], .11, "lak", WIT, 10)
        p.cyl((-w - 1.5, y, UPZ[1] + 3.9), (-w - 1.5, y, UPZ[1] + 2.8), .02, "steel", ALU, 6)
    # lamps under the bridge wings that light the deck
    for x in (-9.5, -4.5, 4.5, 9.5):
        p.box(x - .22, x + .22, 74.2, 74.36, z4 - .30, z4 - .02, "lak", "#3a4147", .02)
        p.box(x - .18, x + .18, 74.19, 74.20, z4 - .27, z4 - .05, "lamp", "#fff2d8", 0)
    return p


def kromme(pts):
    from kade import smooth
    return smooth(pts, 5)


def glas():
    p = Part()
    a, b, r = S.ROOM
    z0, z1 = UPZ[4] + .95, UPZ[4] + 2.15
    c, h = (z0 + z1) / 2, z1 - z0
    p.quad((0, a, c), (1, 0, 0), (0, 0, 1), 2 * r, h, "glass")
    p.quad((0, b, c), (1, 0, 0), (0, 0, 1), 2 * r, h, "glass")
    for q in (-1, 1):
        for u, v in ((a, S.DOOR[0]), (S.DOOR[1], b)):
            p.quad((q * r, (u + v) / 2, c), (0, 1, 0), (0, 0, 1), v - u, h, "glass")
    return p


def deur():
    """Slides along its own +y."""
    p = Part()
    w = S.DOOR[1] - S.DOOR[0]
    for z0, z1 in ((.02, .95), (2.0, 2.12)):
        p.box(-.03, .03, 0, w, z0, z1, "lak", RUG, .01)
    for y in (.06, w - .06):
        p.box(-.03, .03, y - .06, y + .06, .95, 2.0, "lak", RUG, .01)
    p.box(-.05, .05, w - .30, w - .24, .95, 1.4, "goud", "#ffffff", .02)
    return p


def binnen():
    p = Part()
    a, b, r = S.ROOM
    z = UPZ[4]
    p.box(-r + .08, r - .08, a + .08, b - .08, z, z + .012, "teak", "#c08a55", 0)
    for y in (a, b):
        o = 1 if y == a else -1
        p.box(-r + .08, r - .08, y + o * .08, y + o * .11, z + .012, z + .95, "wood", "#a4764a", 0)
    # the desk: a long slope with lamps, a round radar and screens; above it a brass bar
    p.box(-5.2, 5.2, a + .55, a + 1.25, z, z + .80, "wood", "#8a5c36", .02)
    p.boxes([[-5.2, 5.2, a + .45, a + 1.28, z + .84, z + .92]], "lak", "#2f3a42", .02, rotx(-.16))
    n = unit([0, .16, 1.0])
    at = lambda x, y, e: np.array([x, a + y, z + .92 - (y - .86) * .16 + e])
    R_ = rotx(-.16)
    d = Part().lathe([(.36, 0), (.36, .03), (.32, .035)], "goud", "#ffffff", 30)
    d.lathe([(.32, .02), (.001, .022)], "bordlicht", "#063a20", 30)
    for k in (.10, .20, .30):
        t = np.linspace(0, 2 * PI, 33)[:-1]
        d.pipe(np.column_stack([k * np.cos(t), k * np.sin(t), t * 0 + .024]), .004, "bordlicht", "#38c46a", 5, True)
    for x, y in ((.12, .08), (-.18, .12), (.05, -.20)):
        d.lathe([(.022, .024), (.001, .028)], "bordlicht", "#b8ffcf", 10, (x, y, 0))
    p.put(d, [at(-2.6, .86, .0)], R=R_)
    for x, c in ((2.4, "#0d4a78"), (3.6, "#0d4a78")):
        s = Part().box(-.5, .5, -.28, .28, 0, .02, "lak", "#14191d", .01)
        s.box(-.46, .46, -.24, .24, .02, .022, "bordlicht", c, 0)
        for k in range(3):
            q = np.column_stack([np.linspace(-.44, .44, 15), -.12 + .11 * k + .04 * np.sin(np.linspace(0, 7 + k, 15) + k), np.full(15, .026)])
            s.pipe(q, .006, "bordlicht", ("#7dffb0", "#ffd21e", "#ff9fae")[k], 5)
        p.put(s, [at(x, .86, .0)], R=R_)
    rng = np.random.default_rng(3)
    for k in range(26):
        x = -1.9 + (k % 13) * .13 - (.0 if k % 13 < 6 else -2.2)
        q = Part().lathe([(.026, 0), (.024, .018), (.001, .024)], "bordlicht", ("#ff5a3a", "#58ff9a", "#ffd21e", "#58c4ff")[rng.integers(4)], 10)
        p.put(q, [at(x, .74 + .22 * (k // 13), .0)], R=R_)
    # the great wheel on its post, and the handle of the horn on a cord from the ceiling
    c = np.array([0, a + 1.62, z + 1.12])
    p.box(-.16, .16, a + 1.28, a + 1.50, z, z + 1.1, "wood", "#8a5c36", .03)
    t = np.linspace(0, 2 * PI, 41)[:-1]
    p.pipe(np.column_stack([.46 * np.cos(t), t * 0 + c[1], c[2] + .46 * np.sin(t)]), .034, "wood", "#7a4a26", 10, True)
    p.pipe(np.column_stack([.40 * np.cos(t), t * 0 + c[1], c[2] + .40 * np.sin(t)]), .012, "goud", "#ffffff", 7, True)
    for k in range(8):
        g = k * PI / 4
        u = np.array([math.cos(g), 0, math.sin(g)])
        p.cyl(c + u * .06, c + u * .50, .018, "wood", "#7a4a26", 8)
        p.cyl(c + u * .49, c + u * .66, .026, "wood", "#7a4a26", 8, r2=.016)
    p.put(Part().lathe([(.10, -.05), (.12, 0), (.10, .05), (.001, .08)], "goud", "#ffffff", 18), [c], R=rotx(-PI / 2))
    p.cyl((.95, a + 1.35, ROOF - .03), (.95, a + 1.35, z + 1.75), .012, "touw", "#ffffff", 6)
    p.cyl((.85, a + 1.35, z + 1.75), (1.05, a + 1.35, z + 1.75), .028, "goud", "#ffffff", 10)
    for x in (-2.6, 2.6):                                                # chairs that turn
        p.lathe([(.28, 0), (.26, .03), (.05, .06), (.05, .46)], "steel", ALU, 18, (x, a + 2.35, z))
        p.box(x - .30, x + .30, a + 2.05, a + 2.62, z + .46, z + .60, "fabric", "#2f77a8", .05)
        p.box(x - .30, x + .30, a + 2.58, a + 2.72, z + .56, z + 1.30, "fabric", "#2f77a8", .05)
        for e in (-1, 1):
            p.box(x + e * .34 - .04, x + e * .34 + .04, a + 2.1, a + 2.6, z + .72, z + .78, "wood", "#7a4a26", .02)
    # the table with a chart: islands, a dotted line and a cross
    p.box(-6.9, -4.6, b - 1.3, b - .4, z + .74, z + .82, "wood", "#a4764a", .02)
    for x in (-6.75, -4.75):
        p.box(x - .05, x + .05, b - 1.2, b - .5, z, z + .74, "wood", "#8a5c36", .01)
    p.box(-6.7, -4.8, b - 1.2, b - .5, z + .82, z + .824, "paint", "#bfe0ea", 0)
    for x, y, rx, ry in ((-6.2, -.98, .22, .12), (-5.6, -.72, .30, .10), (-5.15, -1.02, .16, .12)):
        t = np.linspace(0, 2 * PI, 19)[:-1]
        flatten(p, np.column_stack([x + rx * np.cos(t) * (1 + .15 * np.sin(3 * t)), b + y + ry * np.sin(t)]), z + .827, "paint", "#e8d9a0")
        flatten(p, np.column_stack([x + .7 * rx * np.cos(t), b + y + .6 * ry * np.sin(t)]), z + .829, "paint", "#7fb069")
    for k in range(9):
        p.box(-6.0 + k * .095, -5.95 + k * .095, b - .95 + .012 * k, b - .935 + .012 * k, z + .824, z + .829, "paint", "#d8392b", 0)
    for g in (PI / 4, -PI / 4):
        p.boxes([[-5.15 - .07, -5.15 + .07, b - .86 - .012, b - .86 + .012, z + .826, z + .832]], "paint", "#d8392b", 0, rotz(g))
    p.lathe([(.045, 0), (.05, .09), (.044, .09), (.04, .01)], "gloss", "#ffffff", 16, (-4.72, b - .6, z + .82))
    # binoculars on a stand at the window, a kettle, a duck in a sailor's cap on the desk
    p.lathe([(.18, 0), (.16, .03), (.03, .06), (.03, 1.1)], "goud", "#ffffff", 18, (4.4, a + 1.62, z))
    for e in (-1, 1):
        p.put(Part().lathe([(.045, -.20), (.05, .0), (.075, .16), (.08, .26), (.001, .24)], "lak", "#1c2126", 16), [(4.4 + e * .075, a + 1.62, z + 1.2)], R=rotx(PI / 2 - .08))
    e = Part()
    e.ball((0, 0, .09), .10, "gloss", "#ffd21e", 16, 9)
    e.ball((0, -.05, .22), .065, "gloss", "#ffd21e", 14, 8)
    e.cyl((0, -.10, .215), (0, -.16, .205), .028, "gloss", "#ff8a1e", 8, r2=.018)
    e.lathe([(.055, .27), (.075, .285), (.075, .31), (.001, .32)], "gloss", "#ffffff", 14, (0, -.05, 0))
    p.put(e, [at(1.35, .80, .0)], PI)
    # flags of many places along the back wall
    for k in range(9):
        x = -3.6 + k * .9
        p.box(x - .30, x + .30, b - .14, b - .12, z + .35 + .0, z + .75, "fabric", ("#e4572e", "#ffd21e", "#2f7fd0", "#5b9a3c", "#ffffff", "#ff9fae")[k % 6], 0)
        p.box(x - .10, x + .10, b - .15, b - .14, z + .47, z + .63, "fabric", ("#ffffff", "#e4572e", "#ffd21e", "#ffffff", "#2f7fd0", "#17324a")[k % 6], 0)
    p.box(-1.0, 1.0, a + 4.2, a + 4.26, ROOF - .10, ROOF - .03, "lamp", "#ffe6bd", .01)
    return p


def schip():
    p = Part()
    romp(p)
    gezicht(p)
    dekken(p)
    tuig(p)
    return p


def bouw():
    return dict(Schip=schip, SchipHuis=huis, SchipGlas=glas, SchipBrug=binnen, SchipDeur=deur)


def foto(obs, out, put):
    for n in ("Schip", "SchipHuis", "SchipBrug"):
        put(n, 0, 0)
    to_blender(Part().box(13, 160, -200, 200, 2.6, 3.09, "stone", "#8f9190", 0), "grond", material)
    to_blender(Part().box(-300, 13, -300, 300, -.4, -.2, "stone", "#2f6f80", 0), "water", material)
    stage(0)
    beeld(out / "s1.png", (19, -112, 7.5), (3, -70, 5), 26)
    beeld(out / "s2.png", (44, 20, 14), (0, 40, 6), 18)
    beeld(out / "s3.png", (22, 58, 4.6), (4, 82, 12), 20)
    beeld(out / "s4.png", (.6, 80.6, 16.1), (0, 70, 15.0), 16)
    beeld(out / "s5.png", (9.7, 0, 5.2), (0, -30, 6), 18)
    beeld(out / "s7.png", (11.35, 88.2, 5.35), (9.9, 82.0, 4.6), 18)
    beeld(out / "s8.png", (11.5, 72.5, 5.7), (10.0, 82.0, 5.2), 18)
    beeld(out / "s6.png", (8.9, -48.6, 6.0), (-4, -60, 1.0), 18)


if __name__ == "__main__":
    go(bouw(), foto)
