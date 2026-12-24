"""The oil rig (booreiland): the free-fall lifeboat PLONS on its slide over the edge of the deck, the gantry with the trolley that fetches it out of the sea again,
and the two big valves of the flame. Metres; every part has its own origin, given with it. +x is ahead (east, over the sea), z 0 the deck.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P boor.py -- [--only A,B] [--foto DIR]
The slide has the numbers of IslandRedding.h: the boat lies at x 0, z LIG with its nose HELT down; the edge of the deck is 4 m further."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from lanceer import opvlak

R0 = np.random.default_rng(11)
ORANJE, WIT, ROOD, DONKER, GEEL = "#ff6a13", "#f4f2ec", "#d9271c", "#2a2f35", "#ffc21a"
HELT = math.radians(33)               # the slope of the slide
LIG = 4.8                             # the middle of the boat above the deck at rest
SPOOR = 1.0                           # the rails lie this far beside the middle
BUIK = 1.22                           # and touch the hull this far below it
BALK = 11.0                           # the beam with the trolley
VER = 13.6                            # how far it reaches over the sea, from the boat at rest


def romp(x):
    """Half width, depth and height of the boat at x."""
    X = [-4.2, -3.9, -3.0, -1.0, 1.0, 2.6, 3.7, 4.4]
    B = np.interp(x, X, [.95, 1.22, 1.42, 1.48, 1.45, 1.20, .72, .05])
    D = np.interp(x, X, [-.62, -.95, -1.18, -1.25, -1.22, -1.02, -.62, -.02])
    T = np.interp(x, X, [.95, 1.18, 1.32, 1.42, 1.44, 1.16, .74, .20])
    return B, D, T


def boot():
    """The lifeboat, 8.6 m, nose +x, origin in the middle of its hull. A face on its nose, a dome of glass over the two seats in front."""
    p = Part()
    s = np.linspace(-4.2, 4.4, 58)
    B, D, T = romp(s)
    for v in (B, D, T):
        for _ in range(5):
            v[1:-1] = (v[:-2] + 2 * v[1:-1] + v[2:]) / 4
    f = lambda x, v: np.interp(x, s, v)

    def punt(x, a):                                            # a: -1 the keel, 0 the widest, 1 the top
        c = np.cos(np.asarray(a) * PI / 2) ** .62
        z = np.where(np.asarray(a) < 0, f(x, D) * np.abs(np.sin(np.asarray(a) * PI / 2)) ** .8, f(x, T) * np.abs(np.sin(np.asarray(a) * PI / 2)) ** .8)
        return np.stack([np.broadcast_to(x, np.shape(c * f(x, B))) * 1.0, c * f(x, B), z], -1)

    def huid(x0, x1, a0, a1, mat, col, nx=None, na=8, lift=0.):
        xs = np.linspace(x0, x1, nx or max(4, int((x1 - x0) * 6)))
        As = np.linspace(a0, a1, na)
        for y in (-1, 1):
            g = np.array([[punt(x, a) for x in xs] for a in As]) * [1, y, 1]
            if lift:
                n = np.stack([g[..., 0] * 0, g[..., 1], g[..., 2]], -1)
                g = g + lift * n / np.maximum(1e-6, np.linalg.norm(n, axis=-1, keepdims=True))
            p.sheet(g, mat, col, None, True, False, False, y > 0)
    G0, G1, GA = .55, 3.25, .12                                # the glass: from x to x, above this line
    huid(-4.2, 4.4, -1, -.46, "laknieuw", ROOD, 50, 7)
    huid(-4.2, 4.4, -.46, -.40, "laknieuw", WIT, 50, 2)
    huid(-4.2, 4.4, -.40, GA, "laknieuw", ORANJE, 50, 7)
    huid(-4.2, G0, GA, 1, "laknieuw", ORANJE, 30, 10)
    huid(G1, 4.4, GA, 1, "laknieuw", ORANJE, 9, 8)
    # the stern: a round wall with a hatch and a handle
    o = [tuple(punt(-4.2, a)[1:] * [y, 1]) for y, a in [(-1, v) for v in np.linspace(-1, 1, 13)] + [(1, v) for v in np.linspace(1, -1, 13)[1:-1]]]
    opvlak(p, [(u, v) for u, v in o], (-4.2, 0, 0), (0, -1, 0), (0, 0, 1), "laknieuw", ORANJE)
    p.box(-4.27, -4.20, -.46, .46, -.42, .74, "laknieuw", WIT, .03).cyl((-4.34, .22, .12), (-4.27, .22, .12), .09, "lak", DONKER, 12)
    p.lathe([(.001, 0), (.20, 0), (.24, .03), (.20, .06), (.001, .06)], "gloss", "#9cd3e8", 20, (0, 0, 0)) if 0 else None
    # the tyre of rubber all round, at its widest
    for y in (-1, 1):
        p.pipe([punt(x, .02) * [1, y * 1.012, 1] for x in np.linspace(-4.15, 4.36, 40)], .085, "rubber", DONKER, 8)
    p.pipe([(-4.2, v * .95, .02) for v in np.linspace(-1, 1, 5)], .085, "rubber", DONKER, 8)
    # the dome
    huid(G0, G1, GA, 1, "glass", "#cfeaf2", 16, 9)
    for x in (G0, 1.55, 2.45, G1):
        p.pipe([punt(x, a) * [1, y, 1] for y, a in [(-1, v) for v in np.linspace(GA, 1, 9)] + [(1, v) for v in np.linspace(1, GA, 9)[1:]]], .042 if x in (G0, G1) else .028, "laknieuw", WIT, 8)
    for y in (-1, 1):
        p.pipe([punt(x, GA) * [1, y, 1] for x in np.linspace(G0, G1, 12)], .04, "laknieuw", WIT, 8)
    # a face on the nose: eyes that look ahead, a wide smile; whoever sits in it hangs behind its forehead
    for y in (-1, 1):
        a = punt(3.62, .50) * [1, y, 1]
        p.ball(a + [.02, y * .02, .0], .27, "gloss", WIT, 20, 12).ball(a + [.20, y * .07, .03], .135, "gloss", "#1b2430", 14, 8).ball(a + [.31, y * .05, .09], .04, "glow", "#ffffff", 8, 6)
        p.pipe([a + [.10 * math.cos(t) - .02, y * .30 * math.cos(t) + y * .02, .20 + .16 * math.sin(t)] for t in np.linspace(.35, PI - .35, 7)], .045, "laknieuw", DONKER, 6)
    p.pipe([punt(3.98 - .75 * abs(t) ** 1.6, -.16 + .20 * abs(t) ** 2) * [1, np.sign(t) if t else 1, 1] * [1, 1.02, 1] + [.03, 0, 0] for t in np.linspace(-1, 1, 21)], .05, "laknieuw", DONKER, 8)
    # small round windows, its name, a keel with two runners of steel, a propeller in a ring, a ring to lift it by
    for y in (-1, 1):
        for x in (-3.35, -2.72):
            c = punt(x, .47) * [1, y, 1]
            n = unit(np.array([0, y * .80, .60]))
            p.cyl(c - n * .05, c + n * .035, .21, "laknieuw", WIT, 22).cyl(c + n * .03, c + n * .05, .155, "darkglass", "#9fd2e2", 20)
        write_on(p, "PLONS", (-.98, y * 1.425, .60), (y * 1.0, 0, 0), (0, y * -.36, 1), .66, .05, "laknieuw", WIT, spacing=1.05)
        p.pipe([(x, y * SPOOR, float(-BUIK - .02 if -3.4 < x < 1.9 else f(x, D) * .80)) for x in np.linspace(-3.6, 2.2, 12)], .05, "lak", STEEL, 8)
        for x in (-3.0, -1.0, 1.0):
            p.box(x - .10, x + .10, y * SPOOR - .04, y * SPOOR + .04, -BUIK - .02, -.70, "lak", STEEL, 0)
    p.cyl((-4.55, 0, -.62), (-4.05, 0, -.62), .05, "lak", STEEL, 10)
    for k in range(4):
        q = Part()
        q.box(-.02, .02, -.07, .07, .04, .30, "lak", "#d8a53a", 0, None)
        p.put(q, [(-4.50, 0, -.62)], R=rotx(k * PI / 2 + .3))
    p.lathe([(.33, -.10), (.38, -.10), (.38, .10), (.33, .10), (.33, -.10)], "laknieuw", WIT, 24, (0, 0, 0)) if 0 else None
    a = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe([(-4.50, .40 * math.cos(t), -.62 + .40 * math.sin(t)) for t in a], .05, "laknieuw", WIT, 8, loop=True)
    for x in (-2.9, 0.):
        z = float(f(x, T))
        p.pipe([(x + .16 * math.cos(t), 0, z + .02 + .20 * math.sin(t)) for t in np.linspace(0, PI, 9)], .045, "lak", STEEL, 8)
    p.cyl((-3.45, 0, 1.15), (-3.45, 0, 1.95), .03, "lak", WIT, 8).ball((-3.45, 0, 2.0), .10, "glow", "#ffb347", 12, 8)
    # inside, behind the glass: a floor, two seats, a board with lights, the red handle between them
    p.box(.10, 3.0, -1.05, 1.05, -.86, -.80, "traanplaat", "#8a9299", 0).box(.02, .10, -1.2, 1.2, -.80, 1.05, "laknieuw", WIT, .02)
    for y in (-.56, .56):
        p.box(1.02, 1.62, y - .29, y + .29, -.52, -.34, "fabric", "#2d6fd0", .06).box(.86, 1.06, y - .29, y + .29, -.44, .46, "fabric", "#2d6fd0", .07)
        p.box(1.10, 1.54, y - .20, y + .20, -.80, -.50, "lak", DONKER, .02)
    p.box(2.30, 2.70, -.92, .92, -.60, -.12, "laknieuw", WIT, .08)
    for k in range(7):
        p.ball((2.31, -.72 + k * .24, -.14 + .05), .045, "glow", ("#ff5a4a", "#ffd34d", "#59d86c", "#58b7ff")[k % 4], 10, 6)
    p.cyl((1.75, 0, -.80), (1.86, 0, -.20), .035, "lak", STEEL, 8).ball((1.87, 0, -.14), .10, "gloss", ROOD, 14, 8)
    return p


def helling():
    """The slide with its rails, the landing at the hatch with its stairs, the gantry with the beam. Origin on the deck below the boat."""
    p = Part()
    c, s = math.cos(HELT), math.sin(HELT)
    af = lambda t, y, d=0.: (t * c + d * s, y, LIG - t * s + d * c)         # t along the slide from the middle of the boat, d above it
    t0, t1 = -3.9, 10.3
    for y in (-1, 1):
        p.pipe([af(t0, y * SPOOR, -BUIK - .12), af(t1, y * SPOOR, -BUIK - .12)], .075, "lak", STEEL, 10)
        ibeam(p, af(t0, y * SPOOR, -BUIK - .42), af(t1, y * SPOOR, -BUIK - .42), .42, .30, .04, "laknieuw", ROOD, af(0, 0, 1) - np.array(af(0, 0, 0)))
        # high kerbs with lamps: nobody falls off beside it
        p.pipe([af(t0, y * 1.72, -.95), af(t1, y * 1.72, -.95)], .06, "laknieuw", GEEL, 8)
        for t in np.arange(t0 + .4, t1, 1.5):
            p.cyl(af(t, y * SPOOR, -BUIK - .5), af(t, y * 1.72, -.95), .04, "laknieuw", GEEL, 6)
    for t in np.arange(t0 + .2, t1, .95):
        p.cyl(af(t, -SPOOR, -BUIK - .45), af(t, SPOOR, -BUIK - .45), .05, "lak", STEEL, 8)
    # legs under it: three on the deck, and two arms from below the edge that carry the end
    for x in (-3.0, .0, 2.9):
        z = LIG - x * math.tan(HELT) - (BUIK + .62) / c
        for y in (-1, 1):
            p.box(x - .13, x + .13, y * SPOOR - .13, y * SPOOR + .13, 0, z, "laknieuw", WIT, .02).box(x - .30, x + .30, y * SPOOR - .30, y * SPOOR + .30, 0, .05, "lak", STEEL, .01)
        if z > 1.2:
            p.cyl((x, -SPOOR, .25), (x, SPOOR, z - .15), .05, "laknieuw", WIT, 8).cyl((x, SPOOR, .25), (x, -SPOOR, z - .15), .05, "laknieuw", WIT, 8)
    for y in (-1, 1):
        p.cyl((3.5, y * SPOOR, -5.6), af(8.6, y * SPOOR, -BUIK - .6), .13, "laknieuw", WIT, 12).cyl((3.5, y * SPOOR, -2.0), af(5.4, y * SPOOR, -BUIK - .6), .10, "laknieuw", WIT, 12)
    # the bumper with stripes at the top, and the hook that lets go
    p.box(-4.9, -4.62, -1.35, 1.35, LIG + 1.0, LIG + 1.35, "laknieuw", GEEL, .03) if 0 else None
    # the landing at the hatch: 6.1 high, 2.6 by 3.4, with a gate towards the boat; the stairs come up along the y axis
    H = 6.1
    rooster(p, -6.45, -4.05, -1.7, 1.7, H, "lak", "#7c868d")
    p.box(-6.5, -4.0, -1.75, 1.75, H - .22, H - .06, "laknieuw", ROOD, .02)
    for x in (-6.3, -4.2):
        for y in (-1.55, 1.55):
            p.box(x - .10, x + .10, y - .10, y + .10, 0, H - .2, "laknieuw", WIT, .02)
        p.cyl((x, -1.55, .3), (x, 1.55, H - .6), .045, "laknieuw", WIT, 8)
    reling(p, [(-4.05, -1.7, H), (-6.45, -1.7, H), (-6.45, 1.7, H), (-6.10, 1.7, H)], 1.1, 1.2, "laknieuw", GEEL)
    reling(p, [(-4.45, 1.7, H), (-4.05, 1.7, H), (-4.05, .75, H)], 1.1, 1.2, "laknieuw", GEEL)
    reling(p, [(-4.05, -.75, H), (-4.05, -1.7, H)], 1.1, 1.2, "laknieuw", GEEL)
    trap(p, 0, 0, H, 1.45, .262, "lak", STEEL, GEEL, (-5.28, 1.75 + 33 * .262, 0), -PI / 2)
    # the gantry: two frames, a beam over the boat and far over the sea, with rails for the trolley
    for x in (-3.4, 2.9):
        for y in (-1, 1):
            p.cyl((x, y * 3.6, 0), (x, y * 1.9, BALK + .85), .20, "laknieuw", GEEL, 16).box(x - .42, x + .42, y * 3.6 - .42, y * 3.6 + .42, 0, .07, "lak", STEEL, .01)
            for z in np.arange(1.0, BALK - 1, 2.0):
                w = lambda h: y * (3.6 - 1.7 * h / (BALK + .85))
                p.cyl((x, w(z), z), (x, w(z + 1.0), z + 1.0), .212, "laknieuw", DONKER, 16)
        p.cyl((x, -2.1, BALK + .85), (x, 2.1, BALK + .85), .20, "laknieuw", GEEL, 14).ball((x, -2.1, BALK + .85), .22, "laknieuw", GEEL, 12, 8).ball((x, 2.1, BALK + .85), .22, "laknieuw", GEEL, 12, 8)
    ibeam(p, (-5.2, 0, BALK + .30), (VER + 1.2, 0, BALK + .30), .62, .52, .05, "laknieuw", GEEL)
    for a, b in (((2.9, 0, BALK + 3.6), (VER, 0, BALK + .6)), ((2.9, 0, BALK + 3.6), (-5.0, 0, BALK + .6))):
        p.cyl(a, b, .06, "lak", DONKER, 8)
    p.cyl((2.9, 0, BALK + .5), (2.9, 0, BALK + 3.7), .14, "laknieuw", GEEL, 12).ball((2.9, 0, BALK + 3.9), .24, "glow", "#ff4a3a", 14, 8)
    p.box(-5.5, -5.2, -.5, .5, BALK - .2, BALK + .8, "laknieuw", ROOD, .04).box(VER + 1.2, VER + 1.4, -.4, .4, BALK - .1, BALK + .7, "laknieuw", ROOD, .04)
    # the sign: a boat, an arrow down, waves. No word needed
    p.box(-6.42, -6.34, -1.25, 1.25, H + 1.5, H + 3.1, "laknieuw", WIT, .05)
    for y in (-1.15, 1.15):
        p.cyl((-6.38, y, H), (-6.38, y, H + 1.5), .05, "laknieuw", GEEL, 8)
    for x, r in ((-6.44, (0, -1, 0)),):
        pt = np.array([x, 0, H + 2.3])
        opvlak(p, [(-.75, .62), (.35, .22), (.52, -.02), (.30, -.16), (-.90, .28)], pt, r, (0, 0, 1), "laknieuw", ORANJE, .006)
        opvlak(p, [(.62, -.10), (.74, -.10), (.74, -.36), (.86, -.36), (.68, -.58), (.50, -.36), (.62, -.36)], pt, r, (0, 0, 1), "laknieuw", DONKER, .006)
        for k in range(5):
            opvlak(p, [(-1.0 + k * .40, -.66), (-.80 + k * .40, -.54), (-.60 + k * .40, -.66), (-.80 + k * .40, -.74)], pt, r, (0, 0, 1), "laknieuw", "#2d8fd0", .006)
    # three lamps that count down beside the boat (their glass; the light itself belongs to the game)
    p.box(-.20, .20, -2.52, -2.22, 3.7, 6.1, "laknieuw", DONKER, .05).cyl((0, -2.37, 0), (0, -2.37, 3.7), .09, "laknieuw", GEEL, 10)
    return p


def gloei(col):
    """The light in one of the three lamps, seen only while it burns."""
    return Part().ball((-.05, 0, 0), .225, "glow", col, 18, 10)


def lampje_():
    """One lamp of the three beside the slide: a round glass, 0.5 m, looking along -x."""
    p = Part()
    p.cyl((-.03, 0, 0), (.03, 0, 0), .26, "laknieuw", DONKER, 22).ball((-.03, 0, 0), .20, "gloss", "#ffffff", 18, 10)
    p.cyl((-.16, 0, .20), (.0, 0, .20), .24, "laknieuw", DONKER, 12) if 0 else None
    return p


def loopkat():
    """The trolley under the beam: four wheels, a drum; its cable begins at z -0.55. Origin on the rail."""
    p = Part()
    p.box(-.62, .62, -.46, .46, -.46, -.16, "laknieuw", ROOD, .04)
    for x in (-.42, .42):
        for y in (-.20, .20):
            p.cyl((x, y - .06, .02), (x, y + .06, .02), .13, "lak", DONKER, 14)
            p.box(x - .05, x + .05, y + (.10 if y > 0 else -.16), y + (.16 if y > 0 else -.10), -.3, .08, "laknieuw", ROOD, .01)
    p.cyl((0, -.36, -.50), (0, .36, -.50), .20, "lak", STEEL, 18)
    p.box(.62, .74, -.2, .2, -.42, -.2, "glow", "#ffd27a", .02)
    return p


def haak():
    """The hook with two short chains that hold the boat by its rings. Origin where the cable ends; the rings lie at z -1.5."""
    p = Part()
    p.lathe([(.001, .10), (.10, .06), (.14, -.05), (.14, -.24), (.07, -.34), (.001, -.36)], "laknieuw", GEEL, 14)
    p.cyl((-1.45, 0, -.42), (1.45, 0, -.42), .07, "lak", STEEL, 10).cyl((0, 0, -.3), (0, 0, -.45), .05, "lak", STEEL, 8)
    for x in (-1.45, 1.45):
        p.ball((x, 0, -.42), .11, "laknieuw", ROOD, 12, 8)
        for k in range(5):
            q = Part()
            a = np.linspace(0, 2 * PI, 13)[:-1]
            q.pipe([(.055 * math.cos(t), 0, .13 * math.sin(t)) for t in a], .022, "lak", STEEL, 6, loop=True)
            p.put(q, [(x, 0, -.58 - k * .20)], (k % 2) * PI / 2)
    return p


def kraan():
    """A valve as big as he is: a pipe out of the deck, a red wheel with a star in it that the game turns. The wheel is a part of its own."""
    p = Part()
    p.cyl((0, 0, 0), (0, 0, 1.15), .26, "laknieuw", "#3f8f86", 20).cyl((0, 0, 0), (0, 0, .10), .42, "lak", STEEL, 20).cyl((0, 0, .98), (0, 0, 1.12), .36, "lak", STEEL, 20)
    for k in range(8):
        a = k * PI / 4
        p.cyl((.34 * math.cos(a), .34 * math.sin(a), .10), (.34 * math.cos(a), .34 * math.sin(a), .16), .035, "lak", DONKER, 6)
    p.ball((0, 0, 1.15), .27, "laknieuw", "#3f8f86", 18, 10).cyl((0, 0, 1.2), (.30, 0, 1.42), .07, "lak", STEEL, 10)
    p.pipe([(0, .0, .55), (0, -.5, .55), (0, -.9, .30), (0, -.9, -.2)], .16, "laknieuw", "#3f8f86", 14)
    p.box(-.34, .34, .30, .34, .62, .96, "laknieuw", WIT, .02)
    opvlak(p, [(-.10, -.12), (.10, -.12), (.14, .0), (.06, .05), (.05, .14), (-.02, .06), (-.08, .10), (-.13, .0)], (0, .345, .79), (1, 0, 0), (0, 0, 1), "laknieuw", ORANJE, .004)
    return p


def kraanwiel():
    """The wheel of the valve, 1.1 m; it turns round +x, origin in its middle."""
    p = Part()
    a = np.linspace(0, 2 * PI, 33)[:-1]
    p.pipe([(0, .52 * math.cos(t), .52 * math.sin(t)) for t in a], .055, "laknieuw", ROOD, 10, loop=True)
    for k in range(5):
        t = k * 2 * PI / 5 + PI / 2
        p.cyl((0, 0, 0), (0, .50 * math.cos(t), .50 * math.sin(t)), .035, "laknieuw", ROOD, 8)
    p.cyl((-.08, 0, 0), (.08, 0, 0), .11, "laknieuw", WIT, 16)
    return p


def heli():
    """The landing place on the deck, 7.2 m round: asphalt a finger thick, a yellow ring and a white H of worn paint, green lamps round it. Origin on the deck, the bars of the H along x."""
    p, n = Part(), 128
    t = np.linspace(0, 2 * PI, n + 1)
    op = lambda r, z: np.column_stack([r * np.cos(t), r * np.sin(t), np.full(n + 1, z)])
    ring = lambda r0, r1, z, mat, col, z1=None: p.sheet(np.stack([op(r0, z), op(r1, z if z1 is None else z1)], 1), mat, col, None, True, flip=True)
    p.sheet(np.stack([op(r, .015) for r in (0., 2.4, 4.8, 7.12)], 1), "grondtaxi", "#ffffff", None, True, flip=True)
    ring(7.12, 7.24, .015, "laknieuw", "#3a4046", -.01)
    ring(6.72, 6.86, .022, "lijntaxi", "#f5f3ea")
    ring(5.52, 6.28, .022, "lijntaxi", "#f3b61f")
    a, b, c = 2.3, 1.25, 1.95                                       # the H as one outline
    flatten(p, [(-a, -c), (a, -c), (a, -b), (.36, -b), (.36, b), (a, b), (a, c), (-a, c), (-a, b), (-.36, b), (-.36, -b), (-a, -b)], .022, "lijntaxi", "#f5f3ea")
    for k in range(4):                                              # four short marks outside the ring, on the axes
        q = [(6.95 * math.cos(k * PI / 2) + x * math.cos(k * PI / 2) - y * math.sin(k * PI / 2), 6.95 * math.sin(k * PI / 2) + x * math.sin(k * PI / 2) + y * math.cos(k * PI / 2)) for x, y in ((-.62, -.09), (.12, -.09), (.12, .09), (-.62, .09))]
        flatten(p, q, .029, "lijntaxi", "#e4572e")
    for k in range(16):
        x, y = 6.99 * math.cos((k + .5) * PI / 8), 6.99 * math.sin((k + .5) * PI / 8)
        p.lathe([(.15, .0), (.13, .035), (.085, .045)], "laknieuw", "#24282c", 14, (x, y, 0), hard=25)
        p.lathe([(.085, .040), (.06, .065), (.001, .075)], "bordlicht", "#58ff9a", 12, (x, y, 0), hard=60)
    for k in range(6):                                              # where the helicopter is tied down when it blows
        x, y = 4.35 * math.cos((k + .5) * PI / 3), 4.35 * math.sin((k + .5) * PI / 3)
        p.lathe([(.16, .013), (.15, .024), (.001, .024)], "laknieuw", "#24282c", 16, (x, y, 0), hard=25)
        b_ = np.arange(14) * 2 * PI / 14
        p.pipe(np.column_stack([x + .075 * np.cos(b_), y + .075 * np.sin(b_), b_ * 0 + .032]), .011, "staal", "#c9ced2", 6, loop=True)
    return p


def bouw():
    return dict(BoorBoot=boot, BoorHelling=helling, BoorLamp=lampje_, BoorGloei0=lambda: gloei("#ffb020"), BoorGloei1=lambda: gloei("#4be05a"), BoorKat=loopkat, BoorHaak=haak, BoorKraan=kraan, BoorWiel=kraanwiel, BoorHeli=heli)


loose("BoorHeli")


def foto(obs, out, put):
    from mathutils import Matrix
    if "BoorBoot" in obs:
        o = put("BoorBoot", 0, 0, LIG)
        o.matrix_world = Matrix.Translation((0, 0, LIG)) @ Matrix.Rotation(HELT, 4, "Y")
    if "BoorHeli" in obs:
        put("BoorHeli", 0, 30)
    if "BoorHelling" in obs:
        put("BoorHelling", 0, 0)
        for k in range(3):
            put("BoorLamp", -.22, -2.37, 4.2 + .7 * k)
        put("BoorKat", 0, 0, BALK)
        put("BoorHaak", 0, 0, 7.4)
        put("BoorKraan", -9, 4)
        w = put("BoorWiel", -8.65, 4, 1.45)
        g = Part()
        g.box(-26, 4.0, -14, 14, -.4, -.01, "staal", "#4d7f74", 0)
        to_blender(g.pack(), "dek", material)
    stage(-27.2)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    beeld(out / "b1.png", (-13, 9, 2.4), (-1, 0, 4.4), 26)
    beeld(out / "b2.png", (17, -13, 3.5), (1, 0, 3.6), 30)
    beeld(out / "b3.png", (-6.0, .2, 7.8), (4, 0, 3.4), 22)
    beeld(out / "b4.png", (8.6, 5.2, 2.6), (1.5, 0, 3.6), 36)
    beeld(out / "b5.png", (-7.5, 6.6, 1.8), (-9, 4, 1.0), 30)


if __name__ == "__main__":
    go(bouw(), foto)
