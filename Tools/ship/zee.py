"""The painted sea on the quay: a band of blue mosaic along the whole boulevard with a whale (his blowhole throws you up, his tail is the pump), an octopus whose arms are
eight notes, fishes that spit water over the path to each other, and a trail of little fishes that swims to the gangway.
What lies where is in PLAN; `python3 zee.py` writes it for the game (Source/Eiland/IslandStoepPlan.inl) and draws tmp/zee.png. Everything is cut out of one sheet: nothing lies on top
of anything. Metres of the ship: x away from her, y towards the stern."""
import math
import sys
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import mural
from mural import curve, ribbon, disc, spiral, eye, place, INK, FOAM

PI, TAU = math.pi, 2 * math.pi
Z = 3.03
Y0, Y1 = -84.0, 63.0             # from the crossing of the car park to the hatch of the engine room

# ------------------------------------------------------------------ the plan
WHALE = (37.2, 25.6, -PI / 2)            # the middle, and which way he swims: north, to who comes from the gangway
HOLE = (37.2, 22.0)                      # his blowhole: 3.6 m before his middle
TAIL = (37.2, 33.4)                      # the pump
OCTO = (35.7, 53.6)                      # the head of the octopus
ARM_IN, ARM_OUT, SWIRL = 1.15, 4.05, .30           # her arms: from, to, and how far they turn per metre
ARCS = [(33.9, 39.5, -73.0 + 6.0 * i) for i in range(6)]       # west nozzle, east nozzle, y
RAIN = ["#f0453a", "#ff8a1f", "#ffc928", "#4fbf4f", "#18b3a6", "#2f8df0", "#7a55d8", "#ee4f9c"]


def mid(y):
    """The middle of the band."""
    s = lambda a, b: min(1., max(0., (y - a) / (b - a))) ** 2 * (3 - 2 * min(1., max(0., (y - a) / (b - a))))
    m = 36.7 + 2.15 * s(-37., -27.) - 1.85 * s(9., 18.) + .25 * math.sin(y * .31)
    k = max(1 - s(Y0, Y0 + 6.), s(Y1 - 6., Y1))               # at both ends it runs on as the ribbon of quay.py
    return m + (38.6 + .55 * math.sin(y * .55) - m) * k


def half(y):
    s = lambda a, b: min(1., max(0., (y - a) / (b - a))) ** 2 * (3 - 2 * min(1., max(0., (y - a) / (b - a))))
    return max(.475, .475 + 3.15 * s(Y0, Y0 + 7.) * (1 - s(Y1 - 5., Y1)) - 1.75 * s(-37., -27.) * (1 - s(9., 18.)) + .20 * math.sin(y * .83 + 1.) * s(Y0, Y0 + 7.) * (1 - s(Y1 - 5., Y1)))


def trail():
    """The little fishes: (x, y, which way they look), from the car park to the gangway and from the hatch to the gangway. They all swim to the gangway."""
    a, b = [], []
    y = -39.5
    while y < 8.:
        a.append((mid(y) + (.55 if len(a) % 2 else -.55) * min(1., half(y) - .9), y)); y += 3.5
    y = 48.0
    while y > 36.4:
        b.append((mid(y) + (.9 if len(b) % 2 else -.9), y)); y -= 3.5
    # along the whale, at the side of the gangway
    b += [(32.3, 34.2), (31.95, 31.0), (31.95, 27.8), (32.0, 24.7), (32.0, 21.2), (32.7, 18.0), (33.8, 15.2)]
    a = [(x, y, 0) for x, y in a] + [(36.6, 11.4, 0)]
    return a, [(x, y, 1) for x, y in b]


def heading(row):
    out = []
    for i, (x, y, k) in enumerate(row):
        x2, y2 = (row[i + 1][:2] if i + 1 < len(row) else (34.0, 9.0))
        out.append((x, y, math.atan2(y2 - y, x2 - x), k))
    return out


def write(path):
    n = lambda v: ("%.2f" % v)
    a, b = trail()
    fish = heading(a) + heading(b)
    out = ["// Made by Tools/ship/zee.py. Do not edit: change the plan there and run it again. The painted sea on the quay, in the ship's own metres.", "#pragma once", "namespace island", "{", "namespace stoep_", "{",
           "struct Pad { double x,y,yaw; int line; };", "struct Bow { double west,east,y; };",
           "inline constexpr double Paved=%s,From=%s,Till=%s,HoleX=%s,HoleY=%s,TailX=%s,TailY=%s,OctoX=%s,OctoY=%s,ArmIn=%s,ArmOut=%s,Swirl=%s;" %
           tuple(n(v) for v in (Z, Y0, Y1, *HOLE, *TAIL, *OCTO, ARM_IN, ARM_OUT, SWIRL)),
           "inline constexpr Pad Fishes[]={", "    " + ",".join("{%s,%s,%s,%d}" % (n(x), n(y), n(w), k) for x, y, w, k in fish), "};",
           "inline constexpr int FishMany=%d,FishFirst=%d;" % (len(fish), len(a)), "inline constexpr Bow Bows[]={" + ",".join("{%s,%s,%s}" % tuple(n(v) for v in r) for r in ARCS) + "};",
           "inline constexpr int BowMany=%d;" % len(ARCS), "}", "}"]
    Path(path).write_text("\n".join(out) + "\n", encoding="ascii")
    print("SEA %d fishes %d bows" % (len(fish), len(ARCS)))


# ------------------------------------------------------------------ the shapes: (points, colour, within), looking along +x
def turned(shapes, x, y, yaw, size=1.):
    c, s = math.cos(yaw) * size, math.sin(yaw) * size
    return [(np.asarray(p, float) @ np.array([[c, s], [-s, c]]) + [x, y], col, w) for p, col, w in shapes]


def mirror(p):
    return np.asarray(p, float) * [1, -1]


def feet(x, y, yaw, size=.5, col="#ffffff"):
    """Two footprints: here you stand."""
    s = []
    for k in (-1, 1):
        s += [(disc(-.18 * size + k * .10 * size, k * .27 * size, .30 * size, .20 * size, 14), col, None), (disc(.36 * size + k * .10 * size, k * .27 * size, .40 * size, .23 * size, 14), col, None)]
    return turned(s, x, y, yaw)


def whale():
    """From above, thirteen long, his nose at +7."""
    back, side, light, rim = "#1f5fb4", "#2b78cf", "#6fb2ef", "#f7fbfd"
    body = curve([(7.0, 0), (6.4, 1.75), (4.4, 2.85), (1.6, 3.0), (-1.6, 2.25), (-4.4, 1.05), (-6.2, .55), (-6.2, -.55), (-4.4, -1.05), (-1.6, -2.25), (1.6, -3.0), (4.4, -2.85), (6.4, -1.75)])
    fin = curve([(2.3, 2.5), (1.6, 3.9), (.1, 4.75, 1), (-.2, 3.6), (.4, 2.4)])
    fluke = curve([(-5.7, .35), (-6.7, 1.3), (-8.3, 2.75, 1), (-8.35, 1.2), (-7.85, 0, 1), (-8.35, -1.2), (-8.3, -2.75, 1), (-6.7, -1.3), (-5.7, -.35)])
    big = lambda p, d: grown(p, d)
    s = [(big(fin, .16), rim, None), (big(mirror(fin), .16), rim, None), (big(fluke, .16), rim, None), (big(body, .16), rim, None),
         (fin, side, None), (mirror(fin), side, None), (fluke, side, None), (body, back, None)]
    b = len(s) - 1
    s.append((curve([(6.2, 0), (5.6, 1.15), (3.4, 1.9), (.6, 1.75), (-2.4, .95), (-4.6, .30), (-4.6, -.30), (-2.4, -.95), (.6, -1.75), (3.4, -1.9), (5.6, -1.15)]), side, b))
    for x, y, r in ((-.6, 1.9, .20), (-1.5, 1.45, .15), (.5, 2.35, .16), (-.4, -2.0, .17), (-1.4, -1.5, .20), (.7, -2.4, .14), (-2.6, .55, .12), (-3.3, -.4, .13)):
        s.append((disc(x, y, r, n=12), light, b))
    # his smile, his cheeks, his eyes at the sides
    s.append((ribbon(curve([(5.55, 1.9), (6.35, .95), (6.55, 0), (6.35, -.95), (5.55, -1.9)], False), .10, .10), INK, b))
    for k in (-1, 1):
        s.append((disc(5.0, k * 2.05, .40, .27, 16), "#ff9fb0", b))
        s += [(disc(4.1, k * 2.12, .50, n=22), "#ffffff", b), (disc(4.2, k * 2.08, .33, n=18), INK, b), (disc(4.35, k * 1.98, .12, n=10), "#ffffff", b)]
    # the blowhole, with a ring; the pump on his tail
    s += [(disc(3.6, 0, .86, n=30), rim, None), (disc(3.6, 0, .72, n=28), "#8fdcf5", None), (disc(3.6, 0, .40, n=20), INK, None)]
    s += [(disc(-7.8, 0, .98, n=30), rim, None), (disc(-7.8, 0, .84, n=28), "#ffc928", None)]
    return s


def grown(p, d):
    """The outline, a little further out."""
    p = np.asarray(p, float)
    a = .5 * np.sum(p[:, 0] * np.roll(p[:, 1], -1) - np.roll(p[:, 0], -1) * p[:, 1])
    e = np.roll(p, -1, 0) - np.roll(p, 1, 0)
    n = np.stack([e[:, 1], -e[:, 0]], 1) / np.maximum(1e-9, np.linalg.norm(e, axis=1))[:, None]
    return p + n * d * (1 if a > 0 else -1)


def arm_line(k, r0=.8, r1=ARM_OUT, n=22):
    r = np.linspace(r0, r1, n)
    a = (k + .5) * TAU / 8 + SWIRL * (r - ARM_IN)
    return np.stack([r * np.cos(a), r * np.sin(a)], 1)


def octopus():
    rim, skin, deep = "#f7fbfd", "#8a55cc", "#6b3bb0"
    s = []
    lines = [arm_line(k) for k in range(8)]
    width = lambda n: np.linspace(1.12, .55, n)[:, None] / 2

    def limb(l, extra):
        d = np.gradient(l, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]
        q = np.stack([-d[:, 1], d[:, 0]], 1); w = width(len(l)) + extra
        t = np.linspace(-PI / 2, PI / 2, 9)[1:-1]
        end = l[-1] + (np.cos(t)[:, None] * d[-1] + np.sin(t)[:, None] * q[-1]) * w[-1]
        return np.concatenate([(l - q * w), end, (l + q * w)[::-1]])
    for l in lines:
        s.append((limb(l, .12), rim, None))
    s.append((disc(0, 0, 1.62, n=36), rim, None))
    for l, c in zip(lines, RAIN):
        s.append((limb(l, 0.), c, None)); k = len(s) - 1
        for i in range(5, 21, 3):
            s.append((disc(*l[i], (.21 - .006 * i), n=12), "#ffffff", k))
    s.append((disc(0, 0, 1.50, n=36), skin, None)); h = len(s) - 1
    s.append((disc(-.35, .0, 1.02, 1.05, 30), deep, h))
    # her face looks to whoever stands south of her
    for k in (-1, 1):
        s += [(disc(.72, k * .52, .33, n=20), "#ffffff", None), (disc(.80, k * .50, .20, n=16), INK, None), (disc(.90, k * .44, .07, n=8), "#ffffff", None), (disc(1.18, k * .74, .15, .10, 12, -k * .5), "#ff8f9c", None)]
    s.append((ribbon(curve([(1.10, -.24), (1.24, 0), (1.10, .24)], False), .09, .09), INK, None))
    return s


def little(col, stripe, fin):
    """A fish of about a metre."""
    return [(p * .26, c, w) for p, c, w in ringed_fish(col, stripe, fin)]


def ringed_fish(col, stripe, fin):
    s = mural.fish(col, stripe, fin)
    body, tail = s[3][0], s[0][0]
    out = [(grown(tail, .28), "#f7fbfd", None), (grown(s[1][0], .28), "#f7fbfd", None), (grown(s[2][0], .28), "#f7fbfd", None), (grown(body, .28), "#f7fbfd", None)]
    return out + [(p, c, None if w is None else w + 4) for p, c, w in s]


def spitter(col, fin):
    """A round fish that spits: the nozzle is its open mouth at 0."""
    s = [(curve([(-1.35, 0), (-2.05, .62), (-1.95, 0), (-2.05, -.62)]), fin, None), (curve([(-.75, .55), (-1.0, 1.02), (-1.35, .55)]), fin, None), (curve([(-.75, -.55), (-1.0, -1.02), (-1.35, -.55)]), fin, None),
         (curve([(.1, .22), (-.35, .62), (-.95, .68), (-1.5, .22), (-1.5, -.22), (-.95, -.68), (-.35, -.62), (.1, -.22)]), col, None)]
    out = [(grown(p, .09), "#f7fbfd", None) for p, _, _ in s] + s
    k = 7
    out += [(curve([(-.85, .8), (-.70, 0), (-.85, -.8), (-1.08, -.8), (-.95, 0), (-1.08, .8)]), "#ffffff", k)]
    out += [(disc(-.42, y, .13, n=12), "#ffffff", None) for y in (-.33, .33)] + [(disc(-.40, y, .075, n=9), INK, None) for y in (-.33, .33)]
    return out + [(disc(0, 0, .27, n=20), "#ff8f9c", None), (disc(0, 0, .17, n=16), INK, None)]


KINDS = [("#f58a1f", "#fff6e6", "#e0601a"), ("#ffd23c", "#ffffff", "#f0a92a"), ("#e8468f", "#ffd4e6", "#b82c6c"), ("#7a4fc0", "#e2d2ff", "#5a3496"), ("#35b36a", "#e6ffd9", "#1f8a4c")]


def band(d):
    """The outline of the band, d metres inside its edge."""
    ys = np.array([y for y in np.arange(Y0, Y1 + .01, .6) if half(y) > d + .02])
    w = np.array([max(.03, half(y) - d) for y in ys]); m = np.array([mid(y) for y in ys])
    return np.concatenate([np.stack([m + w, ys], 1), np.stack([m - w, ys], 1)[::-1]])


def shapes():
    """All of it, back to front, and the names of the materials."""
    # the first one is the whole quay, without a colour: what lies beside the band is cut out as well
    out = [(np.array([(29., Y0 - 3), (45., Y0 - 3), (45., Y1 + 3), (29., Y1 + 3)]), None, None), (band(0.), "#fbf8ee", None), (band(.15), "#7fd3ec", None), (band(.62), "#39a7d8", None), (band(1.35), "#2388c4", None)]
    sea = len(out)
    # crests of foam and light across the water
    rng = np.random.default_rng(5)
    k = 0
    for y in np.arange(Y0 + 6, Y1 - 5, 2.3):
        h = half(y) - .55
        if h < .5:
            continue
        for side in (-1, 1):
            x = mid(y) + side * rng.uniform(.25, .85) * h
            l = min(1.5, h) * rng.uniform(.5, .85)
            t = np.linspace(-1, 1, 15)
            yy = y + rng.uniform(-.7, .7)
            out.append((np.concatenate([np.stack([x + t * l * .8, yy + .20 * np.abs(np.sin(t * PI)) ** .8], 1), np.stack([x + t * l * .8, yy + .20 * np.abs(np.sin(t * PI)) ** .8 + .11 * (1 - t ** 2) + .01], 1)[::-1]]),
                        ("#a9e4f5", "#e9f9fd")[k % 2], sea - 4))
            k += 1
    sea = len(out)

    def add(some):
        n = len(out)
        for p, c, w in some:
            out.append((p, c, None if w is None else w + n))
    for w, e, y in ARCS:
        i = int(round((y + 73) / 6.))
        c = KINDS[i % 5]
        add(turned(spitter(c[0], c[2]), w, y, 0.)); add(turned(spitter(KINDS[(i + 2) % 5][0], KINDS[(i + 2) % 5][2]), e, y, PI))
    add(turned(whale(), WHALE[0], WHALE[1], WHALE[2]))
    add(feet(TAIL[0], TAIL[1], -PI / 2, .95, INK))
    add(turned(octopus(), OCTO[0], OCTO[1], PI / 2))
    a, b = trail()
    for i, (x, y, w, _) in enumerate(heading(a) + heading(b)):
        add(turned(little(*KINDS[i % 5]), x, y, w))
    return out, sea


# ------------------------------------------------------------------ the models
def make(parts, origins):
    from kit import Part, area, rgb
    from hull import cut_out
    all_, sea = shapes()
    faces = [p if area(p) > 0 else p[::-1] for p, _, _ in all_]
    V, T, on = cut_out(faces, [], [c for _, c, _ in all_], [w for _, _, w in all_])
    P = np.column_stack([V, np.full(len(V), Z + .010)])
    t = parts["QuaySea"]
    if np.cross(P[T[0, 1]] - P[T[0, 0]], P[T[0, 2]] - P[T[0, 0]])[2] < 0:
        T = T[:, ::-1]
    good = np.abs(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])[:, 2]) > 1e-7
    T, on = T[good], on[good]
    table = np.array([rgb(c) if c else (0, 0, 0, 0) for _, c, _ in all_])
    up = np.array([0, 0, 1.0])
    for mat, pick in (("mosaic", on < sea), ("paint", on >= sea)):
        t.add(mat, P, T[pick], np.broadcast_to(up, (pick.sum(), 3, 3)), P[T[pick]][:, :, :2] / 1.0, table[on[pick]])
    # what lights up: an arm of the octopus (looking along +x from her middle), the ring round a fish, the ring round the blowhole
    l = arm_line(0)
    c, s = math.cos(-.5 * TAU / 8), math.sin(-.5 * TAU / 8)
    l = l @ np.array([[c, s], [-s, c]])
    p = parts["StoepArm"]
    d = np.gradient(l, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]
    q = np.stack([-d[:, 1], d[:, 0]], 1); w = np.linspace(1.12, .55, len(l))[:, None] / 2
    line = lambda e: np.concatenate([(l - q * (w + e))[4:], (l[-1] + d[-1] * (w[-1] + e))[None], (l + q * (w + e))[4:][::-1]])
    p.plate(line(.05), [line(-.07)[::-1]], 0, 0, "lamp", rgb("#ffffff"))
    for i in range(5, 21, 3):
        p.plate(disc(*l[i], .21 - .006 * i, n=12), (), .001, 0, "lamp", rgb("#fff6c8"))
    p = parts["StoepRing"]
    p.plate(disc(0, 0, .80, n=40), [disc(0, 0, .70, n=40)[::-1]], 0, 0, "lamp", rgb("#ffffff"))
    # a drop of water, one metre long along +z, and a fish that leaps, looking along +x
    p = parts["StoepDrop"]
    n, m = 7, 10
    th = np.linspace(-PI / 2, PI / 2, n)
    p.sheet([[(math.cos(a) * math.cos(b), math.cos(a) * math.sin(b), .5 * math.sin(a)) for b in np.arange(m) * TAU / m] for a in th], "gloss", "#c9efff", closed_v=True, smooth=True, flip=True)
    for k, (col, stripe, fin) in enumerate(KINDS[:3]):
        fishy(parts["StoepVis%d" % k], rgb(col), rgb(stripe), rgb(fin), rgb)


def fishy(p, col, stripe, fin, rgb):
    """Seventy centimetres long, fat and glad."""
    n, m = 13, 12
    u = np.linspace(0, 1, n)
    r = .175 * np.sin(PI * np.clip(u * .93 + .05, 0, 1)) ** .62
    x = .32 - u * .56
    for i in range(n - 1):
        c = stripe if i in (3, 7) else col
        p.sheet([[(x[j], .72 * r[j] * math.cos(b), r[j] * math.sin(b)) for b in np.arange(m) * TAU / m] for j in (i, i + 1)], "gloss", c, closed_v=True, smooth=True, flip=False)
    for k in (-1, 1):
        p.ball((.20, k * .098, .045), .034, "gloss", rgb("#ffffff"), 8, 6)
        p.ball((.215, k * .118, .048), .019, "gloss", rgb("#12284a"), 7, 5)
        q = np.array([(.06, k * .12, -.03), (-.09, k * .24, -.10), (-.07, k * .13, -.02)])
        p.add("gloss", q, np.array([[0, 1, 2], [2, 1, 0]]), None, None, fin)
    for z0, z1 in ((.05, .25), (-.05, -.25)):
        q = np.array([(-.19, 0, 0), (-.42, .0, z1), (-.33, 0, 0)])
        p.add("gloss", q, np.array([[0, 1, 2], [2, 1, 0]]), None, None, fin)
    q = np.array([(.10, 0, .15), (-.12, 0, .29), (-.13, 0, .11)])
    p.add("gloss", q, np.array([[0, 1, 2], [2, 1, 0]]), None, None, fin)


def preview(file, k=22):
    """From above: the north at the left."""
    from PIL import Image, ImageDraw, ImageChops
    x0, x1 = 28., 45.
    im = Image.new("RGB", (int((Y1 + 6 - Y0 + 4) * k), int((x1 - x0) * k)), "#cfc7b8")
    X = lambda p: [((y - Y0 + 4) * k, (x1 - x) * k) for x, y in p]
    some, _ = shapes()
    for i, (p, c, w) in enumerate(some):
        if c is None:
            continue
        m = Image.new("L", im.size, 0); ImageDraw.Draw(m).polygon(X(p), fill=255)
        while w is not None:
            m2 = Image.new("L", im.size, 0); ImageDraw.Draw(m2).polygon(X(some[w][0]), fill=255); m = ImageChops.multiply(m, m2); w = some[w][2]
        im.paste(c, (0, 0), m)
    d = ImageDraw.Draw(im)
    import layout as L
    for a, b, c, e, lo, hi, tag in L.SLABS:
        if hi > Z + .3 and lo < 4.5 and x0 < b and a < x1 and Y0 < e and c < Y1 + 6 and tag != "shellrail":
            d.rectangle([(c - Y0 + 4) * k, (x1 - b) * k, (e - Y0 + 4) * k, (x1 - a) * k], outline="#d02020", width=2)
    im.save(file)


if __name__ == "__main__":
    write(HERE.parents[1] / "Source" / "Eiland" / "IslandStoepPlan.inl")
    preview(HERE.parents[1] / "tmp" / "zee.png")
