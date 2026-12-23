"""More houses for the islands: a pagoda with a dragon for a slide, a glass house full of flowers, yurts on the steppe, a lodge with a baby
elephant, boats to live in, a row of beach cabins. Same rules as verre.py: metres, front at y = 0, everything that looks solid has a box."""
import math
from berg import *
from bouw import *
from villa import laarzen
from oever import goot, glij, liftbaan
from berg2 import telescoop
from water import meeuw
from verre import GRAS, HOUT, RIET, kegel, lampion, paal, planken, touw, touwleuning, vacht, vuurpot, zitkussen, hangmat, kano
from verre2 import bankje, krulldak, palm_, kruik

ROOD, GOUD = "#c8302f", "#e8b93a"


def ringmuur(g, cx, cy, R, deur, half, top, n=11, dik=.26):
    """Boxes for a round wall you can walk into: open for `half` metres on either side of the angle deur (towards the street)."""
    dx = cx + R * math.cos(deur)
    for k in range(n):
        x0, x1 = cx - R + 2 * R * k / n, cx - R + 2 * R * (k + 1) / n
        m0, m1 = min(abs(x0 - cx), abs(x1 - cx)), max(abs(x0 - cx), abs(x1 - cx))
        yo = math.sqrt(max(.15, R * R - ((m0 + m1) / 2) ** 2))
        yi = math.sqrt(max(0., (R - dik) ** 2 - m1 ** 2)) if m1 < R - dik else 0.
        for s in (-1, 1):
            stuk = [(x0, x1)] if s < 0 else [v for v in ((x0, min(x1, dx - half)), (max(x0, dx + half), x1)) if v[1] - v[0] > .03]
            for u, v in stuk:
                a, b = sorted((cy + s * yi, cy + s * yo))
                g.doos(u, v, a, b, top)


# ------------------------------------------------------------------ 1: the pagoda
def drakenkop(p, at, yaw, s=1.):
    """The head of a kind dragon, its mouth wide open: whoever slides comes out over its tongue. +y is where it looks."""
    q = Part()
    gr, gd, buik = "#2f9f5a", "#1f7f48", "#ffd76a"
    ell(q, (0, -1.15, 2.20), (1.18, 1.45, .82), gr, "gloss", 26, 16)
    ell(q, (0, .45, 2.02), (.88, 1.15, .46), gr, "gloss", 24, 14)
    ell(q, (0, .30, 1.72), (.80, 1.05, .22), "#e86a7a", "gloss", 20, 8)
    for e in (-1, 1):
        ell(q, (e * 1.02, -1.35, 1.15), (.34, .75, 1.10), gr, "gloss", 14, 12)
        ell(q, (e * .98, -.30, .42), (.20, 1.25, .26), gd, "gloss", 14, 9)
        ell(q, (e * .42, 1.32, 2.30), (.22, .24, .18), gr, "gloss", 12, 8)
        q.ball((e * .42, 1.52, 2.32), .085, "gloss", "#17301f", 9, 6)
        ell(q, (e * .60, -.55, 2.92), (.40, .38, .42), "#ffffff", "gloss", 18, 12)
        ell(q, (e * .60, -.24, 2.94), (.20, .11, .24), "#1f64b0", "gloss", 14, 9)
        ell(q, (e * .60, -.16, 2.96), (.11, .06, .14), "#14161c", "gloss", 12, 8)
        q.ball((e * .60 + .07, -.10, 3.05), .045, "glowpaint", rgb("#ffffff", .1), 7, 5)
        ell(q, (e * .60, -.62, 3.10), (.43, .40, .30), gd, "gloss", 16, 9, R=rotx(-.25))
        q.pipe(curve([(e * .55, -1.35, 2.85), (e * .85, -1.95, 3.55), (e * .75, -2.7, 3.95), (e * 1.05, -3.2, 4.45)], 14), .13, "gloss", GOUD, 8)
        q.pipe(curve([(e * .80, -1.85, 3.40), (e * 1.20, -2.2, 3.75), (e * 1.35, -2.4, 4.15)], 8), .085, "gloss", GOUD, 7)
        q.pipe(curve([(e * .55, 1.35, 2.10), (e * 1.25, 1.65, 2.35), (e * 1.75, 1.25, 1.85), (e * 2.25, 1.45, 2.05)], 16), .045, "gloss", GOUD, 6)      # whiskers
        for k in range(5):                                 # a mane like flames
            a = -.2 + k * .42
            u = np.array([math.cos(a), 0, math.sin(a)])
            c = np.array([e * .95, -1.85, 1.75])
            t_ = c + np.array([e * u[0] * 1.35, -.95, u[2] * 1.35])
            q.cyl(tuple(c), tuple(t_), .26, "gloss", ("#ff7a2e", "#ffc52e", "#e8362f")[k % 3], 8, .01)
        for k in range(4):                                 # small round teeth
            ell(q, (e * (.70 - .10 * k), .35 + k * .30, 1.58), (.075, .075, .13), "#fffaf0", "gloss", 9, 7)
    for k in range(4):
        q.cyl((0, -.9 - k * .55, 2.95 - .12 * k), (0, -1.25 - k * .55, 3.40 - .12 * k), .20, "gloss", "#ffc52e", 7, .01)
    ell(q, (0, .72, .24), (.42, .95, .055), "#f0506a", "gloss", 18, 6)
    for k in range(5):
        t = -1.0 + k * .5
        q.cyl((t * .45, .95 - abs(t) * .4, 1.52), (t * .5, .80 - abs(t) * .4, .98 + abs(t) * .18), .09, "gloss", "#ffc52e", 6, .01) if False else None
    p.put(q, [at], yaw, s)


def pagode1():
    """Five red roofs above each other. A lift goes up to the bell; down goes the dragon that lies wound round the whole tower."""
    w, d = 20.8, 17.2
    g = Gebouw("Pagode1", w, d, 921)
    g.voet = None
    p, rng = g.p, g.rng
    M = np.array([-2.0, -8.6])
    zb, S = .90, 3.05
    half = (3.3, 3.0, 2.7, 2.4, 2.1)
    # a terrace of stone with a stair and two lanterns
    b = 5.3
    plaat(p, rechthoek(M[0] - b, M[0] + b, M[1] + b, M[1] - b), -DIEP, zb - .12, "blok", "#b8b2a4")
    plaat(p, rechthoek(M[0] - b - .12, M[0] + b + .12, M[1] + b + .12, M[1] - b - .12), zb - .12, zb, "stone", "#d8d2c4")
    g.doos(M[0] - b, M[0] + b, M[1] - b, M[1] + b, zb, 0, True)
    for k in range(3):
        z = zb * (3 - k) / 4
        p.box(M[0] - 1.5, M[0] + 1.5, M[1] + b + .10, M[1] + b + .10 + .36 * (k + 1), -DIEP if k == 2 else -.2, z, "stone", tone("#d8d2c4", .97 - .02 * k), .02)
        g.doos(M[0] - 1.5, M[0] + 1.5, M[1] + b, M[1] + b + .10 + .36 * (k + 1), z, 0, True)
    for s in (-1, 1):
        x, y = M[0] + s * 2.1, M[1] + b - .35
        p.box(x - .22, x + .22, y - .22, y + .22, zb, zb + .9, "stone", "#c4beb0", .03)
        p.box(x - .20, x + .20, y - .20, y + .20, zb + .9, zb + 1.3, "glow", rgb("#ffd9a0", .25), .02)
        p.lathe([(.42, 0), (.30, .12), (.08, .26), (0, .42)], "stone", "#b8b2a4", 4, (x, y, zb + 1.3), 20, turn=(PI / 4, PI / 4 + 2 * PI))
        g.doos(x - .25, x + .25, y - .25, y + .25, zb + 1.6, zb)
    # storeys: red posts, white fields, paper windows that glow; a roof between each and the next
    for k, h in enumerate(half):
        z = zb + S * k
        top = k == 4
        if not top:
            for kant in range(4):
                q = Part()
                deur = k == 0 and kant == 0
                n = 3
                for j in range(n + 1):
                    x = -h + .12 + (2 * h - .24) * j / n
                    q.cyl((x, 0, 0), (x, 0, S - .1), .13, "gloss", ROOD, 12)
                    q.lathe([(.19, 0), (.19, .10), (.14, .14)], "stone", "#d8d2c4", 12, (x, 0, 0)) if k == 0 else None
                    q.box(x - .10, x + .10, .0, .45, S - .55, S - .40, "wood", GOUD, .02)
                    q.box(x - .28, x + .28, .16, .30, S - .40, S - .28, "wood", "#2f7f6a", .02)
                for j in range(n):
                    a, c = -h + .25 + (2 * h - .24) * j / n, -h + .0 + (2 * h - .24) * (j + 1) / n
                    if deur and j == 1:
                        voordeur(q, (a + c) / 2, c - a - .1, .02, 2.15, "#2f7f6a", -.12, licht=False, dubbel=True, trim=ROOD)
                        q.box(a, c, -.10, .0, 2.2, S - .1, "stuc", "#fff6e6", 0)
                        continue
                    q.box(a, c, -.12, -.02, 0, S - .1, "stuc", "#fff6e6", 0)
                    q.quad(((a + c) / 2, -.005, 1.40), RIGHT, UP, c - a - .30, 1.30, "glowpaint", (0, 0, 1, 1), rgb("#ffe6b0", .35))
                    for i in range(4):
                        x = a + .15 + (c - a - .30) * i / 3
                        q.box(x - .02, x + .02, -.02, .03, .72, 2.08, "wood", "#7a2a22", 0)
                    for i in range(4):
                        zz = .75 + 1.30 * i / 3
                        q.box(a + .13, c - .13, -.02, .03, zz - .02, zz + .02, "wood", "#7a2a22", 0)
                q.box(-h, h, -.06, .10, S - .28, S - .05, "wood", ROOD, .02)
                q.box(-h, h, -.06, .10, .0 if not deur else S - .5, .16 if not deur else S - .3, "wood", ROOD, .02)
                yaw = -PI / 2 * kant
                n_ = np.array([math.sin(-yaw) if False else [0, 1, 0, -1][kant], [1, 0, -1, 0][kant]], float)
                p.put(bak(q), [(M[0] + n_[0] * h, M[1] + n_[1] * h, z)], yaw)
        hn = half[min(4, k + 1)]
        if not top:
            krulldak(p, M[0] - h, M[0] + h, M[1] - h, M[1] + h, z + S - .25, 1.15, 1.35, "#2f8f80", "leisteen", .55, ROOD)
            p.box(M[0] - hn - .06, M[0] + hn + .06, M[1] - hn - .06, M[1] + hn + .06, z + S - .3, z + S + .04, "wood", ROOD, 0)
            g.doos(M[0] - h - 1.0, M[0] + h + 1.0, M[1] - h - 1.0, M[1] + h + 1.0, z + S + .12, z + S - .30, True) if k < 3 else None
            for sx in (-1, 1):                             # little bells at the corners
                for sy in (-1, 1):
                    x, y = M[0] + sx * (h + 1.25), M[1] + sy * (h + 1.25)
                    p.cyl((x, y, z + S + .18), (x, y, z + S - .12), .012, "steel", "#6a7278", 5)
                    p.lathe([(.11, 0), (.09, .10), (.03, .18), (0, .19)], "gloss", GOUD, 10, (x, y, z + S - .30))
    h0 = half[0]
    g.doos(M[0] - h0, M[0] + h0, M[1] - h0, M[1] + h0, zb + S, zb)
    # the fifth floor: an open room with a gallery and a big bell
    z5 = zb + S * 4 + .55
    r5 = 3.35
    g.doos(M[0] - 2.6, M[0] + 2.6, M[1] - 2.6, M[1] + 2.6, z5 - .3, zb + S)
    plaat(p, rechthoek(M[0] - r5, M[0] + r5, M[1] + r5, M[1] - r5), z5 - .22, z5 - .06, "wood", ROOD)
    planken(p, M[0] - r5 + .06, M[0] + r5 - .06, M[1] - r5 + .06, M[1] + r5 - .06, z5, rng, "x")
    g.doos(M[0] - r5, M[0] + r5, M[1] - r5, M[1] + r5, z5, z5 - .3, True)
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = M[0] + sx * 2.1, M[1] + sy * 2.1
            p.cyl((x, y, z5), (x, y, z5 + 3.0), .15, "gloss", ROOD, 12)
            g.doos(x - .16, x + .16, y - .16, y + .16, z5 + 3.0, z5)
    for a in (M[1] - 2.1, M[1] + 2.1):
        p.box(M[0] - 2.4, M[0] + 2.4, a - .10, a + .10, z5 + 2.72, z5 + 2.95, "wood", ROOD, .02)
    for a in (M[0] - 2.1, M[0], M[0] + 2.1):
        p.box(a - .10, a + .10, M[1] - 2.4, M[1] + 2.4, z5 + 2.72, z5 + 2.95, "wood", ROOD, .02)
    krulldak(p, M[0] - 2.1, M[0] + 2.1, M[1] - 2.1, M[1] + 2.1, z5 + 2.95, 2.1, 1.6, "#2f8f80", "leisteen", .6, ROOD)
    p.plate(rechthoek(M[0] - 3.4, M[0] + 3.4, M[1] + 3.4, M[1] - 3.4), (), z5 + 2.97, .04, "wood", "#8a4a34")
    zt = z5 + 5.05
    p.cyl((M[0], M[1], zt - .4), (M[0], M[1], zt + 2.3), .06, "gloss", GOUD, 8)
    for k in range(6):
        p.lathe([(.34 - k * .04, 0), (.38 - k * .04, .05), (.34 - k * .04, .10)], "gloss", GOUD, 18, (M[0], M[1], zt + .25 + k * .28))
    p.ball((M[0], M[1], zt + 2.35), .17, "glow", rgb("#ffe08a", .3), 12, 8)
    p.lathe([(.62, 0), (.60, .10), (.50, .35), (.46, .85), (.30, 1.10), (.08, 1.16), (0, 1.16)], "gloss", "#b8863a", 26, (M[0], M[1], z5 + 1.25))
    p.lathe([(.635, 0), (.65, .04), (.635, .08)], "gloss", "#e8c26a", 26, (M[0], M[1], z5 + 1.30))
    p.cyl((M[0], M[1], z5 + 2.38), (M[0], M[1], z5 + 2.75), .04, "steel", "#5a636a", 6)
    p.cyl((M[0] + .85, M[1], z5 + 1.65), (M[0] + 2.0, M[1], z5 + 1.65), .10, "wood", "#c8935a", 10)
    for x in (M[0] + 1.1, M[0] + 1.75):
        p.cyl((x, M[1], z5 + 1.7), (x, M[1], z5 + 2.75), .015, "fabric", "#e9dcc0", 5)
    g.doos(M[0] - .55, M[0] + .55, M[1] - .55, M[1] + .55, z5 + 2.4, z5 + 1.2)
    telescoop(p, M[0] - 2.75, M[1] - 2.75, z5, PI * .75, 1.)
    # the lift at the right, with a bridge to the fifth floor
    lx, ly = M[0] + 10.25, M[1] + .3
    ym = M[1] - 3.2
    liftbaan(g, lx, ly, z5, ym, 6.1, ROOD)
    bx = lx - 1.5
    planken(p, M[0] + r5 - .02, bx + .02, ym, ly - 1.45, z5, rng, "y")
    p.box(M[0] + r5, bx, ym, ly - 1.45, z5 - .2, z5 - .07, "wood", ROOD, .02)
    g.doos(M[0] + r5 - .05, bx + .05, ym, ly - 1.32, z5, z5 - .3, True)
    hek = lambda a, c: (leuning(p, np.array([a, c]), z5, 1.0, ROOD, False, .22, "gloss"), g.doos(min(a[0], c[0]) - .05, max(a[0], c[0]) + .05, min(a[1], c[1]) - .05, max(a[1], c[1]) + .05, z5 + 1.0, z5))
    hek((M[0] + r5, ym), (lx + 1.45, ym)), hek((lx + 1.45, ym), (lx + 1.45, ly - 1.3)), hek((M[0] + r5, ly - 1.4), (bx, ly - 1.4))
    e = r5 - .06
    t_start = -.42                                         # the dragon's tail begins at the gallery in front, left of the middle
    hek((M[0] + e, ly - 1.4), (M[0] + e, M[1] + e)), hek((M[0] + e, M[1] + e), (M[0] + .55, M[1] + e)), hek((M[0] - 1.05, M[1] + e), (M[0] - e, M[1] + e)), hek((M[0] - e, M[1] + e), (M[0] - e, M[1] - e))
    hek((M[0] - e, M[1] - e), (M[0] + e, M[1] - e)), hek((M[0] + e, M[1] - e), (M[0] + e, ym))
    # the dragon: one and three quarter turns, from the front of the gallery to the foot of the terrace
    q0 = lambda t, r: M + r * np.array([math.cos(t), math.sin(t)])
    tg, turns = PI / 2 + .55, 2 * PI * 1.70
    n, P = 80, [(M[0] - .25, M[1] + 2.75, z5 + .40), (M[0] - .30, M[1] + 3.9, z5 + .22), (M[0] - 1.1, M[1] + 5.4, z5 - .15)]
    for k in range(n + 1):
        u = k / n
        r = min(7.45, 6.3 + 1.3 * min(1., u * 9))
        P.append((*q0(tg + turns * u, r), z5 - .60 - (z5 - .60 - 1.05) * u ** .97))
    P += [(M[0] + 7.42, M[1] + 2.9, .72), (M[0] + 7.35, M[1] + 4.4, .46), (M[0] + 7.30, M[1] + 5.9, .34)]
    l = buig(P, 210)
    # at the end straight on, out of the mouth
    goot(p, l, .60, "#2f9f5a", "#ffcf3a", grond=lambda x, y: zb if max(abs(x - M[0]), abs(y - M[1])) < b else 0.)
    glij(g, l, 56)
    t = np.gradient(l, axis=0)
    zij = unit(np.column_stack([-t[:, 1], t[:, 0], np.zeros(len(t))]))
    s_ = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l, axis=0), axis=1))])
    for v in np.arange(1.2, s_[-1] - 1.6, .62):            # its back: spikes along both sides, small and big by turns
        k = int(np.searchsorted(s_, v))
        for e_ in (-1, 1):
            a = l[k] + zij[k] * e_ * .70 + [0, 0, .62]
            groot = .34 if int(v / .62) % 2 else .22
            p.cyl(tuple(a), tuple(a + zij[k] * e_ * groot * .7 + [0, 0, groot]), .13, "gloss", ("#ff7a2e", "#ffc52e")[int(v / .62) % 2], 5, .01)
    for v in np.arange(.9, s_[-1] - 1., .9):               # rings of scales below
        k = int(np.searchsorted(s_, v))
        a = np.linspace(-PI * .93, -PI * .07, 9)
        p.pipe([tuple(l[k] + [0, 0, .60] + zij[k] * .69 * math.cos(x) + np.array([0, 0, .69 * math.sin(x)])) for x in a], .045, "gloss", "#7fd06a", 5)
    for v in (s_[-1] * .30, s_[-1] * .72, s_[-1] * .93):   # its paws hold on to a golden ball
        k = int(np.searchsorted(s_, v))
        a = l[k] + zij[k] * -.85 + [0, 0, .25]
        c = a + zij[k] * -.45 + [0, 0, -.75]
        p.pipe(curve([tuple(a), tuple(a + zij[k] * -.5 + [0, 0, -.1]), tuple(c)], 8), .17, "gloss", "#2f9f5a", 9)
        for j in (-1, 0, 1):
            f = unit(t[k]) * j * .18
            p.cyl(tuple(c + f * .5), tuple(c + f + [0, 0, -.30]), .08, "gloss", "#fff3d6", 6, .01)
    staart = [tuple(np.array(P[0]) + v) for v in ((.75, -.1, .5), (1.15, .35, 1.0), (1.05, .95, 1.5), (.65, 1.0, 1.85))]
    p.pipe(curve([(M[0] + .42, M[1] + 3.35, z5 + .75)] + staart, 16), .16, "gloss", "#2f9f5a", 9) if False else None
    yaw = math.atan2(t[-1][1], t[-1][0]) - PI / 2
    kop = l[-1] - unit(t[-1]) * 1.05
    drakenkop(p, (float(kop[0]), float(kop[1]), .0), yaw, 1.)
    # lanterns from the corners of the terrace, a cherry in a pot, koi flags
    for sx in (-1, 1):
        x = M[0] + sx * (b - .5)
        paal(p, x, M[1] + b - .5, zb, zb + 2.6, .07, "#7a2a22")
        lampion(p, x, M[1] + b - .5, zb + 2.75, "#ff6a3a", .24, .0)
        g.lamp(x, M[1] + b - .5, zb + 2.6, 150., "#ffb070")
    vlag = Part()
    for k, c in enumerate(("#e8362f", "#2f7fd0", "#ffc52e")):
        P_ = [[(1.5 * u + .08, .05 * math.sin(u * 7 + k) + r * math.cos(a), -k * .62 + r * math.sin(a)) for a in np.linspace(0, 2 * PI, 9)] for u, r in ((0, .16), (.25, .20), (.6, .17), (.9, .07), (1.05, .17))]
        vlag.sheet(np.array(P_), "fabric", c, None, two=True)
    p.cyl((M[0] - b + .3, M[1] + b - 1.6, zb), (M[0] - b + .3, M[1] + b - 1.6, zb + 5.2), .05, "gloss", GOUD, 8)
    p.put(vlag, [(M[0] - b + .3, M[1] + b - 1.6, zb + 4.9)], .5)
    g.lamp(M[0], M[1] + 3.0, z5 + 2.4, 260., "#ffc070")
    g.lamp(float(kop[0]), float(kop[1]) + 1.5, 2.2, 160., "#ffe0a0")
    g.top = (float(M[0]) - 2.9, float(M[1]), z5, 0.)
    g.grond = []
    stoep(g, M[0] - 2.4, M[0] + 2.4, M[1] + b + .7, M[1] + b + 2.4), stoep(g, 6.5, 9.9, -10.0, -5.9)
    g.deuren = [(M[0], M[1] + b + 2.4, 3.6, 0.), (8.2, -5.9, 2.6, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 2: the glass house
def vlinder(p, at, yaw, c, s=1.):
    q = Part()
    ell(q, (0, 0, 0), (.02, .09, .02), "#2a2024", "gloss", 7, 5)
    for e in (-1, 1):
        R = roty(-e * .55)
        for (x, y, a, b_), col in (((.13, .05, .13, .09), c), ((.10, -.08, .09, .075), tone(c, .8))):
            ell(q, tuple(R @ np.array([e * x, y, .02])), (a, b_, .006), col, "glowpaint", 12, 4, R=R)
    p.put(q, [at], yaw, s)


def reuzenbloem(p, x, y, z, h, r, c, hart, rng):
    """A flower as high as a man."""
    a = rng.uniform(0, 6)
    top = (x + .12 * math.cos(a), y + .12 * math.sin(a), z + h)
    p.pipe(curve([(x, y, z), (x - .06 * math.cos(a), y, z + h * .5), top], 8), .045, "leaf", "#5c9a38", 7)
    for k in range(3):
        b, zz = a + k * 2.1, z + h * (.25 + .18 * k)
        ell(p, (x + .28 * math.cos(b), y + .28 * math.sin(b), zz), (.32, .10, .02), GRAS[k % 3], "leaf", 10, 4, R=rotz(b) @ roty(-.4))
    R = rotx(-.65)
    for k in range(9):
        b = k * 2 * PI / 9
        ell(p, tuple(np.array(top) + R @ np.array([r * .62 * math.cos(b), r * .62 * math.sin(b), .03])), (r * .48, r * .24, .03), tone(c, 1. + .06 * (k % 2)), "fabric", 10, 5, R=R @ rotz(b))
    ell(p, tuple(np.array(top) + R @ np.array([0, 0, .06])), (r * .34, r * .34, .10), hart, "fabric", 12, 7, R=R)


def kas1():
    """A white glass house with a round dome. It is full of flowers that are taller than he is, butterflies, a fountain and a sleepy parrot."""
    w, d = 14.4, 9.4
    g = Gebouw("Kas1", w, d, 922)
    g.voet = None
    p, rng = g.p, g.rng
    wit, voet_ = "#ffffff", BRICKS["rood"]
    cy, R = -5.0, 3.55
    z = .10
    # a plinth of brick, the floor of tiles
    plaat(p, rechthoek(-6.9, 6.9, cy + 2.5, cy - 2.5), -DIEP, z, "stone", "#d8d2c4")
    plaat(p, cirkel(0, cy, R + .15, 40), -DIEP, z + .004, "stone", "#d8d2c4")
    p.plate(cirkel(0, cy, R - .1, 40), (), z + .012, 0., "stone", "#e9e2d2")
    for k in range(12):
        a = k * PI / 6
        o = np.array([(.55 * math.cos(a), cy + .55 * math.sin(a)), ((R - .5) * math.cos(a - .10), cy + (R - .5) * math.sin(a - .10)), ((R - .5) * math.cos(a + .10), cy + (R - .5) * math.sin(a + .10))])
        p.plate(o, (), z + .018, 0., "stone", ("#c86a4a", "#7fb0a4")[k % 2])
    # wings left and right: a low wall and glass in white frames, a round roof
    V, Hw = 2.35, 2.5
    for s in (-1, 1):
        x0, x1 = s * 3.0, s * 6.8
        lo, hi = min(x0, x1), max(x0, x1)
        for y in (cy - V, cy + V):
            p.box(lo, hi, y - .12, y + .12, -DIEP, .75, "baksteen", voet_, .0)
            p.box(lo, hi, y - .16, y + .16, .75, .83, "stone", "#e9e2d2", .012)
            g.doos(lo, hi, y - .13, y + .13, Hw)
        p.box(x1 - .12, x1 + .12, cy - V - .12, cy + V + .12, -DIEP, .75, "baksteen", voet_, 0)
        p.box(x1 - .16, x1 + .16, cy - V - .16, cy + V + .16, .75, .83, "stone", "#e9e2d2", .012)
        g.doos(x1 - .13, x1 + .13, cy - V, cy + V, Hw + 1.6)
        A = np.linspace(0, PI, 13)
        rond_ = [(cy + V * math.cos(a), Hw + 1.75 * math.sin(a)) for a in A]
        for k in range(7):
            x = x0 + (x1 - x0) * k / 6
            p.pipe([(x, cy + V, .8)] + [(x, y, zz) for y, zz in rond_] + [(x, cy - V, .8)], .045 if k % 3 else .07, "gloss", wit, 6)
        for a in range(0, 13, 2):
            y, zz = rond_[a]
            p.cyl((x0, y, zz), (x1, y, zz), .03 if a not in (0, 12) else .06, "gloss", wit, 6)
        for zz in (1.35, 1.95):
            for y in (cy - V, cy + V):
                p.cyl((x0, y, zz), (x1, y, zz), .022, "gloss", wit, 5)
        for y in np.linspace(cy - V, cy + V, 7)[1:-1]:     # the end
            p.cyl((x1, y, .8), (x1, y, Hw + 1.75 * math.sqrt(max(0, 1 - ((y - cy) / V) ** 2))), .03, "gloss", wit, 6)
        for zz in (1.6, 2.5):
            p.cyl((x1, cy - V, zz), (x1, cy + V, zz), .03, "gloss", wit, 6)
        p.pipe([(x0 + (x1 - x0) * u, cy, Hw + 1.80 + .16) for u in np.linspace(0, 1, 13)], .03, "gloss", wit, 5)
        for k in range(9):
            x = x0 + (x1 - x0) * (k + .5) / 9
            p.cyl((x, cy, Hw + 1.74), (x, cy, Hw + 2.12), .02, "gloss", GOUD, 5), p.ball((x, cy, Hw + 2.14), .035, "gloss", GOUD, 6, 4)
    # the dome over the middle
    deur = PI / 2
    hd = math.asin(1.05 / R)
    H = 3.1
    n = 24
    for k in range(n):
        a = deur + hd + (2 * PI - 2 * hd) * k / (n - 1)
        c, s = math.cos(a), math.sin(a)
        zijkant = abs(s) < .62                             # where the wings join it is open below
        laag = .8 if not zijkant else 2.6
        p.pipe([(R * c, cy + R * s, laag), (R * c, cy + R * s, H)] + [(R * math.cos(b) * c, cy + R * math.cos(b) * s, H + 2.9 * math.sin(b)) for b in np.linspace(.12, PI / 2 - .10, 8)], .05 if k % 3 == 0 else .032, "gloss", wit, 6)
        if k < n - 1 and not zijkant:
            a2 = deur + hd + (2 * PI - 2 * hd) * (k + 1) / (n - 1)
            m_ = (a + a2) / 2
            L = 2 * R * math.sin((a2 - a) / 2)
            q = Part()
            q.box(-L / 2 - .02, L / 2 + .02, -.12, .12, -DIEP, .75, "baksteen", voet_, 0), q.box(-L / 2 - .03, L / 2 + .03, -.16, .16, .75, .83, "stone", "#e9e2d2", 0)
            p.put(bak(q), [(R * math.cos(m_), cy + R * math.sin(m_), 0)], m_ - PI / 2)
    for zz, r in ((H, R), (H + .02, R + .04)) + tuple((H + 2.9 * math.sin(b), R * math.cos(b)) for b in (.42, .80, 1.15)):
        p.pipe([(r * math.cos(a), cy + r * math.sin(a), zz) for a in np.linspace(0, 2 * PI, 41)[:-1]], .055 if r >= R else .028, "gloss", wit, 6, loop=True)
    for zz in (1.35, 2.0):
        p.pipe([(R * math.cos(a), cy + R * math.sin(a), zz) for a in np.linspace(deur + hd, deur + 1.55, 8)], .024, "gloss", wit, 5) if False else None
    p.lathe([(.55, 0), (.55, .55), (.62, .60), (.50, .66), (.36, .98), (.10, 1.15), (0, 1.5)], "gloss", wit, 16, (0, cy, H + 2.78))
    p.ball((0, cy, H + 4.35), .11, "gloss", GOUD, 10, 7)
    # the porch: an arch with a sun of glass, its doors wide open
    yv = cy + math.sqrt(R * R - 1.05 ** 2)
    for y in (yv - .1, -.25):
        p.pipe([(-1.1, y, 0)] + [(1.1 * math.cos(a), y, 2.25 + .95 * math.sin(a)) for a in np.linspace(PI, 0, 13)] + [(1.1, y, 0)], .075, "gloss", wit, 7)
    for a in np.linspace(PI, 0, 9):
        p.cyl((1.1 * math.cos(a), yv - .1, 2.25 + .95 * math.sin(a)), (1.1 * math.cos(a), -.25, 2.25 + .95 * math.sin(a)), .035, "gloss", wit, 6)
    for k in range(1, 8):
        a = PI * k / 8
        p.cyl((.30 * math.cos(a), -.25, 2.25 + .28 * math.sin(a)), (1.05 * math.cos(a), -.25, 2.25 + .90 * math.sin(a)), .028, "gloss", GOUD, 6)
    p.pipe([(.30 * math.cos(a), -.25, 2.25 + .28 * math.sin(a)) for a in np.linspace(0, PI, 9)], .03, "gloss", GOUD, 6)
    p.box(-1.1, 1.1, -.29, -.21, 2.20, 2.29, "gloss", wit, .01)
    p.box(-1.1, 1.1, yv - .1, -.2, -DIEP, z, "stone", "#d8d2c4", 0)
    for s in (-1, 1):
        q = Part()
        for a, b_ in ((0, .06), (.94, 1.0)):
            q.box(a, b_, -.03, .03, .05, 2.15, "gloss", wit, .008)
        for zz in (.05, .75, 1.45, 2.09):
            q.box(0, 1.0, -.03, .03, zz, zz + .06, "gloss", wit, .008)
        q.box(.06, .94, -.02, .02, .11, .75, "gloss", "#7fb0a4", 0)
        q.box(.86, .92, .03, .09, 1.0, 1.2, "gloss", GOUD, .01)
        p.put(q, [(s * 1.12, -.22, 0)], (PI / 2 - .25) if s > 0 else (PI / 2 + .25))
        g.doos(min(s * 1.05, s * 1.32), max(s * 1.05, s * 1.32), yv - .1, -.2, 2.2)
        p.lathe([(.26, 0), (.34, .42), (.38, .46), (.38, .54), (0, .54)], "gloss", "#c86a4a", 14, (s * 1.9, -.7, 0))
        boompje(p, s * 1.9, -.7, .5, .55, .9, rng, LOOF[1])
        g.doos(s * 1.9 - .3, s * 1.9 + .3, -1.0, -.4, .9)
    # a fountain, and round it a jungle of flowers
    p.lathe([(1.0, 0), (1.06, .36), (1.12, .40), (1.04, .46), (.94, .38)], "stone", "#e9e2d2", 26, (0, cy, z))
    p.lathe([(.95, .34), (0, .34)], "glow", rgb("#58d0ee", .5), 26, (0, cy, z))
    p.lathe([(.16, .2), (.12, .9), (.46, 1.02), (.50, 1.08), (.08, 1.04), (.07, 1.5), (.20, 1.55), (0, 1.62)], "stone", "#f4efe2", 18, (0, cy, z))
    for k in range(10):
        a = k * PI / 5
        p.pipe([(.18 * math.cos(a) * (1 + 4.2 * u), cy + .18 * math.sin(a) * (1 + 4.2 * u), z + 1.60 + .55 * u - 1.75 * u * u) for u in np.linspace(0, 1, 8)], .016, "glowpaint", rgb("#d8f4ff", .35), 5)
    g.binnen += [(-1.0, 1.0, cy - 1.0, cy + 1.0, 0., .5, False)]
    kl = (("#ff5f8f", "#ffd23f"), ("#ffc52e", "#8a4a2a"), ("#8a5bd0", "#ffe08a"), ("#ff7a2e", "#7a2f3a"), ("#ffffff", "#ffc52e"), ("#3f8fe0", "#fff0b0"))
    for k in range(9):
        a = PI + .30 + k * (PI - .6) / 8
        x, y = 2.75 * math.cos(a), cy + 2.75 * math.sin(a)
        reuzenbloem(p, x, y, z, rng.uniform(1.6, 2.7), rng.uniform(.42, .62), *kl[k % 6], rng)
        groen(p, (x - .45, y - .35, z), (x + .45, y + .35, z + .7), 40, rng, .2, LOOF[k % 3])
    for s in (-1, 1):
        palm_(p, s * 5.9, cy - 1.0, z, 2.6, rng)
        for k in range(6):
            x, y = s * (3.7 + .55 * k), cy + (1.75 if k % 2 else -1.75)
            reuzenbloem(p, x, y, z + .3, rng.uniform(.9, 1.7), rng.uniform(.3, .46), *kl[(k + (s > 0) * 3) % 6], rng)
        for y in (cy - 1.75, cy + 1.75):
            p.box(min(s * 3.3, s * 6.6), max(s * 3.3, s * 6.6), y - .42, y + .42, z, z + .42, "wood", HOUT[1], .02)
            p.box(min(s * 3.35, s * 6.55), max(s * 3.35, s * 6.55), y - .36, y + .36, z + .42, z + .45, "stuc", "#5f452f", 0)
            groen(p, (min(s * 3.4, s * 6.5), y - .3, z + .42), (max(s * 3.4, s * 6.5), y + .3, z + .85), 130, rng, .16, LOOF[2])
            g.binnen += [(min(s * 3.3, s * 6.6), max(s * 3.3, s * 6.6), y - .42, y + .42, 0., z + .45, False)]
    for k in range(16):
        a, r = k * 2.4, .9 + 2.0 * ((k * .37) % 1)
        vlinder(p, (r * math.cos(a), cy + r * math.sin(a), 1.7 + 2.6 * ((k * .61) % 1)), a, ("#ff8a2e", "#3f8fe0", "#ffd23f", "#ff5f8f", "#8fe06a")[k % 5], 1.35)
    q = Part()                                             # a parrot on a ring
    q.pipe([(.34 * math.cos(a), 0, .34 * math.sin(a)) for a in np.linspace(0, 2 * PI, 21)[:-1]], .02, "gloss", GOUD, 6, loop=True)
    ell(q, (0, 0, -.10), (.10, .11, .20), "#e8362f", "fabric", 12, 9), q.ball((0, .02, .14), .105, "fabric", "#e8362f", 12, 8)
    ell(q, (0, .12, .13), (.03, .06, .055), "#2b2b34", "gloss", 8, 6)
    for e in (-1, 1):
        ell(q, (e * .10, -.02, -.12), (.03, .09, .19), "#2f7fd0", "fabric", 9, 7)
        q.ball((e * .075, .085, .18), .02, "gloss", "#ffffff", 6, 4)
    ell(q, (0, -.03, -.42), (.045, .02, .22), "#ffc52e", "fabric", 8, 6)
    p.cyl((1.4, cy + 1.6, H + 1.2), (1.4, cy + 1.6, 2.75), .012, "steel", "#8a9298", 5)
    p.put(q, [(1.4, cy + 1.6, 2.42)], .3)
    # the wall of the dome where it stands on the ground; in the wings it goes on inside
    for k in range(16):
        a = k * 2 * PI / 16 + PI / 16
        c, s = math.cos(a), math.sin(a)
        if abs(s) > .66 and not (s > 0 and abs(R * c) < 1.35):
            x, y = R * c, cy + R * s
            g.doos(x - .62, x + .62, y - .30, y + .30, H)
    p.box(-.02, .02, cy - .02, cy + .02, H + 2.4, H + 2.8, "gloss", wit, 0)
    lampion(p, 0, cy + 1.9, 3.1, "#ffe6b0", .22, .6), lampion(p, 0, cy - 1.9, 3.1, "#ffe6b0", .22, .6)
    g.lamp(0, cy + 1.2, 3.0, 340., "#ffe6b0"), g.lamp(-5.0, cy, 2.6, 200., "#e6ffd0"), g.lamp(5.0, cy, 2.6, 200., "#e6ffd0")
    g.doos(-R * .7, R * .7, cy - R * .7, cy + R * .7, H + 2.6, H + .3)
    g.zalen.append((0., yv, z, 0., 5.0, 2 * R - .9, 3.0, 2.0, 1))
    g.grond = []
    stoep(g, -2.7, 2.7, -1.75, .6)
    g.doos(-6.9, 6.9, -7.6, -2.4, .02, 0., True), g.doos(-2.7, 2.7, -8.9, -1.6, .02, 0., True)
    g.deuren = [(0., .6, 3.4, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 3: yurts
def kameel(p, x, y, z, yaw=0., s=1., col="#c89a62", dek="#c8302f"):
    """A camel with two humps, standing, a rug between them."""
    q = Part()
    ell(q, (0, 0, 1.25), (.36, .80, .42), col, "fabric", 18, 12)
    for v in (-.36, .34):
        ell(q, (0, v, 1.72), (.24, .27, .34), tone(col, .96), "fabric", 14, 10)
        ell(q, (0, v, 1.98), (.13, .15, .12), tone(col, .72), "fabric", 10, 7)
    q.pipe(curve([(0, .62, 1.25), (0, 1.02, 1.12), (0, 1.22, 1.45), (0, 1.26, 1.92)], 12), .165, "fabric", col, 11)
    ell(q, (0, 1.10, 1.02), (.15, .22, .17), tone(col, .72), "fabric", 10, 7)
    ell(q, (0, 1.42, 2.06), (.125, .28, .135), col, "fabric", 14, 9, R=rotx(-.15))
    ell(q, (0, 1.64, 1.99), (.115, .12, .10), tone(col, 1.12), "fabric", 12, 8)
    ell(q, (0, 1.22, 2.21), (.10, .12, .09), tone(col, .72), "fabric", 9, 6)
    for e in (-1, 1):
        q.ball((e * .108, 1.40, 2.13), .034, "gloss", "#1c1614", 8, 5)
        ell(q, (e * .108, 1.40, 2.165), (.045, .055, .02), tone(col, .8), "fabric", 8, 4)
        ell(q, (e * .13, 1.18, 2.22), (.03, .05, .06), col, "fabric", 7, 5)
        q.ball((e * .045, 1.755, 2.02), .015, "gloss", "#3a2a24", 6, 4)
        for v in (-.52, .50):
            q.pipe(curve([(e * .20, v, 1.15), (e * .22, v + .03, .62), (e * .22, v, .10)], 8), .082, "fabric", col, 8)
            ell(q, (e * .22, v + .05, .07), (.11, .15, .07), tone(col, .8), "fabric", 10, 6)
    q.pipe(curve([(0, -.78, 1.35), (0, -.92, 1.05), (0, -.90, .78)], 7), .03, "fabric", col, 6)
    P = np.array([[(r * math.sin(a), v, 1.23 + r * math.cos(a) * 1.05) for a in np.linspace(-1.75, 1.75, 11)] for v, r in ((-.16, .455), (0, .44), (.16, .455))])
    q.sheet(P, "fabric", dek, None, two=True)
    for v in (-.15, .15):
        q.pipe([(.465 * math.sin(a), v, 1.23 + .465 * 1.05 * math.cos(a)) for a in np.linspace(-1.75, 1.75, 11)], .022, "fabric", "#ffc52e", 5)
    p.put(q, [(x, y, z)], yaw, s)


def yurt(p, g, cx, cy, R, deur, kleur, rng, seed=0):
    """A round tent of white felt with coloured bands, an orange door frame, inside a stove, chests and carpets."""
    H, h = 1.95, 1.35
    half = .62
    hd = math.asin(half / R)
    a = np.linspace(deur + hd, deur - hd + 2 * PI, 44)
    P = lambda r, z: [(cx + r * math.cos(t), cy + r * math.sin(t), z) for t in a]
    vilt = "#f4eedf"
    plooi = lambda t: 1 + .010 * math.sin(t * 22)
    p.sheet(np.array([[(cx + r * plooi(t) * math.cos(t), cy + r * plooi(t) * math.sin(t), z) for t in a] for z, r in ((-.3, R + .02), (.5, R + .03), (1.2, R + .02), (H, R))]), "fabric", vilt, None, flip=True)
    p.sheet(np.array([P(R - .12, 0), P(R - .12, H)]), "glowpaint", rgb("#e8c890", .18), None, flip=False)
    for t in np.linspace(deur + hd, deur - hd + 2 * PI, 30):       # the lattice inside
        for e in (-1, 1):
            u = t + e * .22
            if deur + hd < u < deur - hd + 2 * PI:
                p.cyl((cx + (R - .15) * math.cos(t), cy + (R - .15) * math.sin(t), .05), (cx + (R - .15) * math.cos(u), cy + (R - .15) * math.sin(u), H - .02), .018, "wood", "#c8502e", 4)
    for z0, z1, c in ((.02, .20, kleur), (1.02, 1.22, kleur), (1.09, 1.15, "#ffd23f"), (H - .16, H + .02, kleur)):
        o = .055 if c == kleur else .066
        p.sheet(np.array([P(R + o, z0), P(R + o, z1)]), "fabric", c, None, two=True)
    for k in range(18):                                    # a border of diamonds
        t = deur + hd + (2 * PI - 2 * hd) * (k + .5) / 18
        q = Part()
        upright(q, np.array([(-.17, 0), (0, -.20), (.17, 0), (0, .20)]), (), .0, .012, "fabric", ("#2f7fd0", "#ffc52e", kleur)[k % 3])
        p.put(bak(q), [(cx + (R + .075) * math.cos(t), cy + (R + .075) * math.sin(t), .62)], t - PI / 2)
    # the roof: felt that hangs over the wall, ropes, a ring of smoke
    b = np.linspace(0, 2 * PI, 45)
    prof = [(R + .16, H - .22), (R + .18, H - .02), (R * .72, H + h * .48), (R * .42, H + h * .82), (.52, H + h)]
    p.sheet(np.array([[(cx + r * math.cos(t) * (1 + .008 * math.sin(t * 16)), cy + r * math.sin(t) * (1 + .008 * math.sin(t * 16)), z) for t in b] for r, z in prof]), "fabric", vilt, None, flip=True)
    p.sheet(np.array([[(cx + r * math.cos(t), cy + r * math.sin(t), z - .10) for t in b] for r, z in prof]), "glowpaint", rgb("#f0d8a4", .2), None, flip=False)
    for k in range(16):                                    # roof poles inside, ropes outside
        t = k * PI / 8 + .1
        c, s = math.cos(t), math.sin(t)
        p.pipe([(cx + r * c, cy + r * s, z - .14) for r, z in prof[1:]], .026, "wood", "#c8502e", 5)
        if k % 2:
            p.pipe([(cx + r * 1.004 * c, cy + r * 1.004 * s, z + .015) for r, z in prof], .014, "fabric", "#8a6a44", 5)
    p.pipe([(cx + .52 * math.cos(t), cy + .52 * math.sin(t), H + h) for t in b[:-1]], .07, "wood", "#c8502e", 7, loop=True)
    for t in (0, PI / 2):
        p.pipe([(cx + .52 * u * math.cos(t), cy + .52 * u * math.sin(t), H + h + .16 * (1 - u * u)) for u in np.linspace(-1, 1, 7)], .03, "wood", "#ffc52e", 6)
    for t0, c in ((.0, kleur), (.0, "#ffd23f")):
        rr = R * .74 if c == kleur else R * .70
        zz = H + h * (.455 if c == kleur else .50)
        p.sheet(np.array([[(cx + (r_ + .02) * math.cos(t), cy + (r_ + .02) * math.sin(t), z_ + .035) for t in b] for r_, z_ in ((rr, zz), (rr - .10, zz + .055))]), "fabric", c, None, two=True)
    # the door: a frame in orange with painted knots, two leaves that stand open
    m = np.array([cx + R * math.cos(deur), cy + R * math.sin(deur)])
    q = Part()
    for e in (-1, 1):
        q.box(e * half - .09, e * half + .09, -.12, .14, 0, 1.86, "gloss", "#ff7a2e", .015)
        for k in range(4):
            q.ball((e * half, .15, .3 + k * .42), .055, "gloss", ("#2f7fd0", "#ffd23f")[k % 2], 9, 6)
        l_ = Part()
        l_.box(0, .52, -.025, .025, .06, 1.72, "gloss", "#ff8a3d", .01)
        for z0 in (.18, .72, 1.26):
            l_.box(.07, .45, -.032, .032, z0, z0 + .36, "gloss", "#2f7fd0", .01)
            for e2 in (-1, 1):
                l_.ball((.26, e2 * .034, z0 + .18), .075, "gloss", "#ffd23f", 10, 6)
        q.put(l_, [(e * (half - .03), .10, 0)], PI / 2 - e * .32)
    q.box(-half - .12, half + .12, -.12, .16, 1.76, 1.95, "gloss", "#ff7a2e", .015)
    q.box(-half, half, -.4, .30, -.02, .05, "wood", "#c8502e", .01)
    p.put(bak(q), [(m[0], m[1], 0)], deur - PI / 2)
    # inside
    p.plate(cirkel(cx, cy, R - .13, 32), (), .045, 0., "wood", "#c8935a")
    for r, c in ((1.55, "#a8302a"), (1.35, "#ffc52e"), (1.22, "#1f5f8a"), (.8, "#fff0d0"), (.62, "#a8302a")):
        p.plate(cirkel(cx, cy, min(r, R - .5), 28), (), .05 + .004 * (1.6 - r), 0., "fabric", c)
    p.cyl((cx, cy, .05), (cx, cy, .62), .24, "steel", "#4a4f58", 14), p.cyl((cx, cy, .62), (cx, cy, .67), .28, "steel", "#3a3f46", 14)
    p.cyl((cx + .05, cy, .66), (cx + .05, cy, H + h + .75), .07, "steel", "#5a636a", 9)
    p.box(cx - .11, cx + .11, cy + .20, cy + .255, .22, .42, "glow", rgb("#ff8a2e", .1), .0)
    p.lathe([(.05, 0), (.15, .04), (.16, .14), (.07, .22), (0, .24)], "gloss", "#e8b93a", 12, (cx - .06, cy, .67))
    for k, (u, c) in enumerate(((PI + .75, "#ff7a2e"), (2 * PI - .75, "#2f7fd0"))):
        t = u + (deur - PI / 2)
        x, y = cx + (R - .62) * math.cos(t), cy + (R - .62) * math.sin(t)
        q = Part()
        q.box(-.55, .55, -.24, .24, 0, .50, "gloss", c, .02), q.box(-.58, .58, -.27, .27, .50, .56, "gloss", "#ffd23f", .015)
        for e in (-.28, .28):
            q.box(e - .18, e + .18, .24, .25, .10, .40, "gloss", "#fff0d0", 0)
            q.ball((e, .252, .25), .07, "gloss", "#e8362f", 9, 5)
        q.box(-.50, .50, -.22, .22, .56, .70, "fabric", ("#c8302f", "#ffc52e")[k], .05), q.box(-.46, .46, -.2, .2, .70, .82, "fabric", ("#2f9fb0", "#8a5bd0")[k], .05)
        p.put(q, [(x, y, .05)], t + PI / 2)
    t = deur + PI
    q = Part()                                             # a bed with a tiger rug
    q.box(-.85, .85, -.38, .38, 0, .34, "gloss", "#ff7a2e", .02), q.box(-.80, .80, -.34, .34, .34, .48, "fabric", "#2f7fd0", .05)
    for e in range(5):
        q.box(-.70 + e * .32, -.58 + e * .32, -.342, .342, .345, .49, "fabric", "#ffc52e", .03)
    q.box(-.82, -.45, -.28, .28, .46, .60, "fabric", "#fff6e6", .05)
    p.put(q, [(cx + (R - .62) * math.cos(t), cy + (R - .62) * math.sin(t), .05)], t + PI / 2)
    ringmuur(g, cx, cy, R, deur, half, H + .3)
    g.doos(cx - R * .72, cx + R * .72, cy - R * .72, cy + R * .72, H + h * .55, H + .32, True)
    g.binnen += [(cx - R + .2, cx + R - .2, cy - R + .2, cy + R - .2, -.6, .05, True), (cx - .27, cx + .27, cy - .27, cy + .27, 0., .7, False)]
    g.lamp(cx, cy + .5, 1.5, 200., "#ffb060")


def yurt1():
    """Two white round tents, a camel with two humps, flags on a rope, a kettle over the fire and a horse of wood to rock on."""
    w, d = 12.6, 9.4
    g = Gebouw("Yurt1", w, d, 923)
    g.voet = None
    p, rng = g.p, g.rng
    c1, c2 = (-2.7, -5.4), (3.35, -6.5)
    yurt(p, g, *c1, 2.75, PI / 2 + .02, "#c8302f", rng)
    yurt(p, g, *c2, 2.15, PI / 2 + .28, "#1f64b0", rng, 1)
    kameel(p, 4.6, -1.9, 0, -.9, 1.1)
    g.doos(3.9, 5.7, -2.6, -1.2, 1.7)
    kameel(p, 6.0, -3.6, 0, 2.3, .62, "#dcb27a", "#2f7fd0")
    # flags on ropes from a high pole
    paal(p, .55, -3.1, 0, 5.0, .08, "#c8502e")
    p.ball((.55, -3.1, 5.05), .16, "gloss", GOUD, 12, 8)
    g.doos(.45, .65, -3.2, -3.0, 4.)
    for e, (x, y, z) in enumerate(((-5.9, -1.2, .4), (-2.7, -5.4, 3.35), (5.9, -5.0, .4), (3.35, -6.5, 3.35), (.4, -8.9, .4))):
        a, b_ = np.array([.55, -3.1, 4.85]), np.array([x, y, z])
        P = [a + (b_ - a) * u - np.array([0, 0, .5 * 4 * u * (1 - u)]) for u in np.linspace(0, 1, 13)]
        p.pipe([tuple(v) for v in P], .012, "fabric", "#e9dcc0", 4)
        for k in range(1, 12):
            c = ("#2f7fd0", "#ffffff", "#e8362f", "#4fb86a", "#ffd23f")[(k + e) % 5]
            v, r_ = P[k], unit((b_ - a) * [1, 1, 0])
            Q = np.array([[v + r_ * (-.13 + .26 * i) - np.array([0, 0, .30 * j]) + np.array([-r_[1], r_[0], 0]) * (.06 * j * math.sin(k * 1.7)) for i in (0, 1)] for j in (0, 1)])
            p.sheet(Q, "fabric", c, None, two=True)
    # the fire with a kettle
    vuurpot(p, .9, -1.55, 0, .95)
    g.doos(.55, 1.25, -1.9, -1.2, .4)
    for k in range(3):
        a = k * 2.09
        p.cyl((.9 + .75 * math.cos(a), -1.55 + .75 * math.sin(a), 0), (.9, -1.55, 1.65), .035, "bark", "#7a5636", 6)
    p.cyl((.9, -1.55, 1.6), (.9, -1.55, 1.05), .012, "steel", "#4a4f58", 5)
    p.lathe([(0, 0), (.20, .02), (.25, .14), (.19, .27), (.08, .31), (0, .34)], "steel", "#4a4f58", 14, (.9, -1.55, .78))
    for x, y, c in ((-.2, -1.0, "#c8302f"), (.1, -2.2, "#ffc52e"), (1.95, -1.1, "#1f64b0")):
        zitkussen(p, x, y, 0, c, .34)
    q = Part()                                             # a rocking horse, a saddle on a fence
    for e in (-.16, .16):
        q.pipe([(e, .62 * u, .05 + .16 * u * u) for u in np.linspace(-1, 1, 9)], .035, "gloss", "#e8362f", 7)
        for v in (-.28, .28):
            q.cyl((e * .8, v * .8, .52), (e, v, .10), .035, "wood", "#c8935a", 7)
    ell(q, (0, 0, .60), (.14, .36, .15), "#fff3d6", "gloss", 14, 9), ell(q, (0, .40, .88), (.075, .12, .22), "#fff3d6", "gloss", 10, 8, R=rotx(-.5)), ell(q, (0, .58, 1.04), (.07, .17, .085), "#fff3d6", "gloss", 12, 8, R=rotx(.3))
    for k in range(5):
        q.ball((0, .26 + .05 * k, .80 + .075 * k), .065, "fabric", "#8a4a2a", 7, 5)
    q.pipe(curve([(0, -.34, .68), (0, -.52, .60), (0, -.55, .36)], 6), .05, "fabric", "#8a4a2a", 7)
    ell(q, (0, -.02, .74), (.13, .16, .05), "#2f7fd0", "fabric", 10, 6)
    p.put(q, [(-4.9, -1.5, 0)], .6, 1.15)
    for x in (-6.0, -4.6):
        paal(p, x, -.55, -.2, 1.0, .06)
    p.cyl((-6.0, -.55, .85), (-4.6, -.55, .85), .045, "bark", "#8a6442", 7)
    ell(p, (-5.3, -.55, .95), (.22, .20, .09), "#8a4a2a", "fabric", 12, 7), ell(p, (-5.3, -.55, .82), (.28, .27, .10), "#c8302f", "fabric", 12, 7)
    kruik(p, 6.0, -8.4, 0, .7), kruik(p, -.05, -7.6, 0, .6, "#a8482c")
    g.lamp(.9, -1.3, 1.1, 150., "#ff9a4a")
    g.grond = []
    g.deuren = [(c1[0], -1.8, 1.4, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 4: the lodge on the savanna
def olifantje(p, x, y, z, yaw=0., s=1., col="#93a0ae"):
    """A baby elephant with its trunk up."""
    q = Part()
    ell(q, (0, -.05, .92), (.46, .66, .48), col, "fabric", 20, 13)
    ell(q, (0, .62, 1.20), (.36, .36, .38), col, "fabric", 18, 12)
    q.pipe(curve([(0, .88, 1.12), (0, 1.18, .98), (0, 1.42, 1.18), (0, 1.46, 1.52), (0, 1.34, 1.72)], 14), .115, "fabric", col, 10)
    for e in (-1, 1):
        ell(q, (e * .47, .48, 1.26), (.30, .055, .33), tone(col, .96), "fabric", 16, 10, R=rotz(-e * .45))
        ell(q, (e * .46, .52, 1.25), (.22, .045, .25), "#e0a8a8", "fabric", 14, 9, R=rotz(-e * .45))
        q.ball((e * .22, .92, 1.30), .042, "gloss", "#1c1a1e", 9, 6), q.ball((e * .235, .955, 1.32), .013, "gloss", "#ffffff", 5, 4)
        q.cyl((e * .16, .90, 1.02), (e * .20, 1.10, .98), .035, "gloss", "#fffaf0", 7, .012)
        for v in (-.40, .30):
            q.cyl((e * .24, v, 0), (e * .24, v, .70), .155, "fabric", col, 13)
            for k in range(3):
                q.ball((e * .24 + (k - 1) * .09, v + .14, .05), .04, "gloss", "#f0e6d8", 6, 4)
    q.pipe(curve([(0, -.68, 1.0), (0, -.80, .85), (.04, -.80, .62)], 7), .025, "fabric", col, 6), q.ball((.04, -.80, .60), .05, "fabric", tone(col, .6), 7, 5)
    p.put(q, [(x, y, z)], yaw, s)


def tent1():
    """A lodge of canvas on a deck, with a tower to look out from; a baby elephant reaches for the bananas over the rail."""
    w, d = 13.2, 10.4
    g = Gebouw("Tent1", w, d, 924)
    g.voet = None
    p, rng = g.p, g.rng
    doek, streep = "#efe2c2", "#a8c08a"
    z = .54
    X0, X1, y1, y0 = -6.3, 2.6, -1.3, -9.6
    planken(p, X0, X1, y0, y1, z, rng, "x")
    p.box(X0, X1, y0, y1, z - .28, z - .07, "wood", "#6f4a2c", .02)
    g.doos(X0, X1, y0, y1, z, 0, True)
    for x in np.linspace(X0 + .3, X1 - .3, 5):
        for y in (y0 + .3, -5.4, y1 - .2):
            p.cyl((x, y, -DIEP), (x, y, z - .1), .13, "bark", "#7a5636", 8)
    for k in range(2):
        zz = z * (2 - k) / 3
        p.box(-3.1, -1.1, y1 + .30 * k - .02, y1 + .30 * (k + 1), zz - .09, zz, "wood", HOUT[k], .012), g.doos(-3.1, -1.1, y1, y1 + .30 * (k + 1), zz, 0, True)
    # the tent: canvas over a ridge, its front rolled up
    a0, a1, b1, b0 = -5.2, .9, -4.1, -9.0
    H, h = 2.1, 1.75
    cx = (a0 + a1) / 2
    n = 9
    for s in (-1, 1):                                      # the roof hangs in a soft curve
        P = np.array([[(cx + s * ((a1 - a0) / 2 + .75) * u, y, z + H + h * (1 - u) ** 1.18 - .32 * u + .03 * math.sin(v * 9)) for u in np.linspace(0, 1, 9)] for v, y in enumerate(np.linspace(b0 - .5, b1 + 1.7, n + 1))])
        C = np.array([[rgb(streep if i in (0, 1, n - 2, n - 1) else doek) for j in range(8)] for i in range(n)])
        p.sheet(P, "fabric", C, None, flip=s > 0), p.sheet(P - [0, 0, .03], "glowpaint", rgb("#f4e2b4", .25), None, flip=s < 0)
        for k in range(12):                                # a scalloped edge
            y = b0 - .5 + (b1 + 2.2 - b0) * (k + .5) / 12
            e = P[0][-1]
            ell(p, (e[0], y, e[2] - .05), (.02, .29, .16), streep if k % 2 else "#fff6e2", "fabric", 10, 5)
    p.cyl((cx, b0 - .6, z + H + h + .02), (cx, b1 + 1.8, z + H + h + .02), .07, "bark", "#8a5a34", 9)
    for x in (a0 - .55, cx, a1 + .55):
        for y in (b1 + 1.55, b0 - .35):
            p.cyl((x, y, z), (x, y, z + H + (h if x == cx else -.25)), .07, "bark", "#8a5a34", 9)
            g.doos(x - .08, x + .08, y - .08, y + .08, z + H, z)
    for (xa, ya), (xb, yb_), open_ in (((a0, b0), (a0, b1), 0), ((a1, b1), (a1, b0), 0), ((a1, b0), (a0, b0), 0), ((a0, b1), (cx - 1.2, b1), 0), ((cx + 1.2, b1), (a1, b1), 0)):
        L = math.dist((xa, ya), (xb, yb_))
        q = Part()
        hw = H + .15
        zijw = xa == xb
        vensters = [gat(-.55 + k * 2.2, .55 + k * 2.2, .9, 1.65) for k in ((-.5, .5) if zijw else ())]
        slab(q, L, hw, "fabric", doek, vensters, dik=.06)
        for v in vensters:
            vx = (np.asarray(v)[0] + np.asarray(v)[1]) / 2 if np.asarray(v).ndim == 1 else np.asarray(v)[:, 0].mean()
            for k in range(6):
                q.box(vx - .5 + k * .2 - .006, vx - .5 + k * .2 + .006, -.04, -.03, .9, 1.65, "paint", "#5a6048", 0)
            q.cyl((vx - .6, .06, 1.70), (vx + .6, .06, 1.70), .07, "fabric", streep, 9)
        o = 0
        while o < L:
            q.cyl((-L / 2 + o, 0, 0), (-L / 2 + o, 0, hw), .035, "bark", "#8a5a34", 6)
            o += 1.5
        p.put(bak(q), [((xa + xb) / 2, (ya + yb_) / 2, z)], math.atan2(yb_ - ya, xb - xa) + (0 if not zijw else 0) + (PI if (ya == yb_ and xb > xa) else PI if False else 0) if False else (PI / 2 if xa == xb and yb_ > ya else -PI / 2 if xa == xb else PI if ya == b0 else 0.))
        g.doos(min(xa, xb) - .06, max(xa, xb) + .06, min(ya, yb_) - .06, max(ya, yb_) + .06, z + H + .1)
    for s in (-1, 1):                                      # curtains tied to the posts of the opening
        u = np.linspace(0, 1, 7)
        P = np.array([[(cx + s * (1.2 - (.55 if v == 0 else .16 if v == 1 else .30) * t), b1 + .04 + .04 * math.sin(t * 16), z + (2.2, 1.0, .03)[v]) for t in u] for v in range(3)])
        p.sheet(P, "fabric", "#fff6e2", None, two=True)
    # inside: a bed with a net, a trunk, a map of the plain, a lantern
    p.quad((cx, (b0 + b1) / 2, z + .02), RIGHT, (0, -1, 0), a1 - a0 - .2, b1 - b0 - .2, "wood", (0, 0, 5, 4), "#c8935a")
    p.box(cx - 1.5, cx + 1.5, -7.0, -4.8, z + .022, z + .032, "fabric", "#a8482c", 0)
    for k in range(6):
        p.box(cx - 1.4 + k * .5, cx - 1.2 + k * .5, -6.9, -4.9, z + .032, z + .036, "fabric", ("#ffc52e", "#1c1c24", "#fff0d0")[k % 3], 0)
    p.box(cx - 2.6, cx - .9, -8.8, -7.3, z, z + .42, "wood", HOUT[1], .02), p.box(cx - 2.55, cx - .95, -8.75, -7.35, z + .42, z + .62, "fabric", "#ffffff", .06)
    p.box(cx - 2.58, cx - .92, -8.1, -7.3, z + .50, z + .65, "fabric", "#4f8f7a", .05)
    ell(p, (cx - 1.75, -8.05, z + 1.02) if False else (cx - 1.75, -7.75, z + .72), (.42, .25, .10), "#e8a03a", "fabric", 12, 7)
    p.box(cx + 1.3, cx + 2.5, -8.75, -8.1, z, z + .62, "wood", "#7a4a2c", .02)
    for x in (cx + 1.5, cx + 2.3):
        p.box(x - .04, x + .04, -8.76, -8.08, z + .0, z + .63, "gloss", GOUD, 0)
    p.box(cx - .4, cx + 1.1, -8.93, -8.90, z + 1.0, z + 1.95, "paint", "#f0dca0", .01)
    for x, zz, r, c in ((.0, 1.35, .22, "#8fc06a"), (.6, 1.6, .16, "#8fc06a"), (.35, 1.25, .1, "#5fb0d8")):
        ell(p, (cx + x, -8.895, z + zz), (r, .006, r * .6), c, "paint", 12, 4)
    lampion(p, cx, -6.2, z + 2.3, "#ffcf7a", .24, .6)
    for x, y, c in ((cx - .8, -5.4, "#ffc52e"), (cx + .9, -5.6, "#4f8f7a")):
        zitkussen(p, x, y, z, c, .36)
    g.binnen += [(cx - 2.6, cx - .9, -8.8, -7.3, 0., z + .62, True), (cx + 1.3, cx + 2.5, -8.75, -8.1, 0., z + .62, False)]
    # the porch: a hammock, a table with bananas that the elephant likes
    hangmat(p, (a0 - .55, b1 + 1.55, z + 1.7), (cx - .2, b1 + 1.55, z + 1.7), "#e8a03a", "#fff3d6") if False else None
    tx, ty = 1.6, -2.4
    p.lathe([(.10, 0), (.10, .62), (.52, .66), (.54, .71), (0, .71)], "wood", HOUT[2], 18, (tx, ty, z))
    p.lathe([(.12, 0), (.32, .10), (.34, .14), (.10, .06)], "gloss", "#2f9fb0", 16, (tx, ty, z + .71))
    for k in range(6):
        a = k * .5 - 1.2
        p.pipe(curve([(tx - .14 + k * .055, ty - .12, z + .86), (tx - .14 + k * .055, ty, z + .96), (tx - .14 + k * .055, ty + .15, z + .93)], 6), .035, "gloss", "#ffd23f", 7)
    g.doos(tx - .45, tx + .45, ty - .45, ty + .45, z + .72, z)
    olifantje(p, 3.95, -2.35, 0, PI / 2 - .0, 1.25)
    g.doos(3.2, 5.0, -2.95, -1.75, 2.0)
    touwleuning(p, [(X0 + .06, y1 - .06), (-3.15, y1 - .06)], z, rng, .95, 1.4, g), touwleuning(p, [(-1.05, y1 - .06), (X1 - .06, y1 - .06), (X1 - .06, -4.6)], z, rng, .95, 1.4, g)
    touwleuning(p, [(X0 + .06, y1 - .06), (X0 + .06, y0 + .06), (X1 - .06, y0 + .06), (X1 - .06, -7.3)], z, rng, .95, 1.6, g)
    # the tower on the right: two flights, a roof of reed, a telescope
    tx0, tx1, ty1, ty0 = 3.4, 6.2, -5.6, -8.4
    zt = 5.0
    for x in (tx0 + .15, tx1 - .15):
        for y in (ty0 + .15, ty1 - .15):
            p.cyl((x, y, -DIEP), (x, y, zt + 2.3), .12, "bark", "#8a5a34", 9)
            g.doos(x - .13, x + .13, y - .13, y + .13, zt + 2.2)
    for (xa, ya), (xb, yb_) in (((tx0 + .15, ty0 + .15), (tx1 - .15, ty0 + .15)), ((tx1 - .15, ty0 + .15), (tx1 - .15, ty1 - .15))):
        for z0 in (.4, 2.6):
            p.cyl((xa, ya, z0), (xb, yb_, z0 + 2.0), .05, "bark", "#8a5a34", 7), p.cyl((xb, yb_, z0), (xa, ya, z0 + 2.0), .05, "bark", "#8a5a34", 7)
    planken(p, tx0 - .3, tx1 + .2, ty0 - .2, ty1 + .3, zt, rng, "x"), p.box(tx0 - .3, tx1 + .2, ty0 - .2, ty1 + .3, zt - .22, zt - .07, "wood", "#6f4a2c", .02)
    g.doos(tx0 - .3, tx1 + .2, ty0 - .2, ty1 + .3, zt, zt - .3, True)
    kegel(p, (tx0 + tx1) / 2, (ty0 + ty1) / 2, zt + 2.25, 2.35, 1.5, rng, RIET, 3, 24)
    # from the deck up the back: a flight along the tent to a landing, then on to the tower
    n1, T, br = 13, .40, 1.05
    xs = X1 - .02
    y_ = -4.7
    for k in range(n1):                                    # it climbs to the back along the right side of the deck
        zz = z + (zt - z) * (k + 1) / n1 if False else z + .343 * (k + 1)
        y = y_ - T * k * .52
    # the flight: from the grass behind the elephant, along the tower's left side
    m = 14
    for k in range(m):
        zz = zt * (k + 1) / m
        x_ = tx1 + .25 - .0
        yk = -.9 - .335 * k
        p.box(x_ - 1.05 + .0, x_, yk - .36, yk, zz - .07, zz, "wood", HOUT[k % 4], .012)
        g.doos(x_ - 1.05, x_, yk - .36, yk, zz, zz - .3 if zz > 1. else 0, True)
        if k % 3 == 0:
            for e in (x_ - 1.0, x_ - .05):
                p.cyl((e, yk - .18, -DIEP), (e, yk - .18, zz + .95), .05, "bark", "#8a5a34", 7)
    for e in (tx1 - .75, tx1 + .20):
        for hh in (.92, .5):
            p.cyl((e, -1.08, zt / m + hh), (e, -1.08 - .335 * (m - 1), zt + hh), .025, "fabric", "#d9c59a", 5)
    ry = ty1 + .24
    touwleuning(p, [(tx1 - .85, ry), (tx0 - .24, ry), (tx0 - .24, ty0 - .14), (tx1 + .14, ty0 - .14), (tx1 + .14, ry - .1)], zt, rng, .95, 1.4, g)
    telescoop(p, tx0 + .45, ty0 + .5, zt, PI * .8, 1.)
    vlaggetje(p, tx0 - .1, ty1 + .2, zt + .9, 2.2, ("#4f8f3a", "#ffc52e", "#c8302f"), 1.0)
    # a skull? no: a drum, a jeep wheel with flowers, a signpost with animals
    p.lathe([(.30, 0), (.22, .30), (.32, .62), (0, .63)], "wood", "#a8482c", 14, (-5.6, -2.2, z)), p.lathe([(.31, .635), (0, .635)], "fabric", "#fff0d0", 14, (-5.6, -2.2, z))
    paal(p, -5.2, -.45, -.3, 2.3, .07)
    for k, (c, e) in enumerate((("#ffc52e", 1), ("#8fc06a", -1), ("#e8a03a", 1))):
        zz = 2.0 - k * .36
        o = np.array([(-.45, -.13), (.30, -.13), (.46, 0), (.30, .13), (-.45, .13)]) * [e, 1]
        upright(p, (o if e > 0 else o[::-1]) + [-5.2 + e * .2, zz], (), -.36, .04, "wood", c)
    q = Part()                                             # pictures on the arrows: a giraffe, an elephant, a lion
    ell(q, (0, 0, 0), (.09, .012, .055), "#8a94a0", "gloss", 9, 5), q.ball((.09, 0, .03), .045, "gloss", "#8a94a0", 8, 5)
    p.put(q, [(-5.0, -.35, 2.0)])
    ell(p, (-5.4, -.35, 1.64), (.10, .012, .10), "#ffb02e", "gloss", 12, 5), p.ball((-5.4, -.345, 1.64), .055, "gloss", "#fff0c0", 9, 5)
    p.cyl((-5.0, -.35, 1.24), (-5.0, -.35, 1.36), .018, "gloss", "#7a4a2c", 6), p.ball((-4.97, -.35, 1.37), .03, "gloss", "#7a4a2c", 7, 5)
    g.lamp(cx, -6.0, z + 1.9, 240., "#ffc070"), g.lamp(-.4, -2.2, z + 2.0, 150., "#ffc070"), g.lamp((tx0 + tx1) / 2, (ty0 + ty1) / 2, zt + 1.9, 160., "#ffc070")
    g.zalen.append((cx, b1 - .05, z, 0., a1 - a0 - .3, b1 - b0 - .3, 2.2, 2.3, 1))
    g.top = ((tx0 + tx1) / 2, (ty0 + ty1) / 2, zt, 0.)
    g.grond = []
    g.deuren = [(-2.1, y1 + .6, 2.0, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 5, 6: boats to live in
def woonboot(naam, seed, romp, huis, dakc, nr, diep=False):
    """A house on a barge along the quay: y = 0 is the edge of the quay, z = 0 its top; the water lies 1 m lower. diep: for the canals of the cities, where it lies
    2.4 to 3.5 m lower: the hull, the gangway and the steps to the water of schuiten.py, and the door right before the gate."""
    L, B = 15.2, 5.2
    g = Gebouw(naam, L, B + .6, seed)
    g.voet = None
    p, rng = g.p, g.rng
    zd = .06 if diep else .10                              # the deck, just above the quay
    vx = -.6 if diep else 0.
    y1, y0 = -.55, -.55 - B
    cy = (y0 + y1) / 2
    # the hull: round at both ends
    xs = np.linspace(-L / 2, L / 2, 33)
    half = lambda x: B / 2 * (1 - max(0, (abs(x) - L / 2 + 2.6) / 2.6) ** 2.4) ** .55 if abs(x) < L / 2 else .02
    prof = ((.86, -1.75), (.97, -1.1), (1., -.35), (1.02, .12))
    rand_ = [(x, half(x)) for x in xs]
    o = np.array([(x, cy + h) for x, h in rand_][::-1] + [(x, cy - h) for x, h in rand_[1:-1]])
    m = np.array([0., cy])
    if diep:
        import schuiten
        schuiten.reling(g, schuiten.romp(g, L, romp, dakc), L)
        schuiten.loopbrug(g, "#ffffff", nr + 1, huis)
    else:
        lagen = np.array([[(*(m + (q - m) * f), z) for q in np.vstack([o, o[:1]])] for f, z in prof])
        # orientation from the outline itself
        ccw = np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1]) > 0
        p.sheet(lagen, "gloss", np.array([[rgb(romp if i < 2 else "#ffffff" if i == 2 and nr else tone(romp, 1.25)) for j in range(len(o))] for i in range(3)]), None, flip=ccw)
        p.pipe([(x, y, -.32) for x, y in m + (o - m) * 1.012], .06, "rubber", "#2a2c30", 7, loop=True)
        p.pipe([(x, y, .15) for x, y in m + (o - m) * 1.01], .07, "wood", "#c8935a", 7, loop=True)
        p.plate(o if ccw else o[::-1], (), zd, .1, "wood", "#c8935a")
        for k in range(24):
            y = y0 + B * (k + .5) / 24
            r = [x for x, h in rand_ if h > abs(y - cy) + .06]
            if r:
                p.box(min(r), max(r), y - .008, y + .008, zd, zd + .004, "wood", "#7a5434", 0)
        g.doos(-L / 2 + .9, L / 2 - .9, y0 + .1, y1 - .05, zd, zd - 1.6, True)
        for x in (-L / 2 + 1.4, -3.0, 3.0, L / 2 - 1.4):       # tyres on the side
            q = Part()
            q.pipe([(.24 * math.cos(a), 0, .24 * math.sin(a)) for a in np.linspace(0, 2 * PI, 17)[:-1]], .09, "rubber", "#22242a", 8, loop=True)
            p.put(q, [(x, cy + half(x) * 1.0 + .10, -.30)])
    # the house on it: windows all round, flowers, a door in the middle of the long side
    X0, X1, Y0, Y1, H = -4.9 + vx, 4.3 + vx, y0 + (.55 if diep else .75), y1 - (1.40 if diep else .95), 2.45
    wand_ = lambda b, col: raamvak("wood", col, b, .75, 1.95, soort="kruis", lintel=None, sill="#ffffff", frame="#ffffff", bloem=.8, kans=1.)
    q = Part()
    W = X1 - X0
    dx = .9
    gaten = [gat(-4.2, -2.9, .75, 1.95), gat(-2.2, -.9, .75, 1.95), gat(dx - .5, dx + .5, .02, 2.08), gat(2.2, 3.9, .75, 1.95)]
    slab(q, W, H, "wood", huis, gaten, dik=.16)
    for a, b_ in ((-4.2, -2.9), (-2.2, -.9), (2.2, 3.9)):
        raam(q, a, b_, .75, 1.95, -.16, "#ffffff", "kruis", 0, "#ffffff", None, rng, kans=1.)
        bloembak(q, a, b_, .10, .32, .62, .2, rng, "#ffffff", COLS[int(abs(a)) % 4], 1.2)
    voordeur(q, dx, 1.0, .02, 2.08, dakc, -.16, licht=False, dubbel=False, trim="#ffffff")
    for zz in np.arange(.18, H, .20):
        for a, b_ in ((-W / 2, -4.32), (-2.78, -2.32), (-.78, dx - .62), (dx + .62, 2.08), (4.02, W / 2)):
            q.box(a, b_, 0, .012, zz - .008, zz + .008, "wood", tone(huis, .78), 0)
    p.put(bak(q), [((X0 + X1) / 2, Y1, zd)])
    for (a, b_), yaw, Lw in ((((X0, Y0), (X0, Y1)), PI / 2, Y1 - Y0), (((X1, Y1), (X1, Y0)), -PI / 2, Y1 - Y0), (((X1, Y0), (X0, Y0)), PI, W)):
        q = Part()
        wn = [(-.65, .65)] if Lw < 5 else [(-3.8, -2.4), (-.7, .7), (2.4, 3.8)]
        slab(q, Lw, H, "wood", huis, [gat(u, v, .75, 1.95) for u, v in wn], dik=.16)
        for u, v in wn:
            raam(q, u, v, .75, 1.95, -.16, "#ffffff", "kruis", 0, "#ffffff", None, rng, kans=1.)
        p.put(bak(q), [((a[0] + b_[0]) / 2, (a[1] + b_[1]) / 2, zd)], yaw)
    for x in (X0, X1):                                     # corner posts
        for y in (Y0, Y1):
            p.box(x - .10, x + .10, y - .10, y + .10, zd, zd + H, "paint", "#ffffff", .015)
    p.plate(rechthoek(X0 - .3, X1 + .3, Y1 + .3, Y0 - .3), (), zd + H + .14, .14, "gloss", dakc)
    p.pipe([(x, y, zd + H + .07) for x, y in ((X0 - .3, Y1 + .3), (X1 + .3, Y1 + .3), (X1 + .3, Y0 - .3), (X0 - .3, Y0 - .3))], .05, "gloss", "#ffffff", 6, loop=True)
    zr = zd + H + .14
    g.doos(X0 - .3, X1 + .3, Y0 - .3, Y1 + .3, zr, zd + H - .1, True), g.doos(X0, X1, Y0, Y1, zd + H - .1)
    # steps to the roof at the stern, and what stands up there
    n = 8
    xt = X1 + .32
    for k in range(n):
        zz = zd + (zr - zd) * (k + 1) / n
        x = xt + .30 * (n - k)
        p.box(x - .32, x, cy - .5, cy + .5, zz - .07, zz, "wood", HOUT[k % 4], .012)
        g.doos(x - .32, x, cy - .5, cy + .5, zz, zz - .3 if zz > 1. else zd - .1, True)
    for e in (-.5, .5):
        p.box(xt, xt + .30 * n, cy + e - .03, cy + e + .03, zd, zd + .02, "wood", "#8a5a34", 0) if False else p.cyl((xt + .30 * n, cy + e, zd + .25), (xt, cy + e, zr - .05), .045, "wood", "#8a5a34", 7)
        p.cyl((xt + .30 * n - .1, cy + e, zd + 1.25), (xt, cy + e, zr + .95), .03, "gloss", "#ffffff", 6)
    if nr == 0:
        planken(p, X0 - .1, X1 + .1, Y0 - .1, Y1 + .1, zr + .05, rng, "x")
        g.doos(X0 - .1, X1 + .1, Y0 - .1, Y1 + .1, zr + .05, zr - .1, True)
        for x, c in ((-3.6, "#ff8a3d"), (-2.4, "#2f9fb0")):
            q = Part()                                     # a deck chair
            for e in (-.27, .27):
                q.cyl((e, -.45, .05), (e, .55, .42), .022, "wood", "#c8935a", 6), q.cyl((e, .40, .05), (e, -.55, .85), .022, "wood", "#c8935a", 6)
            q.sheet(np.array([[(e, y, zz) for e in (-.25, .25)] for y, zz in ((.52, .42), (.15, .22), (-.2, .38), (-.53, .84))]), "fabric", c, None, two=True)
            p.put(q, [(x, cy + .2, zr + .05)], .2)
        for k, (x, c) in enumerate(((-.9, "#e8362f"), (.0, "#8a5bd0"), (.9, "#ffc52e"))):      # tubs with little trees
            p.lathe([(.26, 0), (.34, .40), (.30, .40), (0, .36)], "wood", "#a8703c", 12, (x, Y0 + .45, zr + .05))
            boompje(p, x, Y0 + .45, zr + .4, .5, .8, rng, LOOF[k % 3])
            bloesem(p, (x - .35, Y0 + .1, zr + 1.0), (x + .35, Y0 + .8, zr + 1.6), 12, rng, (c, tone(c, 1.2)), 1.3)
        q = Part()                                         # a parasol
        q.cyl((0, 0, 0), (0, 0, 2.1), .035, "wood", "#c8935a", 7)
        A = np.linspace(0, 2 * PI, 17)
        q.sheet(np.array([[(r * math.cos(a), r * math.sin(a), zz) for a in A] for r, zz in ((1.25, 1.72), (.7, 2.0), (.03, 2.18))]), "fabric", np.array([[rgb("#fff6e2" if j % 4 < 2 else "#2f9fb0") for j in range(16)] for i in range(2)]), None, two=True)
        p.put(q, [(2.6, cy, zr + .05)])
        zitkussen(p, 2.1, cy - .5, zr + .05, "#ffc52e", .3), zitkussen(p, 3.2, cy + .4, zr + .05, "#ff6f91", .3)
        kat(p, 1.7, Y1 - .3, zr + .05, "#e8923a", 1.1)
    else:
        planken(p, X0 - .1, X1 + .1, Y0 - .1, Y1 + .1, zr + .05, rng, "y")
        g.doos(X0 - .1, X1 + .1, Y0 - .1, Y1 + .1, zr + .05, zr - .1, True)
        # a wheelhouse with a big wheel, a trampoline of a net, a hot plate with pancakes
        q = Part()
        for x, y in ((-.9, -.8), (.9, -.8), (-.9, .8), (.9, .8)):
            q.box(x - .05, x + .05, y - .05, y + .05, 0, 1.95, "gloss", "#ffffff", .01)
        q.box(-1.05, 1.05, -.95, .95, 1.95, 2.07, "gloss", dakc, .03), q.box(-.95, .95, .74, .84, 0, .85, "wood", huis, .01), q.box(-.95, .95, .5, .84, .85, .92, "wood", "#c8935a", .01)
        for a in range(8):
            t = a * PI / 4
            q.cyl((.0, .42, 1.05), (.52 * math.cos(t), .42, 1.05 + .52 * math.sin(t)), .022, "wood", "#a8602c", 6)
        q.pipe([(.40 * math.cos(t), .42, 1.05 + .40 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]], .035, "wood", "#a8602c", 7, loop=True), q.ball((0, .44, 1.05), .07, "gloss", GOUD, 9, 6)
        p.put(q, [(-3.5, cy, zr + .05)], PI / 2)
        for y in (cy - .8, cy + .8):
            for x in (-4.3, -2.7):
                g.doos(x - .06, x + .06, y - .06, y + .06, zr + 2.0, zr)
        p.lathe([(1.05, .30), (1.12, .36), (1.05, .42), (.98, .36)], "gloss", "#ffc52e", 26, (.4, cy, zr + .05)), p.lathe([(1.0, .37), (0, .34)], "fabric", "#2b2f3a", 26, (.4, cy, zr + .05))
        for k in range(6):
            a = k * PI / 3
            p.cyl((.4 + 1.05 * math.cos(a), cy + 1.05 * math.sin(a), zr + .05), (.4 + 1.05 * math.cos(a), cy + 1.05 * math.sin(a), zr + .40), .035, "steel", "#aab2b8", 7)
        g.doos(-.6, 1.4, cy - 1.0, cy + 1.0, zr + .42, zr, True)
        kist_x = 3.2
        p.lathe([(.05, 0), (.05, .7), (.40, .75), (.44, .92), (.40, .92), (0, .82)], "steel", "#4a4f58", 16, (kist_x, cy + .6, zr + .05)), p.lathe([(0, .90), (.26, .90), (.26, .94), (0, .95)], "gloss", "#e8b05a", 14, (kist_x, cy + .6, zr + .05))
        from huizen_ import kleren
        kleren(p, -1.0 + vx, 4.0 + vx, Y0 - .1, zr + 1.95, rng)
        for x in (-1.1 + vx, 4.1 + vx):
            paal(p, x, Y0 - .1, zr, zr + 2.1, .04)
    # gangway, a bicycle, a rowing boat behind, ducks
    if not diep:
        q = Part()
        q.box(-.55, .55, -1.0, .75, -.03, .03, "wood", "#a8703c", .012)
        for k in range(7):
            q.box(-.5, .5, -.9 + k * .25, -.86 + k * .25, .03, .05, "wood", "#6f4a2c", 0)
        p.put(q, [(dx - .3, .0, zd + .04)], R=rotx(.05))
        g.doos(dx - .85, dx + .25, y1 - .2, .75, zd + .05, zd - .15, True)
        for e in (dx - .85, dx + .25):
            for y in (-.75, .55):
                p.cyl((e, y, zd), (e, y, zd + .95), .03, "gloss", "#ffffff", 6)
            p.cyl((e, -.75, zd + .93), (e, .55, zd + .93), .03, "gloss", "#ffffff", 6)
    from villa import diensten_fiets
    f = diensten_fiets(dakc)
    p.put(f, [(-2.3, Y1 + .42, zd)], 0.) if isinstance(f, Part) else None
    q = eend_(1.0)
    for k in range(0 if diep else 4):
        p.put(q, [(-3.0 + k * .62, y0 - .85 - .12 * (k % 2), -1.02)], -PI / 2, 1.2 if k == 0 else .62)
    lampion(p, (0 if diep else dx) + .85, Y1 + .22, zd + 1.95, "#ffcf7a", .13, .0)
    garland(p, (X0 - .3, Y1 + .35, zr + .02), (X1 + .3, Y1 + .35, zr + .02), .18, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05)
    bx = -L / 2 + 1.15                                     # a mast with a flag at the bow
    vlaggetje(p, bx, cy, zd, 3.0, ("#e8362f", "#ffffff", "#2f64c0"), 1.0)
    dorpje(p, -5.6 + vx, cy + 1.2, zd, rng, "#2f9fb0", .24, 1.0), dorpje(p, -5.5 + vx, cy - 1.3, zd, rng, "#c8643a", .2, .9)
    ry = [(X0 - .25, Y1 + .2), (X0 - .25, Y0 - .2), (X1 + .25, Y0 - .2), (X1 + .25, cy - .62)]
    for pts in (ry, [(X1 + .25, cy + .62), (X1 + .25, Y1 + .2), (X0 - .25, Y1 + .2)]):
        leuning(p, np.array(pts), zr + .04, .85, "#ffffff", False, .5, "gloss")
        for a, b_ in zip(pts[:-1], pts[1:]):
            g.doos(min(a[0], b_[0]) - .05, max(a[0], b_[0]) + .05, min(a[1], b_[1]) - .05, max(a[1], b_[1]) + .05, zr + .9, zr)
    dx = 0. if diep else dx
    g.lamp(dx, Y1 + .6, zd + 1.9, 150., "#ffc88a"), g.lamp(1.0, cy, zr + 1.7, 130., "#ffc88a")
    g.top = (1.4, float(cy) + .9 if nr == 0 else float(cy) - 1.2, zr + .05, 0.)
    g.grond = []
    g.deuren = [(dx, 0., 1.6, 0.)]
    return g.klaar()


def eend_(s):
    q = Part()
    ell(q, (0, 0, .13), (.13, .24, .12), "#ffffff", "gloss", 14, 9), ell(q, (0, .22, .36), (.075, .085, .08), "#ffffff", "gloss", 12, 8)
    q.pipe(curve([(0, .15, .16), (0, .22, .26), (0, .22, .34)], 6), .06, "gloss", "#ffffff", 9)
    ell(q, (0, .33, .345), (.04, .06, .015), "#ff9a2e", "gloss", 9, 5), ell(q, (0, -.24, .20), (.05, .08, .04), "#ffffff", "gloss", 8, 6)
    for e in (-1, 1):
        q.ball((e * .055, .27, .385), .013, "gloss", "#14161c", 6, 4)
    return q


def woonboot1():
    return woonboot("Woonboot1", 925, "#22506f", "#f0a83a", "#2f7f6a", 0)


def woonboot2():
    return woonboot("Woonboot2", 926, "#2a2c34", "#4fa8a0", "#d8362e", 1)


def woonboot3():
    return woonboot("Woonboot3", 931, "#2f7f6a", "#ffd9a8", "#c8463a", 0, True)


def woonboot4():
    return woonboot("Woonboot4", 932, "#1f3a5a", "#ff9ab0", "#2f64c0", 1, True)


# ------------------------------------------------------------------ 7: beach cabins
def strand1():
    """Six cabins in stripes, each another colour, and the high chair of the lifeguard with a slide beside it."""
    w, d = 17.2, 6.4
    g = Gebouw("Strand1", w, d, 927)
    g.voet = None
    p, rng = g.p, g.rng
    kl = ("#e8362f", "#2f7fd0", "#ffb81e", "#2f9f7a", "#ff6f91", "#3fb0d8", "#ff8a2e")
    z, B, D, H, h = .42, 1.62, 2.1, 1.95, .75
    x0 = -w / 2 + .3
    y1, y0 = -3.4, -3.4 - D
    planken(p, x0 - .15, x0 + 6 * (B + .16) + .1, y0 - .1, y1 + 1.35, z, rng, "y")
    p.box(x0 - .15, x0 + 6 * (B + .16) + .1, y0 - .1, y1 + 1.35, z - .2, z - .07, "wood", "#8a6a4a", .02)
    g.doos(x0 - .15, x0 + 6 * (B + .16) + .1, y0 - .1, y1 + 1.35, z, 0, True)
    g.doos(x0 - .15, x0 + 6 * (B + .16) + .1, y1 + 1.35, y1 + 1.65, z / 2, 0, True), p.box(x0 + 3., x0 + 9., y1 + 1.36, y1 + 1.65, z / 2 - .07, z / 2, "wood", HOUT[2], .01)
    g.dozen[-1] = (x0 + 3., x0 + 9., y1 + 1.35, y1 + 1.65, 0., z / 2, True) if False else g.dozen[-1]
    for k in range(8):
        p.cyl((x0 + 1.5 * k, y1 + 1.2, -DIEP), (x0 + 1.5 * k, y1 + 1.2, z - .1), .09, "bark", "#8a6442", 7)
    for k in range(6):
        c = kl[k]
        x = x0 + (B + .16) * (k + .5)
        q = Part()
        n = 9
        o = np.array([(-B / 2, 0), (B / 2, 0), (B / 2, H), (0, H + h), (-B / 2, H)])
        top = lambda u: H + h * (1 - abs(u) / (B / 2))
        for j in range(n):                                 # boards, white and coloured by turns
            a, b_ = -B / 2 + B * j / n, -B / 2 + B * (j + 1) / n
            col = c if j % 2 == 0 else "#fff8ee"
            for y in (0, -D):
                laag = 1.86 if y == 0 and abs((a + b_) / 2) < .46 else 0.
                pts = np.array([(a, laag), (b_, laag), (b_, top(b_))] + ([(0, H + h)] if a < 0 < b_ else []) + [(a, top(a))])
                upright(q, pts, (), y, .05, "wood", col)
        for s in (-1, 1):
            m = 11
            for j in range(m):
                a, b_ = -D * j / m, -D * (j + 1) / m
                q.box(s * B / 2 - .03, s * B / 2 + .03, b_, a, 0, H, "wood", c if j % 2 == 0 else "#fff8ee", 0)
            a = np.array([s * (B / 2 + .16), H - .13]), np.array([0, H + h + .06])
            q.sheet(np.array([[(a[0][0], yy, a[0][1]) for yy in (.18, -D - .18)], [(a[1][0], yy, a[1][1]) for yy in (.18, -D - .18)]]), "gloss", c, None, two=True)
            q.sweep([(a[0][0], .19, a[0][1]), (0, .19, a[1][1])], rect(-.03, .03, -.07, .07), "paint", "#ffffff", up=(0, 1, 0))
        dicht = k not in (1, 4)
        if dicht:
            voordeur(q, 0, .92, .02, 1.84, c, -.06, licht=False, dubbel=False, trim="#ffffff")
        else:                                              # open: he can look, and walk, into these two
            q.box(-B / 2 + .05, B / 2 - .05, -D + .05, -D + .07, .02, H - .02, "glowpaint", rgb("#fff0d0", .2), 0)
            for s in (-1, 1):
                q.quad((s * (B / 2 - .05), -D / 2, H / 2), (0, s, 0), UP, D - .1, H, "glowpaint", (0, 0, 1, 1), rgb("#fff0d0", .2))
            q.box(-.62, .62, -D + .08, -D + .50, .36, .42, "wood", "#c8935a", .01)
            for e in (-.55, .55):
                q.box(e - .03, e + .03, -D + .1, -D + .48, 0, .36, "wood", "#c8935a", .01)
            q.box(-.30, .30, -D + .10, -D + .44, .42, .54, "fabric", c, .04)
            lbl = Part()
            for e in (-.3, 0, .3):
                lbl.cyl((e, 0, 0), (e, .09, .03), .015, "gloss", GOUD, 6)
            q.put(lbl, [(0, -D + .07, 1.45)])
            q.box(-.36, -.22, -D + .10, -D + .16, .92, 1.45, "fabric", kl[(k + 2) % 7], .02)
        upright(q, circle(0, H + .22, .13, 14), (), .02, .03, "gloss", GOUD)
        upright(q, circle(0, H + .22, .085, 12), (), .035, .03, "darkglass", "#3f6f88")
        p.put(q, [(x, y1, z)])
        if dicht:
            g.doos(x - B / 2, x + B / 2, y0, y1, z + H)
        else:
            for a, b_, c0, c1 in ((x - B / 2, x - B / 2 + .06, y0, y1), (x + B / 2 - .06, x + B / 2, y0, y1), (x - B / 2, x + B / 2, y0, y0 + .5), (x - B / 2, x - .5, y1 - .06, y1), (x + .5, x + B / 2, y1 - .06, y1)):
                g.doos(a, b_, c0, c1, z + H, z)
        g.doos(x - B / 2 + .2, x + B / 2 - .2, y0, y1, z + H + h * .6, z + H - .05)
    # what stands before them
    for k, (x, c, lean) in enumerate(((x0 + 1.78, "#ffc52e", .1), (x0 + 5.35, "#2f9fb0", -.08), (x0 + 8.9, "#ff6f91", .06))):
        q = Part()                                         # surfboards
        a = np.linspace(0, 2 * PI, 29)[:-1]
        o = np.array([(.26 * np.sign(math.sin(t)) * abs(math.sin(t)) ** .9, .98 - .98 * math.cos(t)) for t in a])
        area = np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1])
        upright(q, o if area > 0 else o[::-1], (), .03, .06, "gloss", c)
        for u in (-.07, .07):
            q.box(u - .02, u + .02, .03, .036, .18, 1.78, "gloss", "#ffffff", 0)
        ell(q, (0, .034, 1.30), (.13, .01, .13), kl[(k + 3) % 7], "gloss", 14, 4)
        p.put(q, [(x, y1 + .30, z)], R=rotx(.16) @ roty(lean))
    ball_ = Part()
    ball_.ball((0, 0, 0), .24, "gloss", "#ffffff", 18, 12)
    for k in range(6):
        a = k * PI / 3
        ball_.pipe([(.243 * math.sin(t) * math.cos(a), .243 * math.sin(t) * math.sin(a), .243 * math.cos(t)) for t in np.linspace(.3, PI - .3, 9)], .035, "gloss", kl[k], 6)
    p.put(ball_, [(-3.1, -.9, .24)], R=rotx(.5))
    # a sand castle with a little flag
    sx, sy, zand = -6.4, -1.1, "#ecd2a2"
    p.lathe([(1.15, 0), (.95, .12), (0, .20)], "stuc", zand, 20, (sx, sy, -.02))
    for dx, dy, r, hh in ((-.45, .1, .17, .55), (.45, .1, .17, .55), (0, -.40, .22, .85), (0, .42, .15, .40)):
        p.lathe([(r * 1.12, .05), (r, hh), (r * 1.15, hh + .03), (r * 1.15, hh + .12), (0, hh + .10)], "stuc", tone(zand, .97), 12, (sx + dx, sy + dy, 0))
    p.box(sx - .42, sx + .42, sy + .04, sy + .14, .05, .38, "stuc", zand, .02)
    p.cyl((sx, sy - .40, .9), (sx, sy - .40, 1.35), .012, "wood", "#c8935a", 5), p.sheet(np.array([[(sx, sy - .40, 1.33), (sx, sy - .40, 1.13)], [(sx + .26, sy - .36, 1.28), (sx + .26, sy - .36, 1.18)]]), "fabric", "#e8362f", None, two=True)
    p.lathe([(.11, 0), (.14, .22), (.12, .22), (0, .04)], "gloss", "#ff8a2e", 12, (sx + .95, sy + .55, 0))
    # the lifeguard: steps, a seat under a parasol, a ring, and the short way down
    lx, ly = 6.55, -4.7
    zt = 2.55
    for ex in (-.8, .8):
        for ey in (-.8, .8):
            p.cyl((lx + ex * 1.12, ly + ey * 1.12, -DIEP), (lx + ex, ly + ey, zt), .08, "wood", "#ffffff", 8)
    planken(p, lx - .95, lx + .95, ly - .95, ly + .95, zt, rng, "x"), g.doos(lx - .95, lx + .95, ly - .95, ly + .95, zt, zt - .3, True)
    for a, b_ in (((lx - .8, ly - .9), (lx + .8, ly - .9)), ((lx - .9, ly - .8), (lx - .9, ly + .8))):
        p.cyl((*a, .4), (*b_, zt - .2), .035, "wood", "#ffffff", 6), p.cyl((*b_, .4), (*a, zt - .2), .035, "wood", "#ffffff", 6)
    m = 7
    for k in range(m):                                     # steps along the back, from the left
        zz = zt * (k + 1) / m
        x = lx - .95 - .34 * (m - k)
        p.box(x, x + .36, ly - .9, ly + .0, zz - .07, zz, "wood", HOUT[k % 4], .01), g.doos(x, x + .36, ly - .9, ly, zz, zz - .3 if zz > 1. else 0, True)
    for e in (ly - .9, ly):
        p.cyl((lx - .95 - .34 * m + .1, e, 1.15), (lx - .95, e, zt + .9), .03, "gloss", "#e8362f", 6), p.cyl((lx - .95 - .34 * m + .1, e, .2), (lx - .95, e, zt - .12), .04, "wood", "#ffffff", 6)
    P = [(lx + .1, ly + .55, zt + .36), (lx + .1, ly + 1.25, zt + .15), (lx + .1, ly + 2.6, 1.35), (lx + .1, ly + 3.7, .55), (lx + .1, ly + 4.6, .28), (lx + .1, ly + 5.2, .24)]
    l = buig(P, 46)
    goot(p, l, .52, "#ffc52e", "#e8362f", grond=lambda x, y: 0.), glij(g, l, 18)
    q = Part()
    q.cyl((0, 0, 0), (0, 0, 2.1), .035, "gloss", "#ffffff", 7)
    A = np.linspace(0, 2 * PI, 17)
    q.sheet(np.array([[(r * math.cos(a), r * math.sin(a), zz) for a in A] for r, zz in ((1.15, 1.75), (.65, 2.0), (.03, 2.15))]), "fabric", np.array([[rgb("#fff6e2" if j % 4 < 2 else "#e8362f") for j in range(16)] for i in range(2)]), None, two=True)
    p.put(q, [(lx - .72, ly - .72, zt)])
    for e in (lx - .88, lx + .88):
        p.cyl((e, ly - .88, zt), (e, ly - .88, zt + .95), .035, "gloss", "#e8362f", 6)
    p.cyl((lx - .88, ly - .88, zt + .93), (lx + .88, ly - .88, zt + .93), .03, "gloss", "#e8362f", 6), p.cyl((lx + .88, ly - .88, zt + .93), (lx + .88, ly + .88, zt + .93), .03, "gloss", "#e8362f", 6)
    p.cyl((lx + .88, ly + .88, zt), (lx + .88, ly + .88, zt + .95), .035, "gloss", "#e8362f", 6)
    g.doos(lx - .9, lx + .9, ly - .93, ly - .85, zt + .95, zt), g.doos(lx + .85, lx + .93, ly - .9, ly + .9, zt + .95, zt)
    q = Part()
    q.pipe([(.27 * math.cos(a), 0, .27 * math.sin(a)) for a in np.linspace(0, 2 * PI, 21)[:-1]], .075, "gloss", "#ffffff", 9, loop=True)
    for k in range(4):
        q.pipe([(.27 * math.cos(a), 0, .27 * math.sin(a)) for a in np.linspace(k * PI / 2 + .2, k * PI / 2 + .75, 5)], .080, "gloss", "#e8362f", 9)
    p.put(q, [(lx + .93, ly, zt - .55)], PI / 2)
    vlaggetje(p, lx - .85, ly + .85, zt, 2.6, ("#e8362f", "#ffc52e", "#e8362f"), .9)
    meeuw(p, x0 + 3.2, y1 - .9, z + H + h + .10, .6, 1.1), meeuw(p, x0 + 10.4, y1 - 1.2, z + H + h + .10, -.8, 1.0)
    L = x0 + 6 * (B + .16)
    garland(p, (x0, y1 + .28, z + 2.45), (L, y1 + .28, z + 2.45), .22, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05)
    g.lamp(x0 + 3., y1 + .9, 2.2, 140., "#ffc88a"), g.lamp(x0 + 9.5, y1 + .9, 2.2, 140., "#ffc88a")
    g.top = (lx, ly, zt, 0.)
    g.grond = []
    stoep(g, -5.2, 1.2, -1.85, -.2, "hout", "#d9c09a"), stoep(g, 2.45, 3.6, -5.6, -1.8, "hout", "#d9c09a", .36)
    g.deuren = [(-2., -.2, 6.0, 0.)]
    return g.klaar()


def lijst():
    return [("Pagode1", pagode1), ("Kas1", kas1), ("Yurt1", yurt1), ("Tent1", tent1), ("Woonboot1", woonboot1), ("Woonboot2", woonboot2), ("Woonboot3", woonboot3), ("Woonboot4", woonboot4), ("Strand1", strand1)]
