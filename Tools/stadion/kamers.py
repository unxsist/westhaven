"""The rooms behind the glass of the stadium: six of two windows wide (fan shop, football cafe, cups, fitness, press, children's corner) and four of
one window (laundry, kitchen, boots, stairs), rendered on one sheet: Art/Stadion/Bouw/Tex/T_StadionKamer_D.png, 2048 square. Before this the
cabins of the ship lay behind it: beds. usage: blender -b --python kamers.py -- [samples] [names of rooms ...]
A room is seen from +y through an opening of W x H at y=0; the walls stand exactly at its edges, so that what the glass shows is right
from every side (Tools/StadionBouw.py: M_StadionKamer has the same W, H, Deep and Eye)."""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "plek"), str(HERE.parent / "ship")]
import bpy
import look
import basis
from basis import *
import bouw
from bouw import shirt, schoenen, beker, turned, R_, GOUD, ROOD
from stadion import words, voetbal, ster

ROOT = HERE.parents[1]
TEX, TMP = ROOT / "Art" / "Stadion" / "Bouw" / "Tex", ROOT / "obj" / "kamers"
W2, W1, H, D, EYE = 5.618, 2.809, 3.1, 4.6, 7.0
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
SAMPLES = int(argv[0]) if argv and argv[0].isdigit() else 64
ONLY = {a for a in argv if not a.isdigit()}
rng = np.random.default_rng(5)
HUID = ("#f0c4a0", "#c98a5e", "#8a5a3a", "#e6b088", "#5f3d28")
HAAR = ("#3a2416", "#e0b04a", "#1c1512", "#8a4a22", "#c9c4bc", "#6b3a1c")


def pick(*c):
    return c[rng.integers(0, len(c))]


def lamp_at(p, col=(1, .86, .66), power=40, size=.15):
    d = bpy.data.lights.new("l", "POINT")
    d.energy, d.color, d.shadow_soft_size = power, col, size
    o = bpy.data.objects.new("l", d)
    o.location = (p[0], -p[1], p[2])
    bpy.context.scene.collection.objects.link(o)


def mens(p, x, y, yaw=0., pose="sta", top=None, s=1., broek=None, z=0.):
    """Somebody, looking to the glass (+y) at yaw 0. top None: the shirt of the club. pose: sta, juich, zit, wijs, draag"""
    q, zit = Part(), pose == "zit"
    huid, haar, broek = pick(*HUID), pick(*HAAR), broek or pick("#2b4a78", "#23272c", "#6b7078", "#7a5a3c")
    dz = -.40 if zit else 0.
    prof = [(.125, .82 + dz), (.165, .95 + dz), (.185, 1.22 + dz), (.170, 1.38 + dz), (.06, 1.46 + dz)]
    for k in range(12):                                   # stripes: a slice of the body each
        a = 2 * PI * k / 12
        q.lathe(prof, "fabric", top or (SNOWY, BLACK)[k % 2], 3, turn=(a, a + 2 * PI / 12), hard=80, squash=.68)
    q.cyl((0, 0, 1.44 + dz), (0, 0, 1.52 + dz), .05, "paint", huid, 10)
    q.ball((0, .01, 1.63 + dz), .118, "paint", huid, 18, 12)
    q.ball((0, -.022, 1.665 + dz), .124, "fabric", haar, 18, 12)
    if rng.random() < .4:
        q.ball((0, -.06, 1.60 + dz), .128, "fabric", haar, 18, 12)
    for i in (-1, 1):
        q.ball((i * .042, .112, 1.635 + dz), .015, "gloss", "#16181b", 8, 6)
    q.pipe(curve([(-.045, .108, 1.585 + dz), (0, .121, 1.570 + dz), (.045, .108, 1.585 + dz)], 5), .007, "paint", "#a8322a", 5)
    for i in (-1, 1):
        if zit:
            q.pipe(curve([(i * .09, 0, .46), (i * .10, .30, .50), (i * .10, .42, .44), (i * .10, .43, .08)], 6), .072, "fabric", broek, 10)
            q.box(i * .10 - .05, i * .10 + .05, .38, .62, 0, .09, "gloss", SNOWY, .03)
        else:
            q.pipe([(i * .085, 0, .86), (i * .095, .015, .46), (i * .10, 0, .08)], .072, "fabric", broek, 10)
            q.box(i * .10 - .05, i * .10 + .05, -.08, .18, 0, .09, "gloss", SNOWY, .03)
        sh = (i * .19, 0, 1.36 + dz)
        el, ha = dict(sta=((i * .27, -.02, 1.10), (i * .25, .10, .86)), juich=((i * .34, .02, 1.56), (i * .30, .06, 1.90)), zit=((i * .27, .06, 1.10 + dz), (i * .13, .34, 1.12 + dz)),
                      wijs=(((i * .34, .10, 1.42), (i * .50, .22, 1.62)) if i > 0 else ((i * .27, -.02, 1.10), (i * .25, .10, .86))), draag=((i * .27, .08, 1.10), (i * .16, .36, 1.10)))[pose]
        q.pipe(curve([sh, el, ha], 6), .048, "fabric", top or BLACK, 8)
        q.ball(ha, .055, "paint", huid, 10, 7)
    p.put(q, [(x, y, z)], yaw=yaw, scale=s)


def schoen(p, x, y, z, col):
    """A pair of boots from the side, as in a shop."""
    for i, dy in enumerate((-.06, .06)):
        dx = .03 * i
        p.sweep([(x - .12 + dx, y + dy, z + .075), (x - .04 + dx, y + dy, z + .075), (x + .05 + dx, y + dy, z + .055), (x + .135 + dx, y + dy, z + .040)],
                np.array([(-.042, -.05), (.042, -.05), (.042, .03), (.02, .055), (-.02, .055), (-.042, .03)]), "gloss", col, up=(0, 0, 1))
        p.box(x - .125 + dx, x - .035 + dx, y + dy - .038, y + dy + .038, z + .08, z + .150, "gloss", col, .02)
        p.box(x - .13 + dx, x + .145 + dx, y + dy - .044, y + dy + .044, z + .012, z + .028, "gloss", SNOWY, .006)
        p.box(x - .02 + dx, x + .05 + dx, y + dy + .030, y + dy + .046, z + .05, z + .09, "gloss", SNOWY if col != SNOWY else BLACK, .004)


def sjaal(p, x, y, z, w=.18, h=1.1):
    n = 9
    for k in range(n):
        p.box(x - w / 2, x + w / 2, y, y + .025, z - h * (k + 1) / n, z - h * k / n, "fabric", (SNOWY, BLACK)[k % 2], .003)
    for i in np.linspace(-w / 2 + .02, w / 2 - .02, 6):
        p.box(x + i - .006, x + i + .006, y + .004, y + .016, z - h - .07, z - h, "fabric", SNOWY, 0)


def doos(p, w, vloer, muur, rand=BLACK, plafond="#efece6", streep=True):
    """The room itself."""
    a = w / 2
    p.box(-a - .2, a + .2, -D - .2, .0, -.1, 0, "paint", vloer, 0)
    p.box(-a - .2, a + .2, -D - .2, .0, H, H + .1, "paint", plafond, 0)
    p.box(-a - .2, -a, -D - .2, .0, 0, H, "paint", muur, 0)
    p.box(a, a + .2, -D - .2, .0, 0, H, "paint", muur, 0)
    p.box(-a, a, -D - .2, -D, 0, H, "paint", muur, 0)
    for z0, z1, c in ((0, .14, rand),) + (((1.02, 1.10, rand), (1.14, 1.17, rand)) if streep else ()):
        p.box(-a, a, -D, -D + .015, z0, z1, "paint", c, 0)
        for s in (-1, 1):
            p.box(min(s * a, s * (a - .015)), max(s * a, s * (a - .015)), -D, 0, z0, z1, "paint", c, 0)


def spots(p, w, n, power=34, y=(-1.2, -3.2), col="#fff0d2"):
    for x in (np.arange(n) + .5) / n * w - w / 2:
        for yy in y:
            p.cyl((x, yy, H - .03), (x, yy, H + .02), .13, "lamp", rgb(col), 18)
            lamp_at((x, yy, H - .75), power=power * .62, size=.3)


def hanglamp(p, x, y, z=2.1, col=BLACK):
    p.cyl((x, y, z + .2), (x, y, H), .008, "steel", "#33373b", 6)
    p.lathe([(.05, z + .24), (.09, z + .20), (.24, z), (.23, z), (.08, z + .185)], "gloss", col, 28, at=(x, y, 0), hard=60)
    p.ball((x, y, z + .07), .065, "lamp", rgb("#ffd9a0"), 12, 8)
    lamp_at((x, y, z - .12), power=22)


def tafel(p, x, y, r=.42, h=.74, top="#c98d4f"):
    p.cyl((x, y, h - .04), (x, y, h), r, "wood", top, 32)
    p.cyl((x, y, .03), (x, y, h - .04), .035, "steel", "#33373b", 12)
    p.cyl((x, y, 0), (x, y, .03), .24, "gloss", BLACK, 24)


def kruk(p, x, y, h=.46, col=BLACK):
    p.cyl((x, y, h - .05), (x, y, h), .19, "fabric", col, 24)
    for a in range(4):
        c, s = np.cos(a * PI / 2 + .7), np.sin(a * PI / 2 + .7)
        p.cyl((x + .10 * c, y + .10 * s, h - .05), (x + .19 * c, y + .19 * s, 0), .014, "steel", "#d5d9db", 8)


def glas(p, x, y, z, col):
    p.cyl((x, y, z), (x, y, z + .15), .038, "gloss", col, 12, r2=.046)
    p.cyl((x + .01, y, z + .1), (x + .03, y, z + .24), .005, "paint", ROOD, 5)


def tv(p, x, y, z, w=1.5):
    """A screen with the match on it."""
    h = w * .58
    p.box(x - w / 2 - .04, x + w / 2 + .04, y, y + .05, z - h / 2 - .04, z + h / 2 + .04, "gloss", "#101214", .01)
    for k in range(6):
        a = x - w / 2 + w * k / 6
        p.box(a, a + w / 6, y + .05, y + .056, z - h / 2, z + h / 2, "lamp", rgb(("#1c6a26", "#247a30")[k % 2]), 0)
    t = .012
    for x0, x1, z0, z1 in ((x - t, x + t, z - h / 2, z + h / 2), (x - w / 2 + .05, x - w / 2 + .05 + t, z - h * .3, z + h * .3), (x - w / 2 + .05, x - w * .3, z + h * .3 - t, z + h * .3), (x - w / 2 + .05, x - w * .3, z - h * .3, z - h * .3 + t), (x - w * .3 - t, x - w * .3, z - h * .3, z + h * .3)):
        p.box(x0, x1, y + .056, y + .06, z0, z1, "lamp", rgb("#ffffff"), 0)
    for k in range(9):
        a, b = x + rng.uniform(-.44, .44) * w, z + rng.uniform(-.40, .38) * h
        p.box(a - .014, a + .014, y + .06, y + .064, b, b + .055, "lamp", rgb((SNOWY, "#2fb457")[k % 2]), 0)
        p.ball((a, y + .062, b + .068), .013, "lamp", rgb("#f0c4a0"), 8, 6)


# ---------------------------------------------------------------- two windows wide
def winkel(p):
    """The fan shop: shirts on rails, a wall of scarves, balls, caps, a big shirt on a doll, the till."""
    doos(p, W2, "#8f8a80", "#f1efe9")
    p.box(-2.75, 2.75, -D, -D + .05, 2.52, 2.95, "gloss", BLACK, .01)
    for k in range(9):
        voetbal(p, (-2.4 + k * .6, -D + .10, 2.735), .13, 40, 20)
    for k in range(9):                                    # scarves on the wall
        sjaal(p, -2.55 + k * .24, -D + .03, 2.42, .19, 1.15)
    for r in range(3):                                    # shelves with balls and caps
        p.box(-.25, 1.2, -D, -D + .34, .55 + r * .62, .585 + r * .62, "wood", "#c98d4f", .008)
        for k in range(5):
            x, z = -.08 + k * .28, .585 + r * .62
            if r == 1:
                p.lathe([(.12, 0), (.118, .05), (.09, .11), (.0, .13)], "fabric", (BLACK, SNOWY, ROOD, "#1f6fd0", GOUD)[k], 18, at=(x, -D + .17, z), hard=60)
                p.box(x - .07, x + .07, -D + .26, -D + .38, z + .005, z + .02, "fabric", (BLACK, SNOWY, ROOD, "#1f6fd0", GOUD)[k], .004)
            else:
                voetbal(p, (x, -D + .17, z + .12), .115, 40, 20)
    for x0, y, n, c in ((-2.4, -2.9, 9, 0), (1.45, -D + .5, 9, 0), (1.3, -2.1, 10, None)):       # rails with shirts
        p.cyl((x0, y, 1.62), (x0 + n * .13, y, 1.62), .015, "steel", "#d5d9db", 8)
        for e in (0, n * .13):
            p.cyl((x0 + e, y, 0), (x0 + e, y, 1.62), .018, "steel", "#d5d9db", 8)
        for k in range(n):
            q = shirt(Part(), None, 0 if c == 0 else k % 4)
            p.put(q, [(x0 + .07 + k * .13, y, 1.60)], yaw=.95, scale=1.15)
    p.cyl((-.95, -1.5, 0), (-.95, -1.5, .35), .42, "gloss", BLACK, 36)                            # the doll with his shirt in the window
    p.cyl((-.95, -1.5, .35), (-.95, -1.5, .40), .42, "goud", GOUD, 36)
    mens(p, -.95, -1.5, -.15, "juich", z=.40)
    p.box(.35, 1.25, -3.1, -2.6, 0, .95, "gloss", SNOWY, .03)                                       # the till, with somebody behind it
    p.box(.30, 1.30, -3.15, -2.55, .95, 1.0, "wood", "#c98d4f", .01)
    p.box(.55, .85, -2.95, -2.75, 1.0, 1.25, "gloss", "#23272c", .02)
    mens(p, .82, -3.45, .1, "wijs", "#d8242b")
    mens(p, 2.2, -1.15, 2.7, "draag", "#3b78c2", .72)
    mens(p, -2.1, -1.5, .9, "sta", None, 1.)
    spots(p, W2, 4)


def kantine(p):
    """The football cafe: a bar, round tables with people, the match on two screens, pennants."""
    doos(p, W2, "#a87850", "#454c55", GOUD, "#565d66")
    p.box(-2.7, .5, -3.7, -3.15, 0, 1.06, "wood", "#7c5334", .03)
    p.box(-2.75, .55, -3.75, -3.05, 1.06, 1.11, "gloss", "#23272c", .015)
    for k in range(7):
        p.box(-2.6 + k * .44, -2.6 + k * .44 + .22, -3.15, -3.13, .1, .98, "paint", SNOWY, .005)
    for r in range(3):                                    # bottles
        p.box(-2.6, .4, -D, -D + .24, 1.35 + r * .42, 1.375 + r * .42, "wood", "#a5744a", .006)
        for k in range(18):
            x, z = -2.5 + k * .165, 1.375 + r * .42
            p.lathe([(.036, 0), (.036, .15), (.014, .21), (.014, .26), (0, .26)], "gloss", pick("#e8562a", "#2fb457", "#3fb4d8", GOUD, ROOD, SNOWY), 12, at=(x, -D + .12, z), hard=50)
    p.box(-2.6, .4, -D + .235, -D + .245, 2.62, 2.66, "lamp", rgb("#ffcf8f"), 0)
    tv(p, 1.68, -D + .02, 2.02, 1.7)
    for x, s in ((-1.9, "sta"), (-.7, "wijs")):
        mens(p, x, -4.02, 0, s, "#d8242b")
    for x in (-1.3, -.1):
        kruk(p, x, -2.8, .72)
        mens(p, x, -2.82, 2.6, "zit", None, 1., z=.27)
    for x, y in ((-1.75, -1.25), (1.55, -1.45), (.25, -1.9)):
        tafel(p, x, y)
        for k, (dx, dy, yaw) in enumerate(((-.72, -.10, -1.2), (.72, -.10, 1.2), (0., -.78, 0))):
            kruk(p, x + dx, y + dy)
            if (k + int(x * 3)) % 4 != 3:
                mens(p, x + dx, y + dy, yaw, "zit", None if rng.random() < .7 else pick("#3b78c2", "#35a84a", GOUD), pick(1., 1., .84))
            a = k * 2.1 + .5
            glas(p, x + .22 * np.cos(a), y + .22 * np.sin(a), .74, pick("#ff9a2a", "#ffd23f", "#ff5f6f"))
        p.cyl((x, y, .74), (x, y, .755), .14, "gloss", SNOWY, 20)
        for k in range(6):
            p.ball((x + .06 * np.cos(k), y + .06 * np.sin(k), .775), .030, "paint", "#d99a3c", 10, 6)
        hanglamp(p, x, y, 2.05)
    for k in range(12):                                   # pennants across the room
        x = -2.7 + k * .49
        upright(p, np.array([(x, 2.96), (x + .15, 2.62), (x + .30, 2.96)]), (), -.9, .01, "fabric", (SNOWY, GOUD, "#3fb4d8", ROOD)[k % 4])
    lamp_at((-1.4, -1.6, 2.5), power=50, size=.4)
    lamp_at((1.4, -1.6, 2.5), power=50, size=.4)
    lamp_at((-1, -4.1, 2.4), power=26)


def eregalerij(p):
    """The room of the cups: a lit wall of them, a long table with chairs, the ball of the final in a glass box."""
    doos(p, W2, "#3a2d24", "#e9e4d8", "#23272c")
    p.box(-2.6, 2.6, -D, -D + .42, .35, 2.75, "wood", "#5a3c28", .02)
    for r in range(3):
        for c in range(7):
            x, z = -2.22 + c * .74, .48 + r * .76
            p.box(x - .33, x + .33, -D + .40, -D + .43, z, z + .68, "paint", "#0f1216", 0)
            p.box(x - .30, x + .30, -D + .425, -D + .432, z + .63, z + .655, "lamp", rgb("#ffe2b0"), 0)
            if (r * 3 + c) % 5 == 4:
                p.put(voet(), [(x, -D + .55, z + .20)], scale=1.)
            else:
                p.put(beker(), [(x, -D + .56, z)], scale=.80 + .10 * ((r + c) % 3))
    lamp_at((-1.5, -D + 1.1, 2.6), power=30)
    lamp_at((1.5, -D + 1.1, 2.6), power=30)
    p.box(-1.9, 1.5, -2.55, -1.65, .70, .77, "wood", "#7c5334", .03)
    for x in (-1.5, 1.1):
        p.box(x - .1, x + .1, -2.3, -1.9, 0, .7, "gloss", BLACK, .02)
    for k in range(5):
        x = -1.6 + k * .7
        for y, s in ((-2.95, 1), (-1.25, -1)):
            p.box(x - .22, x + .22, y - .22, y + .22, .42, .50, "fabric", BLACK, .03)
            p.box(x - .22, x + .22, y - s * .26, y - s * .20, .50, 1.02, "fabric", (BLACK, SNOWY)[k % 2], .03)
            p.cyl((x, y, 0), (x, y, .42), .03, "steel", "#d5d9db", 8)
        if k in (1, 3):
            mens(p, x, -2.95, 0, "zit", "#23272c" if k == 1 else SNOWY)
    p.cyl((2.25, -1.5, 0), (2.25, -1.5, .95), .27, "gloss", SNOWY, 30)
    voetbal(p, (2.25, -1.5, 1.17), .20, 48, 24)
    mens(p, 1.95, -2.55, -.5, "wijs", None, .72)
    for s in (-1, 1):                                    # flags in the corners
        p.cyl((s * 2.55, -3.5, 0), (s * 2.55, -3.5, 2.5), .02, "goud", GOUD, 10)
        for k in range(6):
            p.box(s * 2.55 - (.46 if s > 0 else 0), s * 2.55 + (0 if s > 0 else .46), -3.51, -3.49, 2.45 - .16 * (k + 1), 2.45 - .16 * k, "fabric", (SNOWY, BLACK)[k % 2], 0)
    spots(p, W2, 3, 26, (-1.6,))


def voet():
    q = Part()
    q.cyl((0, 0, -.2), (0, 0, -.12), .14, "gloss", BLACK, 24)
    voetbal(q, (0, 0, .05), .17, 48, 24)
    return q


def fitness(p):
    """Where the players train: bikes, wall bars, mats, big coloured balls, weights, a mirror with lamps."""
    doos(p, W2, "#4f565e", "#dfe6ea", "#23272c")
    p.box(-2.6, -.6, -D, -D + .02, .5, 2.4, "gloss", "#a9c8d8", 0)
    for x in np.arange(-.2, 2.7, .95):                    # wall bars
        for s in (0, .85):
            p.box(x + s - .03, x + s + .03, -D, -D + .16, .1, 2.6, "wood", "#c98d4f", .008)
        for k in range(11):
            p.cyl((x, -D + .13, .3 + k * .21), (x + .85, -D + .13, .3 + k * .21), .018, "wood", "#e0b070", 8)
    for k, x in enumerate((-2.1, -1.05, 0.)):            # bikes
        y = -2.7
        p.cyl((x - .05, y + .35, .28), (x + .05, y + .35, .28), .25, "gloss", BLACK, 28)
        p.cyl((x - .055, y + .35, .28), (x + .055, y + .35, .28), .14, "goud", GOUD, 24)
        p.pipe([(x, y + .35, .3), (x, y - .10, .45), (x, y - .22, .86)], .035, "gloss", ROOD, 10)
        p.pipe([(x, y + .22, .4), (x, y + .30, 1.05)], .03, "gloss", ROOD, 10)
        p.cyl((x - .24, y + .34, 1.08), (x + .24, y + .34, 1.08), .02, "rubber", BLACK, 8)
        p.box(x - .11, x + .11, y - .36, y - .10, .86, .93, "fabric", BLACK, .03)
        p.box(x - .3, x + .3, y - .3, y + .5, 0, .05, "rubber", BLACK, .02)
        if k != 1:
            mens(p, x, y - .22, 0, "zit", None if k else GOUD, z=.45)
    for x, y, r, c in ((1.35, -2.9, .36, "#3fb4d8"), (2.1, -3.2, .42, ROOD), (2.25, -1.4, .30, GOUD)):
        p.ball((x, y, r), r, "gloss", c, 28, 18)
    for k, c in enumerate(("#3fb4d8", "#35a84a", GOUD)):  # mats
        p.box(.55 + k * .72, 1.15 + k * .72, -2.3, -.6, 0, .035, "fabric", c, .01)
    mens(p, .85, -1.5, .3, "juich", None)
    mens(p, 1.57, -1.7, -.2, "juich", None, .95)
    p.box(-2.6, -.9, -1.5, -1.2, .35, .42, "steel", "#8d9499", .01)
    p.box(-2.6, -.9, -1.5, -1.2, .75, .82, "steel", "#8d9499", .01)
    for r in (.42, .82):
        for k in range(6):
            x = -2.45 + k * .28
            for s in (-.09, .09):
                p.cyl((x, -1.35 + s - .03, r + .07), (x, -1.35 + s + .03, r + .07), .07, "gloss", (BLACK, ROOD, "#1f6fd0")[k % 3], 14)
            p.cyl((x, -1.42, r + .07), (x, -1.28, r + .07), .015, "steel", "#d5d9db", 8)
    spots(p, W2, 4, 34, col="#eef6ff")


def pers(p):
    """The press room: a table with microphones before a wall of balls and stars, cameras, chairs."""
    doos(p, W2, "#2c4f86", "#d7dde2", BLACK, streep=False)
    p.box(-1.9, 1.9, -D, -D + .06, .5, 2.75, "gloss", SNOWY, .01)
    for r in range(4):
        for c in range(7):
            x, z = -1.62 + c * .54, .78 + r * .56
            if (r + c) % 2:
                voetbal(p, (x, -D + .06, z), .13, 40, 20)
            else:
                upright(p, ster(.16) + np.array([x, z]), (), -D + .08, .02, "gloss", BLACK if r % 2 else GOUD)
    p.box(-1.5, 1.5, -3.6, -2.95, .0, .78, "gloss", BLACK, .02)
    p.box(-1.5, 1.5, -2.95, -2.93, .10, .70, "paint", SNOWY, .01)
    p.box(-1.55, 1.55, -3.65, -2.90, .78, .82, "wood", "#c98d4f", .01)
    for x, t in ((-.85, None), (0, "#23272c"), (.85, None)):
        mens(p, x, -3.95, 0, "zit", t, z=.05)
        for k in (-.12, .02, .15):
            p.pipe([(x + k, -3.05, .82), (x + k * .6, -3.2, 1.02)], .008, "steel", "#33373b", 6)
            p.ball((x + k * .6, -3.21, 1.04), .032, "fabric", pick(ROOD, "#1f6fd0", GOUD, BLACK), 10, 7)
    for x in (-2.1, 2.0):                                # cameras on three legs
        for a in range(3):
            p.cyl((x, -1.3, 1.25), (x + .35 * np.cos(a * 2.1 + .4), -1.3 + .35 * np.sin(a * 2.1 + .4), 0), .018, "steel", "#33373b", 8)
        p.box(x - .11, x + .11, -1.55, -1.1, 1.25, 1.50, "gloss", "#1a1d20", .03)
        p.cyl((x, -1.55, 1.38), (x, -1.80, 1.38), .075, "gloss", BLACK, 18)
        p.box(x - .02, x + .02, -1.09, -1.08, 1.44, 1.47, "lamp", rgb("#ff3020"), 0)
        mens(p, x + .05, -.72, PI, "draag", pick("#3b78c2", "#35a84a"))
    for r in range(2):
        for k in range(4):
            x, y = -1.05 + k * .7, -1.75 + r * .85
            p.box(x - .20, x + .20, y - .2, y + .2, .42, .47, "fabric", ROOD, .02)
            p.box(x - .20, x + .20, y + .17, y + .21, .47, .90, "fabric", ROOD, .02)
            for dx in (-.17, .17):
                for dy in (-.17, .17):
                    p.cyl((x + dx, y + dy, 0), (x + dx, y + dy, .42), .012, "steel", "#d5d9db", 6)
            if (k + r) % 2 == 0:
                mens(p, x, y, PI, "zit", pick(None, "#3b78c2", GOUD))
    for x in (-1.6, 1.6):
        p.box(x - .3, x + .3, -1.05, -.98, 2.75, 3.0, "lamp", rgb("#ffffff"), 0)
        lamp_at((x, -1.4, 2.6), (1, .97, .92), 60)
    lamp_at((0, -3.0, 2.9), power=40)


def kinderhoek(p):
    """The children's corner: a pit of balls with a slide, a little goal, table football, paintings."""
    doos(p, W2, "#79b84a", "#ffe9b8", ROOD, streep=False)
    for k in range(5):
        x = -2.3 + k * 1.15
        p.box(x - .42, x + .42, -D, -D + .04, 1.55, 2.35, "paint", SNOWY, .01)
        c = ("#3fb4d8", GOUD, "#ff7fa8", "#2fb457", "#e8562a")[k]
        p.box(x - .37, x + .37, -D + .04, -D + .05, 1.60, 2.30, "paint", c, 0)
        (voetbal(p, (x, -D + .06, 1.95), .22, 48, 24) if k % 2 == 0 else upright(p, ster(.27) + np.array([x, 1.95]), (), -D + .07, .02, "gloss", SNOWY))
    # the pit
    p.box(-2.7, -.1, -3.9, -3.75, 0, .55, "fabric", "#3b78c2", .05)
    p.box(-2.7, -.1, -2.0, -1.85, 0, .55, "fabric", ROOD, .05)
    p.box(-.25, -.1, -3.9, -1.85, 0, .55, "fabric", GOUD, .05)
    for k in range(420):
        p.ball((rng.uniform(-2.68, -.32), rng.uniform(-3.68, -2.07), rng.uniform(.34, .46)), .075, "gloss", (ROOD, GOUD, "#3fb4d8", "#2fb457", SNOWY, "#ff7fa8")[k % 6], 10, 7)
    mens(p, -1.9, -2.9, .2, "juich", ROOD, .62, z=-.15)
    mens(p, -1.0, -2.5, -.3, "juich", None, .66, z=-.15)
    for k in range(4):                                   # the slide into it
        p.box(-2.75, -2.15, -D + .05 + k * .16, -D + .21 + k * .16, 0, 1.45 - k * .32, "fabric", ("#2fb457", GOUD, "#3fb4d8", ROOD)[k], .03)
    # table football
    x, y = 1.35, -1.75
    for s in (-1, 1):
        for t in (-1, 1):
            p.box(x + s * .58 - .05, x + s * .58 + .05, y + t * .3 - .05, y + t * .3 + .05, 0, .78, "wood", "#7c5334", .01)
    p.box(x - .68, x + .68, y - .40, y + .40, .70, .78, "wood", "#7c5334", .02)
    p.box(x - .62, x + .62, y - .34, y + .34, .78, .79, "paint", "#2f9e3a", 0)
    for s in (-1, 1):
        p.box(x - .68, x + .68, y + s * .37 - .03, y + s * .37 + .03, .78, .94, "gloss", BLACK, .01)
        p.box(x + s * .65 - .03, x + s * .65 + .03, y - .4, y + .4, .78, .94, "gloss", BLACK, .01)
    for k in range(6):
        a = x - .5 + k * .2
        p.cyl((a, y - .60, .92), (a, y + .60, .92), .010, "steel", "#d5d9db", 8)
        for m in (-.18, 0, .18):
            p.box(a - .02, a + .02, y + m - .02, y + m + .02, .82, .98, "gloss", (SNOWY, ROOD)[k % 2], .008)
    mens(p, x - .25, y - .80, 0, "draag", None, .74)
    mens(p, x + .30, y - .80, 0, "draag", "#3b78c2", .70)
    mens(p, x + .1, y + .85, PI, "draag", GOUD, .72)
    # a small goal with a ball
    p.pipe([(1.0, -D + .5, 0), (1.0, -D + .5, 1.0), (2.5, -D + .5, 1.0), (2.5, -D + .5, 0)], .035, "gloss", SNOWY, 10)
    voetbal(p, (1.8, -3.0, .13), .13, 40, 20)
    mens(p, 1.75, -D + .75, 0, "juich", "#35a84a", .68)
    mens(p, 2.35, -.75, .6, "sta", "#c2577f", 1.)
    spots(p, W2, 4, 40)


# ---------------------------------------------------------------- one window wide
def wasserij(p):
    """The laundry: machines with striped shirts going round in them, shirts on the line."""
    doos(p, W1, "#c9cfd3", "#bfe0ea", SNOWY)
    for r in range(2):
        for k in range(3):
            x, z = -.86 + k * .86, r * .92
            p.box(x - .40, x + .40, -D, -D + .70, z, z + .90, "gloss", SNOWY, .03)
            p.cyl((x, -D + .70, z + .42), (x, -D + .73, z + .42), .28, "steel", "#aeb6bb", 32)
            p.cyl((x, -D + .73, z + .42), (x, -D + .735, z + .42), .23, "gloss", "#16222c", 32)
            for m in range(7):
                a = m * .9 + r + k
                p.pipe(curve([(x + .20 * np.cos(a), -D + .74, z + .42 + .20 * np.sin(a)), (x + .10 * np.cos(a + .8), -D + .75, z + .42 + .10 * np.sin(a + .8)), (x + .16 * np.cos(a + 1.7), -D + .74, z + .42 + .16 * np.sin(a + 1.7))], 6), .035, "fabric", (SNOWY, BLACK)[m % 2], 8)
            p.box(x - .30, x + .30, -D + .70, -D + .71, z + .78, z + .85, "paint", "#3fb4d8", 0)
    p.cyl((-1.4, -2.2, 2.35), (1.4, -2.2, 2.35), .010, "steel", "#33373b", 6)
    for k in range(4):
        q = shirt(Part(), None, 0)
        p.put(q, [(-1.02 + k * .68, -2.2, 2.31)], scale=.92)
    p.lathe([(.30, 0), (.36, .5), (.33, .5), (.28, .05), (0, .05)], "wood", "#c98d4f", 28, at=(.75, -1.5, 0), hard=50)
    for k in range(8):
        p.ball((.75 + .16 * np.cos(k), -1.5 + .16 * np.sin(k), .50), .11, "fabric", (SNOWY, BLACK)[k % 2], 12, 8)
    mens(p, -.62, -1.35, -.3, "draag", "#3b78c2")
    spots(p, W1, 2, 34, col="#eef6ff")


def keuken(p):
    """The kitchen: a cook in a tall hat, steaming pans, chips, a rack of ladles."""
    doos(p, W1, "#b9482f", "#f3f1ea", "#8d9499")
    for a in range(10):
        for b in range(5):
            if (a + b) % 2:
                p.box(-1.4 + a * .28, -1.4 + (a + 1) * .28, -D + .001, -D + .012, 1.2 + b * .28, 1.2 + (b + 1) * .28, "gloss", "#23272c", 0)
    p.box(-1.4, 1.4, -D, -D + .75, 0, .90, "steel", "#cfd5d8", .02)
    p.box(-.95, .95, -D, -D + .62, 2.25, 2.75, "steel", "#cfd5d8", .04)
    for k, (x, r, h, c) in enumerate(((-.85, .20, .26, ROOD), (-.30, .16, .20, "#cfd5d8"), (.28, .22, .32, "#1f6fd0"), (.88, .18, .18, "#cfd5d8"))):
        p.cyl((x, -D + .42, .90), (x, -D + .42, .90 + h), r, "gloss" if c[1] != "c" else "steel", c, 28)
        p.cyl((x, -D + .42, .90 + h), (x, -D + .42, .905 + h), r * .92, "paint", ("#d8542a", "#f2d9a0", "#7aa83a", "#d99a3c")[k], 24)
        for m in range(3):
            p.ball((x + .05 * m - .05, -D + .42, 1.12 + h + .12 * m), .06 + .02 * m, "glow", "#ffffff", 10, 7) if k == 2 else None
    for k in range(6):
        x = -1.1 + k * .44
        p.cyl((x, -D + .66, 2.2), (x, -D + .66, 1.88), .008, "steel", "#8d9499", 6)
        p.ball((x, -D + .66, 1.86), .05, "steel", "#8d9499", 12, 8)
    p.box(-1.4, .6, -2.2, -1.5, .0, .92, "gloss", SNOWY, .02)                                        # the counter with plates
    p.box(-1.4, .65, -2.25, -1.45, .92, .96, "steel", "#cfd5d8", .01)
    for k in range(4):
        x = -1.1 + k * .46
        p.cyl((x, -1.85, .96), (x, -1.85, .98), .17, "gloss", SNOWY, 28)
        for m in range(12):
            a = rng.uniform(0, 6.3)
            p.cyl((x + .06 * np.cos(a), -1.85 + .06 * np.sin(a), .99), (x + .09 * np.cos(a + 1), -1.85 + .09 * np.sin(a + 1), 1.08), .012, "paint", "#ffcf4a", 5)
        p.ball((x + .1, -1.80, .995), .03, "gloss", ROOD, 10, 6)
    mens(p, -.35, -2.75, .1, "draag", SNOWY)
    p.lathe([(.115, 0), (.115, .12), (.17, .20), (.16, .30), (.08, .35), (0, .36)], "fabric", SNOWY, 24, at=(-.35, -2.77, 1.72), hard=70)
    mens(p, .95, -2.6, -.4, "sta", SNOWY, .95)
    spots(p, W1, 2, 40)


def schoenenhok(p):
    """The boots: a wall of them in every colour, a net of balls, corner flags."""
    doos(p, W1, "#6b7078", "#e4e0d6", BLACK)
    for r in range(6):
        p.box(-1.35, .55, -D, -D + .34, .30 + r * .40, .325 + r * .40, "wood", "#c98d4f", .006)
        for k in range(6):
            schoen(p, -1.18 + k * .31, -D + .17, .325 + r * .40, (ROOD, "#2fb457", GOUD, BLACK, "#1f6fd0", SNOWY, "#ff7fa8", "#e8562a")[(k * 3 + r * 5) % 8])
    c = np.array([1.0, -3.6, 1.55])
    for k in range(26):
        v = rng.normal(size=3)
        v /= np.linalg.norm(v)
        voetbal(p, tuple(c + v * np.array([.27, .27, .42]) * rng.uniform(.75, 1.)), .14, 40, 20)
    p.cyl((1.0, -3.6, 2.0), (1.0, -3.6, H), .012, "steel", "#33373b", 6)
    for k in range(4):
        x = -1.25 + k * .12
        p.cyl((x, -2.3, 0), (x - .05, -2.5, 1.55), .014, "gloss", GOUD, 8)
        p.box(x - .05, x + .22, -2.52, -2.50, 1.25, 1.53, "fabric", (ROOD, GOUD)[k % 2], 0)
    p.box(-.7, .7, -1.6, -1.2, .40, .46, "wood", "#c98d4f", .02)
    for x in (-.6, .6):
        p.box(x - .04, x + .04, -1.55, -1.25, 0, .4, "steel", "#33373b", .01)
    mens(p, .1, -1.75, 0, "zit", None)
    schoen(p, .42, -1.4, .46, "#ff9a2a")
    spots(p, W1, 2, 34)


def trappenhuis(p):
    """Behind the doors: the stairs up to the stand, with people going up, and daylight at the top."""
    doos(p, W1, "#8f959b", "#23272c", GOUD, "#30353b", False)
    n = 13
    for k in range(n):
        y0 = -1.35 - k * .245
        p.box(-1.05, 1.05, y0 - .245, y0, 0, (k + 1) * .155, "paint", "#c9cfd3" if k % 2 else "#dfe3e6", .006)
        p.box(-1.05, 1.05, y0 - .03, y0 + .002, (k + 1) * .155 - .02, (k + 1) * .155 + .002, "paint", GOUD, 0)
    for s in (-1, 1):
        p.pipe([(s * 1.05, -1.2, .95), (s * 1.05, -1.35 - n * .245, .95 + n * .155)], .03, "gloss", ROOD, 10)
        for k in range(5):
            p.cyl((s * 1.05, -1.3 - k * .72, k * .455 + .05), (s * 1.05, -1.3 - k * .72, k * .455 + 1.0), .015, "steel", "#d5d9db", 8)
        for k in range(7):
            p.box(min(s * 1.404, s * 1.39), max(s * 1.404, s * 1.39), -.5 - k * .56, -.22 - k * .56, 0, H, "paint", SNOWY, 0)
    p.box(-1.05, 1.05, -D, -D + .02, 2.0, H, "lamp", rgb("#bfe4ff"), 0)
    for x, k, t, s in ((-.55, 3, None, 1.), (.2, 5, None, .74), (.62, 8, "#3b78c2", 1.), (-.4, 10, None, .95)):
        mens(p, x, -1.35 - k * .245 - .12, PI, pick("sta", "juich"), t, s, z=(k + 1) * .155)
    mens(p, .62, -.95, .5, "wijs", "#e8562a")
    lamp_at((0, -1.2, 2.8), power=50, size=.3)
    lamp_at((0, -3.6, 2.9), (.8, .92, 1.), 50, .3)


ROOMS = [("winkel", winkel, 2), ("kantine", kantine, 2), ("eregalerij", eregalerij, 2), ("fitness", fitness, 2), ("pers", pers, 2), ("kinderhoek", kinderhoek, 2),
         ("wasserij", wasserij, 1), ("keuken", keuken, 1), ("schoenenhok", schoenenhok, 1), ("trappenhuis", trappenhuis, 1)]


def start():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    look.gpu()
    sc.render.engine = "CYCLES"
    sc.cycles.samples, sc.cycles.use_denoising, sc.cycles.max_bounces = SAMPLES, True, 6
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.exposure = EXPO
    sc.render.image_settings.file_format = "PNG"
    sc.world = bpy.data.worlds.new("w")
    sc.world.use_nodes = True
    b = sc.world.node_tree.nodes["Background"]
    b.inputs[0].default_value, b.inputs[1].default_value = (1., .95, .88, 1), .30


EXPO = 0.


def shoot(name, w):
    sc = bpy.context.scene
    c = bpy.data.cameras.new("c")
    c.sensor_fit, c.lens, c.clip_start, c.clip_end = "HORIZONTAL", 36. * EYE / w, EYE - .02, 40.
    o = bpy.data.objects.new("c", c)
    o.location, o.rotation_euler = (0, -EYE, H / 2), (PI / 2, 0, 0)
    sc.collection.objects.link(o)
    sc.camera = o
    px = 1024 if w > 4 else 512
    # the opening fills its place on the sheet exactly, whatever its shape: pixels that are not square
    sc.render.resolution_x, sc.render.resolution_y = px, 512
    sc.render.pixel_aspect_x, sc.render.pixel_aspect_y = 1., (H / 512) / (w / px)
    if sc.render.pixel_aspect_y < 1.:
        sc.render.pixel_aspect_x, sc.render.pixel_aspect_y = 1. / sc.render.pixel_aspect_y, 1.
    sc.render.filepath = str(TMP / (name + ".png"))
    bpy.ops.render.render(write_still=True)


def lampen():
    for m in bpy.data.materials:
        b = m.node_tree and m.node_tree.nodes.get("Principled BSDF")
        if b and m.name == "goud":
            for l in list(m.node_tree.links):
                if l.to_node == b:
                    m.node_tree.links.remove(l)
            b.inputs["Base Color"].default_value, b.inputs["Metallic"].default_value, b.inputs["Roughness"].default_value = (.95, .56, .10, 1), .75, .28
        if b and m.name in ("lamp", "glow"):
            b.inputs["Emission Strength"].default_value = {"lamp": 1.6, "glow": 1.}[m.name]


def sheet():
    A = np.zeros((2048, 2048, 4), np.float32)
    A[..., 3] = 1.
    for i, (name, _, n) in enumerate(ROOMS):
        im = bpy.data.images.load(str(TMP / (name + ".png")))
        im.colorspace_settings.name = "Non-Color"
        a = np.empty(im.size[0] * im.size[1] * im.channels, np.float32)
        im.pixels.foreach_get(a)
        a = a.reshape(im.size[1], im.size[0], im.channels)[::-1, :, :3]
        x, y = (i % 2 * 1024, i // 2 * 512) if n == 2 else ((i - 6) * 512, 1536)
        A[y:y + 512, x:x + a.shape[1], :3] = a
    im = bpy.data.images.new("sheet", 2048, 2048, alpha=False)
    im.colorspace_settings.name = "Non-Color"
    im.pixels.foreach_set(A[::-1].ravel())
    TEX.mkdir(parents=True, exist_ok=True)
    im.filepath_raw, im.file_format = str(TEX / "T_StadionKamer_D.png"), "PNG"
    im.save()


if __name__ == "__main__":
    TMP.mkdir(parents=True, exist_ok=True)
    for i, (name, f, n) in enumerate(ROOMS):
        if ONLY and name not in ONLY:
            continue
        rng = np.random.default_rng(40 + i)
        start()
        p = Part()
        f(p)
        to_blender(p, name, basis.material)
        lampen()
        shoot(name, W2 if n == 2 else W1)
        print("ROOM %s" % name, flush=True)
    if all((TMP / (r[0] + ".png")).exists() for r in ROOMS):
        sheet()
    print("KAMERS_READY", flush=True)
