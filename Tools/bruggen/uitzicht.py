"""The view points beside the country roads: a floor of flat stones with half a ring of wall round it, a bench made of half a trunk, and a painted board
with two holes: whoever stands behind it is the diver on the whale, or the knight and his dragon. x: where one looks, y to its right, z up from the floor."""
from basis import *

WIT, ROOD, BLAUW, GEEL_, HOUT, ZWART = "#f6f6f3", "#d8322b", "#2c6fd1", "#ffc72e", "#8a5a34", "#1b1d21"
R = 6.2                                                    # the ring; the wall itself stands from 6.0 to 6.44


def plek_():
    """The floor (its top at z = 0, 0.16 above the ground), the wall 0.95 high, two bowls with heather on its ends, the bench."""
    p = Part()
    rng = np.random.default_rng(23)
    p.lathe([(R + .30, -1.3), (R + .30, -.05), (R + .2, -.02), (.001, -.02)], "steenrond", "#7e776b", 40)
    r0 = 0.
    for ring, (r1, n) in enumerate(((.8, 1), (1.9, 7), (3.0, 11), (4.1, 15), (5.2, 19), (6.35, 23))):
        w = rng.uniform(.8, 1.2, n)
        a = np.concatenate([[0], np.cumsum(w / w.sum() * 2 * PI)]) + rng.uniform(0, 6)
        for i in range(n):
            g0, g1 = .03 / max(r0, .3), .03 / r1
            t0, t1 = np.linspace(a[i] + g0, a[i + 1] - g0, 4), np.linspace(a[i] + g1, a[i + 1] - g1, 5 if n > 1 else 26)
            q = np.stack([np.cos(t1) * (r1 - .03), np.sin(t1) * (r1 - .03)], 1)
            if n > 1:
                q = np.concatenate([q, np.stack([np.cos(t0) * (r0 + .03), np.sin(t0) * (r0 + .03)], 1)[::-1]])
            c = np.array(rgb("#b3aa9a")[:3]) * rng.uniform(.84, 1.1)
            p.plate(q, (), rng.uniform(-.006, .006), .06, "steenrond", (*np.clip(c, 0, 1), 1.))
        r0 = r1
    z = -.4
    for laag, h in enumerate((.42, .30, .27, .24)):        # the wall: bent stones, each a box turned on its place
        a, half = -math.radians(105), .235 - laag * .012
        while a < math.radians(105) - .01:
            b = min(math.radians(105), a + rng.uniform(.42, .85) / R)
            if math.radians(105) - b < .05:
                b = math.radians(105)
            m, w = (a + b) / 2, (b - a) * R / 2 - .012
            c = np.array(rgb("#a49d90")[:3]) * rng.uniform(.82, 1.12)
            q = Part().box(-half, half + rng.uniform(0, .03), -w, w, 0, h - .012, "steenrond", (*np.clip(c, 0, 1), 1.), .05)
            p.put(q, [(math.cos(m) * R, math.sin(m) * R, z)], m)
            a = b
        z += h
    for i in range(42):                                    # the mortar inside: without it the sea shines through every joint
        m = math.radians(-105 + 5 * (i + .5))
        p.put(Part().box(-.165, .165, -.275, .275, -.4, z - .02, "steenrond", "#6b655a", 0), [(math.cos(m) * R, math.sin(m) * R, 0)], m)
    n = 21
    for i in range(n):                                     # teak on top: warm to lean on
        m = math.radians(-105 + 210 * (i + .5) / n)
        w = math.radians(105) / n * R
        p.put(Part().box(-.26, .27, -w + .008, w - .008, 0, .075, "plank", tone("#c28b55", rng.uniform(.9, 1.1)), .02), [(math.cos(m) * R, math.sin(m) * R, z)], m)
    for s in (-1, 1):                                      # a stone bowl with heather on each end
        a = s * math.radians(108.5)
        c = np.array([math.cos(a) * R, math.sin(a) * R, 0])
        p.lathe([(.30, -.5), (.30, .30), (.22, .42), (.40, .80), (.44, .98), (.36, .98), (.34, .90), (.001, .90)], "steenrond", "#b9b2a4", 20, tuple(c))
        for i in range(34):
            b, r_ = rng.uniform(0, 2 * PI), .32 * math.sqrt(rng.uniform())
            t = c + [math.cos(b) * r_, math.sin(b) * r_, .90]
            u = t + [math.cos(b) * r_ * .5, math.sin(b) * r_ * .5, rng.uniform(.16, .30)]
            p.cyl(t, u, .012, "mos", "#5d7a3f", 5, .008)
            p.ball(u, (.035, .035, .06), "klei", ("#c26bb0", "#a653a0", "#e3a3cf")[i % 3], 7, 5)
    q = Part()                                             # the bench: half a trunk on two stones, looking along +x
    t = np.linspace(0, PI, 13)
    prof = np.concatenate([np.stack([np.cos(-t) * .30, np.sin(-t) * .27], 1)])
    q.sheet([[(x_, y, .47 + z_) for x_, z_ in prof] for y in (-1.25, 1.25)], "stam", HOUT, None, True, two=True)
    q.box(-.30, .30, -1.25, 1.25, .455, .475, "plank", "#dcb27c", .006)
    for y in (-1.25, 1.25):
        q.put(Part().plate(np.stack([prof[:, 0], prof[:, 1]], 1), (), 0, .02, "plank", "#dcb27c"), [(0, y - (.0 if y < 0 else -.02), .47)], R=STAND)
    for y in (-.8, .8):
        q.box(-.24, .24, y - .17, y + .17, -.05, .30, "steenrond", "#8f897d", .06)
    p.put(q, [(-2.6 + 2.4, 0, 0)])
    return p


def cirkel(x, z, r, n=22, rz=None):
    a = np.arange(n) / n * 2 * PI
    return np.stack([x + np.cos(a) * r, z + np.sin(a) * (rz or r)], 1)


GATEN = [cirkel(s * .62, 1.50, .17, 22, .20) for s in (-1, 1)]     # for the faces: his own is 1.5 m high


def vloeiend(pts, per=6):
    """A soft closed outline through these places."""
    P = np.asarray(pts, float)
    n = len(P)
    uit = []
    for i in range(n):
        a, b, c, d = P[i - 1], P[i], P[(i + 1) % n], P[(i + 2) % n]
        for t in np.arange(per) / per:
            uit.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(uit)


def vlak(p, pts, y, col, gat=None, mat="verf"):
    upright(p, np.asarray(pts, float), [] if gat is None else [GATEN[gat]], y, .02, mat, col)


def bord(teken, rand, kleur):
    """A board 2.9 wide on two legs, painted on its front (-y), with a frame of wood and two holes for faces."""
    def f():
        p = Part()
        upright(p, rand, GATEN, 0, .05, "verf", kleur)
        upright(p, rand, GATEN, .055, .03, "plankdonker", HOUT)
        v = np.concatenate([rand, rand[:1]])
        p.pipe(np.stack([v[:, 0], np.full(len(v), -.02), v[:, 1]], 1), .045, "stam", HOUT, 8)
        for s in (-1, 1):
            p.box(s * 1.0 - .06, s * 1.0 + .06, .0, .10, -.6, 2.0, "plankdonker", HOUT, .015)
            lat(p, (s * 1.0, .08, 1.1), (s * 1.0, .80, -.05), .08, .08, "plankdonker", HOUT)
        teken(p)
        for g in GATEN:
            v = np.concatenate([g, g[:1]])
            p.pipe(np.stack([v[:, 0], np.full(len(v), -.135), v[:, 1]], 1), .016, "verf", WIT, 8)
        return p
    return f


def walvis(p):
    """A blue whale that laughs with his face, and a diver who rides on its back with the face of somebody else."""
    vlak(p, cirkel(1.12, 1.92, .13, 20), -.060, "#ffd23f")
    romp = vloeiend([(1.22, .92), (.80, .98), (.42, 1.16), (.12, 1.56), (-.22, 1.92), (-.68, 2.02), (-1.14, 1.84), (-1.36, 1.36), (-1.30, .82), (-.92, .46), (-.20, .34), (.55, .48), (1.02, .72)])
    vlak(p, vloeiend([(1.10, .80), (1.22, 1.08), (1.10, 1.36), (.92, 1.44), (1.16, 1.42), (1.27, 1.30), (1.34, 1.46), (1.42, 1.50), (1.40, 1.26), (1.32, 1.02), (1.28, .84)], 4), -.066, "#2f6fb5")
    vlak(p, romp, -.075, "#2f6fb5", 0)
    vlak(p, vloeiend([(-1.27, .98), (-1.02, 1.02), (-.55, .96), (.10, .74), (.62, .62), (.20, .44), (-.40, .38), (-.92, .48), (-1.18, .72)]), -.090, "#e9f3f8")
    for i in range(6):
        x = -1.02 + i * .22
        p.pipe([(x, -.112, .93 - i * .055), (x + .10, -.112, .50 - .012 * i)], .010, "verf", "#a9c8dc", 5)
    vlak(p, vloeiend([(-.10, .92), (.16, .86), (.34, .52), (.18, .56), (-.02, .74)], 4), -.105, "#25598f")
    for s in (-1, 1):                                      # red cheeks beside his face
        vlak(p, cirkel(-.62 + s * .31, 1.34, .075, 14), -.105, "#f29ab8")
    for k in (-1, 0, 1):                                   # the spout
        p.pipe([(-.20, -.07, 1.86), (-.18 + k * .05, -.07, 2.04), (-.16 + k * .20, -.07, 2.10 - .06 * abs(k)), (-.15 + k * .27, -.07, 1.98)], .026, "verf", WIT, 7)
    # The diver: yellow suit, a brass helmet, one hand up.
    vlak(p, vloeiend([(.40, 1.26), (.62, 1.30), (.84, 1.26), (.94, 1.00), (.86, .80), (.62, .74), (.38, .84), (.30, 1.06)], 4), -.095, "#ffb52e")
    p.pipe([(.84, -.11, 1.16), (1.02, -.11, 1.24), (1.06, -.11, 1.50)], .055, "verf", "#ffb52e", 8)
    p.ball((1.06, -.11, 1.56), (.07, .04, .08), "verf", ROOD, 12, 8)
    p.pipe([(.44, -.11, 1.10), (.32, -.11, .98), (.24, -.11, 1.06)], .055, "verf", "#ffb52e", 8)
    vlak(p, cirkel(.62, 1.52, .30, 30, .33), -.115, "#e0a72c", 1)
    for a in range(8):
        p.ball((.62 + math.cos(a * PI / 4) * .255, -.14, 1.52 + math.sin(a * PI / 4) * .285), .022, "goud", WHITE, 8, 6)
    for i in range(6):                                     # waves in front
        c = -1.42 + i * .474
        vlak(p, vloeiend([(c, .07), (c + .237, .07), (c + .474, .07), (c + .474, .26), (c + .30, .42), (c + .16, .44), (c + .02, .28)], 4), -.125, ("#37a6dd", "#5fc0ea")[i % 2])
    for x, z, r in ((-1.18, 2.0 - .62, .0), (.18, .60, .035), (.30, .74, .025), (1.24, .56, .04)):
        if r:
            p.pipe(np.stack([x + np.cos(np.linspace(0, 2 * PI, 13)) * r, np.full(13, -.13), z + np.sin(np.linspace(0, 2 * PI, 13)) * r], 1), .007, "verf", WIT, 5)


def draak(p):
    """A knight and his dragon, arm in arm. The faces of the two who stand behind it make them look alike."""
    vlak(p, [(-1.40, .06), (1.40, .06), (1.40, .62), (.70, .78), (-.20, .60), (-1.40, .80)], -.056, "#8ccf6a")
    for x, h in ((-.06, 1.06), (.12, 1.34), (.30, 1.06)):          # a castle far away
        vlak(p, [(x - .10, .62), (x + .10, .62), (x + .10, h), (x - .10, h)], -.060, "#cdb7e6")
        vlak(p, [(x - .13, h), (x + .13, h), (x, h + .24)], -.064, "#9a6fd0")
    # The dragon.
    vlak(p, vloeiend([(.98, 1.02), (1.10, 1.52), (1.38, 1.84), (1.36, 1.46), (1.43, 1.20), (1.32, 1.02), (1.36, .82), (1.10, .78)], 4), -.068, "#2f8f3f")
    vlak(p, vloeiend([(.40, 1.24), (.62, 1.32), (.86, 1.24), (1.08, .90), (1.10, .48), (.92, .24), (.62, .20), (.34, .24), (.16, .48), (.18, .90)]), -.080, "#4bb457")
    vlak(p, vloeiend([(.62, 1.16), (.80, .98), (.86, .60), (.76, .32), (.62, .28), (.48, .32), (.38, .60), (.44, .98)]), -.095, "#fbe7a0")
    for i in range(5):
        w = (.15, .20, .22, .21, .15)[i]
        p.pipe([(.62 - w, -.117, .96 - i * .15), (.62, -.117, .93 - i * .15), (.62 + w, -.117, .96 - i * .15)], .009, "verf", "#dcb85a", 5)
    for s in (-1, 1):
        vlak(p, vloeiend([(.62 + s * .14, 1.74), (.62 + s * .30, 1.66), (.62 + s * .40, 2.02), (.62 + s * .24, 1.92)], 4), -.085, "#fbe7a0")
        vlak(p, vloeiend([(.62 + s * .28, 1.60), (.62 + s * .52, 1.70), (.62 + s * .46, 1.50), (.62 + s * .30, 1.40)], 4), -.090, "#2f8f3f")
        vlak(p, cirkel(.62 + s * .26, .20, .15, 16, .09), -.110, "#2f8f3f")
    vlak(p, vloeiend([(.62, 1.88), (.86, 1.78), (.98, 1.50), (.90, 1.26), (.62, 1.16), (.34, 1.26), (.26, 1.50), (.38, 1.78)]), -.105, "#4bb457", 1)
    for s in (-1, 1):
        vlak(p, cirkel(.62 + s * .07, 1.235, .022, 10), -.120, "#1f6b2c")
    # The knight.
    vlak(p, vloeiend([(-.98, 1.10), (-1.10, .60), (-1.30, .30), (-.90, .24), (-.40, .24), (-.10, .34), (-.24, .66), (-.30, 1.10)], 5), -.070, ROOD)
    vlak(p, [(-.92, 1.24), (-.32, 1.24), (-.28, .52), (-.36, .20), (-.56, .20), (-.62, .46), (-.68, .20), (-.88, .20), (-.96, .52)], -.085, "#c9d1d8")
    vlak(p, [(-.84, 1.16), (-.40, 1.16), (-.38, .60), (-.62, .50), (-.86, .60)], -.100, "#2f6fd1")
    ster = [((.17 if i % 2 == 0 else .075) * math.sin(i * PI / 5) - .62, (.17 if i % 2 == 0 else .075) * math.cos(i * PI / 5) + .86) for i in range(10)]
    vlak(p, ster, -.115, GEEL_)
    p.pipe([(-.34, -.12, 1.12), (-.10, -.12, .98), (.14, -.12, 1.08), (.30, -.12, 1.02)], .055, "staal", "#c9d1d8", 8)      # his arm round the dragon
    p.pipe([(-.90, -.12, 1.10), (-1.14, -.12, 1.02), (-1.20, -.12, 1.30)], .055, "staal", "#c9d1d8", 8)
    vlak(p, [(-1.20, 1.24), (-1.09, 1.52), (-1.31, 1.52)], -.128, "#d9a05a")            # no sword: he has an ice cream
    for x, z, r, c in ((-1.265, 1.57, .085, "#ff9fb5"), (-1.135, 1.57, .085, "#fff2c9"), (-1.20, 1.68, .090, "#8a5a3a")):
        vlak(p, cirkel(x, z, r, 16), -.140, c)
    p.ball((-1.20, -.15, 1.79), (.035, .02, .035), "gloss", ROOD, 10, 6)
    for k in (-1, 0, 1):
        vlak(p, vloeiend([(-.66 + k * .04, 1.84), (-.58 + k * .04, 1.84), (-.56 + k * .13, 2.02), (-.62 + k * .15, 2.11 - .03 * abs(k)), (-.70 + k * .11, 2.00)], 4), -.080 - .006 * k, ROOD)
    vlak(p, vloeiend([(-.62, 1.90), (-.40, 1.82), (-.29, 1.56), (-.32, 1.24), (-.62, 1.16), (-.92, 1.24), (-.95, 1.56), (-.84, 1.82)]), -.105, "#c9d1d8", 0)
    for s in (-1, 1):
        for z in (1.32, 1.70):
            p.ball((-.62 + s * .24, -.128, z), .020, "goud", WHITE, 8, 6)


def golf():
    """The outline of a board: a flat foot, a round top."""
    t = np.linspace(0, PI, 17)
    return np.concatenate([[(-1.45, .04), (1.45, .04)], np.stack([np.cos(t) * 1.45, 1.55 + np.sin(t) * .62], 1)])


DELEN = dict(Uitzicht=plek_, BordWalvis=bord(walvis, golf(), "#a9dcf2"), BordDraak=bord(draak, golf(), "#ffe3a3"))
