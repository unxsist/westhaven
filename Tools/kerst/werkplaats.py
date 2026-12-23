"""The workshop of the Kerstman in the winter village: a house of logs under a thick roof of snow, a belt with presents that comes out of
its wall, a bell to ring Christmas in, the letter box, and a rack to light fireworks from. The front is towards +y."""
from basis import *


def werkplaats(P):
    p, r = P["Werkplaats"], rng(41)
    W, D, H, T = 13.0, 8.0, 3.7, 7.6                                # wide (x), deep (y), wall, ridge (along x)
    R0 = .165
    # Walls of logs: they stick out past each other at the corners. Openings: a door in the middle of the front, windows, a hatch at the right.
    door = (-1.0, 1.0, 0, 2.75)
    front = [(-4.7, -2.6, 1.05, 2.55), (2.4, 4.4, 1.05, 2.55)]
    n = int(H / (2 * R0 * .94))
    for k in range(n):
        z = .22 + R0 + k * 2 * R0 * .94
        tones = lambda: tone("#8a5530", r.uniform(.86, 1.12))
        for e in (-1, 1):
            cuts = [door, *front] if e > 0 else []
            x = -W / 2 - .35
            for a, b, z0, z1 in sorted(cuts):
                if z0 - .1 < z < z1 + .1: p.cyl((x, e * D / 2, z), (a, e * D / 2, z), R0, "wood", tones(), 12); x = b
            p.cyl((x, e * D / 2, z), (W / 2 + .35, e * D / 2, z), R0, "wood", tones(), 12)
            cuts = [(-1.1, 1.1, .75, 2.1)] if e > 0 else []
            y = -D / 2 - .35
            for a, b, z0, z1 in cuts:
                if z0 - .1 < z < z1 + .1: p.cyl((e * W / 2, y, z + R0 * .94), (e * W / 2, a, z + R0 * .94), R0, "wood", tones(), 12); y = b
            p.cyl((e * W / 2, y, z + R0 * .94), (e * W / 2, D / 2 + .35, z + R0 * .94), R0, "wood", tones(), 12)
    p.box(-W / 2 - .45, W / 2 + .45, -D / 2 - .45, D / 2 + .45, 0, .24, "stone", "#a9a296", .05)
    for e in (-1, 1):                                                # the gables: planks that stand
        for k in range(26):
            y = -D / 2 + (k + .5) * D / 26
            h = H + (T - H) * (1 - abs(y) / (D / 2)) - .18
            if h > H + .05: p.box(e * W / 2 - .06, e * W / 2 + .06, y - D / 52 + .008, y + D / 52 - .008, H - .10, h, "wood", tone("#a86f3e", r.uniform(.9, 1.1)), .01)
        star3(p, (e * (W / 2 + .14), 0, 5.6), .62, .12, "bulb", "#ffd873", R=np.array([[0, 1.0, 0], [1, 0, 0], [0, 0, 1]]))
    # The roof: boards, a white cushion that hangs over the eaves, icicles.
    sl = math.atan2(T - H, D / 2)
    for e in (-1, 1):
        a, b = np.array([0, 0, T]), np.array([0, e * (D / 2 + 1.0), H - 1.0 * math.tan(sl)])
        d = unit(b - a); L = np.linalg.norm(b - a); up = np.array([0, e * math.sin(sl), math.cos(sl)])
        M = np.stack([np.array([1.0, 0, 0]), d, up], 1)
        q = Part().box(-W / 2 - .8, W / 2 + .8, 0, L, -.09, .09, "wood", "#5f3b20", .03); p.put(q, [a], R=M)
        q = Part(); snowlump(q, (-W / 2 - .86, -.12, .09), (W / 2 + .86, L + .10, .09), 3 + e, "snow", .42, 34); p.put(q, [a], R=M)
        for k in range(34):
            x = -W / 2 - .7 + k * (W + 1.4) / 33
            l = .16 + .30 * abs(math.sin(k * 1.9)) * abs(math.sin(k * .7 + 1))
            p.cyl(b + [x, e * .02, -.03], b + [x, e * .02, -.03 - l], .038, "gloss", "#dff0ff", 7, r2=.004)
        c = b + [0, e * .10, -.02]
        bulbrow(p, [c + [x, 0, 0] for x in np.linspace(-W / 2 - .75, W / 2 + .75, 58)], .055, LIGHTS)
        for s in (-1, 1): bulbrow(p, [a + (b - a) * f + [s * (W / 2 + .88), 0, .10] for f in np.linspace(.02, .98, 22)], .055, LIGHTS)
        for s in (-1, 1): p.cyl(a + [s * (W / 2 + .8), 0, -.02], b + [s * (W / 2 + .8), 0, -.02], .11, "wood", "#c8433a", 10)
    # Windows with warm light and red shutters.
    for a, b, z0, z1 in front:
        p.box(a, b, D / 2 - .10, D / 2 - .04, z0, z1, "bulb", rgb("#ffb347"), 0)
        for x in np.linspace(a, b, 4): p.box(x - .035, x + .035, D / 2 - .06, D / 2 + .10, z0, z1, "wood", WHITE_, .01)
        for z in np.linspace(z0, z1, 3): p.box(a - .04, b + .04, D / 2 - .06, D / 2 + .10, z - .035, z + .035, "wood", WHITE_, .01)
        for s, x in ((-1, a - .36), (1, b + .36)):
            p.box(x - .30, x + .30, D / 2 + .14, D / 2 + .22, z0 - .05, z1 + .05, "wood", RED, .02)
            star3(p, (x, D / 2 + .23, (z0 + z1) / 2), .17, .03, "gloss", GOLD)
        p.box(a - .1, b + .1, D / 2 + .08, D / 2 + .42, z0 - .22, z0 - .06, "wood", GREEN, .02)
        q = Part(); snowlump(q, (a - .1, D / 2 + .06, z0 - .06), (b + .1, D / 2 + .42, z0 - .06), 9, "snow", .10, 12); p.merge(q)
    # A round-topped double door, red, with a wreath on each leaf, and a porch on two sugar sticks.
    p.box(-1.0, 1.0, D / 2 - .12, D / 2 - .02, .24, 2.75, "wood", "#5f3b20", 0)
    for e in (-1, 1):
        p.box(e * .03, e * .97, D / 2 - .02, D / 2 + .09, .26, 2.68, "wood", RED, .03)
        for z in (.60, 2.30): p.box(e * .10, e * .90, D / 2 + .09, D / 2 + .12, z - .05, z + .05, "steel", GOLD, .01)
        p.put(P["Krans"], [(e * .50, D / 2 + .12, 1.62)], scale=.72)
        p.ball((e * .12, D / 2 + .16, 1.25), .05, "steel", GOLD, 12, 8)
        p.box(e * 1.0, e * 1.16, D / 2 - .1, D / 2 + .20, .24, 2.90, "wood", "#5f3b20", .02)
        stroke(p, np.linspace((e * 1.75, D / 2 + 1.9, .10), (e * 1.75, D / 2 + 1.9, 3.05), 70), .13, turns=1.8, seg=22)
    p.box(-1.16, 1.16, D / 2 - .1, D / 2 + .20, 2.72, 2.92, "wood", "#5f3b20", .02)
    for k in range(3): p.box(-1.9 + .12 * k, 1.9 - .12 * k, D / 2, D / 2 + 2.3 - .35 * k, .0 + .08 * k, .08 + .08 * k, "stone", "#b7b0a3", .02)
    for e in (-1, 1):
        a, b = np.array([0, D / 2 + 1.0, 4.35]), np.array([e * 2.35, D / 2 + 1.0, 2.95])
        d = unit(b - a); up = unit(np.array([-d[2] * e, 0, abs(d[0])])); up = up if up[2] > 0 else -up
        M = np.stack([d, np.cross(up, d), up], 1)
        L = np.linalg.norm(b - a)
        q = Part().box(0, L, -1.25, 1.25, -.06, .06, "wood", "#5f3b20", .02); snowlump(q, (-.05, -1.32, .06), (L + .06, 1.32, .06), 6 + e, "snow", .26, 18); p.put(q, [a], R=M)
        bulbrow(p, [a + (b - a) * f + [0, 1.34, .02] for f in np.linspace(.04, .98, 11)], .05, LIGHTS)
    star3(p, (0, D / 2 + 2.36, 4.25), .42, .10, "bulb", "#ffd873")
    p.ball((0, D / 2 + 1.5, 3.05), .16, "lamp", rgb("#ffd9a0"), 14, 9); p.cyl((0, D / 2 + 1.5, 3.2), (0, D / 2 + 1.5, 4.2), .012, "rubber", IRON, 4)
    # The name on a board on the roof edge, two chimneys, one of them smokes.
    p.box(-4.6, 4.6, D / 2 + .52, D / 2 + .66, 4.62, 5.66, "wood", GREEN, .05)
    p.box(-4.7, 4.7, D / 2 + .50, D / 2 + .64, 4.52, 5.76, "wood", GOLD, .05)
    words(p, "WERKPLAATS VAN DE KERSTMAN", 0, D / 2 + .66, 5.13, .72, WHITE_, .08, "glowpaint", .9, wide=8.7)
    for x in (-3.4, 3.4): p.cyl((x, D / 2 + .55, 4.62), (x, D / 2 - .9, 4.9), .05, "wood", "#5f3b20", 8)
    for x, y, h in ((-4.2, -1.3, 9.1), (3.9, -1.1, 8.6)):
        for k in range(int((h - 5.2) / .26)):
            z = 5.2 + k * .26
            for j in range(4):
                a = j * PI / 2; c = np.array([math.cos(a), math.sin(a)]) * .34
                p.box(x + c[0] - .27, x + c[0] + .27, y + c[1] - .27, y + c[1] + .27, z, z + .24, "stone", tone("#a8553f", r.uniform(.85, 1.15)), .03)
        p.box(x - .74, x + .74, y - .74, y + .74, h - .06, h + .12, "stone", "#8f8a80", .04)
        q = Part(); snowlump(q, (x - .76, y - .76, h + .12), (x + .76, y + .76, h + .12), 2, "snow", .22, 12); p.merge(q)
    # The hatch at the right with its belt; the frame of the machine is red with lamps.
    for y0, y1, z0, z1 in ((-1.35, -1.10, .5, 2.4), (1.10, 1.35, .5, 2.4), (-1.35, 1.35, 2.15, 2.45)): p.box(W / 2 - .2, W / 2 + .32, y0, y1, z0, z1, "gloss", RED, .04)
    p.box(W / 2 - .25, W / 2 - .15, -1.1, 1.1, .7, 2.2, "rubber", "#20160f", 0)
    for k in range(7):
        G = np.array([[(W / 2 + .12 + .05 * j, -1.08 + k * .309 + s * .29, 2.14 - .30 * j) for s in (0, 1)] for j in range(4)])
        p.sheet(G, "rubber", (RED, WHITE_)[k % 2], two=True)
    bulbrow(p, [(W / 2 + .36, y, 2.32) for y in np.linspace(-1.2, 1.2, 9)], .055, LIGHTS)
    for x, y in ((-5.7, 4.6), (5.6, 4.7)):                           # little trees in tubs beside the front
        q = Part(); spruce(q, 2.0, .72, int(x * 10) + 90, z0=.1, gap=.14, twigs=8, teeth=5); bulbrow(q, [(math.cos(a) * (.66 - .3 * a / 25), math.sin(a) * (.66 - .3 * a / 25), .3 + a * .058) for a in np.arange(0, 26, .5)], .02)
        star3(q, (0, 0, 2.05), .14, .04, "lamp", "#ffd23e")
        p.put(q, [(x, y, .5)]); p.lathe([(.26, 0), (.36, .5), (.32, .5), (0, .46)], "gloss", RED, 20, at=(x, y, 0))
    # ---- The belt: seven metres, the top at .95. The presents on it are moved by the game.
    b = P["Band"]
    L = 7.0
    b.box(0, L, -.62, .62, .82, .93, "rubber", "#2b2f36", .05)
    for k in range(29): b.box(.02 + k * .25, .05 + k * .25, -.60, .60, .925, .938, "rubber", "#454b55", 0)
    for e in (-1, 1):
        b.box(-.05, L + .05, e * .62, e * .74, .74, 1.02, "gloss", RED, .02)
        b.box(-.05, L + .05, e * .745, e * .755, .84, .90, "gloss", GOLD, 0)
        for x in (.5, 2.5, 4.5, 6.5): b.box(x - .06, x + .06, e * .60, e * .72, 0, .80, "gloss", GREEN, .02)
        bulbrow(b, [(x, e * .77, .95) for x in np.linspace(.2, L - .2, 19)], .030, LIGHTS)
    for x in (.0, L): b.cyl((x, -.60, .875), (x, .60, .875), .075, "steel", SILVER, 16)
    for x in (2.2, 4.6):                                             # two arches that wrap: a brush and a ribbon wheel
        for e in (-1, 1): b.box(x - .10, x + .10, e * .78, e * .94, 0, 2.05, "gloss", GREEN, .03)
        b.box(x - .16, x + .16, -.98, .98, 1.98, 2.24, "gloss", GREEN, .05)
        for k in range(5): b.ball((x + .17, -.7 + .35 * k, 2.11), .05, "bulb", rgb(LIGHTS[k % 5]), 10, 7)
        for k in range(8): b.sheet(np.array([[(x + .02 * j * (-1) ** k, -.56 + k * .14 + s * .13, 1.98 - .20 * j) for s in (0, 1)] for j in range(3)]), "fabric", (RED, GOLD)[k % 2], two=True)
    # ---- The bell that rings Christmas in: a post with a roof, the rope hangs at his height.
    b = P["Klokstoel"]
    for e in (-1, 1): b.box(e * .85 - .09, e * .85 + .09, -.09, .09, 0, 2.75, "wood", "#7a4a26", .02); b.pipe([(e * .85, 0, 2.0), (e * .45, 0, 2.55)], .05, "wood", "#7a4a26", 8)
    b.box(-1.05, 1.05, -.10, .10, 2.62, 2.80, "wood", "#7a4a26", .02)
    for e in (-1, 1):
        a_, b_ = np.array([0, 0, 3.45]), np.array([0, e * .85, 2.78])
        d = unit(b_ - a_); up = np.array([0, e * .62, .785]); up = unit(up - d * float(up @ d)); M = np.stack([np.array([1.0, 0, 0]), d, up], 1)
        q = Part().box(-1.35, 1.35, 0, np.linalg.norm(b_ - a_), -.04, .04, "wood", RED, .02); snowlump(q, (-1.38, -.04, .04), (1.38, np.linalg.norm(b_ - a_) + .05, .04), 4, "snow", .16, 14); b.put(q, [a_], R=M)
    b.box(-1.0, 1.0, .12, .20, 2.30, 2.58, "gloss", GREEN, .02); words(b, "KERST OVERAL!", 0, .20, 2.44, .20, WHITE_, .04, "glowpaint", .9, wide=1.8)
    bulbrow(b, [(x, .90, 2.76) for x in np.linspace(-1.25, 1.25, 13)], .035, LIGHTS)
    c = P["Klok"]                                                   # turns about its own 0
    c.lathe([(.30, -.62), (.285, -.56), (.20, -.38), (.17, -.18), (.12, -.08), (0, -.05)], "steel", GOLD, 28); c.lathe([(.0, -.58), (.27, -.60), (.30, -.62)], "steel", "#a87413", 28)
    c.ball((0, 0, -.64), .06, "steel", IRON, 12, 8); c.cyl((0, 0, -.08), (0, 0, .02), .03, "steel", GOLD, 8)
    c.cyl((0, 0, -.66), (0, 0, -1.38), .016, "fabric", "#e9dcc0", 6); c.ball((0, 0, -1.40), .05, "fabric", RED, 10, 7)
    # ---- The letter box and the rack for the fireworks.
    b = P["Brievenbus"]
    b.cyl((0, 0, 0), (0, 0, .95), .07, "wood", "#7a4a26", 12); b.box(-.32, .32, -.24, .24, .92, 1.36, "gloss", RED, .03)
    b.put(Part().lathe([(.24, -.32), (.24, .32)], "gloss", RED, 24), [(0, 0, 1.36)], R=np.array([[0, 0, 1.0], [0, 1, 0], [-1, 0, 0]]))
    for e in (-1, 1): b.cyl((e * .30, 0, 1.36), (e * .325, 0, 1.36), .242, "gloss", tone(RED, .9), 24)
    b.box(-.20, .20, .235, .25, 1.14, 1.18, "rubber", "#20160f", 0); words(b, "KERSTMAN", 0, .245, 1.04, .13, WHITE_, .02, "glowpaint", .6, wide=.56)
    q = Part(); snowlump(q, (-.34, -.20, 1.585), (.34, .20, 1.585), 8, "snow", .10, 10); b.merge(q); bow(b, (0, .26, 1.44), .16, GOLD)
    b = P["Vuurwerk"]
    b.box(-1.5, 1.5, -.5, .5, .0, .30, "wood", "#7a4a26", .03)
    cols = (RED, BLUE, GOLD, GREEN, "#b9246b", "#ff8a1f", "#7d4bd6")
    for k in range(7):
        x = -1.26 + k * .42
        h = (1.0, 1.25, .9, 1.4, .95, 1.2, 1.05)[k]
        b.cyl((x, -.12, .30), (x, -.12, .30 + h), .115, "gloss", cols[k], 18); b.cyl((x, -.12, .30 + h), (x, -.12, .62 + h), .15, "gloss", WHITE_, 18, r2=.004)
        for z in (.45, .30 + h * .5, .22 + h): b.lathe([(.117, z), (.122, z + .01), (.122, z + .06), (.117, z + .07)], "gloss", GOLD, 18, at=(x, -.12, 0))
        star3(b, (x, .0, .30 + h * .72), .075, .02, "gloss", WHITE_)
    b.box(-1.45, 1.45, .38, .46, .42, .86, "gloss", "#1c2f6b", .02); words(b, "VUURWERK", 0, .46, .64, .30, "#ffd84a", .04, "glowpaint", .9, wide=2.5)
    b.cyl((1.7, .1, 0), (1.7, .1, 1.05), .05, "wood", "#7a4a26", 10); b.box(1.56, 1.84, -.04, .24, 1.05, 1.18, "gloss", GOLD, .02); b.ball((1.7, .1, 1.22), .10, "bulb", rgb("#ff3b2e"), 16, 10)


def alle(P): werkplaats(P)
