"""The houses on the corner of a block: two shop fronts and a door across the corner, storeys and a round turret on top.
8.6 m square; the corner of the pavement is at x 0, y 0, one front looks along +y, the other along +x."""
from gereed import *
from winkels import HIGH, pane, door, window, awning, gooseneck, hanging, bekroond
from huizen import ST, STONE, raam, gevelrand
import huizen

W, CUT, FACE = 8.6, 1.9, 6.7
OUT = np.array([(-W, 0), (-CUT, 0), (0, -CUT), (0, -W), (-W, -W)], float)
MID = -(W + CUT) / 2
SIDES = [(np.array([MID, 0, 0]), np.eye(3)), (np.array([0, MID, 0]), rotz(-PI / 2)), (np.array([-CUT / 2, -CUT / 2, 0]), rotz(-PI / 4))]
DIAG = CUT * math.sqrt(2)


def ring(d):
    """The outline of the block, moved out by d."""
    k = d * math.tan(PI / 8)
    return np.array([(-W, d), (-CUT + k, d), (d, -CUT + k), (d, -W), (-W, -W)], float)


def round_(p, d, z0, z1, mat, col):
    p.plate(ring(d), (), z1, z1 - z0, mat, col)


def winkel(i, text, main, dark, trim, c0, c1, letter=GOLD, flowers=("#ff5f8f", "#ffd23f", "#ffffff")):
    p, rng = Part(), np.random.default_rng(200 + i)
    p.plate(ring(-.64), (), HIGH - .12, HIGH - .12, "gevel", WHITE)
    for k in (0, 1):
        q = Part()
        h = FACE / 2
        q.box(-h, h, -.6, .02, 0, .14, "stone", "#a9a39a", .015)
        for s in (-1, 1):
            q.box(s * h, s * (h - .42), -.62, .10, 0, 3.25, "paint", main, .015)
            q.box(s * (h + .02), s * (h - .46), -.5, .15, 0, .46, "paint", dark, .02)
            q.box(s * (h - .11), s * (h - .31), .10, .125, .70, 2.95, "paint", tone(main, 1.22), .012)
        a = h - .44
        q.box(-a, a, -.45, -.02, .14, .66, "paint", main, .01)
        for n in range(6):
            u = -a + 2 * a * n / 6
            q.box(u + .07, u + 2 * a / 6 - .07, -.02, .012, .22, .58, "paint", tone(main, 1.25), .015)
        q.box(-a - .02, a + .02, -.3, .11, .66, .73, "paint", trim, .015)
        window(q, i, -a, a, .73, 3.24, trim, 3, 2.62)
        q.box(-h, h, -.5, .10, 3.24, 4.32, "paint", dark, .01)
        for z in (3.42, 4.22):
            q.box(-h + .06, h - .06, .10, .145, z, z + .045, "gloss", GOLD, .01)
        words(q, text, 0, .10, 3.86, .86, letter, .06, wide=5.4)
        for x in (-2.1, 0, 2.1):
            gooseneck(q, x, 4.34)
        awning(q, -a - .05, a + .05, 3.30, 1.22, .58, c0, c1, 11)
        bloembak(q, -a + .2, a - .2, .11, .36, .42, .22, rng, dark, flowers)
        p.put(q, [SIDES[k][0]], R=SIDES[k][1])
    q = Part()
    h = DIAG / 2
    for s in (-1, 1):
        q.box(s * h, s * .78, -.7, .03, 0, 3.42, "paint", main, .015)
        q.box(s * (h - .08), s * .88, .03, .05, .70, 2.95, "paint", tone(main, 1.22), .012)
    q.box(-h, h, -.7, .05, 3.24, 4.32, "paint", dark, .01)
    door(q, i, 0, 1.40, main, trim, 2.72, -.30, True)
    p.put(q, [SIDES[2][0]], R=SIDES[2][1])
    round_(p, .28, 4.32, 4.42, "paint", trim)
    round_(p, .38, 4.42, 4.54, "paint", trim)
    round_(p, .30, 4.54, HIGH, "paint", dark)
    # the thing itself, big, above the door
    q = Part()
    q.box(-.55, .55, -.2, .95, 4.30, 4.44, "paint", trim, .03)
    p.put(q, [SIDES[2][0]], R=SIDES[2][1])
    p.put(beeldje(i), [SIDES[2][0] + SIDES[2][1] @ np.array([0, .42, 3.28])], R=SIDES[2][1])
    return p


def beeldje(i):
    from beelden import beeld
    q = Part()
    q.lathe([(0, -.045), (.62, -.045), (.62, .045), (0, .045)], "gloss", "#fff6e6", 36)
    q.lathe([(.58, -.07), (.66, -.07), (.66, .07), (.58, .07), (.58, -.07)], "gloss", GOLD, 36)
    r = Part()
    r.put(q, [(0, 0, .62)], R=STAND)
    M = np.diag([.50, .16, .50])
    for m, l in beeld(i).mats.items():
        for P, T, N, U, C in l:
            r.add(m, P @ M.T + [0, .06, .13], T, unit(N @ np.linalg.inv(M)), U, C)
    return r


def boven(rng, kind):
    p = Part()
    p.plate(ring(-.36), (), ST, ST, "gevel", WHITE)
    for k in (0, 1):
        q, h = Part(), FACE / 2
        ws = [(-2.75, -1.55), (-.60, .60), (1.55, 2.75)] if kind == 0 else [(-2.6, -.5), (.5, 2.6)]
        z0, z1 = (.72, 2.70) if kind == 0 else (.55, 2.75)
        upright(q, rect(-h, h, 0, ST), [rect(a, b, z0, z1) for a, b in ws], 0, .36, "gevel", WHITE)
        for n, (a, b) in enumerate(ws):
            raam(q, a, b, z0, z1, lintel=STONE if kind == 0 else None, bars=1 if kind == 0 else 2)
            if kind == 0:
                bloembak(q, a, b, .10, .30, .60, .18, rng, "#3a5a40", ("#ff4f6f", "#ffffff", "#ffd23f"), .9)
        p.put(q, [SIDES[k][0]], R=SIDES[k][1])
    q, h = Part(), DIAG / 2
    upright(q, rect(-h, h, 0, ST), [rect(-.62, .62, .16, 2.74)], 0, .36, "gevel", WHITE)
    raam(q, -.62, .62, .16, 2.74, bars=1, transom=.8, sill=None, lintel=STONE)
    q.box(-.95, .95, -.05, .75, -.02, .12, "stone", STONE, .02)
    huizen.hek(q, -.92, .92, .70, .12, .92, sides=.68)
    bloembak(q, -.85, .85, .72, .90, .72, .18, rng, "#5a3d28", ("#ff5f8f", "#ffffff", "#ffb02e"), 1.0)
    p.put(q, [SIDES[2][0]], R=SIDES[2][1])
    round_(p, .10, 0, .15, "stone", STONE)
    return p


def top(rng, kind):
    """A cornice all round, a flat roof and a round turret with a pointed hat on the corner."""
    p = Part()
    p.plate(ring(-.05), (), .34, .34, "gevel", WHITE)
    round_(p, .12, 0, .14, "stone", STONE)
    round_(p, .20, .34, .50, "paint", STONE)
    round_(p, .36, .50, .66, "paint", STONE)
    o = ring(.02)
    for a, b in ((0, 1), (1, 2), (2, 3), (3, 4), (4, 0)):
        u, v = o[a], o[b]
        d = unit(np.append(v - u, 0.))[:2]
        L = np.linalg.norm(v - u)
        q = Part().box(-L / 2, L / 2, -.22, .0, .66, 1.05, "gevel", WHITE, 0)
        q.box(-L / 2 - .02, L / 2 + .02, -.27, .05, 1.05, 1.15, "stone", STONE, .015)
        n = np.array([-d[1], d[0]])
        R = np.stack([np.append(-d, 0), np.append(n, 0), UP], 1)
        if np.linalg.det(R) < 0:
            R[:, 0] *= -1
        p.put(q, [((u + v) / 2).tolist() + [0]], R=R)
    c, r = (-2.35, -2.35, 0), 2.05
    if kind == 0:
        p.lathe([(r, .5), (r, 3.55)], "gevel", WHITE, 28, c)
        for z, w, h in ((.62, .10, .14), (3.45, .16, .16), (3.61, .26, .12)):
            p.lathe([(r - .1, z), (r + w, z), (r + w, z + h), (r - .1, z + h)], "stone", STONE, 28, c)
        for k in range(8):
            a = PI / 8 + k * PI / 4
            q = Part()
            huizen.nr = k * 3
            raam(q, -.42, .42, 1.15, 3.05, bars=1, transom=.62, y=-.02)
            p.put(q, [(c[0] + (r - .02) * math.cos(a), c[1] + (r - .02) * math.sin(a), 0)], R=rotz(a - PI / 2))
        p.lathe([(r + .34, 3.70), (r + .20, 3.95), (1.15, 5.2), (.45, 6.6), (.06, 7.9), (0, 7.9)], "dakpan", WHITE, 28, c, 70)
        p.lathe([(0, 3.70), (r + .34, 3.70)], "paint", STONE, 28, c)
        p.ball((c[0], c[1], 8.02), .20, "gloss", GOLD, 14, 8)
        p.cyl((c[0], c[1], 8.1), (c[0], c[1], 9.6), .035, "gloss", GOLD, 8)
        rows = [[(c[0] + .04 + x * 1.3, c[1] + .16 * math.sin(x * 5.5), 9.55 - h * .75 * (1 - .15 * x)) for h in (0, .5, 1)] for x in np.linspace(0, 1, 9)]
        p.sheet(rows, "fabric", "#e8362f", None, True, two=True)
    else:
        # a round summer house of glass with a copper dome
        p.lathe([(r, .5), (r, 1.25)], "gevel", WHITE, 28, c)
        for k in range(12):
            a = k * PI / 6
            x, y = c[0] + (r - .06) * math.cos(a), c[1] + (r - .06) * math.sin(a)
            p.cyl((x, y, 1.2), (x, y, 3.3), .07, "paint", WHITE, 8)
            q = Part()
            huizen.nr = k * 5
            huizen.kamer(q, -.50, .50, 1.25, 3.2, 0)
            b = a + PI / 12
            p.put(q, [(c[0] + (r - .12) * math.cos(b), c[1] + (r - .12) * math.sin(b), 0)], R=rotz(b - PI / 2))
        for z, w, h in ((1.18, .10, .12), (3.2, .18, .20)):
            p.lathe([(r - .2, z), (r + w, z), (r + w, z + h), (r - .2, z + h)], "stone", STONE, 28, c)
        p.lathe([(r + .12, 3.40)] + [((r + .02) * math.cos(t), 3.44 + 1.75 * math.sin(t)) for t in np.linspace(0, PI / 2 - .12, 9)] + [(.22, 5.24), (.22, 5.7), (0, 5.8)], "gloss", "#4fb6a0", 28, c, 60)
        p.ball((c[0], c[1], 6.0), .24, "gloss", GOLD, 14, 8)
    # a garden on the rest of the roof
    p.box(-W + .3, -W + 3.2, -W + .3, -W + 3.0, .60, 1.05, "wood", "#a87848", .03)
    groen(p, (-W + .4, -W + .4, 1.0), (-W + 3.1, -W + 2.9, 2.2), 260, rng, .24)
    bloesem(p, (-W + .4, -W + .4, 1.5), (-W + 3.1, -W + 2.9, 2.3), 40, rng, ("#ff5f8f", "#ffffff", "#ffd23f"), 1.8)
    p.box(-7.9, -6.4, -3.0, -1.4, .60, 2.5, "gevel", WHITE, 0)
    p.box(-8.0, -6.3, -3.1, -1.3, 2.5, 2.62, "stone", STONE, .02)
    return p


def alle(parts):
    parts["Hoekwinkel1"] = winkel(13, "CAFÉ", "#b8322a", "#6f1c18", "#fff0d6", "#c8342c", "#fff6e6", GOLD, ("#ffffff", "#ffd23f"))
    parts["Hoekwinkel2"] = winkel(1, "IJS", "#2aa39a", "#17625e", "#fff6e6", "#ff8fb8", "#fff6fa", "#ffffff", ("#ff8fb8", "#ffffff"))
    parts["Hoekwinkel3"] = winkel(0, "SPEELGOED", "#2f64c0", "#1c3c7c", "#fff6e0", "#ffc52e", "#2f64c0", "#ffe14a", ("#e8362f", "#ffd23f", "#ffffff"))
    parts["Hoekwinkel4"] = winkel(6, "BLOEMEN", "#3f8f57", "#22573a", "#fff4f0", "#ff7fa8", "#fff4f7", "#fff0c0", ("#ff4f8f", "#ff9ad0", "#ffffff", "#a56be8"))
    for k in (0, 1):
        huizen.nr = k * 6 + 2
        parts["Hoekboven%d" % (k + 1)] = boven(np.random.default_rng(230 + k), k)
        parts["Hoektop%d" % (k + 1)] = top(np.random.default_rng(240 + k), k)
