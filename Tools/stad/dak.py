"""What lies on the flat roofs of the tall buildings, to see from a helicopter: a pool, a garden, solar panels with a
water tank, a sports court. Each 8 m square; the middle stays free (a star or a machine may stand there)."""
from gereed import *
from straat import parasol, table

RED, BLUE, YELLOW, GREEN, PINK, TEAL = "#e8362f", "#1f6fd0", "#ffc52e", "#2fa84f", "#ff6fa8", "#1fb5a8"


def bed(p, x, y, yaw, col):
    """A sunbed, 1.9 m long, its head at -x."""
    q = Part()
    q.box(-.95, .95, -.32, .32, .24, .30, "paint", WHITE, .02)
    q.box(-.30, .92, -.29, .29, .30, .37, "fabric", col, .03)
    b = Part().box(0, .72, -.29, .29, 0, .07, "fabric", col, .03)
    a = math.radians(142)
    q.put(b, [(-.28, 0, .33)], R=np.array([[math.cos(a), 0, -math.sin(a)], [0, 1, 0], [math.sin(a), 0, math.cos(a)]]) @ np.diag([1, -1, -1]))
    for sx in (-.8, .8):
        for sy in (-.26, .26):
            q.box(sx - .03, sx + .03, sy - .03, sy + .03, 0, .25, "paint", WHITE, 0)
    p.put(q, [(x, y, .10)], yaw)


def railing(p, w, col=WHITE, h=1.0):
    for s in (-1, 1):
        for z in (.45, h):
            p.box(-w, w, s * w - .02, s * w + .02, z - .02, z + .02, "gloss", col, 0)
            p.box(s * w - .02, s * w + .02, -w, w, z - .02, z + .02, "gloss", col, 0)
    for k in range(9):
        t = -w + k * w / 4
        for s in (-1, 1):
            p.box(t - .02, t + .02, s * w - .02, s * w + .02, .05, h, "gloss", col, 0)
            p.box(s * w - .02, s * w + .02, t - .02, t + .02, .05, h, "gloss", col, 0)


def zwembad():
    p, rng = Part(), np.random.default_rng(2)
    p.box(-4, 4, -4, 4, 0, .10, "wood", "#d8a873", .01)
    for k in range(20):                                            # planks
        p.box(-3.98, 3.98, -3.98 + k * .4, -3.98 + k * .4 + .015, .10, .104, "wood", "#7a5230", 0)
    o, i = rrect(-3.6, 3.6, -3.55, -1.15, .5, 6), rrect(-3.35, 3.35, -3.3, -1.4, .35, 6)
    p.plate(o, (i,), .30, .22, "gloss", WHITE)
    p.plate(i, (), .22, 0, "gloss", "#1fc4e8")
    for k in range(4):                                             # light stripes on the water
        p.box(-3.0 + k * 1.7, -2.1 + k * 1.7, -2.6 + .3 * (k % 2), -2.55 + .3 * (k % 2), .222, .226, "gloss", "#c9f6ff", 0)
    # a swimming ring and a ball
    for n in range(8):
        a, b = n * PI / 4, (n + 1) * PI / 4
        p.lathe([(.30, .22), (.42, .20), (.52, .28), (.42, .38), (.30, .32), (.30, .22)], "gloss", (RED, WHITE)[n % 2], 4, (1.8, -2.3, 0), turn=(a, b))
    p.ball((-1.6, -2.1, .34), .20, "gloss", YELLOW, 14, 8)
    for k, x in enumerate((-3.0, -1.9, 1.9, 3.0)):
        bed(p, x, 2.55, PI / 2, (PINK, YELLOW, TEAL, BLUE)[k])
    for x, c in ((-2.45, RED), (2.45, BLUE)):
        p.put(parasol(c, WHITE, 1.35, 2.5), [(x, 3.1, .10)])
    for x in (-3.6, 3.6):
        bloembak(p, x - .22, x + .22, -.6, 1.2, .10, .5, rng, "#ffffff", (PINK, "#ffffff", YELLOW))
    railing(p, 3.96)
    return p


def boompje(p, x, y, r, h, rng, cols=("#3f7a2c", "#5c9a38", "#79b548")):
    p.cyl((x, y, .1), (x, y, h), .07, "wood", "#6b4a30", 8)
    groen(p, (x - r, y - r, h - .25), (x + r, y + r, h + 1.5 * r), int(420 * r * r), rng, .24, cols)


def tuin():
    p, rng = Part(), np.random.default_rng(6)
    p.box(-4, 4, -4, 4, 0, .10, "stone", "#e6dcc8", .01)
    for sx in (-1, 1):
        for sy in (-1, 1):
            x0, x1, y0, y1 = sorted((sx * .9, sx * 3.75)) + sorted((sy * .9, sy * 3.75))
            p.box(x0, x1, y0, y1, .10, .24, "stone", "#c9b48f", .02)
            p.box(x0 + .1, x1 - .1, y0 + .1, y1 - .1, .20, .27, "fabric", "#5aa03a", .02)
            groen(p, (x0 + .15, y0 + .15, .22), (x1 - .15, y1 - .15, .42), 260, rng, .16)
            boompje(p, sx * 2.9, sy * 2.9, .75, 1.5, rng, (("#e88fb8", "#f4b6d0", "#ffffff") if sx == sy else ("#3f7a2c", "#5c9a38", "#79b548")))
            bloesem(p, (x0 + .2, y0 + .2, .36), (x1 - .2, y1 - .2, .52), 46, rng, (RED, YELLOW, PINK, WHITE, "#8a5be0"), 1.5)
    for s in (-1, 1):
        p.box(s * 3.3 - .22, s * 3.3 + .22, -.7, .7, .10, .50, "wood", "#c8905a", .02)
    railing(p, 3.96, "#1f4a3c")
    pts = []
    for k in range(4):                                             # bulbs from corner to corner
        a, b = [(-3.9, -3.9), (3.9, -3.9), (3.9, 3.9), (-3.9, 3.9)][k], [(3.9, -3.9), (3.9, 3.9), (-3.9, 3.9), (-3.9, -3.9)][k]
        p.cyl((*a, .1), (*a, 2.9), .04, "gloss", "#1f4a3c", 8)
        for t in np.linspace(0, 1, 9)[:-1]:
            pts.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, 2.88 - 1.4 * t * (1 - t)))
    bulbs(p, pts, .07)
    return p


def zon():
    p = Part()
    p.box(-4, 4, -4, 4, 0, .06, "stone", "#cfd2d0", .01)
    a = math.radians(24)
    R = np.array([[1, 0, 0], [0, math.cos(a), math.sin(a)], [0, -math.sin(a), math.cos(a)]])
    for y in (-3.0, 1.35, 3.15):
        q = Part()
        for k in range(4):
            x = -3.75 + k * 1.9
            q.box(x, x + 1.8, -.75, .75, 0, .05, "gloss", "#dfe6ea", .004)
            q.box(x + .05, x + 1.75, -.70, .70, .045, .056, "gloss", "#12306e", 0)
            for j in range(1, 6):
                q.box(x + .05 + j * .283, x + .058 + j * .283, -.70, .70, .056, .058, "gloss", "#8fb0e0", 0)
            for j in range(1, 5):
                q.box(x + .05, x + 1.75, -.70 + j * .28, -.692 + j * .28, .056, .058, "gloss", "#8fb0e0", 0)
        p.put(q, [(0, y, .75)], R=R)
        for x in (-3.4, -.1, 3.4):
            p.box(x - .03, x + .03, y - .55, y - .49, .05, 1.0, "steel", "#9aa4aa", 0)
            p.box(x - .03, x + .03, y + .49, y + .55, .05, .55, "steel", "#9aa4aa", 0)
    return p


def watertoren():
    """A round wooden water tank on legs, 5.6 m high."""
    p = Part()
    for sx in (-.8, .8):
        for sy in (-.8, .8):
            p.box(sx - .07, sx + .07, sy - .07, sy + .07, 0, 2.0, "gloss", "#7a3a2a", .01)
    for s in (-1, 1):
        p.pipe([(-.8, s * .8, .2), (.8, s * .8, 1.8)], .03, "gloss", "#7a3a2a", 6)
        p.pipe([(s * .8, -.8, .2), (s * .8, .8, 1.8)], .03, "gloss", "#7a3a2a", 6)
    p.box(-1.1, 1.1, -1.1, 1.1, 2.0, 2.12, "gloss", "#7a3a2a", .02)
    for k in range(6):
        p.lathe([(0, 2.12 + k * .38), (1.12, 2.12 + k * .38), (1.12, 2.50 + k * .38), (0, 2.50 + k * .38)], "paint", (RED, WHITE)[k % 2], 24)
    p.lathe([(0, 4.40), (1.28, 4.40), (1.28, 4.46), (0, 5.5)], "gloss", "#2f7fd0", 24)
    p.ball((0, 0, 5.52), .14, "gloss", YELLOW, 12, 8)
    p.pipe([(1.16, 0, .1), (1.16, 0, 4.4)], .03, "steel", "#cfd6da", 6)
    p.pipe([(1.16, .35, .1), (1.16, .35, 4.4)], .03, "steel", "#cfd6da", 6)
    for k in range(12):
        p.pipe([(1.16, 0, .3 + k * .35), (1.16, .35, .3 + k * .35)], .02, "steel", "#cfd6da", 5)
    return p


def veld():
    p = Part()
    p.box(-4, 4, -4, 4, 0, .08, "rubber", "#e8613a", .01)
    p.box(-3.3, 3.3, -3.6, 3.6, .08, .085, "rubber", "#2f8fd0", 0)
    line = lambda x0, x1, y0, y1: p.box(x0, x1, y0, y1, .085, .09, "paint", WHITE, 0)
    for s in (-1, 1):
        line(s * 3.2 - .04, s * 3.2 + .04, -3.5, 3.5)
        line(-3.2, 3.2, s * 3.5 - .04, s * 3.5 + .04)
        line(-1.2, 1.2, s * 1.9 - .04, s * 1.9 + .04)
        for t in (-1, 1):
            line(t * 1.2 - .04, t * 1.2 + .04, min(s * 1.9, s * 3.5), max(s * 1.9, s * 3.5))
        # a hoop
        p.pipe([(0, s * 3.85, .08), (0, s * 3.85, 2.9), (0, s * 3.45, 3.2)], .06, "gloss", YELLOW, 10)
        p.box(-.75, .75, s * 3.42 - .03, s * 3.42 + .03, 2.75, 3.75, "gloss", WHITE, .02)
        p.box(-.30, .30, s * 3.385 - .006, s * 3.385 + .006, 2.95, 3.35, "gloss", RED, 0)
        a = np.linspace(0, 2 * PI, 19)[:-1]
        p.pipe([(.25 * math.cos(t), s * 3.12 + .25 * math.sin(t), 2.95) for t in a], .02, "gloss", RED, 6, loop=True)
    line(-3.2, 3.2, -.04, .04)
    p.lathe([(.86, .086), (.94, .086), (.94, .091), (.86, .091), (.86, .086)], "paint", WHITE, 32)
    for s in (-1, 1):                                              # the net round it
        for z in (.6, 1.2, 1.8):
            p.box(-3.95, 3.95, s * 3.95 - .012, s * 3.95 + .012, z - .012, z + .012, "gloss", GREEN, 0)
            p.box(s * 3.95 - .012, s * 3.95 + .012, -3.95, 3.95, z - .012, z + .012, "gloss", GREEN, 0)
        for k in range(9):
            t = -3.95 + k * .9875
            p.box(t - .025, t + .025, s * 3.95 - .025, s * 3.95 + .025, .06, 1.85, "gloss", GREEN, 0)
            p.box(s * 3.95 - .025, s * 3.95 + .025, t - .025, t + .025, .06, 1.85, "gloss", GREEN, 0)
    p.ball((1.7, .9, .21), .125, "gloss", "#ff8a2e", 14, 8)
    return p


def alle(parts):
    for n, f in (("Dak1", zwembad), ("Dak2", tuin), ("Dak3", zon), ("Dak4", veld), ("Watertoren", watertoren)):
        parts[n] = f()
