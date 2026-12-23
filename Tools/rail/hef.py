"""The forklift truck of Containerhaven, and the crates it carries all day. Axes: +x the way it looks, z 0 the ground, x 0 the middle between its wheels.
The crates stand on the forks with their middle 1.92 m in front of it (Heftruck::Reach in IslandRailHef.h) and are .96 m high with their pallet."""
from werk import *
from stoom import star

YEL, YE2, GRA, INKY, STEEL = "#f7b51f", "#e79a10", "#3b4147", "#1d2023", "#9aa1a7"
REACH, TALL = 1.92, 2.16


def truck(p):
    # the body: a long low box, the fenders over the front wheels, the heavy weight behind
    p.box(-.98, .60, -.50, .50, .20, .60, "lak", YEL, .05)
    p.box(-1.24, -.50, -.58, .58, .30, 1.00, "lak", GRA, .13)
    p.box(-1.20, -.52, -.54, .54, .96, 1.06, "lak", YEL, .04)
    for s in (-1, 1):
        o = [(.62 + .42 * math.cos(a), .32 + .42 * math.sin(a)) for a in np.linspace(-.05, PI + .05, 17)]
        i = [(.62 + .355 * math.cos(a), .32 + .355 * math.sin(a)) for a in np.linspace(PI + .05, -.05, 17)]
        plaat(p, o + i, (), .60, s, .16, "lak", YE2)
        p.box(-.42, .16, *sorted((s * .49, s * .66)), .18, .24, "ijzer", INKY, .015)                             # a step to get in by
        p.box(-1.10, -.54, *sorted((s * .575, s * .59)), .62, .72, "lak", YEL, 0)
    # black and yellow stripes across its back
    for k in range(7):
        y = -.45 + k * .15
        p.box(-1.262, -1.238, y - .075, y + .075, .42, .56, "lak", YEL if k % 2 else INKY, 0)
    plaat(p, [(.17 * math.cos(a), .80 + .17 * math.sin(a)) for a in np.linspace(0, 2 * PI, 30, endpoint=False)], (), 0, -1, .02, "lak", "#ffffff", None, -1.25)
    plaat(p, [(y, .80 + z) for y, z in star(.145, .45)], (), 0, -1, .02, "lak", "#d8332a", None, -1.262)
    # floor, seat, the board in front of him with its wheel and levers
    p.box(-.50, .52, -.46, .46, .58, .62, "ijzer", INKY, 0)
    p.box(-.62, -.10, -.27, .27, .88, 1.02, "stof", "#24508f", .05); p.box(-.72, -.58, -.27, .27, 1.00, 1.56, "stof", "#24508f", .06); p.box(-.60, -.14, -.23, .23, .60, .90, "ijzer", INKY, .02)
    p.box(.36, .56, -.48, .48, .60, 1.12, "lak", YEL, .05); p.box(.33, .52, -.40, .40, 1.10, 1.16, "ijzer", INKY, .02)
    p.cyl((.40, .0, 1.12), (.23, .0, 1.33), .030, "ijzer", INKY, 10)
    n = np.array([-.71, 0, .71]); c = np.array([.22, 0, 1.34]); a = np.array([.71, 0, .71])
    p.pipe([tuple(c + .165 * (math.cos(t) * a + math.sin(t) * np.array([0, 1., 0]))) for t in np.linspace(0, 2 * PI, 29)], .017, "ijzer", INKY, 8)
    for t in (PI / 2, 7 * PI / 6, 11 * PI / 6):
        p.cyl(tuple(c), tuple(c + .165 * (math.cos(t) * a + math.sin(t) * np.array([0, 1., 0]))), .012, "ijzer", STEEL, 6)
    p.ball(tuple(c), .035, "lak", YEL, 10, 6)
    for k, col in enumerate(("#d8332a", "#2f8f4e", "#2f6fd8")):
        q = (.42, -.18 - k * .08, 1.15); p.cyl(q, (.38, q[1], 1.29), .010, "ijzer", STEEL, 6); p.ball((.38, q[1], 1.30), .026, "lak", col, 10, 6)
    # the cage over his head
    for s in (-1, 1):
        p.pipe([(.47, s * .45, 1.0), (.38, s * .45, 1.70), (.28, s * .44, 2.06), (.10, s * .43, 2.14), (-.62, s * .43, 2.14), (-.80, s * .44, 2.02), (-.86, s * .46, 1.02)], .034, "lak", INKY, 10)
    for x in np.linspace(-.60, .16, 7):
        p.box(x - .025, x + .025, -.43, .43, 2.13, 2.17, "lak", INKY, .008)
    p.cyl((.29, -.44, 2.05), (.29, .44, 2.05), .030, "lak", INKY, 10); p.cyl((-.81, -.44, 1.99), (-.81, .44, 1.99), .030, "lak", INKY, 10)
    # its lamps: two in front, two red ones behind, an orange one on the roof
    for s in (-1, 1):
        turned(p, [(.02, .0), (.075, .01), (.085, .07), (.06, .12), (.01, .13)], (.37, s * .50, 1.52), "x", "lak", INKY, 18, s=-1); turned(p, [(.068, 0), (.005, .015)], (.372, s * .50, 1.52), "x", "schijn", "#fff1cf", 18)
        p.box(-1.252, -1.232, *sorted((s * .40, s * .52)), .84, .92, "schijn", "#ff3a24", .004)
    turned(p, [(.075, 0), (.075, .03), (.02, .035)], (-.50, 0, 2.17), "z", "ijzer", INKY, 18); turned(p, [(.058, .03), (.060, .10), (.045, .135), (.005, .145)], (-.50, 0, 2.17), "z", "schijn", "#ff9a1a", 18)
    # the mast that stays where it is: two channels, bars across, the ram in the middle
    for s in (-1, 1):
        for y0, y1, x0, x1 in ((.38, .42, .82, .96), (.33, .42, .82, .845), (.33, .42, .935, .96)):
            p.box(x0, x1, *sorted((s * y0, s * y1)), .08, TALL, "ijzer", INKY, 0)
        p.cyl((.50, s * .36, .84), (.84, s * .36, 1.06), .035, "chroom", WHITE, 12); p.cyl((.30, s * .36, .71), (.60, s * .36, .905), .052, "lak", INKY, 12)
    for z in (.14, 1.12, TALL - .06):
        p.box(.80, .845, -.42, .42, z - .05, z + .05, "ijzer", INKY, 0)


def inner(p):
    """The part of the mast that slides up in it."""
    for s in (-1, 1):
        for y0, y1, x0, x1 in ((.295, .325, .85, .93), (.25, .325, .85, .87), (.25, .325, .91, .93)):
            p.box(x0, x1, *sorted((s * y0, s * y1)), .12, TALL - .06, "ijzer", STEEL, 0)
        p.cyl((.875, s * .13, .16), (.875, s * .13, TALL - .16), .026, "chroom", WHITE, 12)
        turned(p, [(.06, -.02), (.06, -.012), (.045, -.012), (.045, .012), (.06, .012), (.06, .02)], (.875, s * .13, TALL - .12), "y", "ijzer", INKY, 18)
        p.box(.90, .915, s * .13 - .022, s * .13 + .022, .30, TALL - .10, "ijzer", INKY, 0)                       # the chain
    for z in (.20, TALL - .10):
        p.box(.85, .89, -.325, .325, z - .035, z + .035, "ijzer", STEEL, 0)


def fork(p):
    """What goes up and down: z 0 is the foot of the crate on it."""
    for z in (.12, .46):
        p.box(.935, .985, -.50, .50, z - .045, z + .045, "ijzer", INKY, .008)
    for s in (-1, 1):
        y = s * .27
        p.box(.985, 1.025, y - .055, y + .055, .035, .56, "ijzer", STEEL, .006); p.box(.985, 2.36, y - .055, y + .055, .035, .070, "ijzer", STEEL, .006)
        p.box(.94, .97, s * .47 - .02, s * .47 + .02, .10, 1.12, "ijzer", INKY, 0)
    for y in (-.28, -.09, .09, .28):
        p.box(.945, .965, y - .014, y + .014, .46, 1.10, "ijzer", INKY, 0)
    p.box(.94, .97, -.49, .49, 1.08, 1.13, "ijzer", INKY, .006)


def wiel(p):
    """A wheel round y, .30 high; behind it is made smaller."""
    turned(p, [(.17, -.10), (.265, -.105), (.295, -.07), (.30, 0), (.295, .07), (.265, .105), (.17, .10)], (0, 0, 0), "y", "ijzer", "#17191b", 30)
    for s in (-1, 1):
        turned(p, [(.175, .085), (.15, .07), (.06, .06), (.055, .095), (.01, .10)], (0, 0, 0), "y", "lak", "#ffffff", 24, s=s)
        for k in range(5):
            a = 2 * PI * k / 5; p.cyl((.105 * math.cos(a), s * .06, .105 * math.sin(a)), (.105 * math.cos(a), s * .082, .105 * math.sin(a)), .014, "ijzer", INKY, 6)


def crate(p, n, rng):
    """On its pallet; the picture on all four sides says what is in it."""
    tone = lambda: ("#d9a35c", "#cf9650", "#e2b06c")[rng.integers(3)]
    main = ("#2f6fd8", "#e8412f", "#19a08c")[n]
    for y in (-.50, 0, .50):
        p.box(-.55, .55, y - .05, y + .05, .0, .022, "plankhout", tone(), 0)
        for x in (-.48, 0, .48):
            p.box(x - .07, x + .07, y - .05, y + .05, .02, .105, "plankhout", tone(), 0)
    for x in np.linspace(-.49, .49, 7):
        p.box(x - .062, x + .062, -.55, .55, .105, .128, "plankhout", tone(), 0)
    z0, z1, h = .13, .955, .53
    p.box(-h + .03, h - .03, -h + .03, h - .03, z0, z1 - .03, "plankhout", "#b98645", 0)
    for e, R in enumerate((0., PI / 2, PI, 1.5 * PI)):
        q = Part()
        for k in range(5):
            z = z0 + .005 + k * .163
            q.box(h - .032, h - .012, -h + .02, h - .02, z, z + .150, "plankhout", tone(), 0)
        for y in (-h + .055, h - .055):
            q.box(h - .012, h + .010, y - .055, y + .055, z0, z1, "plankhout", tone(), .006)
        for z in (z0 + .05, z1 - .055):
            q.box(h - .012, h + .010, -h + .11, h - .11, z - .05, z + .05, "plankhout", tone(), .006)
        plaat(q, [(.27 * math.cos(a), .545 + .27 * math.sin(a)) for a in np.linspace(0, 2 * PI, 36, endpoint=False)], (), 0, 1, .02, "lak", "#fffaf0", None, h + .012)
        plaat(q, [(.245 * math.cos(a), .545 + .245 * math.sin(a)) for a in np.linspace(0, 2 * PI, 36, endpoint=False)], (), 0, 1, .02, "lak", main, None, h + .017)
        if n == 0:
            plaat(q, [(y, .545 + z) for y, z in star(.205, .47)], (), 0, 1, .02, "lak", "#ffcf33", None, h + .026)
        elif n == 1:                                                                                                 # a beach ball
            for k in range(6):
                a0, a1 = k * PI / 3, (k + 1) * PI / 3
                plaat(q, [(0, .545)] + [(.185 * math.cos(a), .545 + .185 * math.sin(a)) for a in np.linspace(a0, a1, 7)], (), 0, 1, .02, "lak", ("#ffffff", "#ffcf33", "#ffffff", "#2f6fd8", "#ffffff", "#3bb36a")[k], None, h + .026)
        else:                                                                                                        # a heart
            t = np.linspace(0, 2 * PI, 40, endpoint=False)
            plaat(q, [(.0118 * 16 * math.sin(a) ** 3, .555 + .0118 * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a))) for a in t], (), 0, 1, .02, "lak", "#ff5f8f", None, h + .026)
        p.put(q, [(0, 0, 0)], yaw=R)
    for x in np.linspace(-.43, .43, 6):
        p.box(x - .082, x + .082, -h + .01, h - .01, z1 - .028, z1 - .004, "plankhout", tone(), 0)


def make(parts, seats):
    truck(parts["HefWagen"]); inner(parts["HefMast"]); fork(parts["HefVork"]); wiel(parts["HefWiel"])
    rng = np.random.default_rng(17)
    for n in range(3):
        crate(parts["HefKist%d" % n], n, rng)


LOOSE = ()


def views(parts, out):
    small = Part(); small.put(parts["HefWiel"].pack(), R=np.diag([.8, .8, .8]))
    def full(x, f, holds):
        it = [(parts["HefWagen"], (x, 0, 0)), (parts["HefMast"], (x, 0, f * .5)), (parts["HefVork"], (x, 0, f))]
        it += [(parts["HefWiel"], (x + .62, s * .60, .30)) for s in (-1, 1)] + [(small, (x - .72, s * .47, .24)) for s in (-1, 1)]
        return it + ([(parts["HefKist%d" % holds], (x + REACH, 0, f))] if holds >= 0 else [])
    it = full(0, .24, 0) + full(-6, 2.0, 1) + [(parts["HefKist%d" % (k % 3)], (6., 0, k * .96)) for k in range(3)]
    look_at(scene(it), {"hef_a": ((4.2, 4.4, 2.0), (.6, 0, .9), 52), "hef_b": ((-3.4, 3.6, 2.2), (0, 0, 1.0), 52), "hef_c": ((-1.5, 6.6, 1.9), (-5.6, 0, 1.5), 50), "hef_d": ((9.5, 4.5, 2.0), (5.6, 0, 1.2), 48)}, out, ground=0.)
