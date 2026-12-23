"""The stations up in the air: a deck beside the platform, its legs, the stairs down to the street, a lift and a gate, in three manners:
0 the great hall of Oosterstad (green cast iron, brick vaults, stone), 1 the boathouse of Zuidmeer (white timber, planks, blue), 2 Westerstad (white
steel and warm slats, red). Every name ends in that number. IslandRailLucht.cpp says where they come, IslandRailway.inl lays them.
Axes of a piece: +x along the edge (or down the stairs), +y out from the rails, z 0 the floor of the deck (Platform pieces: the top of the rails)."""
from werk import *

RED, WHT, YEL, BLU, GRN = "#d0281e", "#f7f3ea", "#f4c21c", "#1f5f9a", "#2f9e57"
IRON, STONE, BRICK = "#1f4a43", "#efe5cf", "#b5674a"
CRIM, SNOW = "#c8283c", "#f5f7f8"
L, W = 5.5, 4.9                                                 # a panel of the deck
RUN, RISE, STEPS, HALF = 5.1, 2.9, 17, 2.2                      # one flight of stairs
REST = 1.8                                                      # a landing
SHAFT = 3.0                                                     # one storey of the lift


def posts_rail(p, k, x0, x1, y, z, out=1, z1=None):
    """A railing along x from x0 to x1 at y, its foot at z (z1: at the far end, for stairs); `out`: which side is the outside."""
    z1 = z if z1 is None else z1
    n = max(1, int(round((x1 - x0) / 1.4)))
    at = lambda t: z + (z1 - z) * t
    if k == 0:                                                   # cast iron: balusters with a knob, a ring between them, a rail of brass
        for i in range(n + 1):
            t = i / n; x = x0 + (x1 - x0) * t
            turned(p, [(.055, 0), (.055, .06), (.030, .10), (.026, .50), (.042, .55), (.026, .60), (.026, .96), (.045, 1.0), (.045, 1.06), (.01, 1.10)], (x, y, at(t)), "z", "ijzer", IRON, 10)
        for i in range(n):
            a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n
            m = 7
            for j in range(1, m):
                x = a + (b - a) * j / m; t = (x - x0) / (x1 - x0)
                p.cyl((x, y, at(t) + .12), (x, y, at(t) + .80), .010, "ijzer", IRON, 5)
        for h, r, m, c in ((.12, .018, "ijzer", IRON), (.80, .016, "ijzer", IRON), (1.06, .034, "messing", WHITE)):
            p.cyl((x0, y, at(0) + h), (x1, y, at(1) + h), r, m, c, 8)
    elif k == 1:                                                 # white timber with crosses, and a rope
        for i in range(n + 1):
            t = i / n; x = x0 + (x1 - x0) * t
            p.box(x - .055, x + .055, y - .055, y + .055, at(t) - .02, at(t) + 1.08, "plankhout", WHT, .012)
            p.box(x - .075, x + .075, y - .075, y + .075, at(t) + 1.08, at(t) + 1.13, "plankhout", BLU, .015)
        for i in range(n):
            a, b = x0 + (x1 - x0) * i / n + .05, x0 + (x1 - x0) * (i + 1) / n - .05
            ta, tb = i / n, (i + 1) / n
            for s in (0, 1):
                za, zb = (at(ta) + .16, at(tb) + .84) if s else (at(ta) + .84, at(tb) + .16)
                p.sweep([(a, y, za), (b, y, zb)], [(-.03, -.022), (.03, -.022), (.03, .022), (-.03, .022)], "plankhout", WHT, True, up=(0, 0, 1))
        for h, d in ((.12, .035), (.88, .035)):
            p.sweep([(x0, y, at(0) + h), (x1, y, at(1) + h)], [(-.032, -d), (.032, -d), (.032, d), (-.032, d)], "plankhout", WHT, True, up=(0, 0, 1))
        p.sweep([(x0, y, at(0) + 1.02), (x1, y, at(1) + 1.02)], [(-.06, -.03), (.06, -.03), (.06, .03), (-.06, .03)], "plankhout", "#b5723c", True, up=(0, 0, 1))
    else:                                                        # flat white posts, thin cables, a red rail to hold
        for i in range(n + 1):
            t = i / n; x = x0 + (x1 - x0) * t
            p.sweep([(x, y + out * .05, at(t) - .02), (x, y, at(t) + .55), (x, y - out * .10, at(t) + 1.05)], [(-.012, -.045), (.012, -.045), (.012, .045), (-.012, .045)], "lak", SNOW, True, up=(1, 0, 0))
        for j in range(6):
            h = .14 + j * .145; dy = out * (.045 - .10 * max(0., (h - .1) / .95) - .02)
            p.cyl((x0, y + dy, at(0) + h), (x1, y + dy, at(1) + h), .0075, "chroom", WHITE, 5)
        p.cyl((x0, y - out * .10, at(0) + 1.07), (x1, y - out * .10, at(1) + 1.07), .036, "lak", CRIM, 10)


def deck(parts, k):
    p = parts["LuchtDek%d" % k]
    rng = np.random.default_rng(11 + k)
    if k == 0:
        p.box(0, L, 0, W, -.13, 0, "tegel", "#e8dcc4", 0)
        for a, b, c, d in ((.12, L - .12, .12, .24), (.12, L - .12, W - .24, W - .12), (.12, .24, .24, W - .24), (L - .24, L - .12, .24, W - .24)):
            p.box(a, b, c, d, -.02, .003, "tegel", "#b8604a", 0)
        n = 14                                                   # a shallow vault of brick between two girders
        t = np.linspace(0, PI, n + 1)
        arch = [(L / 2 + (L / 2 - .16) * math.cos(a), -.60 + .40 * math.sin(a)) for a in t]
        plaat(p, arch[::-1] + [(L - .16, -.13), (.16, -.13)], (), W, 1, W, "metselsteen", "#c98a68")
        for x in (.0, L):
            s = 1 if x == 0 else -1
            p.box(min(x, x + s * .035), max(x, x + s * .035), 0, W, -.72, -.10, "ijzer", IRON, 0); p.box(min(x, x + s * .17), max(x, x + s * .17), 0, W, -.75, -.70, "ijzer", IRON, .008)
            rivets(p, [(x + s * .12, y, -.75) for y in np.arange(.2, W, .4)], (0, 0, -1), .022, "ijzer", IRON)
        for y in (.0, W):
            s = 1 if y == 0 else -1
            p.box(0, L, min(y, y + s * .06), max(y, y + s * .06), -.86, -.62, "ijzer", IRON, .008)
    elif k == 1:
        for i in range(25):
            y = W * i / 25; c = np.array(rgb("#c39a6b")); c[:3] *= rng.uniform(.86, 1.08)
            p.box(0, L, y + .006, y + W / 25 - .006, -.05, 0, "plankhout", c, .006)
        p.box(0, L, 0, W, -.09, -.055, "plankhout", "#8a6a48", 0)
        for i in range(6):
            x = L * (i + .5) / 6; p.box(x - .06, x + .06, 0, W, -.32, -.09, "plankhout", WHT, .012)
        for y in (.0, W):
            s = 1 if y == 0 else -1
            p.box(0, L, min(y, y + s * .13), max(y, y + s * .13), -.70, -.32, "plankhout", WHT, .015)
    else:
        p.box(0, L, 0, W, -.12, 0, "tegel", "#eceae4", 0)
        for i in range(2):
            p.box(.05 + i * L / 2, L / 2 - .05 + i * L / 2, W / 2 - .03, W / 2 + .03, -.02, .003, "lak", CRIM, 0)
        p.box(0, L, 0, W, -.42, -.12, "beton", "#dfe2e2", 0)
        for i in range(20):                                      # warm slats
            y = W * (i + .5) / 20; c = np.array(rgb("#b9824a")); c[:3] *= rng.uniform(.88, 1.10)
            p.box(0, L, y - .085, y + .085, -.50, -.45, "plankhout", c, .006)


def edge(parts, k):
    """The side of the deck: y 0 is where the floor ends, the outside +y."""
    p = parts["LuchtRand%d" % k]
    if k == 0:
        p.box(0, L, -.42, .10, -.16, .03, "blok", STONE, .02)
        p.box(0, L, -.10, .02, -.92, -.16, "ijzer", IRON, .0); p.box(0, L, -.14, .09, -.20, -.12, "ijzer", IRON, .012); p.box(0, L, -.14, .09, -.98, -.90, "ijzer", IRON, .012)
        for i in range(4):
            x0 = L * i / 4
            plaat(p, rrect(x0 + .12, x0 + L / 4 - .12, -.80, -.30, .12, 5), [rrect(x0 + .18, x0 + L / 4 - .18, -.74, -.36, .08, 5)], .045, 1, .03, "ijzer", "#2a6156")
            turned(p, [(.11, 0), (.10, .03), (.05, .05), (.01, .055)], (x0 + L / 8, .02, -.55), "y", "messing", WHITE, 20)
            p.box(x0 - .03 if i else 0, x0 + .03, .02, .06, -.90, -.20, "ijzer", IRON, .006)
        rivets(p, [(x, .09, z) for x in np.arange(.14, L, .28) for z in (-.16, -.94)], (0, 1, 0), .016, "ijzer", IRON)
    elif k == 1:
        p.box(0, L, -.20, .06, -.05, .035, "plankhout", WHT, .012); p.box(0, L, .0, .06, -.78, -.05, "plankhout", WHT, .01)
        p.box(0, L, .055, .09, -.44, -.30, "plankhout", BLU, .008)
        n = 11                                                   # scallops of a boathouse
        for i in range(n):
            x = L * (i + .5) / n; r = L / n / 2 - .012
            a = np.linspace(PI, 2 * PI, 9)
            plaat(p, [(x + r * math.cos(q), -.76 + r * math.sin(q)) for q in a] + [(x + r, -.70), (x - r, -.70)], (), .05, 1, .035, "plankhout", WHT if i % 2 else "#58b4dc")
    else:
        # a rounded nose of white steel with a red line
        a = np.linspace(PI / 2, -PI / 2 * .55, 10)
        nose = [(-.30, .03)] + [(.10 + .30 * math.cos(q), -.27 + .30 * math.sin(q)) for q in a] + [(-.30, -.62)]
        beam(p, 0, L, nose, "lak", SNOW, 30)
        beam(p, 0, L, [(.385, -.31), (.412, -.31), (.412, -.23), (.385, -.23)], "lak", CRIM, 30)
        beam(p, 0, L, [(-.12, -.655), (-.02, -.655), (-.02, -.60), (-.12, -.60)], "glowpaint", rgb("#fff2d2", .5), 30)
    posts_rail(p, k, 0, L, -.12, .0)


def corner(parts, k):
    """Where two edges meet, and beside every opening: a stout post with a lamp."""
    p = parts["LuchtPaal%d" % k]
    if k == 0:
        p.box(-.19, .19, -.19, .19, -.95, .22, "blok", STONE, .03); p.box(-.14, .14, -.14, .14, .22, 1.12, "blok", STONE, .02); p.box(-.21, .21, -.21, .21, 1.12, 1.24, "blok", STONE, .03)
        turned(p, [(.06, 1.24), (.05, 1.32), (.025, 1.38), (.025, 1.52), (.06, 1.55)], (0, 0, 0), "z", "ijzer", IRON, 12); p.ball((0, 0, 1.70), .16, "lamp", rgb("#ffe2ae"), 18, 11)
    elif k == 1:
        p.box(-.12, .12, -.12, .12, -.80, 1.20, "plankhout", WHT, .02); p.box(-.17, .17, -.17, .17, 1.20, 1.27, "plankhout", BLU, .02)
        turned(p, [(.05, 1.27), (.11, 1.30), (.11, 1.33), (.03, 1.60), (.13, 1.60), (.02, 1.74)], (0, 0, 0), "z", "messing", WHITE, 14); turned(p, [(.02, 1.33), (.085, 1.35), (.085, 1.57), (.02, 1.59)], (0, 0, 0), "z", "lamp", rgb("#ffe2ae"), 14)
    else:
        p.cyl((0, 0, -.55), (0, 0, 1.18), .075, "lak", SNOW, 16); p.cyl((0, 0, 1.18), (0, 0, 1.42), .078, "lamp", rgb("#fff0d0"), 16); p.cyl((0, 0, 1.42), (0, 0, 1.47), .09, "lak", CRIM, 16)


def perron(parts, k):
    """Five metres of platform without ground: Platform of lijn.py on top, open below."""
    p = parts["LuchtPerron%d" % k]
    n, y0, y1 = 5.0, EDGE, EDGE + WIDTH
    top = {0: ("tegel", "#e8dcc4"), 1: ("plankhout", "#c39a6b"), 2: ("tegel", "#eceae4")}[k]
    stripe = {0: "#b8604a", 1: BLU, 2: CRIM}[k]
    p.box(0, n, y0, y0 + .62, FLOOR - .18, FLOOR, "blok", "#f3ead6", .02)
    if k == 1:
        for i in range(27):
            y = y0 + .62 + (y1 - .25 - y0 - .62) * i / 27; w = (y1 - .25 - y0 - .62) / 27
            p.box(0, n, y + .005, y + w - .005, FLOOR - .06, FLOOR - .002, "plankhout", "#c39a6b" if i % 3 else "#b68c5e", .005)
        p.box(0, n, y0 + .62, y1 - .25, FLOOR - .18, FLOOR - .06, "plankhout", "#8a6a48", 0)
    else:
        p.box(0, n, y0 + .62, y1 - .25, FLOOR - .18, FLOOR - .002, *top, 0)
    for i in range(10):
        p.box(i * .5 + .006, i * .5 + .494, y0 + .74, y0 + 1.04, FLOOR - .03, FLOOR + .006, "lak", YEL, .004)
        for j in range(5):
            p.box(i * .5 + .03, i * .5 + .47, y0 + .775 + j * .058, y0 + .80 + j * .058, FLOOR, FLOOR + .014, "lak", "#ffd84a", .003)
    for i in range(5):
        p.box(i + .02, i + .98, y0 + 2.9, y0 + 3.2, FLOOR - .03, FLOOR + .003, "tegel" if k != 1 else "plankhout", stripe, .003)
    p.box(0, n, y1 - .25, y1, FLOOR - .3, FLOOR + .06, "blok" if k != 1 else "plankhout", "#f3ead6" if k != 1 else WHT, .02)
    # below: a slab, its two girders and cross beams
    if k == 0:
        p.box(0, n, y0 + .10, y1, FLOOR - .34, FLOOR - .18, "beton", "#c9c2b2", 0)
        for y in (y0 + .16, y1 - .22):
            p.box(0, n, y, y + .10, FLOOR - 1.05, FLOOR - .34, "ijzer", IRON, .008); p.box(0, n, y - .10, y + .20, FLOOR - 1.11, FLOOR - 1.05, "ijzer", IRON, .008)
        for x in (.0, 1.25, 2.5, 3.75):
            p.box(x, x + .08, y0 + .26, y1 - .22, FLOOR - .80, FLOOR - .34, "ijzer", IRON, .006)
        rivets(p, [(x, y0 + .16, FLOOR - z) for x in np.arange(.1, n, .25) for z in (.42, .98)], (0, -1, 0), .015, "ijzer", IRON)
    elif k == 1:
        for y in (y0 + .14, (y0 + y1) / 2, y1 - .30):
            p.box(0, n, y, y + .18, FLOOR - .95, FLOOR - .42, "plankhout", WHT, .015)
        for i in range(5):
            p.box(i + .42, i + .56, y0 + .06, y1 - .04, FLOOR - .42, FLOOR - .18, "plankhout", WHT, .012)
    else:
        o = [(y0 + .04, FLOOR - .18), (y0 + .04, FLOOR - .42), (y0 + 2.0, FLOOR - .95), (y1 - 2.0, FLOOR - .95), (y1, FLOOR - .42), (y1, FLOOR - .18)]
        beam(p, 0, n, o, "lak", SNOW, 20); beam(p, 0, n, [(y1 - .005, FLOOR - .36), (y1 + .02, FLOOR - .36), (y1 + .02, FLOOR - .28), (y1 - .005, FLOOR - .28)], "lak", CRIM, 20)
    h = parts["LuchtHek%d" % k]                                    # the railing at its back, where no deck joins it
    posts_rail(h, k, 0, n, y1 - .12, FLOOR + .06)
    e = parts["LuchtKop%d" % k]                                    # and across its end, at x 0; the platform lies at +x
    q = Part(); posts_rail(q, k, y0 + .75, y1 - .08, 0., FLOOR)
    e.put(q, [(.10, 0, 0)], R=rotz(PI / 2))
    q = Part(); plaat(q, circle(0, 0, .30, 32), (), .02, 1, .03, "lak", RED); plaat(q, rect(-.20, .20, -.055, .055), (), .024, 1, .004, "lak", WHT); q.cyl((0, 0, -.9), (0, 0, -.25), .025, "ijzer", INK, 8)
    e.put(q, [(.16, y0 + 1.6, FLOOR + 1.5)], R=rotz(-PI / 2))


def legs(parts, k):
    """A column: a trunk of one metre (the game stretches it), its foot on the street and its crown under the deck (its top at z 0)."""
    s, f, c = parts["LuchtStam%d" % k], parts["LuchtVoet%d" % k], parts["LuchtKroon%d" % k]
    if k == 0:
        a = np.linspace(0, 2 * PI, 48, endpoint=False)               # fluted cast iron
        r = .235 + .018 * np.cos(a * 12)
        s.prism(np.stack([r * np.cos(a), r * np.sin(a)], 1), 0, 1, "ijzer", IRON)
        f.box(-.62, .62, -.62, .62, -1.4, .42, "blok", STONE, .04); f.box(-.50, .50, -.50, .50, .42, .56, "blok", STONE, .04)
        turned(f, [(.42, .56), (.44, .62), (.36, .70), (.33, .95), (.30, 1.25), (.33, 1.30), (.33, 1.36), (.26, 1.42), (.24, 1.5)], (0, 0, 0), "z", "ijzer", IRON, 28)
        turned(f, [(.335, 1.30), (.35, 1.33), (.335, 1.36)], (0, 0, 0), "z", "messing", WHITE, 28)
        turned(c, [(.25, -2.55), (.33, -2.48), (.33, -2.40), (.25, -2.32), (.24, -1.1), (.30, -.95), (.44, -.80), (.44, -.72), (.20, -.72)], (0, 0, 0), "z", "ijzer", IRON, 28)
        turned(c, [(.335, -2.48), (.35, -2.44), (.335, -2.40)], (0, 0, 0), "z", "messing", WHITE, 28)
        for q in range(4):                                       # a curved bracket to each side, with rings that get smaller
            w = Part()
            t = np.linspace(0, PI / 2, 13)
            arc = [(.24 + 1.75 * (1 - math.cos(a_)), 0, -2.35 + 1.62 * math.sin(a_)) for a_ in t]
            w.sweep(arc, [(-.045, -.03), (.045, -.03), (.045, .03), (-.045, .03)], "ijzer", IRON, True, up=(0, 1, 0))
            w.box(.24, 2.05, -.05, .05, -.78, -.70, "ijzer", IRON, .006)
            for cx, cz, rr in ((.62, -1.08, .27), (1.08, -.93, .125), (1.37, -.86, .06)):
                w.pipe([(cx + rr * math.cos(b), 0, cz + rr * math.sin(b)) for b in np.linspace(0, 2 * PI, 25)[:-1]], .022, "ijzer", "#2a6156", 6, True)
            c.put(w, yaw=q * PI / 2)
    elif k == 1:
        for x in (-.24, .24):
            for y in (-.24, .24):
                s.box(x - .13, x + .13, y - .13, y + .13, 0, 1, "plankhout", WHT, 0)
        f.box(-.60, .60, -.60, .60, -1.4, .30, "beton", "#c9c6bc", .05)
        for x in (-.24, .24):
            for y in (-.24, .24):
                f.box(x - .13, x + .13, y - .13, y + .13, .30, 1.5, "plankhout", BLU, .02)
        f.box(-.40, .40, -.40, .40, 1.40, 1.50, "plankhout", WHT, .02)
        for i in range(5):                                       # a coil of rope round it
            a = np.linspace(0, 2 * PI, 25)[:-1]; f.pipe([(np.sign(math.cos(b)) * abs(math.cos(b)) ** .45 * .42, np.sign(math.sin(b)) * abs(math.sin(b)) ** .45 * .42, .72 + i * .065) for b in a], .034, "stof", "#d9c08a", 7, True)
        c.box(-.42, .42, -.42, .42, -2.5, -2.38, "plankhout", BLU, .02)
        for x in (-.24, .24):
            for y in (-.24, .24):
                c.box(x - .13, x + .13, y - .13, y + .13, -2.45, -.70, "plankhout", WHT, 0)
        for q in range(4):
            w = Part(); w.sweep([(.30, 0, -2.25), (1.95, 0, -.82)], [(-.10, -.10), (.10, -.10), (.10, .10), (-.10, .10)], "plankhout", WHT, True, up=(0, 1, 0)); c.put(w, yaw=q * PI / 2)
        for y in (-.24, .24):
            c.box(-2.2, 2.2, y - .11, y + .11, -.86, -.70, "plankhout", WHT, .015)
        for x in (-2.0, 2.0):
            c.box(x - .11, x + .11, -2.2, 2.2, -.86, -.70, "plankhout", WHT, .015)
    else:
        s.cyl((0, 0, 0), (0, 0, 1), .26, "lak", SNOW, 28)
        turned(f, [(.75, -1.4), (.75, .04), (.62, .16), (.40, .30), (.31, .62), (.262, 1.5)], (0, 0, 0), "z", "beton", "#d9dcdc", 32)
        turned(f, [(.275, 1.30), (.285, 1.32), (.285, 1.48), (.275, 1.5)], (0, 0, 0), "z", "lak", CRIM, 28)
        for q in range(4):                                       # four branches, like a tree
            w = Part(); t = np.linspace(0, 1, 11)
            w.sweep([(.02 + 2.0 * a ** 1.7, 0, -2.6 + 2.08 * a) for a in t], [(.15 * math.cos(b), .15 * math.sin(b)) for b in np.linspace(0, 2 * PI, 14)[:-1]], "lak", SNOW, True, up=(0, 1, 0), scale=np.linspace(1.5, .62, 11))
            turned(w, [(.10, -.56), (.24, -.50), (.24, -.46), (.01, -.46)], (2.02, 0, 0), "z", "lak", CRIM, 18); c.put(w, yaw=PI / 4 + q * PI / 2)
        c.ball((0, 0, -2.55), .285, "lak", SNOW, 22, 13)


def stairs(parts, k):
    p = parts["LuchtTrap%d" % k]
    g, r = RUN / STEPS, RISE / STEPS
    mat, col, nose = {0: ("blok", STONE, "#b8604a"), 1: ("plankhout", "#c39a6b", BLU), 2: ("beton", "#e4e6e4", CRIM)}[k]
    for i in range(STEPS):
        z = -(i + 1) * r
        p.box(i * g - .03, (i + 1) * g + .01, -HALF + .1, HALF - .1, z - .07 if k == 1 else z - r - .02, z, mat, col, .008)
        p.box((i + 1) * g - .035, (i + 1) * g + .012, -HALF + .12, HALF - .12, z - .03, z + .003, "lak", nose if k else "#d8b36a", .002)
        if k == 1:
            p.box(i * g - .03, i * g, -HALF + .1, HALF - .1, z, z + r - .05, "plankhout", WHT, .004)
    for s in (-1, 1):                                            # the strings at both sides, and the railing on them
        y = s * (HALF - .03)
        m, c = {0: ("ijzer", IRON), 1: ("plankhout", WHT), 2: ("lak", SNOW)}[k]
        o = [(-.02, .10), (RUN + .02, -RISE + .10), (RUN + .02, -RISE - .30), (-.02, -.46)]
        plaat(p, o[::-1], (), y * s + .06, s, .12, m, c)
        if k == 0:
            for i in range(0, STEPS, 2):
                turned(p, [(.055, 0), (.05, .02), (.01, .03)], ((i + 1.) * g, y + s * .06, -(i + 1.) * r - .12), "y", "messing", WHITE, 12, s=s)
        if k == 2:
            plaat(p, [(-.02, -.10), (-.02, -.16), (RUN + .02, -RISE - .16), (RUN + .02, -RISE - .10)], (), y * s + .066, s, .008, "lak", CRIM)
        posts_rail(p, k, .0, RUN, y, .08, s, -RISE + .08)
    p.sweep([(-.02, 0, -.45), (RUN + .02, 0, -RISE - .30)], [(-HALF + .1, -.04), (HALF - .1, -.04), (HALF - .1, .04), (-HALF + .1, .04)], {0: "ijzer", 1: "plankhout", 2: "plankhout"}[k], {0: "#2a6156", 1: WHT, 2: "#b9824a"}[k], True, up=(0, 0, 1))
    b = parts["LuchtBordes%d" % k]
    b.box(0, REST, -HALF + .1, HALF - .1, -.14, 0, mat, col, .008)
    m, c = {0: ("ijzer", IRON), 1: ("plankhout", WHT), 2: ("lak", SNOW)}[k]
    for s in (-1, 1):
        y = s * (HALF - .03)
        b.box(-.02, REST + .02, y - .06, y + .06, -.46, .10, m, c, .01); posts_rail(b, k, 0, REST, y, .08, s)
        b.box(REST / 2 - .10, REST / 2 + .10, y - .10, y + .10, -.70, -.40, m, c, .01)
    b.box(-.02, REST + .02, -HALF, HALF, -.50, -.42, {0: "ijzer", 1: "plankhout", 2: "plankhout"}[k], {0: "#2a6156", 1: WHT, 2: "#b9824a"}[k], .01)
    v = parts["LuchtStoep%d" % k]                                  # the stone before the lowest step: x 0 is where the stairs end
    v.box(-.5, 1.5, -HALF - .35, HALF + .35, -1.6, .0, "blok", STONE if k != 2 else "#dfe2e2", .03)
    v.box(.25, .75, -HALF + .2, HALF - .2, -.02, .012, "lak", YEL, .004)


def lift(parts, k):
    """The shaft: a frame of 3 by 3 m, open in the front (+y, the street) and at the back (-y, the deck). One storey high; the game stacks it."""
    s = parts["LuchtSchacht%d" % k]
    m, c = {0: ("ijzer", IRON), 1: ("plankhout", WHT), 2: ("lak", SNOW)}[k]
    a = 1.55
    for x in (-a, a):
        for y in (-a, a):
            if k == 2:
                s.cyl((x, y, 0), (x, y, SHAFT), .085, m, c, 16)
            else:
                s.box(x - .09, x + .09, y - .09, y + .09, 0, SHAFT, m, c, 0)
    for z in (0., SHAFT / 2):
        for y in (-a, a):
            if z:
                s.box(-a, a, y - .05, y + .05, SHAFT - .06, SHAFT + .06, m, c, .008)
        for x in (-a, a):
            s.box(x - .05, x + .05, -a, a, z + (SHAFT / 2 - .06), z + (SHAFT / 2 + .06), m, c, .008)
    for x in (-a, a):                                            # crosses in both sides
        for z in (0., SHAFT / 2):
            for q in (0, 1):
                s.cyl((x, -a, z + (.06 if q else SHAFT / 2 - .06)), (x, a, z + (SHAFT / 2 - .06 if q else .06)), .022, "ijzer" if k == 0 else "chroom" if k == 2 else "ijzer", "#2a6156" if k == 0 else WHITE if k == 2 else BLU, 6)
    s.cyl((-a, 0, 0), (-a, 0, SHAFT), .035, "chroom", WHITE, 8); s.cyl((a, 0, 0), (a, 0, SHAFT), .035, "chroom", WHITE, 8)
    t = parts["LuchtLiftkop%d" % k]                                # its roof, with the great wheel under it; z 0 is the top of the shaft
    if k == 0:
        turned(t, [(2.45, 0), (2.45, .10), (2.2, .18), (1.7, .75), (.9, 1.25), (.35, 1.45), (.30, 1.8), (.10, 1.9), (.05, 2.5), (.01, 2.7)], (0, 0, 0), "z", "ijzer", "#2f6f63", 32); turned(t, [(.13, 2.28), (.16, 2.40), (.13, 2.52), (.02, 2.56)], (0, 0, 0), "z", "messing", WHITE, 16)
        turned(t, [(2.44, .0), (.02, .0)], (0, 0, -.0), "z", "plankhout", "#e8dcc4", 32)
    elif k == 1:
        q = Part(); q.lathe(np.array([(2.7, 0), (2.7, .08), (.02, 1.9)]), "leien", "#3f86b8", 4, hard=20); t.put(q, yaw=PI / 4); q = Part(); q.lathe(np.array([(2.66, .01), (.02, .01)]), "plankhout", WHT, 4, hard=20); t.put(q, yaw=PI / 4)
        turned(t, [(.05, 1.8), (.05, 2.5), (.01, 2.55)], (0, 0, 0), "z", "messing", WHITE, 10); q = Part().plate(np.array([(0, 2.44), (.7, 2.32), (0, 2.18)]), (), .01, .02, "stof", RED); t.put(q, R=side(1))
    else:
        t.box(-2.1, 2.1, -2.1, 2.1, .0, .16, "lak", SNOW, .06); t.box(-2.13, 2.13, -2.13, 2.13, .05, .11, "lak", CRIM, .02); t.box(-.9, .9, -.9, .9, .16, .62, "lak", SNOW, .05)
    t.cyl((-.9, 0, -.42), (.9, 0, -.42), .05, "chroom", WHITE, 10)
    turned(t, [(.40, -.05), (.44, -.05), (.40, -.02), (.40, .02), (.44, .05), (.40, .05), (.06, .03), (.06, -.03), (.40, -.05)], (0, 0, -.46), "x", "messing", WHITE, 28)
    c_ = parts["LuchtKooi%d" % k]                                  # the cabin; z 0 is its floor
    body = {0: "#a32a20", 1: "#f4c21c", 2: "#c8283c"}[k]
    b = 1.32
    c_.box(-b, b, -b, b, -.12, 0, "plankhout", "#a9743f", .01)
    for x in (-b, b):
        s_ = np.sign(x)
        q = plaat(Part(), rrect(-b, b, .0, 2.5, .05, 2), [rrect(-b + .16, -.08, .85, 2.25, .18, 5), rrect(.08, b - .16, .85, 2.25, .18, 5)], abs(x), 1, .06, "lak", body); c_.put(q, yaw=-s_ * PI / 2)
        for j in range(2):
            c_.cyl((x - s_ * .12, -b + .2, .95), (x - s_ * .12, b - .2, .95), .022, "messing", WHITE, 8)
    for y in (-b, b):                                            # posts and a rounded lintel; he walks through
        for x in (-b, b):
            c_.box(x - .06, x + .06, y - .06, y + .06, 0, 2.5, "lak", body, .01)
        c_.box(-b, b, y - .05, y + .05, 2.28, 2.5, "lak", body, .01); c_.box(-b + .1, b - .1, y - .055, y + .055, 2.36, 2.42, "messing", WHITE, .004)
    c_.box(-b - .08, b + .08, -b - .08, b + .08, 2.5, 2.62, "lak", "#fff1d2", .03); turned(c_, [(.45, 0), (.40, -.08), (.01, -.10)][::-1], (0, 0, 2.5), "z", "lamp", rgb("#fff0d0"), 24)
    for x in (-b, b):
        c_.cyl((x * 1.13, 0, .2), (x * 1.13, 0, 2.3), .05, "chroom", WHITE, 10)


def gate(parts, k):
    """Where the stairs come down: two posts, a beam, and a train on a round blue sign that he understands without a word. x 0, walking through along x."""
    p = parts["LuchtPoort%d" % k]
    m, c, d = {0: ("ijzer", IRON, STONE), 1: ("plankhout", WHT, BLU), 2: ("lak", SNOW, CRIM)}[k]
    y = HALF + .12
    for s in (-1, 1):
        if k == 0:
            p.box(-.26, .26, s * y - .26, s * y + .26, -1.2, .9, "blok", STONE, .03); turned(p, [(.17, .9), (.12, 1.0), (.10, 1.2), (.085, 3.2), (.13, 3.3), (.09, 3.45)], (0, s * y, 0), "z", m, c, 18)
        elif k == 1:
            p.box(-.15, .15, s * y - .15, s * y + .15, -1.2, 3.45, m, c, .02); p.box(-.17, .17, s * y - .17, s * y + .17, .0, .5, m, d, .02)
        else:
            p.sweep([(0, s * (y + .25), -1.2), (0, s * (y + .05), 1.6), (0, s * (y - .10), 3.45)], [(-.09, -.09), (.09, -.09), (.09, .09), (-.09, .09)], m, c, True, up=(1, 0, 0))
        p.ball((0, s * y, 3.72), .20, "lamp", rgb("#ffe6b8"), 18, 11); p.cyl((0, s * y, 3.4), (0, s * y, 3.56), .07, m, c, 12)
    if k == 2:
        p.box(-.12, .12, -y - .1, y + .1, 3.16, 3.46, m, d, .06)
    else:
        t = np.linspace(-1, 1, 15); p.sweep([(0, y * q, 3.12 + .42 * (1 - q * q)) for q in t], [(-.07, -.11), (.07, -.11), (.07, .11), (-.07, .11)], m, c, True, up=(1, 0, 0))
        p.box(-.05, .05, -y, y, 2.98, 3.06, m, c, .01)
    z = 4.35                                                     # the sign: from both sides
    p.cyl((0, 0, 3.3), (0, 0, 3.8), .05, m, c, 10)
    turned(p, [(.80, -.07), (.86, -.05), (.86, .05), (.80, .07)], (0, 0, z), "x", "lak", WHT, 48)
    for s in (-1, 1):
        q = Part(); q.plate(circle(0, 0, .81, 48), (), .072, .004, "bord", "#1767b8")
        q.plate(rrect(-.36, .36, -.34, .42, .16, 6), [rrect(-.27, .27, .02, .30, .07, 5)], .080, .008, "bord", WHT)      # the face of a train, its window, its lamps, the rails below it
        for e in (-1, 1):
            q.plate(circle(e * .20, -.17, .075, 20), (), .086, .008, "bord", "#1767b8"); q.plate(np.array([(e * .20, -.38), (e * .30, -.38), (e * .44, -.60), (e * .33, -.60)])[::e], (), .080, .008, "bord", WHT)
        q.plate(rect(-.34, .34, -.52, -.47), (), .080, .008, "bord", WHT)
        p.put(q, [(0, 0, z)], R=FRONT if s > 0 else BACK)


def stage(parts):
    """Westerstad: 4 m of landing stage at the water: planks on piles, a rope, bollards and a ladder for who swims. y 0 is its middle, z 0 its floor."""
    p = parts["LuchtSteiger2"]
    rng = np.random.default_rng(31)
    for i in range(21):
        x = 4 * i / 21; c = np.array(rgb("#b98a55")); c[:3] *= rng.uniform(.84, 1.10)
        p.box(x + .012, x + 4 / 21 - .012, -1.65, 1.65, -.07, rng.uniform(-.006, .0), "plankhout", c, .008)
    for y in (-1.3, 0, 1.3):
        p.box(0, 4, y - .08, y + .08, -.30, -.07, "plankhout", "#8a6a48", 0)
    for s in (-1, 1):
        p.cyl((.25, s * 1.52, -5.5), (.25, s * 1.52, .62), .15, "plankhout", "#7d5f40", 14); p.cyl((.25, s * 1.52, .62), (.25, s * 1.52, .70), .17, "lak", SNOW, 14); p.cyl((.25, s * 1.52, .34), (.25, s * 1.52, .46), .156, "lak", CRIM, 14)
        p.pipe([(.25, s * 1.52, .52), (1.3, s * 1.56, .36), (2.25, s * 1.56, .30), (3.2, s * 1.56, .36), (4.25, s * 1.52, .52)], .028, "stof", "#e2cf9c", 7)
    p.box(.10, .40, -1.6, 1.6, -.52, -.30, "plankhout", "#7d5f40", .015)


def side_beam(parts):
    """Oosterstad: the hall also stands on the far side of the rails: 6 m of girder there, on brackets of the bridge. y 0 is the middle of its posts, the bridge lies at +y."""
    p = parts["LuchtLigger"]
    p.box(0, 6, -.45, .45, -.16, 0, "blok", STONE, .02)
    for y in (-.30, .30):
        p.box(0, 6, y - .04, y + .04, -.98, -.16, "ijzer", IRON, 0); p.box(0, 6, y - .14, y + .14, -1.04, -.96, "ijzer", IRON, .008)
    for i in range(5):
        x = .6 + i * 1.2; plaat(p, rrect(x - .46, x + .46, -.86, -.28, .12, 5), [rrect(x - .40, x + .40, -.80, -.34, .08, 5)], .37, -1, .03, "ijzer", "#2a6156")
    for x in (.0, 3.):
        p.box(x + .05, x + .15, .30, 3.4, -.70, -.40, "ijzer", IRON, .008)


def make(parts, seats):
    for k in range(3):
        for f in (deck, edge, corner, perron, legs, stairs, lift, gate):
            f(parts, k)
    side_beam(parts); stage(parts)


LOOSE = ()


def views(parts, out):
    for k in range(3):
        it, top = [], .60
        for i in range(4):
            for j in range(3):
                it.append((parts["LuchtDek%d" % k], (i * L - 2 * L, 7.4 + j * W, top)))
        yo = 7.4 + 3 * W
        for i in (0, 1, 3):
            it.append((parts["LuchtRand%d" % k], (i * L - 2 * L, yo, top)))
        for x in (-2 * L, 0, L, 2 * L):
            it.append((parts["LuchtPaal%d" % k], (x, yo - .12, top)))
        for i in range(8):
            it.append((parts["LuchtPerron%d" % k], (i * 5 - 20, 0, 0)))
        for x in (-20, -15, 10, 15):
            it.append((parts["LuchtHek%d" % k], (x, 0, 0)))
        it.append((parts["LuchtKop%d" % k], (-20, 0, 0)))
        gr = -8.6
        def leg(x, y, head):
            it.append((parts["LuchtVoet%d" % k], (x, y, gr))); it.append((parts["LuchtKroon%d" % k], (x, y, head)))
            q = Part(); q.put(parts["LuchtStam%d" % k].pack(), R=np.diag([1., 1., head - 2.5 - gr - 1.5])); it.append((q, (x, y, gr + 1.5)))
        for x in (-L, L):
            for y in (10., 19.):
                leg(x, y, top)
        for x in (-16., 16.):
            leg(x, 5., .25)
        z, y, H = top, yo, (top - gr) / 3
        for i in range(3):
            q = Part(); q.put(parts["LuchtTrap%d" % k].pack(), R=np.diag([1., 1., H / RISE])); it.append((q, (L / 2, y, z), PI / 2)); z -= H; y += RUN
            if i < 2:
                it.append((parts["LuchtBordes%d" % k], (L / 2, y, z), PI / 2)); y += REST
        it.append((parts["LuchtStoep%d" % k], (L / 2, y, z), PI / 2)); it.append((parts["LuchtPoort%d" % k], (L / 2, y + .4, z), PI / 2))
        lx = -8.
        n = 4
        for i in range(n):
            q = Part(); q.put(parts["LuchtSchacht%d" % k].pack(), R=np.diag([1., 1., (top + 3.1 - gr) / n / SHAFT])); it.append((q, (lx, yo + 1.6, gr + i * (top + 3.1 - gr) / n)))
        it.append((parts["LuchtLiftkop%d" % k], (lx, yo + 1.6, top + 3.1))); it.append((parts["LuchtKooi%d" % k], (lx, yo + 1.6, gr + 3.)))
        it += [(parts["TrackDek"], (x, 0, 0)) for x in range(-20, 20, 4)] if "TrackDek" in parts else []
        s = scene(it)
        look_at(s, {"lucht%d_a" % k: ((19, yo + 22, gr + 3.0), (0, 13, -2.5), 62), "lucht%d_b" % k: ((-2, yo + 15, gr + 1.7), (1, 6, gr + 5.2), 80),
                    "lucht%d_c" % k: ((12, 21, top + 1.9), (-5, 21, top - .6), 72), "lucht%d_d" % k: ((L / 2 + 4.2, y + 5.0, z + 1.7), (L / 2 - 1, y - 7, z + 3.6), 66)}, out, ground=gr)
