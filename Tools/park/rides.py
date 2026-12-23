"""The other rides, the gate, the stalls and the square. The measures are those of Source/Eiland/IslandPark.h."""
from base import *

HR, HI, OUTN, ALLN = 5.9, 4.1, 10, 18
SWT, SWR, SWL = 11.6, 5.2, 6.6
TWR, TWH = 2.35, 41.0
PIV, ARM = 11.5, 8.6
RL, RW = 12.6, 8.0
A8 = np.arange(8) / 8 * 2 * PI


def cut(p, out, a, b, right, up, mat, col, hard=25.):
    """An outline (right, up) as a plate from a to b."""
    out = np.asarray(out, float)
    if area(out) < 0:
        out = out[::-1]
    a, b = np.asarray(a, float), np.asarray(b, float)
    if np.dot(np.cross(right, up), b - a) < 0:
        a, b = b, a
    p.sweep(np.array([a, b]), out, mat, col, True, False, True, frames=(np.tile(np.asarray(right, float), (2, 1)), np.tile(np.asarray(up, float), (2, 1))), hard=hard)


def smooth(pts, n):
    """Catmull-Rom through the points, evenly walked."""
    p = np.asarray(pts, float); p = np.concatenate([[2 * p[0] - p[1]], p, [2 * p[-1] - p[-2]]]); out = []
    for i in range(1, len(p) - 2):
        for t in np.arange(16) / 16:
            out.append(.5 * (2 * p[i] + (p[i + 1] - p[i - 1]) * t + (2 * p[i - 1] - 5 * p[i] + 4 * p[i + 1] - p[i + 2]) * t * t + (3 * p[i] - p[i - 1] - 3 * p[i + 1] + p[i + 2]) * t ** 3))
    out = np.array(out + [p[-2]]); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(out, axis=0), axis=1))]); u = np.linspace(0, s[-1], n)
    return np.stack([np.interp(u, s, out[:, k]) for k in range(3)], 1)


def tubepath(p, pts, r, mat, col, n=16, seg=12, scale=None, squash=1.):
    q = wave([tuple(x) for x in pts], n)
    a = np.arange(seg) / seg * 2 * PI
    sc = np.interp(np.linspace(0, 1, len(q)), np.linspace(0, 1, len(scale)), scale) if scale is not None else None
    p.sweep(q, np.stack([np.cos(a) * squash, np.sin(a)], 1) * r, mat, col, True, False, True, up=(0, 0, 1), hard=80, scale=sc)


def horse(coat, mane, saddle, trim):
    p = Part()
    # Rings of the body: x, half width, bottom, top. His hips are the origin.
    rg = np.array([(-.78, .03, -.36, -.22), (-.74, .15, -.52, -.08), (-.55, .235, -.62, -.0), (-.25, .225, -.60, -.05), (.0, .22, -.62, -.09), (.28, .225, -.62, -.04), (.50, .20, -.56, .02), (.66, .12, -.42, -.0), (.70, .03, -.30, -.12), (.705, .002, -.215, -.205)])
    b = np.arange(20) / 20 * 2 * PI
    p.sheet(np.array([[(x, w * math.cos(t), (lo + hi) / 2 + (hi - lo) / 2 * math.sin(t)) for t in b] for x, w, lo, hi in rg]), "gloss", coat, closed_v=True, flip=True)
    tubepath(p, [(.42, 0, -.22), (.62, 0, .08), (.74, 0, .38), (.80, 0, .56)], .20, "gloss", coat, 12, 14, [1.05, .8, .62, .5], .72)
    tubepath(p, [(.70, 0, .56), (.90, 0, .56), (1.08, 0, .42), (1.18, 0, .30)], .135, "gloss", coat, 12, 14, [.8, 1.05, .75, .62], .8)
    for s in (-1, 1):
        p.cyl((.74, s * .07, .64), (.70, s * .10, .82), .045, "gloss", coat, 8, .004)
        p.ball((.93, s * .098, .585), .027, "gloss", "#17130f", 8, 6)
        # Galloping legs with golden hooves.
        for q in ([(.50, s * .13, -.42), (.78, s * .13, -.52), (.98, s * .13, -.78), (.90, s * .13, -1.0)] if s > 0 else [(.48, s * .13, -.42), (.66, s * .13, -.66), (.86, s * .13, -.62), (1.06, s * .13, -.80)],
                  [(-.52, s * .14, -.40), (-.62, s * .14, -.66), (-.92, s * .14, -.78), (-1.14, s * .14, -1.02)] if s > 0 else [(-.50, s * .14, -.40), (-.40, s * .14, -.70), (-.66, s * .14, -.86), (-.84, s * .14, -1.08)]):
            tubepath(p, q, .095, "gloss", coat, 10, 10, [1.25, .8, .5, .48])
            e, d = np.array(q[-1]), unit(np.array(q[-1]) - np.array(q[-2]))
            p.cyl(e - d * .02, e + d * .09, .052, "gloss", GOLD, 10, .066)
    tubepath(p, [(-.74, 0, -.14), (-.98, 0, -.06), (-1.18, 0, -.28), (-1.36, 0, -.62)], .085, "gloss", mane, 12, 10, [.6, 1.2, 1.1, .15])
    for i in range(8):
        k = i / 7
        a = np.array([.46 + .34 * k, 0, .0 + .70 * k])
        tubepath(p, [a + [-.02, 0, .0], a + [-.14, .06, .03], a + [-.24, .10, -.10]], .052, "gloss", mane, 6, 8, [1, 1., .2])
    tubepath(p, [(.80, 0, .69), (.92, 0, .72), (1.0, 0, .62)], .04, "gloss", mane, 6, 8, [1, 1., .3])
    # Saddle, blanket, girth, bridle and a row of jewels.
    a = np.linspace(-.18, PI + .18, 15)
    for x0, x1, r, c, mt in ((-.34, .20, .015, trim, "fabric"), (-.24, .12, .035, saddle, "gloss")):
        rows = []
        for x in np.linspace(x0, x1, 7):
            i = np.array([np.interp(x, rg[:, 0], rg[:, j]) for j in (1, 2, 3)])
            up_ = .05 * ((x - (x0 + x1) / 2) / (x1 - x0) * 2) ** 2 if mt == "gloss" else 0
            rows.append([(x, (i[0] + r) * math.cos(t), (i[1] + i[2]) / 2 + ((i[2] - i[1]) / 2 + r) * math.sin(t) + up_ * max(0, math.sin(t))) for t in a])
        p.sheet(np.array(rows), mt, c, two=True)
    for x, z in ((.56, -.12), (.62, -.02), (.52, -.24)):
        for s in (-1, 1):
            p.ball((x, s * .155, z), .032, "glowpaint", rgb(trim if x != .56 else GOLD, .6), 8, 6)
    for s in (-1, 1):
        p.pipe(wave([(1.06, s * .085, .44), (.9, s * .115, .50), (.62, s * .13, .22), (.18, s * .10, .02)], 10), .012, "gloss", GOLD, 5)
        p.cyl((-.06, s * .245, -.10), (.02, s * .26, -.50), .012, "gloss", GOLD, 5)
        p.boxes([[-.04, .08, s * .26 - .035, s * .26 + .035, -.54, -.50]], "gloss", GOLD, .006)
    return p


def carousel():
    b = parts["CarouselBase"]
    b.lathe([(7.35, 0), (7.75, 0), (7.75, .17), (7.35, .17)], "stone", "#efe4cf", 72)
    b.lathe([(7.0, 0), (7.36, 0), (7.36, .34), (7.0, .34)], "gloss", RED, 72)
    bulbs(b, ring(7.38, .25, 60), .035)
    t = parts["CarouselTurn"]
    t.lathe([(1.9, .30), (7.0, .30), (7.05, .34), (7.05, .42), (1.9, .42)], "gloss", GOLD, 72)
    for i in range(24):          # boards, two woods in turn
        a0, a1 = i / 24 * 2 * PI, (i + 1) / 24 * 2 * PI
        a = np.linspace(a0, a1, 5)
        G = np.stack([np.stack([r * np.cos(a), r * np.sin(a), np.full(5, .425)], 1) for r in (1.95, 7.0)])
        t.sheet(G, "wood", ("#c58a52", "#e0b27c")[i % 2], flip=False)
    # The drum in the middle: mirrors, painted panels, golden pilasters; an organ front with pipes.
    t.lathe([(2.05, .42), (2.05, .95), (1.95, 1.05), (1.9, 1.1), (1.9, 4.3), (2.1, 4.5), (2.25, 4.75), (1.0, 4.75)], "gloss", CREAM, 16)
    for i in range(8):                   # eight painted panels, each in a golden bow
        a = (i + .5) / 8 * 2 * PI
        r_, o = np.array([-math.sin(a), math.cos(a), 0]), np.array([math.cos(a), math.sin(a), 0])
        picture(t, o * 1.915, -r_, 1.26, 1.22, 4.12, i, .55)
        s = np.linspace(-1, 1, 25)
        bow = [(q * .65, 4.14 - .55 * (1 - math.sqrt(max(0., 1 - q * q)))) for q in s]
        cut(t, [(-.65, 1.2), (.65, 1.2)] + bow[::-1], o * 1.70, o * 1.912, r_, (0, 0, 1), "gloss", CREAM)
        t.pipe(np.array([o * 1.93 + r_ * x + [0, 0, z] for x, z in [(-.65, 1.2)] + bow + [(.65, 1.2)]]), .045, "gloss", GOLD, 8)
        t.cyl(o * 1.93 - r_ * .69 + [0, 0, 1.2], o * 1.93 + r_ * .69 + [0, 0, 1.2], .055, "gloss", GOLD, 8)
    for i in range(16):
        a = (i + .5) / 16 * 2 * PI
        r_, o = np.array([-math.sin(a), math.cos(a), 0]), np.array([math.cos(a), math.sin(a), 0])
        cut(t, [(-.28, .50), (.28, .50), (.28, .88), (-.28, .88)], o * 2.0, o * 2.08, r_, (0, 0, 1), "gloss", PAINTS[(i + 2) % 6])
        a2 = i / 16 * 2 * PI
        o2 = np.array([math.cos(a2), math.sin(a2), 0])
        if i % 2:
            continue                     # there is a picture
        t.cyl(o2 * 1.96 + [0, 0, 1.05], o2 * 1.94 + [0, 0, 4.35], .055, "gloss", GOLD, 8)
        bulbs(t, [o2 * 2.0 + [0, 0, z] for z in np.arange(1.3, 4.3, .38)], .034)
    # The roof: striped cloth, sweeps with lamps underneath, and the boards along the edge.
    cone_roof(t, 7.50, 5.27, .5, 7.55, 24, (RED, CREAM), sag=.30, fold=.05)
    cone_roof(t, 7.4, 4.95, 1.2, 5.05, 24, ("#fff4dc", "#ffe3a8"), sag=0)
    for i in range(16):
        a = i / 16 * 2 * PI
        o = np.array([math.cos(a), math.sin(a), 0])
        t.cyl(o * 2.0 + [0, 0, 4.86], o * 7.4 + [0, 0, 4.86], .05, "gloss", GOLD, 8)
        bulbs(t, o * np.arange(2.5, 7.3, .42)[:, None] + [0, 0, 4.78], .042, (WARM, "#ffd0e0"))
        r_ = np.array([-math.sin(a + PI / 16), math.cos(a + PI / 16), 0])
        o3 = np.array([math.cos(a + PI / 16), math.sin(a + PI / 16), 0])
        w = 7.55 * math.tan(PI / 16)
        q = np.array([(-w, .15), (w, .15), (w, .75), (w * .62, .92), (w * .25, 1.16), (0, 1.22), (-w * .25, 1.16), (-w * .62, .92), (-w, .75)])
        cut(t, q + [0, 4.55], o3 * 7.50, o3 * 7.60, r_, (0, 0, 1), "gloss", (BLUE, RED, TEAL, "#8a3fb8")[i % 4])
        q2 = np.array([(-w * .72, .30), (w * .72, .30), (w * .72, .68), (w * .2, .98), (-w * .2, .98), (-w * .72, .68)])
        cut(t, q2 + [0, 4.55], o3 * 7.60, o3 * 7.63, r_, (0, 0, 1), "glowpaint", rgb(("#ffe9b8", "#ffd2e2")[i % 2], .35))
        for x, s in ((0, .30), (-w * .5, .15), (w * .5, .15)):
            star = [(x + math.sin(k * PI / 5) * s * (1 if k % 2 == 0 else .45), 5.13 + math.cos(k * PI / 5) * s * (1 if k % 2 == 0 else .45)) for k in range(10)]
            cut(t, star, o3 * 7.62, o3 * 7.665, r_, (0, 0, 1), "gloss", (RED, BLUE, "#8a3fb8", TEAL)[i % 4])
        c = o * 7.66 + [0, 0, 5.05]
        t.lathe([(1e-4, -.62), (.10, -.5), (.06, -.3), (.13, .1), (.10, .45), (.17, .62), (1e-4, .84)], "gloss", GOLD, 10, c, hard=50)
        bulbs(t, [o3 * 7.68 + r_ * x + [0, 0, 4.62] for x in np.linspace(-w * .9, w * .9, 8)], .05)
        bulbs(t, [o3 * 7.68 + r_ * x + [0, 0, 4.55 + np.interp(abs(x) / w, [0, .25, .62, 1], [1.12, 1.06, .82, .65])] for x in np.linspace(-w * .85, w * .85, 7)], .045, ("#ff9ec4", "#9fe6ff"))
    t.lathe([(.5, 7.45), (.75, 7.6), (.45, 7.8), (.3, 8.2), (.12, 8.4), (.1, 9.1), (1e-4, 9.12)], "gloss", GOLD, 16)
    cut(t, [(0, 8.6), (.95, 8.75), (.7, 8.92), (.95, 9.08), (0, 9.1)], (0, -.015, 0), (0, .015, 0), (1, 0, 0), (0, 0, 1), "fabric", RED)
    for i in range(ALLN):
        a = i * 2 * PI / OUTN if i < OUTN else (i - OUTN + .5) * 2 * PI / (ALLN - OUTN)
        r = HR if i < OUTN else HI
        o = np.array([math.cos(a), math.sin(a), 0]) * r + np.array([-math.sin(a), math.cos(a), 0]) * .27
        q = np.linspace(0, 16 * PI, 130)
        t.cyl(o + [0, 0, .42], o + [0, 0, 4.9], .028, "gloss", GOLD, 10)
        t.pipe(np.stack([o[0] + .03 * np.cos(q), o[1] + .03 * np.sin(q), .5 + q / (16 * PI) * 4.3], 1), .011, "gloss", "#fff3c4", 4)
    for k, c in (("HorseA", ("#f8f4ea", "#d9b26a", RED, GOLD)), ("HorseB", ("#5b3a27", "#1c1612", BLUE, CREAM)), ("HorseC", ("#f2c9d6", "#ffffff", "#8a3fb8", GOLD)), ("HorseD", ("#26282c", "#e9e4d8", GREEN, GOLD))):
        parts[k] = horse(*c)


def swings():
    b = parts["SwingMast"]
    b.lathe([(3.1, 0), (3.1, .34), (2.75, .46), (0, .46)], "gloss", BLUE, 40)
    bulbs(b, ring(3.12, .24, 30), .045)
    b.lathe([(2.2, .46), (2.0, .9), (1.35, 1.25), (1.05, 1.9), (.92, 2.4), (.80, SWT - .3), (0, SWT - .3)], "gloss", CREAM, 24, hard=30)
    for k in range(3):
        a = np.linspace(0, 3.2 * PI, 80)
        r = np.interp(a / (3.2 * PI), [0, 1], [.95, .82]) + .015
        b.pipe(np.stack([r * np.cos(a + k * 2 * PI / 3), r * np.sin(a + k * 2 * PI / 3), 2.4 + a / (3.2 * PI) * (SWT - 3.0)], 1), .075, "glowpaint", rgb((RED, GOLD, BLUE)[k], .5), 8)
    for i in range(12):
        a = i / 12 * 2 * PI
        o, r_ = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
        cut(b, [(-.38, 0), (.38, 0), (.26, .55), (0, .72), (-.26, .55)], o * 2.13 + [0, 0, .50], o * 2.02 + [0, 0, .50], r_, unit(np.array([-o[0] * .35, -o[1] * .35, 1])), "gloss", PAINTS[i % 6])
    t = parts["SwingCrown"]            # its origin is where the chains hang
    t.lathe([(.85, -1.1), (1.5, -.75), (2.6, -.45), (4.4, -.22), (5.3, -.05), (5.45, .10), (5.45, .85), (5.3, 1.0), (4.6, 1.02)], "gloss", CREAM, 48, hard=30)
    cone_roof(t, 5.35, 1.0, .5, 3.0, 24, (BLUE, CREAM), sag=.18, fold=.04)
    for i in range(16):
        a = (i + .5) / 16 * 2 * PI
        o, r_ = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
        w = 5.5 * math.tan(PI / 16)
        cut(t, [(-w, -.05), (w, -.05), (w, .85), (w * .5, 1.25), (0, 1.4), (-w * .5, 1.25), (-w, .85)], o * 5.42, o * 5.52, r_, (0, 0, 1), "gloss", (BLUE, "#ff7a1a", TEAL, RED)[i % 4])
        cut(t, [(-w * .7, .12), (w * .7, .12), (w * .7, .72), (0, 1.1), (-w * .7, .72)], o * 5.52, o * 5.545, r_, (0, 0, 1), "glowpaint", rgb(("#fff1c8", "#c8f0ff")[i % 2], .4))
        a2 = i / 16 * 2 * PI
        o2 = np.array([math.cos(a2), math.sin(a2), 0])
        bulbs(t, [o2 * 5.62 + [0, 0, z] for z in np.linspace(0, .95, 5)], .055)
        bulbs(t, [o2 * r + [0, 0, np.interp(r, [1.5, 2.6, 4.4, 5.3], [-.80, -.50, -.28, -.12])] for r in np.linspace(1.7, 5.2, 8)], .05, ("#9fe6ff", WARM))
        t.cyl(o2 * SWR + [0, 0, -.12], o2 * SWR + [0, 0, .05], .05, "steel", "#cfd5d9", 8)
    t.lathe([(.5, 2.95), (.7, 3.1), (.35, 3.35), (.55, 3.7), (.35, 4.05), (1e-4, 4.6)], "glowpaint", rgb(GOLD, .6), 16)
    for k, c in enumerate((RED, GOLD, GREEN, "#9a4bd0")):
        p = parts["SwingChair" + "ABCD"[k]]     # from the pivot down; he looks along +x
        z = -SWL
        for x in (-.24, .20):
            for s in (-1, 1):
                q = line((x * .3, s * .10, 0), (x, s * .27, z + .30 + (.35 if x < 0 else 0)), .16)
                d = unit(np.array([x * .7, s * .17, z + .5]))
                p.cyls(q - d * .07, q + d * .07, .011, "steel", "#aeb6bc", 5)
        p.sweep([(.26, 0, z - .02), (.12, 0, z - .05), (-.18, 0, z - .04), (-.27, 0, z + .10), (-.33, 0, z + .52)], rrect(-.27, .27, -.03, .03, .025, 3), "gloss", c, up=(0, 0, 1), hard=50)
        for s in (-1, 1):
            p.pipe(wave([(-.29, s * .28, z + .34), (0, s * .30, z + .30), (.24, s * .28, z + .24), (.24, s * .28, z - .02)], 10), .022, "gloss", CREAM, 7)
        p.cyl((.24, -.29, z + .22), (.24, .29, z + .22), .018, "steel", "#cfd5d9", 7)


def tower():
    b = parts["TowerMast"]
    H = TWH + 5.5
    b.lathe([(4.6, 0), (4.6, .22), (4.35, .32), (0, .32)], "stone", "#e9dfcb", 48)
    b.lathe([(3.0, .32), (3.0, .60), (2.7, .72), (0, .72)], "gloss", "#7a3fc4", 40)
    bulbs(b, ring(3.02, .50, 30), .05, ("#d9b8ff", WARM))
    leg = 1.02
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.cyl((sx * leg, sy * leg, .5), (sx * leg, sy * leg, H), .13, "gloss", CREAM, 14)
            bulbs(b, line((sx * (leg + .13), sy * (leg + .13), 2.), (sx * (leg + .13), sy * (leg + .13), H), .75), .06, ("#c58bff", "#7fd8ff", "#ff8fc0"))
    n = int((H - .8) / 1.9)
    for i in range(n):
        z0, z1 = .8 + i * 1.9, .8 + (i + 1) * 1.9
        c = "#8a4fd6" if (i // 2) % 2 else "#ffb52a"
        for s in (-1, 1):
            f = 1 if i % 2 else -1
            b.cyls([(-leg * f, s * leg, z0), (s * leg, -leg * f, z0)], [(leg * f, s * leg, z1), (s * leg, leg * f, z1)], .055, "gloss", c, 8)
            b.cyls([(-leg, s * leg, z1), (s * leg, -leg, z1)], [(leg, s * leg, z1), (s * leg, leg, z1)], .05, "gloss", c, 8)
    t = Part()
    t.lathe([(1.5, 0), (2.7, .5), (2.9, .75), (2.9, 1.5), (2.6, 1.65), (1.3, 1.7)], "gloss", "#7a3fc4", 32, hard=30)
    cone_roof(t, 2.95, 1.6, .25, 4.0, 16, ("#ffb52a", CREAM), sag=.1, mat="gloss")
    bulbs(t, np.concatenate([ring(2.95, .85, 26), ring(2.95, 1.4, 26)]), .075, (WARM, "#ff8fc0"))
    star = [(math.sin(k * PI / 5) * (1.5 if k % 2 == 0 else .62), math.cos(k * PI / 5) * (1.5 if k % 2 == 0 else .62)) for k in range(10)]
    for r_ in ((1, 0, 0), (0, 1, 0)):
        d = np.cross(r_, (0, 0, 1.))
        cut(t, [(x, z + 5.2) for x, z in star], d * -.10, d * .10, r_, (0, 0, 1), "glowpaint", rgb("#ffd93a", 1.))
    b.put(t, [(0, 0, H)])
    c = parts["TowerCar"]            # its origin on the ground when it stands below; hips at 1.05
    c.lathe([(1.55, .70), (1.95, .55), (2.05, .75), (2.0, 1.4), (1.85, 2.25), (1.6, 2.35), (1.55, 2.2), (1.55, .70)], "gloss", GOLD, 48, hard=30)
    c.lathe([(2.0, .40), (2.75, .42), (2.8, .50), (2.75, .58), (2.0, .60)], "gloss", "#7a3fc4", 48)
    bulbs(c, np.concatenate([ring(1.80, 2.36, 30), ring(2.80, .50, 36)]), .05, ("#ffe9b0", "#ff9ec4"))
    for i in range(12):
        a = PI / 4 + i / 12 * 2 * PI
        g = Part()
        g.sweep([(.42, 0, -.06), (.10, 0, -.07), (-.16, 0, -.05), (-.24, 0, .15), (-.28, 0, .80)], rrect(-.25, .25, -.04, .04, .03, 3), "fabric", (RED, BLUE)[i % 2], up=(0, 0, 1), hard=50)
        for s in (-1, 1):
            g.pipe(wave([(-.24, s * .17, .92), (-.02, s * .17, .86), (.20, s * .16, .55), (.24, s * .12, .20)], 12), .045, "rubber", "#2a2f35", 8)
        g.cyl((.24, -.14, .20), (.24, .14, .20), .04, "gloss", GOLD, 8)
        c.put(g, [(TWR * math.cos(a), TWR * math.sin(a), 1.05)], yaw=a)


def ship():
    f = parts["ShipFrame"]            # x is the way it swings; the ground under its middle
    for s in (-1, 1):
        for d in (-1, 1):
            f.cyl((d * 5.4, s * 3.0, 0), (d * .35, s * 2.35, PIV + .2), .30, "gloss", TEAL, 18, .22)
            bulbs(f, line((d * 5.4, s * 3.33, .6), (d * .35, s * 2.62, PIV), .62), .07, (WARM, "#9fffd8"))
            f.box(d * 5.4 - .8, d * 5.4 + .8, s * 3.0 - .8, s * 3.0 + .8, 0, .30, "concrete", "#cfcabd", .03)
        f.cyl((-2.9, s * 2.68, PIV * .52), (2.9, s * 2.68, PIV * .52), .16, "gloss", GOLD, 12)
        star = [(math.sin(k * PI / 8) * (1.15 if k % 2 == 0 else .72), math.cos(k * PI / 8) * (1.15 if k % 2 == 0 else .72) + PIV) for k in range(16)]
        cut(f, star, (0, s * 2.62, 0), (0, s * 2.80, 0), (1, 0, 0), (0, 0, 1), "glowpaint", rgb(GOLD, .8))
        f.cyl((0, s * 2.6, PIV), (0, s * 2.95, PIV), .42, "gloss", RED, 20)
    f.cyl((0, -2.6, PIV), (0, 2.6, PIV), .20, "steel", "#cfd5d9", 16)
    f.box(-3.2, 3.2, -1.3, 1.3, 0, .36, "gloss", BLUE, .05)
    h = parts["ShipHull"]            # hangs from its pivot
    xs = np.linspace(-6.3, 6.3, 29)
    keel = lambda x: -ARM - .62 + .050 * x * x + .0009 * x ** 4
    gun = lambda x: -ARM + .62 + .052 * x * x + .0008 * x ** 4
    wide = lambda x: 1.30 * math.sqrt(max(0., 1 - (abs(x) / 6.55) ** 3.2))
    rows, inner = [], []
    for x in xs:
        k, g, w = keel(x), gun(x), max(.06, wide(x))
        rows.append([(x, w * a, k + (g - k) * z) for a, z in ((.0, 0), (.42, .02), (.72, .14), (.92, .36), (1.02, .62), (1.06, .80), (1.06, .92), (1.0, 1.0))])
        inner.append([(x, w * a, k + (g - k) * z) for a, z in ((1.0, 1.0), (.94, .96), (.90, .60), (.70, .34), (0, .30))])
    rows, inner = np.array(rows), np.array(inner)
    cols = ["#7a4a24", "#8b562b", "#a0642f", "#8b562b", "#b8743a", RED, GOLD]
    for s in (1, -1):
        for k, c in enumerate(cols):
            h.sheet(rows[:, k:k + 2] * [1, s, 1], "gloss" if k > 4 else "wood", c, two=True)
        h.sheet(inner * [1, s, 1], "wood", "#c89258", two=True)
        h.pipe(np.array([r[-1] for r in rows]) * [1, s, 1] + [0, 0, .03], .075, "gloss", GOLD, 8)
        g = np.array([r[-3] for r in rows]) * [1, s, 1]
        bulbs(h, (g[1:-1] + [0, s * .05, 0]), .06, (WARM, "#ff9ec4"))
        for x in np.arange(-3.6, 3.7, 1.2):       # shields along the side
            m = Part()
            m.lathe([(.36, 0), (.30, .05), (.10, .09), (1e-4, .10)], "gloss", PAINTS[int(round((x + 3.6) / 1.2)) % 6], 20, hard=80)
            m.lathe([(.33, -.02), (.40, .0), (.40, .05), (.33, .06)], "gloss", GOLD, 20)
            zz = keel(x) + (gun(x) - keel(x)) * .62
            h.put(m, [(x, s * wide(x) * 1.04, zz)], R=np.stack([[1., 0, 0], [0, 0, -s * 1.], [0, s * 1., 0]], 1))
        for d in (-1, 1):
            h.cyl((d * 3.3, s * wide(3.3) * 1.0, gun(3.3)), (0, s * 1.75, 0), .075, "gloss", CREAM, 10)
            h.cyl((d * 1.2, s * wide(1.2) * 1.0, gun(1.2)), (0, s * 1.75, 0), .06, "gloss", CREAM, 10)
        h.lathe([(.30, -.10), (.30, .10)], "gloss", GOLD, 14, (0, s * 1.75, 0)) if False else None
        h.cyl((0, s * 1.62, 0), (0, s * 1.88, 0), .34, "gloss", GOLD, 18)
    for k in range(6):                        # benches
        x = -3.9 + k * 1.45
        z = -(ARM - .62 - abs(x) * .16)
        w = wide(x) * .92
        h.box(x - .22, x + .26, -w, w, z - .10, z - .02, "fabric", (RED, BLUE)[k % 2], .03)
        h.box(x - .30, x - .20, -w, w, z - .04, z + .52, "fabric", (RED, BLUE)[k % 2], .03)
        h.cyl((x + .46, -w, z + .22), (x + .46, w, z + .22), .03, "gloss", GOLD, 8)
    for d in (-1, 1):                         # a dragon's prow at the bow, a curl at the stern
        e = np.array([d * 6.25, 0, gun(6.25)])
        # One smooth neck: up from the hull, an S, and on into the head (or round into the curl).
        neck = [(-.30, -.75), (.12, -.15), (.36, .50), (.36, 1.10), (.42, 1.62), (.80, 2.02)] if d > 0 else [(-.30, -.75), (.12, -.15), (.40, .50), (.52, 1.20), (.42, 1.86), (.02, 2.28), (-.46, 2.24), (-.66, 1.84), (-.42, 1.50), (-.12, 1.66)]
        q = smooth([e + [d * a, 0, b] for a, b in neck], 40)
        t = np.linspace(0, 1, len(q))
        h.sweep(q, np.stack([np.cos(np.arange(14) / 14 * 2 * PI), np.sin(np.arange(14) / 14 * 2 * PI)], 1) * .25, "gloss", GOLD, True, False, True, up=(0, 1, 0), hard=80, scale=np.interp(t, [0, .3, .7, 1], [1.35, 1.05, .82, .88] if d > 0 else [1.35, 1.05, .70, .30]))
        for u in np.linspace(.16, .80 if d > 0 else .62, 7):       # red crest down the back
            k = int(u * (len(q) - 1)); f = q[min(k + 1, len(q) - 1)] - q[max(k - 1, 0)]; f = f / np.linalg.norm(f); back = np.array([-f[2], 0, f[0]]) * d
            h.cyl(q[k] + back * .16, q[k] + back * .52 + f * .10, .13, "gloss", RED, 8, .01)
        if d > 0:
            q = e + [.95, 0, 2.12]
            h.ball(q, .34, "gloss", GOLD, 16, 10)
            h.cyl(q + [.1, 0, -.02], q + [.72, 0, -.12], .22, "gloss", GOLD, 14, .15)
            for s in (-1, 1):
                h.ball(q + [.16, s * .20, .20], .09, "glowpaint", rgb("#ff5a3a", 1.), 10, 8)
                h.cyl(q + [-.1, s * .18, .24], q + [-.5, s * .3, .62], .09, "gloss", CREAM, 10, .01)


def bumpers():
    r = parts["Rink"]
    r.box(-RL - .5, RL + .5, -RW - .5, RW + .5, 0, .19, "concrete", "#6d7378", .02)
    for i in range(12):
        for j in range(8):
            r.box(-RL + i * 2.1 + .01, -RL + (i + 1) * 2.1 - .01, -RW + j * 2. + .01, -RW + (j + 1) * 2. - .01, .17, .20, "gloss", ("#dbe6f4", "#7fb0ec")[(i + j) % 2], 0)
    out = np.array(rrect(-RL - .28, RL + .28, -RW - .28, RW + .28, .5, 6))
    q = np.column_stack([out, np.full(len(out), .40)])
    r.sweep(q, rrect(-.14, .14, -.20, .20, .06, 3), "rubber", "#2d4fc0", loop=True, up=(0, 0, 1))
    r.sweep(q + [0, 0, .24], rrect(-.17, .17, -.045, .045, .03, 3), "gloss", RED, loop=True, up=(0, 0, 1))
    posts = [(x, y) for x in (-RL - .62, -4.4, 4.4, RL + .62) for y in (-RW - .62, RW + .62)]
    for x, y in posts:
        c = Part()
        c.lathe([(.36, 0), (.36, .5), (.24, .62), (.17, .8), (.17, 4.5), (.30, 4.75), (.34, 4.9), (0, 4.9)], "gloss", CREAM, 20)
        a = np.linspace(0, 5 * PI, 60)
        c.pipe(np.stack([.18 * np.cos(a), .18 * np.sin(a), .85 + a / (5 * PI) * 3.5], 1), .035, "glowpaint", rgb(PINK, .7), 6)
        r.put(c, [(x, y, 0)])
    Z = 4.9
    X_, Y_ = RL + 1.1, RW + 1.1
    r.box(-X_, X_, -Y_, Y_, Z + .55, Z + .75, "gloss", "#f5efe0", .03)
    # On top of it, for whoever looks down from the wheel or from De Draak: rays, and a star.
    rim = lambda a: np.array([math.cos(a), math.sin(a)]) * min((X_ - .5) / max(1e-6, abs(math.cos(a))), (Y_ - .5) / max(1e-6, abs(math.sin(a))))
    corners = [math.atan2(sy * (Y_ - .5), sx * (X_ - .5)) % (2 * PI) for sx in (-1, 1) for sy in (-1, 1)]
    for i in range(28):
        if i % 2:
            continue
        a0, a1 = i / 28 * 2 * PI, (i + 1) / 28 * 2 * PI
        r.plate(np.array([(0, 0), rim(a0)] + [rim(q) for q in corners if a0 < q < a1] + [rim(a1)]), (), Z + .765, 0, "gloss", (PINK, "#8a5cf0", "#4fc3ff")[i // 2 % 3], under=False)
    for rad, col, up_ in ((5.2, "#6b2fb8", .775), (4.7, "#ffd93a", .785)):
        r.plate(np.array([(math.sin(k * PI / 5) * (rad if k % 2 == 0 else rad * .46), math.cos(k * PI / 5) * (rad if k % 2 == 0 else rad * .46)) for k in range(9, -1, -1)]), (), Z + up_, 0, "gloss", col, under=False)
    # Under the roof the wire mesh the poles run along, and rows of lamps.
    for i in range(25):
        r.cyl((-RL + i * 1.05, -RW, Z - .02), (-RL + i * 1.05, RW, Z - .02), .012, "steel", "#aeb6bc", 4, caps=False)
    for j in range(16):
        r.cyl((-RL, -RW + (j + .5), Z - .02), (RL, -RW + (j + .5), Z - .02), .012, "steel", "#aeb6bc", 4, caps=False)
    for i, x in enumerate(np.linspace(-RL + .8, RL - .8, 9)):
        r.box(x - .12, x + .12, -Y_ + .2, Y_ - .2, Z + .28, Z + .55, "gloss", (PINK, "#4fc3ff", GOLD)[i % 3], .03)
        bulbs(r, line((x, -Y_ + .4, Z + .24), (x, Y_ - .4, Z + .24), .55), .06, (WARM, "#ff9ec4", "#8fe8ff"))
    # The boards round the roof, waves with bulbs, and the name on both long sides and in front.
    n = 0
    for a, b in (((-X_, -Y_), (X_, -Y_)), ((X_, -Y_), (X_, Y_)), ((X_, Y_), (-X_, Y_)), ((-X_, Y_), (-X_, -Y_))):
        a, b = np.array([*a, 0.]), np.array([*b, 0.])
        L = np.linalg.norm(b - a)
        d = (b - a) / L
        o = np.array([d[1], -d[0], 0])
        m = int(round(L / 2.4))
        for i in range(m):
            c = a + d * (i + .5) * L / m
            w = L / m / 2
            u = np.linspace(-1, 1, 9)
            top = np.stack([u * w, .95 + .50 * np.cos(u * PI / 2)], 1)[::-1]
            cut(r, np.concatenate([[(-w, .05), (w, .05)], top]), c + [0, 0, Z], c + o * .10 + [0, 0, Z], d, (0, 0, 1), "gloss", ("#1d2f8f", "#5a2aa8", "#b02a8f")[n % 3])
            bulbs(r, [c + o * .13 + d * x + [0, 0, Z + .87 + .50 * math.cos(x / w * PI / 2)] for x in np.linspace(-w * .9, w * .9, 8)], .055, (WARM, "#8fe8ff"))
            n += 1
        bulbs(r, line(a + o * .13 + [0, 0, Z + .16], b + o * .13 + [0, 0, Z + .16], .42), .05, ("#ff9ec4", WARM))
        if L > 20 or a[0] < 0 and b[0] < 0:
            word(r, "BOTSAUTO'S", (a + b) / 2 + o * .16 + [0, 0, Z + .38], -d, 1.05 if L > 20 else .95, "#ffe14d", .10, "#ff2f8f", font=FAST)
    for k, c in enumerate((RED, BLUE, GOLD, GREEN, "#b14be0")):
        parts["Bumper" + "ABCDE"[k]] = bumper(c, (GOLD, CREAM, RED, CREAM, GOLD)[k])


def bumper(col, trim):
    p = Part()
    a = np.arange(40) / 40 * 2 * PI
    egg = lambda s: np.stack([np.cos(a) * .97 * s + .0, np.sin(a) * .86 * s], 1)
    e = np.column_stack([egg(1.0) * .92, np.full(40, .24)])
    p.sweep(e, rrect(-.10, .10, -.115, .115, .07, 4), "rubber", "#1d2024", loop=True, up=(0, 0, 1), hard=80)
    p.sweep(e, [(.09, -.02), (.112, -.02), (.112, .02), (.09, .02)], "gloss", trim, loop=True, up=(0, 0, 1))
    # The tub: rises to the back; the inside is dark.
    rows = []
    for s, z0, back in ((.82, .10, 0), (.86, .30, .02), (.86, .42, .10), (.80, .50, .20), (.74, .50, .22), (.70, .40, .16), (.66, .20, 0)):
        q = egg(s)
        k = np.clip((-q[:, 0]) / .8, 0, 1) ** 1.5
        rows.append(np.column_stack([q, z0 + back + k * back * 1.35]))
    rows = np.array(rows)
    for k, c in enumerate((col, col, col, trim, DARK, DARK)):
        p.sheet(rows[k:k + 2], "gloss" if k < 4 else "rubber", c, closed_v=True, two=True)
    # A nose with a stripe and two lamps, tail lamps, a seat, a wheel, the pole with its brush.
    hood = np.array([[(x, y * w, .50 + h_ * (1 - (y / 1.) ** 2)) for y in np.linspace(-1, 1, 11)] for x, w, h_ in ((.20, .60, .17), (.42, .58, .16), (.62, .46, .09), (.76, .26, .0))])
    p.sheet(hood, "gloss", col, two=True)
    p.sheet(hood[:, 4:7] + [0, 0, .008], "gloss", trim, two=True)
    for s in (-1, 1):
        p.lathe([(1e-4, .05), (.07, .045), (.085, 0), (.085, -.06)], "glowpaint", rgb("#fff6d0", 1.), 14, (0, 0, 0)) if False else None
        p.ball((.80, s * .34, .47), .085, "glowpaint", rgb("#fff6d0", 1.), 14, 10)
        p.ball((-.80, s * .30, .62), .06, "glowpaint", rgb("#ff3a2a", 1.), 12, 8)
    p.sweep([(.12, 0, .36), (-.16, 0, .34), (-.42, 0, .36), (-.52, 0, .52), (-.62, 0, .98)], rrect(-.42, .42, -.06, .06, .05, 3), "fabric", trim, up=(0, 0, 1), hard=50)
    p.cyl((.44, 0, .50), (.24, 0, .74), .022, "steel", "#cfd5d9", 8)
    w = np.arange(20) / 20 * 2 * PI
    d = unit(np.array([-.20, 0, .24]))
    u = unit(np.array([.24, 0, .20]))
    c = np.array([.235, 0, .745])
    p.pipe(c + np.cos(w)[:, None] * np.array([0, 1., 0]) * .155 + np.sin(w)[:, None] * u * .155, .018, "rubber", "#17191c", 8, loop=True)
    p.cyls([c, c, c], [c + [0, .15, 0], c - [0, .15, 0], c - u * .15], .010, "steel", "#cfd5d9", 6)
    p.cyl((-.74, 0, .55), (-.80, 0, 4.62), .022, "steel", "#cfd5d9", 8)
    p.sweep(wave([(-.80, 0, 4.60), (-.86, 0, 4.72), (-.98, 0, 4.70)], 6), rrect(-.05, .05, -.012, .012, .004, 1), "steel", "#e3a23a", up=(0, 0, 1))
    return p


def wheel():
    REACH, HUB, NC = 21., 25.5, 12
    f = parts["WheelFrame"]           # the ground under the hub; the wheel turns in the plane of x
    for s in (-1, 1):
        for d in (-1, 1):
            a, b = np.array([d * 11.5, s * 4.2, 0]), np.array([d * .5, s * 3.1, HUB])
            f.cyl(a, b, .52, "gloss", CREAM, 22, .36)
            bulbs(f, line(a + [0, s * .55, 1.], b + [0, s * .42, 0], .8), .10, (WARM, "#ff9ec4"))
        for z in (8.5, 16.5):
            k = 1 - z / HUB
            f.cyl((-(.5 + 11 * k), s * (3.1 + 1.1 * k), z), ((.5 + 11 * k), s * (3.1 + 1.1 * k), z), .20, "gloss", CREAM, 14)
        f.box(-13, 13, s * 4.2 - 1.2, s * 4.2 + 1.2, 0, .7, "gloss", "#2a4f9e", .06)
        for i in range(13):
            f.box(-12.6 + i * 2.1 - .75, -12.6 + i * 2.1 + .75, s * 5.41 - .02, s * 5.41 + .02, .14, .56, "glowpaint", rgb(PAINTS[i % 6], .35), .01)
        star = [(math.sin(k * PI / 12) * (2.4 if k % 2 == 0 else 1.6), math.cos(k * PI / 12) * (2.4 if k % 2 == 0 else 1.6) + HUB) for k in range(24)]
        cut(f, star, (0, s * 3.45, 0), (0, s * 3.62, 0), (1, 0, 0), (0, 0, 1), "glowpaint", rgb(GOLD, .8))
        cut(f, [(x * .5, (z - HUB) * .5 + HUB) for x, z in star], (0, s * 3.62, 0), (0, s * 3.74, 0), (1, 0, 0), (0, 0, 1), "glowpaint", rgb(RED, .8))
    f.cyl((0, -3.5, HUB), (0, 3.5, HUB), .62, "steel", "#cfd5d9", 24)
    # Steps and a deck to get on.
    f.box(-3.2, 3.2, -4.0, 4.0, 0, .30, "wood", "#c08a52", .03)
    for i in range(6):
        f.box(-1.7, 1.7, -8.0 + i * .42, -1.62 if i == 5 else -8.0 + (i + 1) * .42 + .03, 0, .25 * (i + 1), "wood", ("#c08a52", "#b27c46")[i % 2], .02)
    for x in (-1.75, 1.75):
        f.pipe(wave([(x, -8.0, 0), (x, -8.0, 1.05), (x, -5.75, 2.45), (x, -1.75, 2.45), (x, -1.75, 1.5)], 3), .045, "gloss", RED, 10)
        for y, z in ((-6.9, 1.7), (-5.75, 2.45), (-3.8, 2.45)):
            f.cyl((x, y, 0), (x, y, z), .035, "gloss", CREAM, 8)
    r = parts["WheelRim"]             # turns about its middle
    m = NC * 4
    q = np.arange(m + 1) / m * 2 * PI
    for s in (-1, 1):
        y = s * 1.75
        for rr, th, c in ((REACH, .15, "#ffffff"), (REACH - 1.7, .11, "#ffffff")):
            r.pipe(np.stack([rr * np.cos(q[:-1]), np.full(m, y), rr * np.sin(q[:-1])], 1), th, "gloss", c, 10, loop=True)
        k = np.arange(m)
        aa, bb = q[k], q[k] + PI / m
        lo = np.stack([(REACH - 1.7) * np.cos(aa), np.full(m, y), (REACH - 1.7) * np.sin(aa)], 1)
        hi = np.stack([REACH * np.cos(bb), np.full(m, y), REACH * np.sin(bb)], 1)
        r.cyls(lo, hi, .055, "gloss", "#ff5c93", 7)
        r.cyls(hi, np.roll(lo, -1, 0), .055, "gloss", "#ff5c93", 7)
        for i in range(NC):
            for e in (-.045, .045):
                a = i / NC * 2 * PI
                o = lambda R_, t: np.array([R_ * math.cos(t), y, R_ * math.sin(t)])
                r.cyl(o(1.3, a + e * 9), o(REACH - 1.7, a + e), .075, "gloss", "#ffffff", 9)
            a = i / NC * 2 * PI
            bulbs(r, [[R_ * math.cos(a), y + s * .14, R_ * math.sin(a)] for R_ in np.arange(2.5, REACH - 1.8, .85)], .11, (PINK, "#ffd93a", "#4fd8ff", "#7dff9a"))
        bulbs(r, np.stack([(REACH + .05) * np.cos(np.arange(120) / 120 * 2 * PI), np.full(120, y + s * .17), (REACH + .05) * np.sin(np.arange(120) / 120 * 2 * PI)], 1), .13, (WARM, "#ff8fb4", "#8fe8ff"))
        bulbs(r, np.stack([(REACH - 1.7) * np.cos(np.arange(72) / 72 * 2 * PI), np.full(72, y + s * .14), (REACH - 1.7) * np.sin(np.arange(72) / 72 * 2 * PI)], 1), .10, ("#ffffff", "#ffd93a"))
        r.cyl((0, y - .25, 0), (0, y + .25, 0), 1.55, "gloss", RED, 32)
        r.cyl((0, y + s * .25, 0), (0, y + s * .32, 0), 1.1, "gloss", GOLD, 32)
    for i in range(NC):
        a = i / NC * 2 * PI
        r.cyl((REACH * math.cos(a), -1.75, REACH * math.sin(a)), (REACH * math.cos(a), 1.75, REACH * math.sin(a)), .10, "steel", "#cfd5d9", 12)
    for i, c in enumerate(PAINTS):
        p = parts["Cabin" + "ABCDEF"[i]]         # hangs from the pivot at its origin
        p.lathe([(.0, -2.98), (.75, -2.96), (1.22, -2.75), (1.36, -2.40), (1.36, -2.05), (1.30, -2.0), (1.24, -2.05), (1.20, -2.55), (0, -2.62)], "gloss", c, 32, hard=30)
        p.lathe([(1.35, -2.36), (1.40, -2.32), (1.40, -2.20), (1.35, -2.16)], "gloss", CREAM, 32)
        bulbs(p, ring(1.41, -2.05, 16), .05)
        p.lathe([(.80, -2.55), (1.18, -2.55), (1.18, -2.22), (.80, -2.18)], "fabric", "#2a4f9e", 32, turn=(-PI / 2 + .55, PI / 2 - .55)); p.lathe([(.80, -2.55), (1.18, -2.55), (1.18, -2.22), (.80, -2.18)], "fabric", "#2a4f9e", 32, turn=(PI / 2 + .55, 1.5 * PI - .55))
        for k in range(4):
            t_ = PI / 4 + k * PI / 2
            p.cyl((1.28 * math.cos(t_), 1.28 * math.sin(t_), -2.05), (1.28 * math.cos(t_), 1.28 * math.sin(t_), -.78), .035, "gloss", CREAM, 8)
        cone_roof(p, 1.72, -.80, .12, -.12, 12, (c, CREAM), sag=.06, fold=.03, rows=5)
        valance(p, 1.72, -.80, 12, (CREAM, c), .20)
        p.cyl((0, -.2, 0), (0, .2, 0), .13, "gloss", GOLD, 12)
        p.cyl((0, 0, -.14), (0, 0, .1), .08, "gloss", GOLD, 10)


def gate():
    p = parts["Gate"]                # stands across the way in; he comes from -y
    for s in (-1, 1):
        t = Part()
        t.lathe([(1.75, 0), (1.75, .35), (1.55, .5), (1.5, 5.6), (1.75, 5.9), (1.95, 6.0), (1.95, 6.35), (0, 6.35)], "gloss", CREAM, 8, hard=20)
        for i in range(8):
            a = (i + .5) / 8 * 2 * PI
            o, r_ = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
            q = [(-.42, .9), (.42, .9), (.42, 4.4), (.25, 4.9), (0, 5.1), (-.25, 4.9), (-.42, 4.4)]
            cut(t, q, o * 1.36, o * 1.445, r_, (0, 0, 1), "gloss", (RED, BLUE, TEAL, "#8a3fb8")[i % 4])
            for d in (.32,):
                star = [(math.sin(k * PI / 5) * (d if k % 2 == 0 else d * .42), 3.6 + math.cos(k * PI / 5) * (d if k % 2 == 0 else d * .42)) for k in range(10)]
                cut(t, star, o * 1.445, o * 1.475, r_, (0, 0, 1), "glowpaint", rgb(GOLD, .8))
            a2 = i / 8 * 2 * PI
            bulbs(t, [np.array([math.cos(a2), math.sin(a2), 0]) * 1.56 + [0, 0, z] for z in np.arange(.9, 5.6, .42)], .06, (WARM, "#ff9ec4"))
        cone_roof(t, 2.15, 6.3, .16, 10.2, 16, (RED, CREAM), sag=.55, fold=.05)
        valance(t, 2.15, 6.34, 16, (GOLD, BLUE), .42)
        bulbs(t, ring(2.18, 6.36, 22), .07)
        t.lathe([(.16, 10.1), (.32, 10.3), (.16, 10.55), (.05, 10.7), (.04, 12.4), (1e-4, 12.42)], "gloss", GOLD, 14)
        G = np.array([[(x, .10 * math.sin(x * 3.2) * x / 1.9, z - .12 * x) for z in (11.35, 12.3)] for x in np.linspace(0.04, 1.9, 9)])
        t.sheet(G, "fabric", BLUE if s > 0 else RED, two=True)
        p.put(t, [(s * 6.6, 0, 0)])
        # A low wing with a ticket window beside each tower.
        x0, x1 = sorted((s * 8.1, s * 12.6))
        p.box(x0, x1, -.9, .9, 0, 3.0, "gloss", (TEAL, BLUE)[s > 0], .05)
        p.box(x0 - .15, x1 + .15, -1.2, 1.2, 3.0, 3.18, "gloss", GOLD, .04)
        m = (x0 + x1) / 2
        p.box(m - .95, m + .95, -.96, -.88, 1.05, 2.35, "darkglass", "#1a2430", .02)
        p.box(m - 1.1, m + 1.1, -1.25, -.88, .92, 1.05, "gloss", CREAM, .03)
        for i in range(8):
            a, b_ = m - 1.3 + i * .325, m - 1.3 + (i + 1) * .325
            p.sheet(np.array([[(a, -.92, 2.85), (b_, -.92, 2.85)], [(a, -1.75, 2.45), (b_, -1.75, 2.45)], [(a, -1.77, 2.25), (b_, -1.77, 2.25)]]), "fabric", (RED, CREAM)[i % 2], two=True)
        bulbs(p, line((x0, -1.22, 3.1), (x1, -1.22, 3.1), .35), .055)
        # Its back looks at the avenue: stripes, and a little dragon that looks out of a round window.
        for i in range(8):
            if i % 2 == 0:
                p.box(x0 + .02 + i * .5575, x0 + .02 + (i + 1) * .5575, .88, .93, .16, 2.94, "gloss", ("#ffd24a", "#ff8fb4")[s > 0], .015)
        p.box(x0 - .02, x1 + .02, .88, .97, .0, .20, "gloss", CREAM, .02)
        bulbs(p, line((x0, 1.22, 3.1), (x1, 1.22, 3.1), .35), .055)
        disc = [(math.cos(k / 28 * 2 * PI), math.sin(k / 28 * 2 * PI)) for k in range(28)]
        cut(p, [(m + x * 1.02, 1.72 + z * 1.02) for x, z in disc], (0, .92, 0), (0, .985, 0), (1, 0, 0), (0, 0, 1), "gloss", GOLD)
        cut(p, [(m + x * .88, 1.72 + z * .88) for x, z in disc], (0, .98, 0), (0, 1.0, 0), (1, 0, 0), (0, 0, 1), "gloss", "#bfeaff")
        bulbs(p, [np.array([m + math.cos(a) * .95, 1.0, 1.72 + math.sin(a) * .95]) for a in np.arange(20) / 20 * 2 * PI], .045)
        p.ball((m, .92, 1.62), .46, "gloss", GREEN, 20, 14); p.ball((m, 1.18, 1.46), .27, "gloss", "#57c46c", 16, 12)
        for q_ in (-1, 1):
            p.ball((m + q_ * .20, 1.12, 1.98), .16, "gloss", "#ffffff", 14, 10); p.ball((m + q_ * .20, 1.245, 1.99), .075, "gloss", "#14181c", 10, 8)
            p.ball((m + q_ * .10, 1.41, 1.55), .035, "gloss", "#1b7a36", 8, 6)
            p.cyl((m + q_ * .16, .96, 2.02), (m + q_ * .34, .98, 2.46), .075, "gloss", GOLD, 10, .01)
    # The arch: two golden bows with a board in between, and the letters in front of it.
    u = np.linspace(0, PI, 33)
    bow = lambda rx, rz, z: np.stack([rx * np.cos(u), np.zeros(33), z + rz * np.sin(u)], 1)
    a, b = bow(5.2, 2.2, 5.6), bow(6.0, 4.7, 6.3)
    G = np.stack([a, b], 1)
    for y, fl in ((-.14, False), (.14, True)):
        p.sheet(G + [0, y, 0], "gloss", "#1d2f8f", two=True)
    for q in (a, b):
        p.pipe(q, .17, "gloss", GOLD, 12)
        for y in (-.24, .24):
            bulbs(p, wave([tuple(v) for v in q[::4]], 56)[1:-1] + [0, y, 0], .075, (WARM, "#ff8fb4"))
    # Every letter stands on the bow for itself.
    for side in (-1, 1):
        for i, ch in enumerate("KERMIS"):
            t_ = PI / 2 - side * -1 * (i - 2.5) * .335 * -1
            t_ = PI / 2 + (i - 2.5) * -.335
            c = np.array([5.62 * math.cos(t_), 0, 5.95 + 3.42 * math.sin(t_)])
            lean = (PI / 2 - t_) * .45
            r_ = np.array([math.cos(lean), 0, -math.sin(lean)])
            up_ = np.array([math.sin(lean), 0, math.cos(lean)])
            if side < 0:                     # whoever comes from the south has the west on his left
                c, r_, up_ = c * [-1, 1, 1], np.array([-math.cos(lean), 0, -math.sin(lean)]), np.array([-math.sin(lean), 0, math.cos(lean)])
            word(p, ch, c - up_ * .72 + [0, side * .18, 0], r_, 2.05, ("#ffd93a", "#ff5c93", "#5fe0ff", "#7dff9a", "#ffa13a", "#ffd93a")[i], .22, "#ffffff", up_)
    p.ball((0, 0, 11.25), .42, "glowpaint", rgb("#ffd93a", 1.), 18, 12)


def stall(cols, goods):
    """Four metres wide, open to -y."""
    p = Part()
    p.box(-2.1, 2.1, -.1, 2.0, 0, .12, "wood", "#b9834c", .02)
    p.box(-2.0, 2.0, 1.87, 1.95, .1, 2.9, "gloss", cols[2], .02)
    for i in range(9):                    # stripes on the back wall, and a rail along the top of it
        if i % 2 == 0:
            p.box(-1.96 + i * .4356, -1.96 + (i + 1) * .4356, 1.84, 1.88, .14, 2.86, "gloss", lerp(cols[0], "#ffffff", .25), .008)
            p.box(-1.96 + i * .4356, -1.96 + (i + 1) * .4356, 1.94, 1.97, .14, 2.86, "gloss", lerp(cols[0], "#ffffff", .25), .008)
    p.box(-1.98, 1.98, 1.78, 1.88, 2.72, 2.88, "gloss", cols[1], .02)
    for s in (-1, 1):
        p.box(s * 2.0 - .05, s * 2.0 + .05, .0, 1.95, .1, 1.05, "gloss", cols[0], .02)
        for y in (-.02, 1.9):
            p.cyl((s * 2.0, y, .1), (s * 2.0, y, 2.95), .06, "gloss", CREAM, 12)
    p.box(-2.0, 2.0, -.12, .06, .1, 1.0, "gloss", cols[0], .03)
    for i in range(5):
        p.box(-1.9 + i * .78, -1.9 + i * .78 + .66, -.15, -.11, .22, .88, "gloss", (cols[1], CREAM)[i % 2], .02)
    p.box(-2.12, 2.12, -.30, .35, 1.0, 1.08, "wood", "#e0b27c", .02)
    # The awning: a striped pillow of cloth.
    n = 10
    for i in range(n):
        x0, x1 = -2.3 + i * .46, -2.3 + (i + 1) * .46
        u = np.linspace(0, 1, 9)
        q = np.stack([np.interp(u, [0, .5, 1], [2.2, 1.0, -.85]), 2.95 + .95 * np.sin(u * PI) ** .8 + .02 * u], 1)
        x = np.linspace(x0, x1, 4)
        puff = .05 * np.sin(np.linspace(0, PI, 4))
        G = np.stack([np.stack([x, np.full(4, y), z + puff], 1) for y, z in q])
        p.sheet(G, "fabric", (cols[0], CREAM)[i % 2], two=True)
        v = np.linspace(0, 1, 6)
        Q = np.stack([np.stack([x0 + (x1 - x0) * v, np.full(6, -.86), np.full(6, 2.97)], 1), np.stack([x0 + (x1 - x0) * v, np.full(6, -.88), 2.70 - .14 * np.sin(v * PI)], 1)])
        p.sheet(Q, "fabric", (CREAM, cols[1])[i % 2], two=True)
    bulbs(p, line((-2.2, -.92, 2.99), (2.2, -.92, 2.99), .3), .05, (WARM, "#ff9ec4"))
    goods(p)
    return p


def floss(p, at, col, s=1.):
    at = np.asarray(at, float)
    p.cyl(at, at + [0, 0, .30 * s], .012 * s, "wood", "#f4e6c8", 6)
    for d, r in (((0, 0, .42), .15), ((.06, .03, .36), .11), ((-.06, -.02, .37), .11), ((.02, -.05, .50), .10)):
        p.ball(at + np.array(d) * s, r * s, "fabric", col, 10, 7)


def bear(p, at, s, col, yaw=0.):
    b = Part()
    light = lerp(col, "#fff4e0", .6)
    b.ball((0, 0, .32), .27, "fabric", col, 16, 10); b.ball((.12, 0, .32), .20, "fabric", light, 14, 9)
    b.ball((.03, 0, .74), .22, "fabric", col, 16, 10); b.ball((.20, 0, .70), .10, "fabric", light, 12, 8); b.ball((.29, 0, .74), .035, "gloss", "#231815", 8, 6)
    for e in (-1, 1):
        b.ball((-.02, e * .17, .91), .085, "fabric", col, 12, 8); b.ball((.03, e * .17, .91), .055, "fabric", light, 10, 6)
        b.ball((.20, e * .085, .80), .025, "gloss", "#17110f", 8, 6)
        b.cyl((.02, e * .24, .50), (.22, e * .34, .36), .085, "fabric", col, 10); b.ball((.22, e * .34, .36), .088, "fabric", light, 10, 6)
        b.cyl((.05, e * .14, .12), (.36, e * .20, .10), .10, "fabric", col, 10); b.ball((.38, e * .20, .11), .11, "fabric", light, 10, 6)
    cut(b, [(-.12, .50), (.12, .58), (.12, .48), (-.12, .58)], (.18, 0, 0), (.24, 0, 0), (0, 1, 0), (0, 0, 1), "gloss", RED) if False else None
    b.ball((.20, -.06, .54), .055, "gloss", RED, 8, 6); b.ball((.20, .06, .54), .055, "gloss", RED, 8, 6)
    p.put(b, [at], yaw=yaw, scale=s)


def balloon(p, at, col, r=.17, h=1.2):
    at = np.asarray(at, float)
    p.lathe([(1e-4, -1.18), (.10, -1.14), (.30, -.92), (.72, -.42), (.95, .12), (.92, .50), (.62, .84), (.25, .98), (1e-4, 1.0)], "glowpaint", rgb(col, .16), 18, (0, 0, 0)) if False else None
    b = Part()
    b.lathe(np.array([(1e-4, -1.24), (.09, -1.22), (.06, -1.14), (.30, -.92), (.72, -.42), (.95, .12), (.92, .50), (.62, .84), (.25, .98), (1e-4, 1.0)]) * r, "gloss", col, 20, hard=80)
    p.put(b, [at])
    if h:
        p.pipe(wave([tuple(at - [0, 0, r * 1.2]), tuple(at - [.03, .02, h * .5]), tuple(at - [0, 0, h])], 8), .004, "paint", "#f4f4f4", 4)


def duck(p, at, s, yaw):
    d = Part()
    d.lathe([(1e-4, -.4), (.7, -.35), (1.0, 0), (.85, .3), (.3, .45), (1e-4, .46)], "gloss", "#ffd21f", 16, hard=80)
    d.ball((.55, 0, .75), .45, "gloss", "#ffd21f", 14, 10)
    d.cyl((.92, 0, .70), (1.35, 0, .66), .2, "gloss", "#ff7a1a", 10, .06)
    for e in (-1, 1):
        d.ball((.85, e * .22, .90), .075, "gloss", "#17110f", 8, 6)
    d.cyl((-.8, 0, .1), (-1.25, 0, .5), .3, "gloss", "#ffd21f", 10, .03)
    p.put(d, [at], yaw=yaw, scale=s)


def cornet(p, at, s, cs):
    at = np.asarray(at, float)
    p.cyl(at, at + [0, 0, .42 * s], .02 * s, "wood", "#dfa050", 14, .15 * s)
    for i, c in enumerate(cs):
        p.ball(at + np.array([(-.08, .08, 0)[i] * s, 0, (.50, .50, .66)[i] * s]), .15 * s, "gloss", c, 14, 9)
    p.ball(at + np.array([0, 0, .83 * s]), .045 * s, "gloss", RED, 8, 6)


def bag(p, at, s):
    at = np.asarray(at, float)
    p.cyl(at, at + [0, 0, .34 * s], .10 * s, "gloss", RED, 14, .19 * s)
    rng = np.random.default_rng(int(abs(at[0]) * 100))
    for i in range(16):
        a, r = rng.uniform(0, 2 * PI), rng.uniform(0, .15) * s
        q = at + [r * math.cos(a), r * math.sin(a), .2 * s]
        e = q + np.array([rng.normal() * .05, rng.normal() * .05, rng.uniform(.24, .4)]) * s
        p.cyl(q, e, .022 * s, "gloss", "#ffcf4a", 4)


BALLOONS = (RED, "#ffd21f", "#3f9bff", "#4fd06a", PINK, "#ff8a2a", "#a86bff")


def stalls():
    def sugar(p):
        for i in range(7):
            floss(p, (-1.6 + i * .53, .10, 1.10), (PINK, "#8fdcff", "#ffd0e4")[i % 3])
            floss(p, (-1.5 + i * .5, 1.2, 1.9), ("#8fdcff", PINK, "#fff0a8")[i % 3], 1.15)
        p.lathe([(.0, 1.08), (.42, 1.08), (.45, 1.25), (.38, 1.28), (.35, 1.16), (0, 1.16)], "steel", "#dfe5e9", 24, (1.35, .75, 0))
        floss(p, (0, -.45, 3.75), PINK, 3.2)
    def balloons(p):
        rng = np.random.default_rng(3)
        for i in range(34):
            a, r = rng.uniform(0, 2 * PI), rng.uniform(0, 1) ** .5
            balloon(p, (r * 1.7 * math.cos(a), .9 + r * .8 * math.sin(a), 3.9 + rng.uniform(0, 1.5) - r * .5), BALLOONS[i % 7], .23, 0)
        for i in range(8):
            balloon(p, (-1.7 + i * .48, .25, 2.05 + .16 * (i % 2)), BALLOONS[(i * 3) % 7], .17, .95)
    def cans(p):
        for s in (-1, 1):
            p.box(s * .95 - .55, s * .95 + .55, 1.05, 1.45, 1.22, 1.33, "wood", "#c08a52", .02)
            p.cyl((s * .95, 1.25, .1), (s * .95, 1.25, 1.22), .06, "wood", "#a06a3a", 8)
        for i in range(5):
            bear(p, (-1.55 + i * .78, 1.66, 2.10), .52, ("#b97a44", "#e8b27a", PINK, "#8fb8ff", "#f3e6d0")[i], -PI / 2)
        for i in range(3):
            p.ball((-.3 + i * .22, -.05, 1.15), .07, "gloss", (RED, "#ffffff", BLUE)[i], 12, 8)
        bear(p, (0, .9, 3.70), 1.5, "#c98a50", -PI / 2)
    def ducks(p):
        p.box(-1.7, 1.7, .30, 1.45, .75, 1.10, "gloss", BLUE, .04)
        p.box(-1.6, 1.6, .40, 1.35, 1.08, 1.12, "gloss", "#6fd3ff", .0)
        rng = np.random.default_rng(8)
        for i in range(12):
            duck(p, (-1.35 + (i % 6) * .54, .62 + (i // 6) * .48, 1.17), .13, rng.uniform(0, 6))
        duck(p, (0, .7, 4.05), .62, -PI / 2)
    def ice(p):
        for i in range(6):
            cornet(p, (-1.5 + i * .6, .1, 1.08), .55, ((PINK, "#fff3cf", "#7a4a2e"), ("#9ff0c8", PINK, "#fff3cf"))[i % 2])
        p.box(-1.7, 1.7, .55, 1.4, .1, 1.15, "gloss", "#eaf6fa", .05)
        for i in range(6):
            p.cyl((-1.4 + i * .56, .97, 1.15), (-1.4 + i * .56, .97, 1.18), .22, "gloss", (PINK, "#fff3cf", "#7a4a2e", "#9ff0c8", "#ffd21f", "#c9a0ff")[i], 18)
        cornet(p, (0, .6, 3.55), 2.1, (PINK, "#fff3cf", "#9ff0c8"))
    def fries(p):
        for i in range(6):
            bag(p, (-1.5 + i * .6, .1, 1.08), .6)
        p.box(-1.6, 1.6, .7, 1.5, .1, 1.05, "steel", "#cfd5d9", .04)
        bag(p, (0, .6, 3.6), 2.2)
    for name, cols, g in (("StallSugar", (PINK, "#8fdcff", "#ffe3ee"), sugar), ("StallBalloon", (BLUE, GOLD, "#dff0ff"), balloons), ("StallCans", (RED, GOLD, "#fff0c8"), cans),
                          ("StallDucks", (TEAL, GOLD, "#d9fbf6"), ducks), ("StallIce", ("#4fc3a0", PINK, "#fff6e0"), ice), ("StallFries", ("#ff8a2a", RED, "#fff0d0"), fries)):
        parts[name] = stall(cols, g)
    q = parts["StallIce"]                # its back looks at the square: a cone as big as a door
    q.box(-1.32, 1.32, 1.94, 2.0, .92, 2.66, "gloss", GOLD, .02); picture(q, (0, 2.006, 0), (1, 0, 0), 2.44, .98, 2.60, 10)
    for i, c in enumerate(BALLOONS):
        balloon(parts["Balloon" + "ABCDEFG"[i]], (0, 0, 0), c, .19, 1.1)
    bear(parts["Bear"], (0, 0, 0), 1.35, "#c98a50")
    floss(parts["Floss"], (0, 0, 0), PINK, 1.0)
    # What he carries: a little bigger than life, so that it is seen from behind him.
    cornet(parts["Cornet"], (0, 0, 0), .62, (PINK, "#fff3cf", "#9ff0c8"))
    bag(parts["Chips"], (0, 0, 0), .74)
    duck(parts["Duck"], (0, 0, .07), .15, 0)
    for name, col in (("Small", "#c98a50"), ("Pink", "#ff86ab"), ("Blue", "#7fb0ff"), ("Cream", "#f3e2c4"), ("Gold", "#ffc13a")):
        bear(parts["Bear" + name], (0, 0, 0), .62, col)
    parts["BallThrown"].ball((0, 0, 0), .075, "gloss", RED, 14, 10)
    c = parts["Can"]                     # origin in its middle
    c.lathe([(0, -.125), (.10, -.125), (.11, -.115), (.11, .115), (.10, .125), (0, .125)], "gloss", RED, 18)
    c.lathe([(.1125, -.06), (.1125, .06)], "gloss", CREAM, 18)
    for a in range(5):
        c.ball((.112 * math.cos(a * 2 * PI / 5), .112 * math.sin(a * 2 * PI / 5), 0), .032, "gloss", GOLD, 8, 6)


def podium():
    """The stage: nine metres wide, the public stands at -y. Curtains, a truss with lamps, a drum kit, speakers."""
    p = parts["Podium"]
    p.box(-4.5, 4.5, 0, 4.6, .78, .90, "wood", "#c08a55", .02)
    for i in range(18):
        p.box(-4.48 + i * .5, -4.02 + i * .5, .02, 4.58, .895, .912, "wood", ("#c9935c", "#b98049")[i % 2], 0)
    p.box(-4.45, 4.45, .05, 4.5, 0, .80, "gloss", "#5a2a86", .02)
    for i in range(30):                   # a skirt of cloth, with a row of lamps on it
        a, b = -4.5 + i * .3, -4.5 + (i + 1) * .3
        x = np.linspace(a, b, 5)
        y = -.03 - .05 * np.sin(np.linspace(0, PI, 5))
        p.sheet(np.array([np.stack([x, y, np.full(5, .82)], 1), np.stack([x, y * 1.6, np.full(5, .06)], 1)]), "fabric", (PINK, "#ffd21f")[i % 2], two=True)
    bulbs(p, line((-4.5, -.10, .90), (4.5, -.10, .90), .36), .065, (WARM, "#8fe0ff", "#ff9ec4"))
    # Steps on both sides.
    for s in (-1, 1):
        for i in range(4):
            p.box(*sorted((s * 4.5, s * (6.15 - i * .42))), 1.5, 3.1, i * .22, i * .22 + .22, "wood", "#a8703f", .02)
    # The back: a sun that comes up behind blue hills.
    p.box(-4.4, 4.4, 4.45, 4.6, .9, 5.2, "gloss", "#5fc6f5", .02)
    for i in range(18):                   # and a striped back for whoever walks round it
        if i % 2 == 0:
            p.box(-4.4 + i * .4889, -4.4 + (i + 1) * .4889, 4.58, 4.63, .92, 5.18, "gloss", "#8a3fb8", .01)
    c = np.array([0, 4.44, 2.2])
    for k in range(18):
        a0, a1 = k * PI / 18, (k + .5) * PI / 18
        cut(p, [(1.2 * math.cos(a0), 1.2 * math.sin(a0)), (4.6 * math.cos(a0) if abs(4.6 * math.cos(a0)) < 4.3 else math.copysign(4.3, math.cos(a0)), min(2.9, 4.6 * math.sin(a0))), (4.6 * math.cos(a1) if abs(4.6 * math.cos(a1)) < 4.3 else math.copysign(4.3, math.cos(a1)), min(2.9, 4.6 * math.sin(a1))), (1.2 * math.cos(a1), 1.2 * math.sin(a1))], c, c + [0, -.03, 0], (1, 0, 0), (0, 0, 1), "gloss", "#ffe27a")
    p.cyl(c + [0, 0, 0], c + [0, -.12, 0], 1.3, "glowpaint", rgb("#ffb81f", .55), 40)
    for x, r, col in ((-3.0, 1.7, "#2f8436"), (3.1, 1.9, "#2f8436"), (.6, 1.5, "#4aa544"), (-1.4, 1.25, "#57b04a")):
        t = np.linspace(0, PI, 25)
        cut(p, [(max(-4.38, min(4.38, x + r * 1.25 * math.cos(v))), r * .9 * math.sin(v)) for v in t], (0, 4.38 - r * .05, .9), (0, 4.45, .9), (1, 0, 0), (0, 0, 1), "gloss", col)
    # Curtains, pulled aside, and a scalloped one across the top.
    for s in (-1, 1):
        u = np.linspace(0, 1, 34)
        G = []
        for z, w, dx in ((5.3, 1.7, 0), (4.0, 1.55, 0), (2.6, .85, .12), (2.3, .75, .16), (1.7, 1.0, .06), (.92, 1.25, 0)):
            G.append(np.stack([s * (4.5 - dx - w * u), .55 + .11 * np.sin(u * 34) + .15 * u, np.full(34, z)], 1))
        p.sheet(np.array(G), "fabric", "#d8262f", two=True)
        p.cyl((s * 4.4, .55, 2.45), (s * 3.55, .60, 2.45), .10, "gloss", GOLD, 10)
    for i in range(8):
        a = -4.5 + i * 1.125
        x = np.linspace(a, a + 1.125, 9)
        low = 4.75 - .42 * np.sin(np.linspace(0, PI, 9))
        y = .30 + .05 * np.sin(np.linspace(0, 4 * PI, 9))
        p.sheet(np.array([np.stack([x, np.full(9, .32), np.full(9, 5.35)], 1), np.stack([x, y - .06, (5.35 + low) / 2], 1), np.stack([x, y, low], 1)]), "fabric", ("#d8262f", "#b51d2a")[i % 2], two=True)
        p.pipe(np.stack([x, y - .02, low], 1), .035, "gloss", GOLD, 6)
    # The truss, its spots and the masts.
    for y in (.12, .52):
        for z in (5.45, 5.85):
            p.cyl((-4.9, y, z), (4.9, y, z), .035, "steel", "#cfd6da", 8)
    for i in range(24):
        x = -4.9 + i * .4083
        p.cyl((x, .12, 5.45 if i % 2 else 5.85), (x + .4083, .12, 5.85 if i % 2 else 5.45), .018, "steel", "#cfd6da", 6)
        p.cyl((x, .12, 5.85), (x + .4083, .52, 5.85), .014, "steel", "#cfd6da", 5)
    for s in (-1, 1):
        for y in (.12, .52):
            p.cyl((s * 4.85, y, 0), (s * 4.85, y, 5.85), .06, "steel", "#cfd6da", 10)
        p.box(s * 4.05 - .42, s * 4.05 + .42, .75, 1.35, .9, 2.5, "gloss", "#23262d", .04)       # speakers
        for z, r in ((1.35, .32), (2.05, .24)):
            p.cyl((s * 4.05, .76, z), (s * 4.05, .72, z), r, "rubber", "#0d0f12", 20)
            p.lathe([(r, 0), (r + .03, .02), (r + .05, 0)], "steel", "#d5dbe0", 20, (0, 0, 0)) if False else None
            p.ball((s * 4.05, .74, z), r * .35, "gloss", "#3a4048", 12, 8)
    for i in range(7):
        x = -3.9 + i * 1.3
        p.cyl((x, .30, 5.45), (x, .10, 5.12), .14, "gloss", "#23262d", 12, .20)
        p.cyl((x, .098, 5.115), (x, .09, 5.10), .17, "glow", rgb((PINK, "#8fe0ff", "#ffd21f", "#a8ff9a")[i % 4]), 14)
    # A star of lamps on top.
    star = [(math.sin(k * PI / 5) * (.95 if k % 2 == 0 else .42), math.cos(k * PI / 5) * (.95 if k % 2 == 0 else .42)) for k in range(10)]
    cut(p, star, (0, .22, 6.65), (0, .42, 6.65), (1, 0, 0), (0, 0, 1), "glowpaint", rgb("#ffd21f", .8))
    q = np.array([(x * .92, .18, 6.65 + z * .92) for x, z in star + star[:1]])
    bulbs(p, np.concatenate([line(q[i], q[i + 1], .16) for i in range(10)]), .045)
    # Drums, a keyboard and two microphones.
    d = Part()
    d.cyl((0, -.35, .42), (0, .10, .42), .42, "gloss", RED, 24)
    d.cyl((0, -.37, .42), (0, -.355, .42), .40, "gloss", "#fbfbf6", 24)
    for x, y, z, r in ((-.32, -.05, .98, .20), (.30, -.05, 1.0, .20), (.78, .25, .62, .28), (-.72, .20, .68, .22)):
        d.cyl((x, y, z - .13), (x, y, z + .13), r, "gloss", GOLD, 18); d.cyl((x, y, z + .13), (x, y, z + .14), r * .95, "gloss", "#fbfbf6", 18)
    for x, y, z in ((-.95, -.15, 1.35), (.95, -.10, 1.42)):
        d.cyl((x, y, 0), (x, y, z), .015, "steel", "#d5dbe0", 6); d.cyl((x, y, z), (x, y, z + .04), .32, "steel", "#ffd45a", 20, .04)
    p.put(d, [(0, 3.4, .9)])
    k = Part()
    k.box(-.75, .75, -.20, .20, .92, 1.04, "gloss", "#23262d", .02)
    for i in range(18):
        k.box(-.70 + i * .078, -.70 + i * .078 + .070, -.17, .06, 1.03, 1.055, "gloss", "#ffffff", .004)
    for s in (-1, 1):
        k.cyl((s * .55, -.12, 0), (-s * .55, .12, .92), .022, "steel", "#cfd6da", 6)
    p.put(k, [(-2.5, 2.7, .9)], yaw=.35)
    for x in (-.9, 1.6):
        p.cyl((x, 1.0, .9), (x, 1.0, .94), .19, "gloss", "#23262d", 16); p.cyl((x, 1.0, .9), (x, 1.0, 2.0), .016, "steel", "#cfd6da", 6)
        p.ball((x, .98, 2.05), .055, "gloss", "#23262d", 10, 8)


def leaves(p, at, out, size, rng, cols=("#4f9f35", "#3a8a2f", "#68b045", "#2f7a2c")):
    """Small pointed leaves, bent down a little at the tip."""
    n = len(at)
    side = unit(np.cross(out, unit(rng.normal(size=(n, 3)))))
    along = unit(np.cross(side, out) * .8 + out * .55)
    s = np.asarray(size)[:, None]
    a, m, t = at, at + along * s * .55 + out * s * .10, at + along * s - [0, 0, .12] * s
    l, r = m - side * s * .28, m + side * s * .28
    P = np.stack([a, l, t, r], 1)
    k = np.asarray(rng.integers(0, len(cols), n))
    for c in range(len(cols)):
        Q = P[k == c].reshape(-1, 3)
        i = np.arange(len(Q) // 4)[:, None] * 4
        T = np.concatenate([i + [0, 1, 2], i + [0, 2, 3], i + [0, 2, 1], i + [0, 3, 2]])
        p.add("leaf", Q, T, None, None, rgb(cols[c]))


def flower(p, at, out, r, col):
    """Six petals round a yellow heart."""
    x = unit(np.cross(out, [.3, .9, .2]))
    y = np.cross(out, x)
    a = np.arange(12) / 12 * 2 * PI
    w = np.where(np.arange(12) % 2, .74, 1.) * r
    V = np.concatenate([[at], at + (x * np.cos(a)[:, None] + y * np.sin(a)[:, None]) * w[:, None] + out * r * .22])
    T = np.array([(0, 1 + i, 1 + (i + 1) % 12) for i in range(12)])
    p.add("leaf", V, np.concatenate([T, T[:, ::-1]]), None, None, rgb(col))
    p.ball(at + out * r * .10, r * .26, "gloss", "#ffc21a", 6, 4)


def things():
    p = parts["Lantern"]                 # a mast with three globes and a banner
    p.lathe([(.26, 0), (.26, .3), (.14, .5), (.085, .7), (.07, 4.4), (.12, 4.5), (.05, 4.7), (.04, 5.3), (1e-4, 5.32)], "gloss", TEAL, 16)
    for k in range(3):
        a = k * 2 * PI / 3
        o = np.array([math.cos(a), math.sin(a), 0])
        tubepath(p, [o * .05 + [0, 0, 4.3], o * .35 + [0, 0, 4.65], o * .62 + [0, 0, 4.5]], .025, "gloss", TEAL, 8, 7)
        bulbs(p, [o * .62 + [0, 0, 4.28]], .17, (("#ffe2a0", "#ffc0d6", "#bfeaff")[k],))
    p.ball((0, 0, 5.36), .1, "gloss", GOLD, 12, 8)
    G = np.array([[(x, .03 * math.sin(z * 5), z) for x in (.12, .78)] for z in np.linspace(2.2, 3.8, 7)])
    p.sheet(G, "fabric", "#8a35cc", two=True)
    p.cyl((.05, 0, 3.82), (.84, 0, 3.82), .018, "gloss", GOLD, 6)
    cut(p, [(math.sin(k * PI / 5) * (.24 if k % 2 == 0 else .10) + .45, 3.0 + math.cos(k * PI / 5) * (.24 if k % 2 == 0 else .10)) for k in range(10)], (0, -.045, 0), (0, .045, 0), (1, 0, 0), (0, 0, 1), "gloss", GOLD)
    rng = np.random.default_rng(2)
    p = parts["Planter"]
    p.lathe([(0, 0), (.75, 0), (.92, .62), (.98, .66), (.98, .76), (.86, .76), (.82, .62), (0, .60)], "gloss", CREAM, 28, hard=25)
    p.lathe([(.86, .30), (.90, .30), (.93, .46), (.89, .46)], "gloss", GOLD, 28)
    p.ball((0, 0, .50), .70, "turf", "#2c6a2a", 14, 7)
    n = 460                               # leaves that point outwards from a mound, and flowers on top of them
    d = unit(np.stack([rng.normal(size=n), rng.normal(size=n), np.abs(rng.normal(size=n)) * .9 + .22], 1))
    leaves(p, np.array([0, 0, .58]) + d * [.72, .72, .62], d, rng.uniform(.17, .28, n), rng)
    n = 44
    d = unit(np.stack([rng.normal(size=n), rng.normal(size=n), np.abs(rng.normal(size=n)) * .9 + .30], 1))
    for i in range(n):
        flower(p, np.array([0, 0, .60]) + d[i] * [.80, .80, .72], d[i], rng.uniform(.075, .11), (RED, PINK, "#ffd21f", "#ffffff", "#b06bff")[i % 5])
    p = parts["Poster"]                  # a big picture on two posts, one on either side: De Draak, and the balloons over the tents
    for s in (-1, 1):
        p.lathe([(.42, 0), (.42, .12), (.16, .26), (.11, .5), (.11, 4.62), (.18, 4.68), (.18, 4.8), (.08, 4.9), (.22, 5.1), (.08, 5.3), (0, 5.32)], "gloss", TEAL, 18, (s * 2.36, 0, 0))
        for k in range(10):
            p.ball((s * 2.36, 0, .62 + k * .43), .135, "gloss", (GOLD, "#ffffff")[k % 2], 12, 6)
    p.box(-2.24, 2.24, -.09, .09, 1.42, 4.60, "gloss", RED, .03)
    p.box(-2.24, 2.24, -.13, .13, 1.36, 1.50, "gloss", GOLD, .03); p.box(-2.24, 2.24, -.13, .13, 4.50, 4.64, "gloss", GOLD, .03)
    picture(p, (0, -.10, 0), (-1, 0, 0), 4.35, 1.54, 4.44, 8); picture(p, (0, .10, 0), (1, 0, 0), 4.35, 1.54, 4.44, 9)
    word(p, "KERMIS", np.array([0, -.11, 1.72]), np.array([-1., 0, 0]), .62, RED, .05, GOLD)
    top = [np.array([x, 0, 4.64 + .52 * math.cos(x / 2.24 * PI / 2)]) for x in np.linspace(-2.24, 2.24, 25)]
    cut(p, [(-2.24, 4.62), (2.24, 4.62)] + [(q[0], q[2]) for q in top[::-1]], (0, -.07, 0), (0, .07, 0), (1, 0, 0), (0, 0, 1), "gloss", RED)
    p.pipe(np.array(top), .07, "gloss", GOLD, 10)
    for y in (-.13, .13):
        bulbs(p, wave([tuple(q) for q in top[::3]], 20)[1:-1] + [0, y, 0], .055, (WARM, "#ff9ec4", "#9fe6ff"))
        bulbs(p, line((-2.2, y * 1.15, 1.43), (2.2, y * 1.15, 1.43), .28), .05, (WARM, "#ff9ec4", "#9fe6ff"))
        star = [(math.sin(k * PI / 5) * (.34 if k % 2 == 0 else .15), 4.86 + math.cos(k * PI / 5) * (.34 if k % 2 == 0 else .15)) for k in range(10)]
        cut(p, star, (0, y * .5, 0), (0, y * .85, 0), (1, 0, 0), (0, 0, 1), "glowpaint", rgb(GOLD, .8))
    p = parts["TreeSeat"]                # a round bench about a tree that stands in the paving
    p.lathe([(1.50, 0), (1.50, .10), (1.40, .14), (.62, .14), (.0, .16)], "stone", "#d8cbb0", 40, hard=25)
    p.lathe([(.60, .14), (.60, .22), (0, .24)], "turf", "#3a5a24", 24)
    for k in range(8):
        t_ = (k + .5) / 8 * 2 * PI; c_, s_ = math.cos(t_), math.sin(t_)
        p.cyl((c_ * .80, s_ * .80, .12), (c_ * .80, s_ * .80, .43), .035, "gloss", TEAL, 8); p.cyl((c_ * 1.20, s_ * 1.20, .12), (c_ * 1.20, s_ * 1.20, .43), .035, "gloss", TEAL, 8)
    for a_, b_ in ((.72, .86), (.89, 1.03), (1.06, 1.20), (1.23, 1.34)):
        p.lathe([(b_, .43), (b_, .47), (a_, .47), (a_, .43)], "wood", "#c98d52", 40, hard=25)
    n = 60
    d = unit(np.stack([rng.normal(size=n), rng.normal(size=n), np.abs(rng.normal(size=n)) + .5], 1))
    leaves(p, np.array([0, 0, .18]) + d * [.50, .50, .16], d, rng.uniform(.14, .22, n), rng)
    for i in range(14):
        t_ = i / 14 * 2 * PI
        flower(p, np.array([.44 * math.cos(t_), .44 * math.sin(t_), .40]), unit(np.array([math.cos(t_) * .4, math.sin(t_) * .4, 1.])), .07, (RED, "#ffd21f", "#ffffff", PINK)[i % 4])
    p = parts["Hedge"]                   # two metres, along x
    p.box(-1, 1, -.25, .25, 0, .74, "turf", "#2c6a2a", .10)
    n = 420
    q = np.stack([rng.uniform(-1, 1, n), np.zeros(n), np.zeros(n)], 1)
    side = rng.integers(0, 5, n)          # both long sides twice, and the top
    q[:, 1] = np.where(side < 4, np.where(side % 2, .26, -.26), rng.uniform(-.26, .26, n))
    q[:, 2] = np.where(side < 4, rng.uniform(.05, .76, n), .75)
    d = np.stack([rng.normal(size=n) * .35, np.where(side < 4, np.where(side % 2, 1., -1.), 0) + rng.normal(size=n) * .2, np.where(side < 4, .35, 1.)], 1)
    leaves(p, q, unit(d), rng.uniform(.11, .18, n), rng)
    p = parts["Bulbs"]                   # twelve metres of lamps, along x from the origin
    props.garland(p, (0, 0, 0), (12, 0, 0), .85, .5, ("#ffdca0", "#ff9ec4", "#9fe6ff", "#c8ffb0"), .075)
    p = parts["Flags"]
    props.bunting(p, (0, 0, 0), (12, 0, 0), .7, [RED, "#ffd21f", BLUE, "#ffffff", GREEN, PINK], .62, (.42, .52))
    parts["Bench"].merge(props.bench(2.0))
    p = parts["Bin"]
    p.lathe([(0, 0), (.24, 0), (.29, .75), (.31, .80), (.24, .80), (.22, .1), (0, .1)], "gloss", GREEN, 18, hard=25)
    p.lathe([(.30, .72), (.36, .78), (.33, .84)], "gloss", GOLD, 18)
    p = parts["Fence"]                   # two metres, along x from the origin
    fence(p, [(0, 0, 0), (2, 0, 0)])
    p = parts["Arch"]                    # the way through the fence of a ride, 2.2 m wide; along y, he walks along x
    for s in (-1, 1):
        p.cyl((0, s * 1.3, 0), (0, s * 1.3, 2.6), .08, "gloss", GOLD, 12)
    u = np.linspace(0, PI, 21)
    q = np.stack([np.zeros(21), 1.3 * np.cos(u), 2.6 + .8 * np.sin(u)], 1)
    p.pipe(q, .08, "gloss", GOLD, 10)
    for x in (-.11, .11):
        bulbs(p, q[1:-1] + [x, 0, 0], .06, (WARM, "#ff9ec4", "#9fe6ff"))
        bulbs(p, np.concatenate([line((x, s * 1.3, .5), (x, s * 1.3, 2.6), .35) for s in (-1, 1)]), .05)
    # The board for his photograph: a golden frame with lamps; the picture itself (3.6 x 2.03, its middle at 2.55) is made in the game.
    # He stands before its -y side.
    p = parts["Photo"]
    p.box(-1.86, 1.86, .02, .12, 1.46, 3.64, "gloss", "#1c1f4a", .02)
    prof = [(-.05, -.10), (.02, -.16), (.12, -.17), (.20, -.10), (.27, -.12), (.31, 0), (.31, .10), (-.05, .10)]
    q = [(-1.80, 0, 1.53), (1.80, 0, 1.53), (1.80, 0, 3.57), (-1.80, 0, 3.57)]
    for i, back in [(i, back) for back in (False, True) for i in range(4)]:        # the same picture hangs on its back: that side looks at the square
        a_, b_ = np.array(q[i], float), np.array(q[(i + 1) % 4], float)
        d_ = unit(b_ - a_); out_ = np.cross(d_, np.array([0, 1., 0])); mid = np.array([0, 0, 2.55])
        if np.dot(out_, (a_ + b_) / 2 - mid) < 0:
            out_ = -out_
        deep = lambda v: .14 - v if back else v
        G = np.array([[a_ + out_ * u - d_ * u + np.array([0, deep(v), 0]) for u, v in prof], [b_ + out_ * u + d_ * u + np.array([0, deep(v), 0]) for u, v in prof]])
        p.sheet(G, "gloss", GOLD, two=True)
        bulbs(p, line(a_ + out_ * .16 - d_ * .10, b_ + out_ * .16 + d_ * .10, .22) + [0, deep(-.17), 0], .045, (WARM, "#ff9ec4", "#9fe6ff"))
    for s in (-1, 1):
        for z in (1.40, 3.70):
            p.ball((s * 1.93, -.06, z), .17, "gloss", RED, 14, 10)
        p.lathe([(.34, 0), (.34, .10), (.13, .22), (.09, .5), (.09, 1.35), (.16, 1.42), (0, 1.42)], "gloss", GREEN, 16, (s * 1.35, .05, 0))
    # A head of the dragon peeps over the top, with a camera on its forehead.
    p.ball((0, 0, 4.05), .36, "gloss", GREEN, 18, 12); p.ball((0, -.28, 3.98), .24, "gloss", "#57c46c", 16, 10)
    for s in (-1, 1):
        p.ball((s * .20, -.16, 4.36), .14, "gloss", "#ffffff", 14, 10); p.ball((s * .20, -.28, 4.36), .07, "gloss", "#14181c", 10, 8)
        p.cyl((s * .16, .10, 4.32), (s * .30, .22, 4.74), .07, "gloss", GOLD, 10, .01); p.ball((s * .10, -.50, 4.02), .035, "gloss", "#1b7a36", 8, 6)
        for k in range(3):
            p.ball((s * (.52 + k * .05), -.16, 3.70 + k * .02), .10 - k * .012, "gloss", GREEN, 10, 8)
    p.box(-.24, .24, -.36, -.16, 3.44, 3.72, "gloss", "#23262d", .03); p.cyl((0, -.36, 3.58), (0, -.48, 3.58), .10, "steel", "#d5dbe0", 16); p.cyl((0, -.481, 3.58), (0, -.485, 3.58), .075, "darkglass", "#1a2a5a", 16)


def square():
    """The paving, in the place it lies: round (-601, 99)."""
    p = parts["Square"]
    ox, oy = -601., 99.
    origins["Square"] = (0, 0, 0)
    R_ = lambda x0, x1, y0, y1: rect(x0 - ox, x1 - ox, y0 - oy, y1 - oy)
    base = np.array([(-671.5, 50.5), (-545, 50.5), (-545, 137.5), (-590, 137.5), (-590, 151.8), (-632, 151.8), (-632, 137.5), (-664, 137.5), (-671.5, 131)]) - [ox, oy]
    p.plate(base, (), .012, .3, "paving", "#cbbfa8", under=False)
    lay = lambda out, z, mat, col: p.plate(out, (), z, 0, mat, col, under=False)
    def band(r0, r1, z, cols, n=1, x=0., y=0., mat="paving"):
        for k in range(max(n, 48) if n > 1 else 1):
            pass
        m = 96
        a = np.arange(m + 1) / m * 2 * PI
        C = np.array([[rgb(cols[int(i * n / m) % len(cols)])] for i in range(m)])
        G = np.stack([np.stack([x + r * np.cos(a), y + r * np.sin(a), np.full(m + 1, z)], 1) for r in (r1, r0)], 1)
        p.sheet(G, mat, C, smooth=False)
    # The carpet from the gate to De Draak, with a border; rings of stone round every ride.
    for y0, y1 in ((54.5, 90.), (108.4, 137.)):
        for x0, x1, c in ((-605.2, -604.7, "#f3ead6"), (-604.7, -597.3, "#c4694a"), (-597.3, -596.8, "#f3ead6")):
            lay(R_(x0, x1, y0, y1), .020, "paving", c)
        for i, y in enumerate(np.arange(y0 + 2, y1 - 1, 4.)):
            d = np.array([(0, -1.5), (1.5, 0), (0, 1.5), (-1.5, 0)]) + [0, y - oy]
            lay(d, .028, "paving", ("#ffd27a", "#8fd0d8")[i % 2])
    # And a coloured path to every ride, so that he sees from afar where to walk.
    def path(pts, col, spot, half=1.7):
        q = np.array(pts, float) - [ox, oy]
        for _ in range(3):               # corners cut off three times
            q = np.concatenate([[q[0]], np.stack([q[:-1] * .75 + q[1:] * .25, q[:-1] * .25 + q[1:] * .75], 1).reshape(-1, 2), [q[-1]]])
        way = unit(np.gradient(q, axis=0)); side = np.stack([-way[:, 1], way[:, 0]], 1)
        edge = lambda d: np.column_stack([q + side * d, np.full(len(q), .0165)])
        for a_, b_, c_ in ((-half - .35, -half, "#f3ead6"), (-half, half, col), (half, half + .35, "#f3ead6")):
            p.sheet(np.stack([edge(a_), edge(b_)], 1), "paving", c_, smooth=False)
        run = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))])
        for k, s_ in enumerate(np.arange(2., run[-1] - 1., 3.2)):
            at = np.array([np.interp(s_, run, q[:, 0]), np.interp(s_, run, q[:, 1])])
            lay(np.array([(math.sin(j * PI / 5), math.cos(j * PI / 5)) for j in range(9, -1, -1)]) * np.where(np.arange(10) % 2 == 0, .45, 1.)[:, None] * .85 + at, .0215, "paving", spot)
    path([(-588.5, 101.), (-576., 101.2), (-551., 101.2)], "#c9854a", "#ffe6a8")                  # Boomstam
    path([(-589.5, 92.5), (-585., 88.), (-580., 85.)], "#7a5cc8", "#ffd27a")                       # the bumper cars
    path([(-592.5, 108.5), (-586., 113.), (-578.4, 118.)], "#b48ad8", "#fff2c0")                  # the tower
    path([(-606.5, 111.), (-616., 116.), (-634., 117.), (-650.5, 117.)], "#4fae92", "#fff2c0")   # the pirate ship
    path([(-613.5, 91.), (-618., 83.), (-630., 79.5), (-647., 79.)], "#4f8fd0", "#ffe07a")       # the swings
    path([(-614.2, 99.), (-621., 97.)], "#d87a6a", "#fff2c0")                                    # the wheel
    band(7.6, 9.6, .022, ("#f3ead6", "#d8574a"), 32)
    band(9.6, 10.2, .024, ("#3f8f98",), 1)
    band(10.2, 13.0, .022, ("#e8d9b8", "#d9c39a"), 48)
    band(13.0, 13.4, .024, ("#c4694a",), 1)
    for x, y, r, c in ((-659, 79, 13.0, "#8fb8d8"), (-570, 122, 9.0, "#b9a0d8"), (-659, 117, 9.5, "#9fd0b8"), (-634, 97, 14.0, "#d8b0a0")):
        band(0.05, r - 1., .020, (c, lerp(c, "#ffffff", .25)), 24, x - ox, y - oy)
        band(r - 1., r, .024, ("#f3ead6", "#8a7f70"), 48, x - ox, y - oy)


def make():
    carousel(); swings(); tower(); ship(); bumpers(); wheel(); gate(); stalls(); podium(); things(); square()
