"""The steam train: engine No 1 "Westhaven" with its tender, and wooden coaches with open balconies. Every part that moves is a
piece of its own; IslandRailShow.cpp turns the wheels and pushes the rods. Measures that the game needs stand in MAAT."""
from werk import *

GREEN, RED_, DARK_, BLACK = "#1d6b38", "#c3261c", "#15512a", "#202226"
NUMBER = "1"
WHEEL, CRANK, LOOP = .90, .33, .45                      # radius of the drivers, of the crank, of every small wheel
AXLES, LEAD, TENDER = (1.1, 3.1, 5.1), (6.55, 8.35), (-8.75, -7.15, -5.75, -4.15)
CYL, ROD = 7.45, 2.75                                    # middle of the cylinders, length of the connecting rod
BOIL = 2.55                                              # height of the middle of the boiler


def star(r, k=.45, n=5, turn=PI / 2):
    a = turn + np.arange(2 * n) * PI / n
    q = np.where(np.arange(2 * n) % 2 == 0, r, r * k)
    return np.stack([q * np.cos(a), q * np.sin(a)], 1)


def engine(parts):
    e, g = parts["Stoom"], parts["StoomGlas"]
    # ---- frame and running boards
    for s in (-1, 1):
        q = np.array([(-2.7, 1.02), (-2.7, .72), (.0, .62), (6.0, .62), (6.4, .80), (8.9, .80), (8.9, 1.20), (-2.7, 1.20)])
        plaat(e, q, (), .60, s, .06, "lak", RED_)
        e.box(-.1, 8.95, s * .98, s * 1.46, 1.93, 1.99, "lak", BLACK, .01) if False else None
        path = [(-.05, s * 1.22, 1.62), (5.95, s * 1.22, 1.62), (6.35, s * 1.22, 1.50), (6.75, s * 1.22, 1.34), (8.95, s * 1.22, 1.34)]
        e.sweep(path, [(-.26, -.025), (.26, -.025), (.26, .025), (-.26, .025)], "ijzer", "#2b2d31", True, up=(0, 0, 1))
        e.sweep([(p[0], s * 1.47, p[2] - .05) for p in path], [(-.018, -.075), (.018, -.075), (.018, .075), (-.018, .075)], "lak", RED_, True, up=(0, 0, 1))
        e.sweep([(p[0], s * 1.485, p[2] + .012) for p in path], [(-.012, -.012), (.012, -.012), (.012, .012), (-.012, .012)], "messing", WHITE, True, up=(0, 0, 1))
        # arches over the drivers
        for x in AXLES:
            a = np.linspace(.22, PI - .22, 19)
            ro = WHEEL + .10
            arc = np.array([(x + ro * math.cos(t), WHEEL + ro * math.sin(t)) for t in a])
            keep = arc[:, 1] > 1.6
            arc = arc[keep]
            if len(arc) > 3:
                P = np.array([[(p[0], s * .72, p[1]) for p in arc], [(p[0], s * 1.10, p[1]) for p in arc]])
                e.sheet(P, "lak", GREEN, None, True, flip=s < 0)
                e.sheet(P, "lak", GREEN, None, True, flip=s > 0)
                e.pipe([(p[0], s * 1.10, p[1]) for p in arc], .018, "messing", WHITE, 6)
        # brackets under the board
        for x in (.4, 2.1, 4.1, 5.9):
            plaat(e, [(x - .02, 1.58), (x - .02, 1.2), (x + .02, 1.2), (x + .02, 1.58)], (), 1.2, s, .5, "ijzer", "#2b2d31")
        # steps to the cab, and in front
        for x, z0 in ((-1.4, 1.2), (8.0, 1.2)):
            for k in range(3):
                z = .42 + k * .32
                e.box(x - .24, x + .24, min(s * 1.16, s * 1.44), max(s * 1.16, s * 1.44), z, z + .035, "ijzer", "#3a3d41", .006)
            for d in (-.25, .25):
                e.box(x + d - .015, x + d + .015, min(s * 1.14, s * 1.42), max(s * 1.14, s * 1.42), .40, z0 + (.15 if x > 0 else .1), "lak", RED_, .004)
    e.box(-2.6, 8.8, -.55, .55, .95, 1.15, "ijzer", "#26282b", .02)
    # ---- firebox, boiler with its bands, smokebox
    fb = [(1.09, 1.25), (1.09, 2.6)] + [(1.09 * math.cos(t), 2.6 + 1.06 * math.sin(t)) for t in np.linspace(0, PI, 21)[1:-1]] + [(-1.09, 2.6), (-1.09, 1.25)]
    beam(e, -.02, 1.95, fb, "lak", GREEN)
    turned(e, [(1.0, 0), (1.0, .02), (1.085, .06), (1.06, .5), (1.0, 5.1)], (1.9, 0, BOIL), "x", "lak", GREEN, 56)
    for x, r in ((2.35, 1.075), (3.55, 1.048), (4.75, 1.032), (5.95, 1.016), (6.92, 1.006)):
        ring(e, x, 0, BOIL, r - .01, .085, .024, "messing", WHITE, 56)
    for x in (.1, 1.84):                                          # bands over the firebox
        hoop(e, x, fb, .08, .022, "messing", WHITE)
    turned(e, [(.98, 0), (1.07, .0), (1.07, 1.72), (1.05, 1.76), (.90, 1.76)], (6.98, 0, BOIL), "x", "ijzer", BLACK, 56)
    rivets(e, [(7.06, 1.07 * math.cos(t), BOIL + 1.07 * math.sin(t)) for t in np.arange(44) / 44 * 2 * PI], [(0, math.cos(t), math.sin(t)) for t in np.arange(44) / 44 * 2 * PI], .017, "ijzer", BLACK)
    rivets(e, [(8.62, 1.07 * math.cos(t), BOIL + 1.07 * math.sin(t)) for t in np.arange(44) / 44 * 2 * PI], [(0, math.cos(t), math.sin(t)) for t in np.arange(44) / 44 * 2 * PI], .017, "ijzer", BLACK)
    # the door of the smokebox: domed, hinges, a wheel with two handles, the number and a gold star
    turned(e, [(.98, -.02), (.98, .02), (.88, .035), (.86, .06), (.66, .13), (.40, .18), (.12, .20), (.01, .20)], (8.74, 0, BOIL), "x", "ijzer", "#2a2d31", 56, hard=24)
    ring(e, 8.79, 0, BOIL, .875, .05, .018, "messing", WHITE, 56)
    for z in (-.42, .42):
        e.box(8.84, 8.93, -.86, -.05, BOIL + z - .035, BOIL + z + .035, "ijzer", "#34383c", .012)
        e.cyl((8.86, -.90, BOIL + z - .08), (8.86, -.90, BOIL + z + .08), .04, "chroom", "#c9ccce", 10)
    e.cyl((8.93, 0, BOIL), (9.03, 0, BOIL), .05, "messing", WHITE, 12)
    e.pipe([(9.02, .15 * math.cos(t), BOIL + .15 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .014, "messing", WHITE, 6, loop=True)
    for t in (0, PI / 2, PI, 3 * PI / 2):
        e.cyl((9.02, 0, BOIL), (9.02, .15 * math.cos(t), BOIL + .15 * math.sin(t)), .011, "messing", WHITE, 6)
    plaat(e, circle(0, BOIL - .52, .21, 32), (), 0, 1, .03, "lak", RED_, None, 8.93)
    write_on(e, NUMBER, (8.935, 0, BOIL - .62), (0, -1, 0), (0, 0, 1), .29, .02, "messing", rgb(WHITE), FONT)
    # ---- on top: chimney with a brass crown, bell, domes, valves, whistle, lamp
    turned(e, [(.44, -.12), (.40, .02), (.31, .16), (.27, .30), (.29, .86), (.33, 1.05), (.45, 1.17), (.46, 1.24), (.41, 1.30)], (7.85, 0, BOIL + 1.05), "z", "ijzer", BLACK, 40, hard=45)
    turned(e, [(.30, 1.02), (.335, 1.05), (.455, 1.17), (.475, 1.21), (.465, 1.27), (.415, 1.315), (.36, 1.31), (.33, 1.24), (.33, .7)], (7.85, 0, BOIL + 1.05), "z", "messing", WHITE, 40, hard=45)
    turned(e, [(.33, 1.0), (.01, .98)], (7.85, 0, BOIL + 1.05), "z", "kool", "#0c0c0d", 24)
    for x, h, col in ((5.35, .62, "messing"), (3.05, .74, "messing")):
        turned(e, [(.52, -.18), (.50, -.05), (.42, .05), (.385, .16), (.385, h * .55), (.36, h * .72), (.27, h * .90), (.13, h * .985), (.01, h)], (x, 0, BOIL + 1.03), "z", "messing", WHITE, 44, hard=50)
        ring_ = [(x + .40 * math.cos(t), .40 * math.sin(t), BOIL + 1.03 + .17) for t in np.linspace(0, 2 * PI, 33)[:-1]]
        e.pipe(ring_, .018, "lak", RED_, 6, loop=True)
    e.cyl((1.25, 0, 3.6), (1.25, 0, 3.86), .20, "messing", WHITE, 24)
    for y in (-.09, .09):
        e.cyl((1.25, y, 3.86), (1.25, y, 4.02), .055, "messing", WHITE, 14)
        e.ball((1.25, y, 4.03), .058, "messing", WHITE, 12, 6)
    e.cyl((.62, .34, 3.55), (.62, .34, 3.82), .03, "messing", WHITE, 10)                    # the whistle
    turned(e, [(.055, 0), (.075, .02), (.075, .07), (.03, .08), (.03, .10), (.07, .11), (.07, .30), (.05, .335), (.015, .35), (.015, .40)], (.62, .34, 3.82), "z", "messing", WHITE, 18)
    for s in (-1, 1):                                                                            # the yoke of the bell (the bell itself swings)
        e.box(4.13, 4.27, s * .25 - .02, s * .25 + .02, BOIL + .98, BOIL + 1.46, "lak", RED_, .01)
        e.ball((4.2, s * .25, BOIL + 1.47), .04, "messing", WHITE, 10, 6)
    e.box(4.08, 4.32, -.3, .3, BOIL + .96, BOIL + 1.03, "lak", RED_, .015)
    # the big lamp before the chimney
    e.box(8.30, 8.62, -.16, .16, BOIL + 1.02, BOIL + 1.12, "ijzer", BLACK, .02)
    turned(e, [(.05, -.30), (.17, -.28), (.22, -.20), (.22, .16), (.255, .18), (.255, .235), (.225, .25), (.205, .235)], (8.45, 0, BOIL + 1.36), "x", "lak", RED_, 36)
    turned(e, [(.258, .165), (.262, .17), (.262, .24), (.235, .256), (.20, .256), (.205, .22)], (8.45, 0, BOIL + 1.36), "x", "messing", WHITE, 36)
    turned(e, [(.21, .235), (.14, .262), (.01, .275)], (8.45, 0, BOIL + 1.36), "x", "lamp", rgb("#fff3cf"), 28)
    turned(e, [(.09, .0), (.07, .07), (.10, .10), (.02, .15)], (8.40, 0, BOIL + 1.57), "z", "messing", WHITE, 18)
    # ---- pipes, rails, pumps
    for s in (-1, 1):
        rail(e, [(.15, s * 1.20, 2.72), (6.7, s * 1.13, 2.72), (7.4, s * 1.17, 2.72), (8.55, s * 1.17, 2.72)], .021, (), None)
        for x, d in ((.9, 1.09), (2.9, 1.04), (4.6, 1.02), (6.3, 1.0), (8.1, 1.05)):
            e.cyl((x, s * (d - .03), 2.72), (x, s * 1.165, 2.72), .013, "messing", WHITE, 8)
            e.ball((x, s * 1.165, 2.72), .034, "messing", WHITE, 10, 6)
        e.pipe([(.1, s * 1.13, 2.05), (2.4, s * 1.12, 2.05), (4.4, s * 1.09, 2.05), (4.75, s * 1.08, 2.0), (4.95, s * 1.02, 2.12), (5.0, s * .98, 2.35)], .032, "messing", WHITE, 9)
        e.pipe([(5.35, s * .34, 3.58), (5.5, s * .72, 3.4), (5.62, s * 1.02, 2.9), (5.66, s * 1.10, 2.4), (5.7, s * 1.08, 1.7)], .026, "ijzer", BLACK, 8)      # sand
        e.pipe([(7.45, s * .95, 2.05), (7.45, s * 1.12, 1.75), (7.45, s * 1.18, 1.36)], .13, "ijzer", BLACK, 16)                                            # steam to the cylinder
        # cylinders: red cladding with brass ends
        turned(e, [(.05, -.62), (.26, -.62), (.30, -.60), (.40, -.545), (.40, .545), (.30, .60), (.26, .62), (.05, .62)], (CYL, s * 1.18, .92), "x", "lak", RED_, 36)
        for d in (-.5, .5):
            ring(e, CYL + d, s * 1.18, .92, .398, .07, .014, "messing", WHITE, 36)
        turned(e, [(.24, .60), (.24, .635), (.12, .66), (.01, .665)], (CYL, s * 1.18, .92), "x", "messing", WHITE, 28)
        rivets(e, [(CYL + .612, s * 1.18 + .27 * math.cos(t), .92 + .27 * math.sin(t)) for t in np.arange(10) / 10 * 2 * PI], (1, 0, 0), .02, "chroom", "#c9ccce")
        e.box(CYL - .5, CYL + .5, min(s * .80, s * 1.38), max(s * .80, s * 1.38), 1.24, 1.34, "lak", RED_, .02)
        turned(e, [(.05, -.50), (.17, -.48), (.17, .48), (.05, .50)], (CYL, s * 1.12, 1.44), "x", "ijzer", BLACK, 24)                                         # the valve chest
        # guide bars of the crosshead
        for z in (.74, 1.10):
            e.box(5.32, 6.86, s * 1.18 - .05, s * 1.18 + .05, z - .025, z + .025, "chroom", "#c9ccce", .008)
        e.box(5.24, 5.34, min(s * .66, s * 1.26), max(s * .66, s * 1.26), .66, 1.22, "lak", RED_, .015)
        # springs over the leading wheels
        e.box(6.45, 8.45, s * .52 - .05, s * .52 + .05, .42, .56, "lak", RED_, .02)
        for x in LEAD:
            e.box(x - .12, x + .12, s * .52 - .08, s * .52 + .08, .33, .60, "ijzer", BLACK, .02)
        # brake blocks and hangers by the drivers
        for x in AXLES:
            e.box(x - WHEEL - .10, x - WHEEL - .03, s * .70, s * .80, .62, 1.0, "ijzer", "#3b3228", .015)
    # the air pump on the left, with its ribs
    for z0, z1, r in ((1.72, 2.12, .17), (2.22, 2.62, .15)):
        e.cyl((6.2, -1.20, z0), (6.2, -1.20, z1), r, "ijzer", BLACK, 20)
        for k in range(5):
            z = z0 + .05 + k * .075
            e.cyl((6.2, -1.20, z), (6.2, -1.20, z + .02), r + .03, "ijzer", "#2f3236", 20)
        e.cyl((6.2, -1.20, z1), (6.2, -1.20, z1 + .03), r + .02, "messing", WHITE, 20)
    e.cyl((6.2, -1.20, 2.12), (6.2, -1.20, 2.22), .05, "chroom", "#c9ccce", 10)
    # ---- the front: beam with rivets, buffers, coupling, cowcatcher, flag irons
    e.box(8.86, 9.02, -1.42, 1.42, .92, 1.36, "lak", RED_, .02)
    line(e, -1.36, 1.36, .97, 1.31, 0, 1, .02, .05, x=9.02)
    rivets(e, np.concatenate([row((9.02, -1.28, z), (9.02, 1.28, z), .16) for z in (1.02, 1.26)]), (1, 0, 0), .014, "lak", RED_)
    for s in (-1, 1):
        turned(e, [(.16, 0), (.16, .04), (.105, .06), (.095, .34), (.06, .34)], (9.02, s * .92, 1.14), "x", "ijzer", BLACK, 24)
        turned(e, [(.05, .32), (.05, .44), (.21, .46), (.225, .48), (.20, .515), (.01, .53)], (9.02, s * .92, 1.14), "x", "chroom", "#c9ccce", 30)
        turned(e, [(.09, 0), (.09, .16), (.115, .17), (.115, .20)], (8.98, s * 1.18, 1.56), "x", "messing", WHITE, 20)                                        # marker lamps
        turned(e, [(.10, .19), (.06, .215), (.005, .22)], (8.98, s * 1.18, 1.56), "x", "lamp", rgb("#fff0c8"), 18)
        e.cyl((9.05, s * 1.18, 1.36), (9.05, s * 1.18, 1.50), .02, "messing", WHITE, 8)
        rail(e, [(8.92, s * .62, 1.36), (8.92, s * .62, 1.95), (8.92, s * .30, 2.0)], .016, (), None) if False else None
    for y in np.linspace(-1.12, 1.12, 11):                         # the cowcatcher: bars that meet low in front
        k = 1 - (abs(y) / 1.25) ** 1.6
        e.sweep([(9.02, y, .93), (9.12 + .30 * k, y * .97, .62), (9.30 + .72 * k, y * .92, .20)], [(-.035, -.028), (.035, -.028), (.035, .028), (-.035, .028)], "lak", RED_, True, up=(0, 0, 1))
    pil = [(9.32 + .72 * (1 - (abs(y) / 1.25) ** 1.6), y * .92, .19) for y in np.linspace(-1.16, 1.16, 21)]
    e.sweep(pil, [(-.05, -.045), (.05, -.045), (.05, .045), (-.05, .045)], "lak", RED_, True, up=(0, 0, 1))
    e.sweep([(p[0] + .012, p[1], .245) for p in pil], [(-.05, -.008), (.05, -.008), (.05, .008), (-.05, .008)], "messing", WHITE, True, up=(0, 0, 1))
    # ---- the cab: walls with round-cornered windows, a curved roof, everything inside
    x0, x1, W, ZW = -2.62, .02, 1.46, 3.34
    for s in (-1, 1):
        o = np.array([(x0, 1.18), (x1, 1.18), (x1, ZW), (x0 + .02, ZW), (x0 + .02, 2.34), (x0 + .32, 2.16), (x0, 2.0)])
        holes = [rrect(-1.98, -1.18, 2.36, 3.10, .12), rrect(-1.0, -.30, 2.36, 3.10, .12)]
        plaat(e, o, holes, W, s, .05, "lak", RED_, "#e9d8b4")
        for h in (((-1.98, -1.18)), ((-1.0, -.30))):
            plaat(e, rrect(h[0] - .05, h[1] + .05, 2.31, 3.15, .16), [rrect(h[0] + .02, h[1] - .02, 2.38, 3.08, .10)], W + .02, s, .09, "lak", IVORY)
        g.quad((-.65, s * (W - .02), 2.73), (1, 0, 0), (0, 0, 1), .7, .74, "glas", (0, 0, 1, 1), rgb("#d9ecef"))
        line(e, x0 + .34, x1 - .08, 1.28, 2.20, W, s, .024, .12)
        write_on(e, "WESTHAVEN", (-1.16 , s * (W + .006), 1.62), (s, 0, 0), (0, 0, 1), .30, .012, "messing", rgb(WHITE), FONT)
        for x, z0, z1 in ((x0 - .03, 1.25, 2.9), (x0 + .16, 1.0, 1.9)):
            rail(e, [(x, s * (W + .03), z0), (x, s * (W + .03), z1)], .018, (0, 1), (.0, -s * .03, 0))
        # an arm rest of leather
        e.box(-1.98, -1.18, s * W - .07, s * W + .07, 2.28, 2.36, "stof", "#6d3a22", .03)
        # a folding seat for each of the two
        bench(e, -1.35, s * 1.05, .48, 1, 1.42, "#7a3b1f", None, "stof", .92, False)
        e.cyl((-1.62, s * 1.05, 1.36), (-1.62, s * 1.05, 1.78), .05, "ijzer", BLACK, 12)
    # front wall of the cab beside the firebox, with a window on each side
    roofz = lambda y: ZW - .06 + .70 * math.sin(PI * (y / 3.44 + .5)) ** .75
    inner = lambda y: 2.6 + 1.02 * math.sqrt(max(0., 1 - (y / 1.05) ** 2))
    for s in (-1, 1):
        o = [(s * 1.45, 1.3)] + [(s * y, roofz(s * y)) for y in np.linspace(1.45, .80, 6)] + [(s * y, inner(y)) for y in np.linspace(.80, 1.05, 6)] + [(s * 1.05, 1.3)]
        plaat(e, o, [rrect(min(s * 1.17, s * 1.36), max(s * 1.17, s * 1.36), 2.7, 3.35, .07)], 0, 1, .05, "lak", RED_, "#e9d8b4", x1)
    top = [(y, roofz(y)) for y in np.linspace(.80, -.80, 13)] + [(y, inner(abs(y))) for y in np.linspace(-.80, .80, 13)]
    plaat(e, top, (), 0, 1, .05, "lak", RED_, "#e9d8b4", x1)
    arc = [(-1.72 + 3.44 * t, ZW - .02 + .70 * math.sin(PI * t) ** .75) for t in np.linspace(0, 1, 25)]
    roof = arc + [(p[0] * .985, p[1] - .055) for p in arc[::-1]]
    beam(e, x0 - .42, x1 + .34, roof, "lak", "#1f2226")
    for s in (-1, 1):
        e.box(x0 - .42, x1 + .34, s * 1.70 - .03, s * 1.70 + .03, ZW - .10, ZW + .02, "lak", RED_, .015)
    for x in (x0 - .40, x1 + .32):
        hoop(e, x, arc, .06, .03, "messing", WHITE)
    for x in np.arange(x0 - .1, x1 + .2, .5):
        hoop(e, x, arc, .04, .016, "lak", "#2b2f34")
    e.box(-1.7, -.9, -.45, .45, ZW + .66, ZW + .74, "lak", "#2b2f34", .03)                                                                                   # the hatch
    e.box(x0, x1, -1.42, 1.42, 1.18, 1.34, "plankhout", "#7d5a3a", .01)
    e.box(x0 - .55, x0 + .02, -1.1, 1.1, 1.33, 1.355, "ijzer", "#4a4e52", .004)                                                                              # the plate to the tender
    # the back of the boiler: fire door, gauges, taps, levers
    plaat(e, [(p[0] * .985, p[1] if p[1] > 1.3 else 1.34) for p in fb], (), 0, -1, .03, "ijzer", "#2a2c30", None, -.03)
    rivets(e, [(-.06, p[0] * .93, 2.6 + (p[1] - 2.6) * .93) for p in fb[1:-1]], (-1, 0, 0), .017, "messing", WHITE)
    plaat(e, circle(0, 1.86, .30, 32), [circle(0, 1.86, .215, 32)], 0, -1, .05, "ijzer", "#3a3d42", None, -.06)
    plaat(e, circle(0, 1.86, .22, 32), (), 0, -1, .01, "vuur", rgb("#ff8a1e"), None, -.045)
    for s in (-1, 1):                                              # the two halves of the fire door stand open
        a = np.linspace(-PI / 2, PI / 2, 13)
        half = np.array([(s * (.02 + .235 * math.cos(t)), 1.86 + .235 * math.sin(t)) for t in a])
        plaat(e, half + [s * .30, 0], (), 0, -1, .025, "ijzer", "#4a4e54", None, -.12)
        e.box(-.12, -.06, s * .30 - .02, s * .30 + .02, 1.70, 2.02, "messing", WHITE, .008)
    for y, z, r in ((0, 3.05, .17), (-.42, 2.92, .12), (.42, 2.92, .12), (-.68, 2.62, .09), (.68, 2.62, .09)):
        turned(e, [(r, 0), (r + .02, .01), (r + .02, .05), (r - .005, .06)], (-.06, y, z), "x", "messing", WHITE, 28, s=-1)
        plaat(e, circle(y, z, r, 28), (), 0, -1, .002, "glowpaint", rgb("#fff9e6", .6), None, -.105)
        a = 2.2 + y * 3
        e.box(-.112, -.108, -.012, .012, 0, r * .82, "lak", RED_, 0) if False else None
        e.sweep([(-.112, y - .03 * math.cos(a), z - .03 * math.sin(a)), (-.112, y + r * .78 * math.cos(a), z + r * .78 * math.sin(a))], [(-.009, -.004), (.009, -.004), (.009, .004), (-.009, .004)], "lak", RED_, True, up=(1, 0, 0))
        for t in np.arange(9) / 8 * 1.5 * PI - PI * .25:
            e.box(-.108, -.106, y + (r - .03) * math.cos(t) - .006, y + (r - .03) * math.cos(t) + .006, z + (r - .03) * math.sin(t) - .006, z + (r - .03) * math.sin(t) + .006, "lak", INK, 0)
    e.pipe([(-.1, -.75, 2.45), (-.16, -.3, 2.52), (-.16, .3, 2.52), (-.1, .75, 2.45)], .035, "messing", WHITE, 10)
    for y in (-.62, -.36, .36, .62):
        e.cyl((-.16, y, 2.52), (-.16, y, 2.40), .016, "messing", WHITE, 8)
        e.pipe([(-.20, y + .06 * math.cos(t), 2.38 + .06 * math.sin(t)) for t in np.linspace(0, 2 * PI, 13)[:-1]], .010, "lak", RED_, 6, loop=True)
    e.pipe([(-.08, 0, 2.78), (-.22, 0, 2.78), (-.26, .12, 2.76), (-.26, .46, 2.70)], .022, "chroom", "#c9ccce", 8)               # the regulator
    e.ball((-.26, .47, 2.70), .038, "lak", RED_, 12, 7)
    e.pipe([(-.55, 1.12, 1.34), (-.62, 1.12, 2.15)], .022, "chroom", "#c9ccce", 8); e.ball((-.62, 1.12, 2.18), .04, "lak", RED_, 12, 7)
    for y in (-.25, .25):                                          # water glasses
        e.cyl((-.10, y, 2.60), (-.10, y, 2.84), .018, "glowpaint", rgb("#bfe8f2", .3), 8)
        for z in (2.59, 2.85):
            e.cyl((-.10, y, z - .02), (-.10, y, z + .02), .028, "messing", WHITE, 10)
    e.pipe([(-.7, .55, 3.98), (-.6, .52, 3.6)], .008, "messing", WHITE, 5); e.ball((-.60, .52, 3.57), .035, "hout", "#8a4a24", 10, 6)      # the cord of the whistle
    # ---- the tender
    t0, t1 = -9.72, -3.18
    e.box(t0 - .02, t1 + .02, -1.30, 1.30, .98, 1.22, "lak", RED_, .02)
    for s in (-1, 1):
        e.box(t0, t1, s * 1.36 - .05, s * 1.36 + .05, 1.0, 1.24, "lak", RED_, .015)
        e.box(t0, t1, s * 1.412 - .006, s * 1.412 + .006, 1.215, 1.235, "messing", WHITE, 0)
        o = np.array([(t0 + .04, 1.24), (t1 - .04, 1.24), (t1 - .04, 2.75), (t1 - .10, 2.92), (t1 - 1.0, 3.10), (t0 + 1.1, 3.10), (t0 + .10, 2.92), (t0 + .04, 2.75)])
        plaat(e, o, (), 1.38, s, .06, "lak", GREEN)
        e.pipe([(p[0], s * 1.36, p[1]) for p in o[2:]], .032, "messing", WHITE, 8)
        line(e, t0 + .16, t1 - .16, 1.36, 2.74, 1.38, s, .026, .14)
        line(e, t0 + .22, t1 - .22, 1.42, 2.68, 1.38, s, .010, .10, "#c43a2a", "lak")
        plaat(e, star(.40) + [(t0 + t1) / 2 - 1.95, 2.05], (), 1.398, s, .02, "messing", WHITE)
        write_on(e, "NR. " + NUMBER, ((t0 + t1) / 2 + .55 * 1, s * 1.386, 1.80), (s, 0, 0), (0, 0, 1), .66, .014, "messing", rgb(WHITE), FONT)
        rivets(e, np.concatenate([row((t0 + .1, s * 1.38, z), (t1 - .1, s * 1.38, z), .17) for z in (1.30, 2.81)] + [row((x, s * 1.38, 1.4), (x, s * 1.38, 2.7), .17) for x in (t0 + .1, t1 - .1)]), (0, s, 0), .013, "lak", GREEN)
        for x in (t0 + .02, t1 - .02):
            rail(e, [(x, s * 1.46, 1.32), (x, s * 1.46, 2.60)], .018, (0, 1), (0, -s * .08, 0))
        for k in range(2):
            z = .46 + k * .30
            e.box(t1 - .62, t1 - .16, min(s * 1.16, s * 1.42), max(s * 1.16, s * 1.42), z, z + .035, "ijzer", "#3a3d41", .006)
        for d in (-.64, -.14):
            e.box(t1 + d - .015, t1 + d + .015, min(s * 1.16, s * 1.40), max(s * 1.16, s * 1.40), .44, 1.02, "lak", RED_, .004)
    e.box(t0 + .06, t0 + .12, -1.34, 1.34, 1.24, 2.95, "lak", GREEN, .015)
    line(e, -1.2, 1.2, 1.36, 2.80, 0, -1, .024, .12, x=t0 + .06)
    e.box(t1 - .12, t1 - .06, -1.34, 1.34, 1.24, 2.35, "lak", GREEN, .015)
    e.box(t0 + .1, t0 + 2.0, -1.34, 1.34, 2.80, 2.88, "lak", DARK_, .01)
    e.cyl((t0 + .95, 0, 2.86), (t0 + .95, 0, 3.02), .34, "lak", DARK_, 28); e.cyl((t0 + .95, 0, 3.02), (t0 + .95, 0, 3.05), .37, "messing", WHITE, 28)
    e.box(t0 + 1.95, t0 + 2.02, -1.34, 1.34, 2.80, 3.16, "plankhout", "#8a6440", .01)
    e.box(t0 + 2.0, t1 - .1, -1.33, 1.33, 2.2, 2.30, "ijzer", BLACK, 0)
    rng = np.random.default_rng(4)
    coal(e, t0 + 2.02, t1 - .14, -1.32, 1.32, 2.45, rng)
    for s in (-1, 1):
        e.box(t1 - .5, t1 - .16, min(s * .75, s * 1.28), max(s * .75, s * 1.28), 1.24, 1.72, "hout", "#8a5a34", .02)             # tool boxes
    # its back: ladder, lamp, buffers
    for y in (-.62, -.30):
        e.cyl((t0 - .06, y, 1.05), (t0 - .06, y, 3.0), .016, "messing", WHITE, 8)
    for z in np.arange(1.25, 2.95, .27):
        e.cyl((t0 - .06, -.62, z), (t0 - .06, -.30, z), .013, "messing", WHITE, 8)
    e.box(t0 - .16, t0 + .0, -1.40, 1.40, .92, 1.32, "lak", RED_, .02)
    for s in (-1, 1):
        turned(e, [(.15, 0), (.10, .05), (.09, .20), (.21, .22), (.21, .26), (.01, .28)], (t0 - .16, s * .92, 1.12), "x", "ijzer", BLACK, 24, s=-1)
        turned(e, [(.10, 0), (.10, .10), (.01, .13)], (t0 + .06, s * 1.0, 2.55), "x", "lamp", rgb("#ff3a22"), 18, s=-1)
    e.box(t0 - .5, t0 - .1, -.07, .07, .98, 1.10, "ijzer", BLACK, .02)
    for x in ((TENDER[0] + TENDER[1]) / 2, (TENDER[2] + TENDER[3]) / 2):                                                           # bogies of the old kind
        old_bogie(e, x, (TENDER[1] - TENDER[0]))
    grime(e, ("lak",), .5, 1.5, .75)
    # ---- what moves
    w = parts["StoomWiel"]
    wheel(w, WHEEL, GAUGE / 2 - .02, 1, 15, .17, col=RED_, line=IVORY, crank=CRANK, weight=.62)
    q = Part(); wheel(q, WHEEL, GAUGE / 2 - .02, -1, 15, .17, col=RED_, line=IVORY, crank=CRANK, weight=.62)
    w.put(q, R=roty(-PI / 2))                                   # the left crank stands a quarter turn further
    w.cyl((0, -.72, 0), (0, .72, 0), .09, "chroom", "#8f959a", 16)
    l = parts["LoopWiel"]
    for s in (-1, 1):
        wheel(l, LOOP, GAUGE / 2 - .02, s, 9, .10, rim=.06, col=RED_, line=IVORY)
    l.cyl((0, -.72, 0), (0, .72, 0), .06, "chroom", "#8f959a", 12)
    k = parts["StoomKoppel"]                                     # the coupling rod: its pins at x -2, 0 and 2, in the plane y 0
    bar(k, -2.0, 2.0, .062, .045); 
    for x in (-2.0, 0, 2.0):
        k.cyl((x, -.035, 0), (x, .035, 0), .105, "chroom", "#cfd2d4", 22); k.cyl((x, .034, 0), (x, .06, 0), .05, "messing", WHITE, 14)
    d = parts["StoomDrijf"]                                      # the connecting rod: from the crank (0) to the crosshead (ROD)
    bar(d, 0, ROD, .075, .05)
    d.cyl((0, -.045, 0), (0, .045, 0), .135, "chroom", "#cfd2d4", 24); d.cyl((0, .044, 0), (0, .075, 0), .062, "messing", WHITE, 14)
    d.cyl((ROD, -.04, 0), (ROD, .04, 0), .085, "chroom", "#cfd2d4", 20)
    c = parts["StoomKruis"]                                      # crosshead and piston rod
    c.box(-.16, .16, -.055, .055, -.155, .155, "chroom", "#b9bdc0", .02); c.cyl((.1, 0, 0), (1.35, 0, 0), .038, "chroom", "#e6e8ea", 14)
    b = parts["StoomBel"]                                        # the bell, hanging from its pivot (0,0,0); it swings along the train
    turned(b, [(.03, -.05), (.07, -.07), (.10, -.12), (.115, -.24), (.15, -.33), (.19, -.39), (.185, -.41), (.16, -.40), (.12, -.30), (.09, -.15), (.02, -.09)][::-1], (0, 0, 0), "z", "messing", WHITE, 32, hard=60)
    b.cyl((0, -.25, 0), (0, .25, 0), .022, "ijzer", BLACK, 10); b.cyl((0, 0, -.08), (0, 0, -.40), .012, "ijzer", BLACK, 6); b.ball((0, 0, -.42), .035, "ijzer", BLACK, 10, 6)





# ================================================================== the wooden coach
BAYS, BAY, CW = 7, 1.85, 1.42                                 # bays along the coach, their length, half the width


def coach(parts, name="Rijtuig", wall="#8f1d1d", upper=IVORY, seat="#23603a"):
    b, g = parts[name], parts[name + "Glas"]
    X = BAYS * BAY / 2 + .06
    ends, zs, zw0, zw1, zt = 7.66, .92, 1.92, 3.02, 3.42
    holes = []
    for k in range(BAYS):
        c = (k - (BAYS - 1) / 2) * BAY
        holes.append((c - .62, c + .62))
    arch = lambda a, c, z0, z1, d=0.: np.vstack([rrect(a + d, c - d, z0 + d, z1 - d, .10, 4)])
    for s in (-1, 1):
        # outside: a lower half with panels, an upper half with windows, a waist rail between them
        plaat(b, rect(-X, X, zs, 1.80), (), CW, s, .05, "lak", wall)
        plaat(b, rect(-X, X, 1.80, zt), [arch(a, c, zw0, zw1) for a, c in holes], CW, s, .05, "lak", upper)
        b.box(-X, X, s * CW - .01, s * CW + .030, 1.755, 1.825, "hout", "#8a4f28", .012)
        b.box(-X, X, s * CW - .01, s * CW + .030, zt - .07, zt + .02, "hout", "#8a4f28", .012)
        b.box(-X, X, s * CW - .01, s * CW + .022, zs - .02, zs + .05, "lak", INK, .008)
        for k, (a, c) in enumerate(holes):
            plaat(b, arch(a - .06, c + .06, zw0 - .06, zw1 + .06), [arch(a, c, zw0, zw1, .015)], CW + .018, s, .10, "hout", "#9a5a2e")
            line(b, a - .14, c + .14, zs + .12, 1.70, CW, s, .02, .09)
            g.quad(((a + c) / 2, s * (CW - .015), (zw0 + zw1) / 2), (s * -1.0, 0, 0), (0, 0, 1), c - a, zw1 - zw0, "glas", (0, 0, 1, 1), rgb("#e4f1ee"))
            b.box(a - .02, c + .02, s * CW - .06, s * CW + .045, zw0 - .10, zw0 - .055, "hout", "#8a4f28", .008)
        for x in [-X + .04] + [(k - (BAYS - 1) / 2) * BAY + BAY / 2 for k in range(BAYS - 1)] + [X - .04]:                 # pilasters between the windows
            b.box(x - .045, x + .045, s * CW - .005, s * CW + .02, 1.83, zt - .07, "hout", "#9a5a2e", .008)
        write_on(b, "WESTHAVEN", (0, s * (CW + .006), 3.13), (s, 0, 0), (0, 0, 1), .22, .012, "messing", rgb(WHITE), FONT, spacing=1.5)
        # inside: panels to the waist, cream above, a rail under the windows
        plaat(b, rect(-X + .05, X - .05, FLOOR, 1.86), (), CW - .055, -s, .02, "hout", "#a86a38") if False else None
        plaat_in(b, rect(-X + .05, X - .05, FLOOR, zt), [arch(a, c, zw0, zw1) for a, c in holes], CW - .052, s, .02, "hout", "#b57a45")
        b.box(-X + .05, X - .05, s * (CW - .10), s * (CW - .055), 1.80, 1.87, "hout", "#7a4322", .012)
        for a, c in holes:                                       # curtains, tied back
            for d, e_ in ((a - .03, 1), (c + .03, -1)):
                curtain(b, d, e_, s * (CW - .10), zw0 - .02, zw1 + .10, "#a8262c", s)
            b.cyl((a - .12, s * (CW - .11), zw1 + .12), (c + .12, s * (CW - .11), zw1 + .12), .012, "messing", WHITE, 8)
    # ends: a wall with an open door in the middle and a small window on each side
    for k in (-1, 1):
        o = [(-CW, zs), (CW, zs), (CW, zt), (.8, zt + .22), (-.8, zt + .22), (-CW, zt)]
        door = np.array([(-.40, FLOOR), (.40, FLOOR), (.40, 2.95), (.32, 3.06), (-.32, 3.06), (-.40, 2.95)])
        win = [rrect(-1.18, -.62, zw0, 2.95, .1), rrect(.62, 1.18, zw0, 2.95, .1)]
        plaat(b, o, [door] + win, 0, k, .06, "lak", wall, "#b57a45", k * X)
        plaat(b, [(-CW + .05, FLOOR), (CW - .05, FLOOR), (CW - .05, zt), (.8, zt + .2), (-.8, zt + .2), (-CW + .05, zt)], [door] + win, 0, -k, .02, "hout", "#b57a45", None, k * (X - .08))
        plaat(b, np.array([(-.47, FLOOR), (.47, FLOOR), (.47, 2.98), (.37, 3.13), (-.37, 3.13), (-.47, 2.98)]), [door * [1, 1] + [0, .001]], 0, k, .09, "hout", "#7a4322", None, k * (X + .015))
        for y in (-.9, .9):
            plaat(b, rrect(y - .34, y + .34, zw0 - .06, 3.01, .13), [rrect(y - .27, y + .27, zw0 + .01, 2.94, .09)], 0, k, .09, "hout", "#9a5a2e", None, k * (X + .015))
            g.quad((k * (X - .03), y, 2.44), (0, k * 1.0, 0), (0, 0, 1), .56, 1.03, "glas", (0, 0, 1, 1), rgb("#e4f1ee"))
        # the balcony: planks, an iron railing with curls, steps down on both sides, posts that carry the roof, a brake wheel
        x0, x1 = k * X, k * ends
        b.box(min(x0, x1), max(x0, x1), -CW, CW, .90, FLOOR, "plankhout", "#8a6440", .01)
        b.box(x1 - .04, x1 + .04, -CW, CW, .82, FLOOR + .01, "lak", INK, .01)
        for s in (-1, 1):
            y0, y1 = .42, CW - .06
            fence(b, (x1 - k * .05, s * y0, FLOOR), (x1 - k * .05, s * y1, FLOOR), .95)
            b.cyl((x1 - k * .05, s * y1, FLOOR), (x1 - k * .05, s * y1, 3.40), .032, "lak", INK, 12)
            for z, r in ((2.0, .05), (1.2, .05), (3.2, .055)):
                b.ball((x1 - k * .05, s * y1, z), r, "messing", WHITE, 12, 7)
            b.pipe([(x1 - k * .05, s * y1, 3.0), (x1 - k * .14, s * y1, 3.2), (x1 - k * .34, s * y1, 3.38)], .016, "lak", INK, 7)
            for j in range(3):
                z = .82 - j * .24
                b.box(min(x0, x1) + .22, max(x0, x1) - .22, min(s * (CW - .05 + .0), s * (CW + .16)), max(s * (CW - .05), s * (CW + .16)), z - .03, z, "plankhout", "#9a7048", .008)
            for x in (min(x0, x1) + .22, max(x0, x1) - .22):
                b.box(x - .012, x + .012, min(s * (CW - .06), s * (CW + .15)), max(s * (CW - .06), s * (CW + .15)), .30, .98, "lak", INK, .004)
            rail(b, [(x0 + k * .06, s * (CW + .02), 1.15), (x0 + k * .06, s * (CW + .02), 2.35)], .018, (0, 1), (-k * .07, 0, 0))
        b.cyl((x1 - k * .16, -.62, FLOOR), (x1 - k * .16, -.62, 2.18), .022, "ijzer", INK, 10)
        b.pipe([(x1 - k * .16 + .17 * math.cos(t), -.62 + .17 * math.sin(t), 2.18) for t in np.linspace(0, 2 * PI, 21)[:-1]], .016, "messing", WHITE, 7, loop=True)
        for t in (0, 2.1, 4.2):
            b.cyl((x1 - k * .16, -.62, 2.18), (x1 - k * .16 + .17 * math.cos(t), -.62 + .17 * math.sin(t), 2.18), .010, "messing", WHITE, 6)
        b.box(min(x1, k * 8.05), max(x1, k * 8.05), -.07, .07, .90, 1.02, "ijzer", INK, .02)
        # a lantern over the door
        turned(b, [(.05, 0), (.09, .03), (.09, .20), (.05, .25)], (k * (X + .16), 0, 3.14), "z", "messing", WHITE, 14); b.cyl((k * (X + .16), 0, 3.17), (k * (X + .16), 0, 3.34), .072, "lamp", rgb("#ffe0a0"), 14)
        for s in (-1, 1):                                        # red lamps on the last corner
            turned(b, [(.07, 0), (.07, .08), (.05, .11), (.01, .115)], (k * (ends - .02), s * 1.16, .98), "x", "lamp" , rgb("#ff3a22"), 14, s=k)
    # the floor and the frame, truss rods, boxes, bogies
    b.box(-X, X, -CW + .04, CW - .04, .88, FLOOR, "plankhout", "#a87a4c", 0)
    for s in (-1, 1):
        b.box(-ends, ends, s * 1.12 - .06, s * 1.12 + .06, .70, .92, "lak", INK, .015)
        b.pipe([(-4.6, s * .9, .74), (-1.7, s * .9, .36), (1.7, s * .9, .36), (4.6, s * .9, .74)], .022, "ijzer", "#4a4e52", 7)
        for x in (-1.7, 1.7):
            b.cyl((x, s * .9, .36), (x, s * .9, .74), .035, "ijzer", "#4a4e52", 8)
        b.box(-1.1, 1.1, min(s * .55, s * 1.05), max(s * .55, s * 1.05), .40, .74, "hout", "#6b4022", .03)
        for x in (-.7, 0, .7):
            b.box(x - .05, x + .05, s * 1.055 - .01, s * 1.055 + .01, .52, .62, "messing", WHITE, .005)
    b.cyl((-3.0, 0, .56), (-1.4, 0, .56), .20, "ijzer", INK, 20)
    for x in (-5.35, 5.35):
        old_bogie(b, x, 1.9, INK)
    # ---- the roof with its lantern of coloured glass
    arc = [(-1.62 + 3.24 * t, zt - .02 + .36 * math.sin(PI * t) ** .8) for t in np.linspace(0, 1, 25)]
    left, right = [p for p in arc if p[0] < -.62], [p for p in arc if p[0] > .62]
    for part_ in (left, right):
        low = [(p[0] * .985, p[1] - .05) for p in part_[::-1]]
        beam(b, -ends - .02, ends + .02, list(part_) + low, "lak", "#d9d2bf")
    zr = zt + .30
    for s in (-1, 1):
        wins = [rrect(c - .30, c + .30, zr + .06, zr + .26, .05, 3) for c in np.arange(-6, 7) * .98]
        plaat(b, rect(-X - .25, X + .25, zr - .04, zr + .34), wins, .66, s, .05, "hout", "#8a4f28")
        cols = ("#ffd36b", "#ff8a5a", "#8fd67a", "#7ac6e8")
        for i, c in enumerate(np.arange(-6, 7) * .98):
            b.quad((c, s * .635, zr + .16), (-s, 0, 0), (0, 0, 1), .60, .20, "glowpaint", (0, 0, 1, 1), rgb(cols[i % 4], .85))
            b.quad((c, s * .610, zr + .16), (s, 0, 0), (0, 0, 1), .60, .20, "schijn", (0, 0, 1, 1), rgb(cols[i % 4]))
    top = [(-.80 + 1.6 * t, zr + .32 + .16 * math.sin(PI * t)) for t in np.linspace(0, 1, 15)]
    beam(b, -X - .45, X + .45, top + [(p[0] * .97, p[1] - .045) for p in top[::-1]], "lak", "#d9d2bf")
    for k in (-1, 1):
        plaat(b, [(-.66, zr - .1), (.66, zr - .1), (.66, zr + .32), (0, zr + .46), (-.66, zr + .32)], (), 0, k, .05, "hout", "#8a4f28", None, k * (X + .25))
        hoop(b, k * (ends + .01), arc, .06, .10, "hout", "#8a4f28", -.07)
    for x in (-4.4, 0, 4.4):
        turned(b, [(.10, 0), (.10, .12), (.17, .15), (.17, .19), (.02, .26)], (x, 0, zr + .46), "z", "ijzer", "#6a6e72", 16)
    # ceiling inside
    inn = [(-CW + .06, zt - .04), (-.66, zt + .22), (-.60, zt + .24)]
    for s in (-1, 1):
        q = [(s * p[0] * -1, p[1]) for p in inn]
        P = np.array([[(-X + .06, y, z) for y, z in q], [(X - .06, y, z) for y, z in q]])
        b.sheet(P, "hout", "#d8b27a", None, False, flip=s < 0)
    # ---- the furniture: at every window two seats that face each other and a little table with a lamp
    rng = np.random.default_rng(11)
    seats = []
    for i in range(BAYS):
        c = (i - (BAYS - 1) / 2) * BAY
        for s in (-1, 1):
            for f in (-1, 1):
                x = c - f * .30
                bench(b, x, s * .90, .84, f, FLOOR, seat)
                for y in (.72, 1.10):
                    seats.append((x - f * .28, s * y, FLOOR + .45, 0. if f > 0 else 180.))
            b.box(c - .19, c + .19, min(s * 1.0, s * 1.35), max(s * 1.0, s * 1.35), FLOOR + .70, FLOOR + .735, "hout", "#7a4322", .012)
            b.cyl((c, s * 1.18, FLOOR), (c, s * 1.18, FLOOR + .70), .022, "messing", WHITE, 10)
            turned(b, [(.06, 0), (.06, .015), (.015, .03), (.015, .18)], (c, s * 1.26, FLOOR + .735), "z", "messing", WHITE, 14)
            turned(b, [(.095, .15), (.05, .27), (.045, .27)], (c, s * 1.26, FLOOR + .735), "z", "schijn", rgb("#ff9a5a"), 16)
            if rng.random() < .6:                                  # a cup or a bottle of lemonade
                y = s * (1.06 + .08 * rng.random())
                turned(b, [(.028, 0), (.034, .08), (.03, .08), (.026, .015)], (c + rng.uniform(-.12, .12), y, FLOOR + .735), "z", "gloss", ("#ffffff", "#ff8fb8", "#ffcd28", "#5fc3e8")[rng.integers(4)], 12)
            # the net for luggage, and what lies in it
            b.pipe([(c - .8, s * 1.02, 3.10), (c + .8, s * 1.02, 3.10)], .013, "messing", WHITE, 7)
            for d in np.linspace(-.8, .8, 9):
                b.pipe([(c + d, s * 1.02, 3.10), (c + d, s * 1.20, 3.05), (c + d, s * 1.34, 3.10)], .006, "messing", WHITE, 4)
            if rng.random() < .8:
                case(b, c + rng.uniform(-.4, .4), s * 1.19, 3.115, rng)
    for x in np.arange(-5, 6, 2.5):
        turned(b, [(.02, .28), (.02, .12), (.10, .08), (.13, .0), (.02, -.05)][::-1], (x, 0, zt + .18), "z", "messing", WHITE, 16)
        b.ball((x, 0, zt + .14), .095, "schijn", rgb("#ffdca0"), 14, 8)
    b.box(-X + .3, X - .3, -.28, .28, FLOOR, FLOOR + .012, "stof", "#8c2430", 0)                                          # a red carpet
    for s in (-1, 1):
        b.box(-X + .3, X - .3, s * .25 - .02, s * .25 + .02, FLOOR + .010, FLOOR + .016, "stof", "#d8a840", 0)
    grime(b, ("lak",), .5, 1.25, .6)
    return seats






def make(parts, seats):
    engine(parts)
    seats["Steam"] = coach(parts)


def views(parts, out):
    # the engine as it stands, with its wheels and rods in place
    items = [(parts["Stoom"], (0, 0, 0)), (parts["StoomGlas"], (0, 0, 0))]
    for x in AXLES:
        items.append((parts["StoomWiel"], (x, 0, WHEEL)))
    for x in LEAD + TENDER:
        items.append((parts["LoopWiel"], (x, 0, LOOP)))
    items.append((parts["StoomKoppel"], (AXLES[1] + CRANK, .98, WHEEL))); items.append((parts["StoomKoppel"], (AXLES[1], -.98, WHEEL + CRANK)))
    px = AXLES[1] + CRANK
    items.append((parts["StoomDrijf"], (px, 1.10, WHEEL))); items.append((parts["StoomKruis"], (px + ROD, 1.18, .92)))
    items.append((parts["StoomDrijf"], (AXLES[1], -1.10, WHEEL + CRANK * .5))); items.append((parts["StoomKruis"], (AXLES[1] + ROD, -1.18, .92)))
    items.append((parts["StoomBel"], (4.2, 0, BOIL + 1.45)))
    loc = scene(items)
    look_at(loc, {"stoom_a": ((17.5, 9.5, 3.2), (3.0, 0, 1.9), 42), "stoom_b": ((3.5, 13., 2.4), (0.2, 0, 2.0), 72), "stoom_c": ((12.5, -4.2, 2.6), (7.0, 0, 2.2), 55),
                  "stoom_d": ((-15, 7, 9.4), (4, 0, 2.0), 60), "stoom_e": ((-3.6, .5, 3.0), (0, -.1, 2.4), 80)}, out, ground=-.2)
    c = [(parts["Rijtuig"], (0, 0, 0)), (parts["RijtuigGlas"], (0, 0, 0))] + [(parts["LoopWiel"], (x, 0, LOOP)) for x in (-6.3, -4.4, 4.4, 6.3)]
    look_at(scene(c), {"rijtuig_a": ((10.5, 9.5, 3.4), (0.5, 0, 2.0), 50), "rijtuig_b": ((0, 5.2, 2.6), (.6, 0, 2.2), 62), "rijtuig_c": ((-6.2, 0, 2.7), (3, .2, 2.1), 80), "rijtuig_d": ((12, 1.2, 2.6), (5, 0, 2.0), 45)}, out, ground=-.2)


MAAT = dict(axles=AXLES, lead=LEAD, tender=TENDER)
