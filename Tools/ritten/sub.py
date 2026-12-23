"""The submarine: a round yellow boat with a nose of glass, two seats, a tower with a periscope and a propeller in a ring.
Used by build.py. Game axes, metres; z=0 is the water when it floats. The hull takes the paint of the garage (IslandPerks.inl)."""
import math
from maker import *
from hall import on_wall, star_outline, NAVY_, YEL, RED_, STEEL_

ZC = .35                                                            # the middle line of the boat
AHEAD = along((0, 0, 0), (1, 0, 0))
CREAM, INK, SEA = "#fff6e2", "#1b2027", "#2fa7d6"
RAIL = .95                                                          # where the glass begins
SKIN = [(.10, -3.02), (.30, -2.86), (.50, -2.58), (.68, -2.24), (.84, -1.82), (.97, -1.36), (1.06, -.88), (1.12, -.36), (1.145, .16), (1.13, .58), (1.10, RAIL)]


def turned(p, prof, mat, col, seg=48, x=0., y=0., z=ZC, **more):
    """A lathe lying down: (radius, how far ahead)."""
    q = Part(); q.lathe(prof, mat, col, seg, **more)
    p.put(q, ((x, y, z),), R=AHEAD)


def at(x):
    """The radius of the hull at x."""
    xs, rs = [b for a, b in SKIN], [a for a, b in SKIN]
    return float(np.interp(x, xs, rs))


def hoop(p, x, r, thick, mat, col, y=0., z=ZC, seg=48):
    a = np.linspace(0, 2 * PI, seg + 1)[:-1]
    p.pipe([(x, y + r * math.cos(t), z + r * math.sin(t)) for t in a], thick, mat, col, 10, loop=True)


def finer(prof, n=5):
    """The same curve with more points: Catmull and Rom."""
    P = np.array([prof[0]] + list(prof) + [prof[-1]], float)
    out = []
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        for k in range(n):
            t = k / n
            out.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return [tuple(v) for v in out] + [tuple(prof[-1])]


def hull(parts):
    p = parts["SubHull"]
    turned(p, finer(SKIN), "gloss", YEL, 64)
    # The tower, a little flattened, leaning into the stream.
    p.lathe([(.60, 0), (.565, .30), (.55, .62), (.52, .72), (.45, .78)], "gloss", YEL, 40, (-.72, 0, 1.28), squash=.74)
    for s in (-1, 1):                                               # the housings of the side thrusters
        turned(p, [(.02, -.44), (.10, -.38), (.155, -.18), (.17, .10), (.14, .30), (.06, .40), (.01, .42)], "gloss", YEL, 24, -1.25, s * 1.42, .12)


def fin(p, root, tip, sweep, chord, turn, col):
    """A fin that stands out of the tail, turned about the middle line."""
    o = [(-chord, root), (0, root), (-sweep, tip), (-sweep - chord * .62, tip)]
    q = Part(); q.prism(np.array(o), -.035, .035, "gloss", col)
    c, s = math.cos(turn), math.sin(turn)
    p.put(q, ((-2.05, 0, ZC),), R=np.stack([np.array([1., 0, 0]), np.array([0, c, s]), np.array([0, -s, c])], 1))


def trim(parts):
    p = parts["SubTrim"]
    # ---- Outside. The collar of the glass, with its bolts.
    turned(p, [(1.00, .86), (1.20, .86), (1.235, .90), (1.235, 1.00), (1.20, 1.04), (1.00, 1.04), (1.00, .86)], "steel", STEEL_, 64)
    for k in range(20):
        a = 2 * PI * (k + .5) / 20
        p.cyl((1.03, 1.118 * math.cos(a), ZC + 1.118 * math.sin(a)), (1.068, 1.118 * math.cos(a), ZC + 1.118 * math.sin(a)), .028, "steel", "#f2f4f6", 8)
    for x, w, col in ((-1.62, .10, NAVY_), (-1.80, .035, "#ffffff")):
        turned(p, [(at(x - w) + .002, x - w - .004), (at(x - w) + .018, x - w), (at(x) + .018, x), (at(x) + .002, x + .004)], "gloss", col, 64)
    # Fins and the ring round the propeller.
    for k in range(4): fin(p, .52, 1.14, .52, .72, PI / 4 + k * PI / 2, RED_)
    turned(p, [(.72, -3.36), (.80, -3.34), (.84, -3.20), (.82, -2.94), (.76, -2.86), (.73, -2.92), (.72, -3.36)], "gloss", RED_, 48)
    turned(p, [(.735, -3.37), (.785, -3.37), (.785, -3.35), (.735, -3.35), (.735, -3.37)], "gloss", "#ffffff", 48)
    # Side thrusters: a ring, a strut and a little screw.
    for s in (-1, 1):
        y = s * 1.42
        turned(p, [(.27, -.66), (.315, -.64), (.335, -.52), (.32, -.38), (.28, -.36), (.27, -.42), (.27, -.66)], "gloss", RED_, 32, -1.25, y, .12)
        for k in range(3):
            a = 2 * PI * k / 3 + .4
            p.pipe([(-1.66, y + .07 * math.cos(a), .12 + .07 * math.sin(a)), (-1.72, y + .27 * math.cos(a), .12 + .27 * math.sin(a))], .02, "steel", STEEL_, 6)
        for k in range(4):
            a = 2 * PI * k / 4
            c, d = math.cos(a), math.sin(a)
            q = Part(); q.box(-.012, .012, -.05, .05, .02, .245, "steel", "#e6b23a", .01)
            t = .6
            R = np.stack([np.array([math.cos(t), -math.sin(t) * d, math.sin(t) * c]), np.array([math.sin(t), math.cos(t) * d, -math.cos(t) * c]), np.array([0, c, d])], 1)
            p.put(q, ((-1.78, y, .12),), R=R)
        turned(p, [(.01, -.60), (.045, -.56), (.055, -.44), (.02, -.40)], "steel", STEEL_, 14, -1.25, y, .12)
        p.box(-1.42, -1.05, *sorted((s * .92, s * 1.32)), .08, .17, "gloss", RED_, .03)
        # Two round windows and the star of the town on each flank.
        r = (1, 0, 0) if s > 0 else (-1, 0, 0)
        for x in (-1.18, -.48):
            w = at(x) - .07
            p.cyl((x, s * w, ZC + .22), (x, s * (w + .10), ZC + .22), .20, "steel", STEEL_, 28)
            p.cyl((x, s * (w + .09), ZC + .22), (x, s * (w + .112), ZC + .22), .150, "strip", "#8a6630", 24)
        w = at(.28) - .06
        p.cyl((.28, s * w, ZC + .06), (.28, s * (w + .075), ZC + .06), .34, "gloss", NAVY_, 40)
        on_wall(p, star_outline(0, 0, .27, PI / 2), (.28, s * (w + .075), ZC + .06), r, (0, 0, 1), .018, "gloss", "#ffd21f")
        # Skids, bent up in front like a sledge.
        path = [(-1.75, s * .78, -.86), (-1.6, s * .80, -1.00), (-1.2, s * .80, -1.05), (.9, s * .80, -1.05), (1.35, s * .78, -.98), (1.66, s * .72, -.76)]
        p.pipe(path, .065, "gloss", RED_, 12)
        for x in (-1.15, .55): p.cyl((x, s * .80, -1.04), (x, s * .58, ZC - math.sqrt(max(.01, at(x) ** 2 - .58 ** 2)) + .02), .045, "steel", STEEL_, 10)
        # An arm with a claw, folded under the window.
        arm = [(1.02, s * .72, -.46), (1.35, s * .92, -.70), (1.86, s * .62, -.80)]
        p.pipe(arm, .045, "steel", STEEL_, 10)
        for q_ in arm[:2]: p.ball(q_, .078, "gloss", RED_, 16, 10)
        for t in (-1, 1): p.pipe([(1.84, s * .62, -.80), (1.98, s * .62 + t * .10, -.80), (2.10, s * .62 + t * .09, -.80), (2.17, s * .62 + t * .02, -.80)], .026, "gloss", RED_, 8)
    # Three lamps on the forehead.
    for k, a in enumerate((-.62, 0., .62)):
        y, z = 1.27 * math.sin(a), ZC + 1.27 * math.cos(a)
        turned(p, [(.02, -.16), (.09, -.14), (.125, -.02), (.135, .10), (.12, .12), (.105, .10)], "steel", STEEL_, 24, 1.0, y, z + .04)
        turned(p, [(.112, .085), (.09, .105), (.01, .112)], "strip", "#fff4d0", 24, 1.0, y, z + .04)
    # On the tower: a hatch with a wheel, the periscope and a rail.
    p.lathe([(.47, 0), (.485, .03), (.485, .075), (.44, .10), (.30, .135), (.01, .145)], "gloss", RED_, 36, (-.72, 0, 2.03), squash=.74)
    q = Part(); q.pipe([(.15 * math.cos(t), .15 * math.sin(t), 0) for t in np.linspace(0, 2 * PI, 25)[:-1]], .017, "steel", STEEL_, 8, loop=True)
    for k in range(3): q.cyl((0, 0, 0), (.15 * math.cos(k * 2.094), .15 * math.sin(k * 2.094), 0), .012, "steel", STEEL_, 6)
    p.put(q, ((-.72, 0, 2.225),)); p.cyl((-.72, 0, 2.15), (-.72, 0, 2.235), .03, "steel", STEEL_, 10)
    p.pipe([(-1.03, 0, 1.95), (-1.03, 0, 2.70), (-1.00, 0, 2.79), (-.92, 0, 2.82), (-.80, 0, 2.82)], .058, "steel", STEEL_, 14)
    turned(p, [(.058, -.02), (.085, .0), (.085, .10), (.07, .11)], "steel", STEEL_, 18, -.80, 0, 2.82); turned(p, [(.075, .10), (.01, .115)], "gloss", SEA, 18, -.80, 0, 2.82)
    p.pipe([(-.36, .26, 2.0), (-.36, .26, 2.22), (-.72, .37, 2.26), (-1.05, .24, 2.22), (-1.05, .24, 1.98)], .016, "steel", STEEL_, 8)
    p.pipe([(-.36, -.26, 2.0), (-.36, -.26, 2.22), (-.72, -.37, 2.26), (-1.05, -.24, 2.22), (-1.05, -.24, 1.98)], .016, "steel", STEEL_, 8)
    # ---- Inside, behind the glass: a cream room, a wooden floor, two red seats, a desk full of dials.
    prof = [(a - .045, b) for a, b in finer(SKIN) if b > -.62]
    q = Part(); q.lathe(prof, "gloss", CREAM, 48)
    room = Part()
    for mat, l in q.mats.items():
        for P, T, N, U, C in l: room.add(mat, P, np.asarray(T)[:, ::-1], None if N is None else -np.asarray(N)[:, ::-1], None if U is None else np.asarray(U)[:, ::-1], C if np.asarray(C).ndim < 3 else np.asarray(C)[:, ::-1])
    p.put(room, ((0, 0, ZC),), R=AHEAD)
    turned(p, [(1.05, -.60), (.01, -.60)], "gloss", "#dfeef2", 48)                      # the wall behind the seats
    ZF = ZC - .74
    half = lambda x: math.sqrt(max(.02, (at(x) - .05) ** 2 - .74 ** 2))
    p.prism(np.array([(-.60, -half(-.6)), (RAIL, -half(RAIL)), (1.36, -.52), (1.50, 0), (1.36, .52), (RAIL, half(RAIL)), (-.60, half(-.6))]), ZF - .04, ZF, "teak", "#d9a55f")
    p.cyl((-.585, 0, ZC + .02), (-.545, 0, ZC + .02), .46, "steel", STEEL_, 36); p.cyl((-.55, 0, ZC + .02), (-.53, 0, ZC + .02), .38, "gloss", "#4fb7dc", 36)
    for s in (-1, 1):
        y = s * .40
        p.cyl((.22, y, ZF), (.22, y, ZF + .30), .06, "steel", STEEL_, 14)
        p.box(-.03, .48, y - .24, y + .24, ZF + .29, ZF + .41, "gloss", RED_, .05)
        q = Part(); q.box(-.055, .055, -.24, .24, 0, .62, "gloss", RED_, .05); p.put(q, ((-.03, y, ZF + .36),), R=roty(-.16))
        p.box(-.02, .47, y - .06, y + .06, ZF + .405, ZF + .418, "gloss", "#ffffff", .01)
    p.box(.98, 1.34, -.50, .50, ZF, ZF + .40, "gloss", "#2f6f9f", .06)
    q = Part(); q.box(-.20, .20, -.56, .56, -.03, .03, "gloss", CREAM, .025)
    for k, (x, y, r, col) in enumerate(((.02, -.40, .075, "#35c46a"), (.02, -.21, .06, "#ffd21f"), (.04, 0., .10, "#39b6ea"), (.02, .21, .06, "#ff5a4d"), (.02, .40, .075, "#ff8fd0"))):
        q.cyl((x, y, .03), (x, y, .042), r + .014, "steel", STEEL_, 20); q.cyl((x, y, .04), (x, y, .050), r, "strip", col, 20)
    p.put(q, ((1.12, 0, ZF + .47),), R=roty(-.42))
    a = np.linspace(0, 2 * PI, 25)[:-1]                             # the wheel in front of the left seat
    q = Part(); q.pipe([(.15 * math.cos(t), .15 * math.sin(t), 0) for t in a], .020, "rubber", INK, 10, loop=True); q.cyl((0, 0, -.16), (0, 0, .01), .022, "steel", STEEL_, 10)
    for k in range(3): q.cyl((0, 0, 0), (.15 * math.cos(k * 2.094 + .5), .15 * math.sin(k * 2.094 + .5), 0), .013, "steel", STEEL_, 6)
    p.put(q, ((.80, -.40, ZF + .66),), R=roty(-.95))
    for k in range(9):                                              # a string of coloured lamps round the inside of the collar
        t = PI * (k + .5) / 9
        p.ball((.80, .99 * math.cos(t), ZC + .99 * math.sin(t)), .026, "strip", ("#ff5a4d", "#ffd21f", "#39b6ea", "#35c46a")[k % 4], 10, 6)


def dome(parts):
    p = parts["SubDome"]
    prof = [(1.10 * math.cos(t), RAIL + .02 + 1.16 * math.sin(t)) for t in np.linspace(0, PI / 2 - .004, 22)]
    turned(p, prof, "pane", "#ffffff", 64)


def screw(parts):
    """The propeller, about its own hub, looking along x."""
    p = parts["SubProp"]
    turned(p, [(.02, -.26), (.09, -.20), (.12, -.04), (.12, .14)], "steel", "#e6b23a", 20, 0, 0, 0)
    for k in range(5):
        a = 2 * PI * k / 5
        c, d, t = math.cos(a), math.sin(a), .72
        R = np.stack([np.array([math.cos(t), -math.sin(t) * d, math.sin(t) * c]), np.array([math.sin(t), math.cos(t) * d, -math.cos(t) * c]), np.array([0, c, d])], 1)
        q = Part()
        for z0, z1, w in ((.06, .26, .11), (.24, .46, .16), (.44, .60, .14), (.58, .68, .09)): q.box(-.016, .016, -w, w, z0, z1, "steel", "#e6b23a", .012)
        p.put(q, ((0, 0, 0),), R=R)


def make(parts):
    hull(parts); trim(parts); dome(parts); screw(parts)


def shots(obs, out):
    for o in obs.values(): o.location = (0, 6000, 0)
    for n in ("Cube", "Light"):
        if n in bpy.data.objects: bpy.data.objects.remove(bpy.data.objects[n])
    for n in ("SubHull", "SubTrim", "SubDome"): place(obs[n], 0, 0, 0)
    place(obs["SubProp"], -3.10, 0, ZC)
    shoot(out / "duik_a.png", (7.6, -5.6, 2.6), (-.7, 0, .7), 40, (960, 540), 20)
    shoot(out / "duik_b.png", (-8.4, 5.6, 3.6), (-.7, 0, .7), 40, (960, 540), 20)
    shoot(out / "duik_c.png", (4.4, -1.0, 1.1), (0, 0, .35), 46, (960, 540), 20)
