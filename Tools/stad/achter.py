"""The backs of the houses, as he sees them in a courtyard: y 0 is the back wall, y points into the yard, x runs along the 7.8 m
of the house. Achter1..5 stand on the ground (the back of a shop is 4.7 m high), Achterop1..4 hang on a storey of 3.3 m, whose
two windows are at x -1.2 and 2.0 (seen from the yard) from .96 to 2.54."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
import huizen
from huizen import raam, hek, luiken, STONE
from woningen import klimroos, lampje, kat, stoepje
from beelden import fiets
from speelgoed import kliko

HALF = 3.9
BLUES = "#3f8fd0"


def venster(p, x0, x1, z0, z1, frame=WHITE, bars=1):
    """A window on the wall: the room behind it lies in the frame."""
    huizen.kamer(p, x0, x1, z0, z1, .02)
    w = .09
    for a, b in ((x0 - w, x0 + .02), (x1 - .02, x1 + w)):
        p.box(a, b, 0, .09, z0 - .02, z1 + w, "paint", frame, .01)
    p.box(x0 - w, x1 + w, 0, .09, z1 - .02, z1 + w, "paint", frame, .01)
    p.box(x0 - w - .06, x1 + w + .06, 0, .17, z0 - .11, z0, "stone", STONE, .012)
    for k in range(1, bars + 1):
        x = x0 + (x1 - x0) * k / (bars + 1)
        p.box(x - .03, x + .03, .01, .07, z0, z1, "paint", frame, .006)
    p.box(x0, x1, .01, .075, z0 + (z1 - z0) * .66 - .03, z0 + (z1 - z0) * .66 + .03, "paint", frame, .006)


def achterdeur(p, x, z0, col, w=1.0, h=2.15, glass=True):
    """A back door on the wall, half glass, with a step."""
    p.box(x - w / 2 - .09, x + w / 2 + .09, 0, .06, z0, z0 + h + .09, "paint", WHITE, .012)
    p.box(x - w / 2, x + w / 2, .05, .10, z0 + .01, z0 + h, "paint", col, .015)
    if glass:
        huizen.kamer(p, x - w / 2 + .14, x + w / 2 - .14, z0 + 1.05, z0 + h - .14, .106)
        p.box(x - .02, x + .02, .10, .125, z0 + 1.05, z0 + h - .14, "paint", col, 0)
        p.box(x - w / 2 + .14, x + w / 2 - .14, .10, .125, z0 + 1.52, z0 + 1.56, "paint", col, 0)
    p.box(x - w / 2 + .14, x + w / 2 - .14, .10, .115, z0 + .18, z0 + .88, "paint", tone(col, 1.22), .01)
    p.ball((x + w / 2 - .11, .14, z0 + 1.0), .035, "steel", GOLD, 10, 6)
    stoepje(p, x, w + .4, 1, .5)


def pijp(p, x, z0, z1, col="#8b949b"):
    p.pipe([(x, .09, z1), (x, .09, z0 + .22), (x, .20, z0 + .08)], .045, "paint", col, 8)
    for z in np.arange(z0 + .7, z1, 1.4):
        p.box(x - .075, x + .075, 0, .15, z, z + .05, "paint", tone(col, .8), .005)


def pot(p, x, y, r, h, rng, cols, col="#c8643a"):
    p.lathe([(0, 0), (r * .72, 0), (r, h - .06), (r * 1.10, h - .06), (r * 1.10, h), (r * .92, h), (r * .88, h - .05), (0, h - .05)], "paint", col, 16, (x, y, 0), hard=30)
    groen(p, (x - r * 1.2, y - r * 1.2, h - .06), (x + r * 1.2, y + r * 1.2, h + r * 1.7), int(60 + 260 * r), rng, .15)
    bloesem(p, (x - r, y - r, h + r * .8), (x + r, y + r, h + r * 1.8), int(16 + 60 * r), rng, cols, 1.5)


def kleren(p, x0, x1, y, z, rng):
    """A line with washing: shirts, trousers, a towel and a row of small socks."""
    L = x1 - x0
    s = np.linspace(0, 1, 13)
    p.pipe(np.column_stack([x0 + L * s, np.full(13, y), z - .10 * np.sin(PI * s)]), .008, "paint", WHITE, 4)
    x, k = x0 + .18, int(rng.integers(0, 6))
    cols = (RED, YELLOW, BLUES, "#ffffff", "#5fbf6a", "#ff8a3d", "#c07be8")
    while x < x1 - .45:
        c, zz = cols[k % 7], z - .10 * math.sin(PI * (x - x0) / L)
        kind = k % 4
        if kind == 0:            # a shirt
            out = [(0, 0), (.12, .03), (.22, .0), (.32, .03), (.44, 0), (.58, -.16), (.48, -.24), (.42, -.18), (.42, -.56), (.02, -.56), (.02, -.18), (-.04, -.24), (-.14, -.16)]
            w = .62
        elif kind == 1:          # trousers
            out = [(0, 0), (.36, 0), (.40, -.66), (.23, -.66), (.18, -.26), (.13, -.66), (-.04, -.66)]
            w = .52
        elif kind == 2:          # a towel
            out = [(0, 0), (.52, 0), (.52, -.78), (0, -.78)]
            w = .64
        else:                    # two socks
            out = [(0, 0), (.10, 0), (.10, -.22), (.20, -.27), (.19, -.34), (.04, -.33), (0, -.26)]
            w = .30
        q = np.array(out[::-1], float) + [x, zz]
        upright(p, q, (), y + .012, .016, "fabric", c)
        for a in (.06, w - .16):
            p.box(x + a - .012, x + a + .012, y - .02, y + .03, zz - .05, zz + .03, "wood", "#d8b070", 0)
        x += w + .06
        k += 1 + int(rng.integers(0, 2))


def achter1(rng):
    """A small kitchen of glass under a slanting roof, a door beside it and pots with flowers."""
    p = Part()
    d, x0, x1 = .92, -3.45, .55
    p.box(x0, x1, 0, d, 0, .55, "gevel", WHITE, .01)
    p.box(x0 - .03, x1 + .03, 0, d + .05, .55, .62, "stone", STONE, .012)
    n = 4
    for k in range(n):
        a, b = x0 + .06 + (x1 - x0 - .12) * k / n, x0 + .06 + (x1 - x0 - .12) * (k + 1) / n
        huizen.kamer(p, a, b, .66, 2.30, d - .05)
        p.box(a - .035, a + .035, d - .09, d + .01, .62, 2.36, "paint", WHITE, .008)
        p.box(a, b, d - .07, d, 1.78, 1.84, "paint", WHITE, .006)
    p.box(x1 - .09, x1, 0, d + .01, .62, 2.36, "paint", WHITE, .008)
    p.box(x0, x0 + .06, 0, d + .01, .62, 2.36, "paint", WHITE, .008)
    for x, f in ((x0 + .012, -RIGHT), (x1 - .012, RIGHT)):
        p.quad((x, d / 2, 1.48), (0, f[0] * 1.0, 0), UP, d - .1, 1.64, "kamer", (0, 0, 1, 1), rgb((1.0, 1.0, 1.0), .3))
    p.box(x0 - .04, x1 + .04, 0, d + .03, 2.34, 2.44, "paint", WHITE, .012)
    P = [(x0 - .14, 0, 3.02), (x1 + .14, 0, 3.02), (x1 + .14, d + .20, 2.44), (x0 - .14, d + .20, 2.44)]
    p.add("dakpan", P + [(a, b, c - .07) for a, b, c in P], [(0, 2, 3), (0, 1, 2), (4, 6, 5), (4, 7, 6), (3, 6, 7), (3, 2, 6), (0, 7, 4), (0, 3, 7), (1, 6, 2), (1, 5, 6)], None, None, rgb(WHITE))
    achterdeur(p, 1.55, .14, "#2f8f6b")
    lampje(p, 2.42, 2.15)
    pot(p, 2.75, .45, .26, .42, rng, (RED, YELLOW, "#ffffff"))
    pot(p, 3.38, .38, .19, .32, rng, (PINK, "#ffffff"), "#3f8fd0")
    bloembak(p, x0 + .2, x1 - .2, d + .02, d + .24, .30, .20, rng)
    pijp(p, 3.72, .0, 4.6)
    p.box(-HALF, HALF, 0, .07, 4.46, 4.62, "stone", STONE, .015)
    return p


def achter2(rng):
    """A back door under a striped awning, a wide window, the bins and somebody's bicycle."""
    p = Part()
    achterdeur(p, -2.3, .14, "#d8442f")
    n = 9
    for k in range(n):
        a, b = -3.2 + 1.8 * k / n, -3.2 + 1.8 * (k + 1) / n
        P = [(a, .02, 2.92), (b, .02, 2.92), (b, .92, 2.56), (a, .92, 2.56), (b, .92, 2.42), (a, .92, 2.42)]
        p.add("fabric", P, [(0, 3, 2), (0, 2, 1), (3, 5, 4), (3, 4, 2), (3, 4, 5), (3, 2, 4), (0, 2, 3), (0, 1, 2)], None, None, rgb(WHITE if k % 2 else RED))
    for x in (-3.2, -1.4):
        p.pipe([(x, .0, 2.50), (x, .90, 2.56)], .014, "steel", WHITE, 5)
    venster(p, -.75, 1.35, 1.15, 2.75, "#f4f1e6", 2)
    bloembak(p, -.75, 1.35, .10, .34, .86, .22, rng, "#e8e2d2", (PINK, "#ffffff", "#8a5be0"))
    q = Part()
    for m, l in kliko().mats.items():
        for c in l:
            q.add(m, *c)
    p.put(q, [(2.05, .46, 0), (2.78, .46, 0)])
    p.put(fiets("#ffb52e", .82), [(.35, .42, 0)])
    pijp(p, 3.45, .0, 4.6, "#c8643a")
    p.box(-HALF, HALF, 0, .07, 4.46, 4.62, "stone", STONE, .015)
    return p


def achter3(rng):
    """Roses up a trellis to the first floor, a bench with cushions and a cat on the sill."""
    p = Part()
    for x in np.arange(-3.5, -.55, .36):
        p.box(x - .018, x + .018, .03, .06, .1, 3.9, "wood", "#e9dcc0", 0)
    for z in np.arange(.3, 3.95, .40):
        p.box(-3.55, -.65, .05, .08, z - .018, z + .018, "wood", "#e9dcc0", 0)
    for k, (x, z, w, h) in enumerate(((-3.1, .0, .8, 3.0), (-2.3, .0, .9, 4.0), (-1.4, .0, .8, 3.3), (-2.6, 2.4, 1.6, 1.7), (-1.5, 2.6, 1.3, 1.5))):
        groen(p, (x - w / 2, .02, z), (x + w / 2, .30, z + h), int(360 * w * h / 2.2), rng, .17)
        bloesem(p, (x - w / 2, .20, z + .5), (x + w / 2, .33, z + h), int(46 * w * h), rng, ("#ff5f8f", "#ff8fb0", "#ffffff"), 1.7)
    venster(p, .35, 1.95, 1.0, 2.55, WHITE, 1)
    kat(p, 1.45, .10, 1.0, "#e8923a", .85)
    achterdeur(p, 3.0, .14, BLUES)
    q = bench(1.7)
    p.put(q, [(-.05, .52, 0)], [90], 1.0)
    for x, c in ((-.45, YELLOW), (.30, "#5fbf6a")):
        ell(p, (x, .36, .64), (.20, .08, .18), c, "fabric", 12, 8)
    lampje(p, 2.25, 2.35)
    p.box(-HALF, HALF, 0, .07, 4.46, 4.62, "stone", STONE, .015)
    return p


def achter4(rng):
    """A shed of blue boards with a heart in its door, a rain barrel under the pipe, a basket for his ball and a drawing in chalk."""
    p = Part()
    x0, x1, d = -3.5, -1.15, 1.0
    n = 13
    for k in range(n):
        a, b = x0 + (x1 - x0) * k / n, x0 + (x1 - x0) * (k + 1) / n
        p.box(a + .006, b - .006, d - .05, d, .03, 2.18, "paint", tone(BLUES, .92 + .16 * ((k * 5) % 3) / 2), .008)
    for x in (x0, x1 - .05):
        p.box(x, x + .05, 0, d - .02, .03, 2.18, "paint", tone(BLUES, .9), .008)
    p.box(-2.78, -1.92, d, d + .03, .05, 1.95, "paint", "#ffe07a", .01)
    for z in (.35, 1.55):
        p.box(-2.74, -1.96, d + .03, d + .05, z, z + .10, "paint", "#f0b93a", .006)
    t = np.linspace(0, 2 * PI, 25)[:-1]
    heart = np.column_stack([.010 * 16 * np.sin(t) ** 3 - 2.35, .010 * (13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)) + 1.12])
    upright(p, heart[::-1], (), d + .055, .03, "gloss", RED)
    p.ball((-2.02, d + .06, 1.0), .035, "steel", WHITE, 8, 6)
    P = [(x0 - .12, 0, 2.66), (x1 + .12, 0, 2.66), (x1 + .12, d + .16, 2.20), (x0 - .12, d + .16, 2.20)]
    p.add("dakpan", P + [(a, b, c - .07) for a, b, c in P], [(0, 2, 3), (0, 1, 2), (4, 6, 5), (4, 7, 6), (3, 6, 7), (3, 2, 6), (0, 7, 4), (0, 3, 7), (1, 6, 2), (1, 5, 6)], None, None, rgb(WHITE))
    p.lathe([(0, 0), (.27, 0), (.33, .45), (.27, .92), (.24, .92), (.24, .86), (0, .86)], "wood", "#8a5a34", 20, (-.62, .42, 0), hard=30)
    for z in (.2, .70):
        p.lathe([(.305, z), (.33, z), (.33, z + .05), (.305, z + .05)], "steel", "#6d7479", 20, (-.62, .42, 0))
    p.pipe([(-.62, .09, 4.6), (-.62, .09, 1.5), (-.62, .30, 1.15)], .045, "paint", "#8b949b", 8)
    # the board with the ring
    p.box(.62, 1.88, .10, .15, 2.35, 3.30, "paint", WHITE, .015)
    for a, b, c, e in ((.62, 1.88, 2.35, 2.40), (.62, 1.88, 3.25, 3.30), (.62, .67, 2.35, 3.30), (1.83, 1.88, 2.35, 3.30), (1.0, 1.5, 2.52, 2.56), (1.0, 1.5, 2.86, 2.90), (1.0, 1.04, 2.52, 2.90), (1.46, 1.5, 2.52, 2.90)):
        p.box(a, b, .15, .158, c, e, "paint", RED, 0)
    a = np.linspace(0, 2 * PI, 25)
    ring = np.column_stack([1.25 + .23 * np.cos(a), .42 + .23 * np.sin(a), np.full(25, 2.50)])
    p.pipe(ring, .014, "paint", "#ff7a1e", 6)
    for k in range(12):
        b0, b1 = a[k * 2], a[(k * 2 + 1) % 24]
        p.pipe([(1.25 + .23 * math.cos(b0), .42 + .23 * math.sin(b0), 2.49), (1.25 + .15 * math.cos(b1), .42 + .15 * math.sin(b1), 2.15)], .006, "paint", WHITE, 3)
    p.box(1.21, 1.29, .0, .12, 2.42, 2.9, "steel", "#6d7479", 0)
    # chalk on the wall: a sun and a house
    for k in range(12):
        b = k * PI / 6
        p.box(2.72 + .26 * math.cos(b) - .018, 2.72 + .26 * math.cos(b) + .018, .0, .008, 1.62 + .26 * math.sin(b) - .018, 1.62 + .26 * math.sin(b) + .018, "paint", YELLOW, 0)
    upright(p, circle(2.72, 1.62, .16, 20), (), .01, .01, "paint", YELLOW)
    upright(p, [(2.25, .45), (3.05, .45), (3.05, 1.0), (2.65, 1.32), (2.25, 1.0)], [[(2.32, .52), (2.98, .52), (2.98, .97), (2.65, 1.23), (2.32, .97)]], .01, .01, "paint", "#ff8fb0")
    upright(p, [(2.56, .52), (2.76, .52), (2.76, .84), (2.56, .84)], (), .01, .01, "paint", "#5fbf6a")
    lampje(p, 3.45, 2.3)
    p.box(-HALF, HALF, 0, .07, 4.46, 4.62, "stone", STONE, .015)
    return p


def achter5(rng):
    """Glass doors with green shutters, a small table with two chairs, herbs along the wall."""
    p = Part()
    for x in (-2.55, -1.55):
        huizen.kamer(p, x - .46, x + .46, .16, 2.35, .03)
    for x in (-3.05, -2.05, -1.05):
        p.box(x - .05, x + .05, 0, .10, .12, 2.42, "paint", WHITE, .01)
    for z in (.12, 1.0, 2.34):
        p.box(-3.05, -1.05, 0, .095, z, z + .09, "paint", WHITE, .008)
    luiken(p, -3.12, -.98, .14, 2.42, "#3d8a55")
    stoepje(p, -2.05, 2.4, 1, .45)
    p.put(table(.34, .72, "#ffffff"), [(.55, .55, 0)])
    p.put(chair("#ff8a3d"), [(-.12, .55, 0)], [0], 1.0)
    p.put(chair("#5fbf6a"), [(1.22, .55, 0)], [180], 1.0)
    p.lathe([(0, .72), (.05, .72), (.07, .86), (.05, .86), (0, .80)], "gloss", BLUES, 10, (.62, .50, 0))
    venster(p, .1, 1.5, 1.25, 2.65, WHITE, 1)
    for k in range(3):
        z = .55 + k * .55
        p.box(2.05, 3.65, .02, .22, z, z + .03, "wood", "#c8935a", .006)
        for j in range(4):
            x = 2.25 + j * .40
            p.lathe([(0, 0), (.06, 0), (.085, .13), (0, .13)], "paint", ("#c8643a", "#e8e2d2", BLUES)[(j + k) % 3], 10, (x, .12, z + .03), hard=30)
            groen(p, (x - .12, .02, z + .13), (x + .12, .24, z + .38), 34, rng, .10)
            if (j + k) % 2:
                bloesem(p, (x - .1, .06, z + .28), (x + .1, .22, z + .42), 9, rng, (RED, YELLOW, "#ffffff", PINK), 1.2)
    bulbs(p, [(-3.6 + k * .45, .16, 3.35 - .16 * math.sin(PI * ((k % 8) / 8.))) for k in range(17)], .045)
    p.pipe([(-3.6 + k * .45, .16, 3.40 - .16 * math.sin(PI * ((k % 8) / 8.))) for k in range(17)], .008, "paint", "#262c31", 4)
    p.box(-HALF, HALF, 0, .07, 4.46, 4.62, "stone", STONE, .015)
    return p


def achterop1(rng):
    """A balcony along both windows with the washing out."""
    p = Part()
    p.box(-2.6, 3.4, 0, .98, .02, .16, "stone", STONE, .02)
    hek(p, -2.55, 3.35, .93, .16, .95, "#3a6f8f", .14, .9)
    for x in (-2.2, 3.0):
        p.pipe([(x, .02, -.55), (x, .75, .02)], .03, "paint", "#3a6f8f", 6)
    p.box(-2.45, -2.41, .84, .88, .16, 2.35, "wood", WHITE, 0)
    p.box(3.21, 3.25, .84, .88, .16, 2.35, "wood", WHITE, 0)
    kleren(p, -2.4, 3.2, .86, 2.32, rng)
    q = Part()
    pot(q, 0, 0, .15, .26, rng, (RED, "#ffffff"))
    p.put(q, [(.42, .55, .16)])
    return p


def achterop2(rng):
    """Shutters and flowers at both windows, a pipe down the wall."""
    p = Part()
    for x in (-1.2, 2.0):
        luiken(p, x - .66, x + .66, .96, 2.54, "#e8a23a" if rng.random() < .5 else "#4f9e8a")
        bloembak(p, x - .62, x + .62, .04, .28, .66, .22, rng, "#7a4a2a", (RED, YELLOW, "#ffffff", PINK))
    pijp(p, 3.72, -.15, 3.3)
    p.box(-HALF, HALF, 0, .06, 0, .10, "stone", STONE, .01)
    return p


def achterop3(rng):
    """A striped awning over one window, a small round balcony at the other, a bird house."""
    p = Part()
    n = 7
    for k in range(n):
        a, b = -1.95 + 1.5 * k / n, -1.95 + 1.5 * (k + 1) / n
        P = [(a, .02, 2.86), (b, .02, 2.86), (b, .62, 2.42), (a, .62, 2.42), (b, .62, 2.30), (a, .62, 2.30)]
        p.add("fabric", P, [(0, 3, 2), (0, 2, 1), (3, 5, 4), (3, 4, 2), (3, 4, 5), (3, 2, 4), (0, 2, 3), (0, 1, 2)], None, None, rgb(WHITE if k % 2 else BLUES))
    p.box(1.05, 2.95, 0, .72, .60, .72, "stone", STONE, .02)
    hek(p, 1.1, 2.9, .67, .72, .85, "#262c31", .13, .66)
    bloembak(p, 1.12, 2.88, .70, .88, 1.18, .18, rng, "#ffffff", ("#8a5be0", PINK, "#ffffff"))
    p.box(.28, .56, .02, .26, 1.7, 2.02, "paint", RED, .01)
    p.add("paint", [(.22, 0, 2.0), (.62, 0, 2.0), (.62, .32, 2.0), (.22, .32, 2.0), (.42, 0, 2.24), (.42, .32, 2.24)], [(0, 5, 3), (0, 4, 5), (1, 5, 4), (1, 2, 5), (3, 5, 2), (0, 1, 4), (0, 2, 1), (0, 3, 2)], None, None, rgb("#ffe07a"))
    p.ball((.42, .262, 1.88), .05, "paint", "#262c31", 10, 6)
    p.box(-HALF, HALF, 0, .06, 0, .10, "stone", STONE, .01)
    return p


def achterop4(rng):
    """Ivy that climbed on, round the windows."""
    p = Part()
    for x0, x1, z0, z1 in ((-3.8, -2.0, 0, 3.0), (-2.4, .1, 2.6, 3.25), (-.35, 1.1, 0, 2.7), (.7, 2.2, 2.62, 3.2), (-2.0, -.4, 0, .75)):
        groen(p, (x0, .0, z0), (x1, .22, z1), int(170 * (x1 - x0) * (z1 - z0)), rng, .18, ("#2f6b2a", "#4a8a34", "#6aa845"))
    pijp(p, 3.6, -.15, 3.3)
    return p


def alle(parts):
    for k, f in enumerate((achter1, achter2, achter3, achter4, achter5)):
        huizen.nr = k * 5 + 2
        parts["Achter%d" % (k + 1)] = f(np.random.default_rng(810 + k))
    for k, f in enumerate((achterop1, achterop2, achterop3, achterop4)):
        parts["Achterop%d" % (k + 1)] = f(np.random.default_rng(830 + k))


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        wall = Part().box(-HALF, HALF, -.3, 0, 0, 4.7, "gevel", "#e9c9a0", 0).box(-HALF, HALF, -.3, 0, 4.7, 8.0, "gevel", "#e9c9a0", 0)
        for k in range(5):
            for q, z in ((wall, 0), (ps["Achter%d" % (k + 1)], 0), (ps["Achterop%d" % (k % 4 + 1)], 4.7)):
                ob = to_blender(q.pack(), "a%d%d" % (k, z), material)
                ob.location = (k * 7.8, 0, z)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "achter1.jpg", (7.8, 13, 2.4), (7.8, 0, 3.4), 24, (1500, 620), 24)
        shoot(out / "achter2.jpg", (23.4, 13, 2.4), (23.4, 0, 3.4), 24, (1500, 620), 24)
        shoot(out / "achter3.jpg", (24.5, 5.5, 1.7), (23.0, 0, 1.8), 24, (1100, 700), 24)
