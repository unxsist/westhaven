"""The lighthouse at the harbour mouth: a rock in the shallow water, the red and white tower with a white stair round it, a gallery he
can walk round, a horn and a looking glass there, a pole to slide down, and the keeper's little house with the red roof.
The plan for the game is written here as well: python3 vuur.py makes Source/Eiland/IslandVuur.inl; inside Blender it makes the models.
Metres round the middle of the tower; z is the height above the sea."""
import math
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
PI = math.pi
LOW, HIGH, END = 2.9, 29.9, 565.0                            # the platform, the gallery, where the stair ends (degrees)
ROUND = 860.0                                               # how far he can walk round on the gallery
IN, OUT = 5.3, 7.7
MID = (IN + OUT) / 2
POLE = (850.0, 8.75)
HOUSE = (9.6, 12.4, 7.0, 5.6)                               # x, y, wide, deep


def rise(t):
    return LOW + (HIGH - LOW) * min(1.0, t / END)


def spot(t, r=MID):
    a = math.radians(t)
    return r * math.cos(a), r * math.sin(a)


def radius(z):
    """The tower: wide at the foot, slender under the gallery."""
    k = max(0.0, min(1.0, (z - LOW) / 26.0))
    return 5.05 - .75 * k ** .8


def plan():
    import burcht as B
    B.slabs, B.stairs, B.basins, B.pieces, B.lamps, B.nooks = [], [], [], [], [], []
    s = B.slab
    # the rock, as near to its outline as boxes get, and the deck on it
    for a, b in ((9.4, 4.2), (7.4, 7.4), (4.2, 9.4)):
        s(-a, a, -b, b, -6, LOW)
    s(0, 14.2, -4.6, 9.0, -6, LOW)
    s(3.4, 14.6, 7.0, 17.0, -6, LOW)
    B.stairs.append((18.8, 1.2, 1.75, 14.3, 1.2, LOW, 2.3, .4))
    # the tower, the room of the lamp
    for a, b in ((4.85, 1.9), (4.4, 2.8), (3.6, 3.6), (2.8, 4.4), (1.9, 4.85)):
        s(-a, a, -b, b, LOW, HIGH - .4)
    s(-3.0, 3.0, -3.0, 3.0, HIGH - .4, 36.0)
    n = int(ROUND / 5)
    for i in range(n):
        a, b = i * 5, i * 5 + 5
        B.stairs.append((*spot(a), rise(a), *spot(b), rise(b), 1.16, .30))
    # the end of the gallery, over the stair
    x, y = spot(ROUND + 14, 6.5)
    s(x - .9, x + .9, y - .7, y + .7, HIGH - .3, HIGH + 1.1)
    x, y, w, d = HOUSE
    s(x - w / 2, x + w / 2, y - d / 2, y + d / 2, LOW, LOW + 3.2)
    s(x - w / 2 + .9, x + w / 2 - .9, y - d / 2 + 1.2, y + d / 2 - 1.2, LOW + 3.2, LOW + 5.4)
    s(3.6, 5.2, 14.9, 16.4, LOW, LOW + .8)                    # the little boat upside down
    B.nooks.extend([("vuurpoort", 17.6, 1.2, 1.95, PI, 1.2), ("misthoorn", *spot(664, 6.6), HIGH, math.radians(664 - 720), 1.5), ("telescoop", *spot(760, 6.6), HIGH, math.radians(760 - 720), 1.4)])
    a, r = POLE
    line = [(*spot(a, 8.5), HIGH), (*spot(a, 8.66), HIGH + .02), (*spot(a, r), HIGH - .7), (*spot(a, r), 20), (*spot(a, r), 10), (*spot(a, r), LOW + .1)]
    pieces = [("SM_PlekVToren", 0, 0, 0, 0, 0), ("SM_PlekVRots", 0, 0, 0, 0, 0), ("SM_PlekVHuis", 0, HOUSE[0], HOUSE[1], LOW, 0)]
    B.lamps.extend([(HOUSE[0] - .2, HOUSE[1] - 4.0, LOW + 2.9, 8, 1, .74, .45, 26), (13.2, -3.6, LOW + 2.8, 9, 1, .74, .45, 26), (*spot(20, 5.6), LOW + 3.2, 7, 1, .74, .45, 20)])
    num, out = B.num, ["// Made by Tools/plek/vuur.py. Do not edit: change the plan there and run it again.", "// The lighthouse. Metres round the middle of the tower; z is the height above the sea.",
                       "#pragma once", '#include "IslandInside.h"', "namespace island", "{", "namespace vuur_", "{"]

    def table(kind, name, rows, f):
        out.append("inline constexpr %s %s[]={" % (kind, name))
        row = "    "
        for q in rows:
            q = "{" + f(q) + "},"
            if len(row) + len(q) > 160:
                out.append(row)
                row = "    "
            row += q
        out.extend([row, "};"])
    f = lambda r: ",".join(num(v) for v in r)
    table("Waypoint", "Pole", line, f)
    table("Slab", "Slabs", B.slabs, f)
    table("Stair", "Stairs", B.stairs, f)
    table("Glide", "Glides", [0], lambda r: '"vuurpaal",Pole,%d,9.,false' % len(line))
    table("Piece", "Pieces", pieces, lambda r: '"%s",%s,%s' % (r[0], "true" if r[1] else "false", f(r[2:])))
    table("Lamp", "Lamps", B.lamps, f)
    table("Nook", "Nooks", B.nooks, lambda r: '"%s",%s' % (r[0], f(r[1:])))
    out.append("inline constexpr Winding Windings[]={{0.,0.,%s,%s,{0.,%s,%s,%s},{%s,%s,%s,%s},-2.,-1.}};" % tuple(num(v) for v in (IN, OUT, END, END + 1, ROUND, LOW, HIGH, HIGH, HIGH)))
    out.append("}")
    out.append('inline constexpr Inside VuurInside{"vuurtoren",LightX,LightY,0.,vuur_::Slabs,%d,vuur_::Stairs,%d,nullptr,0,vuur_::Glides,1,vuur_::Pieces,%d,nullptr,0,vuur_::Lamps,%d,vuur_::Nooks,%d,vuur_::Windings,1};'
               % (len(B.slabs), len(B.stairs), len(pieces), len(B.lamps), len(B.nooks)))
    out.append("}")
    (Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandVuur.inl").write_text("\n".join(out) + "\n")
    print("PLAN %d slabs, %d stairs" % (len(B.slabs), len(B.stairs)))


if "bpy" not in sys.modules and __name__ == "__main__":
    plan()
    raise SystemExit

from basis import *
from kasteel import rond, kring, klimop
RED, IVORY, IRON = "#d3261f", "#fbf7ee", "#23262b"
rng = np.random.default_rng(247)


def reling(p, a0, a1, r, lift, n, col=IVORY, high=1.08, rails=(1.08, .72, .36), ends=True):
    """A railing along the stair or the gallery: posts and three rails that follow it."""
    a = np.linspace(a0, a1, n + 1)
    foot = np.array([(*spot(t, r), lift(t)) for t in a])
    p.cyls(foot - [0, 0, .12], foot + [0, 0, high + .04], .034, "paint", col, 8)
    for x in foot[:: max(1, n // 40)]:
        p.ball(x + [0, 0, high + .08], .055, "paint", col, 10, 7)
    m = int(abs(a1 - a0) / 3) + 1
    b = np.linspace(a0, a1, m + 1)
    for k, h in enumerate(rails):
        line = np.array([(*spot(t, r), lift(t) + h) for t in b])
        p.pipe(line, .038 if k == 0 else .022, "paint", RED if k == 0 else col, 8)
    return p


def toren():
    p = Part()
    seg = 72
    # the foot, then the bands
    rond(p, [(5.75, LOW - .4), (5.62, LOW + .5), (5.25, LOW + .75), (5.05, LOW + .8)], "steenblok", "#ffffff", seg, moss=(.4, .1, .05))
    n = 9
    z = np.linspace(LOW + .8, HIGH - .9, n + 1)
    for i in range(n):
        q = np.linspace(z[i], z[i + 1], 4)
        rond(p, [(radius(v), v) for v in q], "paint", RED if i % 2 == 0 else IVORY, seg)
        rond(p, [(radius(z[i]), z[i] - .05), (radius(z[i]) + .05, z[i] - .03), (radius(z[i]) + .05, z[i] + .03), (radius(z[i]), z[i] + .05)], "paint", IVORY, seg)
    # stones that show through the paint here and there
    for i in range(170):
        v, a = rng.uniform(LOW + 1.2, HIGH - 1.5), rng.uniform(0, 2 * PI)
        k = min(n - 1, int((v - z[0]) / (z[1] - z[0])))
        q = Part().box(radius(v) - .08, radius(v) + .028, -.34, .34, -.13, .13, "paint", tone(RED if k % 2 == 0 else IVORY, rng.uniform(.93, 1.03)), .02)
        p.put(q, [(0, 0, v)], a)
    # the gold star, to the shore and to the sea
    for t, v in ((2, 13.5), (182, 19.1)):
        q = Part()
        upright(q, ster(1.75), [], .30, .3, "goud", WHITE)
        upright(q, ster(1.4), [], .42, .14, "goud", WHITE)
        p.put(q, [((radius(v) - .02) * math.cos(math.radians(t)), (radius(v) - .02) * math.sin(math.radians(t)), v)], math.radians(t) + PI / 2)
    # windows, a door
    for t, v in ((25, 8.6), (150, 12.0), (262, 17.0), (330, 20.6), (75, 21.5), (200, 25.0), (290, 26.6)):
        q = Part()
        r = radius(v)
        q.box(r - .2, r + .14, -.62, .62, -.98, .98, "paint", IVORY, .05).box(r - .1, r + .17, -.44, .44, -.8, .8, "glowpaint", rgb("#ffd890", .72), .02)
        q.boxes([[r, r + .20, -.03, .03, -.8, .8], [r, r + .20, -.44, .44, -.03, .03]], "paint", IVORY, .01).box(r, r + .3, -.7, .7, -1.12, -.98, "paint", IVORY, .03)
        p.put(q, [(0, 0, v)], math.radians(t))
    # the stair: white steps with a red edge, on slender arms
    steps = 142
    d = END / steps
    q = Part()
    for i in range(steps):
        a, h = i * d, rise(i * d + d * .7)
        w = math.radians(d) * .62
        P = [(IN - .1) * math.cos(-w), (IN - .1) * math.sin(-w)], [(OUT + .06) * math.cos(-w), (OUT + .06) * math.sin(-w)], [(OUT + .06) * math.cos(w), (OUT + .06) * math.sin(w)], [(IN - .1) * math.cos(w), (IN - .1) * math.sin(w)]
        one = Part()
        one.plate(np.array(P), (), h + .03, .09, "paint", IVORY)
        e = np.array([P[0], P[1]])
        one.sweep(np.column_stack([e, [h - .01] * 2]), rect(-.035, .035, -.06, .045), "paint", RED)
        p.put(one, [(0, 0, 0)], math.radians(a + d / 2))
    for R in (IN - .05, OUT + .06):
        b = np.linspace(-1.5, END, 220)
        P = np.array([(*spot(t, R), rise(max(0, t)) - .10) for t in b])
        p.sweep(P, rect(-.05, .05, -.17, .10), "paint", IVORY)
    for a in np.arange(12, END, 15):
        h = rise(a) - .2
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        at = lambda r, v: (r * c, r * s, v)
        R = radius(h - 1.6) - .05
        p.cyls([at(R, h), at(R, h - 1.9)], [at(OUT, h), at(OUT - .25, h - .08)], .055, "paint", IRON, 8)
    reling(p, 7, 498, OUT + .02, lambda t: rise(t), 62)
    reling(p, 498, END + 1, OUT + .02, lambda t: rise(t), 9, rails=(1.08,), high=1.08)
    # an arch over the foot of the stair with a star
    for r in (IN - .02, OUT + .12):
        p.cyl((*spot(3, r), LOW - .1), (*spot(3, r), LOW + 2.7), .075, "paint", RED, 12)
    c = np.array([(*spot(3, IN + (OUT - IN + .14) * k), LOW + 2.7 + 1.0 * math.sin(PI * k)) for k in np.linspace(0, 1, 15)])
    p.pipe(c, .07, "paint", RED, 10)
    st = Part()
    upright(st, ster(.46), [], .06, .12, "goud", WHITE)
    upright(st, ster(.46), [], .18, .12, "goud", WHITE)
    p.put(st, [(*spot(3), LOW + 3.75)], 0)
    p.put(st, [(*spot(3), LOW + 3.75)], PI)
    # ---- the gallery
    g0, g1 = END, ROUND + 9
    a = np.radians(np.linspace(g0, g1, 76))
    ring = np.vstack([np.column_stack([8.02 * np.cos(a), 8.02 * np.sin(a)]), np.column_stack([3.45 * np.cos(a[::-1]), 3.45 * np.sin(a[::-1])])])
    p.plate(ring, (), HIGH + .02, .22, "wood", "#c9a06a")
    e = np.array([(8.05 * math.cos(x), 8.05 * math.sin(x), HIGH - .1) for x in a])
    p.sweep(e, rect(-.06, .06, -.2, .16), "paint", RED)
    for u in np.arange(math.radians(g0) + .1, math.radians(g1), .327):
        q = Part()
        q.boxes([[4.0, 7.9, -.09, .09, HIGH - .42, HIGH - .2]], "paint", IRON, .02)
        q.cyl((4.2, 0, HIGH - 2.4), (7.4, 0, HIGH - .4), .075, "paint", IRON, 8)
        p.put(q, [(0, 0, 0)], u)
    rond(p, [(radius(HIGH - .9), HIGH - .95), (4.75, HIGH - .6), (4.75, HIGH - .2)], "paint", IVORY, seg)
    flat = lambda t: HIGH
    reling(p, END + 4, POLE[0] - 9, 7.98, flat, 36)
    reling(p, POLE[0] + 8, ROUND + 8, 7.98, flat, 2)
    b = [np.array((*spot(ROUND + 8, r), HIGH)) for r in np.linspace(5.0, 7.98, 5)]
    p.cyls(np.array(b), np.array(b) + [0, 0, 1.1], .034, "paint", IVORY, 8)
    for h in (1.08, .72, .36):
        p.cyl(b[0] + [0, 0, h], b[-1] + [0, 0, h], .036 if h > 1 else .022, "paint", RED if h > 1 else IVORY, 8)
    # the pole he slides down
    x, y = spot(*POLE)
    x2, y2 = spot(POLE[0], POLE[1] + .42)
    p.cyl((x2, y2, LOW - .1), (x2, y2, HIGH + 2.6), .075, "goud", WHITE, 14)
    p.ball((x2, y2, HIGH + 2.7), .16, "goud", WHITE, 14, 9)
    x3, y3 = spot(POLE[0], 7.95)
    p.cyl((x2, y2, HIGH + 2.35), (*spot(POLE[0] - 9, 7.95), HIGH + 1.1), .045, "paint", RED, 8).cyl((x2, y2, HIGH + 2.35), (*spot(POLE[0] + 8, 7.95), HIGH + 1.1), .045, "paint", RED, 8)
    for z_ in (8, 15, 22):
        p.cyl((x2, y2, z_), (*spot(POLE[0], radius(z_) - .1), z_ + .0), .035, "paint", IRON, 8)
    rond(p, [(1.25, LOW), (1.25, LOW + .16), (.01, LOW + .17)], "rubber", "#2b6fd0", 28, (x2, y2))
    # ---- the room of the lamp: a white foot, thin red posts, a red roof with a golden edge
    z0 = HIGH
    rond(p, [(3.55, z0 - .2), (3.55, z0 + 1.25), (3.72, z0 + 1.3), (3.72, z0 + 1.45), (3.2, z0 + 1.45)], "paint", IVORY, 48)
    for k in range(12):
        t = k * PI / 6
        c = np.array([math.cos(t), math.sin(t)])
        p.cyl((*(c * 3.42), z0 + 1.4), (*(c * 3.42), z0 + 5.2), .06, "paint", RED, 8)
        q = Part().box(3.5, 3.62, -.42, .42, .35, .95, "paint", RED, .04)
        p.put(q, [(0, 0, z0)], t + PI / 12)
    for h in (2.7, 4.0):
        p.pipe([(3.42 * math.cos(t), 3.42 * math.sin(t), z0 + h) for t in np.linspace(0, 2 * PI, 49)[:-1]], .035, "paint", RED, 6, loop=True)
    rond(p, [(3.2, z0 + 5.1), (3.7, z0 + 5.1), (4.3, z0 + 5.0), (4.32, z0 + 5.14), (3.4, z0 + 5.9), (2.1, z0 + 7.0), (.75, z0 + 7.75), (.5, z0 + 8.3), (.01, z0 + 8.35)], "paint", RED, 48)
    rond(p, [(4.30, z0 + 4.96), (4.40, z0 + 5.0), (4.40, z0 + 5.14), (4.30, z0 + 5.18)], "goud", WHITE, 48)
    for k in range(12):
        t = k * PI / 6
        P = np.array([(r * math.cos(t), r * math.sin(t), z0 + h + .03) for r, h in ((4.32, 5.14), (3.4, 5.9), (2.1, 7.0), (.75, 7.75))])
        p.pipe(P, .05, "paint", tone(RED, .82), 6)
    rond(p, [(3.4, z0 + 1.42), (.01, z0 + 1.44)], "paint", "#cfd4d8", 40)
    # the horn on the rail and the looking glass, both facing out
    for t, what in ((664, 0), (760, 1)):
        x, y = spot(t, 7.55)
        q = Part()
        if what == 0:
            q.cyl((0, 0, 0), (0, 0, 1.0), .07, "paint", IRON, 10).box(-.22, .22, -.2, .2, .9, 1.25, "paint", RED, .06)
            h = Part()
            h.lathe([(.06, 0), (.08, .25), (.14, .6), (.30, .95), (.46, 1.1), (.42, 1.1), (.27, .95), (.10, .6), (.03, .3)], "goud", WHITE, 24)
            A = roty(PI / 2)
            for l in h.mats["goud"]:
                q.add("goud", l[0] @ A.T + [.1, 0, 1.12], l[1], l[2] @ A.T, None, WHITE)
        else:
            for k in range(3):
                w = k * 2 * PI / 3 + .4
                q.cyl((0, 0, 1.1), (.34 * math.cos(w), .34 * math.sin(w), 0), .03, "wood", "#8a5a32", 8)
            q.cyl((-.45, 0, 1.2), (.15, 0, 1.3), .055, "goud", WHITE, 14).cyl((.1, 0, 1.29), (.62, 0, 1.38), .085, "gloss", "#2f6fd0", 16)
        p.put(q, [(x, y, HIGH + .02)], math.radians(t))
    return p


def lens():
    """The lamp that turns: two round glasses of rings with gold between them. Origin in its middle, it shines along x."""
    p = Part()
    for s in (1, -1):
        for r0, r1, x in ((.0, .32, .62), (.36, .62, .55), (.66, .92, .42), (.96, 1.2, .26)):
            a = np.linspace(0, 2 * PI, 37)
            ring = lambda r, d: np.column_stack([np.full(37, s * d), r * np.cos(a), r * np.sin(a)])
            p.sheet(np.stack([ring(max(.01, r0), x + .05), ring(r1, x)]), "glowpaint", rgb("#ffe9a8", .55), None, True, two=True)
            p.pipe(ring(r1 + .02, x)[:-1], .02, "goud", WHITE, 5, loop=True)
    p.cyl((0, 0, -1.9), (0, 0, 1.6), .07, "goud", WHITE, 12)
    p.lathe([(.9, -1.95), (.9, -1.7), (.5, -1.6), (.2, -1.3), (.01, -1.3)], "goud", WHITE, 24)
    p.ball((0, 0, 0), .34, "glowpaint", rgb("#fff3c4", .98), 20, 12)
    return p


def rots():
    """The rock under it, a deck of planks to the shore, grass, flowers, nets and a rowing boat."""
    p = Part()
    # the top: paving of old stone round the tower, and grass at the house
    def rand(n, f):
        t = np.arange(n) / n * 2 * PI
        return np.array([f(x) for x in t])
    def out(t):
        # the edge of the rock: round, with a nose to the south-east for the house
        r = 9.9 + .5 * math.sin(3 * t + 1) + .35 * math.sin(7 * t)
        far = max(0, math.cos(t - .86)) ** 5 * 8.2 + max(0, math.cos(t)) ** 9 * 3.6
        x, y = (r + far) * math.cos(t), (r + far) * math.sin(t)
        if -2.2 < y < 4.6 and x > 0:                          # straight where the bridge joins it
            x = x + (14.35 - x) * min(1.0, 4 * min(y + 2.2, 4.6 - y))
        return x, y
    edge = rand(96, out)
    p.plate(edge, (), LOW + .0, 0, "kei", "#efe6d6")
    # its flank: rough, wider below; steep at the little bridge
    m = 240
    fine = rand(m, out)
    t = np.arange(m) / m * 2 * PI
    gate = np.exp(-((np.angle(np.exp(1j * (t - .09))) / .21) ** 4))
    rows = []
    for k, u in enumerate(np.linspace(0, 1, 15)):
        z = LOW - .02 - 9.0 * u ** 1.25
        w = 1 + .5 * u ** .9 * (1 - .8 * gate)
        lump = sum(c * np.sin(f * t + g * u * 9 + h) for c, f, g, h in ((.03, 9, 1.0, .3), (.028, 17, -1.3, 1.1), (.018, 31, 2.1, 2.0), (.010, 53, -2.7, .4)))
        w = w + lump * min(1, u * 9) * (1 - .8 * gate)
        rows.append(np.column_stack([fine * w[:, None], np.full(m, z) + .16 * np.sin(t * 23 + k * 1.9) * min(1, u * 6)]))
    g = np.stack([np.vstack([r, r[:1]]) for r in rows])
    U = np.stack(np.meshgrid(np.arange(m + 1) / m * 22, np.linspace(0, 4.4, len(rows)), indexing="xy"), 2)
    wet = np.clip((g[:-1, :-1, 2] + .2) / 1.6, 0, 1)[..., None]
    c = np.ones((len(rows) - 1, m, 4))
    c[..., :3] = rgb("#5d5a4e")[:3] * (1 - wet) + rgb("#b9ad99")[:3] * wet
    p.sheet(g, "rock", c, U, True)
    # boulders all round, half in the water
    for i in range(120):
        t = rng.uniform(0, 2 * PI)
        x, y = out(t)
        if x > 7 and -4.6 < y < 6.6:
            continue
        k = rng.uniform(1.03, 1.28)
        s = rng.uniform(.5, 1.7)
        z = LOW - .5 - (k - 1.03) * 13 + rng.uniform(-.3, .3)
        M = rotz(rng.uniform(0, 6)) @ rotx(rng.uniform(-.4, .4))
        ell(p, (x * k, y * k, z), (s * rng.uniform(.8, 1.3), s, s * rng.uniform(.5, .8)), tone("#a9a094", rng.uniform(.75, 1.1)), "rock", 14, 9, M)
    # grass and flowers beside the house
    lawn = np.array([(4.2, 9.2), (14.0, 5.8), (15.6, 9.8), (15.4, 14.6), (12.6, 17.2), (7.4, 17.4), (4.2, 15.6)])
    p.plate(lawn, (), LOW + .035, 0, "turf", "#8fc84a")
    p.plate(np.array([(8.7, 4.6), (10.1, 4.6), (10.1, 9.7), (8.7, 9.7)]), (), LOW + .05, 0, "steenblok", "#fff3e2")
    r = np.random.default_rng(5)
    for a, b, c, d in ((6.2, 8.2, 8.6, 9.3), (10.6, 12.9, 8.6, 9.3), (13.4, 14.1, 10.2, 14.6)):
        groen(p, (a, c, LOW), (b, d, LOW + .5), int(60 * (b - a + d - c)), r, .17)
        bloesem(p, (a, c, LOW + .35), (b, d, LOW + .62), int(26 * (b - a + d - c)), r, ("#ff5f8f", "#ffd23f", "#ffffff", "#e8362f"), 1.5)
    # the way from the shore: planks with a rail of rope
    n = 24
    for i in range(n):
        x = 14.1 + i * 4.8 / n
        z = LOW + (1.75 - LOW) * min(1, max(0, (x - 14.3) / 4.5)) + .03
        p.box(x + .01, x + 4.8 / n - .01, -1.15, 3.55, z - .09, z, "wood", tone("#c69a62", rng.uniform(.88, 1.08)), .012)
    for y in (-1.15, 3.55):
        P = [(x, y, LOW + (1.75 - LOW) * min(1, max(0, (x - 14.3) / 4.5))) for x in (14.2, 16.5, 18.8)]
        for q in P:
            p.cyl((q[0], q[1], q[2] - 2.6), (q[0], q[1], q[2] + 1.0), .11, "wood", "#8a5a32", 12)
            rond(p, [(.13, q[2] + .92), (.13, q[2] + 1.02), (.01, q[2] + 1.06)], "paint", RED, 12, q[:2])
        for a, b in zip(P[:-1], P[1:]):
            c = np.linspace(0, 1, 9)[:, None]
            line = np.array(a) + (np.array(b) - np.array(a)) * c + [0, 0, .85]
            line[:, 2] -= .22 * np.sin(PI * c[:, 0])
            p.pipe(line, .035, "touw", WHITE, 8)
    # a rail of white posts and rope along the sea side
    ts = np.radians(np.arange(70, 338, 13))
    P = np.array([(*np.array(out(t)) * .955, LOW) for t in ts])
    p.cyls(P - [0, 0, .1], P + [0, 0, .95], .09, "paint", IVORY, 12)
    for q in P:
        p.ball(q + [0, 0, .98], .12, "paint", RED, 12, 8)
    for a, b in zip(P[:-1], P[1:]):
        c = np.linspace(0, 1, 9)[:, None]
        line = a + (b - a) * c + [0, 0, .82]
        line[:, 2] -= .18 * np.sin(PI * c[:, 0])
        p.pipe(line, .03, "touw", WHITE, 7)
    # life-buoys, a lantern, crab pots, an anchor
    for t in (100, 215):
        x, y = np.array(out(math.radians(t))) * .955
        q = Part().torus((0, 0, 0), .34, .085, "gloss", RED, 28, 12) if hasattr(Part, "torus") else Part()
        if not hasattr(Part, "torus"):
            c = [(0, .34 * math.cos(u), .34 * math.sin(u)) for u in np.linspace(0, 2 * PI, 25)[:-1]]
            q.pipe(c, .085, "gloss", RED, 12, loop=True)
            for k in range(4):
                u = np.linspace(k * PI / 2 - .2, k * PI / 2 + .2, 5)
                q.pipe([(0, .34 * math.cos(v), .34 * math.sin(v)) for v in u], .091, "gloss", IVORY, 12)
        p.put(q, [(x * .985, y * .985, LOW + .62)], math.radians(t))
    q = Part()
    q.cyl((0, 0, 0), (0, 0, 2.6), .07, "paint", IRON, 12).cyl((0, 0, 2.6), (.55, 0, 2.85), .045, "paint", IRON, 8)
    q.box(.42, .72, -.15, .15, 2.35, 2.75, "lamp", "#ffd890", .03).box(.36, .78, -.21, .21, 2.75, 2.83, "paint", RED, .02)
    p.put(q, [(13.0, -3.6, LOW)], 0)
    for x, y, w in ((-7.0, -5.2, .3), (-6.0, -5.9, .9), (-6.6, -5.4, .5)):
        z = LOW + (.62 if w == .5 else 0)
        q = Part()
        for c in ((-.45, -.3), (.45, -.3), (.45, .3), (-.45, .3)):
            q.cyl((*c, 0), (*c, .55), .03, "wood", "#9a6a3c", 6)
        for h in (0, .27, .55):
            q.pipe([(-.45, -.3, h), (.45, -.3, h), (.45, .3, h), (-.45, .3, h)], .028, "wood", "#9a6a3c", 6, loop=True)
        for u in np.linspace(-.4, .4, 7):
            q.cyls([(u, -.3, 0), (u, -.3, .55), (u, .3, 0)], [(u, -.3, .55), (u, .3, .55), (u, .3, .55)], .010, "touw", WHITE, 4)
        p.put(q, [(x, y, z)], w)
    return p


def huis():
    """The keeper's house: white walls, a red roof, a blue door. Origin: the middle of its floor. The door looks north."""
    p = Part()
    w, d, h = HOUSE[2] / 2, HOUSE[3] / 2, 2.9
    p.box(-w - .08, w + .08, -d - .08, d + .08, -.4, .28, "steenblok", "#ffffff", .03)
    p.box(-w, w, -d, d, .2, h, "paint", IVORY, .02)
    top = 2.35
    for s in (-1, 1):
        V = [(s * w, -d, h), (s * w, d, h), (s * w, 0, h + top)]
        p.add("paint", V, [(0, 1, 2)] if s > 0 else [(0, 2, 1)], None, None, rgb(IVORY))
        q = Part()
        q.lathe([(.42, 0), (.42, .06), (.34, .1), (.01, .1)], "paint", RED, 28)
        q.lathe([(.33, .10), (.01, .12)], "glowpaint", rgb("#ffd890", .7), 28)
        l = [q.mats[k].pop() for k in ("paint", "glowpaint")]
        A = roty(PI / 2 * s)
        for slot, c in zip(("paint", "glowpaint"), l):
            p.add(slot, c[0] @ A.T + [s * w, 0, h + .75], c[1], c[2] @ A.T, None, RED if slot == "paint" else rgb("#ffd890", .7))
    # the roof: tiles in rows
    over, side = .45, .4
    L = math.hypot(d + over, top + over * top / d)
    slope = math.atan2(top, d)
    rows, cols = 13, 24
    for s in (-1, 1):
        tile = Part().box(-(w + side) / cols, (w + side) / cols, 0, L / rows + .06, 0, .055, "paint", "#d23a26", .02)
        for j in range(rows):
            for i in range(cols):
                x = -(w + side) + (2 * i + 1) * (w + side) / cols
                t = j * L / rows
                y, z = -(d + over) + t * math.cos(slope), h - over * top / d + t * math.sin(slope)
                q = Part()
                q.box(-(w + side) / cols * .97, (w + side) / cols * .97, 0, L / rows + .06, .02, .085, "paint", tone("#d23a26", rng.uniform(.86, 1.1)), .02)
                R = rotx(slope - .06)
                for slot, l in q.mats.items():
                    for c in l:
                        P, N = c[0] @ R.T, c[2] @ R.T
                        if s > 0:
                            P, N = P * [-1, -1, 1], N * [-1, -1, 1]
                        p.add(slot, P + [x, s * y, z] * np.array([1, -1, 1]), c[1], N, c[3], tone("#d23a26", 1) if False else c[4][0])
        # boards below it
        a, b = np.array([0, s * (d + over), h - over * top / d - .03]), np.array([0, 0, h + top - .03])
        V = [(-w - side, a[1], a[2]), (w + side, a[1], a[2]), (w + side, 0, b[2]), (-w - side, 0, b[2])]
        T = [(0, 1, 2), (0, 2, 3)]
        p.add("wood", V, T + [t[::-1] for t in T], None, None, rgb("#c69a62"))
        for e in (-1, 1):
            p.cyl((e * (w + side), a[1], a[2] + .02), (e * (w + side), 0, b[2] + .05), .07, "paint", IVORY, 8)
    p.cyl((-w - side, 0, h + top + .06), (w + side, 0, h + top + .06), .10, "paint", tone("#d23a26", .8), 10)
    # the chimney
    p.box(1.6, 2.3, .5, 1.2, h + .8, h + top + 1.0, "steenblok", "#d98a6a", .03).box(1.5, 2.4, .4, 1.3, h + top + .95, h + top + 1.1, "paint", IVORY, .03).cyl((1.95, .85, h + top + 1.1), (1.95, .85, h + top + 1.45), .16, "paint", "#b5452f", 14)
    # the front (-y): a door and two windows with boxes of flowers; the same behind
    p.box(-1.05, .65, -d - .10, -d, .2, 2.62, "paint", IVORY, .03).box(-.9, .5, -d - .14, -d - .02, .28, 2.45, "paint", "#2f6fd0", .03)
    p.box(-.6, .2, -d - .17, -d - .1, 1.5, 2.15, "glowpaint", rgb("#ffd890", .7), .02).ball((.36, -d - .2, 1.25), .06, "goud", WHITE, 12, 8)
    p.box(-1.0, .6, -d - 1.0, -d, .0, .2, "steenblok", "#fff3e2", .03)
    r = np.random.default_rng(9)
    for x, y, f in ((-2.35, -d, -1), (2.0, -d, -1), (-1.9, d, 1), (1.9, d, 1)):
        q = Part()
        q.box(-.72, .72, -.08, .1, -.62, .62, "paint", IVORY, .03).box(-.58, .58, -.12, .02, -.48, .48, "glowpaint", rgb("#ffd890", .7), .01)
        q.boxes([[-.03, .03, -.15, 0, -.48, .48], [-.58, .58, -.15, 0, -.03, .03]], "paint", IVORY, .01)
        for s in (-1, 1):
            q.box(s * .98 - .24, s * .98 + .24, -.10, .02, -.6, .6, "paint", "#2f6fd0", .03)
        q.box(-.7, .7, -.42, -.08, -.92, -.64, "wood", "#a8733f", .02)
        groen(q, (-.66, -.4, -.68), (.66, -.1, -.42), 90, r, .12)
        bloesem(q, (-.66, -.44, -.56), (.66, -.1, -.34), 40, r, ("#e8362f", "#ff7fa8", "#ffffff"), 1.4)
        p.put(q, [(x, y, 1.65)], 0 if f < 0 else PI)
    # a bench, a barrel, the rowing boat upside down
    p.put(bench(1.7), [(2.4, -d - .7, 0)], 0)
    q = Part()
    k = 9
    t = np.linspace(-1, 1, 15)
    g = []
    for u in t:
        W, H = .78 * (1 - abs(u) ** 2.6), .62 * (1 - .25 * abs(u) ** 3)
        g.append([(u * 1.9, W * math.cos(a), H * math.sin(a) + .02) for a in np.linspace(PI, 0, k)])
    q.sheet(np.array(g), "gloss", "#2f8fd0", None, True, two=True)
    q.pipe([(u * 1.9, .78 * (1 - abs(u) ** 2.6), .03) for u in t], .04, "wood", "#c69a62", 6).pipe([(u * 1.9, -.78 * (1 - abs(u) ** 2.6), .03) for u in t], .04, "wood", "#c69a62", 6)
    q.pipe([(u * 1.95, 0, .63 * (1 - .25 * abs(u) ** 3) + .02) for u in t], .035, "paint", IVORY, 6)
    p.put(q, [(-HOUSE[0] + 4.4, -HOUSE[1] + 15.65, 0)], .1)
    return p


def bal():
    """The football of the stadium: twenty white and twelve black patches with a seam between them. One metre from middle to skin; it stands on its origin."""
    p = Part()
    g = (1 + math.sqrt(5)) / 2
    ico = np.array([(0, a, b * g) for a in (-1, 1) for b in (-1, 1)] + [(a, b * g, 0) for a in (-1, 1) for b in (-1, 1)] + [(b * g, 0, a) for a in (-1, 1) for b in (-1, 1)], float)
    near = lambda i: [j for j in range(12) if j != i and abs(np.linalg.norm(ico[i] - ico[j]) - 2) < .01]
    faces = [(("#17181b"), [ico[i] * 2 / 3 + ico[j] / 3 for j in near(i)]) for i in range(12)]
    for i in range(12):
        for j in near(i):
            for k in near(i):
                if i < j < k and k in near(j):
                    t = [ico[i], ico[j], ico[k]]
                    faces.append(("#fdfcf8", [t[a] * 2 / 3 + t[b] / 3 for a in range(3) for b in range(3) if a != b]))
    for col, P in faces:
        P = np.array(P)
        c = P.mean(0)
        n = unit(c)
        u = unit(P[0] - c)
        v = np.cross(n, u)
        P = P[np.argsort(np.arctan2((P - c) @ v, (P - c) @ u))]
        m = len(P)
        rim = np.concatenate([P[i] + (P[(i + 1) % m] - P[i]) * np.linspace(0, 1, 7)[:-1, None] for i in range(m)])
        rows = []
        for f, h in ((0.001, 1.0), (.3, 1.0), (.6, .999), (.85, .996), (.95, .988), (.985, .974), (1.0, .955)):
            q = c + (rim - c) * f
            rows.append(unit(q) * h + [0, 0, 1.0])
        p.sheet(np.array(rows), "gloss", col, None, True, closed_v=True)
    return p


LOOSE = ("Bal", "VToren", "VRots", "VHuis", "VLens")


def alle(parts):
    for name, f in dict(Bal=bal, VToren=toren, VRots=rots, VHuis=huis, VLens=lens).items():
        parts[name] = f()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, LOOSE)
        obs["VHuis"].matrix_world = Matrix.Translation((HOUSE[0], -HOUSE[1], LOW))
        obs["VLens"].matrix_world = Matrix.Translation((0, 0, 33.4))
        stage(0)
        obs["Bal"].matrix_world = Matrix.Translation((21, 8, 1.0))
        shoot(out / "bal.png", (27, 2, 3), (21, 8, 2.0), 24, (500, 500), 10)
        shoot(out / "vuur1.png", (46, 26, 12), (3, 4, 16), 28, (800, 900), 10)
        shoot(out / "vuur2.png", (24, 1, 3.2), (4, 5, 5.5), 22, (1000, 640), 10)
        shoot(out / "vuur3.png", (13, -9, 36), (0, 0, 30.5), 26, (1000, 640), 10)
    else:
        export(parts, True, LOOSE)
