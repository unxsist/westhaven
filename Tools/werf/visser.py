"""The fishing harbour at the foot of the red bridge: the pier with piles, ropes and lamps, the crane with the net that brings up something else every time, what
comes up in it, the octopus who comes when two turn the handles together, two cutters, the boat house with a boat that is being built, the fish stall, pots and nets.
Every part has its own origin, given with it; +x is ahead, z 0 the deck or the ground.   ... -P visser.py -- [--only A,B] [--foto DIR]"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from kade import smooth, boogje, bezier
from lanceer import opvlak, rand, lampje
from vlucht import vorm

R0 = np.random.default_rng(7)
HOUT = ["#b98c5a", "#a97c4c", "#c29a68", "#9d7347", "#b58858"]
ROODH, WITH, TEAL, CREME, DONKER = "#c23b2c", "#f1efe8", "#1f8f92", "#f3e9d2", "#33393f"
TOUW = "#d8c08d"


def plank(p, x0, x1, y0, y1, z0, z1, col=None, mat="pierhout"):
    p.box(x0, x1, y0, y1, z0, z1, mat, col or HOUT[int(R0.integers(5))], .012)


def pier():
    """6 m of pier along +y from 0, 10 wide, its deck at z 0: planks that differ, beams, piles with weed and shells, a kerb."""
    p = Part()
    n = 20
    for k in range(n):
        y = 6 * k / n
        j = R0.normal() * .012
        plank(p, -5.0 + j, 5.0 + j, y + .008, y + 6 / n - .008, -.075 + abs(R0.normal()) * -.004, .0)
        for x in (-4.4, -1.5, 1.5, 4.4):
            p.cyl((x, y + .15, -.002), (x, y + .15, .004), .017, "steel", "#6e6a63", 6)
    for x in (-4.4, -1.5, 1.5, 4.4):
        p.box(x - .11, x + .11, 0, 6, -.38, -.075, "pierhout", "#7d5c3a", .01)
    for y in (1.0,):
        p.box(-5.1, 5.1, y - .14, y + .14, -.70, -.38, "pierhout", "#6f5133", .015)
        for x in (-4.4, 0, 4.4):
            p.cyl((x, y, -15), (x, y, -.38), .21, "bark", "#6b4f35", 14)
            p.lathe([(.215, -4.3), (.25, -4.0), (.25, -3.2), (.215, -2.7)], "rubber", "#3f5a33", 14, (x, y, 0))
            for a in np.linspace(0, 2 * PI, 9)[:-1]:
                p.ball((x + .23 * math.cos(a), y + .23 * math.sin(a), -3.0 - .5 * R0.random()), .055, "stone", "#e2ddcf", 6, 4)
        p.cyl((-4.2, y, -3.6), (-.2, y, -.7), .09, "bark", "#6b4f35", 8)
        p.cyl((4.2, y, -3.6), (.2, y, -.7), .09, "bark", "#6b4f35", 8)
    for s in (-1, 1):
        p.box(s * 4.93 - .12, s * 4.93 + .12, 0, 6, .06, .24, "pierhout", "#d9b27c", .03)
        for y in (.6, 2.6, 4.6):
            p.box(s * 4.93 - .10, s * 4.93 + .10, y - .2, y + .2, 0, .06, "pierhout", "#6f5133", .01)
        p.box(s * 5.0 - .04, s * 5.0 + .04, 0, 6, -.34, -.02, "pierhout", "#8a6742", .01)
    return p


def touwwerk():
    """6 m of rope along the pier: posts with white heads every 2 m, two ropes that hang. Origin on the deck, along +y."""
    p = Part()
    for y in (0, 2, 4):
        p.lathe([(.10, 0), (.10, .92), (.125, .96), (.125, 1.02), (.085, 1.10), (.001, 1.13)], "pierhout", "#8d683f", 12, (0, y, 0))
        p.lathe([(.128, .97), (.128, 1.01), (.09, 1.10), (.001, 1.135)], "laknieuw", WITH, 12, (0, y, 0))
        for z, d in ((.86, .12), (.46, .15)):
            t = np.linspace(0, 1, 9)
            p.pipe(np.column_stack([t * 0, y + 2 * t, z - 4 * d * t * (1 - t)]), .022, "touw", TOUW, 7)
            p.lathe([(.118, z - .035), (.138, z), (.118, z + .035)], "touw", TOUW, 12, (0, y, 0))
    return p


def lamp():
    """A lamp post of the pier: a bent neck with a lantern, glows in the evening. Looks along +x."""
    p = Part()
    p.lathe([(.16, 0), (.16, .12), (.10, .20), (.075, .40), (.06, 2.7)], "laknieuw", TEAL, 14)
    p.pipe(bezier([(0, 0, 2.7), (0, 0, 3.6), (.75, 0, 3.7), (.80, 0, 3.12)], 12), .045, "laknieuw", TEAL, 10)
    p.lathe([(.05, 3.14), (.26, 2.98), (.27, 2.95), (.12, 2.94)], "laknieuw", TEAL, 18, (.80, 0, 0))
    p.lathe([(.001, 2.66), (.10, 2.68), (.15, 2.78), (.15, 2.90), (.11, 2.95)], "bordlicht", "#ffd9a0", 16, (.80, 0, 0))
    for a in np.linspace(0, 2 * PI, 5)[:-1] + .4:
        p.pipe([(.80 + .17 * math.cos(a), .17 * math.sin(a), 2.95), (.80 + .18 * math.cos(a), .18 * math.sin(a), 2.78), (.80, 0, 2.62)], .010, "laknieuw", TEAL, 5)
    p.pipe([(0, .02, 2.2), (0, .5, 2.2)], .022, "laknieuw", TEAL, 7)
    for y0, y1, c in ((.06, .5, ROODH),):
        p.box(-.008, .008, y0, y1, 1.62, 2.18, "doek", c, 0)
        for s in (-1, 1):
            o = np.array([(-.12, 0), (.02, .09), (.16, 0), (.02, -.09)])
            opvlak(p, o, (s * .012, .28, 1.92), (0, s, 0), (0, 0, 1), "doek", WITH, .002)
    return p


# ------------------------------------------------------------ the crane with the net
def mast():
    """Its foot, mast and gear; the arm turns on top (z 4.3). Origin on the deck."""
    p = Part()
    p.lathe([(.80, 0), (.80, .10), (.62, .16), (.50, .34), (.001, .34)], "lak", DONKER, 32)
    for a in np.linspace(0, 2 * PI, 9)[:-1]:
        p.cyl((.70 * math.cos(a), .70 * math.sin(a), .08), (.70 * math.cos(a), .70 * math.sin(a), .16), .045, "steel", "#c9ced2", 6)
    p.lathe([(.34, .3), (.30, .6), (.24, 3.7), (.24, 4.1), (.36, 4.14), (.36, 4.28), (.001, 4.28)], "laknieuw", ROODH, 26)
    for z in (1.2, 2.1, 3.0):
        p.lathe([(.305 - .03 * (z - .6), z), (.315 - .03 * (z - .6), z + .02), (.315 - .03 * (z - .6), z + .40), (.30 - .03 * (z - .6), z + .42)], "laknieuw", WITH, 26)
    for s in (-1, 1):                                                                   # wheels with teeth that he sees turn with the handle
        p.cyl((s * .30, .0, 1.25), (s * .46, .0, 1.25), .12, "steel", "#8d949a", 14)
    b = Part().box(-.62, .62, -.05, .05, -.24, .24, "laknieuw", CREME, .04)
    write_on(b, "VANGST!", (0, -.052, -.10), (-1, 0, 0), (0, 0, 1), .27, .02, "laknieuw", ROODH)
    p.put(b, [(0, -.36, 2.32)])
    return p


def arm():
    """The boom along +x, 7.6 long, from the top of the mast; the rope runs over the wheel at its tip (7.4, 0, .9)."""
    p = Part()
    p.lathe([(.34, 0), (.34, .16), (.18, .26), (.18, .80), (.001, .80)], "lak", DONKER, 24)
    for y in (-.16, .16):
        p.pipe([(-1.1, y, .12), (0, y, .30), (7.4, y * .5, .92)], .07, "laknieuw", ROODH, 12)
    for k in range(9):
        a, b = k / 9, (k + .5) / 9
        q = lambda t, s: (7.2 * t, s * (.16 - .08 * t), .30 + .60 * t)
        p.cyl(q(a, -1), q(b, 1), .028, "laknieuw", WITH, 7)
        p.cyl(q(b, 1), q((k + 1) / 9, -1), .028, "laknieuw", WITH, 7)
    p.pipe([(0, 0, .78), (0, 0, 1.7)], .06, "laknieuw", ROODH, 10)
    p.pipe([(-1.05, 0, .16), (0, 0, 1.68), (7.3, 0, .98)], .018, "steel", "#5b6166", 6)
    p.box(-1.75, -.95, -.42, .42, -.18, .42, "beton", "#a8a398", .05)
    q = Part().lathe([(.10, -.07), (.24, -.07), (.20, 0), (.24, .07), (.10, .07)], "lak", DONKER, 22)
    p.put(q, [(7.4, 0, .92)], R=rotx(PI / 2))
    p.cyl((7.4, -.14, .92), (7.4, .14, .92), .05, "steel", "#c9ced2", 10)
    p.lathe([(.001, .10), (.10, .12), (.13, .20), (.09, .29), (.001, .32)], "bordlicht", "#ff5a3c", 14, (0, 0, 1.62))
    return p


def lier():
    """The winch that he turns: a drum with rope between two cheeks, on a foot. Axle along y at z .92; the handle is its own part."""
    p = Part()
    p.box(-.42, .42, -.40, .40, 0, .10, "lak", DONKER, .03)
    for s in (-1, 1):
        p.prism(rrect(-.30, .30, -.05, .05, .02, 2), .1, .55, "laknieuw", TEAL) if False else None
        q = Part().plate([(-.34, .08), (.34, .08), (.20, 1.06), (.08, 1.16), (-.08, 1.16), (-.20, 1.06)], [circle(0, .92, .09, 14)], 0, .05, "laknieuw", TEAL)
        p.put(q, [(0, s * .30 + .025, 0)], R=rotx(PI / 2))
    p.cyl((0, -.46, .92), (0, .46, .92), .055, "steel", "#c9ced2", 14)
    q = Part().lathe([(.30, -.25), (.30, -.21), (.17, -.21), (.17, .21), (.30, .21), (.30, .25), (.05, .25)], "pierhout", "#a97c4c", 24)
    for z in np.arange(-.19, .2, .046):
        q.lathe([(.17, z - .022), (.205, z), (.17, z + .022)], "touw", TOUW, 24)
    p.put(q, [(0, 0, .92)], R=rotx(PI / 2))
    for t in np.linspace(0, 2 * PI, 4)[:-1]:
        p.box(-.01, .01, -.01, .01, 0, .01, "steel", "#c9ced2", 0) if False else None
    s = np.array([(-.05, 0), (.05, 0), (.05, .24), (.13, .24), (0, .40), (-.13, .24), (-.05, .24)])
    a = np.linspace(-.4, PI * 1.25, 26)
    o = np.vstack([np.column_stack([.23 * np.cos(a), .23 * np.sin(a)]), np.column_stack([.17 * np.cos(a[::-1]), .17 * np.sin(a[::-1])])])
    opvlak(p, o, (0, -.332, .46), (1, 0, 0), (0, 0, 1), "laknieuw", WITH, .004)          # an arrow that goes round: no words needed
    e = np.array([math.cos(a[-1]), math.sin(a[-1])]) * .20
    opvlak(p, [(e[0] - .10, e[1] + .02), (e[0] + .10, e[1] + .02), (e[0] + .02, e[1] - .15)], (0, -.332, .46), (1, 0, 0), (0, 0, 1), "laknieuw", WITH, .004)
    del s
    return p


def slinger():
    """The handle: turns round y; the origin on the axle, its grip at the end."""
    p = Part()
    p.cyl((0, -.03, 0), (0, .03, 0), .09, "lak", DONKER, 16)
    p.box(-.035, .035, -.03, .03, 0, .46, "steel", "#c9ced2", .01)
    p.cyl((0, .0, .44), (0, -.26, .44), .028, "steel", "#c9ced2", 10)
    p.lathe([(.05, 0), (.062, .05), (.058, .16), (.045, .20), (.001, .20)], "laknieuw", ROODH, 14, (0, 0, 0)) if False else None
    q = Part().lathe([(.045, 0), (.062, .05), (.058, .16), (.040, .21), (.001, .21)], "laknieuw", ROODH, 14)
    p.put(q, [(0, -.06, .44)], R=rotx(PI / 2))
    return p


def touw():
    p = Part()
    p.cyl((0, 0, -1), (0, 0, 0), .022, "touw", TOUW, 8)
    return p


def netvorm(t, open_=False):
    """Radius and height along the net: 0 the ring on top, 1 below."""
    r = np.interp(t, [0, .12, .35, .62, .85, 1], [.05, .30, .84, 1.02, .78, .10 if not open_ else 1.15])
    return r, -.25 - 2.0 * t


def net(open_=False):
    """The net, hanging: ring in the origin, strands crosswise, corks and leads. Open: it hangs wide over what fell out."""
    p = Part()
    p.lathe([(.05, .05), (.09, 0), (.05, -.05)], "steel", "#c9ced2", 12, (0, 0, 0))
    n = 18
    t = np.linspace(0, 1, 15)
    r, z = netvorm(t, open_)
    for s in (-1, 1):
        for k in range(n):
            a = 2 * PI * k / n + s * t * 1.9
            p.pipe(np.column_stack([r * np.cos(a), r * np.sin(a), z]), .013, "touw", "#3f9a8a" if s > 0 else "#4fae9c", 4)
    for k in range(4):
        a = 2 * PI * k / 4
        p.pipe([(0, 0, 0), (.30 * math.cos(a), .30 * math.sin(a), -.49)], .018, "touw", TOUW, 6)
    for k in range(9):
        a = 2 * PI * k / 9
        rr, zz = netvorm(.36, open_)
        p.ball((rr * math.cos(a), rr * math.sin(a), zz), .085, "laknieuw", "#f2711c", 10, 6)
    return p


# ------------------------------------------------------------ what comes up
def laars():
    """An old wellington, as big as he is; a little fish looks out of it. Origin below its sole."""
    p = Part()
    c = "#2f7a4a"
    grid = []
    for t in np.linspace(0, 1, 15):
        # from the sole up the leg: an oval that slides back and becomes round
        z = 1.35 * t
        lx = np.interp(t, [0, .10, .22, .36, .5, 1], [.62, .64, .56, .36, .30, .33])
        ly = np.interp(t, [0, .10, .22, .36, .5, 1], [.24, .27, .27, .25, .25, .29])
        cx = np.interp(t, [0, .10, .22, .36, .5, 1], [.26, .27, .20, .02, -.02, -.02])
        a = np.linspace(0, 2 * PI, 29)
        grid.append(np.column_stack([cx + lx * np.cos(a), ly * np.sin(a) * (1 - .25 * np.maximum(0, np.cos(a)) * (t < .3)), np.full(29, z + .10)]))
    p.sheet(np.array(grid), "laknieuw", c, None, True, False, True, False, True)
    o = np.array([(.26 + .66 * math.cos(a), .28 * math.sin(a) * (1 - .25 * max(0, math.cos(a)))) for a in np.linspace(0, 2 * PI, 29)[:-1]])
    p.prism(o, 0, .11, "rubber", "#2a2b2e")
    p.lathe([(.33, 1.40), (.36, 1.42), (.36, 1.48), (.31, 1.48), (.29, 1.2), (.001, 1.2)], "laknieuw", "#e9c93b", 28, (-.02, 0, 0), squash=.88)
    q = vis_(Part(), "#ff8a2b", "#ffd9a0", 1.5)
    p.put(q, [(-.02, 0, 1.52)], R=roty(-1.15))
    return p


def vis_(p, col, buik, s=1.0, mat="laknieuw"):
    """A fish .42 long, nose at +x, middle in the origin."""
    x = np.array([-.17, -.12, -.05, .04, .12, .18, .205])
    h = np.array([.018, .040, .072, .085, .070, .038, .004])
    a = np.linspace(0, 2 * PI, 17)
    g = np.array([np.column_stack([np.full(17, xi), hi * .5 * np.cos(a), hi * np.sin(a)]) for xi, hi in zip(x, h)])
    cc = np.array([[rgb(buik if math.sin(t) < -.25 else col) for t in a] for _ in x]) if False else col
    q = Part().sheet(g, mat, cc, None, True, False, True)
    q.box(-.19, -.16, -.008, .008, -.02, .02, mat, col, 0)
    for z in (-1, 1):
        V = [(-.16, 0), (-.25, z * .085), (-.225, z * .01)]
        q.put(Part().prism(V if z > 0 else V[::-1], -.006, .006, mat, buik), R=rotx(PI / 2))
    q.put(Part().prism([(-.05, .07), (.05, .078), (-.03, .125)], -.006, .006, mat, buik), R=rotx(PI / 2))
    for s_ in (-1, 1):
        q.ball((.135, s_ * .031, .018), .019, "gloss", "#fbfaf5", 10, 6)
        q.ball((.142, s_ * .042, .019), .011, "gloss", "#101316", 8, 5)
        q.put(Part().prism([(.02, -.02), (.06, -.01), (0, -.075)] if s_ > 0 else [(.02, -.02), (0, -.075), (.06, -.01)], -.005, .005, mat, buik), [(0, s_ * .045, 0)], R=rotx(PI / 2))
    p.put(q, scale=s)
    return p


def vis():
    return vis_(Part(), OWNPAINT, "#f4efe2")


def krab():
    """A crab, 1.7 m wide, that looks astonished; walks along y. Origin on the ground."""
    p = Part()
    c, d = "#e8492e", "#c23420"
    p.lathe([(.001, .20), (.40, .24), (.62, .38), (.66, .50), (.56, .64), (.30, .76), (.001, .80)], "laknieuw", c, 36, squash=1.18)
    p.lathe([(.001, .16), (.42, .20), (.60, .34)], "laknieuw", "#f7c9a4", 30, squash=1.18)
    for x, y, r in ((.05, .30, .09), (-.20, .10, .07), (-.14, -.32, .10), (.18, -.12, .06)):
        z = .79 - .36 * (x * x + y * y)
        p.ball((x, y, z - .03), r, "laknieuw", "#ff8a5c", 12, 6)
    for s in (-1, 1):
        p.pipe([(.40, s * .18, .62), (.50, s * .22, .98)], .045, "laknieuw", c, 10)
        p.ball((.52, s * .22, 1.08), .15, "gloss", "#fbfaf5", 18, 12)
        p.ball((.62, s * .205, 1.09), .075, "gloss", "#101316", 14, 9)
        for k in range(3):                                                              # legs
            a = -.75 + .52 * k
            u = np.array([math.sin(a) * .9, s * math.cos(a), 0])
            b = np.array([0, 0, .42]) + u * np.array([1, 1.18, 1]) * .56
            p.pipe([b, b + u * .34 + (0, 0, .22), b + u * .66 + (0, 0, -.12), b + u * .74 + (0, 0, -.40)], .055, "laknieuw", d, 9)
        b = np.array([.42, s * .52, .46])                                               # arm and claw
        e = b + (.38, s * .32, .16)
        p.pipe([b, b + (.14, s * .28, .06), e], .075, "laknieuw", d, 10)
        for t, q in ((.0, .26), (.0, -.26)):
            o = np.array(smooth([(-.05, 0), (.10, .16), (.34, .17), (.50, .05), (.36, .07), (.16, .03)]))
            if q < 0:
                o = o[::-1] * (1, -1)
            p.put(Part().prism(o, -.09, .09, "laknieuw", c), [tuple(e)], R=rotz(s * .25) @ rotx(PI / 2 * 0) @ rotz(q))
    p.put(Part().pipe(np.column_stack([np.full(9, 0.), .13 * np.sin(np.linspace(-1, 1, 9)), .03 * np.cos(np.linspace(-PI, PI, 9))]), .014, "laknieuw", "#5b1710", 6), [(.70, 0, .50)])
    return p


def kist():
    """A treasure chest with its lid off, heaped with coins. Origin below, +x its front; the lid turns at (-.40, 0, .62)."""
    p = Part()
    for k in range(4):
        p.box(-.42, .42, -.62, .62, .03 + .15 * k, .03 + .15 * k + .145, "wood", ["#8a5a30", "#7c4f29"][k % 2], .012)
    for y in (-.50, 0, .50):
        p.box(-.44, .44, y - .045, y + .045, .01, .625, "goud", "#e2b13c", .008)
    p.box(.42, .47, -.12, .12, .34, .60, "goud", "#e2b13c", .015)
    r = np.random.default_rng(4)
    for k in range(70):
        x, y = r.uniform(-.34, .34), r.uniform(-.54, .54)
        z = .62 + .18 * (1 - (x / .42) ** 2) * (1 - (y / .62) ** 2) + r.uniform(-.03, .03)
        q = Part().lathe([(.001, -.012), (.075, -.012), (.082, 0), (.075, .012), (.001, .012)], "goud", "#ffd34d", 14)
        p.put(q, [(x, y, z)], R=rotx(r.normal() * .5) @ roty(r.normal() * .5))
    for c, x, y in (("#e5322d", .12, .2), ("#2f9bff", -.1, -.25), ("#49b83f", .2, -.1)):
        p.lathe([(.001, -.09), (.09, .02), (.06, .07), (.001, .075)], "gloss", c, 8, (x, y, .86), hard=10)
    return p


def deksel():
    """The lid of the chest: hinge along y in the origin, shut it lies over +x."""
    p = Part()
    a = np.linspace(0, PI, 13)
    g = np.array([np.column_stack([.42 - .44 * np.cos(a), np.full(13, y), .30 * np.sin(a)]) for y in np.linspace(-.64, .64, 6)])
    p.sheet(g, "wood", "#8a5a30", None, True, False, False, False, True)
    for y in (-.62, 0, .62):
        p.pipe(np.column_stack([.42 - .455 * np.cos(a), np.full(13, y), .315 * np.sin(a)]), .035, "goud", "#e2b13c", 8)
    for y, s in ((-.64, -1), (.64, 1)):
        q = np.column_stack([.42 - .44 * np.cos(a), .30 * np.sin(a)])
        p.put(Part().prism(q[::-1] if s > 0 else q[::-1], -.01, .01, "wood", "#7c4f29"), [(0, y, 0)], R=rotx(PI / 2))
    return p


def fiets():
    """A bicycle that lay in the sea for years: weed on it, a starfish on the saddle, a bell that still works."""
    p = Part()
    for x in (-.52, .52):
        t = np.linspace(0, 2 * PI, 33)[:-1]
        p.pipe(np.column_stack([x + .34 * np.cos(t), 0 * t, .36 + .34 * np.sin(t)]), .028, "rubber", "#2a2b2e", 8, True)
        for k in range(8):
            a = PI * k / 8
            p.cyl((x + .32 * math.cos(a), 0, .36 + .32 * math.sin(a)), (x - .32 * math.cos(a), 0, .36 - .32 * math.sin(a)), .006, "steel", "#9aa3a9", 5)
    c = "#2f8fd0"
    for a, b in (((-.52, .36), (-.12, .34)), ((-.52, .36), (-.20, .84)), ((-.12, .34), (-.22, .92)), ((-.12, .34), (.34, .80)), ((-.20, .80), (.32, .88)), ((.52, .36), (.32, 1.02))):
        p.cyl((a[0], 0, a[1]), (b[0], 0, b[1]), .025, "lakroest", c, 10)
    p.pipe([(.32, -.27, 1.05), (.36, -.10, 1.06), (.32, 0, 1.02), (.36, .10, 1.06), (.32, .27, 1.05)], .02, "steel", "#c9ced2", 8)
    p.ball((.33, .14, 1.10), .05, "gloss", "#e6eaed", 12, 7)
    p.lathe([(.001, .90), (.09, .92), (.10, .97), (.001, 1.0)], "rubber", "#4a2f1a", 14, (-.24, 0, 0), squash=.7)
    o = np.array([(.11 * (1 if k % 2 == 0 else .42) * math.cos(2 * PI * k / 10), .11 * (1 if k % 2 == 0 else .42) * math.sin(2 * PI * k / 10)) for k in range(10)])
    p.prism(smooth(o, 3) + np.array((-.24, 0)), 1.0, 1.035, "laknieuw", "#ff8a2b")
    r = np.random.default_rng(2)
    for k in range(16):
        x, z = r.uniform(-.6, .5), r.uniform(.6, .9)
        t = np.linspace(0, 1, 6)
        p.pipe(np.column_stack([x + .05 * np.sin(5 * t + k), .03 * np.cos(4 * t + k), z - .45 * t]), .012, "rubber", "#3f7a3a", 5)
    return p


# ------------------------------------------------------------ the octopus
OCTO, OCTOB = "#e5649a", "#ffd0dd"


def octokop():
    """Its head, 3.4 m high, looks along +x; the eyes are balls of their own (Octooog). Origin at the waterline, in the middle."""
    p = Part()
    prof = [(1.10, -1.2), (1.05, -.4), (1.02, .2), (1.20, .9), (1.52, 1.7), (1.58, 2.3), (1.34, 3.0), (.78, 3.42), (.001, 3.55)]
    q = np.array(prof)
    t = np.linspace(0, len(q) - 1, 40)
    fine = np.column_stack([np.interp(t, range(len(q)), q[:, 0]), np.interp(t, range(len(q)), q[:, 1])])
    for _ in range(4):
        fine[1:-1] = (fine[:-2] + 2 * fine[1:-1] + fine[2:]) / 4
    p.lathe([tuple(v) for v in fine], "laknieuw", OCTO, 48, hard=80)
    r = np.random.default_rng(8)
    for k in range(13):                                                                 # spots on its crown
        a, z = r.uniform(1.0, 5.3), r.uniform(1.7, 3.1)
        R = np.interp(z, fine[:, 1], fine[:, 0])
        p.ball((R * math.cos(a) * .97, R * math.sin(a) * .97, z), r.uniform(.09, .2), "laknieuw", "#f58ab5", 12, 7)
    for s in (-1, 1):                                                                   # cheeks, sockets of the eyes
        p.ball((1.0, s * .70, .55), .20, "laknieuw", "#ff9ec2", 14, 8)
        p.lathe([(.50, 0), (.52, .10), (.44, .20), (.38, .16)], "laknieuw", "#d24f86", 24) if False else None
    a = np.linspace(-1, 1, 15)
    p.pipe(np.column_stack([1.09 - .12 * a * a, .50 * a, .42 + .20 * a * a]), .045, "laknieuw", "#7a1f4a", 8)
    return p


def octooog():
    """An eye that looks along +x, radius .46."""
    p = Part()
    r = .46
    p.ball((0, 0, 0), r, "gloss", "#fbfaf5", 28, 18)
    for ang, lift, col in ((.62, .006, "#2c9c6a"), (.40, .011, "#101316")):
        a = np.linspace(0, ang, 7)[::-1]
        g = Part().lathe(np.column_stack([np.maximum(.001, (r + lift) * np.sin(a)), (r + lift) * np.cos(a)]), "gloss", col, 28, hard=80)
        p.put(g, R=roty(PI / 2))
    p.ball((r * .93, .10, .15), .055, "bordlicht", "#ffffff", 10, 6)
    return p


def octostuk():
    """A piece of an arm, .5 long along +x, radius .3 at its beginning and .27 at its end; suckers below (-z). The game strings them together, thinner and thinner."""
    p = Part()
    x = np.linspace(-.10, .60, 8)
    r = np.interp(x, [-.10, 0, .5, .60], [.20, .30, .27, .16])
    a = np.linspace(0, 2 * PI, 21)
    p.sheet(np.array([np.column_stack([np.full(21, xi), ri * np.cos(a), ri * np.sin(a)]) for xi, ri in zip(x, r)]), "laknieuw", OCTO, None, True, False, True)
    for y in (-.10, .10):
        for xi in (.12, .37):
            q = Part().lathe([(.075, 0), (.085, .03), (.05, .05), (.02, .02), (.001, .015)], "laknieuw", OCTOB, 14)
            p.put(q, [(xi, y, -.27 + .03)], R=rotx(PI))
    return p


# ------------------------------------------------------------ boats
def kotter():
    """A cutter of 15 m, nose +x, waterline z 0: a round bow, red below the water, the house aft, two booms with nets, a lamp on top. Its hull has the colour of the copy."""
    p = Part()
    L = [-7.2, -6.6, -4.5, -1.5, 2.0, 4.6, 6.4, 7.5]
    W = [1.75, 2.05, 2.35, 2.45, 2.35, 1.85, .95, .06]
    top = [1.55, 1.50, 1.35, 1.30, 1.50, 1.95, 2.45, 2.85]
    deep = [-.5, -.9, -1.2, -1.3, -1.3, -1.1, -.7, -.1]
    s = np.linspace(0, len(L) - 1, 40)
    f = lambda v: np.interp(s, range(len(L)), v)
    X, B, T, D = f(L), f(W), f(top), f(deep)
    for v in (B, T, D):
        for _ in range(3):
            v[1:-1] = (v[:-2] + 2 * v[1:-1] + v[2:]) / 4
    def zijde(u):                                                                       # u 0 the keel, 1 the rail
        return np.sin(np.clip(u, 0, 1) * PI / 2) ** .62
    for y in (-1, 1):
        for u0, u1, col, mat in ((0, .42, "#a8322a", "laknieuw"), (.42, .47, WITH, "laknieuw"), (.47, .93, OWNPAINT, "laknieuw"), (.93, 1.0, WITH, "laknieuw")):
            us = np.linspace(u0, u1, 7)
            g = np.array([np.column_stack([X + .55 * (u - .5) * (X > 4) * (X - 4) / 3.5, y * B * zijde(u), D + (T - D) * u]) for u in us])
            p.sheet(g, mat, col, None, True, False, False, y > 0)
    P = np.vstack([np.column_stack([X[0] * np.ones(9), np.linspace(-1, 1, 9) * B[0], np.full(9, z)]) for z in (0,)])
    o = [(y * B[0] * zijde(u), D[0] + (T[0] - D[0]) * u) for y, u in [(-1, v) for v in np.linspace(0, 1, 9)] + [(1, v) for v in np.linspace(1, 0, 9)]]
    opvlak(p, [(v[0], v[1]) for v in o], (X[0], 0, 0), (0, -1, 0), (0, 0, 1), "laknieuw", OWNPAINT, 0)
    del P
    # deck, bulwark inside, rail
    dk = T - .62
    line = np.vstack([np.column_stack([X, B * .97, dk]), np.column_stack([X[::-1], -B[::-1] * .97, dk[::-1]])])
    n = len(X)
    grid = np.array([np.column_stack([np.full(7, X[i]), np.linspace(-1, 1, 7) * B[i] * .97, np.full(7, dk[i])]) for i in range(n)])
    p.sheet(grid, "pierhout", "#b98c5a", None, True, False, False, False)
    for y in (-1, 1):
        g = np.array([np.column_stack([X + .5 * .55 * (X > 4) * (X - 4) / 3.5, y * B * .955, dk + (T - dk) * u]) for u in (0, 1)])
        p.sheet(g, "laknieuw", CREME, None, True, False, False, y < 0)
        p.pipe(np.column_stack([X + .275 * (X > 4) * (X - 4) / 3.5, y * B * .985, T + .02]), .06, "pierhout", "#8a5a30", 8)
    p.cyl((X[0] + .02, -B[0], T[0] + .02), (X[0] + .02, B[0], T[0] + .02), .06, "pierhout", "#8a5a30", 8)
    del line
    # the house
    z = .78
    p.box(-6.0, -3.1, -1.25, 1.25, z, z + 1.15, "laknieuw", WITH, .10)
    p.box(-5.8, -3.0, -1.15, 1.15, z + 1.15, z + 2.35, "laknieuw", WITH, .12)
    p.box(-6.1, -2.75, -1.35, 1.35, z + 2.35, z + 2.52, "laknieuw", "#d8433a", .06)
    for y in (-.76, 0, .76):
        p.box(-3.01, -2.97, y - .31, y + .31, z + 1.42, z + 2.12, "darkglass", "#22333d", .02)
        p.box(-3.0, -2.98, y - .36, y + .36, z + 1.37, z + 2.17, "wood", "#8a5a30", .01)
    for s_ in (-1, 1):
        for x in (-3.7, -4.5, -5.3):
            p.box(x - .29, x + .29, s_ * 1.15 - .02, s_ * 1.15 + .02, z + 1.42, z + 2.10, "darkglass", "#22333d", .02)
        q = Part().lathe([(.21, 0), (.27, .02), (.27, .06), (.21, .08)], "goud", "#d9a441", 22)
        for x in (-3.8, -5.0):
            p.put(q, [(x, s_ * 1.25, z + .62)], R=rotx(-s_ * PI / 2))
            p.put(Part().lathe([(.001, .04), (.21, .04)][::-1], "darkglass", "#22333d", 22), [(x, s_ * 1.25, z + .62)], R=rotx(-s_ * PI / 2))
        q = Part().lathe([(.20, -.06), (.27, -.05), (.30, 0), (.27, .05), (.20, .06)], "laknieuw", "#f2711c", 26)
        p.put(q, [(-2.2, s_ * 2.16, 1.22)], R=rotx(PI / 2))
    p.lathe([(.28, z + 2.5), (.28, z + 3.5), (.33, z + 3.52), (.33, z + 3.66), (.22, z + 3.66), (.22, z + 3.2)], "laknieuw", "#f3b61f", 22, (-5.3, 0, 0))
    p.lathe([(.285, z + 3.0), (.29, z + 3.02), (.29, z + 3.22), (.285, z + 3.24)], "laknieuw", INK, 22, (-5.3, 0, 0))
    # mast, booms, nets
    p.cyl((-1.6, 0, .7), (-1.6, 0, 7.4), .11, "laknieuw", CREME, 14, .07)
    p.lathe([(.001, 7.38), (.10, 7.42), (.12, 7.52), (.08, 7.62), (.001, 7.64)], "bordlicht", "#fff1cf", 14, (-1.6, 0, 0))
    for s_ in (-1, 1):
        tip = (-.6, s_ * 4.3, 5.9)
        p.cyl((-1.6, s_ * .15, 1.6), tip, .07, "laknieuw", "#f3b61f", 10, .05)
        p.pipe([tip, (-1.6, 0, 7.2)], .014, "steel", "#5b6166", 5)
        p.pipe([(-1.6, 0, 7.2), (6.9, 0, 2.7)], .014, "steel", "#5b6166", 5) if s_ > 0 else p.pipe([(-1.6, 0, 7.2), (-7.0, 0, 1.6)], .014, "steel", "#5b6166", 5)
        for k in range(11):                                                             # the net hangs in folds from its boom
            a = k / 10
            q = np.array(tip) + (np.array([-1.6, s_ * .3, 2.4]) - tip) * a * .8
            t = np.linspace(0, 1, 7)
            p.pipe(np.column_stack([q[0] + .10 * np.sin(6 * t + k), q[1] + .10 * np.cos(5 * t + k), q[2] - (2.0 + .8 * math.sin(k * 1.3)) * t]), .035, "touw", "#3f9a8a", 5)
        for k in range(6):
            p.ball((-1.0 + .1 * k, s_ * (1.0 + .5 * k), 1.6 + .55 * k), .11, "laknieuw", "#f2711c", 10, 6)
    # winch, boxes of fish, coils, an anchor on the bow, tyres
    q = Part().lathe([(.36, -.5), (.36, -.44), (.20, -.44), (.20, .44), (.36, .44), (.36, .5), (.06, .5)], "lak", DONKER, 20)
    p.put(q, [(-.4, 0, 1.25)], R=rotx(PI / 2))
    p.box(-.62, -.18, -.62, .62, .74, 1.0, "lak", DONKER, .03)
    r = np.random.default_rng(1)
    for x, y in ((1.3, -.9), (1.3, .1), (2.2, -.5)):
        p.box(x - .40, x + .40, y - .28, y + .28, .92, 1.16, "laknieuw", "#2f7fd0", .02)
        for k in range(9):
            p.put(vis_(Part(), "#c3ccd2", "#eef2f4"), [(x + r.uniform(-.2, .2), y + r.uniform(-.12, .12), 1.18 + r.uniform(0, .05))], R=rotz(r.uniform(0, 6)) @ rotx(PI / 2))
    for x in (-4.5, -1.0, 2.4):
        for s_ in (-1, 1):
            b = np.interp(x, X, B)
            q = Part().lathe([(.16, -.10), (.30, -.10), (.34, 0), (.30, .10), (.16, .10)], "band", "#2a2b2e", 18)
            p.put(q, [(x, s_ * (b + .10), .70)], R=rotx(PI / 2))
    for s_ in (-1, 1):                                                                  # eyes on the bow: every boat here looks where it goes
        p.ball((6.3, s_ * .98, 1.72), .20, "gloss", "#fbfaf5", 16, 10)
        p.ball((6.41, s_ * 1.10, 1.73), .10, "gloss", "#101316", 12, 8)
    return p


# ------------------------------------------------------------ ashore
def korf():
    """A lobster pot: 0.9 x .55 x .45, slats, hoops and net."""
    p = Part()
    p.box(-.45, .45, -.28, .28, 0, .05, "pierhout", "#8d683f", .01)
    for x in (-.42, 0, .42):
        a = np.linspace(0, PI, 11)
        p.pipe(np.column_stack([np.full(11, x), .27 * np.cos(a), .05 + .38 * np.sin(a)]), .02, "pierhout", "#6f5133", 6)
    for a in np.linspace(.25, PI - .25, 7):
        p.cyl((-.45, .28 * math.cos(a), .05 + .39 * math.sin(a)), (.45, .28 * math.cos(a), .05 + .39 * math.sin(a)), .014, "pierhout", "#a97c4c", 5)
    for k in range(9):
        a = np.linspace(.1, PI - .1, 7)
        p.pipe(np.column_stack([-.40 + .1 * k + .03 * np.sin(5 * a), .26 * np.cos(a), .05 + .365 * np.sin(a)]), .006, "touw", "#3f9a8a", 4)
    return p


def kistje():
    """A box of fish on ice, .8 x .56."""
    p = Part()
    p.box(-.40, .40, -.28, .28, 0, .05, "laknieuw", OWNPAINT, .01)
    for a, b, c, d in ((-.40, -.36, -.28, .28), (.36, .40, -.28, .28), (-.36, .36, -.28, -.24), (-.36, .36, .24, .28)):
        p.box(a, b, c, d, .05, .26, "laknieuw", OWNPAINT, .008)
    p.box(-.36, .36, -.24, .24, .05, .17, "gloss", "#dff0f7", .02)
    r = np.random.default_rng(6)
    for k in range(7):
        c = ["#c3ccd2", "#ff9a5c", "#b7c4cc"][k % 3]
        p.put(vis_(Part(), c, "#eef2f4", .95), [(-.24 + .08 * k, r.uniform(-.04, .04), .205 + .012 * (k % 2))], R=rotz(PI / 2 + r.normal() * .14) @ rotx(PI / 2))
    return p


def netrek():
    """A rack where a net dries: 5 m along x, 2.2 high, corks along the rope."""
    p = Part()
    for x in (-2.5, 0, 2.5):
        p.cyl((x, -.45, 0), (x, .06, 2.25), .05, "pierhout", "#8d683f", 8)
        p.cyl((x, .45, 0), (x, -.06, 2.25), .05, "pierhout", "#8d683f", 8)
    p.cyl((-2.8, 0, 2.18), (2.8, 0, 2.18), .05, "pierhout", "#a97c4c", 10)
    n = 26
    for s in (-1, 1):
        for k in range(n):
            t = np.linspace(0, 1, 9)
            x0 = -2.6 + 5.2 * k / (n - 1)
            x = np.clip(x0 + s * 1.5 * t, -2.6, 2.6)
            hang = 1.55 + .30 * np.sin(x * 2.1)
            p.pipe(np.column_stack([x, .10 + .28 * t + .06 * np.sin(x * 5 + 3 * t), 2.2 - hang * t]), .011, "touw", "#3f9a8a", 4)
    for k in range(14):
        x = -2.5 + 5 * k / 13
        p.ball((x, .42, .62 - .30 * math.sin(x * 2.1)), .075, "laknieuw", "#f2711c" if k % 3 else WITH, 9, 6)
    return p


def ring():
    """A post with a life belt, a rope and a hook. Origin on the ground, looks along +x."""
    p = Part()
    p.cyl((0, 0, 0), (0, 0, 2.0), .06, "laknieuw", ROODH, 12)
    p.box(-.02, .05, -.42, .42, .95, 1.80, "laknieuw", WITH, .03)
    a = np.linspace(0, 2 * PI, 33)[:-1]
    for k in range(4):
        t = np.linspace(k * PI / 2 + .02, (k + 1) * PI / 2 - .02, 10)
        p.pipe(np.column_stack([np.full(10, .12), .29 * np.cos(t), 1.38 + .29 * np.sin(t)]), .075, "laknieuw", ROODH if k % 2 else WITH, 12)
    p.pipe(np.column_stack([np.full(32, .12), .40 * np.cos(a), 1.38 + .40 * np.sin(a) + .02 * np.cos(4 * a)]), .012, "touw", TOUW, 5, True)
    p.lathe([(.001, 2.0), (.16, 2.0), (.10, 2.12), (.001, 2.16)], "laknieuw", ROODH, 14)
    return p


def kraam():
    """The fish stall: 4.2 x 2.4, front +x: a counter of ice with fish, a striped awning, a fish that laughs on the roof, a frying pan with chips."""
    p = Part()
    p.box(-1.2, 1.05, -2.1, 2.1, 0, .12, "pierhout", "#8d683f", .02)
    for k in range(14):
        y = -2.1 + .3 * k
        p.box(.86, .92, y + .01, y + .29, .12, .98, "laknieuw", [TEAL, WITH][k % 2], .01)
    p.box(.20, 1.02, -2.12, 2.12, .98, 1.05, "pierhout", "#d9b27c", .02)
    V = np.array([(.24, 1.04), (.98, 1.04), (.98, 1.10), (.24, 1.34)])
    p.put(Part().prism(V[::-1], -1.95, .35, "gloss", "#dff0f7"), R=rotx(PI / 2) @ np.diag([1, 1, 1.0]))
    r = np.random.default_rng(12)
    for k in range(18):
        y, x = -.28 + .25 * (k % 9), .42 + .30 * (k // 9)
        z = 1.34 - (x - .24) * .33
        p.put(vis_(Part(), ["#c3ccd2", "#ff9a5c", "#e86a6a", "#8fb3c4"][k % 4], "#f7f3ea", 1.0), [(x, y, z + .03)], R=roty(.33) @ rotz(r.normal() * .1) @ rotx(PI / 2))
    for y in (-1.6, -1.0):                                                              # pans with chips, paper cones
        p.box(.36, .84, y - .24, y + .24, 1.05, 1.16, "steel", "#c9ced2", .02)
        for k in range(26):
            a, b = r.uniform(-.17, .17), r.uniform(-.17, .17)
            p.put(Part().box(-.055, .055, -.010, .010, -.010, .010, "laknieuw", "#f7c64f", 0), [(.60 + a, y + b, 1.17 + r.uniform(0, .04))], R=rotz(r.uniform(0, 3)) @ roty(r.normal() * .4))
    for s in (-1, 1):
        for x in (-1.12, .95):
            p.cyl((x, s * 2.02, .12), (x, s * 2.02, 2.7 if x < 0 else 2.45), .045, "laknieuw", WITH, 10)
    p.box(-1.18, -1.10, -2.05, 2.05, .12, 2.6, "laknieuw", CREME, .01)
    n = 12
    for k in range(n):                                                                  # awning
        y0, y1 = -2.25 + 4.5 * k / n, -2.25 + 4.5 * (k + 1) / n
        x = np.linspace(-1.25, 1.55, 7)
        z = 2.95 - .55 * ((x + 1.25) / 2.8) ** 1.4
        g = np.array([np.column_stack([x, np.full(7, y), z + .0]) for y in (y0, (y0 + y1) / 2, y1)])
        c = [ROODH, WITH][k % 2]
        p.sheet(g, "fabric", c, None, True, flip=True)
        p.sheet(g - [0, 0, .02], "fabric", c, None, True)
        a = np.linspace(0, PI, 7)
        o = np.column_stack([np.linspace(0, 1, 7) * (y1 - y0), -.18 - .10 * np.sin(a)])
        ov = np.vstack([[(0, 0), ], o, [((y1 - y0), 0)]])
        opvlak(p, ov, (1.551, y1, 2.40), (0, -1, 0), (0, 0, 1), "fabric", c, 0)
        opvlak(p, ov, (1.549, y0, 2.40), (0, 1, 0), (0, 0, 1), "fabric", c, 0)
    p.put(vis_(Part(), "#ffb01e", "#fff0c9", 5.2), [(-.2, 0, 3.55)], R=rotz(PI / 2))
    p.cyl((-.2, 0, 2.8), (-.2, 0, 3.3), .05, "laknieuw", WITH, 8)
    b = Part().box(-.03, .03, -.95, .95, -.17, .17, "laknieuw", TEAL, .02)
    write_on(b, "VIS & FRIET", (.032, 0, -.09), (0, -1, 0), (0, 0, 1), .235, .015, "laknieuw", WITH)
    p.put(b, [(.96, 0, .54)])
    return p


def loods():
    """The boat house: 29 x 20, open towards the pier (+x) over 14 m; planks in red, white frames, a roof of slates with a skylight, a loft beam with a pulley.
    Origin in the middle on the ground. Walls .3 thick at x -14.5..14.5 and y -10..10, 6.2 high, ridge along x at 11."""
    p = Part()
    X, Y, H, Z = 14.5, 10.0, 6.2, 11.0
    rood = ["#b8402f", "#c04a37", "#ad3a2b", "#bd4433"]
    dak = lambda y: Z - (Z - H) * abs(y) / Y
    n = 60
    for s in (-1, 1):                                                                   # long walls with windows
        for k in range(n):
            x0, x1 = -X + 2 * X * k / n, -X + 2 * X * (k + 1) / n
            m = (x0 + x1) / 2
            hole = any(abs(m - w) < 1.0 for w in (-9.5, -3.2, 3.2, 9.5))
            for z0, z1 in ((.35, 1.7), (3.7, H)) if hole else ((.35, H),):
                p.box(x0 - .002, x1 + .002, s * Y - .10, s * Y + .10, z0, z1, "pierhout", rood[int(R0.integers(4))], .01)
        for w in (-9.5, -3.2, 3.2, 9.5):
            p.box(w - .97, w + .97, s * Y - .03, s * Y + .03, 1.7, 3.7, "raam", "#ffffff", 0)
            for a, b, c, d in ((w - 1.12, w + 1.12, 1.55, 1.72), (w - 1.12, w + 1.12, 3.68, 3.86), (w - 1.12, w - .95, 1.6, 3.8), (w + .95, w + 1.12, 1.6, 3.8), (w - .04, w + .04, 1.7, 3.7), (w - .97, w + .97, 2.66, 2.74)):
                p.box(a, b, s * Y - .15, s * Y + .15, c, d, "laknieuw", WITH, .01)
            p.box(w - 1.0, w + 1.0, s * (Y + .30) - .16, s * (Y + .30) + .16, 1.28, 1.52, "pierhout", "#8d683f", .02)
            for k in range(9):
                p.ball((w - .85 + .21 * k, s * (Y + .30), 1.60 + .05 * (k % 2)), .13, "leaf" if k % 2 else "laknieuw", "#5b9a3c" if k % 2 else ["#e5322d", "#ffc21e", "#f4f3ee"][k % 3], 9, 6)
        p.box(-X - .05, X + .05, s * Y - .20, s * Y + .20, 0, .38, "stone", "#8d8a83", .03)
    m = 44
    for x, s, gate in ((-X, -1, None), (X, 1, 7.0)):                                      # the ends
        for k in range(m):
            y0, y1 = -Y + 2 * Y * k / m, -Y + 2 * Y * (k + 1) / m
            t = dak((y0 + y1) / 2)
            z0 = .35 if gate is None or abs(y0 + y1) / 2 > gate else 5.4
            p.box(x - .10, x + .10, y0 - .002, y1 + .002, z0, t + .02, "pierhout", rood[int(R0.integers(4))], .01)
        for q in (-1, 1):
            p.box(x - .16, x + .16, q * Y - .16, q * Y + .16, 0, H + .05, "laknieuw", WITH, .02)
            a, b = np.array([x, q * (Y + .55), H - .20]), np.array([x, 0, Z + .10])
            p.cyls([a + (s * .14, 0, 0)], [b + (s * .14, 0, 0)], .13, "laknieuw", WITH, 6)
        if gate is None:
            p.box(x - .2, x + .2, -Y, Y, 0, .38, "stone", "#8d8a83", .03)
    for q in (-1, 1):                                                                   # the great doors slid open along the front
        p.box(X + .14, X + .24, q * 8.6 - 1.55, q * 8.6 + 1.55, .1, 5.3, "pierhout", "#d9d4c6", .02)
        for a, b in (((q * 8.6 - 1.45, .25), (q * 8.6 + 1.45, 5.15)), ((q * 8.6 - 1.45, 5.15), (q * 8.6 + 1.45, .25))):
            p.cyl((X + .27, a[0], a[1]), (X + .27, b[0], b[1]), .07, "laknieuw", ROODH, 6)
        p.box(X - .16, X + .16, q * 7.0 - .14, q * 7.0 + .14, 0, 5.5, "laknieuw", WITH, .02)
    p.box(X - .18, X + .30, -10.0, 10.0, 5.34, 5.56, "laknieuw", WITH, .02)
    # roof of two skins with an overhang, laths, and a strip of glass on the north side
    for q in (-1, 1):
        u = np.array([0, q * (Y + .7), dak(Y + .7) - Z])
        L = np.linalg.norm(u)
        u = u / L
        nrm = np.array([0, q * (Z - H), Y]) / math.hypot(Y, Z - H)
        for k in range(17):
            for j in range(26):
                x0 = -X - .7 + (2 * X + 1.4) * j / 26
                s0, s1 = L * k / 17, L * (k + 1) / 17 + .10
                a = np.array([0, 0, Z + .16]) + u * s0 + nrm * .06
                b = np.array([0, 0, Z + .16]) + u * s1 + nrm * .10
                g = np.array([[(x0 + .02, a[1], a[2]), (x0 + 1.14, a[1], a[2])], [(x0 + .02, b[1], b[2]), (x0 + 1.14, b[1], b[2])]])
                sh = .86 + .22 * R0.random()
                p.sheet(g, "stone", rgb("#5d6a72") * np.array([sh, sh, sh, 1]), None, False, False, False, q > 0, False)
        under = np.array([[(-X - .7, 0, Z + .10), (X + .7, 0, Z + .10)], [(-X - .7, q * (Y + .7), dak(Y + .7) + .08), (X + .7, q * (Y + .7), dak(Y + .7) + .08)]])
        p.sheet(under, "pierhout", "#a97c4c", None, False, False, False, q < 0, True)
        p.sheet(under + np.array([0, 0, .03]), "stone", "#4d585f", None, False, False, False, q > 0, True)      # and closed above: no sun and no rain through the slates
        for x in np.linspace(-X + .4, X - .4, 8):                                        # rafters, tie beams
            p.cyl((x, q * Y, H), (x, 0, Z), .12, "pierhout", "#7d5c3a", 8)
            if q > 0:
                p.box(x - .12, x + .12, -Y, Y, H - .30, H, "pierhout", "#7d5c3a", .02)
                p.cyl((x, 0, H), (x, 0, Z), .10, "pierhout", "#7d5c3a", 8)
    p.cyl((-X - .75, 0, Z + .22), (X + .75, 0, Z + .22), .14, "stone", "#4d585f", 10)
    # over the gate: a board with an anchor and a boat
    b = Part().box(-.08, .08, -4.4, 4.4, -.62, .62, "laknieuw", TEAL, .06)
    write_on(b, "DE BOTENLOODS", (.085, 0, -.36), (0, -1, 0), (0, 0, 1), .92, .05, "laknieuw", WITH)
    p.put(b, [(X + .22, 0, 6.45)])
    p.box(X - .2, X + 1.7, -.10, .10, 9.2, 9.42, "pierhout", "#7d5c3a", .02)
    p.pipe([(X + 1.55, 0, 9.2), (X + 1.55, 0, 7.9)], .025, "touw", TOUW, 6)
    p.lathe([(.14, 0), (.24, .10), (.14, .20)], "goud", "#d9a441", 16, (X + 1.55, 0, 7.7))
    # floor
    p.box(-X, X + .2, -Y, Y, .0, .05, "pierhout", "#9d7347", 0)
    # benches with tools, tins of paint, planks against the wall, lamps under the beams
    for y in (-Y + .75, Y - .75):
        p.box(-9, 2, y - .45, y + .45, .82, .92, "pierhout", "#c29a68", .02)
        for x in (-8.7, -5, -1.4, 1.7):
            p.box(x - .07, x + .07, y - .38, y + .38, 0, .82, "pierhout", "#7d5c3a", .01)
        for k in range(9):
            c = ["#e5322d", "#ffc21e", "#2f9bff", "#49b83f", "#f4f3ee"][k % 5]
            p.lathe([(.001, 0), (.11, 0), (.11, .22), (.095, .23), (.095, .19), (.001, .19)], "laknieuw", c, 14, (-8.2 + 1.05 * k, y + .12 * (-1) ** k, .92))
    for x in (-8, -2, 4, 10):
        p.cyl((x, 0, H - .3), (x, 0, H - 1.0), .015, "rubber", INK, 5)
        p.lathe([(.05, H - .98), (.34, H - 1.22), (.35, H - 1.26), (.20, H - 1.24)], "laknieuw", TEAL, 20, (x, 0, 0))
        p.lathe([(.001, H - 1.40), (.10, H - 1.36), (.13, H - 1.26), (.10, H - 1.2)], "bordlicht", "#ffe2b0", 14, (x, 0, 0))
    for k in range(9):
        a = R0.normal() * .05
        p.put(Part().box(-.12, .12, -.02, .02, 0, 4.6, "pierhout", HOUT[k % 5], .005), [(-X + .55, -8.6 + .32 * k, .05)], R=roty(.10 + a * .3))
    return p


def werfboot():
    """The boat that is being built in there: keel, ribs, half of its planks on, a dragon's head that is already laughing. Nose +x, keel 1.0 above the floor on a cradle."""
    p = Part()
    n = 17
    xs = np.linspace(-6.2, 5.6, n)
    prof = lambda x: 2.05 * max(.02, 1 - (abs(x + .3) / 6.6) ** 2.6)
    hoog = lambda x: 2.6 + .9 * (abs(x) / 6) ** 3
    diep = lambda x: 1.0 + 1.5 * max(0, abs(x) - 3.6) ** 2 / 9
    pt = lambda x, u, s: np.array([x, s * prof(x) * math.sin(u * PI / 2) ** .8, diep(x) + (hoog(x) - diep(x)) * (1 - math.cos(u * PI / 2)) ** .9])
    kiel = [(x, 0, diep(x) - .08) for x in np.linspace(-6.6, 6.0, 25)]
    p.sweep(np.array(kiel), rect(-.09, .09, -.14, .14), "pierhout", "#7d5c3a")
    p.pipe(bezier([(5.8, 0, 2.2), (6.7, 0, 3.0), (6.6, 0, 4.2), (6.2, 0, 4.9)], 14), .17, "pierhout", "#8d683f", 12)
    for x in xs:
        for s in (-1, 1):
            p.pipe(np.array([pt(x, u, s) for u in np.linspace(0, 1, 9)]), .055, "pierhout", "#c29a68", 7)
    for j in range(11):                                                                 # planks: the port side is closed, the other only below
        for s in (-1, 1):
            u0, u1 = j / 11, (j + 1.12) / 11
            if s > 0 and j > 4:
                continue
            a, b = -6.2, 5.6
            if s < 0 and j > 8:
                b = 1.5 - (j - 8) * 1.4
            q = np.linspace(a, b, 27)
            g = np.array([[pt(x, min(1, u), s) * (1, 1.035 + .012 * (u == u1), 1) for x in q] for u in (u0, u1)])
            p.sheet(g, "pierhout", HOUT[(j * 2 + (s > 0)) % 5], None, True, False, False, s > 0, True)
    for x in (-3.6, -1.2, 1.2, 3.4):
        w = prof(x) * .93
        p.box(x - .16, x + .16, -w, w, 2.15, 2.22, "pierhout", "#d9b27c", .01)
    # the head
    h = Part()
    h.lathe([(.001, -.40), (.22, -.36), (.34, -.12), (.33, .12), (.22, .32), (.001, .38)], "pierhout", "#a97c4c", 20)
    h.put(Part().lathe([(.20, 0), (.24, .20), (.21, .46), (.12, .58), (.001, .60)], "pierhout", "#a97c4c", 18), [(.10, 0, -.06)], R=roty(PI / 2 + .10))
    for s in (-1, 1):
        h.ball((.24, s * .23, .20), .11, "gloss", "#fbfaf5", 14, 9)
        h.ball((.32, s * .27, .21), .055, "gloss", "#101316", 10, 7)
        h.ball((.66, s * .09, .02), .035, "laknieuw", INK, 8, 5)
        h.pipe(bezier([(-.10, s * .14, .28), (-.30, s * .20, .50), (-.34, s * .30, .72), (-.20, s * .30, .86)], 9), .05, "pierhout", CREME, 8)
    a = np.linspace(-1, 1, 11)
    h.pipe(np.column_stack([.64 - .22 * a * a, .22 * a, -.16 + .07 * a * a]), .018, "laknieuw", "#5b1710", 6)
    p.put(h, [(6.25, 0, 5.1)])
    # cradle, trestles, wood shavings
    for x in (-4, -.4, 3.2):
        p.box(x - .14, x + .14, -1.9, 1.9, .05, .30, "pierhout", "#7d5c3a", .02)
        p.box(x - .16, x + .16, -.22, .22, .30, diep(x) - .2, "pierhout", "#7d5c3a", .02)
        for s in (-1, 1):
            p.cyl((x, s * 1.75, .3), pt(x, .52, s) * (1, 1.05, 1), .08, "pierhout", "#8d683f", 8)
    r = np.random.default_rng(9)
    for k in range(60):
        x, y = r.uniform(-6, 6), r.uniform(-3.4, 3.4)
        t = np.linspace(0, 2 * PI * r.uniform(.8, 1.6), 9)
        w = r.uniform(.02, .045)
        p.pipe(np.column_stack([x + .012 * t, y + w * np.cos(t), .055 + w + w * np.sin(t)]), .008, "pierhout", "#e3c08c", 4)
    return p


def loopplank():
    """The plank from the edge of the pier (0,0,0) down to a cutter: 3.7 along +x, 2.3 down; cleats across, a rope to hold on one side."""
    p = Part()
    L, D = 3.7, -2.3
    at = lambda t, y, z=0: (L * t, y, D * t + z)
    for k, y in enumerate((-.32, 0, .32)):
        p.sweep(np.array([at(-.03, y, .03), at(1, y, .03)]), rect(-.155, .155, -.03, .03), "pierhout", HOUT[k + 1])
    for k in range(10):
        t = (k + .7) / 10.4
        p.sweep(np.array([at(t, -.47, .08), at(t, .47, .08)]), rect(-.035, .035, -.025, .025), "pierhout", "#7d5c3a")
    for t in (.03, .5, .97):
        p.cyl(at(t, .50, 0), at(t, .50, .95), .032, "pierhout", "#8d683f", 10)
        p.ball(at(t, .50, .97), .05, "laknieuw", WITH, 10, 7)
    for a in (.03, .5):
        t = np.linspace(a, a + (.47), 9)
        u = (t - a) / .47
        p.pipe(np.array([at(v, .50, .88 - .36 * w * (1 - w)) for v, w in zip(t, u)]), .02, "touw", TOUW, 7)
    return p


bouw = lambda: dict(PierVak=pier, PierTouw=touwwerk, PierLamp=lamp, VangstMast=mast, VangstArm=arm, VangstLier=lier, VangstSlinger=slinger, VangstTouw=touw, VangstNet=net, VangstNetOpen=lambda: net(True),
                    VangstLaars=laars, VangstKrab=krab, VangstKist=kist, VangstDeksel=deksel, VangstFiets=fiets, VangstVis=vis, OctoKop=octokop, OctoOog=octooog, OctoStuk=octostuk, Kotter=kotter,
                    Kreeftkorf=korf, Viskist=kistje, NettenRek=netrek, Reddingspaal=ring, Viskraam=kraam, Botenloods=loods, Werfboot=werfboot, Loopplank=loopplank)
loose("PierLamp", "Loopplank", "VangstNet", "VangstNetOpen", "VangstLaars", "VangstDeksel", "VangstLier", "Kotter", "Viskraam", "Botenloods", "Werfboot", "OctoStuk", "VangstVis", "VangstFiets", "VangstKist", "VangstMast", "Viskist", "VangstKrab")


def foto(obs, out, put):
    from mathutils import Matrix
    has = lambda n: n in obs
    if has("PierVak"):
        for k in range(8):
            put("PierVak", 0, k * 6 - 42)
            put("PierTouw", -4.6, k * 6 - 42)
            if k % 2:
                put("PierLamp", 4.5, k * 6 - 40, 0, PI)
    if has("VangstMast"):
        put("VangstMast", -3.1, 3.2)
        put("VangstArm", -3.1, 3.2, 4.3, 1.0)
        tip = (-3.1 + 7.4 * math.cos(1.0), 3.2 + 7.4 * math.sin(1.0), 5.2)
        put("VangstNet", tip[0], tip[1], 3.6)
        ob = put("VangstTouw", *tip)
        ob.matrix_world = ob.matrix_world @ Matrix.Diagonal((1, 1, 1.6, 1))
        for x in (-1.6, 1.8):
            put("VangstLier", x, 4.4)
            put("VangstSlinger", x, 4.0, .92)
    if has("VangstLaars"):
        put("VangstLaars", 1.0, -1.0, 0, .6)
        put("VangstKrab", 3.0, 1.4, 0, -1.2)
        put("VangstKist", -1.0, -2.6, 0, -1.0)
        ob = put("VangstDeksel", -1.0 - .40 * math.cos(-1.0), -2.6 - .40 * math.sin(-1.0), .62, -1.0)
        ob.matrix_world = ob.matrix_world @ Matrix.Rotation(-1.5, 4, "Y")
        put("VangstFiets", 2.6, -3.0, 0, -.6)
        for k in range(9):
            put("VangstVis", -2.2 + .3 * (k % 3), .2 + .25 * (k // 3), .10, k)
    if has("OctoKop"):
        ox, oy = 4.0, 13.5
        put("OctoKop", ox, oy, -2.0, -PI / 2 - .2)
        a0 = -PI / 2 - .2
        for s in (-1, 1):
            c = np.array([1.12, s * .62, 1.55])
            put("OctoOog", ox + c[0] * math.cos(a0) - c[1] * math.sin(a0), oy + c[0] * math.sin(a0) + c[1] * math.cos(a0), -2.0 + c[2], a0)
        for t in range(4):
            q = np.array([ox + (-1.5 + t) * 1.5, oy - 1.4, -2.6])
            pitch, yaw, size = 1.35, a0 + (-1.5 + t) * .35, 1.0
            for k in range(13):
                ob = put("OctoStuk", *q)
                ob.matrix_world = Matrix.Translation((q[0], -q[1], q[2])) @ Matrix.Rotation(-yaw, 4, "Z") @ Matrix.Rotation(-pitch, 4, "Y") @ Matrix.Diagonal((size, size, size, 1))
                d = np.array([math.cos(yaw) * math.cos(pitch), math.sin(yaw) * math.cos(pitch), math.sin(pitch)]) * .5 * size
                q = q + d
                pitch -= .16 + .02 * k + (.10 if t == 1 else 0)
                yaw += .05 * math.sin(k + t)
                size *= .90
    if has("Kotter"):
        put("Kotter", 11.5, -12, -3.1, PI / 2)
        put("Kotter", -11.0, -4, -3.1, PI / 2 + .05)
    if has("Kreeftkorf"):
        for k in range(7):
            put("Kreeftkorf", 3.9 - .05 * (k % 2), -13 + (k % 4) * .62, .46 * (k // 4), PI / 2 * 0)
        for k in range(4):
            put("Viskist", 3.6, -18 + .7 * k, 0, .1 * k)
        put("NettenRek", -2.6, -20, 0, PI / 2)
        put("Reddingspaal", 4.4, -9.5, 0, PI)
        put("Viskraam", -3.2, -30, 0, 0)
    if has("Botenloods"):
        put("Botenloods", -35, -32)
        put("Werfboot", -36, -32)
    stage(-3.4)
    ev = lambda: setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    ev()
    beeld(out / "v1.png", (1.5, -8.5, 2.6), (1.2, 8, 1.4), 26)
    beeld(out / "v2.png", (6.5, -4.5, 2.2), (0, 1.0, .5), 30)
    beeld(out / "v3.png", (1, -27, 3.4), (0, 0, 1.0), 24)
    beeld(out / "v4.png", (0, -18, 5), (11.5, -12, -.6), 26)
    beeld(out / "v5.png", (-9, -26, 2.4), (-35, -32, 4.6), 24)
    beeld(out / "v6.png", (-23, -29, 2.2), (-37, -32.4, 2.4), 24)
    beeld(out / "v7.png", (3.2, -31.5, 1.7), (-3.2, -30, 1.4), 30)
    beeld(out / "v8.png", (1.0, 1.0, 2.4), (4.0, 13.5, -.4), 28)


if __name__ == "__main__":
    go(bouw(), foto)
