"""The ground floors people live behind: as wide, deep and high as a shop (7.8 x 8.6 x 4.7 m), so every street can mix
them. Steps, coloured doors, flower boxes, a bench, a cat behind the glass, a garage with a pedal car."""
from gereed import *
from winkels import HALF, BACK
import huizen
from beelden import fiets
from huizen import raam, muur, romp, luiken, lijst, hek, STONE

H = 4.7
RED, BLUE, YELLOW, GREEN, PINK, TEAL = "#d8332a", "#1f6fd0", "#ffc52e", "#2f8f5a", "#ff7fa8", "#1f9fa0"


def deur(p, x, w, z0, z1, col, light=True, y=-.20, knob=1):
    """A panelled front door in its hole, with a fanlight on top."""
    top = z1 - (.55 if light else 0)
    for a, b in ((x - w / 2, x - w / 2 + .09), (x + w / 2 - .09, x + w / 2)):
        p.box(a, b, y - .02, y + .12, z0, z1, "paint", WHITE, .01)
    p.box(x - w / 2, x + w / 2, y - .02, y + .12, z1 - .09, z1, "paint", WHITE, .01)
    p.box(x - w / 2 + .09, x + w / 2 - .09, y - .06, y + .02, z0, top, "gloss", col, .01)
    i = w / 2 - .20
    for a, b in ((z0 + .16, z0 + .80), (z0 + .95, z0 + 1.35)):
        for s in (-1, 1):
            u, v = sorted((x + s * .05, x + s * i))
            p.box(u, v, y + .02, y + .045, a, b, "gloss", tone(col, 1.3), .012)
    huizen.kamer(p, x - i, x + i, z0 + 1.48, top - .14, y + .03)
    p.box(x - i - .03, x + i + .03, y + .02, y + .05, z0 + 1.45, z0 + 1.49, "paint", WHITE, 0)
    if light:
        p.box(x - w / 2, x + w / 2, y - .02, y + .12, top, top + .08, "paint", WHITE, .01)
        huizen.kamer(p, x - w / 2 + .09, x + w / 2 - .09, top + .08, z1 - .09, y + .02)
    p.ball((x + knob * (i + .04), y + .08, z0 + 1.05), .045, "gloss", GOLD, 10, 6)
    p.box(x - .16, x + .16, y + .045, y + .065, z0 + .86, z0 + .92, "gloss", GOLD, 0)


def stoepje(p, x, w, n=2, out=.95, col=STONE):
    """Steps in front of a door, each 14 cm."""
    for k in range(n):
        d = out * (1 - k / n) if n > 1 else out
        p.box(x - w / 2 - .12 * (n - 1 - k), x + w / 2 + .12 * (n - 1 - k), -.3, d, .14 * k, .14 * (k + 1), "stone", col, .02)


def lampje(p, x, z):
    p.pipe([(x, .0, z + .2), (x, .16, z + .26), (x, .22, z + .12)], .016, "paint", "#262c31", 6)
    p.lathe([(0, z - .16), (.06, z - .16), (.09, z + .06), (.02, z + .12)], "glow", rgb("#ffdf9f"), 8, (x, .22, 0), hard=20)
    p.lathe([(0, z + .13), (.10, z + .05), (.11, z + .05), (0, z + .16)], "paint", "#262c31", 8, (x, .22, 0), hard=20)


def nummer(p, x, z, text, col=BLUE):
    p.box(x - .17, x + .17, .0, .02, z - .13, z + .13, "gloss", col, .006)
    words(p, text, x, .022, z - .08, .19, WHITE, .006, "paint", 0)


def kat(p, x, y, z, col="#e8923a", s=1.0):
    """A cat that sits and looks at the street."""
    ell(p, (x, y, z + .14 * s), (.10 * s, .11 * s, .15 * s), col, "fabric", 14, 8)
    ell(p, (x, y + .04 * s, z + .33 * s), (.085 * s, .08 * s, .075 * s), col, "fabric", 14, 8)
    for t in (-1, 1):
        p.lathe([(.034 * s, 0), (.0, .07 * s)], "fabric", col, 6, (x + t * .05 * s, y + .03 * s, z + .385 * s))
        p.ball((x + t * .032 * s, y + .112 * s, z + .345 * s), .013 * s, "gloss", "#20261f", 8, 5)
        ell(p, (x + t * .05 * s, y + .09 * s, z + .03 * s), (.035 * s, .05 * s, .03 * s), "#fff3e2", "fabric", 8, 5)
    p.pipe(curve([(x + .08 * s, y - .04 * s, z + .03 * s), (x + .20 * s, y + .02 * s, z + .02 * s), (x + .17 * s, y + .12 * s, z + .06 * s)], 8), .022 * s, "fabric", col, 6)


def plint(p, col="#8d8880"):
    for a, b in ((-HALF, HALF),):
        p.box(a, b, -.30, .035, 0, .02, "stone", col, 0)


def sokkel(p, gaps, z=.42, col="#b9b2a6"):
    """The stone foot of the wall, with gaps for doors."""
    x = -HALF
    for a, b in sorted(gaps) + [(HALF, HALF)]:
        if a - x > .05:
            p.box(x, a, -.1, .05, 0, z, "stone", col, .015)
        x = b


def klimroos(p, x, z0, z1, rng, cols, side=1, over=1.4):
    """A climbing rose: up beside the door and over it."""
    line = curve([(x, .06, z0), (x - side * .08, .10, (z0 + z1) / 2), (x, .10, z1 - .2), (x + side * over * .5, .12, z1 + .10), (x + side * over, .10, z1)], 24)
    p.pipe(line, .022, "bark", "#6b4a30", 5)
    for q in line[2:]:
        groen(p, (q[0] - .20, .02, q[2] - .20), (q[0] + .20, .24, q[2] + .20), 30, rng, .12)
        bloesem(p, (q[0] - .18, .10, q[2] - .18), (q[0] + .18, .26, q[2] + .18), 4, rng, cols, 1.5)


def woning1(rng):
    """A blue door in the middle under a rose, a tall window on both sides, a bench with a cat."""
    p = Part()
    ws = [(-3.15, -1.45), (1.45, 3.15)]
    muur(p, [(-.62, .62, .28, 3.30)] + [(a, b, 1.05, 3.35) for a, b in ws], H)
    romp(p, H, windows=False)
    sokkel(p, [(-.62, .62)])
    stoepje(p, 0, 1.5)
    deur(p, 0, 1.24, .28, 3.30, BLUE)
    p.box(-.80, .80, -.1, .10, 3.30, 3.50, "stone", STONE, .02)
    for k, (a, b) in enumerate(ws):
        raam(p, a, b, 1.05, 3.35, lintel=STONE)
        bloembak(p, a, b, .10, .36, .84, .22, rng, "#2f5f8a", (RED, "#ffffff", YELLOW) if k else (PINK, "#ffffff", "#8a5be0"), 1.1)
    klimroos(p, -.95, .1, 3.75, rng, ("#ff5f8f", "#ff8fb0", "#ffffff"), 1, 1.9)
    p.put(bench(1.6), [(2.35, .48, 0)], PI / 2)
    kat(p, 1.90, .46, .44)
    lampje(p, .95, 2.35)
    nummer(p, -.98, 1.55, str(int(rng.integers(2, 99))))
    lijst(p, 4.42, .14, .20)
    return p


def woning2(rng):
    """Two front doors side by side, red and yellow; a wide window; a bicycle against the wall."""
    p = Part()
    muur(p, [(-3.35, -2.25, .14, 3.05), (-1.95, -.85, .14, 3.05), (.15, 3.05, .95, 3.20)], H)
    romp(p, H, windows=False)
    sokkel(p, [(-3.35, -2.25), (-1.95, -.85)])
    for x, c, k in ((-2.80, RED, 1), (-1.40, YELLOW, -1)):
        stoepje(p, x, 1.25, 1, .60)
        deur(p, x, 1.10, .14, 3.05, c, knob=k)
        nummer(p, x, 3.32, str(int(rng.integers(2, 99))))
    raam(p, .15, 3.05, .95, 3.20, bars=3, transom=.72, lintel=STONE)
    luiken(p, .10, 3.10, .90, 3.22, "#2f8f6a")
    lampje(p, -2.10, 2.5)
    p.put(fiets("#36a6c8", 1.0, True), [(1.7, .34, 0)], .03, .95)
    for x, c in ((-3.62, "#d8703a"), (-.52, "#2f7fd0")):
        p.lathe([(0, 0), (.17, 0), (.23, .38), (.25, .40), (.20, .40), (0, .34)], "gloss", c, 16, (x, .30, 0))
        groen(p, (x - .26, .06, .34), (x + .26, .54, .95), 110, rng, .16)
        bloesem(p, (x - .24, .1, .5), (x + .24, .54, .98), 18, rng, ("#ffffff", PINK, YELLOW), 1.3)
    lijst(p, 4.42, .14, .20)
    lijst(p, 3.62, .07, .10)
    return p


def woning3(rng):
    """A garage with its door half up and a pedal car peeping out, a green front door beside it."""
    p = Part()
    muur(p, [(-3.35, .25, .03, 2.95), (1.05, 2.25, .14, 3.05), (2.62, 3.42, 1.35, 3.05)], H)
    p.box(-HALF, HALF, BACK, -3.2, 0, H, "gevel", WHITE, 0)
    for a, b in ((-HALF, -3.6), (.45, HALF)):
        p.box(a, b, -3.2, -.36, 0, H, "gevel", WHITE, 0)
    p.box(-3.6, .45, -3.2, -.36, 3.1, H, "gevel", WHITE, 0)
    p.box(-3.6, .45, -3.2, -.30, 0, .03, "stone", "#b9b2a6", 0)
    p.box(-3.6, .45, -3.2, -3.14, .03, 3.1, "paint", "#ffe9b8", 0)
    p.box(-1.8, -1.3, -2.0, -1.5, 3.03, 3.08, "glow", rgb("#fff0cf"), 0)
    # shelves with tins of paint, a ball and a wheel
    for z in (1.5, 2.1):
        p.box(-3.4, .2, -3.12, -2.75, z, z + .05, "wood", "#c8905a", .008)
        for k in range(8):
            x = -3.2 + k * .44
            p.cyl((x, -2.95, z + .05), (x, -2.95, z + .30), .11, "gloss", (RED, BLUE, YELLOW, GREEN, PINK, TEAL)[int(rng.integers(0, 6))], 12)
    # the door: slats, rolled half up
    for k in range(5):
        z = 1.72 + k * .245
        p.box(-3.33, .23, -.26, -.18, z, z + .235, "gloss", "#f2efe6" if k % 2 else TEAL, .02)
    p.box(-1.75, -1.35, -.18, -.13, 1.78, 1.84, "gloss", GOLD, .01)
    # the pedal car
    q = Part()
    q.box(-.75, .75, -.34, .34, .20, .48, "gloss", RED, .10)
    q.box(-.55, .10, -.28, .28, .44, .66, "gloss", RED, .09)
    q.box(-.42, .02, -.21, .21, .64, .68, "rubber", "#23282d", .01)
    for x in (-.48, .48):
        for y in (-.36, .36):
            q.cyl((x, y - .05, .17), (x, y + .05, .17), .17, "rubber", "#23282d", 16)
            q.cyl((x, y - .06, .17), (x, y + .06, .17), .09, "gloss", YELLOW, 12)
    for y in (-.2, .2):
        q.ball((.76, y, .38), .07, "glow", rgb("#fff3cf"), 10, 6)
    p.put(q, [(-1.9, -.75, .03)], PI / 2 - .25, 1.15)
    stoepje(p, 1.65, 1.35, 1, .60)
    deur(p, 1.65, 1.20, .14, 3.05, GREEN)
    raam(p, 2.62, 3.42, 1.35, 3.05, bars=0, transom=.6, lintel=STONE)
    lampje(p, .68, 2.5)
    nummer(p, .68, 1.6, str(int(rng.integers(2, 99))))
    bloembak(p, 2.60, 3.44, .05, .40, .0, .45, rng, "#7a4a2a", (YELLOW, "#ffffff", RED))
    lijst(p, 4.42, .14, .20)
    p.box(-3.55, .45, -.1, .07, 2.95, 3.15, "stone", STONE, .015)
    return p


def woning4(rng):
    """A small front garden behind a white fence, a wide bow of windows, a pink door."""
    p = Part()
    muur(p, [(-3.25, .25, .80, 3.25), (1.55, 2.75, .28, 3.25)], H)
    romp(p, H, windows=False)
    sokkel(p, [(1.55, 2.75)])
    raam(p, -3.25, -1.55, .80, 3.25, bars=1)
    raam(p, -1.45, .25, .80, 3.25, bars=1)
    kat(p, -1.0, -.02, .80, "#4a4f57", .95)
    stoepje(p, 2.15, 1.5)
    deur(p, 2.15, 1.20, .28, 3.25, "#e8568f")
    klimroos(p, 3.10, .1, 3.55, rng, ("#ffffff", "#ffe07a"), -1, 1.9)
    p.box(-3.7, 1.10, .05, 1.18, .0, .10, "fabric", "#5a9a3a", .02)
    groen(p, (-3.6, .10, .05), (1.0, .55, .62), 330, rng, .17)
    bloesem(p, (-3.6, .15, .2), (1.0, .95, .68), 120, rng, (RED, YELLOW, PINK, "#ffffff", "#8a5be0"), 1.6)
    for k in range(18):                                            # the fence
        x = -3.72 + k * .285
        p.box(x - .045, x + .045, 1.20, 1.235, .04, .66, "paint", WHITE, .012)
    for y in (.45, .85):
        for x in (-3.72, 1.125):
            p.box(x - .02, x + .02, y - .045, y + .045, .04, .66, "paint", WHITE, .01)
    for z in (.20, .50):
        p.box(-3.74, 1.14, 1.17, 1.20, z, z + .06, "paint", WHITE, 0)
        for x in (-3.72, 1.125):
            p.box(x - .015, x + .015, .05, 1.2, z, z + .06, "paint", WHITE, 0)
    lampje(p, 1.25, 2.5)
    nummer(p, 1.25, 1.6, str(int(rng.integers(2, 99))), GREEN)
    lijst(p, 4.42, .14, .20)
    lijst(p, 3.60, .08, .12)
    return p


def alle(parts):
    for k, f in enumerate((woning1, woning2, woning3, woning4)):
        huizen.nr = k * 5
        parts["Woning%d" % (k + 1)] = f(np.random.default_rng(700 + k))
