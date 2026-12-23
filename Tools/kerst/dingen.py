"""Presents, the snowman, sugar sticks, a nutcracker, the gingerbread house and the stalls of the Christmas market."""
from basis import *


def cadeaus(P):
    """Four presents, about half a metre: under trees, on roofs, below a parachute."""
    P["Pakje1"].merge(pakje(.52, .52, .42, RED, GOLD, 1, 1))
    P["Pakje2"].merge(pakje(.44, .44, .56, GREEN, RED, 2, 2))
    P["Pakje3"].merge(pakje(.66, .46, .30, BLUE, "#f4f6ff", 1, 3))
    P["Pakje4"].merge(pakje(.40, .40, .40, GOLD, "#c81e63", 0, 4))
    # A heap of them, with a bear on top of it.
    p, r = P["Berg"], rng(12)
    kinds = [P["Pakje%d" % k] for k in (1, 2, 3, 4)]
    for a, d, z, s, k in ((.1, .62, 0, 1.25, 0), (1.5, .66, 0, 1.15, 1), (2.7, .60, 0, 1.3, 2), (3.9, .66, 0, 1.1, 3), (5.2, .62, 0, 1.2, 0), (0, 0, 0, 1.6, 1), (.7, .30, .72, 1.0, 2), (2.8, .32, .60, 1.0, 3), (4.9, .30, .62, .9, 1)):
        p.put(kinds[k], [(math.cos(a) * d, math.sin(a) * d, z)], yaw=a * 1.7, scale=s)
    beer(p, (.02, .0, 1.02), .62, .4)


def beer(p, at, s=1.0, yaw=0., col="#b07a45"):
    """A teddy bear that sits, looking along +x."""
    q = Part()
    light = "#ecd3a4"
    for c, r, k in (((0, 0, .30), (.24, .25, .30), col), ((.02, 0, .74), (.22, .235, .21), col), ((.20, 0, .69), (.10, .105, .085), light), ((.16, 0, .30), (.12, .17, .21), light)): ell(q, c, r, k, "fabric", 18, 12)
    for e in (-1, 1):
        ell(q, (-.01, e * .18, .92), (.05, .085, .085), col, "fabric"); ell(q, (.03, e * .18, .92), (.03, .052, .052), light, "fabric")
        ell(q, (.10, e * .27, .42), (.11, .075, .17), col, "fabric"); ell(q, (.28, e * .19, .10), (.21, .10, .10), col, "fabric"); ell(q, (.475, e * .19, .11), (.02, .065, .065), light, "fabric")
        ell(q, (.205, e * .085, .79), (.018, .024, .028), "#15110f")
    ell(q, (.295, 0, .725), (.025, .036, .026), "#241a15")
    bow(q, (.22, 0, .545), .13, RED, R=np.array([[0, 1.0, 0], [-1, 0, 0], [0, 0, 1]]))
    p.put(q, [at], yaw=yaw, scale=s)


def parachute(P):
    """Red and white, a metre eighty across; the present hangs at 0, the cloth starts at 1.55."""
    p = P["Parachute"]
    n, R, z0 = 12, .92, 1.55
    f = np.linspace(0, 1, 10)
    for g in range(n):
        a = np.linspace(0, 1, 5) * 2 * PI / n + 2 * PI * g / n
        k = np.cos((a - a[2]) * n / 2)
        G = np.stack([np.stack([np.cos(a) * R * math.sin(v * PI * .52) * (1 + .03 * k * v), np.sin(a) * R * math.sin(v * PI * .52) * (1 + .03 * k * v), z0 + .66 * math.cos(v * PI * .52) - .07 * (1 - k) * v], 1) for v in f])
        p.sheet(G, "fabric", RED if g % 2 else WHITE_, two=True)
    a = 2 * PI * np.arange(n) / n
    rim = np.stack([np.cos(a) * R, np.sin(a) * R, np.full(n, z0 - .08)], 1)
    p.cyls(rim, np.stack([np.cos(a) * .05, np.sin(a) * .05, np.full(n, .55)], 1), .005, "rubber", "#e9e4d8", 3, caps=False)


def sneeuwpop(P):
    """A snowman of a metre ninety, looking along +x, and his hat apart: it can fly off."""
    p, r = P["Sneeuwpop"], rng(6)

    def lump(c, R, seed):
        q = Part()
        n, m = 40, 22
        a, t = np.meshgrid(np.arange(n) / n * 2 * PI, np.linspace(-PI / 2, PI / 2, m), indexing="xy")
        w = 1 + .020 * np.sin(a * 3 + seed) * np.cos(t * 2) + .014 * np.sin(a * 7 + t * 5 + seed * 2)
        x = np.stack([np.cos(a) * np.maximum(1e-4, np.cos(t)) * R[0] * w, np.sin(a) * np.maximum(1e-4, np.cos(t)) * R[0] * w, np.sin(t) * R[1] * w], 2)
        q.sheet(x, "snow", SNOW, closed_v=True, flip=True)
        p.put(q, [c])
    lump((0, 0, .46), (.60, .50), 1.0); lump((.01, 0, 1.12), (.43, .38), 2.4); lump((.02, 0, 1.60), (.29, .275), 4.1)
    p.lathe([(.80, 0), (.72, .05), (.55, .12), (0, .17)], "snow", SNOW, 36)
    p.lathe([(.052, 0), (.045, .10), (.028, .24), (.004, .36)], "gloss", "#f4781c", 12, hard=80) if False else p.cyl((.27, 0, 1.60), (.64, .02, 1.57), .052, "gloss", "#f4781c", 14, r2=.007)
    for e in (-1, 1):
        ell(p, (.265, e * .10, 1.70), (.024, .034, .040), "#15171c")
    for k in range(7):
        a = (k - 3) * .24
        ell(p, (.272 - .03 * abs(math.sin(a)), math.sin(a) * .16, 1.505 + .052 * (1 - math.cos(a)) * 3), (.018, .021, .021), "#15171c", seg=10, rows=6)
    for z, x in ((1.27, .385), (1.10, .432), (.93, .40)): ell(p, (x, 0, z), (.026, .036, .036), "#15171c", seg=12, rows=7)
    a = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe(np.stack([.02 + np.cos(a) * .262, np.sin(a) * .262, 1.375 + .012 * np.sin(a * 3)], 1), .062, "fabric", RED, 10, loop=True)
    for k, (y, x, l) in enumerate(((.15, .30, .50), (.23, .24, .42))):
        G = np.array([[(x + .05 * math.sin(t * 3) + .10 * t, y + w * .20 - .03 * t, 1.36 - l * t) for w in (-.5, .5)] for t in np.linspace(0, 1, 7)])
        p.sheet(G, "fabric", tone(RED, .92), two=True)
        for w in np.linspace(-.42, .42, 5): p.cyl((G[-1][0][0], y + w * .20 - .03, 1.36 - l), (G[-1][0][0] + .01, y + w * .21 - .03, 1.36 - l - .07), .008, "fabric", WHITE_, 5)
    for e, up in ((-1, .34), (1, .52)):
        q = [(0, e * .36, 1.18), (.05, e * .66, 1.26 + up * .3), (.07, e * .92, 1.22 + up)]
        p.pipe(curve(q, 9), .021, "bark", "#5a3a20", 6)
        for d in ((.05, .10), (-.08, .16), (.12, .02)): p.cyl(q[2], (q[2][0] + d[0], q[2][1] + e * .10, q[2][2] + d[1]), .014, "bark", "#5a3a20", 5, r2=.008)
    h = P["Hoed"]
    h.lathe([(.0, 0), (.345, 0), (.355, .012), (.345, .028), (.215, .034), (.200, .33), (.206, .36), (.19, .372), (0, .376)], "fabric", "#1c1f27", 28)
    h.lathe([(.217, .036), (.222, .046), (.219, .096), (.213, .104)], "fabric", RED, 28)


def snoep(P):
    p = P["Snoepstok"]                                              # two metres sixty, the crook towards +x
    t = np.linspace(0, 1, 46)
    path = [(0, 0, 0), (0, 0, 1.0), (0, 0, 1.9)] + [(.42 - .42 * math.cos(a), 0, 2.0 + .42 * math.sin(a)) for a in np.linspace(.1, PI, 12)] + [(.84, 0, 1.75)]
    q = np.asarray(path)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    s = np.linspace(0, L[-1], 130)
    stroke(p, np.stack([np.interp(s, L, q[:, k]) for k in range(3)], 1), .13, turns=1.9, seg=28)
    bow(p, (0, .16, 1.35), .36, GREEN); bow(p, (0, -.16, 1.35), .36, GREEN, R=np.diag([-1.0, -1, 1]))
    p.lathe([(.44, 0), (.40, .09), (.20, .16)], "dek", SNOW, 24)


def notenkraker(P):
    """A wooden soldier who guards the market, three metres sixty, looking along +x. He stands to attention and smiles."""
    p = P["Notenkraker"]
    p.lathe([(.82, 0), (.86, .06), (.84, .30), (.76, .36), (0, .36)], "gloss", GREEN, 32); p.lathe([(.85, .12), (.885, .15), (.885, .22), (.85, .25)], "gloss", GOLD, 32)
    z = .36
    for e in (-1, 1):
        p.box(-.16, .34, e * .27 - .17, e * .27 + .17, z, z + .20, "gloss", "#15171c", .05)
        p.cyl((0, e * .27, z + .12), (0, e * .27, z + .62), .165, "gloss", "#15171c", 20)
        p.cyl((0, e * .27, z + .62), (0, e * .27, z + 1.12), .150, "gloss", WHITE_, 20)
        p.lathe([(.17, z + .60), (.185, z + .62), (.185, z + .67), (.17, z + .69)], "gloss", GOLD, 20, at=(0, e * .27, 0))
    p.lathe([(.44, z + 1.08), (.50, z + 1.12), (.44, z + 1.30), (.40, z + 1.42), (.47, z + 1.88), (.40, z + 1.98), (.0, z + 2.0)], "gloss", RED, 32, squash=1.12)
    p.lathe([(.425, z + 1.36), (.45, z + 1.38), (.45, z + 1.46), (.425, z + 1.48)], "gloss", "#15171c", 32, squash=1.12)
    p.box(.40, .49, -.09, .09, z + 1.33, z + 1.51, "gloss", GOLD, .02)
    for k in range(3):
        for e in (-1, 1): p.ball((.40 + .015 * k, e * .15, z + 1.60 + k * .13), .038, "gloss", GOLD, 12, 8)
        p.box(.40 + .012 * k, .435 + .015 * k, -.15, .15, z + 1.585 + k * .13, z + 1.615 + k * .13, "gloss", GOLD, .005)
    for e in (-1, 1):
        p.cyl((0, e * .62, z + 1.80), (.03, e * .68, z + 1.20), .115, "gloss", RED, 18); p.cyl((.03, e * .68, z + 1.28), (.03, e * .68, z + 1.10), .125, "gloss", GOLD, 18)
        p.ball((.03, e * .68, z + 1.02), .115, "gloss", "#f6d2b4", 16, 10)
        p.lathe([(.0, -.06), (.24, -.05), (.25, .01), (.10, .10), (0, .11)], "gloss", GOLD, 24, at=(0, e * .60, z + 1.88))
        for k in range(12):
            a = 2 * PI * k / 12
            p.cyl((math.cos(a) * .22, e * .60 + math.sin(a) * .22, z + 1.86), (math.cos(a) * .235, e * .60 + math.sin(a) * .235, z + 1.72), .022, "gloss", GOLD, 6)
    y0 = z + 2.0
    p.cyl((0, 0, y0 - .02), (0, 0, y0 + .56), .34, "gloss", "#f6d2b4", 32)
    p.box(.20, .36, -.19, .19, y0 + .06, y0 + .24, "gloss", "#7a1a17", .02)
    p.box(.30, .378, -.17, .17, y0 + .145, y0 + .225, "gloss", WHITE_, .008)
    for k in range(5): p.box(.375, .381, -.137 + k * .068, -.131 + k * .068, y0 + .148, y0 + .222, "gloss", "#c9c2b4", 0)
    for e in (-1, 1):                                             # a moustache, and brows that are kind
        p.pipe(curve([(.36, e * .02, y0 + .29), (.37, e * .12, y0 + .275), (.33, e * .23, y0 + .30), (.27, e * .30, y0 + .36)], 9), .034, "gloss", WHITE_, 10)
        ell(p, (.318, e * .13, y0 + .42), (.035, .062, .070), WHITE_); ell(p, (.348, e * .13, y0 + .415), (.012, .034, .042), "#1b4c94"); ell(p, (.357, e * .13, y0 + .415), (.008, .018, .022), "#101216")
        p.pipe(curve([(.33, e * .05, y0 + .52), (.335, e * .13, y0 + .545), (.30, e * .21, y0 + .515)], 7), .017, "gloss", WHITE_, 8)
        ell(p, (.31, e * .235, y0 + .33), (.03, .055, .05), "#f0937c")
        for k in range(5): ell(p, (-.02 + .05 * k - .10, e * .335, y0 + .06 + .09 * (k % 3)), (.09, .06, .11), WHITE_, "fabric", 12, 8)
    ell(p, (.36, 0, y0 + .36), (.055, .05, .055), "#ee8f70")
    for k in range(7):                                            # the beard: a fan of white locks
        a = (k - 3) * .30
        p.pipe(curve([(.30 * math.cos(a), .31 * math.sin(a), y0 + .06), (.36 * math.cos(a), .33 * math.sin(a), y0 - .10), (.34 * math.cos(a * .7), .25 * math.sin(a), y0 - .32 + .06 * abs(k - 3))], 7), .062, "fabric", WHITE_, 9)
    p.lathe([(.36, y0 + .56), (.375, y0 + .58), (.375, y0 + .66), (.355, y0 + .68), (.335, y0 + .70), (.37, y0 + 1.18), (.34, y0 + 1.21), (0, y0 + 1.22)], "gloss", "#15171c", 32)
    p.lathe([(.366, y0 + .575), (.383, y0 + .59), (.383, y0 + .65), (.366, y0 + .665)], "gloss", GOLD, 32)
    star3(p, (.375, 0, y0 + .92), .15, .035, "gloss", GOLD, R=np.array([[0, 1.0, 0], [1, 0, 0], [0, 0, 1]]))
    p.lathe([(.0, y0 + 1.21), (.07, y0 + 1.23), (.10, y0 + 1.36), (.06, y0 + 1.52), (0, y0 + 1.56)], "fabric", RED, 14, at=(.12, 0, 0))
    # A drum on his belly side: no, a sugar stick over his shoulder instead of a sword.
    stroke(p, np.linspace((.12, .70, z + .98), (-.10, .80, z + 2.62), 34), .045, turns=4.5, seg=12)


def peperkoek(P):
    """The gingerbread house, five metres wide: icing, sweets, sugar sticks. The door (+x) is as high as he is, and lights are on."""
    p, r = P["Peperkoek"], rng(15)
    B, I = "#a9632c", "#fff8ee"
    W, D, H, T = 4.6, 3.8, 2.5, 4.7                                 # wide (y), deep (x), wall, ridge
    p.box(-D / 2, D / 2, -W / 2, W / 2, 0, H, "rubber", B, .06)
    for e in (-1, 1):
        q = upright(Part(), [(-W / 2, H - .02), (W / 2, H - .02), (0, T - .10)], (), 0, .16, "rubber", B)
        p.put(q, [(e * (D / 2 - (.0 if e > 0 else .16)), 0, 0)], R=np.array([[0, 1.0, 0], [1, 0, 0], [0, 0, 1]]))
    sl = math.atan2(T - H, W / 2)
    n = np.array([0, 0, 1.0])
    for e in (-1, 1):
        # Roof plates of biscuit with round tiles in three colours and icing that drips from the edge.
        a, b = np.array([0, 0, T + .02]), np.array([0, e * (W / 2 + .45), H - .43])
        d = unit(b - a)
        up = unit(np.array([0, e * math.sin(sl), math.cos(sl)]))
        L = np.linalg.norm(b - a)
        M = np.stack([np.array([1.0, 0, 0]), d, up], 1)
        q = Part().box(-D / 2 - .42, D / 2 + .42, 0, L, -.10, .10, "rubber", tone(B, .82), .05)
        p.put(q, [a], R=M)
        cols = ("#ff7fb4", "#ffd85a", "#7fd6ff", "#a6e36a", "#ff9c55")
        pts, cs = [], []
        for i in range(8):
            for j in range(11):
                pts.append(a + d * (.26 + i * (L - .36) / 7.4) + np.array([-D / 2 - .22 + (j + .5 * (i % 2)) * .44, 0, 0]) + up * .10); cs.append(rgb(cols[(i * 2 + j) % 5])[:3])
        disc = Part().lathe([(.20, -.02), (.205, .04), (.17, .085), (0, .10)], "gloss", WHITE_, 14)
        ok = [k for k, v in enumerate(pts) if abs(v[0]) < D / 2 + .30]
        p.put(disc, np.array(pts)[ok], R=np.stack([np.array([1.0, 0, 0]), d, up], 1), tint={"gloss": np.array(cs)[ok]})
        x = np.linspace(-D / 2 - .42, D / 2 + .42, 40)
        for k in range(15):
            xx, l = -D / 2 - .30 + k * (D + .6) / 14, .16 + .16 * abs(math.sin(k * 2.7))
            c = b + [xx, 0, .02]
            ell(p, c + [0, e * .04, -l * .5], (.13, .07, l), I, "gloss", 12, 8)
        p.cyl(b + [-D / 2 - .44, e * .02, .06], b + [D / 2 + .44, e * .02, .06], .10, "gloss", I, 12)
        for s in (-1, 1):                                            # the edges of the gables
            for k in range(14):
                f = (k + .5) / 14
                ell(p, a + (b - a) * f + [s * (D / 2 + .44), 0, -.02], (.08, .13, .10), I, "gloss", 10, 7)
    p.cyl((-D / 2 - .5, 0, T + .08), (D / 2 + .5, 0, T + .08), .13, "gloss", I, 14)
    for k in range(9): p.ball((-D / 2 - .2 + k * (D + .4) / 8, 0, T + .27), .13, "gloss", (RED, "#6ed16a", "#ffd23e", "#ff7fb4")[k % 4], 14, 9)
    # The front: a round door, windows of sugar, sweets round them.
    f = D / 2
    door = [(-.62, 0), (.62, 0), (.62, 1.35)] + [(math.cos(t) * .62, 1.35 + math.sin(t) * .62) for t in np.linspace(.15, PI - .15, 12)] + [(-.62, 1.35)]
    F = np.array([[0, 1.0, 0], [1, 0, 0], [0, 0, 1]])
    p.put(upright(Part(), door, (), 0, .10, "gloss", "#6d3515"), [(f + .06, 0, .02)], R=F)
    rim = np.array([(f + .07, y, z + .02) for y, z in door])
    for k, q in enumerate(line_points(np.array(door), .20)): p.ball((f + .08, q[0] * 1.06, q[1] + .04), .075, "gloss", (WHITE_, RED)[k % 2], 12, 8) if q[1] > .05 else None
    p.ball((f + .13, .42, 1.05), .07, "gloss", GOLD, 12, 8)
    star3(p, (f + .10, 0, 1.45), .24, .05, "gloss", "#ffd85a", R=F)
    for e in (-1, 1):
        y = e * 1.52
        p.box(f - .02, f + .05, y - .46, y + .46, 1.05, 1.90, "bulb", rgb("#ffb347"), .02)
        for k in range(3): p.box(f + .05, f + .09, y - .49 + k * .46, y - .43 + k * .46, 1.02, 1.93, "gloss", I, .02)
        for k in range(3): p.box(f + .05, f + .09, y - .49, y + .49, 1.02 + k * .425, 1.08 + k * .425, "gloss", I, .02)
        for k in range(8): p.ball((f + .06, y - .56 + k * .16, 2.06), .07, "gloss", ("#ff7fb4", "#7fd6ff", "#ffd85a")[k % 3], 12, 8)
        ell(p, (f + .10, y, .93), (.12, .60, .10), I, "gloss", 16, 8)
        stroke(p, np.linspace((f + .16, e * 2.32, 0), (f + .16, e * 2.32, 2.45), 40), .10, turns=2.4, seg=16)
        stroke(p, np.linspace((-f - .10, e * 2.32, 0), (-f - .10, e * 2.32, 2.45), 40), .10, turns=2.4, seg=16)
        for k in range(3):                                           # windows in the sides
            x = -1.1 + 1.1 * k
            p.box(x - .30, x + .30, e * (W / 2 - .02), e * (W / 2 + .05), 1.05, 1.80, "bulb", rgb("#ffb347"), .02)
            p.box(x - .03, x + .03, e * (W / 2 + .03), e * (W / 2 + .09), 1.02, 1.83, "gloss", I, .02); p.box(x - .33, x + .33, e * (W / 2 + .03), e * (W / 2 + .09), 1.40, 1.46, "gloss", I, .02)
            for q in range(6): p.ball((x - .42 + .168 * q, e * (W / 2 + .04), .82), .06, "gloss", (RED, "#6ed16a")[q % 2], 10, 7)
    for k in range(16):                                              # gumdrops along the foot
        a = 2 * PI * k / 16
        x, y = max(-1, min(1, math.cos(a) * 1.35)) * (D / 2 + .42), max(-1, min(1, math.sin(a) * 1.35)) * (W / 2 + .42)
        if x > D / 2 and abs(y) < 1.0: continue
        p.lathe([(.22, 0), (.235, .08), (.19, .24), (.09, .33), (0, .35)], "gloss", ("#ff5a6e", "#6ed16a", "#ffd23e", "#7fb4ff", "#c98bff")[k % 5], 16, at=(x, y, 0))
    # A chimney of sugar cubes with a sugar stick on it, a heart in the gable.
    p.box(-1.05, -.45, .75, 1.35, 3.0, 4.75, "gloss", I, .05)
    for k in range(4): p.box(-1.09, -.41, .71, 1.39, 3.45 + k * .38, 3.53 + k * .38, "gloss", "#ff9cc0", .02)
    ell(p, (-.75, 1.05, 4.80), (.42, .42, .14), I, "gloss", 18, 8)
    for e in (-1, 1): ell(p, (f + .06, e * .16, 3.55), (.06, .20, .20), RED)
    p.put(upright(Part(), [(-.335, 3.47), (0, 3.08), (.335, 3.47), (0, 3.62)], (), 0, .10, "gloss", RED), [(f + .10, 0, 0)], R=F)


GOODS = (("WARME CHOCO", RED), ("OLIEBOLLEN", GREEN), ("KERSTBALLEN", BLUE), ("SPEELGOED", "#b9246b"))


def kramen(P):
    """Four stalls of the market: a wooden cabin, three metres twenty wide, its counter towards +y. The keeper stands behind it at y = -.35."""
    for no, (word, col) in enumerate(GOODS):
        p, r = P["Kraam%d" % (no + 1)], rng(30 + no)
        W, D = 3.2, 2.1
        y0, y1 = -D / 2, D / 2
        for k in range(8):                                         # boards at the back, sides
            z = k * .30
            p.box(-W / 2, W / 2, y0, y0 + .05, z, z + .285, "wood", tone(WOOD, 1 + .06 * math.sin(k * 2.1 + no)), .012)
            for e in (-1, 1): p.box(e * W / 2 - .025, e * W / 2 + .025, y0, y1 - .30, z, z + .285, "wood", tone(WOOD, .94 + .06 * math.sin(k * 1.7)), .012)
        for k in range(12):                                         # the front below the counter
            x = -W / 2 + .02 + k * (W - .04) / 12
            p.box(x, x + (W - .04) / 12 - .012, y1 - .30, y1 - .25, 0, .92, "wood", tone(col, .92 + .08 * (k % 2)), .012)
        p.box(-W / 2 - .06, W / 2 + .06, y1 - .62, y1 - .10, .92, .985, "wood", LIGHTWOOD, .02)
        for e in (-1, 1):
            p.box(e * W / 2 - .06, e * W / 2 + .06, y1 - .33, y1 - .21, 0, 2.42, "wood", DARKWOOD, .015); p.box(e * W / 2 - .06, e * W / 2 + .06, y0 - .02, y0 + .10, 0, 2.42, "wood", DARKWOOD, .015)
        # A pointed roof with snow on it, edges cut in waves.
        T, H = 3.35, 2.40
        for e in (-1, 1):
            a, b = np.array([0, 0, T]), np.array([e * (W / 2 + .38), 0, H - .20])
            d = unit(b - a); L = np.linalg.norm(b - a)
            up = unit(np.array([-d[2] * e, 0, d[0] * e])) if e > 0 else unit(np.array([d[2], 0, -d[0]]))
            if up[2] < 0: up = -up
            M = np.stack([d, np.cross(up, d), up], 1)
            p.put(Part().box(0, L, -D / 2 - .30, D / 2 + .34, -.035, .035, "wood", DARKWOOD, .012), [a], R=M)
            q = Part(); snowlump(q, (0.02, -D / 2 - .28, .036), (L - .02, D / 2 + .32, .036), no, "dek", .13, 16); p.put(q, [a], R=M)
        front = [(-W / 2 - .02, H - .02), (W / 2 + .02, H - .02), (0, T - .06)]
        upright(p, front, (), y1 - .22, .05, "wood", tone(WOOD, 1.05)); upright(p, front, (), y0 + .08, .05, "wood", WOOD)
        for e in (-1, 1): p.cyl((0, y1 + .33, T - .02), (e * (W / 2 + .38), y1 + .33, H - .22), .05, "wood", WHITE_, 10)
        # The board with its name, little lights along the edge, a garland, a star.
        p.box(-W / 2 + .05, W / 2 - .05, y1 - .20, y1 - .12, H - .32, H + .10, "gloss", col, .03)
        words(p, word, 0, y1 - .12, H - .11, .30, WHITE_, .05, "glowpaint", .8, wide=W - .5)
        for e in (-1, 1): bulbrow(p, np.linspace((0, y1 + .39, T + .02), (e * (W / 2 + .38), y1 + .39, H - .18), 13)[1:], .032, (LIGHTS[(no + 1) % 5], WARM))
        star3(p, (0, y1 + .40, T + .16), .22, .06, "bulb", "#ffd873")
        for k in range(26):
            x = -W / 2 + (k + .5) * W / 26
            t = unit(np.array([(-1) ** k * .9, .4, r.uniform(-.7, .1)])); up = unit(np.array([0, .8, .6]) - t * float(np.dot(t, [0, .8, .6])))
            p.put(frond(k % 4, 5, 4), [(x, y1 - .10, .90 - .10 * abs(math.sin(x * PI / (W / 3))))], R=np.stack([t, np.cross(up, t), up], 1), scale=.24)
        p.ball((0, y1 - .55, 2.20), .10, "lamp", rgb("#ffd9a0"), 14, 9); p.cyl((0, y1 - .55, 2.28), (0, y1 - .55, 2.9), .008, "rubber", IRON, 4)
        cy, cz = y1 - .36, .985
        if no == 0:                                                 # hot chocolate: a copper kettle, mugs with cream, a heap of biscuits
            p.lathe([(.16, 0), (.21, .05), (.23, .20), (.20, .34), (.10, .40), (.10, .43), (.0, .45)], "steel", "#c8743a", 24, at=(-1.05, cy, cz)); p.ball((-1.05, cy, cz + .48), .035, "gloss", "#231a15", 10, 7)
            p.pipe(curve([(-.85, cy, cz + .16), (-.72, cy, cz + .22), (-.68, cy, cz + .34)], 7), .022, "steel", "#c8743a", 8)
            for k in range(7):
                x, y = -.48 + .19 * k, cy + (.10 if k % 2 else -.06)
                p.lathe([(.050, 0), (.056, .01), (.056, .11), (.050, .11), (.048, .02)], "gloss", (RED, WHITE_, GREEN)[k % 3], 16, at=(x, y, cz))
                ell(p, (x, y, cz + .112), (.050, .050, .032), "#fff7ea", "gloss", 12, 7); p.pipe([(x + .05, y, cz + .09), (x + .088, y, cz + .07), (x + .05, y, cz + .03)], .009, "gloss", WHITE_, 6)
            for k in range(22): p.cyl((1.05 + r.uniform(-.17, .17), cy + r.uniform(-.13, .13), cz + .02 + .012 * k * .7), (1.05, cy, cz + .03 + .012 * k * .7), .058, "rubber", "#c98a45", 12) if False else p.lathe([(.055, 0), (.058, .008), (.052, .018), (0, .020)], "rubber", ("#c98a45", "#8a5226")[k % 2], 12, at=(1.05 + r.uniform(-.17, .17), cy + r.uniform(-.13, .13), cz + .009 * k))
        elif no == 1:                                               # doughnut balls with sugar, in three trays
            for t in range(3):
                x = -.95 + t * .95
                p.box(x - .40, x + .40, cy - .20, cy + .20, cz, cz + .05, "steel", SILVER, .01)
                q = [(x - .31 + .125 * i + (.06 if j % 2 else 0), cy - .13 + .13 * j, cz + .09) for i in range(6) for j in range(3)] + [(x - .22 + .13 * i, cy - .06 + .13 * j, cz + .17) for i in range(4) for j in range(2)]
                p.put(Part().ball((0, 0, 0), .066, "rubber", ("#b5742f", "#a8652a", "#c08238")[t], 10, 7), q)
                p.put(Part().lathe([(.060, .018), (.045, .045), (0, .062)], "paint", "#fffdf8", 10), q)
        elif no == 2:                                               # glass balls: on the counter and in rows above it
            for k in range(16):
                rr = .07 + .02 * (k % 3); bauble(p, (-1.35 + k * .18, cy + (.12 if k % 2 else -.10), cz + rr), rr, (RED, GOLD, BLUE, SILVER, "#ff6ec0", GREEN)[k % 6])
            for j in range(2):
                p.cyl((-W / 2 + .1, y0 + .45 + .3 * j, 2.12 + .02 * j), (W / 2 - .1, y0 + .45 + .3 * j, 2.12 + .02 * j), .015, "wood", DARKWOOD, 8)
                for k in range(9): bauble(p, (-1.3 + k * .325, y0 + .45 + .3 * j, 1.90 - .10 * (k % 2)), .085, (GOLD, RED, SILVER, BLUE, "#ff6ec0")[(k + j * 2) % 5])
        else:                                                       # toys: bears, a train, drums, a rocket
            beer(p, (-1.15, cy, cz), .46, PI / 2); beer(p, (-.72, cy + .02, cz), .36, PI / 2, "#e9c58e"); beer(p, (1.22, cy, cz), .42, PI / 2, "#8d5a37")
            for k, c in enumerate((RED, BLUE, GOLD)):
                x = -.25 + k * .27
                p.box(x - .11, x + .11, cy - .07, cy + .07, cz + .05, cz + .15, "gloss", c, .015)
                for a in (-.06, .06):
                    for e in (-1, 1): p.cyl((x + a, cy + e * .07, cz + .045), (x + a, cy + e * .095, cz + .045), .045, "gloss", IRON, 12)
            p.cyl((-.25 + .03, cy, cz + .15), (-.25 + .03, cy, cz + .26), .03, "gloss", IRON, 10); p.box(-.35, -.27, cy - .06, cy + .06, cz + .15, cz + .27, "gloss", GREEN, .01)
            for k in range(2): p.lathe([(.10, 0), (.11, .01), (.11, .15), (.10, .16), (0, .16)], "gloss", (WHITE_, GOLD)[k], 18, at=(.72 + k * .22, cy + .04, cz)); p.lathe([(.112, .06), (.115, .07), (.115, .10), (.112, .11)], "gloss", RED, 18, at=(.72 + k * .22, cy + .04, cz))
        snowlump(p, (-W / 2 - .02, y1 - .13, .985), (W / 2 + .02, y1 - .02, .985), 5 + no, "dek", .05, 10) if False else None


def alle(P):
    cadeaus(P); parachute(P); sneeuwpop(P); snoep(P); notenkraker(P); peperkoek(P); kramen(P)
