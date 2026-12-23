"""The launch centre from the inside: the control room with its three rows of desks, the red button and the desk that colours the smoke; the room of the white suits;
the assembly hall of seventy metres with a rocket in the making, its gallery, its great slide and the plates that paint; the crane, the lifts and the doors.
Local metres of lanceerplan.py; what moves (crane, lift, doors) has its own origin."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import lanceerplan as L
from kade import smooth
from vlucht import letters, band, lint, poot, romp, zijkant, plaatje, WIT, ZWART
from lanceer import opvlak, ROOD, BLAUW, ZEE, ZON, schijnwerper
from lanceerplan import G, F as VLOER
OWN_ = OWNPAINT
KL = ["#ff4a2e", "#ffc02e", "#46d36a", "#38b6ff", "#ff7ad1", "#f4f4ea"]


def lichtje(p, pts, col, n=None):
    P = np.asarray(pts, float)
    p.add("bordlicht", P, np.array([(0, 1, 2), (0, 2, 3)]) if n is None or np.dot(np.cross(P[1] - P[0], P[2] - P[0]), n) > 0 else np.array([(0, 2, 1), (0, 3, 2)]), None, None, col)


def beeldscherm(p, at, right, w, h, kind, rng):
    """A lit screen with a picture on it: 0 a curve, 1 bars, 2 an orbit round a globe, 3 the rocket with lamps, 4 a map with islands."""
    at, right = np.asarray(at, float), unit(np.asarray(right, float))
    up = np.array([0, 0, 1.0])
    out = np.cross(up, right)
    face = lambda o, col, lift: opvlak(p, o, at, right, up, "bordlicht", col, lift)
    face(rect(-w / 2, w / 2, -h / 2, h / 2), "#0b2433", 0.)
    e = .004
    if kind == 0:
        for k in range(1, 4):
            face(rect(-w * .46, w * .46, -h / 2 + h * k / 4 - .004, -h / 2 + h * k / 4 + .004), "#1d4a60", e)
        t = np.linspace(-1, 1, 26)
        for col, f, a in (("#46d36a", 1.3, .26), ("#ffc02e", .8, .16)):
            v = h * (a * np.sin(t * 3 * f + rng.random() * 3) + .12 * t)
            c = np.column_stack([t * w * .45, v])
            d = h * .014
            face(np.r_[c - [0, d], (c + [0, d])[::-1]], col, 2 * e)
    elif kind == 1:
        n = 9
        for k in range(n):
            x = -w * .44 + w * .88 * k / n
            v = h * (.12 + .66 * rng.random())
            face(rect(x + w * .015, x + w * .08, -h * .42, -h * .42 + v), KL[k % 4], e)
    elif kind == 2:
        r = min(w, h) * .26
        face(circle(0, 0, r, 26), "#2f7fc4", e)
        face(circle(-r * .3, r * .2, r * .42, 14, r * .3), "#46a84a", 2 * e)
        face(circle(r * .4, -r * .35, r * .3, 12, r * .22), "#46a84a", 2 * e)
        a = np.linspace(0, 2 * PI, 40)
        for k in range(0, 39, 2):
            q = [(1.75 * r * math.cos(s) * 1.25, .62 * r * math.sin(s) + .25 * r * math.cos(s)) for s in (a[k], a[k + 1])]
            m = (q[0][0] + q[1][0]) / 2, (q[0][1] + q[1][1]) / 2
            face(circle(m[0], m[1], r * .035, 6), "#ffd24a", 3 * e)
        face(ster(r * .2) + [1.75 * r * 1.0, .52 * r], "#ffffff", 3 * e)
    elif kind == 3:
        s = h * .42
        o = [(-.13, -.8), (.13, -.8), (.13, .5), (.07, .82), (0, .98), (-.07, .82), (-.13, .5)]
        face(np.array(o) * s, "#e8eef0", e)
        for q in (-1, 1):
            face(np.array([(.15, -.8), (.28, -.8), (.28, .18), (.215, .36), (.15, .18)])[::q] * [q * s, s], "#ffc02e", e)
        for k in range(6):
            y = s * (.8 - .3 * k)
            face(circle(-w * .32, y, h * .035, 10), "#46d36a" if k != 3 else "#ffc02e", e)
            face(rect(-w * .27, -w * .27 + w * (.06 + .1 * rng.random()), y - h * .012, y + h * .012), "#7fb4c4", e)
            face(circle(w * .32, y, h * .035, 10), "#46d36a", e)
    else:
        for k in range(16):
            a, r = rng.random() * 2 * PI, rng.random() ** .6
            s = h * (.03 + .09 * rng.random())
            t = np.linspace(0, 2 * PI, 12)[:-1]
            rr = s * (1 + .3 * np.sin(2 * t + k))
            face(np.column_stack([w * .40 * r * math.cos(a) + rr * 1.4 * np.cos(t), h * .36 * r * math.sin(a) + rr * np.sin(t)]), "#46a84a", e)
        t = np.linspace(-1, 1, 44)
        for k in range(0, 43, 2):
            face(circle(w * .47 * t[k], h * .30 * math.sin(t[k] * PI + .6), h * .012, 6), "#ffd24a", 2 * e)


def stoel_(p, x, y, z, col="#2b3440"):
    p.lathe([(.30, 0), (.30, .03), (.05, .08), (.04, .42)], "staal", "#3c4146", 14, (x, y, z))
    p.box(x - .28, x + .28, y - .26, y + .28, z + .42, z + .52, "fabric", col, .04)
    p.box(x - .26, x + .26, y + .24, y + .33, z + .60, z + 1.22, "fabric", col, .04)
    p.cyl((x, y + .30, z + .48), (x, y + .32, z + .8), .03, "staal", "#3c4146", 8)


def zaal():
    p = Part()
    rng = np.random.default_rng(4)
    x0, x1 = L.MC_X
    y0, y1 = L.MC_Y
    hx = L.HALL_X0
    top = L.MC_ROOF
    t = L.WALL
    IN = "#dfe4e4"
    # floors: dark carpet with a path of light tiles; in the suit room pale tiles (Pakken)
    p.plate([(hx, y0 + t), (x1 - t, y0 + t), (x1 - t, y1 - t), (hx, y1 - t)], (), VLOER, 0, "fabric", "#33404c")
    # inner faces of the walls, with panels, a dark foot and a band of light
    def binnen(a_, b_, z0, z1, gaten=(), col=IN, mat="laknieuw"):
        a_, b_ = np.array(a_, float), np.array(b_, float)          # whoever looks at it sees a on the left
        d = unit(b_ - a_)
        W_ = np.linalg.norm(b_ - a_)
        q = Part().plate([(0, z0), (W_, z0), (W_, z1), (0, z1)], [np.array(rect(*g)) for g in gaten], 0, 0, mat, col)
        o = np.array([d[1], -d[0]]) * -1.
        o = np.cross((0, 0, 1), (*d, 0))[:2]
        for P_, T_, N_, U_, C_ in [c for l in q.pack().mats.values() for c in l]:
            PP = np.column_stack([a_[0] + d[0] * P_[:, 0], a_[1] + d[1] * P_[:, 0], P_[:, 1]])
            n = np.cross(PP[T_[0, 1]] - PP[T_[0, 0]], PP[T_[0, 2]] - PP[T_[0, 0]])
            T2 = T_ if n[0] * o[0] + n[1] * o[1] > 0 else T_[:, ::-1]
            p.add(mat, PP, T2, np.broadcast_to(np.array([o[0], o[1], 0.]), (len(T2), 3, 3)), None, C_)
    ramen = [(k * 5 + 3.0, k * 5 + 3.0 + 4.6) for k in range(11)]
    # north (seen from the south, west on the left)
    binnen((x0, y0 + t), (x1, y0 + t), VLOER, top, [(u0, u1, G + 1.0, G + 6.6) for u0, u1 in ramen if x0 + u0 > hx - 0.1 or True])
    wb = [(x1 - y, 0) for y in ()]
    binnen((x1 - t, y0), (x1 - t, y1), VLOER, top, [(6, 14, G + 2.2, G + 5.4), (20, 28, G + 2.2, G + 5.4)] if False else [])
    sd, md = L.SUIT_DOOR, L.MC_DOOR
    zt = L.TIERS[-1][2]
    binnen((x1, y1 - t), (hx + t, y1 - t), VLOER, top, [(x1 - md[1], x1 - md[0], zt, zt + 3.0), (22, 30, G + 3.4, G + 5.8), (34, 42 - .1, G + 3.4, G + 5.8)] if x1 - hx > 42 else [(x1 - md[1], x1 - md[0], zt, zt + 3.0), (22, 30, G + 3.4, G + 5.8)])
    binnen((hx + t, y1), (hx + t, y0), VLOER, top, [(y1 - 135.0, y1 - 131.0, VLOER, VLOER + 3.0)], "#24303c")
    # reveals: thickness of the walls round the windows and doors
    def neg(xa, xb, ya, yb, za, zb, col=IN):
        for q in ((xa - .02, xa, ya, yb, za, zb), (xb, xb + .02, ya, yb, za, zb)) if xb - xa > yb - ya else ((xa, xb, ya - .02, ya, za, zb), (xa, xb, yb, yb + .02, za, zb)):
            p.box(*q, "laknieuw", col, 0)
        p.box(xa, xb, ya, yb, za - .02, za, "laknieuw", col, 0)
        p.box(xa, xb, ya, yb, zb, zb + .02, "laknieuw", col, 0)
    for u0, u1 in ramen:
        neg(x0 + u0, x0 + u1, y0 - .06, y0 + t, G + 1.0, G + 6.6)
    neg(md[0], md[1], y1 - t, y1 + .06, zt, zt + 3.0)
    neg(hx, hx + t, 131.0, 135.0, VLOER, VLOER + 3.0)
    # ceiling: dark, with rings of light and beams
    p.plate([(hx, y0), (x1, y0), (x1, y1), (hx, y1)][::-1], (), top - .02, 0, "laknieuw", "#2a3541", under=False) if False else p.box(hx, x1, y0, y1, top - .03, top - .01, "laknieuw", "#2a3541", 0)
    for x, y, r in ((9.0, 143.0, 6.0), (9.0, 143.0, 4.2), (24.0, 150.0, 3.0), (-5.0, 152.0, 3.0)):
        a = np.linspace(0, 2 * PI, 61)[:-1]
        p.pipe(np.column_stack([x + r * np.cos(a), y + r * np.sin(a), a * 0 + top - .35]), .07, "glow", rgb("#eaf6ff", 1.), 8, loop=True)
        for k in range(4):
            p.cyl((x + r * math.cos(k * PI / 2), y + r * math.sin(k * PI / 2), top - .35), (x + r * math.cos(k * PI / 2), y + r * math.sin(k * PI / 2), top), .015, "staal", "#8a9095", 6)
    # the tiers with their desks; every desk has two screens, a lamp, a mug, something from home
    for a, b, z in L.TIERS:
        p.box(hx + t, x1 - t, a, b, VLOER, z, "fabric", "#33404c", .01)
        p.box(hx + t, x1 - t, a - .03, a + .03, z - .04, z + .01, "laknieuw", SAFETY, 0)
        p.box(hx + t, x1 - t, a - .035, a - .02, z - .30, z - .24, "glow", rgb("#7fd0ff", 1.), 0)
        for d0, d1 in ((hx + 2.2, 6.0), (12.0, x1 - 2.4)):
            p.box(d0, d1, a + .6, a + .72, z, z + 1.10, "laknieuw", "#e4e8e8", .03)
            p.box(d0, d1, a + .6, a + 1.8, z + .74, z + .80, "wood", "#d9b98f", .02)
            for xx in (d0 + .1, d1 - .1, (d0 + d1) / 2):
                p.box(xx - .05, xx + .05, a + .7, a + 1.7, z, z + .74, "laknieuw", "#c9cfd1", .01)
            p.box(d0, d1, a + .585, a + .60, z + .88, z + .98, "glow", rgb("#38b6ff", 1.), 0)
            for k, xx in enumerate(np.arange(d0 + .5, d1 - .8, 1.6)):
                for s in (0, 1):
                    q = Part().box(-.36, .36, -.03, .0, -.24, .24, "laknieuw", "#1a1e22", .015)
                    beeldscherm(q, (0, .002, 0), (-1, 0, 0) if False else (1, 0, 0), .68, .43, int(rng.integers(5)), rng)
                    q.cyl((0, -.03, -.24), (0, -.03, -.40), .025, "staal", "#53585d", 8)
                    p.put(q, [(xx + .14 + .75 * s, a + .98, z + 1.22)], (.14 if s == 0 else -.14))
                p.box(xx + .2, xx + .8, a + 1.36, a + 1.52, z + .80, z + .82, "rubber", "#24282c", .005)
                for i in range(9):
                    p.box(xx + .23 + .06 * i, xx + .27 + .06 * i, a + 1.40, a + 1.48, z + .82, z + .826, "bordlicht", KL[i % 6] if i % 4 == 0 else "#dfe6e8", 0)
                stoel_(p, xx + .5, a + 2.42, z)
                w = rng.integers(5)
                c = (xx + 1.12, a + 1.45, z + .80)
                if w == 0:                                                 # a mug
                    p.lathe([(.04, 0), (.045, .10), (.038, .10), (.034, .02), (.001, .02)], "gloss", KL[rng.integers(6)], 14, c)
                elif w == 1:                                               # a plant
                    p.lathe([(.05, 0), (.065, .11), (.05, .11), (.001, .10)], "gloss", "#d8733a", 14, c)
                    for i in range(7):
                        t_ = i * .9
                        p.pipe([np.array(c) + [0, 0, .1], np.array(c) + [.05 * math.cos(t_), .05 * math.sin(t_), .22], np.array(c) + [.12 * math.cos(t_), .12 * math.sin(t_), .24]], .012, "paint", "#4c9a4a", 5)
                elif w == 2:                                               # a toy rocket
                    p.lathe([(.03, 0), (.035, .12), (.02, .20), (.001, .24)], "gloss", WIT, 12, c)
                    p.lathe([(.036, .06), (.037, .09)], "gloss", ROOD, 12, c)
                elif w == 3:                                               # a sheet with a drawing
                    p.box(c[0] - .12, c[0] + .12, c[1] - .08, c[1] + .08, c[2], c[2] + .004, "paint", "#f7f5ec", 0)
                    p.box(c[0] - .04, c[0] + .06, c[1] - .03, c[1] + .04, c[2] + .004, c[2] + .006, "paint", KL[rng.integers(4)], 0)
    # the wall in the east: a frame with the world in the middle, two dark fields for the clock and the height, curves
    X = x1 - t
    p.box(X - .22, X, y0 + 2, y1 - 6, VLOER + 1.1, top - .5, "laknieuw", "#161b20", .04)
    R_ = (0, 1, 0)
    for i in range(4):
        for j in range(2):
            yy, zz = y0 + 2.3 + i * 5.9, VLOER + 1.4 + j * 2.9
            live = j == 1 and i in (1, 2)
            q = Part()
            if live:
                opvlak(q, rrect(-2.7, 2.7, -1.28, 1.28, .15), (X - .225, yy + 2.75, zz + 1.3), R_, (0, 0, 1), "laknieuw", "#0a0e12", .0)
                p.merge(q)
                for s in (-1, 1):
                    p.box(X - .26, X - .22, yy + 2.75 + s * 2.72 - .04, yy + 2.75 + s * 2.72 + .04, zz, zz + 2.6, "glow", rgb("#ffc02e", 1.), 0)
            else:
                beeldscherm(p, (X - .225, yy + 2.75, zz + 1.3), R_, 5.4, 2.55, [4, 2, 0, 3, 1, 4, 4, 1][i * 2 + j], rng)
    write_on(p, "AFTELLEN", (X - .24, y0 + 2.3 + 5.9 + 2.75, top - .86), R_, (0, 0, 1), .42, .03, "bordlicht", "#ffe9b8", FONT)
    write_on(p, "HOOGTE", (X - .24, y0 + 2.3 + 11.8 + 2.75, top - .86), R_, (0, 0, 1), .42, .03, "bordlicht", "#ffe9b8", FONT)
    # the desk of the red button: a pulpit with stripes, a cap of glass that is open, arrows on the floor
    bx0, bx1, by0, by1, bz = L.BUTTON_DESK
    p.box(bx0, bx1, by0, by1, VLOER, bz - .04, "laknieuw", "#e4e8e8", .06)
    p.box(bx0 - .06, bx1 + .06, by0 - .06, by1 + .06, bz - .04, bz + .02, "laknieuw", "#2b3440", .03)
    p.box(bx0 + .1, bx1 - .1, by1 - .01, by1 + .012, VLOER + .15, VLOER + .32, "glow", rgb("#ff5a3a", 1.), 0)
    m = (bx0 + bx1) / 2
    n = 16
    for k in range(n):
        x = m - 1.2 + 2.4 * k / n
        p.box(x, x + 1.2 / n * 1.0, by1 - 1.02, by1 - .04, bz + .02, bz + .026, "laknieuw", SAFETY if k % 2 else ZWART, 0)
        p.box(x + 1.2 / n, x + 2.4 / n, by1 - 1.02, by1 - .04, bz + .02, bz + .026, "laknieuw", ZWART if k % 2 else SAFETY, 0)
    c = (m, by1 - .53, bz)
    p.lathe([(.56, .02), (.56, .12), (.50, .18), (.40, .18)], "laknieuw", ZON, 40, c)
    p.lathe([(.42, .10), (.42, .22), (.36, .22)], "staal", "#aeb4b8", 40, c)
    p.lathe([(.36, .12), (.37, .30), (.33, .40), (.20, .46), (.001, .48)], "glowpaint", rgb("#ff1d10", .8), 40, c)
    write_on(p, "START", (m, by1 + .014, VLOER + .52), (-1, 0, 0) if False else (1, 0, 0), (0, 0, 1), .30, .02, "bordlicht", "#ff5a3a", FONT) if False else None
    for s in (-1, 1):
        q = Part().box(-.62, .62, -.04, 0, -.38, .38, "laknieuw", "#1a1e22", .02)
        beeldscherm(q, (0, .002, 0), (1, 0, 0), 1.16, .70, 3 if s < 0 else 2, rng)
        q.cyl((0, -.04, -.38), (0, -.04, -.62), .04, "staal", "#53585d", 10)
        p.put(q, [(m + s * 2.9, by0 + .30, bz + .62)], -s * .2)
        for k in range(12):
            x = m + s * (1.5 + .24 * (k % 6))
            y = by1 - .28 - .26 * (k // 6)
            p.lathe([(.05, .02), (.05, .05), (.035, .065), (.001, .07)], "bordlicht", KL[(k * 5 + (s > 0)) % 6], 12, (x, y, bz))
    p.pipe([(m + 4.2, by1 - .5, bz), (m + 4.2, by1 - .45, bz + .25), (m + 4.2, by1 - .25, bz + .42)], .014, "staal", "#8a9095", 8)
    p.ball((m + 4.2, by1 - .22, bz + .44), .045, "rubber", "#202326", 12, 6)
    z = VLOER + .008
    flatten(p, circle(m, by1 + 1.5, 1.15, 40), z, "laknieuw", ROOD)
    flatten(p, circle(m, by1 + 1.5, .95, 40), z + .004, "laknieuw", "#f4f4ee")
    for k in range(-1, 2, 2):
        flatten(p, rrect(m + k * .24 - .12, m + k * .24 + .12, by1 + 1.16, by1 + 1.84, .12), z + .008, "laknieuw", ROOD)
    # the desk that colours the smoke: five glass jars of powder with a tap each, a wheel, a pipe to the outside
    sx, sy = 21.0, y0 + 1.55
    p.box(17.5, 24.5, y0 + 1.0, y0 + 2.1, VLOER, VLOER + .95, "laknieuw", "#e4e8e8", .06)
    p.box(17.4, 24.6, y0 + .95, y0 + 2.15, VLOER + .95, VLOER + 1.0, "wood", "#d9b98f", .02)
    for k, col in enumerate(("#f4f4f0", "#ff6a5a", "#ffc83a", "#58c86a", "#4aa8ff", "#e87ad8")):
        x = 18.2 + 1.12 * k
        p.lathe([(.26, 0), (.26, .06), (.22, .06)], "staal", "#8a9095", 24, (x, sy, VLOER + 1.0))
        p.lathe([(.001, .07), (.21, .07), (.23, .12), (.23, .62), (.16, .74), (.001, .74)], "glowpaint", rgb(col, .55), 24, (x, sy, VLOER + 1.0))
        p.lathe([(.17, .74), (.17, .84), (.001, .88)], "laknieuw", "#40464c", 20, (x, sy, VLOER + 1.0))
        p.cyl((x, sy + .26, VLOER + 1.10), (x, sy + .40, VLOER + 1.10), .03, "goud", "#ffffff", 10)
        p.pipe([(x, sy, VLOER + 1.86), (x, sy - .2, VLOER + 2.1), (x, y0 + t + .15, VLOER + 2.15)], .05, "laknieuw", col, 8)
    p.cyl((17.8, y0 + t + .15, VLOER + 2.15), (24.4, y0 + t + .15, VLOER + 2.15), .10, "staal", "#aeb4b8", 14)
    write_on(p, "ROOK", (sx, y0 + 2.112, VLOER + .36), (1, 0, 0), (0, 0, 1), .42, .02, "laknieuw", BLAUW, FONT) if False else None
    flatten(p, circle(sx, y0 + 3.2, .8, 36), z, "laknieuw", ZEE)
    flatten(p, circle(sx, y0 + 3.2, .62, 36), z + .004, "laknieuw", "#f4f4ee")
    # models on a shelf along the south wall, a clock that shows the moon, a banner with a paw, a coffee corner
    for k in range(5):
        c = (-8.0 + 4.0 * k, y1 - t - .45, VLOER + 2.75)
        p.box(c[0] - .8, c[0] + .8, y1 - t - .85, y1 - t - .05, VLOER + 2.75, VLOER + 2.81, "wood", "#d9b98f", .02) if c[0] < 14 else None
        if c[0] < 14:
            h_ = .9 + .3 * (k % 3)
            p.lathe([(.10, .1), (.12, h_ * .6), (.08, h_ * .85), (.001, h_)], "gloss", [WIT, "#e4572e", "#f3b61f", "#58b09c", WIT][k], 20, (c[0], c[1], c[2] + .06))
            for i in range(3):
                a = i * 2 * PI / 3
                p.box(c[0] + .13 * math.cos(a) - .02, c[0] + .13 * math.cos(a) + .02, c[1] + .13 * math.sin(a) - .02, c[1] + .13 * math.sin(a) + .02, c[2] + .06, c[2] + .30, "gloss", ROOD, .01)
    q = Part().lathe([(1.0, 0), (1.05, .05), (1.0, .10), (.001, .10)], "laknieuw", "#e4e8e8", 40)
    p.put(q, [(-1.0, y1 - t, top - 2.0)], R=rotx(PI / 2))
    opvlak(p, circle(0, 0, .88, 40), (-1.0, y1 - t - .11, top - 2.0), (-1, 0, 0), (0, 0, 1), "bordlicht", "#fff4d8", 0)
    for k in range(12):
        a = k * PI / 6
        opvlak(p, circle(.76 * math.cos(a), .76 * math.sin(a), .035 if k % 3 else .06, 10), (-1.0, y1 - t - .11, top - 2.0), (-1, 0, 0), (0, 0, 1), "laknieuw", BLAUW, .006)
    for a, L_, w in ((1.2, .5, .03), (2.6, .68, .022)):
        d = np.array([math.cos(a), math.sin(a)]); n_ = np.array([-d[1], d[0]]) * w
        opvlak(p, np.array([-d * .1 - n_, d * L_ - n_, d * L_ + n_, -d * .1 + n_]), (-1.0, y1 - t - .11, top - 2.0), (-1, 0, 0), (0, 0, 1), "laknieuw", BLAUW, .010)
    # on the dark wall towards the suits: the great emblem of Westhaven: a paw in a ring of stars
    at = (hx + t + .03, 149.0, G + 4.4)
    opvlak(p, circle(0, 0, 2.3, 64), at, (0, -1, 0), (0, 0, 1), "laknieuw", BLAUW, 0)
    opvlak(p, circle(0, 0, 2.1, 64), at, (0, -1, 0), (0, 0, 1), "laknieuw", "#2f7fc4", .008)
    for q in poot(0, .1, 1.05):
        opvlak(p, q, at, (0, -1, 0), (0, 0, 1), "bordlicht", "#fff4d8", .016)
    for k in range(9):
        a = k * 2 * PI / 9 + PI / 2
        opvlak(p, ster(.24) + [1.75 * math.cos(a), 1.75 * math.sin(a)], at, (0, -1, 0), (0, 0, 1), "bordlicht", "#ffd24a", .016)
    p.box(hx + t, hx + t + .7, 135.6, 139.4, VLOER, VLOER + .95, "laknieuw", "#e4e8e8", .05)
    p.box(hx + t, hx + t + .75, 135.55, 139.45, VLOER + .95, VLOER + 1.0, "wood", "#d9b98f", .02)
    p.box(hx + t + .1, hx + t + .55, 135.8, 136.4, VLOER + 1.0, VLOER + 1.55, "laknieuw", ROOD, .05)
    for k in range(8):
        p.lathe([(.04, 0), (.045, .10), (.038, .10), (.034, .02), (.001, .02)], "gloss", KL[k % 6], 12, (hx + t + .25 + .22 * (k % 2), 136.8 + .2 * (k // 2), VLOER + 1.0))
    p.lathe([(.22, 0), (.24, .05), (.05, .05)], "gloss", "#f4f4ee", 24, (hx + t + .38, 138.6, VLOER + 1.0))
    for k in range(7):
        a = k * .9
        p.lathe([(.05, 0), (.06, .03), (.03, .05), (.001, .05)], "gloss", "#c98a4a", 12, (hx + t + .38 + .11 * math.cos(a), 138.6 + .11 * math.sin(a), VLOER + 1.05))
    return p


def pakken():
    """The room of the suits: seven lit niches along the north wall, lockers, a mirror with lamps, a bench, footprints; a door outside in the west."""
    p = Part()
    x0 = L.MC_X[0]
    y0, y1 = L.MC_Y
    hx, t = L.HALL_X0, L.WALL
    sx0, sx1 = x0 + t, hx
    H = VLOER + 3.4
    p.plate([(sx0, y0 + t), (sx1, y0 + t), (sx1, y1 - t), (sx0, y1 - t)], (), VLOER, 0, "laknieuw", "#d7dde0")
    for x in np.arange(sx0 + 1.2, sx1, 1.2):
        strook(p, x - .012, x + .012, y0 + t, y1 - t, VLOER + .003, "laknieuw", "#9aa5ae")
    for y in np.arange(y0 + 1.6, y1 - .4, 1.2):
        strook(p, sx0, sx1, y - .012, y + .012, VLOER + .003, "laknieuw", "#9aa5ae")
    # walls inside, seen from the room
    def binnen(a_, b_, gaten=(), col="#e8ecee"):
        a_, b_ = np.array(a_, float), np.array(b_, float)
        d = unit(b_ - a_)
        W_ = np.linalg.norm(b_ - a_)
        q = Part().plate([(0, VLOER), (W_, VLOER), (W_, H), (0, H)], [np.array(rect(*g)) for g in gaten], 0, 0, "laknieuw", col)
        o = np.cross((0, 0, 1), (*d, 0))[:2]
        for P_, T_, N_, U_, C_ in [c for l in q.pack().mats.values() for c in l]:
            PP = np.column_stack([a_[0] + d[0] * P_[:, 0], a_[1] + d[1] * P_[:, 0], P_[:, 1]])
            n = np.cross(PP[T_[0, 1]] - PP[T_[0, 0]], PP[T_[0, 2]] - PP[T_[0, 0]])
            T2 = T_ if n[0] * o[0] + n[1] * o[1] > 0 else T_[:, ::-1]
            p.add("laknieuw", PP, T2, np.broadcast_to(np.array([o[0], o[1], 0.]), (len(T2), 3, 3)), None, C_)
    wd, sd = L.WEST_DOOR, L.SUIT_DOOR
    binnen((sx0, y1), (sx0, y0), [(y1 - wd[1], y1 - wd[0], VLOER, VLOER + 3.0)])
    binnen((sx1, y1 - t), (sx0, y1 - t), [(sx1 - sd[1], sx1 - sd[0], VLOER, VLOER + 3.0)])
    binnen((sx1, y0), (sx1, y1), [(131.0 - y0, 135.0 - y0, VLOER, VLOER + 3.0)])
    binnen((sx0, y0 + t), (sx1, y0 + t), (), "#2f6f9e")
    p.box(sx0, sx1, y0 + t, y1 - t, H, H + .05, "laknieuw", "#eef0f1", 0)
    for x in (-26.0, -21.0, -16.0):
        for y in (138.0, 144.0, 150.0, 156.0):
            p.box(x - .8, x + .8, y - .12, y + .12, H - .05, H, "glow", rgb("#fff2d6", 1.), 0)
    # the niches (the suits themselves are hung by the game: IslandCast.cpp, seven hooks from x -29.3, 2.4 m apart, at y 131)
    n, w = 7, 2.4
    s0 = -29.3
    for i in range(n + 1):
        x = s0 + i * w
        p.box(x - .06, x + .06, y0 + t, y0 + 1.6, VLOER, VLOER + 2.95, "laknieuw", "#f2f4f4", .03)
    p.box(s0 - .06, s0 + n * w + .06, y0 + t, y0 + 1.65, VLOER + 2.95, VLOER + 3.15, "laknieuw", "#f2f4f4", .03)
    p.box(s0 - .06, s0 + n * w + .06, y0 + t, y0 + 1.6, VLOER, VLOER + .16, "laknieuw", "#40464c", .02)
    for i in range(n):
        x = s0 + (i + .5) * w
        p.box(x - w / 2 + .1, x + w / 2 - .1, y0 + 1.42, y0 + 1.52, VLOER + 2.90, VLOER + 2.94, "glow", rgb("#fff1d8", 1.), 0)
        p.cyl((x, y0 + .45, VLOER + 2.62), (x, y0 + 1.0, VLOER + 2.62), .03, "staal", "#c8ccd0", 8)
        p.cyl((x, y0 + 1.0, VLOER + 2.62), (x, y0 + 1.0, VLOER + 2.42), .025, "staal", "#c8ccd0", 8)
        q = [ster(.26), circle(0, 0, .22, 20), rrect(-.2, .2, -.2, .2, .04), poot(0, 0, .22)[0]][i % 4]
        opvlak(p, q, (x, y0 + 1.655, VLOER + 3.05 - .0), (-1, 0, 0) if False else (1, 0, 0), (0, 0, 1), "laknieuw", [ROOD, ZEE, "#35a84a", ZON][i % 4], .004) if False else None
        p.box(x - .30, x + .30, y0 + 1.62, y0 + 1.68, VLOER + 2.98, VLOER + 3.12, "laknieuw", [ROOD, ZEE, "#35a84a", ZON][i % 4], .02)
        p.lathe([(.16, 0), (.18, .22), (.16, .24)], "rubber", "#d9d9d4", 14, (x - .22, y0 + .9, VLOER + .16))
        p.lathe([(.16, 0), (.18, .22), (.16, .24)], "rubber", "#d9d9d4", 14, (x + .22, y0 + .9, VLOER + .16))
    # a rug with a yellow ring where he dresses
    z = VLOER + .008
    flatten(p, rrect(sx0 + .4, sx1 - .5, y0 + 1.9, y0 + 5.0, .4), z, "fabric", "#2f5d8a")
    lijn(p, circle(-21.0, y0 + 3.4, .95, 36), .16, z + .005, "fabric", ZON, loop=True)
    for s in (-1, 1):
        flatten(p, rrect(-21.0 + s * .24 - .12, -21.0 + s * .24 + .12, y0 + 3.1, y0 + 3.7, .12), z + .005, "fabric", "#f4f4ee")
    # lockers in the west on both sides of the door, a sticker and a grille on each, one stands open
    for ya, yb in ((133.4, 141.6), (148.4, 158.0)):
        p.box(sx0, x0 + 1.15, ya, yb, VLOER, VLOER + 2.2, "laknieuw", "#3f8fc8", .03)
        for k, y in enumerate(np.arange(ya + .05, yb - .6, .82)):
            p.box(x0 + 1.15, x0 + 1.18, y + .03, y + .78, VLOER + .1, VLOER + 2.12, "laknieuw", ["#2f7fc4", "#58b09c", "#f0b429"][k % 3], .015)
            p.box(x0 + 1.18, x0 + 1.22, y + .62, y + .68, VLOER + 1.0, VLOER + 1.22, "staal", "#c8ccd0", .01)
            for j in range(4):
                p.box(x0 + 1.18, x0 + 1.186, y + .2, y + .6, VLOER + 1.78 + .06 * j, VLOER + 1.80 + .06 * j, "laknieuw", "#1d2a3c", 0)
            opvlak(p, [ster(.13), circle(0, 0, .11, 16), poot(0, 0, .12)[0]][k % 3], (x0 + 1.186, y + .4, VLOER + 1.4), (0, -1, 0), (0, 0, 1), "laknieuw", "#ffffff", .003)
    # the mirror on the east wall with lamps round it, a bench before it, a scale for how tall he is
    X = sx1
    my0, my1 = 139.5, 146.5
    p.box(X - .10, X, my0 - .2, my1 + .2, VLOER + .45, VLOER + 2.85, "laknieuw", "#2b3440", .03)
    p.quad((X - .105, (my0 + my1) / 2, VLOER + 1.65), (0, 1, 0), (0, 0, 1), my1 - my0, 2.1, "darkglass", col=rgb("#c4d4de"))
    for y in np.arange(my0, my1 + .01, .5):
        for zz in (VLOER + .53, VLOER + 2.77):
            p.ball((X - .11, y, zz), .06, "glow", rgb("#fff0cc", 1.), 10, 5)
    for zz in np.arange(VLOER + .53, VLOER + 2.78, .448):
        for y in (my0 - .1, my1 + .1):
            p.ball((X - .11, y, zz), .06, "glow", rgb("#fff0cc", 1.), 10, 5)
    p.box(X - .03, X, 149.0, 149.8, VLOER, VLOER + 2.6, "laknieuw", "#f7f1e3", 0)
    for k in range(11):
        zz = VLOER + .6 + .18 * k
        p.box(X - .035, X - .03, 149.0, 149.0 + (.5 if k % 5 == 0 else .28), zz, zz + .02, "laknieuw", BLAUW, 0)
    q = Part().lathe([(.12, 0), (.16, .5), (.13, .9), (.10, 1.4), (.02, 1.62)], "laknieuw", WIT, 14)
    p.box(-22.0, -20.0, 148.0, 156.0, VLOER + .36, VLOER + .45, "wood", "#d9b98f", .03)
    for y in (149.0, 155.0):
        p.box(-21.6, -20.4, y - .2, y + .2, VLOER, VLOER + .36, "laknieuw", "#40464c", .02)
    for k, y in enumerate((149.6, 151.4, 153.2)):                             # helmets and gloves lie ready
        p.ball((-21.0, y, VLOER + .62), .19, "gloss", WIT, 18, 9)
        p.ball((-20.93, y + .02, VLOER + .63), .16, "goud", "#ffffff", 16, 8)
        p.box(-21.5, -21.3, y + .5, y + .75, VLOER + .45, VLOER + .52, "fabric", [ROOD, ZEE, ZON][k], .03)
    # a poster at the south door: how the seven suits go up. And an arrow to the control room
    write_on(p, "PAKKEN", (sx1 - 9.0, y1 - t - .01, VLOER + 2.5), (-1, 0, 0), (0, 0, 1), .5, .03, "laknieuw", BLAUW, FONT)
    lijn(p, [(-22.2, y1 - .6), (-22.2, 146), (-24.0, 145), (sx0 + .4, 145)], .14, VLOER + .006, "laknieuw", ZEE)
    lijn(p, [(-22.2, 146), (-18.6, 140), (-16.0, 133.6), (hx, 133.0)], .14, VLOER + .006, "laknieuw", ZEE)
    return p


# ------------------------------------------------------------ the assembly hall
def halbinnen():
    p = Part()
    x0, x1 = L.AH_X
    y0, y1 = L.AH_Y
    z1 = L.AH_ROOF
    a, b, high = L.AH_DOOR
    t = 1.0
    p.plate(rect(x0, x1, y0, y1), (), VLOER, 0, "grondhof")
    z = VLOER + .01
    S = "#7f8b94"
    # columns and beams against the walls, sheeting between them
    def wand(a_, b_, z0, zt, col):
        profielplaat(p, [a_, b_], z0, zt, "laknieuw", col, 1.2, .08)
    lo, hi = "#5d6d78", "#c6ced2"
    for z0, zt, col in ((VLOER, 10.0, lo), (10.0, z1, hi)):
        wand((x1 - t, y0 + t), (x0 + t, y0 + t), z0, zt, col)
        wand((x0 + t, y0 + t), (x0 + t, y1 - t), z0, zt, col)
        wand((x1 - t, y1 - t), (x1 - t, y0 + t), z0, zt, col)
        wand((a, y1 - t), (b, y1 - t), max(z0, high), zt, col) if zt > high else None
        wand((x0 + t, y1 - t), (a, y1 - t), z0, zt, col)
        wand((b, y1 - t), (x1 - t, y1 - t), z0, zt, col)
    for y in np.arange(y0 + 4, y1 - 2, 9.0):
        for x, s in ((x0 + t, 1), (x1 - t, -1)):
            p.box(x, x + s * .9, y - .4, y + .4, VLOER, z1, "lak", S, .05)
            for zz in np.arange(12, z1, 12.):
                p.box(x, x + s * .5, y - .7, y + .7, zz - .3, zz + .3, "lak", ZON, .03)
    for x in (-52., -40., -28., -2., 10., 22.):
        p.box(x - .4, x + .4, y0 + t, y0 + t + .8, VLOER, z1, "lak", S, .05)
    for zz in (24.0, 43.6, 58.0):
        for ya, yb, xa, xb in ((y0 + t, y0 + t + .5, x0 + t, x1 - t),):
            p.box(xa, xb, ya, yb, zz - .4, zz, "lak", S, .04)
        for x, s in ((x0 + t, 1), (x1 - t, -1)):
            p.box(x, x + s * .5, y0 + t, y1 - t, zz - .4, zz, "lak", S, .04)
    # the roof with trusses, lamps in rows, rails for the crane
    p.box(x0 + t, x1 - t, y0 + t, y1 - t, z1 - .06, z1, "laknieuw", "#9aa5ae", 0)
    for y in np.arange(y0 + 8.5, y1 - 2, 9.0):
        A, B = np.array([x0 + t, y, z1 - 3.2]), np.array([x1 - t, y, z1 - 3.2])
        s = np.linspace(0, 1, 23)[:, None]
        lo_, hi_ = A + (B - A) * s, A + (B - A) * s + [0, 0, 2.9]
        p.cyls([A, A + [0, 0, 2.9]], [B, B + [0, 0, 2.9]], .16, "lak", S, 10)
        p.cyls(lo_[:-1:2], hi_[1::2], .08, "lak", S, 8)
        p.cyls(hi_[1:-1:2], lo_[2::2], .08, "lak", S, 8)
    for x in (-45.0, -30., -15.0, 0., 15.0):
        for y in (-213.0, -198., -183.0):
            p.lathe([(.9, z1 - 4.4), (.5, z1 - 3.7), (.2, z1 - 3.4)], "laknieuw", "#40464c", 24, (x, y, 0))
            p.lathe([(.85, z1 - 4.38), (.001, z1 - 4.38)][::-1], "glow", rgb("#fff2d6", 1.), 24, (x, y, 0)) if False else p.cyl((x, y, z1 - 4.42), (x, y, z1 - 4.36), .82, "glow", rgb("#fff2d6", 1.), 24)
    for y in (-199.6, -196.4):
        ibeam(p, (x0 + t, y, z1 - 4.0), (x1 - t, y, z1 - 4.0), .9, .4, .06, "lak", ZON)
    # the stage with the next rocket: its lower part stands, sheets still open; scaffolds in rings round it
    px0, px1, py0, py1, top = L.PLATFORM
    cx, cy = (px0 + px1) / 2, (py0 + py1) / 2
    p.box(px0, px1, py0, py1, VLOER, top - .06, "lak", "#5b6670", .06)
    p.box(px0, px1, py0, py1, top - .06, top, "traanplaat", "#aab1b6", 0)
    for k in range(20):
        p.box(px0 + 1.2 * k, px0 + 1.2 * k + .6, py1 - .01, py1 + .015, top - .6, top - .12, "laknieuw", SAFETY if k % 2 else ZWART, 0)
    c = .1
    reling(p, [(cx - 1.6, py1 - c, top), (px0 + c, py1 - c, top), (px0 + c, py0 + c, top), (px1 - c, py0 + c, top), (px1 - c, py1 - c, top), (cx + 1.6, py1 - c, top)], 1.1, 1.5, "lak", SAFETY)
    trap(p, 0, VLOER, top, 2.8, .36, "lak", S, SAFETY, (cx, py1 + 8.0, 0), -PI / 2)
    p.put(romp(), [(cx, cy, top)])
    for zz in (12.0, 22.0, 32.0):
        for s in (-1, 1):
            a0, a1 = (-PI * .42, PI * .42) if s > 0 else (PI * .58, PI * 1.42)
            an = np.linspace(a0, a1, 18)
            In, Out = 4.7, 7.0
            o = np.r_[np.column_stack([Out * np.cos(an), Out * np.sin(an)]), np.column_stack([In * np.cos(an[::-1]), In * np.sin(an[::-1])])] + [cx, cy]
            p.prism(o, top + zz - .22, top + zz, "lak", "#e8e6dd")
            reling(p, np.column_stack([cx + (Out - .1) * np.cos(an), cy + (Out - .1) * np.sin(an), an * 0 + top + zz]), 1.1, 2.4, "lak", SAFETY)
            for w in (a0 + .15, a1 - .15, (a0 + a1) / 2):
                p.cyl((cx + 6.6 * math.cos(w), cy + 6.6 * math.sin(w), top), (cx + 6.6 * math.cos(w), cy + 6.6 * math.sin(w), top + zz), .12, "lak", "#d5452b", 10) if zz == 32.0 else None
    # two boosters on cradles
    sx0, sx1, ys = L.SPARE
    half = zijkant()
    f = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])                    # their nose to the west... laid along x, 20 m of it would not fit: at .52 of its size
    for k, y in enumerate(ys):
        p.put(half, [(sx0 + .1, y, VLOER + 3.1)], scale=.52, R=np.array([[0, 0, 1.0], [0, 1.0, 0], [-1.0, 0, 0]]))
        for x in (sx0 + 3, sx1 - 6):
            p.box(x - .3, x + .3, y - 1.7, y + 1.7, VLOER, VLOER + .35, "lak", ZON, .04)
            for s in (-1, 1):
                p.cyl((x, y + s * 1.4, VLOER + .3), (x, y + s * .85, VLOER + 2.2), .12, "lak", ZON, 10)
    # the gallery along the north wall, with a painted handrail and a look-out of glass
    gx0, gx1, gy0, gy1, gz = L.GALLERY
    p.box(gx0, gx1, gy0, gy1, gz - .5, gz - .02, "lak", "#5b6670", .04)
    p.box(gx0, gx1, gy0, gy1, gz - .02, gz, "traanplaat", "#aab1b6", 0)
    ibeam(p, (gx0, gy1 - .3, gz - .8), (gx1, gy1 - .3, gz - .8), .7, .4, .05, "lak", ZON)
    g0, g1 = L.SLIDE_AT[0] - 1.2, L.SLIDE_AT[0] + 1.2
    reling(p, [(L.HALL_LIFT[0] + 2.2, gy1 - c, gz), (g0, gy1 - c, gz)], 1.1, 1.8, "lak", SAFETY)
    reling(p, [(gx0 + .1, gy1 - c, gz), (L.HALL_LIFT[0] - 2.2, gy1 - c, gz)], 1.1, 1.8, "lak", SAFETY)
    reling(p, [(g1, gy1 - c, gz), (gx1, gy1 - c, gz)], 1.1, 1.8, "lak", SAFETY)
    for x in np.arange(gx0 + 6, gx1 - 4, 12.0):
        p.cyl((x, gy1 - .4, gz - .9), (x, y0 + t + .4, gz - 6.0), .16, "lak", S, 10)
    # the shaft of the lift: glass and a yellow frame
    lx, ly = L.HALL_LIFT
    for qx in (-1, 1):
        for qy in (-1, 1):
            p.box(lx + qx * 1.75 - .10, lx + qx * 1.75 + .10, ly + qy * 1.75 - .10, ly + qy * 1.75 + .10, VLOER, gz + 3.6, "lak", ZON, .02)
    for zz in np.arange(VLOER + 4, gz + 3.7, 4.0):
        for qx in (-1, 1):
            p.box(lx + qx * 1.75 - .08, lx + qx * 1.75 + .08, ly - 1.75, ly + 1.75, zz - .1, zz + .1, "lak", ZON, .01)
        p.box(lx - 1.75, lx + 1.75, ly - 1.83, ly - 1.67, zz - .1, zz + .1, "lak", ZON, .01)
    p.box(lx - 1.85, lx + 1.85, ly - 1.85, ly + 1.85, gz + 3.5, gz + 3.8, "lak", "#40464c", .04)
    # the plates that give the rocket another coat: a round of colour in the floor, a pot of paint and a brush beside each
    kleur = ["#f4f4ee", ROOD, ZON, "#35a84a", ZEE]
    for k, (qx, qy) in enumerate(L.COLOURS):
        flatten(p, circle(qx, qy, 1.55, 40), z, "lijnhof", "#2b3036")
        flatten(p, circle(qx, qy, 1.35, 40), z + .006, "glowpaint", rgb(kleur[k], .45))
        for q in poot(0, 0, .62):
            flatten(p, (q * [1, -1])[::-1] + [qx, qy], z + .012, "laknieuw", "#ffffff" if k else BLAUW)
        c_ = (qx + 1.9, qy - 1.4, VLOER)
        p.lathe([(.42, 0), (.46, .9), (.40, .9), (.38, .78), (.001, .78)], "laknieuw", "#c9cfd1", 24, c_)
        p.lathe([(.445, .2), (.455, .6)], "laknieuw", kleur[k], 24, c_)
        p.lathe([(.38, .79), (.001, .80)][::-1], "gloss", kleur[k], 24, c_) if False else p.cyl((c_[0], c_[1], c_[2] + .77), (c_[0], c_[1], c_[2] + .80), .385, "gloss", kleur[k], 24)
        p.cyl((c_[0] + .1, c_[1], c_[2] + .75), (c_[0] + .5, c_[1] - .1, c_[2] + 1.5), .035, "wood", "#d9b98f", 8)
    # benches with tools, stacks of sheets, engines on trolleys, barrels, a painted way to walk
    rng = np.random.default_rng(12)
    for k in range(4):
        x, y = -56.0, -212.0 + 9.0 * k
        p.box(x - .9, x + .9, y - 2.6, y + 2.6, VLOER + .85, VLOER + .95, "wood", "#b98d62", .02)
        for sx in (-.75, .75):
            for sy in (-2.4, 2.4):
                p.box(x + sx - .06, x + sx + .06, y + sy - .06, y + sy + .06, VLOER, VLOER + .85, "lak", S, .01)
        p.box(x - .8, x + .8, y + .4, y + 2.3, VLOER + .1, VLOER + .8, "lak", ROOD, .04)
        for j in range(3):
            p.box(x + .8, x + .82, y + .5, y + 2.2, VLOER + .16 + .22 * j, VLOER + .34 + .22 * j, "lak", "#b83a24", .01)
        for j in range(7):
            q = (x + rng.uniform(-.6, .6), y + rng.uniform(-2.3, 2.3), VLOER + .95)
            w = j % 3
            if w == 0:
                p.box(q[0] - .25, q[0] + .25, q[1] - .03, q[1] + .03, q[2], q[2] + .03, "staal", "#c8ccd0", .01, rotz(rng.uniform(0, 3)))
            elif w == 1:
                p.lathe([(.08, 0), (.08, .2), (.05, .22)], "laknieuw", KL[rng.integers(6)], 12, q)
            else:
                p.box(q[0] - .16, q[0] + .16, q[1] - .11, q[1] + .11, q[2], q[2] + .16, "laknieuw", KL[rng.integers(6)], .02, rotz(rng.uniform(0, 3)))
    from vlucht import motor
    for k, (x, y) in enumerate(((10.0, -187.0), (15.0, -187.0), (-50.0, -176.6))):
        q = Part()
        motor(q, 0, 0, .82, 2.6)
        p.put(q, [(x, y, VLOER + .75)])
        p.box(x - 1.1, x + 1.1, y - 1.1, y + 1.1, VLOER + .45, VLOER + .75, "lak", ZON, .05)
        for sx in (-.85, .85):
            for sy in (-.85, .85):
                p.cyl((x + sx - .09, y + sy, VLOER + .22), (x + sx + .09, y + sy, VLOER + .22), .22, "rubber", "#1d2023", 16)
    for k in range(9):
        x, y = -36.0 + 1.1 * (k % 3), -224.0 + 1.1 * (k // 3)
        p.lathe([(.42, 0), (.44, .1), (.42, .2), (.42, .5), (.44, .55), (.42, .6), (.42, 1.0), (.40, 1.04), (.001, 1.02)], "lakroest", [ZEE, ROOD, ZON][k % 3], 20, (x, y, VLOER))
    for s in (-1, 1):
        lijn(p, [(x0 + 3, y1 - 13.5 + s * 1.1), (x1 - 4, y1 - 13.5 + s * 1.1)], .12, z, "lijnhof", "#f4f4ee")
    for x in np.arange(x0 + 8, x1 - 6, 7.0):
        for s in (-1, 1):
            flatten(p, rrect(x - .36, x + .36, y1 - 13.5 + s * .24 - .13, y1 - 13.5 + s * .24 + .13, .12), z, "lijnhof", "#f4f4ee")
    lijn(p, [(a + 1, y1 - 1), (a + 1, py1 + 9), (b - 1, py1 + 9), (b - 1, y1 - 1)], .3, z, "lijnhof", SAFETY)
    cijfers(p, "NIET ROEPEN, WEL ZINGEN", -44.0, -183.0, z, .9, "lijnhof", "#f4f4ee", 0.) if False else None
    # a flag of Westhaven that hangs from the roof beams, eighteen metres long
    q = Part()
    P = np.array([[(-58.6 + .25 * math.sin(v * 5), -205.0 + 13.0 * u, 62.0 - 18.0 * v) for v in np.linspace(0, 1, 13)] for u in np.linspace(0, 1, 13)])
    col = np.zeros((12, 12, 4), F)
    for i in range(12):
        for j in range(12):
            col[i, j] = rgb(BLAUW if j < 4 else "#f4f4ee" if j < 8 else ZEE)
    p.sheet(P, "fabric", col, None, True, two=True)
    at = np.array([-58.2, -198.5, 53.0])
    for q in poot(0, 0, 3.0):
        opvlak(p, q, at, (0, -1, 0), (0, 0, 1), "laknieuw", ZON, .0)
    return p


def glijbaan():
    """The great slide from the gallery: an open tube that winds three times round a pole; stars on its inside."""
    p = Part()
    line = np.array(L.SLIDE, float)
    r = .95
    a = np.linspace(-PI * 1.10, PI * .10, 15)
    prof = np.column_stack([r * np.cos(a), r * np.sin(a) + r - .06])
    n = len(line)
    col = np.zeros((n - 1, 14, 4), F)
    kl = [rgb(c) for c in (ROOD, "#f28a2a", ZON, "#35a84a", ZEE, "#6f3fa8")]
    for i in range(n - 1):
        for j in range(14):
            col[i, j] = kl[(i // 4) % 6] if j not in (6, 7) else rgb("#f7f1e3")
    fr = make_frames(line, False, np.array([0, 0, 1.0]))
    Rn, Un = fr
    P = line[:, None] + Rn[:, None] * prof[None, :, :1] + Un[:, None] * prof[None, :, 1:]
    p.sheet(P, "gloss", col, None, True, flip=False)
    n_ = line[:, None] + Rn[:, None] * (prof[None, :, :1] * 1.06) + Un[:, None] * ((prof[None, :, 1:] - r) * 1.06 + r - .0)
    p.sheet(n_, "laknieuw", "#e8e6dd", None, True, flip=True)
    for j in (0, 14):
        p.pipe(P[:, j], .07, "laknieuw", ZON, 10)
    cx = L.SLIDE_AT[0]
    cy = L.GALLERY[3] + 1.2 + 6.0
    p.cyl((cx, cy, VLOER), (cx, cy, L.GALLERY[4] + 1.5), .42, "lak", "#d5452b", 24)
    p.lathe([(1.4, 0), (1.4, .3), (.5, .6)], "beton", "#c9c6bc", 28, (cx, cy, VLOER))
    p.ball((cx, cy, L.GALLERY[4] + 2.0), .8, "glowpaint", rgb("#ffd24a", .8), 24, 12)
    for i in range(6, n - 4, 5):
        q = line[i] + np.array([0, 0, -.12])
        p.cyl((cx, cy, q[2] - .5), q, .09, "lak", "#d5452b", 10)
    # a soft mat at the end, a gate of stars at the top
    e = line[-1]
    p.box(e[0] - .6, e[0] + 3.4, e[1] - 1.5, e[1] + 1.5, VLOER, VLOER + .18, "fabric", ZEE, .06)
    g = L.GALLERY
    for s in (-1, 1):
        p.cyl((cx + s * 1.15, g[3] - .5, g[4]), (cx + s * 1.15, g[3] - .5, g[4] + 2.7), .08, "laknieuw", ZON, 12)
    t = np.linspace(0, PI, 17)
    p.pipe(np.column_stack([cx + 1.15 * np.cos(t), t * 0 + g[3] - .5, g[4] + 2.7 + .8 * np.sin(t)]), .08, "laknieuw", ZON, 12)
    for k, u in enumerate((-.7, 0, .7)):
        opvlak(p, ster(.30), (cx + u, g[3] - .62, g[4] + 2.95 + (.25 if k == 1 else 0)), (-1, 0, 0), (0, 0, 1), "bordlicht", "#ffd24a", 0)
        opvlak(p, ster(.30), (cx + u, g[3] - .60, g[4] + 2.95 + (.25 if k == 1 else 0)), (1, 0, 0), (0, 0, 1), "bordlicht", "#ffd24a", 0)
    return p


def kraan_():
    """The crane under the roof: its beam runs along the rails (x), a hook hangs in the middle. Origin: 6 m under the roof."""
    p = Part()
    for s in (-1, 1):
        p.box(-1.4, 1.4, s * 1.6 - .25, s * 1.6 + .25, 2.55, 3.2, "lak", ZON, .05)
        for x in (-1.0, 1.0):
            p.cyl((x, s * 1.6 - .12, 2.55), (x, s * 1.6 + .12, 2.55), .26, "staal", "#53585d", 18)
    p.box(-1.0, 1.0, -1.6, 1.6, 1.6, 2.4, "lak", ZON, .06)
    p.cyl((0, -.7, 1.5), (0, .7, 1.5), .5, "staal", "#6d7378", 24)
    for y in (-.3, .3):
        p.cyl((0, y, -6.0), (0, y, 1.4), .03, "staal", "#2b3036", 8)
    p.box(-.3, .3, -.5, .5, -6.9, -5.9, "lak", ZON, .08)
    t = np.linspace(-PI * .6, PI * .9, 18)
    p.pipe(np.column_stack([t * 0, .42 * np.cos(t), -7.5 + .42 * np.sin(t)]), .10, "staal", "#aeb4b8", 12)
    return p


def lift():
    """The cage of a lift: a floor, a roof, wire on three sides, a lamp; one gets in from the west (its front looks along -x in the tower, turned by the plan)."""
    p = Part()
    h = 1.55
    p.box(-h, h, -h, h, -.12, 0, "traanplaat", "#aab1b6", .02)
    p.box(-h, h, -h, h, 2.8, 2.95, "lak", ZON, .04)
    for x in (-h + .06, h - .06):
        for y in (-h + .06, h - .06):
            p.box(x - .06, x + .06, y - .06, y + .06, 0, 2.8, "lak", ZON, .01)
    for a, b in (((-h, -h), (-h, h)), ((-h, -h), (h, -h)), ((-h, h), (h, h))):
        a, b = np.array(a, float), np.array(b, float)
        for z in (1.0, .5, 2.0):
            p.cyl((*a, z), (*b, z), .025, "lak", ZON, 8)
        P = np.array([[(*a, .05), (*a, 2.75)], [(*b, .05), (*b, 2.75)]], float)
        p.sheet(P, "gaas", "#c9ced2", np.array([[(0, 0), (0, 2.7)], [(2 * h, 0), (2 * h, 2.7)]]), False)
    p.box(-.5, .5, -.12, .12, 2.74, 2.80, "glow", rgb("#fff2d6", 1.), 0)
    p.box(-.35, .05, h - .14, h - .04, 1.05, 1.5, "laknieuw", "#e4e8e8", .02)
    for k in range(2):
        p.ball((-.24 + .18 * k, h - .15, 1.28), .05, "bordlicht", ["#46d36a", "#ff4a2e"][k], 12, 6)
    return p


def haldeur():
    """The great door: thirty metres wide, it goes up. Origin in the middle of its foot; its width runs along x."""
    p = Part()
    a, b, high = L.AH_DOOR
    w, H = b - a, high - VLOER
    n = 11
    for k in range(n):
        z0, z1 = H * k / n, H * (k + 1) / n
        p.box(-w / 2, w / 2, -.22, .22, z0 + .02, z1 - .02, "laknieuw", "#c9d2d6" if k % 2 else "#dbe2e4", .04)
        p.box(-w / 2, w / 2, .22, .32, z0 + .2, z0 + .5, "laknieuw", "#8a9aa4", .03)
        p.box(-w / 2, w / 2, -.32, -.22, z0 + .2, z0 + .5, "laknieuw", "#8a9aa4", .03)
        for s in (-1, 1):
            for j in range(3):
                x = s * (3.4 + 4.6 * j)
                if k in (2, 5, 8):
                    p.box(x - 1.0, x + 1.0, -.24, .24, z0 + 1.6, z1 - 1.2, "darkglass", "#6f8ea3", 0)
    for k in range(30):
        x = -w / 2 + k
        for y, f in ((.225, 1), (-.225, -1)):
            opvlak(p, [(0, 0), (.5, 0), (1.0, .9), (.5, .9)], (x if f > 0 else x + 1.0, y, .06), (f, 0, 0), (0, 0, 1), "laknieuw", SAFETY if k % 1 == 0 else ZWART, .006)
    opvlak(p, circle(0, 0, 7.4, 64), (0, .33, 30.0), (1, 0, 0), (0, 0, 1), "laknieuw", BLAUW, .0)
    for q in poot(0, .6, 4.0):
        opvlak(p, q, (0, .33, 30.0), (1, 0, 0), (0, 0, 1), "laknieuw", "#f4f4ee", .03)
    write_on(p, "RUPS RIJDT UIT", (0, .24, 6.0), (1, 0, 0), (0, 0, 1), 1.6, .04, "laknieuw", BLAUW, FONT)
    return p


def deur():
    """A sliding door of glass in a frame, one metre wide along y; the game makes it as wide as it has to be. It slides along +y."""
    p = Part()
    p.box(-.05, .05, -.5, .5, 0, .12, "laknieuw", "#40464c", 0)
    p.box(-.05, .05, -.5, .5, 2.88, 3.0, "laknieuw", "#40464c", 0)
    for y in (-.5, .47):
        p.box(-.05, .05, y, y + .03, .12, 2.88, "laknieuw", "#40464c", 0)
    p.box(-.02, .02, -.47, .47, .12, 2.88, "glass", "#cfe4ec", 0)
    for x in (-.026, .026):
        p.box(min(x, x * .9), max(x, x * .9), -.47, .47, 1.2, 1.34, "laknieuw", "#f4f4ee", 0)
    return p


loose("gaas", "glass", "LanceerDeur", "LanceerZaal", "LanceerPakken")
bouw = lambda: dict(LanceerZaal=zaal, LanceerPakken=pakken, LanceerHalBinnen=halbinnen, LanceerGlijbaan=glijbaan, LanceerKraan=kraan_, LanceerLift=lift, LanceerHalDeur=haldeur, LanceerDeur=deur)


def foto(obs, out, put):
    for n in ("LanceerZaal", "LanceerPakken", "LanceerHalBinnen", "LanceerGlijbaan"):
        if n in obs:
            put(n, 0, 0)
    if "LanceerKraan" in obs:
        put("LanceerKraan", -15, -198, L.AH_ROOF - 6)
    if "LanceerLift" in obs:
        put("LanceerLift", *L.HALL_LIFT, VLOER, PI / 2)
    if "LanceerHalDeur" in obs:
        put("LanceerHalDeur", -15, -80, VLOER)
    stage(0)
    def licht(x, y, z, e, r=.4):
        bpy.ops.object.light_add(type="POINT", location=(x, -y, z))
        bpy.context.object.data.energy = e
        bpy.context.object.data.shadow_soft_size = r
    for x in (-6., 8., 22.):
        for y in (136., 150.):
            licht(x, y, L.MC_ROOF - 1.2, 380)
    for y in (134., 146., 156.):
        licht(-21., y, VLOER + 3.0, 200)
    for x in (-45., -15., 15.):
        for y in (-213., -183.):
            licht(x, y, L.AH_ROOF - 6, 30000, 2.)
            licht(x, y, 20., 6000, 2.)
    beeld(out / "h1.png", (2, 158, 6.6), (12, 134, 5.4), 18)
    beeld(out / "h2.png", (9, 139.4, 4.9), (9, 133, 4.3), 22)
    beeld(out / "h3.png", (4, 141, 5.6), (29, 146, 7), 20)
    beeld(out / "h4.png", (-14, 146, 4.8), (-24, 132, 4.4), 20)
    beeld(out / "h5.png", (-40, -172, 5), (-14, -204, 24), 16, (900, 1000))
    beeld(out / "h6.png", (6, -221, 45), (24, -214, 38), 18)
    beeld(out / "h7.png", (0, -172.5, 4.8), (12, -200, 7), 20)
    beeld(out / "h8.png", (-15, -30, 9), (-15, -80, 28), 22)
    beeld(out / "h9.png", (22, 137, 4.9), (21, 131, 4.5), 20)


if __name__ == "__main__":
    go(bouw(), foto)
