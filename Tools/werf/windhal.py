"""The wind hall and the two closed hangars beside it on the old airfield. The hall: 36.8 x 36.8 m, 20 m high, its door to the south (+y); in the back of it a tube of
glass over a great fan, two more fans in drums behind it, a wheel that makes the wind harder, and two lids in the roof. The measures are those of IslandWindhal.h:
the tube stands at (0,-4), radius 4.4, its net at z .68; the wheel at (7.4, 2.2). Origin: the middle of the hall, on the ground.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P windhal.py -- [--only A,B] [--foto DIR]"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from zoef import *

H, D, HD, TOP = 18.4, 9.2, 11.66, 20.0
CY, R, NET, HOOG, LUIK = -4.0, 4.4, .68, 13.46, 4.9
GEVEL, BINNEN, VLOER, NACHTB = "#e8ecee", "#cfdbe2", "#b7b2a6", "#23405c"
RISES = (2.1, 4.3, 6.7, 9.2)
loose("helder")


def streepje(p, x0, x1, y0, y1, z, col, n=8, mat="lijnplaat"):
    """A strip of slanting stripes on the floor."""
    a, b = np.linspace(x0, x1, n + 1), (x1 - x0) / n
    for i in range(n):
        flatten(p, [(a[i], y0), (a[i] + b * .5, y0), (a[i] + b * .5 + (0), y1), (a[i], y1)], z, mat, col)


def schil(p, kleur, nummer, open_):
    """The outside: ribbed steel with a coloured band, a plinth, a parapet with a gutter, pipes, a small door, and the great doors: slid aside or shut."""
    s = H
    om = [(-s, s), (-s, -s), (s, -s), (s, s)]
    for z0, z1, c in ((.9, 12.6, GEVEL), (12.6, 14.4, kleur), (14.4, 18.3, GEVEL)):
        profielplaat(p, om, z0, z1, "lak", c, .52, .07, True)
        if z0 > 12:
            profielplaat(p, [(s, s), (-s, s)], z0, z1, "lak", c, .52, .07, True)
    for a, b in ((-s, -D), (D, s)):
        profielplaat(p, [(b, s), (a, s)], .9, 12.6, "lak", GEVEL, .52, .07, True)
        p.box(a - (.1 if a < 0 else 0), b + (.1 if b > 0 else 0), s - .3, s + .12, -.3, .92, "concrete", "#a8a49a", .03)
    profielplaat(p, [(D, s), (-D, s)], HD, 12.6, "lak", GEVEL, .52, .07, True)
    p.box(-s - .12, s + .12, -s - .12, -s + .3, -.3, .92, "concrete", "#a8a49a", .03)
    for q in (-1, 1):
        p.box(q * s - .3 * (q > 0) - .12 * (q < 0), q * s + .3 * (q < 0) + .12 * (q > 0), -s, s, -.3, .92, "concrete", "#a8a49a", .03)
        # drain pipes on the corners, and windows high up
        for y in (-s + 1.2, s - 1.4):
            p.pipe([(q * (s + .22), y, 18.0), (q * (s + .22), y, .5), (q * (s + .42), y, .25)], .09, "lak", "#7d868c", 10)
        for y in np.linspace(-14, 14, 6):
            p.box(q * (s + .05), q * (s + .13), y - 1.7, y + 1.7, 15.1, 17.5, "laknieuw", "#5b676f", .02)
            p.box(q * (s + .12), q * (s + .15), y - 1.58, y + 1.58, 15.22, 17.38, "darkglass", "#7fa6bd", 0)
            p.box(q * (s + .13), q * (s + .17), y - .04, y + .04, 15.2, 17.4, "laknieuw", "#5b676f", 0)
    # parapet and gutter
    for a in ((-s - .22, s + .22, s - .1, s + .22), (-s - .22, s + .22, -s - .22, -s + .1), (-s - .22, -s + .1, -s, s), (s - .1, s + .22, -s, s)):
        p.box(*a, 18.25, TOP + .22, "laknieuw", kleur, .04).box(a[0] - .05, a[1] + .05, a[2] - .05, a[3] + .05, TOP + .20, TOP + .27, "lak", "#dfe4e6", .02)
    # the great doors: three leaves on either side on rails
    p.box(-s, s, s + .12, s + .62, HD + .02, HD + .34, "lak", "#6d777e", .02).box(-s, s, s + .60, s + .66, HD - .22, HD + .34, "laknieuw", kleur, .02)
    for y in (s + .22, s + .46):
        p.box(-s, s, y - .04, y + .04, .05, .075, "lak", "#6d777e", 0)
    b = D / 1.5
    for q in (-1, 1):
        for k in range(3):
            if open_:
                x0 = q * (D + .15 + k * (s - D - b - .3) / 2)
                y = s + .16 + .17 * k
            else:
                x0, y = q * (k * D / 3 + .02), s + .2
            br = b if open_ else D / 3 - .04
            x0, x1 = sorted((x0, x0 + q * br))
            p.box(x0, x1, y - .06, y + .06, .08, HD, "laknieuw", WIT if k % 2 else kleur, .02)
            for z in (.12, 3.9, 7.7, HD - .16):
                p.box(x0 + .02, x1 - .02, y + .05, y + .10, z - .09, z + .09, "lak", "#5f6a71", .01)
            for x in (x0 + .1, x1 - .1):
                p.box(x - .08, x + .08, y + .05, y + .10, .1, HD, "lak", "#5f6a71", .01)
            for u in np.linspace(x0 + .55, x1 - .55, 3 if br > 4 else 2):
                p.box(u - .42, u + .42, y + .055, y + .085, 8.6, 10.6, "darkglass", "#8fb6cc", 0)
    # its number on the band, on both sides and in front
    for pos, r in (((-14.0, s + .12 + .55, 9.0), (1, 0, 0)),) if open_ else (((0, s + .33, 3.4), (1, 0, 0)),):
        write_on(p, nummer, pos, r, (0, 0, 1), 4.2 if not open_ else 2.0, .05, "laknieuw", NACHTB if not open_ else NACHTB, spacing=1.0)
    write_on(p, nummer, (-s - .13, 0, 6.0), (0, 1, 0), (0, 0, 1), 4.6, .05, "laknieuw", kleur)
    write_on(p, nummer, (s + .13, 0, 6.0), (0, -1, 0), (0, 0, 1), 4.6, .05, "laknieuw", kleur)
    # lamps over the door
    for x in (-13.8, -6.5, 6.5, 13.8):
        p.pipe([(x, s + .1, 13.3), (x, s + 1.0, 13.7), (x, s + 1.5, 13.4)], .05, "lak", "#4c555b", 8).lathe([(.34, 0), (.30, .10), (.10, .24), (.001, .26)], "laknieuw", kleur, 18, (x, s + 1.5, 13.14)).ball((x, s + 1.5, 13.16), .15, "glow", "#fff0c8", 10, 6)


def dak(p, gat, kleur):
    """The roof: grey felt with seams, chimneys; with a hole for the lids or without."""
    s = H - .1
    if gat:
        vakken = [(-s, s, -s, CY - LUIK), (-s, s, CY + LUIK, s), (-s, -LUIK, CY - LUIK, CY + LUIK), (LUIK, s, CY - LUIK, CY + LUIK)]
    else:
        vakken = [(-s, s, -s, s)]
    for x0, x1, y0, y1 in vakken:
        p.box(x0, x1, y0, y1, TOP - .30, TOP, "concrete", "#8d9398", 0)
        for x in np.arange(math.ceil(x0 / 1.6) * 1.6, x1, 1.6):
            p.box(x - .03, x + .03, y0, y1, TOP, TOP + .05, "lak", "#a3abb0", 0)
    for x, y in ((-13, 11), (12.5, 12), (13.5, -13)):
        p.box(x - .8, x + .8, y - .8, y + .8, TOP, TOP + .9, "lak", "#c3cacd", .04).lathe([(.55, .9), (.55, 1.35), (.8, 1.4), (.8, 1.55), (.001, 1.8)], "lak", "#aab2b7", 18, (x, y, TOP))
    if gat:
        for a in ((-LUIK - .25, LUIK + .25, CY - LUIK - .25, CY - LUIK), (-LUIK - .25, LUIK + .25, CY + LUIK, CY + LUIK + .25), (-LUIK - .25, -LUIK, CY - LUIK, CY + LUIK), (LUIK, LUIK + .25, CY - LUIK, CY + LUIK)):
            p.box(*a, TOP - .9, TOP + .32, "laknieuw", kleur, .03)
        for q in (-1, 1):
            for u in np.linspace(-4.4, 4.4, 8):
                p.ball((q * (LUIK + .12), CY + u, TOP + .36), .10, "knipper", SIGNAL, 10, 6)


def poppetje(p, cx, cz, m, houding, col, y, right=(1, 0, 0)):
    """A little man of one colour on a board, floating: m its size; houding 0 star, 1 head over heels, 2 with a friend, 3 straight up."""
    laag = [0]
    def op(o, col_):
        laag[0] += 1
        opvlak(p, o, (0, y + .002 * laag[0], 0), right, (0, 0, 1), "laknieuw", col_)
    def staaf(a, b, r):
        a, b = np.asarray(a, float), np.asarray(b, float)
        d = (b - a) / np.linalg.norm(b - a)
        w = math.atan2(d[1], d[0])
        o = [(b[0] + r * math.cos(w + t), b[1] + r * math.sin(w + t)) for t in np.linspace(-PI / 2, PI / 2, 9)] + [(a[0] + r * math.cos(w + t), a[1] + r * math.sin(w + t)) for t in np.linspace(PI / 2, 1.5 * PI, 9)]
        op(o, col)
    def een(ox, oz, hoek, leden, k=1.0):
        c, s = math.cos(hoek), math.sin(hoek)
        f = lambda u, v: (cx + m * (ox + k * (u * c - v * s)), cz + m * (oz + k * (u * s + v * c)))
        kop = f(0, .62)
        op([(kop[0] + .19 * m * k * math.cos(t), kop[1] + .19 * m * k * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], col)
        staaf(f(0, .28), f(0, -.12), .15 * m * k)
        for a, b in leden:
            staaf(f(*a), f(*b), .075 * m * k)
    ster = [((0, .32), (-.55, .55)), ((0, .32), (.55, .55)), ((-.05, -.15), (-.42, -.68)), ((.05, -.15), (.42, -.68))]
    if houding == 0:
        een(0, 0, 0, ster)
    elif houding == 1:
        een(0, .1, 2.5, [((0, .3), (-.35, .05)), ((0, .3), (.35, .05)), ((-.05, -.15), (-.30, -.40)), ((.05, -.15), (.30, -.40))])
        for h in (0, PI):
            o = [(cx + m * .98 * math.cos(t), cz + m * (.05 + .98 * math.sin(t))) for t in np.linspace(h + .3, h + 2.2, 14)] + [(cx + m * .86 * math.cos(t), cz + m * (.05 + .86 * math.sin(t))) for t in np.linspace(h + 2.2, h + .3, 14)]
            op(o, WIT)
            t = h + 2.2
            op([(cx + m * r * math.cos(t + d), cz + m * (.05 + r * math.sin(t + d))) for r, d in ((.74, 0), (1.10, 0), (.92, .36))], WIT)
    elif houding == 2:
        een(-.52, 0, 0, [((0, .32), (-.42, .60)), ((0, .32), (.50, .34)), ((-.05, -.15), (-.36, -.62)), ((.05, -.15), (.20, -.68))], .92)
        een(.52, 0, 0, [((0, .32), (.42, .60)), ((0, .32), (-.50, .34)), ((-.05, -.15), (-.20, -.68)), ((.05, -.15), (.36, -.62))], .92)
    else:
        een(0, .18, 0, [((0, .32), (-.14, .92)), ((0, .32), (.14, .92)), ((-.05, -.15), (-.10, -.70)), ((.05, -.15), (.10, -.70))])
        for u in (-.42, 0, .42):
            staaf((cx + m * u, cz - m * .82), (cx + m * u, cz - m * (1.02 + .1 * (u == 0))), .05 * m)


def hal():
    p = Part()
    schil(p, ORANJE, "3", True)
    dak(p, True, ORANJE)
    # ---- the sign over the door: letters that burn, a row of lamps, and a man who floats before it
    p.box(-7.6, 7.6, H + .62, H + .84, 14.0, 17.4, "laknieuw", NACHTB, .08).box(-7.75, 7.75, H + .58, H + .80, 13.85, 17.55, "laknieuw", GEEL, .08)
    write_on(p, "ZWEVEN", (1.3, H + .86, 14.75), (-1, 0, 0) if False else (1, 0, 0), (0, 0, 1), 1.95, .10, "bordlicht", "#ffe9b8", spacing=1.08)
    poppetje(p, -5.9, 15.6, 1.15, 0, "#ffb02e", H + .875)
    for x in np.linspace(-7.3, 7.3, 21):
        for z in (14.12, 17.28):
            p.ball((x, H + .90, z), .075, "glow", "#fff0c8", 8, 6)
    return p


def zaal():
    """Everything inside, apart from the outside: on this lies no snow."""
    p = Part()
    s = H - .28
    # ---- inside: walls, frames, trusses, the underside of the roof with bands of light
    for a, b, n in (((-s, -s), (s, -s), (0, 1, 0)), ((-s, s), (-s, -s), (1, 0, 0)), ((s, -s), (s, s), (-1, 0, 0))):
        for z0, z1, c in ((.06, 3.2, "#3f7ea6"), (3.2, 3.5, WIT), (3.5, TOP - .3, BINNEN)):
            vlak(p, [[(a[0], a[1], z), (b[0], b[1], z)] for z in (z0, z1)], "laknieuw", c, n)
    for x0, x1, z0, z1 in ((-s, -D, .06, TOP - .3), (D, s, .06, TOP - .3), (-D, D, HD, TOP - .3)):
        vlak(p, [[(x0, s, z), (x1, s, z)] for z in (z0, z1)], "laknieuw", BINNEN, (0, -1, 0))
    for x in (-D, D):
        p.box(x - .16, x + .16, s - .1, H + .02, .06, HD, "laknieuw", GEEL, .02)
    p.box(-D - .16, D + .16, s - .1, H + .02, HD, HD + .3, "laknieuw", GEEL, .02)
    for y in (-15.2, -10.2, 2.2, 8.0, 14.0):
        for q in (-1, 1):
            ibeam(p, (q * (s - .22), y, .06), (q * (s - .22), y, TOP - 1.5), .34, .26, .04, "lak", "#e9b43a", (1, 0, 0))
        z0, z1 = TOP - 1.75, TOP - .42
        p.box(-s, s, y - .09, y + .09, z1 - .12, z1 + .06, "lak", "#e9b43a", .01).box(-s, s, y - .09, y + .09, z0 - .09, z0 + .09, "lak", "#e9b43a", .01)
        u = np.linspace(-s + .3, s - .3, 19)
        for i in range(18):
            a, b = (z0, z1) if i % 2 else (z1, z0)
            p.cyl((u[i], y, a), (u[i + 1], y, b), .055, "lak", "#e9b43a", 6, caps=False)
    for x0, x1, y0, y1 in ((-s, s, -s, CY - LUIK), (-s, s, CY + LUIK, s), (-s, -LUIK, CY - LUIK, CY + LUIK), (LUIK, s, CY - LUIK, CY + LUIK)):
        vlak(p, [[(x0, y, TOP - .31), (x1, y, TOP - .31)] for y in (y0, y1)], "laknieuw", "#e4eaec", (0, 0, -1))
    for x in (-13.5, -8.2, 8.2, 13.5):
        for y in (-13.0, 5.0, 11.0):
            p.box(x - .16, x + .16, y - 1.7, y + 1.7, TOP - 2.05, TOP - 1.93, "lak", "#5f6a71", .01).box(x - .12, x + .12, y - 1.6, y + 1.6, TOP - 2.09, TOP - 2.04, "glow", "#fff3d6", 0)
    # ---- the floor: a slab with joints, a ring round the tube, an arrow to its door, stripes on the sill
    p.box(-H + .1, H - .1, -H + .1, H - .1, -.25, .06, "concrete", VLOER, 0).box(-D - .9, D + .9, H - .1, H + 3.2, -.25, .04, "concrete", "#aaa59a", 0)
    for u in np.linspace(-12, 12, 5):
        flatten(p, rect(u - .012, u + .012, -H + .5, H - .5), .064, "lijnplaat", "#8a857a")
        flatten(p, rect(-H + .5, H - .5, u - .012, u + .012), .064, "lijnplaat", "#8a857a")
    ring = lambda r, c, z: flatten(p, [(r * math.cos(t), CY + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 73)[:-1]], z, "lijnplaat", c)
    ring(7.3, ORANJE, .068), ring(6.95, WIT, .071), ring(6.6, "#7fb9d8", .074)
    for k in range(3):
        y = 9.6 - 1.7 * k
        flatten(p, [(-1.1, y), (0, y - 1.1), (1.1, y), (1.1, y + .55), (0, y - .55), (-1.1, y + .55)], .072, "lijnplaat", GEEL)
    streepje(p, -D, D, H - .8, H - .25, .066, GEEL, 16)
    # ---- the foot of the tube with its steps and the frame of the door
    p.lathe([(5.30, .05), (5.30, .50), (5.18, .60), (4.52, .62), (4.46, .66), (4.30, .66), (4.30, .05)], "laknieuw", ORANJE, 64, (0, CY, 0))
    p.lathe([(5.32, .22), (5.335, .24), (5.335, .36), (5.32, .38)], "laknieuw", WIT, 64, (0, CY, 0))
    p.lathe([(4.31, .10), (.001, .10)], "laknieuw", "#1d2a33", 48, (0, CY, 0), turn=(0, 2 * PI))
    for k in range(2):
        p.box(-1.5, 1.5, CY + 5.2, CY + 5.95 + .45 * (1 - k) * 1.0, .05, .05 + .19 * (k + 1), "laknieuw", WIT if k else GEEL, .03)
    for q in (-1, 1):
        p.box(q * 1.02 - .09, q * 1.02 + .09, CY + 4.10, CY + 4.46, .64, 3.0, "laknieuw", GEEL, .04)
        p.box(q * .30 - .03, q * .30 + .03, CY + 4.46, CY + 4.54, 1.5, 2.1, "staal", "#d7dde0", .02)
    p.box(-1.11, 1.11, CY + 4.10, CY + 4.46, 2.95, 3.2, "laknieuw", GEEL, .04).box(-.02, .02, CY + 4.30, CY + 4.40, .64, 2.96, "laknieuw", GEEL, .01)
    # ---- the two drums with fans behind it, their pipes into the floor
    for q in (-1, 1):
        c = (q * 8.6, 0, 3.75)
        T = Part().lathe([(2.62, -2.7), (2.62, 2.3), (2.86, 2.62), (2.86, 2.72), (2.50, 2.72), (2.34, 2.3), (2.34, -2.4), (.001, -2.4)], "laknieuw", BLAUW if q < 0 else ROOD, 48)
        T.lathe([(2.64, -1.2), (2.66, -1.15), (2.66, -.65), (2.64, -.6)], "laknieuw", WIT, 48)
        p.put(T, ((c[0], CY - 7.6, c[2]),), R=np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], float) if False else np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0]], float))
        for t in np.linspace(0, PI, 5)[:-1]:
            a = np.array([math.cos(t), 0, math.sin(t)]) * 2.45
            p.cyl(np.array([c[0], CY - 4.86, c[2]]) - a, np.array([c[0], CY - 4.86, c[2]]) + a, .035, "staal", "#d7dde0", 6)
        for r in (.7, 1.4, 2.1):
            p.pipe([(c[0] + r * math.cos(t), CY - 4.84, c[2] + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]], .03, "staal", "#d7dde0", 6, loop=True)
        for y in (-9.4, -6.2):
            p.box(c[0] - 2.2, c[0] + 2.2, CY + y + .7 - .3, CY + y + .7 + .3, .05, 1.5, "lak", "#5f6a71", .04)
        p.pipe([(c[0], CY - 10.0, 5.2), (c[0], CY - 10.6, 6.6), (c[0] - q * .6, CY - 11.0, 9.0), (c[0] - q * .6, CY - 11.0, 14.0), (c[0] - q * .6, CY - 11.2, TOP - .6)], .85, "laknieuw", WIT, 20)
    # ---- the stand of the wheel, with four lamps on a dial
    p.box(7.4 - .5, 7.4 + .5, 2.2 - .38, 2.2 + .30, .05, .32, "laknieuw", NACHTB, .04).box(7.4 - .32, 7.4 + .32, 2.2 - .28, 2.2 + .12, .3, 1.15, "laknieuw", BLAUW, .05)
    p.box(7.4 - .95, 7.4 + .95, 2.2 - .34, 2.2 - .20, 2.35, 3.15, "laknieuw", NACHTB, .06)
    for q in (-1, 1):
        p.cyl((7.4 + q * .62, 2.2 - .27, .3), (7.4 + q * .62, 2.2 - .27, 2.4), .05, "lak", "#5f6a71", 10)
    for k in range(4):
        p.lathe([(.17, 0), (.19, .02), (.19, .05), (.15, .06)], "staal", "#d7dde0", 20, (7.4 - .63 + .42 * k, 0, 0)) if False else None
        x = 7.4 - .63 + .42 * k
        p.pipe([(x + .165 * math.cos(t), 2.2 - .19, 2.75 + .165 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]], .022, "staal", "#d7dde0", 6, loop=True)
        opvlak(p, [(.15 * math.cos(t), .15 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]], (x, 2.2 - .195, 2.75), (1, 0, 0), (0, 0, 1), "laknieuw", "#3b4b57")
    # ---- lockers with helmets on them, seats, and on the back wall four pictures of what one can do here
    for q in (-1, 1):
        for k in range(7):
            y = 7 - 3.6 + 1.2 * k
            c = (ROOD, GEEL, BLAUW, GROEN)[k % 4]
            p.box(q * 17.85, q * 16.85, y - .58, y + .58, .06, 1.96, "laknieuw", c, .03)
            p.box(q * 16.86, q * 16.80, y - .50, y + .50, .20, 1.84, "laknieuw", c, .02).box(q * 16.80, q * 16.77, y + .30, y + .36, .95, 1.25, "staal", "#e3e7e9", .01)
            for z in (1.55, 1.63, 1.71):
                p.box(q * 16.80, q * 16.785, y - .30, y + .10, z - .015, z + .015, "laknieuw", INK, 0)
            if k % 2 == 0:
                p.lathe([(.17, 0), (.185, .06), (.16, .16), (.09, .22), (.001, .24)], "laknieuw", (WIT, ORANJE, BLAUW, GEEL)[k // 2], 18, (q * 17.3, y, 1.96)).box(q * 17.12, q * 17.2, y - .13, y + .13, 1.99, 2.06, "darkglass", "#4a5a66", .02)
        p.box(q * 12.6 - 1.7, q * 12.6 + 1.7, CY + 9.4 - .30, CY + 9.4 + .30, .40, .48, "plank", "#c4935a", .02)
        for x in (-1.2, 1.2):
            p.box(q * 12.6 + x - .05, q * 12.6 + x + .05, CY + 9.4 - .24, CY + 9.4 + .24, .06, .40, "lak", "#5f6a71", .02)
    for k, (x, c) in enumerate(((-14.7, "#2f86c9"), (-4.9 + .3, "#e2362b"), (4.9 - .3, "#2f9b57"), (14.7, "#a05cd0"))):
        p.box(x - 1.75, x + 1.75, -s + .01, -s + .12, 8.8, 12.9, "laknieuw", c, .05).box(x - 1.86, x + 1.86, -s + .005, -s + .07, 8.69, 13.01, "laknieuw", WIT, .05)
        poppetje(p, x, 10.75, 1.55, k, GEEL, -s + .125)
    # ---- kites under the roof
    for x, y, z, c, d in ((-12, 9, 14.2, ROOD, GEEL), (11.5, 10.5, 13.2, BLAUW, WIT), (-11.5, -1.0, 15.4, GROEN, ORANJE), (12.5, -2.0, 14.8, "#a05cd0", GEEL)):
        a, b, cc, dd = np.array([0, 0, 1.5]), np.array([1.05, .15, .35]), np.array([0, 0, -1.7]), np.array([-1.05, -.15, .35])
        m = np.array([0, .28, .35])
        for u, v, kl in ((a, b, c), (b, cc, d), (cc, dd, c), (dd, a, d)):
            P = np.array([m, u, v]) + (x, y, z)
            p.add("laknieuw", np.vstack([P, P]), [(0, 1, 2), (5, 4, 3)], None, None, kl)
        p.pipe([np.array((x, y, z)) + cc, (x + .3, y, z - 2.3), (x - .2, y + .1, z - 2.9), (x + .25, y, z - 3.5)], .02, "laknieuw", WIT, 5)
        for t in (-2.3, -2.9, -3.5):
            p.box(x - .22, x + .22, y - .02, y + .02, z + t - .06, z + t + .06, "laknieuw", c, .01)
        p.cyl((x, y, z + 1.5), (x, y, TOP - 1.8), .012, "laknieuw", WIT, 4)
    return p


def buis():
    """The tube: bent glass, rings of steel, the net at the bottom and a funnel at the top. Origin: its middle on the ground."""
    p = Part()
    t = np.linspace(0, 2 * PI, 65)
    p.sheet(np.array([[(R * math.cos(a), R * math.sin(a), z) for a in t] for z in (NET, HOOG)]), "helder", "#dff2f8", smooth=True)
    for z in (4.0, 7.2, 10.4):
        p.pipe([(R * math.cos(a), R * math.sin(a), z) for a in t[:-1]], .045, "staal", "#d7dde0", 8, loop=True)
    p.lathe([(R - .05, HOOG), (R + .10, HOOG - .10), (R + .16, HOOG + .1), (R + .62, HOOG + .9), (R + .62, HOOG + 1.05), (R + .48, HOOG + 1.0), (R - .05, HOOG + .16)], "laknieuw", ORANJE, 64)
    for k in range(6):
        a = k * PI / 3 + .3
        p.cyl(((R + .5) * math.cos(a), (R + .5) * math.sin(a), HOOG + 1.0), ((R + .3) * math.cos(a), (R + .3) * math.sin(a), TOP - .6), .03, "staal", "#d7dde0", 6)
    # the net: a sail of cord
    n = 15
    for u in np.linspace(-R + .3, R - .3, n):
        L = math.sqrt(max(0, (R - .06) ** 2 - u * u))
        p.cyl((u, -L, NET), (u, L, NET), .014, "laknieuw", WIT, 4, caps=False).cyl((-L, u, NET + .01), (L, u, NET + .01), .014, "laknieuw", WIT, 4, caps=False)
    return p


def ringlicht():
    """A ring of light round the tube, one for every step of the wind."""
    p = Part()
    p.pipe([((R + .10) * math.cos(a), (R + .10) * math.sin(a), 0) for a in np.linspace(0, 2 * PI, 65)[:-1]], .085, "glow", "#ffd24a", 8, loop=True)
    return p


def waaier():
    """A fan of five broad blades, radius 2.25, that blows along +z; its hub is a spiral, so that he sees it turn."""
    p = Part()
    for k in range(5):
        P = []
        for r in np.linspace(.42, 2.25, 9):
            w, h = .42 + .34 * (r - .42) / 1.83, math.radians(52 - 26 * (r - .42) / 1.83)
            m = k * 2 * PI / 5 + .16 * (r - .42)
            P.append([(r * math.cos(m) - u * w * math.cos(h) * math.sin(m), r * math.sin(m) + u * w * math.cos(h) * math.cos(m), u * w * math.sin(h)) for u in np.linspace(-1, 1, 5)])
        P = np.array(P)
        p.sheet(P, "laknieuw", (ROOD, GEEL, BLAUW, GROEN, ORANJE)[k], two=True)
    p.lathe([(.001, -.3), (.46, -.28), (.50, .1), (.40, .34), (.20, .50), (.001, .55)], "laknieuw", WIT, 32)
    a = np.linspace(0, 4 * PI, 50)
    f = lambda q: np.interp(q, [0, .20, .40, .50], [.56, .515, .355, .115])
    r = np.linspace(.03, .47, 50)
    p.sheet(np.array([[(q * math.cos(b), q * math.sin(b), f(q) + .012) for q, b in zip(np.clip(r + d, .001, .49), a)] for d in (-.035, .035)]), "laknieuw", ROOD, two=True)
    return p


def luik():
    """Half of the lid in the roof: its hinge along y at x 0, 4.9 m towards +x; stripes underneath."""
    p = Part()
    for k in range(7):
        y0, y1 = -LUIK + .02 + k * (2 * LUIK - .04) / 7, -LUIK + .02 + (k + 1) * (2 * LUIK - .04) / 7
        p.box(0, LUIK - .02, y0, y1, -.16, .0, "laknieuw", ORANJE if k % 2 else WIT, 0)
    p.box(0, LUIK - .02, -LUIK + .02, LUIK - .02, -.01, .10, "lak", "#a3abb0", .02)
    for y in (-3.4, 0, 3.4):
        p.box(.1, LUIK - .3, y - .08, y + .08, .09, .22, "lak", "#7d868c", .02).cyl((0, y - .3, 0), (0, y + .3, 0), .10, "staal", "#d7dde0", 12)
    return p


def wiel_():
    """The wheel, that turns about y (towards whoever stands before it, +y)."""
    p = Part()
    p.pipe([(.72 * math.cos(a), 0, .72 * math.sin(a)) for a in np.linspace(0, 2 * PI, 49)[:-1]], .055, "laknieuw", ROOD, 12, loop=True)
    for k in range(5):
        a = k * 2 * PI / 5
        p.cyl((.12 * math.cos(a), 0, .12 * math.sin(a)), (.70 * math.cos(a), 0, .70 * math.sin(a)), .035, "laknieuw", ROOD, 8, caps=False).ball((.72 * math.cos(a + .6), .10, .72 * math.sin(a + .6)), .075, "laknieuw", GEEL, 12, 8)
    p.cyl((0, -.30, 0), (0, .08, 0), .14, "staal", "#d7dde0", 20).ball((0, .08, 0), .13, "laknieuw", GEEL, 16, 8)
    return p


def lampje():
    p = Part()
    p.lathe([(.15, 0), (.13, .03), (.07, .055), (.001, .062)], "glow", "#ffd24a", 20)
    q = Part()
    return q.put(p, ((0, 0, 0),), R=np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0]], float))


def bal_():
    p = Part()
    n = 24
    t = np.linspace(0, 2 * PI, n + 1)
    for k in range(6):
        a = t[k * 4:k * 4 + 5]
        p.sheet(np.array([[(.42 * math.cos(b) * math.cos(h), .42 * math.cos(b) * math.sin(h), .42 * math.sin(b)) for h in a] for b in np.linspace(-PI / 2 + .02, PI / 2 - .02, 13)]), "laknieuw", (ROOD, WIT, GEEL, WIT, BLAUW, WIT)[k])
    for q in (-1, 1):
        p.ball((0, 0, q * .40), .07, "laknieuw", WIT, 12, 6)
    return p


def dicht(nummer, kleur):
    p = Part()
    schil(p, kleur, nummer, False)
    dak(p, False, kleur)
    p.box(-D - .9, D + .9, H - .1, H + 3.2, -.25, .04, "concrete", "#aaa59a", 0)
    streepje(p, -D, D, H + .8, H + 1.35, .045, GEEL, 16)
    # crates and a trolley before it, close to the wall
    for x, y, z, c in ((-15.5, H + .95, 0, "#b98a52"), (-14.1, H + .9, 0, "#c79a66"), (-14.9, H + .9, 1.1, "#a9794a")):
        p.box(x - .6, x + .6, y - .5, y + .5, z + .04, z + 1.12, "plank", c, .03)
        for u in (-.45, .45):
            p.box(x + u - .06, x + u + .06, y - .53, y + .53, z + .05, z + 1.11, "plank", "#8f6b3f", .01)
    return p


def bouw():
    return {"WindHal": hal, "WindZaal": zaal, "WindBuis": buis, "WindRing": ringlicht, "WindWaaier": waaier, "WindLuik": luik, "WindWiel": wiel_, "WindLamp": lampje, "WindBal": bal_,
            "Loods1": lambda: dicht("1", BLAUW), "Loods2": lambda: dicht("2", GROEN)}


def foto(obs, out, put):
    b = lambda n, *a, **k: put(n, *a, **k) if n in obs else None
    b("WindHal", 0, 0, 0), b("WindZaal", 0, 0, 0), b("WindBuis", 0, CY, 0), b("WindWaaier", 0, CY, .25), b("WindWiel", 7.4, 2.35, 1.45)
    b("WindRing", 0, CY, NET + RISES[1]), b("WindBal", 1, CY + 1, 4), b("WindBal", -1.5, CY, 5.4), b("Loods2", -46, 0, 0), b("Loods1", -92, 0, 0)
    b("WindLuik", -LUIK, CY, TOP)
    stage(-.02)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    m = (1500, 860)
    beeld(out / "w1.png", (22, 52, 5), (-2, 10, 8), 24, m)
    beeld(out / "w2.png", (6, 22, 2.2), (-.5, -6, 5.5), 18, m)
    beeld(out / "w3.png", (-9, 9, 1.8), (3, -4, 3.5), 20, m)
    beeld(out / "w4.png", (0, 5.6, 4.6), (0, -4, 5.0), 17, m)
    beeld(out / "w5.png", (10.5, 5.4, 1.8), (6.6, 1.5, 1.7), 24, m)
    beeld(out / "w6.png", (0, CY, 1.4), (0, CY + .3, 20), 14, m)
    beeld(out / "w7.png", (30, 40, 44), (-20, -4, 8), 26, m)
    beeld(out / "w8.png", (-70, 60, 4), (-60, 10, 8), 22, m)


if __name__ == "__main__":
    go(bouw(), foto)
