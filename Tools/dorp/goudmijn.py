"""More of the gold town: the other houses of the street, and everything of the mine: station, head frame, stamp mill, sluice, the red rock the train climbs
through, its trestles and rails."""
from goudhuis import *
from land import Spoor, STUKKEN, RUW, naar, vel, balk_, aarde
ROTS, ROTS_D, ROTS_L = "#b8643c", "#8e4a2e", "#d08a58"


# ------------------------------------------------------------------ pictures above the doors: he cannot read
def uithang(p, x, z, wat, y=.10, uit=.55, col="#5a3f2c", bord="#f4e8cc"):
    """A sign on an iron arm across the porch, the same picture on both sides, as large as a tray."""
    q = Part()
    q.pipe([(0, 0, .52), (0, uit * 2, .52)], .02, "steel", "#33383d", 6), q.pipe(curve([(0, 0, .15), (0, uit * .5, .42), (0, uit * 1.2, .50)], 8), .014, "steel", "#33383d", 6)
    for s in (-1, 1):
        r = Part()
        o = np.array([(-.40, -.30), (.40, -.30), (.46, 0), (.40, .30), (-.40, .30), (-.46, 0)])
        upright(r, o, (), .03, .03, "paint", col), upright(r, o * .90, (), .036, .008, "paint", bord)
        beeldje(r, wat)
        q.put(r, [(0, uit, .12)], s * PI / 2)
    p.put(q, [(x, y, z)])


def beeldje(r, wat, y=.045):
    def rond_(x, z, R, col, yy=0., n=18, a0=0., a1=2 * PI):
        upright(r, np.array([(x + R * math.cos(t), z + R * math.sin(t)) for t in np.linspace(a0, a1, n + 1)[:-1 if a1 - a0 > 6.2 else None]]), (), y + yy, .012, "paint", col)

    def lat(a, b, d, col, yy=0.):
        a, b = np.array(a, float), np.array(b, float)
        n = np.array([-(b - a)[1], (b - a)[0]]) / np.linalg.norm(b - a) * d / 2
        upright(r, np.array([a - n, b - n, b + n, a + n]), (), y + yy, .012, "paint", col)
    if wat == "hoed":
        lat((-.30, -.10), (.30, -.10), .07, "#7a4a2a"), lat((0, -.08), (0, .17), .30, "#8a5630", .003), lat((-.15, -.03), (.15, -.03), .05, "#c8302f", .014)
    elif wat == "laars":
        lat((-.05, .22), (-.05, -.14), .17, "#8a4a2a"), lat((-.13, -.14), (.20, -.14), .13, "#8a4a2a", .003), lat((-.13, -.215), (.21, -.215), .03, "#3a2417", .006), rond_(.0, .05, .045, "#ffc52e", .014)
    elif wat == "camera":
        lat((-.24, -.05), (.24, -.05), .32, "#3a332c"), rond_(0, -.05, .12, "#c9ced2", .013), rond_(0, -.05, .08, "#2a4a6a", .02), lat((-.10, .14), (.10, .14), .07, "#3a332c"), lat((.12, .20), (.26, .20), .11, "#fff0b0", .004)
    elif wat == "munt":
        rond_(0, 0, .22, "#c98a1a"), rond_(0, 0, .18, "#ffc52e", .013), lat((0, .12), (0, -.12), .05, "#c98a1a", .02), lat((-.07, 0), (.07, 0), .05, "#c98a1a", .02)
    elif wat == "ster":
        t = np.arange(10) * PI / 5 + PI / 2
        R = np.where(np.arange(10) % 2, .11, .26)
        upright(r, np.column_stack([R * np.cos(t), R * np.sin(t)]), (), y, .02, "gloss", "#ffc52e")
        for k in range(5):
            rond_(.26 * math.cos(t[2 * k]), .26 * math.sin(t[2 * k]), .035, "#ffc52e", .004, 10)
    elif wat == "bad":
        lat((-.24, .02), (.24, .02), .06, "#e9eef0"), lat((-.20, -.08), (.20, -.08), .16, "#dfe6ea"), rond_(-.14, .12, .07, "#bfe3f5", .006), rond_(0, .15, .09, "#d8effa", .004), rond_(.13, .11, .06, "#bfe3f5", .006), lat((-.14, -.18), (-.14, -.24), .05, "#c9a24a"), lat((.14, -.18), (.14, -.24), .05, "#c9a24a")
    elif wat == "brood":
        lat((-.17, -.03), (.17, -.03), .22, "#c8803a"), rond_(-.17, -.03, .11, "#c8803a", .001), rond_(.17, -.03, .11, "#c8803a", .001)
        for k in range(3):
            lat((-.14 + k * .13, -.06), (-.08 + k * .13, .05), .025, "#f0c88a", .016)
    elif wat == "brief":
        lat((-.25, 0), (.25, 0), .32, "#fffaf0"), lat((-.24, .15), (0, -.02), .02, "#b0a48c", .014), lat((.24, .15), (0, -.02), .02, "#b0a48c", .014), rond_(0, -.03, .05, "#c8302f", .02)
    elif wat == "schaar":
        lat((-.12, -.10), (.16, .20), .05, "#aab4ba"), lat((.12, -.10), (-.16, .20), .05, "#c9d0d4", .006)
        for s in (-1, 1):
            rond_(s * .14, -.15, .085, "#c8302f", .008), rond_(s * .14, -.15, .045, "#f4e8cc", .022)
    elif wat == "paard":
        lat((-.18, -.02), (.14, .0), .17, "#8a5630"), lat((.12, .02), (.22, .20), .11, "#8a5630", .002), lat((.18, .20), (.32, .14), .09, "#8a5630", .004), lat((-.20, .04), (-.28, -.10), .05, "#3a2417", .004), lat((.08, .16), (.16, .26), .05, "#3a2417", .010)
        for x in (-.16, -.09, .06, .13):
            lat((x, -.08), (x, -.25), .045, "#6a4024", .003)
    elif wat == "snoep":
        rond_(0, .06, .17, "#e0559a"), rond_(0, .06, .11, "#ffd9ec", .013), rond_(0, .06, .06, "#e0559a", .026), lat((0, -.10), (0, -.27), .035, "#f4e8cc" if False else "#a8703c")
    elif wat == "kaas":
        upright(r, np.array([(-.24, -.14), (.24, -.14), (.24, .06), (-.10, .18), (-.24, .06)]), (), y, .014, "paint", "#ffc52e")
        for x, z, R in ((-.08, .02, .045), (.10, -.03, .055), (-.14, -.08, .03), (.02, -.09, .03)):
            rond_(x, z, R, "#d8941a", .013, 12)
    elif wat == "gitaar":
        rond_(-.10, -.10, .13, "#c8803a"), rond_(.02, .02, .10, "#c8803a", .001), rond_(-.05, -.05, .05, "#3a2417", .014), lat((.04, .04), (.24, .24), .045, "#5a3a24", .005), lat((.21, .21), (.28, .28), .08, "#3a2417", .008)
    elif wat == "beer":
        for s in (-1, 1):
            rond_(s * .14, .15, .07, "#a8703c", -.002), rond_(s * .14, .15, .035, "#e0b078", .010)
        rond_(0, .0, .20, "#a8703c", .003), rond_(0, -.06, .09, "#e0b078", .016), rond_(0, -.03, .03, "#16181c", .028)
        for s in (-1, 1):
            rond_(s * .07, .06, .022, "#16181c", .018)
    elif wat == "ijsje":
        upright(r, np.array([(0, -.28), (.10, -.02), (-.10, -.02)]), (), y, .012, "paint", "#d8a050"), rond_(-.05, .04, .09, "#ffd0e0", .004), rond_(.06, .05, .09, "#fff3d0", .006), rond_(.0, .15, .09, "#8a5630", .008), rond_(.0, .25, .03, "#c8302f", .012)
    elif wat == "bloem":
        for k in range(6):
            rond_(.12 * math.cos(k * PI / 3), .06 + .12 * math.sin(k * PI / 3), .08, "#e0559a", .002 * k, 12)
        rond_(0, .06, .07, "#ffc52e", .02), lat((0, -.05), (0, -.25), .03, "#3f8a46"), lat((0, -.17), (.12, -.10), .05, "#3f8a46", .003)


def stul(naam, w, d, seed, col, rand, vorm, htop, tekst, bord, letter, wat, deur, ramen, extra=None, **kv):
    def erbij(g, p, rng, H):
        uithang(p, w / 2 - .7, 2.0, wat)
        olielamp(p, deur[0] - deur[1] / 2 - .35, .08, 2.15)
        g.lamp(deur[0], 1.4, 2.6, 240)
        if extra:
            extra(g, p, rng, H)
    return west(naam, w, d, seed, col, rand, vorm, htop, tekst, bord, letter, deur=deur, ramen=ramen, extra=erbij, **kv).klaar()


def bank_():
    """The bank: the only front of stone, with pillars, and a safe as large as a door that stands open: full of chocolate coins."""
    w, d, h = 9., 9.6, 5.2
    g = Huis("Bank", w + .8, d + 2.2, 2230)
    p, rng, st = g.p, g.rng, "#d9c6a0"
    muur = lambda l, deur=None: houtmuur("#b89a6a", CREME, l, deur)
    g.wand((-w / 2, 0), (w / 2, 0), 0, h, [Vak("blok", st, w, [])] if False else [houtmuur("#e2d2ae", CREME, [(-2.9, 1.25, 1.0, 3.1), (2.9, 1.25, 1.0, 3.1)], (0, 1.7, 3.1, "#2f5f4a", True))], 0, 1)
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h, [muur([(-2.3, 1., 1.2, 2.6), (2.3, 1., 1.2, 2.6)])], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h, [muur([(2.4, 1., 1.2, 2.6)])], 0, 1)
    p.box(-w / 2 - .3, w / 2 + .3, 0, 2.1, 0, .16, "blok", st, .03), p.box(-w / 2 + .2, w / 2 - .2, 2.1, 2.45, 0, .08, "blok", st, .02)
    g.doos(-w / 2 - .3, w / 2 + .3, 0, 2.1, .16, 0, True)
    for x in (-3.9, -1.5, 1.5, 3.9):
        p.box(x - .30, x + .30, 1.4, 2.0, .16, .46, "blok", st, .02), p.lathe([(.25, 0), (.235, 1.6), (.20, h - .95)], "stuc", "#efe4cc", 20, (x, 1.7, .46)), p.box(x - .30, x + .30, 1.4, 2.0, h - .5, h - .28, "blok", st, .02)
        g.doos(x - .28, x + .28, 1.42, 1.98, h - .3, .16)
    p.box(-w / 2 - .35, w / 2 + .35, -.1, 2.25, h - .28, h + .42, "stuc", "#efe4cc", .03)
    p.box(-w / 2 - .5, w / 2 + .5, -.1, 2.4, h + .42, h + .56, "blok", st, .02)
    o = np.array([(-w / 2 - .5, 0), (w / 2 + .5, 0), (0, 1.75)])
    q = Part()
    upright(q, o, (), 2.2, 2.2, "stuc", "#efe4cc"), upright(q, np.array([(-3.4, .22), (3.4, .22), (0, 1.35)]), (), 2.23, .03, "blok", "#b89a6a")
    for s in (-1, 1):                                       # the slanting cornices, a coin with a star between them
        q.sweep([(s * (w / 2 + .62), 2.2, -.02), (0, 2.2, 1.80)], rect(-.05, .22, -.06, .10) if s > 0 else rect(-.22, .05, -.06, .10), "blok", st, up=(0, 0, 1))
    q.cyl((0, 2.2, .62), (0, 2.30, .62), .50, "gloss", GOLD, 28), q.cyl((0, 2.29, .62), (0, 2.32, .62), .40, "gloss", "#ffdf6a", 28)
    upright(q, np.array([((.30 if k % 2 == 0 else .125) * math.sin(k * PI / 5), .62 + (.30 if k % 2 == 0 else .125) * math.cos(k * PI / 5)) for k in range(10)])[::-1], (), 2.32, .03, "gloss", "#e8a020")
    p.put(q, [(0, 0, h + .56)])
    letters(p, -1.7, 1.7, h - .20, h + .34, 2.25, "BANK", "#2f5f4a", "#ffe9a8", GOLD)
    dakachter(g, w, d, h, 1.5)
    # the safe: its round door stands open beside the front door
    p.box(-2.2 - .75, -2.2 + .75, .12, .95, .16, 1.72, "steel", "#4a5a52", .04), p.box(-2.2 - .55, -2.2 + .55, .90, .97, .30, 1.58, "darkglass", "#101214", .01)
    p.cyl((-2.2 + 1.15, .98, .95), (-2.2 + 1.15, 1.18, .95), .62, "steel", "#7a8a82", 32) if False else None
    for k in range(60):
        x, z = -2.2 + rng.uniform(-.48, .48), .34 + abs(rng.normal(0, .22))
        p.cyl((x, .90 + rng.uniform(0, .16), z), (x + rng.uniform(-.03, .03), .92 + rng.uniform(.01, .18), z + rng.uniform(-.02, .02)), .06, "gloss", "#ffc52e" if k % 4 else "#e8a020", 14)
    g.doos(-2.95, -1.45, .12, 1.1, 1.72)
    for x in (-3.0, 3.0):
        g.lamp(x * .5, 1.2, 3.6, 200)
    g.doos(-w / 2, w / 2, -d, 0, h + 1.2)
    zandrand(p, [(w / 2 + .06, 0), (w / 2 + .06, -d - .06), (-w / 2 - .06, -d - .06), (-w / 2 - .06, 0)], rng)
    return g.klaar()


def sheriff():
    """The sheriff: whoever is kind gets a star. In the cell with its open door sleeps a dog in a bed."""
    def erbij(g, p, rng, H):
        z = .16
        p.box(1.5, 3.4, .35, .85, z, z + .46, "wood", "#7a5636", .02), p.box(1.5, 3.4, .33, .40, z + .46, z + 1.0, "wood", "#7a5636", .02)
        g.doos(1.5, 3.4, .33, .85, z + .46, 0, True)
        t = np.arange(10) * PI / 5 + PI / 2                 # the great star over the door
        R = np.where(np.arange(10) % 2, .36, .85)
        q = Part()
        upright(q, np.column_stack([R * np.cos(t), R * np.sin(t)]), (), 0, .10, "gloss", GOLD)
        for k in range(5):
            q.ball((.85 * math.cos(t[2 * k]), .05, .85 * math.sin(t[2 * k])), .11, "gloss", GOLD, 12, 8)
        p.put(q, [(0, .12, H + 2.62)])
    return stul("Sheriff", 8.2, 8.4, 2231, "#8f7a5c", "#3f5a78", "trap", 2.7, "SHERIFF", "#3f5a78", "#ffe9a8", "ster", (-1.2, 1.2, 2.5, "#3f5a78", False), [(-3.0, 1.1, .9, 2.4), (1.6, 1.3, .9, 2.4)], erbij)


def foto_():
    def erbij(g, p, rng, H):
        z = .16                                             # a camera on three legs, a painted board with holes for faces
        for a in range(3):
            t = a * 2 * PI / 3 + .5
            p.cyl((2.0 + .36 * math.cos(t), 1.4 + .36 * math.sin(t), z), (2.0, 1.4, z + 1.05), .022, "wood", "#8a5630", 6)
        p.box(1.82, 2.18, 1.18, 1.62, z + 1.05, z + 1.42, "wood", "#7a4a2a", .015), p.cyl((2.0, 1.62, z + 1.24), (2.0, 1.86, z + 1.24), .10, "gloss", GOLD, 18), p.cyl((2.0, 1.855, z + 1.24), (2.0, 1.865, z + 1.24), .08, "darkglass", "#16202a", 18)
        g.doos(1.7, 2.3, 1.1, 1.7, z + 1.3)
    return stul("Foto", 7.2, 8., 2232, "#a8684a", "#f0dfb8", "boog", 2.5, "FOTO", "#4a2f24", "#ffe9a8", "camera", (-1.7, 1.2, 2.5, "#2f6fb0", False), [(1.3, 2.4, .7, 2.6)], erbij)


def waag():
    """Where the gold is weighed: great scales on the pavement (plek Waag)."""
    def erbij(g, p, rng, H):
        g.plek["Waag"] = (2.35, 1.3, .16)
        p.box(1.9, 2.8, .9, 1.7, .16, .86, "wood", "#7a5636", .03), g.doos(1.9, 2.8, .9, 1.7, .86)
    return stul("Goudwaag", 7.8, 8.6, 2233, "#c9a24a", "#5a3a24", "trap", 2.6, "GOUD", "#5a3a24", "#ffd45a", "munt", (0, 1.4, 2.7, "#8a2f24", True), [(-2.6, 1.6, .8, 2.5), (2.6, 1.6, .9, 2.5)], erbij)


def badhuis():
    """The bath house: towels on a line, steam from its chimney, a tub full of foam on the pavement."""
    def erbij(g, p, rng, H):
        z, x, y = .16, 2.7, 1.25
        p.lathe([(.42, 0), (.50, .1), (.56, .62), (.60, .64), (.56, .66), (.50, .60)], "steel", "#c9d2d6", 26, (x, y, z))
        for k in range(46):
            a, r = rng.uniform(0, 6.28), .5 * rng.random() ** .5
            p.ball((x + r * math.cos(a), y + r * math.sin(a), z + .62 + .24 * (1 - (r / .5) ** 2) * rng.uniform(.6, 1)), rng.uniform(.05, .12), "paint", ("#ffffff", "#eaf6ff", "#fdf4ff")[k % 3], 8, 6)
        q = Part()
        q.ball((0, 0, 0), .10, "gloss", "#ffcf2e", 12, 8), q.ball((.09, 0, .09), .062, "gloss", "#ffcf2e", 10, 7), q.cyl((.145, 0, .085), (.19, 0, .08), .022, "gloss", "#f08a24", 7, .008)
        p.put(q, [(x + .1, y + .1, z + .93)], .6)
        g.doos(x - .55, x + .55, y - .55, y + .55, z + .66), g.plek.update(Rook0=(-2.4, -5.5, H + 2.6))
        p.cyl((-2.4, -5.5, H - .4), (-2.4, -5.5, H + 2.4), .16, "steel", "#6a6058", 14), p.lathe([(.26, 0), (.02, .2)], "steel", "#6a6058", 14, (-2.4, -5.5, H + 2.5))
    return stul("Badhuis", 8.4, 9., 2234, "#7fa8b8", CREME, "boog", 2.5, "BAD", "#2f5f78", "#ffffff", "bad", (-1.4, 1.2, 2.5, "#c8302f", False), [(-3.2, .9, 1.3, 2.4), (1.3, 1.1, 1.3, 2.4)], erbij)


def post_():
    return stul("Post", 7.4, 8., 2235, "#c8b088", "#8a2f24", "trap", 2.4, "POST", "#8a2f24", "#ffe9a8", "brief", (1.5, 1.2, 2.5, "#8a2f24", False), [(-1.6, 2.2, .8, 2.6)],
                lambda g, p, rng, H: (kist(p, -2.6, .6, .16, .8, .5, .45, .1), kist(p, -2.5, .6, .61, .6, .4, .3, -.2, "#c89a64"), zak(p, -1.7, .55, .16, 1.1, .3, "#e8dcc0")))


def hoeden():
    def erbij(g, p, rng, H):                                 # a hat of two metres on the roof edge
        q = Part()
        q.lathe([(1.15, .10), (1.25, .02), (.62, .0), (.58, .10), (.60, .55), (.48, .82), (.20, .74), (0, .70)], "fabric", "#8a5630", 36), q.lathe([(.605, .06), (.625, .12), (.62, .22), (.60, .24)], "fabric", "#c8302f", 36)
        p.put(q, [(0, .35, H + 2.35)], 0, 1.0, R=rotx(.22))
    return stul("Hoeden", 6.8, 8.4, 2236, "#b87aa0", CREME, "recht" if "recht" in TOP else "trap", 2.2, "HOEDEN", "#5a2f4a", "#ffe9a8", "hoed", (-1.6, 1.1, 2.4, "#3f7a5a", False), [(1.2, 2.4, .7, 2.6)], erbij)


def bakkerij():
    return stul("Brood", 7., 8.4, 2237, "#e0b878", "#7a3a2c", "boog", 2.4, "BROOD", "#7a3a2c", "#ffe9a8", "brood", (1.6, 1.1, 2.4, "#c8302f", False), [(-1.2, 2.4, .7, 2.6)],
                lambda g, p, rng, H: ([p.ball((-2.4 + k * .28, .5, .95), .13, "wood", "#c8803a", 10, 7) for k in range(6)], p.box(-2.65, -.75, .3, .75, .16, .84, "wood", "#9a7048", .02), g.doos(-2.65, -.75, .3, .75, .9)))


def kapper():
    def erbij(g, p, rng, H):
        for k in range(16):                                  # the pole with its turning stripes
            t = k * .55
            p.cyl((-3.0 + .012 * math.cos(t), .35 + .012 * math.sin(t), .5 + k * .1), (-3.0 + .012 * math.cos(t), .35 + .012 * math.sin(t), .6 + k * .1), .12, "gloss", ("#c8302f", "#ffffff", "#2f6fb0", "#ffffff")[k % 4], 16)
        p.ball((-3.0, .35, 2.24), .17, "gloss", GOLD, 14, 9), p.cyl((-3.0, .35, .16), (-3.0, .35, .5), .16, "gloss", GOLD, 16)
    return stul("Kapper", 7., 7.6, 2238, "#d8c8b0", "#2f6fb0", "trap", 2.2, "KAPPER", "#c8302f", "#ffffff", "schaar", (-1.6, 1.1, 2.4, "#2f6fb0", False), [(1.3, 2.2, .8, 2.6)], erbij)


def bloemen():
    def erbij(g, p, rng, H):
        for k in range(5):
            bloembak(p, -3.0 + k * 1.25 - .45, -3.0 + k * 1.25 + .45, .35 + .5 * (k % 2) * 0, .75, .5, .18, rng, "#a8703c", COLS[k % len(COLS)], 1.2)
        g.doos(-3.45, 2.5, .35, .75, .66)
    return stul("Bloemen", 7.2, 7.8, 2239, "#8fb07a", CREME, "boog", 2.3, "BLOEMEN", "#3f6a3a", "#ffe9a8", "bloem", (2.6, 1.1, 2.4, "#e0559a", False), [(-1.2, 2.6, 1.0, 2.6)], erbij)


def laarzenwinkel():
    def erbij(g, p, rng, H):                                 # one boot as tall as he is
        q = Part()
        q.lathe([(.30, .0), (.31, .5), (.36, 1.1), (.40, 1.32), (.36, 1.33), (.30, 1.1)], "fabric", "#9a4a2a", 22)
        q.pipe(curve([(0, -.02, .16), (0, .35, .17), (0, .72, .15)], 9), .20, "fabric", "#9a4a2a", 14), q.box(-.21, .21, -.28, .92, -.10, 0, "rubber", "#3a2417", .03), q.box(-.18, .18, -.30, .0, -.28, -.10, "rubber", "#3a2417", .02)
        p.put(q, [(2.6, .9, .44)], .4), g.doos(2.25, 3.0, .55, 1.8, 1.5)
    return stul("Laarzen", 7.4, 8.2, 2240, "#7a5a44", "#e0b04a", "trap", 2.5, "LAARZEN", "#3a2417", "#ffd45a", "laars", (-1.2, 1.2, 2.5, "#e0b04a", False), [(-3.0, .8, .9, 2.4), (1.4, 1.6, .8, 2.5)], erbij)


def snoep():
    """The sweet shop: jars in the window, a lolly as tall as his father on both sides of the door."""
    def erbij(g, p, rng, H):
        for x, c in ((-3.1, "#e0559a"), (.55, "#3fa8c8")):
            p.cyl((x, .55, .16), (x, .55, 1.6), .04, "paint", "#ffffff", 10)
            q = Part()
            for k in range(4):
                q.cyl((0, -.06 - .004 * k, 0), (0, .06 + .004 * k, 0), .46 - .11 * k, "gloss", c if k % 2 == 0 else "#ffffff", 30)
            p.put(q, [(x, .55, 1.95)], .1)
            g.doos(x - .1, x + .1, .45, .65, 2.3)
    return stul("Snoep", 7.2, 8., 2243, "#f0c0d0", "#ffffff", "boog", 2.4, "SNOEP", "#e0559a", "#ffffff", "snoep", (-1.3, 1.2, 2.5, "#e0559a", False), [(1.9, 1.8, .7, 2.6)], erbij)


def kaas():
    def erbij(g, p, rng, H):
        for k, (x, y, z) in enumerate(((1.6, .7, .16), (2.35, .75, .16), (1.95, .7, .52), (3.0, .8, .16), (2.65, .75, .52), (2.3, .7, .88))):
            p.lathe([(0, 0), (.33, .0), (.38, .08), (.38, .27), (.33, .35), (0, .35)], "gloss", ("#ffc52e", "#e8a020", "#c8302f")[k % 3], 24, (x, y, z))
        g.doos(1.2, 3.4, .35, 1.15, .8)
    return stul("Kaas", 7.6, 8., 2244, "#d8b04a", "#7a3a1c", "trap", 2.4, "KAAS", "#7a3a1c", "#ffe9a8", "kaas", (-1.7, 1.2, 2.5, "#7a3a1c", False), [(1.4, 2.4, 1.0, 2.6)], erbij)


def muziek():
    return stul("Muziek", 7.2, 8.2, 2245, "#5f7fa8", "#f0dfb8", "boog", 2.5, "MUZIEK", "#2f3f6a", "#ffe9a8", "gitaar", (1.6, 1.2, 2.5, "#e0b04a", False), [(-1.3, 2.4, .7, 2.6)],
                lambda g, p, rng, H: (p.lathe([(.28, 0), (.30, .1), (.30, .42), (.28, .5), (0, .5)], "gloss", "#c8302f", 22, (-2.6, .6, .16)), p.lathe([(.18, 0), (.18, .3), (0, .3)], "gloss", "#ffc52e", 18, (-1.95, .55, .16)), g.doos(-2.9, -1.75, .3, .9, .6)))


def speelgoed():
    def erbij(g, p, rng, H):                                 # a rocking horse and a pile of blocks on the porch
        q = Part()
        for s in (-.17, .17):
            q.pipe(curve([(s, -.55, .16), (s, -.2, .03), (s, .2, .03), (s, .6, .17)], 10), .028, "gloss", "#2f6fb0", 7)
            for y0 in (-.25, .28):
                q.cyl((s, y0, .05), (s * .8, y0 * .8, .48), .035, "wood", "#e8d2a0", 8)
        b = Part()
        b.ball((0, 0, 0), 1, "gloss", "#f4e8d8", 16, 10)
        q.put(b, [(0, 0, .58), (0, .52, .98), (0, .68, .93)], 0, np.array([[.17, .40, .17], [.09, .16, .12], [.07, .12, .08]]))
        q.sweep([(0, .30, .62), (0, .48, .95)], rect(-.06, .06, -.10, .10), "gloss", "#f4e8d8", up=(1, 0, 0)), q.box(-.17, .17, -.14, .16, .73, .78, "fabric", "#c8302f", .02)
        p.put(q, [(-2.4, 1.0, .16)], .5), g.doos(-2.8, -2.0, .5, 1.5, .85)
        for k, (x, z, c) in enumerate(((2.3, .16, "#c8302f"), (2.75, .16, "#2f7fb8"), (2.52, .56, "#ffc52e"))):
            p.box(x - .2, x + .2, .5, .9, z, z + .4, "gloss", c, .03)
        g.doos(2.1, 2.95, .5, .9, .6)
    return stul("Speelgoed", 8., 8.6, 2246, "#5fa88a", CREME, "trap", 2.5, "SPEELGOED", "#c8302f", "#ffffff", "beer", (0, 1.3, 2.6, "#ffc52e", True), [(-2.5, 1.7, .8, 2.5), (2.5, 1.7, 1.1, 2.5)], erbij)


def ijssalon():
    def erbij(g, p, rng, H):
        x, y = 2.6, 1.0                                      # an ice of two metres
        p.lathe([(.05, 0), (.34, 1.15), (.38, 1.17), (.36, 1.2), (0, 1.2)], "wood", "#e0a858", 22, (x, y, .16))
        for a, b, c, z in ((-.16, 0, "#ffc0d8", 1.5), (.17, .05, "#fff0c8", 1.52), (0, -.02, "#8a5630", 1.86)):
            p.ball((x + a, y + b, z), .30, "gloss", c, 20, 14)
        p.ball((x, y, 2.2), .10, "gloss", "#c8302f", 12, 8), g.doos(x - .4, x + .4, y - .4, y + .4, 2.1)
    return stul("Ijs", 6.8, 7.6, 2247, "#bfe0e8", "#ffffff", "boog", 2.3, "IJS", "#3fa8c8", "#ffffff", "ijsje", (-1.8, 1.1, 2.4, "#3fa8c8", False), [(.9, 2.2, 1.0, 2.6)], erbij)


def school():
    """A small white school with a bell on its roof (plek Touw is not here: the bell of the church is in the winter village)."""
    w, d, h = 8., 11., 3.7
    g = Huis("School", w + .6, d + 2.6, 2241)
    p, rng = g.p, g.rng
    wit = "#f2ede0"
    g.wand((-w / 2, 0), (w / 2, 0), 0, h, [houtmuur(wit, "#c8302f", [(-2.6, 1., .9, 2.6), (2.6, 1., .9, 2.6)], (0, 1.5, 2.7, "#c8302f", True), kans=1.)], 0, 1)
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h, [houtmuur(wit, "#c8302f", [(-3.4, 1.1, .9, 2.6), (0, 1.1, .9, 2.6), (3.4, 1.1, .9, 2.6)], kans=1.)], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h, [houtmuur(wit, "#c8302f", [], None)], 0, 1)
    top = 3.0
    for s in (-1, 1):                                       # a pointed roof along y, shingles
        n = 13
        for k in range(n):
            a, b = k / n, (k + 1.25) / n
            x0, x1 = s * (w / 2 + .45) * (1 - a), s * (w / 2 + .45) * (1 - min(1, b))
            z0, z1 = h - .25 + (top + .25) * a, h - .25 + (top + .25) * min(1, b)
            m = 22
            for i in range(m):
                y0, y1 = .55 - (d + 1.1) * i / m, .55 - (d + 1.1) * (i + 1) / m + .02
                P = np.array([(x0, y0, z0 + .06), (x0, y1, z0 + .06), (x1, y1, z1 + .01), (x1, y0, z1 + .01), (x0, y0, z0 - .0), (x0, y1, z0 - .0)])
                T = np.array([(0, 1, 2), (0, 2, 3), (4, 5, 1), (4, 1, 0)])
                p.add("wood", P, T if s < 0 else T[:, ::-1], None, None, rgb(tone("#8a4a3a", rng.uniform(.82, 1.12))))
    for y in (0., -d):
        q = Part()
        upright(q, np.array([(-w / 2, 0), (w / 2, 0), (0, top - .1)]), (), 0, .10, "wood", wit)
        p.put(q, [(0, y - (0 if y else .02), h - .02)])
    t0 = h + top - .9                                        # the bell tower
    p.box(-.75, .75, -1.9, -.4, t0, t0 + 1.2, "wood", wit, .02)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.box(sx * .66 - .07, sx * .66 + .07, -1.15 + sy * .66 - .07, -1.15 + sy * .66 + .07, t0 + 1.2, t0 + 2.4, "wood", wit, .01)
    for k in range(4):
        a, b = [(-.95, -2.1), (.95, -2.1), (.95, -.2), (-.95, -.2)][k], [(.95, -2.1), (.95, -.2), (-.95, -.2), (-.95, -2.1)][k]
        p.add("wood", np.array([(*a, t0 + 2.4), (*b, t0 + 2.4), (0, -1.15, t0 + 3.6)]), np.array([(0, 1, 2)]), None, None, rgb("#8a4a3a")), p.add("wood", np.array([(*a, t0 + 2.4), (*b, t0 + 2.4), (0, -1.15, t0 + 2.4)]), np.array([(0, 2, 1)]), None, None, rgb("#8a4a3a"))
    p.lathe([(.05, .75), (.16, .70), (.22, .35), (.34, .05), (.36, 0), (.30, 0), (0, .5)], "gloss", GOLD, 20, (0, -1.15, t0 + 1.45))
    g.stoep = None
    p.box(-1.7, 1.7, 0, 1.4, 0, .16, "wood", GRIJSHOUT, .03), g.doos(-1.7, 1.7, 0, 1.4, .16, 0, True)
    letters(p, -1.6, 1.6, 2.95, 3.55, .06, "SCHOOL", "#c8302f", "#ffffff", CREME)
    for k, x in enumerate((-2.9, 2.9)):                      # a painted game of hopping, a rack of bells
        bloembak(p, x - .55, x + .55, .2, .5, .72, .18, rng, "#c8302f", COLS[2 + k], 1.)
    g.lamp(0, 1.2, 2.7, 220)
    g.doos(-w / 2, w / 2, -d, 0, h + 1.4)
    zandrand(p, [(w / 2 + .06, 0), (w / 2 + .06, -d - .06), (-w / 2 - .06, -d - .06), (-w / 2 - .06, 0)], rng)
    return g.klaar()


def stal():
    """The stable of the stage coach: two doors wide open, straw, boxes for the horses, hay in the loft (he can walk in and through)."""
    w, d, h = 13., 12., 4.4
    g = Huis("Stal", w + .8, d + 1, 2242)
    p, rng, rood = g.p, g.rng, "#a8402e"
    q = Part()
    top = 3.4
    for (y, gat) in ((0., [(-2.1, 2.1, 0., 3.7)]), (-d, [(-2.1, 2.1, 0., 3.7)])):
        for k in range(int(w / .3)):
            x0, x1 = -w / 2 + k * .3, -w / 2 + (k + 1) * .3 - .012
            xm = (x0 + x1) / 2
            z1 = float(np.interp(abs(xm) + .15, [0, w / 2 * .62, w / 2 + .55], [h + top + .12, h + 2.07, h - .28]))
            z0 = 3.7 if abs(xm) < 2.1 else 0
            delen = [(z0, 5.0), (6.6, z1)] if abs(xm) < .85 else [(z0, z1)]
            for a, b in delen:
                if b > a:
                    p.box(x0, x1, y - .07, y + .0, a, b, "wood", tone(rood, rng.uniform(.84, 1.12)), .008)
        s = 1 if y == 0 else -1
        for x in (-2.2, 2.2):
            p.box(x - .12, x + .12, y - .09, y + .09, 0, 3.8, "paint", CREME, .01)
        p.box(-2.3, 2.3, y - .09, y + .09, 3.7, 3.95, "paint", CREME, .01), p.box(-1., 1., y - .09, y + .09, 4.85, 5.0, "paint", CREME, .01), p.box(-1., 1., y - .09, y + .09, 6.6, 6.75, "paint", CREME, .01)
        for x in (-1, 1):                                    # the open leaves, folded against the wall
            L = Part()
            for k in range(7):
                L.box(-1.05 + k * .3, -1.05 + k * .3 + .285, 0, .05, .08, 3.6, "wood", tone(rood, rng.uniform(.9, 1.15)), .008)
            for z in (.12, 1.75, 3.45):
                L.box(-1.05, 1.05, .05, .09, z, z + .16, "paint", CREME, .008)
            p.put(L, [(x * 3.35, y + s * .03, 0)], 0 if s > 0 else PI)
    for x in (-w / 2, w / 2):
        for k in range(int(d / .3)):
            p.box(x - .04, x + .04, -d + k * .3, -d + k * .3 + .288, 0, h + .05, "wood", tone(rood, rng.uniform(.8, 1.08)), .008)
        for y0 in (-d + 2.4, -d + 6., -d + 9.6):
            p.box(x - .07, x + .07, y0 - .5, y0 + .5, 1.6, 2.5, "darkglass", "#22303a", .01)
    for x in (-w / 2, w / 2):                               # posts on the corners
        for y in (-d, 0.):
            p.box(x - .13, x + .13, y - .13, y + .13, 0, h + .1, "paint", CREME, .012)
    for s in (-1, 1):                                       # the roof with its bend
        l = [(w / 2 + .55, h - .25), (w / 2 * .62, h + 2.1), (0, h + top + .15)]
        K = np.array([[(s * x, y, z - .03) for x, z in l] for y in (.55, -d - .55)])
        vel(p, "wood", K, rgb("#6a5a4a"), om=s < 0), vel(p, "wood", K - [0, 0, .03], rgb("#5a4a3c"), om=s > 0)
        for y in (.60, -d - .60):                           # boards along the edge
            for (x0, z0), (x1, z1) in zip(l[:-1], l[1:]):
                p.sweep([(s * x0, y, z0 - .06), (s * x1, y, z1 - .06)], rect(-.03, .03, -.14, .12), "paint", CREME, up=(0, 0, 1))
        for (x0, z0), (x1, z1) in zip(l[:-1], l[1:]):
            n = 7
            for k in range(n):
                a, b = k / n, min(1., (k + 1.2) / n)
                m = 18
                for i in range(m):
                    y0, y1 = .6 - (d + 1.2) * i / m, .6 - (d + 1.2) * (i + 1) / m + .02
                    P = np.array([(s * (x0 + (x1 - x0) * a), y0, z0 + (z1 - z0) * a + .07), (s * (x0 + (x1 - x0) * a), y1, z0 + (z1 - z0) * a + .07), (s * (x0 + (x1 - x0) * b), y1, z0 + (z1 - z0) * b + .01), (s * (x0 + (x1 - x0) * b), y0, z0 + (z1 - z0) * b + .01)])
                    T = np.array([(0, 1, 2), (0, 2, 3)])
                    c = rgb(tone("#7a6a5a", rng.uniform(.8, 1.15)))
                    p.add("wood", P, T if s < 0 else T[:, ::-1], None, None, c), p.add("wood", P - [0, 0, .05], T[:, ::-1] if s < 0 else T, None, None, rgb("#5a4a3c"))
    p.box(-w / 2 + .1, w / 2 - .1, -d + .1, -.1, -.04, .035, "grond", "#a8855a", 0)
    for sx in (-1, 1):                                      # boxes
        for y0 in (-1.2, -4.6, -8.0, -11.2):
            p.box(sx * 2.6, sx * 6.3, y0 - .05, y0 + .05, 0, 1.45, "wood", "#8a6a48", .02), g.doos(min(sx * 2.6, sx * 6.3), max(sx * 2.6, sx * 6.3), y0 - .1, y0 + .1, 1.45)
        for y0 in (-1.2, -4.6, -8., -11.2):
            p.box(sx * 2.6 - .1, sx * 2.6 + .1, y0 - .1, y0 + .1, 0, h + 1.0, "wood", "#6a4f36", .02)
        p.box(sx * 2.6 - .08, sx * 2.6 + .08, -11.2, -1.2, h + .0, h + .22, "wood", "#6a4f36", .02)
        for k in range(3):                                  # straw bales in the loft and in one box
            p.box(sx * 3.2, sx * 4.8, -3.6 - k * 2.9, -2.4 - k * 2.9, h + .25, h + .95, "riet", "#e0c060", .05)
        planken(p, min(sx * 2.6, sx * 6.4), max(sx * 2.6, sx * 6.4), -11.4, -.6, h + .24, rng, "x", .3, "#8a6a48")
        p.box(sx * 6.1 - .25, sx * 6.1 + .25, -4.4, -1.6, .7, 1.0, "wood", "#7a5636", .02)
    letters(p, -2.3, 2.3, h + .05 - .25, h + .62, .06, "PAARDEN", CREME, "#a8402e", CREME)
    uithang(p, 2.9, 2.5, "paard")
    wagenwiel(p, -5.2, .3, 0, .72, 0, -.16, "#e0b04a")
    for a, b, c, e in ((-w / 2 - .1, -2.2, -.12, .1), (2.2, w / 2 + .1, -.12, .1), (-w / 2 - .1, -2.2, -d - .1, -d + .1), (2.2, w / 2 + .1, -d - .1, -d + .1), (-w / 2 - .1, -w / 2 + .1, -d, 0), (w / 2 - .1, w / 2 + .1, -d, 0)):
        g.doos(a, b, c, e, h)
    g.doos(-w / 2 - .3, w / 2 + .3, -d - .3, .3, h + top, h - .1)
    g.lamp(0, -3.5, 3.5, 320), g.lamp(0, -8.5, 3.5, 320)
    g.plek["Paard0"], g.plek["Paard1"], g.plek["Paard2"] = (4.5, -2.9, 0), (-4.5, -6.3, 0), (4.5, -9.6, 0)
    return g.klaar()


# ------------------------------------------------------------------ the mine
def mijnstation():
    """The platform of the mine train: 13 m long, floor .78 above the ground, a roof on posts, a lever, steps at both ends. The train stands along its +y side."""
    g = Huis("Mijnstation", 15., 6., 2250)
    p, rng = g.p, g.rng
    zf, w, d = .78, 6.6, 3.4
    planken(p, -w, w, -d, 0, zf, rng, "y", .24, GRIJSHOUT)
    g.doos(-w, w, -d, 0, zf, .0, True)
    p.box(-w, w, -.10, .02, zf - .26, zf - .02, "wood", "#6a4f36", .015), p.box(-w, w, -.16, 0, zf - .005, zf + .012, "paint", "#ffc52e", .004)
    for x in np.linspace(-w + .3, w - .3, 6):
        for y in (-d + .15, -.3):
            p.box(x - .1, x + .1, y - .1, y + .1, 0, zf - .05, "wood", "#6a4f36", .015)
    for s in (-1, 1):                                       # steps at the ends
        for k in range(3):
            a, b = w + k * .42, w + (k + 1) * .42
            z = zf - (k + 1) * .195
            p.box(s * a, s * b, -d + .4, -.9, 0, z, "wood", tone(GRIJSHOUT, 1.05), .02), g.doos(min(s * a, s * b), max(s * a, s * b), -d + .4, -.9, z, 0, True)
    for x in (-5.4, -1.8, 1.8, 5.4):
        pilaar(p, x, -d + .35, zf, 3.6, "#8a4a2a", .10), pilaar(p, x, -.75, zf, 3.35, "#8a4a2a", .10)
        g.doos(x - .12, x + .12, -d + .23, -d + .47, 3.4, zf), g.doos(x - .12, x + .12, -.87, -.63, 3.3, zf)
    for k in range(int(2 * w / .24)):                        # the roof: boards, sloping away from the train
        x = -w - .1 + k * .24
        p.sweep([(x + .12, .35, 3.50), (x + .12, -d - .5, 4.05)], rect(-.115, .115, -.02, .02), "wood", tone("#8a7a68", rng.uniform(.8, 1.15)), up=(0, 0, 1))
    for y, z in ((-.75, 3.55), (-d + .35, 3.86)):
        p.box(-w, w, y - .08, y + .08, z - .16, z, "wood", "#6a4f36", .015)
    g.doos(-w - .1, w + .1, -d - .5, .35, 4.0, 3.4)
    letters(p, -2.9, 2.9, 3.70, 4.62, .30, "GOUDTREIN", "#5a2f1c", "#ffd45a", "#e0b04a")
    for x in (-3.6, 3.6):
        olielamp(p, x, -.68, 2.9), g.lamp(x, -1.2, 2.7, 260)
    p.box(-1.1, 1.1, -d + .5, -d + 1.0, zf, zf + .46, "wood", "#8a5a34", .02), g.doos(-1.1, 1.1, -d + .5, -d + 1.0, zf + .46, zf, True)
    p.box(5.0, 5.3, -1.8, -1.5, zf, zf + .7, "steel", "#4a5058", .03), p.cyl((5.15, -1.65, zf + .6), (5.45, -1.65, zf + 1.45), .03, "steel", "#8a9298", 8), p.ball((5.47, -1.65, zf + 1.5), .08, "gloss", "#c8302f", 12, 8), g.doos(5.0, 5.3, -1.8, -1.5, zf + 1.2, zf)
    ton(p, -6.0, -2.8, zf), kist(p, -5.1, -2.9, zf, .9, .6, .5, .1)
    return g.klaar()


def kar():
    """One cart of the train: iron tub on four wheels, two benches behind each other; origin on the rail head, front to +y."""
    p, rng = Part(), np.random.default_rng(2251)
    roest, hoop = "#7a4a34", "#3f444a"
    # the tub: a skin that leans out, inside and outside
    o = lambda b, l: np.array([(-b, -l), (b, -l), (b, l), (-b, l)])
    lag = [(o(.44, .86), .30), (o(.62, 1.02), 1.02)]
    for binnen in (0, 1):
        f = (lambda q, z: (q * (1 - .06 * binnen / .6), z + .04 * binnen))
        (a, z0), (b, z1) = f(*lag[0]), f(*lag[1])
        z1 = 1.02
        for k in range(4):
            i, j = k, (k + 1) % 4
            Pp = np.array([(*a[i], z0), (*a[j], z0), (*b[j], z1), (*b[i], z1)])
            T = np.array([(0, 1, 2), (0, 2, 3)])
            fn = np.cross(Pp[1] - Pp[0], Pp[2] - Pp[0])
            mid = Pp.mean(0) * [1, 1, 0]
            goed = (fn @ mid > 0) != bool(binnen)
            p.add("steel", Pp, T if goed else T[:, ::-1], None, None, rgb(tone(roest, .7 if binnen else 1.)))
        q = np.array([(*c, z0) for c in a])
        p.add("steel", q, np.array([(0, 1, 2), (0, 2, 3)]) if binnen else np.array([(0, 2, 1), (0, 3, 2)]), None, None, rgb(tone(roest, .7)))
    p.pipe([(*c, 1.02) for c in lag[1][0]], .035, "steel", hoop, 8, loop=True)
    for z in (.45, .75):
        t = (z - .30) / .72
        p.pipe([(*(lag[0][0][k] * (1 - t) + lag[1][0][k] * t) * 1.012, z) for k in range(4)], .02, "steel", hoop, 6, loop=True)
    for s in (-1, 1):
        for y in (-.7, -.25, .25, .7):
            for z in (.45, .75, .95):
                p.ball((s * (.44 + .18 * (z - .3) / .72 + .012), y, z), .018, "steel", "#5a6068", 6, 4)
    for y in (-.45, .38):                                   # benches with red leather
        p.box(-.44, .44, y - .20, y + .20, .56, .62, "wood", "#8a5a34", .01), p.box(-.42, .42, y - .18, y + .18, .62, .68, "fabric", "#c8302f", .03), p.box(-.44, .44, y - .27, y - .21, .62, 1.10, "wood", "#8a5a34", .02), p.box(-.40, .40, y - .215, y - .17, .70, 1.06, "fabric", "#c8302f", .02)
        p.pipe(curve([(-.50, y + .52, .98), (-.40, y + .46, 1.12), (.40, y + .46, 1.12), (.50, y + .52, .98)], 12), .022, "gloss", GOLD, 8)
    p.box(-.36, .36, -.95, .95, .20, .31, "wood", "#5a4230", .02)
    for s in (-1, 1):                                       # wheels, buffers
        for y in (-.55, .55):
            p.cyl((s * .36, y, .19), (s * .44, y, .19), .19, "steel", "#4a5058", 20), p.cyl((s * .33, y, .19), (s * .365, y, .19), .23, "steel", "#5a6068", 20), p.cyl((s * .43, y, .19), (s * .47, y, .19), .05, "steel", "#8a9298", 10)
        p.cyl((0, s * .95, .27), (0, s * 1.16, .27), .06, "steel", "#4a5058", 10)
    return {"Kar": p}


def karkop():
    """What the first cart wears: a lantern and a bell; origin and axes of the cart."""
    p = Part()
    p.cyl((0, 1.02, .78), (0, 1.16, .78), .05, "steel", "#33383d", 8), p.lathe([(.0, 0), (.15, .02), (.17, .16), (.12, .22), (0, .23)], "gloss", GOLD, 18, (0, 1.22, .66))
    p.cyl((0, 1.24, .78), (0, 1.36, .78), .13, "gloss", GOLD, 20), p.cyl((0, 1.355, .78), (0, 1.375, .78), .105, "glow", (1., .84, .5, 1.), 20)
    return {"Karkop": p}


def schachtbok():
    """The head frame over the shaft: four legs of beams, two wheels that turn (Schachtrad), a hut for the engine."""
    p, rng = Part(), np.random.default_rng(2252)
    H, c = 13.5, "#8a6448"
    f = lambda z: 2.7 - 1.3 * z / H
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.sweep([(sx * 2.7, sy * 2.7, -.3), (sx * 1.4, sy * 1.4, H)], rect(-.19, .19, -.19, .19), "wood", c, up=(0, 1, 0)), p.box(sx * 2.7 - .4, sx * 2.7 + .4, sy * 2.7 - .4, sy * 2.7 + .4, -.4, .3, "stone", "#a8937c", .05)
        p.sweep([(sx * 1.5, -9.0, -.3), (sx * 1.3, -1.4, H - .4)], rect(-.19, .19, -.19, .19), "wood", c, up=(1, 0, 0)), p.box(sx * 1.5 - .4, sx * 1.5 + .4, -9.5, -8.6, -.4, .3, "stone", "#a8937c", .05)
    for k in range(4):
        p.box(-1.55 + 0, 1.55, -9. + 1.8 * (k + .6) - .08, -9. + 1.8 * (k + .6) + .08, H * (k + .6) * .225, H * (k + .6) * .225 + .2, "wood", tone(c, .85), .02)
    zs = [0, 3.6, 7.2, 10.6, H - .2]
    for z0, z1 in zip(zs[:-1], zs[1:]):
        for s in (-1, 1):
            p.box(-f(z1) - .2, f(z1) + .2, s * f(z1) - .1, s * f(z1) + .1, z1 - .12, z1 + .12, "wood", tone(c, .85), .02), p.box(s * f(z1) - .1, s * f(z1) + .1, -f(z1) - .2, f(z1) + .2, z1 - .12, z1 + .12, "wood", tone(c, .85), .02)
            for a in (-1, 1):
                p.sweep([(a * f(z0), s * f(z0), z0 + .2), (-a * f(z1), s * f(z1), z1 - .1)], rect(-.045, .045, -.10, .10), "wood", tone(c, .95), up=(0, 1, 0)), p.sweep([(s * f(z0), a * f(z0), z0 + .2), (s * f(z1), -a * f(z1), z1 - .1)], rect(-.045, .045, -.10, .10), "wood", tone(c, .95), up=(1, 0, 0))
    planken(p, -1.9, 1.9, -1.9, 1.9, H + .15, rng, "x", .24, tone(c, 1.1))
    for sx in (-1, 1):
        p.box(sx * .62 - .1, sx * .62 + .1, -1.0, 1.0, H + .15, H + 1.45, "wood", c, .02)
    for x in np.linspace(-2.3, 2.3, 13):                     # a small roof
        for s in (-1, 1):
            p.sweep([(x, s * 2.2, H + 3.1), (x, 0, H + 4.1)], rect(-.19, .19, -.025, .025), "wood", tone("#8a4a3a", rng.uniform(.85, 1.12)), up=(0, 0, 1))
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.box(sx * 1.8 - .08, sx * 1.8 + .08, sy * 1.8 - .08, sy * 1.8 + .08, H + .1, H + 3.2, "wood", c, .02)
    p.box(-1.6, 1.6, -1.6, 1.6, -.2, .35, "wood", "#6a4f36", .04), p.box(-1.1, 1.1, -1.1, 1.1, .352, .36, "darkglass", "#08090a", 0)
    r = Part()
    r.lathe([(1.18, -.09), (1.26, -.11), (1.26, .11), (1.18, .09), (1.12, .05), (1.12, -.05)], "steel", "#8a3a2a", 40)
    for k in range(8):
        t = k * PI / 4
        r.cyl((0, 0, 0), (1.14 * math.cos(t), 1.14 * math.sin(t), 0), .035, "steel", "#8a3a2a", 7)
    r.cyl((0, 0, -.2), (0, 0, .2), .13, "steel", "#4a5058", 14)
    R = Part()
    R.put(r, [(0, 0, 0)], 0, R=np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]))        # its axis along x
    return {"Schachtbok": p, "Schachtrad": R}


def stampwerk():
    """The mill where the rock is broken: three halls down the slope like a staircase of roofs, a chute for the carts, water out of the lowest."""
    g = Huis("Stampwerk", 14., 20., 2253)
    p, rng = g.p, g.rng
    kol = ("#a8573c", "#96503a", "#b0633f")
    for k in range(3):
        w, y0, y1, z0, h = 12. - k * 1.6, -k * 5.6, -(k + 1) * 5.6 - .8, 0, 4.2 + k * 3.7
        l = lambda n: [(-w * .28 + i * w * .28, 1.1, h - 2.6, h - 1.1) for i in range(n)]
        g.wand((-w / 2, y0), (w / 2, y0), z0, h, [houtmuur(kol[k], CREME, l(3), None, kans=.8)], 0, 1)
        for a, b in (((w / 2, y0), (w / 2, y1)), ((-w / 2, y1), (-w / 2, y0))):
            g.wand(a, b, z0, h, [houtmuur(kol[k], CREME, [(0, 1.1, h - 2.4, h - 1.1)], kans=.8)], 0, 1)
        if k == 2:
            g.wand((w / 2, y1), (-w / 2, y1), z0, h + 2.2, [houtmuur(kol[k], CREME, [(0, 1.4, h - 2.6, h - 1.)], kans=.8)], 0, 1)
        golf = int(w / .16)
        X = np.linspace(-w / 2 - .4, w / 2 + .4, golf * 2)
        Z = .035 * np.cos(np.arange(len(X)) * PI)
        K = np.stack([np.column_stack([X, np.full_like(X, y0 + .7), h - .15 + Z]), np.column_stack([X, np.full_like(X, y1 - .2), h + 2.15 + Z])])
        vel(p, "steel", K, rgb("#a8604a" if k != 1 else "#8f959a"), om=False)
        vel(p, "steel", K - [0, 0, .03], rgb("#6a4a3a"), om=True)
        g.doos(-w / 2, w / 2, y1, y0, h + 1.)
    for s in (-1, 1):                                       # the chute at the back, high up
        p.sweep([(s * .8, -17.6, 12.2), (s * .8, -23.5, 14.8)], rect(-.08, .08, -.3, .3), "wood", "#7a5636", up=(0, 0, 1))
    planken(p, -.8, .8, -23.4, -17.6, 12.4, rng, "x", .3, "#8a6a48") if False else None
    for s in (-1, 1):                                       # the double door, shut: planks and a cross on each leaf
        x0, x1 = sorted((s * .02, s * 1.30))
        for i in range(6):
            p.box(x0 + (x1 - x0) * i / 6 + .006, x0 + (x1 - x0) * (i + 1) / 6 - .006, .03, .085, .02, 2.95, "wood", tone("#6d4f36", rng.uniform(.85, 1.15)), .008)
        for z in (.12, 1.42, 2.72):
            p.box(x0 + .02, x1 - .02, .085, .13, z, z + .16, "wood", "#8a6a48", .01)
        for z0, z1 in ((.28, 1.42), (1.58, 2.72)):
            for a, b in ((z0, z1), (z1, z0)):
                p.sweep([(x0 + .06, .105, a), (x1 - .06, .105, b)], rect(-.07, .07, -.018, .018), "wood", "#8a6a48", up=(0, 1, 0))
        p.box(s * 1.32 - .08, s * 1.32 + .08, .02, .14, 0, 3.05, "paint", CREME, .01), p.ball((s * .14, .16, 1.32), .045, "gloss", GOLD, 10, 7)
    p.box(-1.55, 1.55, .02, .18, 3.0, 3.14, "paint", CREME, .012)
    letters(p, -2.6, 2.6, 3.15, 4.0, .06, "GOUDMIJN", "#5a2f1c", "#ffd45a", CREME)
    g.lamp(0, 1.3, 3.0, 260)
    g.plek["Rook0"] = (3.0, -14., 14.5)
    p.cyl((3.0, -14., 10.), (3.0, -14., 14.4), .30, "steel", "#6a5a50", 16)
    zandrand(p, [(6.06, 0), (6.06, -6.2)], rng), zandrand(p, [(-6.06, -6.2), (-6.06, 0)], rng)
    return g.klaar()


def wasgoot():
    """The long sluice: a trough on legs that comes down with water in it, a lower trough to pan in (plek Pan0..2)."""
    p, rng = Part(), np.random.default_rng(2254)
    L = 17.
    z = lambda y: 2.9 - 1.9 * (y + L) / L
    for s in (-1, 1):
        p.sweep([(s * .42, -L, z(-L) + .16), (s * .42, 0, z(0) + .16)], rect(-.03, .03, -.24, .24), "wood", "#8a6a48", up=(0, 0, 1))
    p.sweep([(0, -L, z(-L) - .06), (0, 0, z(0) - .06)], rect(-.42, .42, -.03, .03), "wood", "#7a5a3c", up=(0, 0, 1))
    for y in np.arange(-L + .6, -.2, 2.1):
        for s in (-1, 1):
            p.sweep([(s * .75, y, 0), (s * .40, y, z(y) - .1)], rect(-.05, .05, -.05, .05), "wood", "#6a4f36", up=(0, 1, 0))
        p.box(-.5, .5, y - .05, y + .05, z(y) - .20, z(y) - .08, "wood", "#6a4f36", .01)
    W = np.linspace(-L, 0, 30)
    K = np.stack([np.column_stack([np.full(30, x), W, z(W) + .10 + .01 * np.sin(W * 7 + x * 9)]) for x in (-.39, 0, .39)], 1)
    vel(p, "ijs", K, rgb("#4fa8c0"), om=False if False else True)
    p.box(-2.6, 2.6, .2, 1.7, .0, .62, "wood", "#7a5a3c", .03), p.box(-2.45, 2.45, .35, 1.55, .50, .54, "ijs", "#4fa8c0", 0)
    for x, y0, y1 in ((-2.5, .2, 1.7), (2.5, .2, 1.7)):
        p.box(x - .1, x + .1, y0, y1, .5, .74, "wood", "#8a6a48", .02)
    for y in (.27, 1.63):
        p.box(-2.6, 2.6, y - .07, y + .07, .5, .72, "wood", "#8a6a48", .02)
    for k in range(3):
        x = -1.6 + k * 1.6
        p.lathe([(0, .02), (.20, .0), (.33, .10), (.345, .11), (.33, .12), (.20, .03), (0, .04)], "steel", "#5a6068", 22, (x, 1.62, .72))
        for j in range(9):
            a, r = rng.uniform(0, 6.28), .17 * rng.random() ** .5
            p.ball((x + r * math.cos(a), 1.62 + r * math.sin(a), .76), rng.uniform(.012, .028), "gloss" if j % 3 == 0 else "stone", GOLD if j % 3 == 0 else "#b8895a", 6, 4)
    return {"Wasgoot": p}


def goudberg():
    """The heap of gold of the town: lumps on a waggon bed; the game lets it grow."""
    p, rng = Part(), np.random.default_rng(2255)
    for k in range(420):
        r, a = 1.9 * rng.random() ** .5, rng.uniform(0, 6.28)
        z = 1.35 * (1 - r / 1.95) * rng.uniform(.75, 1.0)
        s = rng.uniform(.07, .19)
        q = Part()
        q.ball((0, 0, 0), 1., "gloss", ("#ffc52e", "#ffd45a", "#e8a020")[k % 3], 7, 5)
        p.put(q, [(r * math.cos(a), r * math.sin(a), z)], rng.uniform(0, 6), np.array([[s, s * rng.uniform(.6, .95), s * rng.uniform(.55, .9)]]))
    n = 26
    l = np.linspace(0, 1, 6)
    K = np.stack([np.column_stack([1.9 * (1 - t) * np.cos(np.arange(n) * 2 * PI / n), 1.9 * (1 - t) * np.sin(np.arange(n) * 2 * PI / n), np.full(n, 1.25 * t - .05)]) for t in l])
    vel(p, "gloss", K, rgb("#d8941a"), dicht=True)
    k = Part()                                              # one lump, for beside the rails
    k.ball((0, 0, 0), 1, "gloss", "#ffc52e", 12, 8)
    q = Part()
    q.put(k, [(0, 0, 0), (.10, .05, -.04), (-.09, .04, .03)], 0, np.array([[.19, .14, .15], [.11, .12, .10], [.12, .10, .12]]))
    b = Part()                                              # the bed under the heap
    b.box(-2.1, 2.1, -2.1, 2.1, .42, .56, "wood", "#7a5636", .03)
    for s in (-1, 1):
        b.box(-2.15, 2.15, s * 2.1 - .05, s * 2.1 + .05, .5, .86, "wood", "#8a6a48", .02), b.box(s * 2.1 - .05, s * 2.1 + .05, -2.1, 2.1, .5, .86, "wood", "#8a6a48", .02)
        wagenwiel(b, s * 2.25, -1.4, 0, .62, PI / 2, 0, "#a8402e"), wagenwiel(b, s * 2.25, 1.4, 0, .62, PI / 2, 0, "#a8402e")
    return {"Goudberg": p, "Goudklomp": q, "Goudwagen": b}


def tent():
    """A gold digger's tent, open in front, a camp bed, a lantern."""
    p, rng = Part(), np.random.default_rng(2256)
    w, d, h = 1.7, 3.6, 2.35
    for s in (-1, 1):
        Y = np.linspace(0, -d, 9)
        K = np.stack([np.stack([np.array([s * w * (1 - t), y, .12 + (h - .12) * t - .10 * math.sin(PI * t) * (1 + .3 * math.sin(y * 3))]) for t in np.linspace(0, 1, 7)]) for y in Y])
        for om, col in ((s < 0, "#e8dcc0"), (s > 0, "#cbbd9c")):
            vel(p, "fabric", K, rgb(col), om=om)
    p.add("fabric", np.array([(-w, -d, .1), (w, -d, .1), (0, -d, h)]), np.array([(0, 2, 1), (0, 1, 2)]), None, None, rgb("#d8caa8"))
    for y in (.02, -d - .02):
        p.cyl((0, y, 0), (0, y, h + .12), .035, "wood", "#8a6a48", 8)
    for s in (-1, 1):
        for y in (0, -d / 2, -d):
            p.cyl((s * w, y, .14), (s * (w + .8), y, 0), .010, "fabric", "#d8c08a", 5), p.cyl((s * (w + .8), y, -.1), (s * (w + .86), y, .16), .02, "wood", "#8a6a48", 6)
    p.box(.35, 1.1, -2.9, -.9, .22, .30, "fabric", "#a8402e", .03), p.box(.35, 1.1, -2.9, -2.4, .30, .40, "fabric", "#f4e8cc", .04)
    p.box(-.9, -.4, -2.2, -1.7, 0, .4, "wood", "#a87a48", .02), p.lathe([(.05, 0), (.07, .02), (.07, .16), (.03, .20)], "glow", (1., .75, .4, 1.), 12, (-.65, -1.95, .40))
    return {"Tent": p}


# ------------------------------------------------------------------ along the rails
BRUG = ((148., 168.), (528., 548.))                       # where the line goes over a road (tmp/wegen.cc): no trestle there, a bridge of timber beams


def mijnbaan():
    """Rails on sleepers, trestles where they are high, a rack on the way up."""
    S, uit = Spoor("Mijn", "goud"), {}
    rng = np.random.default_rng(6)
    n = 7
    g_ = np.linspace(0, S.lang, n + 1)
    for k in range(n):
        a = np.linspace(g_[k], g_[k + 1], int((g_[k + 1] - g_[k]) / .8) + 1)
        c, f, r, u = S.op(a)
        mid = np.array([*c[len(c) // 2][:2], c[:, 2].min()]).round(2)
        p = Part()
        for s in (-1, 1):                                   # the rail: a small profile along the line
            pr = [(-.055, -.13), (.055, -.13), (.03, -.10), (.03, -.02), (.04, 0), (-.04, 0), (-.03, -.02), (-.03, -.10)][::-1]
            K = np.stack([c + r * (s * .40 + x) + u * z for x, z in pr], 1)
            vel(p, "steel", naar(K, mid), rgb("#8a7a70"), dicht=True, om=True)
        b = np.arange(g_[k] + .35, g_[k + 1], .72)
        cb, fb, rb, ub = S.op(b)
        balk_(p, naar(cb - rb * .72 - ub * .19, mid), naar(cb + rb * .72 - ub * .19, mid), (.17, .13), "#7a5638", rng)
        m = (a > 25) & (a < 116)
        if m.sum() > 2:                                     # the rack in the middle
            K = np.stack([c[m] + r[m] * x + u[m] * z for x, z in [(-.05, -.12), (-.05, -.02), (.05, -.02), (.05, -.12)]], 1)
            vel(p, "steel", naar(K, mid), rgb("#3f444a"), om=False)
        hoog = c[:, 2] - S.H(c[:, 0], c[:, 1])
        for i in range(0, len(a) - 1):                       # beams under the sleepers
            if hoog[i] > .6 and i % 4 == 0 and i + 4 < len(a):
                for s in (-1, 1):
                    balk_(p, naar([c[i] + r[i] * s * .42 - u[i] * .38], mid), naar([c[i + 4] + r[i + 4] * s * .42 - u[i + 4] * .38], mid), (.18, .26), "#6a4a32", rng)
        uit["Rails%02d" % k] = p
        STUKKEN["Rails%02d" % k] = [float(v) for v in mid]
        # trestles
        t = Part()
        for a0 in np.arange(np.ceil(g_[k] / 4.) * 4., g_[k + 1], 4.):
            cc, ff, rr, uu = S.op(a0)
            grond = float(S.H(cc[0], cc[1]))
            H_ = cc[2] - grond
            if H_ < .9 or a0 > S.lang - 1 or IN_ROTS(a0) or any(b0 < a0 < b1 for b0, b1 in BRUG):
                continue
            fh = np.array([-rr[1], rr[0], 0.])
            h = np.array([rr[0], rr[1], 0.]) / np.hypot(rr[0], rr[1])
            top = cc - uu * .52
            voet = []
            for s in (-1, 1):
                v = cc + h * s * (.75 + min(2.6, H_ * .16))
                v[2] = float(S.H(v[0], v[1])) - .3
                voet.append(v)
            kop = [top + rr * s * .62 for s in (-1, 1)]
            balk_(t, naar(voet, mid), naar(kop, mid), .22, "#7a5638", rng)
            balk_(t, naar([top - rr * .95], mid), naar([top + rr * .95], mid), (.24, .24), "#6a4a32", rng)
            m_ = max(1, int(round(H_ / 3.6)))
            for e in range(m_):
                P0 = [voet[q] + (kop[q] - voet[q]) * e / m_ for q in (0, 1)]
                P1 = [voet[q] + (kop[q] - voet[q]) * (e + 1) / m_ for q in (0, 1)]
                if e:
                    balk_(t, naar([P0[0]], mid), naar([P0[1]], mid), .16, "#6a4a32", rng)
                if H_ / m_ > 1.4:
                    balk_(t, naar([P0[0], P0[1]], mid), naar([P1[1], P1[0]], mid), (.06, .17), "#8a6244", rng)
        # the bridges: a truss on either side of the train, iron rods between top and bottom
        for b0, b1 in BRUG:
            m_ = int(round((b1 - b0) / 4.))
            for i in range(m_):
                a0 = b0 + 4. * i
                if not g_[k] <= a0 < g_[k + 1]:
                    continue
                (c0, _, r0, u0), (c1, _, r1, u1) = S.op(a0), S.op(a0 + 4.)
                pt = lambda e, s, z: (c0 + r0 * s * 1.32 + u0 * z) if e == 0 else (c1 + r1 * s * 1.32 + u1 * z)
                for s in (-1, 1):
                    balk_(t, naar([pt(0, s, -.56)], mid), naar([pt(1, s, -.56)], mid), (.26, .32), "#7a5638", rng)
                    if 0 < i < m_ - 1:
                        balk_(t, naar([pt(0, s, 1.75)], mid), naar([pt(1, s, 1.75)], mid), (.24, .26), "#7a5638", rng)
                        op = i < m_ / 2.
                        balk_(t, naar([pt(0, s, 1.68 if op else -.45)], mid), naar([pt(1, s, -.45 if op else 1.68)], mid), (.12, .18), "#8a6244", rng)
                    else:
                        balk_(t, naar([pt(0, s, -.45 if i == 0 else 1.75)], mid), naar([pt(1, s, 1.75 if i == 0 else -.45)], mid), (.24, .26), "#7a5638", rng)
                    if i:
                        t.cyl(tuple(naar([pt(0, s, -.7)], mid)[0]), tuple(naar([pt(0, s, 1.95)], mid)[0]), .035, "steel", "#3f444a", 8)
                        t.cyl(tuple(naar([pt(0, s, 1.88)], mid)[0]), tuple(naar([pt(0, s, 1.94)], mid)[0]), .11, "steel", "#3f444a", 8)
                balk_(t, naar([pt(0, -1.12, -.80)], mid), naar([pt(0, 1.12, -.80)], mid), (.22, .20), "#6a4a32", rng)
                balk_(t, naar([pt(0, -1, -.62)], mid), naar([pt(1, 1, -.62)], mid), (.12, .10), "#6a4a32", rng)
        if t.mats:
            uit["Railbok%02d" % k] = t
            STUKKEN["Railbok%02d" % k] = [float(v) for v in mid]
    s_ = json.loads((RUW / "stukken.json").read_text()) if (RUW / "stukken.json").exists() else {}
    (RUW / "stukken.json").write_text(json.dumps({**s_, **STUKKEN}))
    return uit


ROTS_VAN, ROTS_TOT = 50., 119.                              # metres along the line that lie inside the red rock
IN_ROTS = lambda a: ROTS_VAN - 1 < a < ROTS_TOT + 1


def ruis3(P, seed, l0=1.):
    r = np.random.default_rng(seed)
    v = np.zeros(P.shape[:-1])
    for k in range(9):
        d = r.normal(size=3)
        d /= np.linalg.norm(d)
        l = l0 * r.uniform(.7, 3.2)
        v += np.sin((P @ d) * 2 * PI / l + r.uniform(0, 6.28) + 1.4 * np.sin((P @ np.roll(d, 1)) * 2 * PI / (l * 2.1))) * (l / l0 / 3) ** .8
    return v / 2.6


def rotsberg():
    """The red rock the train climbs through: a table mountain in layers with a gallery inside, wide in the middle and full of crystals. It comes out of the
    cliff high above the street and falls down."""
    S = Spoor("Mijn", "goud")
    rng = np.random.default_rng(2260)
    a = np.linspace(ROTS_VAN, ROTS_TOT, 70)
    c, f, r, u = S.op(a)
    mid = np.array([*c[35][:2], float(S.H(*c[35][:2]))]).round(2)
    # --- the outline: a long rounded shape round the line
    n, m = 190, 64
    as_ = (c[-1] - c[0])[:2]
    L = np.linalg.norm(as_)
    e = as_ / L
    q = np.array([-e[1], e[0]])
    m0 = (c[0] + c[-1])[:2] / 2
    t = np.arange(n) * 2 * PI / n
    A, B = L / 2 - 1.2, 15.5
    ex = 2 / 3.2
    X = np.sign(np.cos(t)) * np.abs(np.cos(t)) ** ex * A
    Y = np.sign(np.sin(t)) * np.abs(np.sin(t)) ** ex * B
    om = np.column_stack([m0[0] + e[0] * X + q[0] * Y, m0[1] + e[1] * X + q[1] * Y])
    nn = np.column_stack([np.roll(om, -1, 0) - np.roll(om, 1, 0)])
    nn = np.column_stack([nn[:, 1], -nn[:, 0]])
    nn /= np.linalg.norm(nn, axis=1)[:, None]
    if ((om - m0) * nn).sum() < 0:
        nn = -nn
    along = X / A
    H = 17.5 + 13.0 * np.clip((along + 1) / 1.7, 0, 1) ** .8   # higher where the train comes out
    H = H + 2.2 * np.sin(t * 3 + 1.) + 1.2 * np.sin(t * 7 + 2.)
    v = np.linspace(0, 1, m)
    R = np.zeros((m, n, 3))
    kolom = np.ones((m, n, 4))
    lagen = [rgb(k)[:3] for k in (ROTS, ROTS_L, ROTS_D, "#c87a4a", "#a85a38", "#e0a878", "#b8643c", "#9a5232")]
    for i, w in enumerate(v):
        z = H * w
        z = -1.5 + (H + 1.5) * w
        trap_ = z / 3.1 + .22 * np.sin(t * 5 + w * 3)
        fr = trap_ - np.floor(trap_)
        terras = np.where(fr < .72, .10 * fr, .072 + (fr - .72) / .28 * .9)        # steep, then a ledge
        out = 5.6 - 1.25 * (np.floor(trap_) + terras) * .62
        P = np.column_stack([om + nn * out[:, None], z + mid[2]])
        o = .75 * ruis3(P, 1, 3.2) + .30 * ruis3(P, 2, 1.1)
        spleet = -1.3 * np.clip(ruis3(P * [1, 1, .06], 5, 2.6) - .45, 0, 1)        # gullies from top to bottom
        P[:, :2] += nn * (o + spleet)[:, None]
        R[i] = P
        k = np.floor(z / 1.05 + .5 * np.sin(t * 2) + .35 * ruis3(P, 8, 5.)).astype(int) % len(lagen)
        kolom[i, :, :3] = np.array(lagen)[k] * (1 + .10 * ruis3(P, 9, .9))[:, None] * np.where(fr > .72, 1.12, 1.)[:, None]
    p = Part()
    # --- the gallery: how wide it is along the way
    k_ = 26
    s = (a - ROTS_VAN) / (ROTS_TOT - ROTS_VAN)
    zaal = np.exp(-((s - .56) / .17) ** 4)
    Rx, Rz = 2.25 + 6.2 * zaal, 2.3 + 4.2 * zaal
    th = np.arange(k_) * 2 * PI / k_
    G = np.zeros((len(a), k_, 3))
    up = np.array([0, 0, 1.])
    hr = np.column_stack([r[:, 0], r[:, 1], 0 * a])
    hr /= np.linalg.norm(hr, axis=1)[:, None]
    for j, w in enumerate(th):
        cx, sz = math.cos(w), math.sin(w)
        G[:, j] = c + hr * (Rx * np.sign(cx) * abs(cx) ** .8)[:, None] + up * (np.where(sz > 0, (1.75 + Rz - .9) * abs(sz) ** .85, -np.minimum(.75 + 2.2 * zaal, .75 + 9 * zaal) * abs(sz) ** .6))[:, None]
    rn = ruis3(G, 12, 2.4)
    mdn = c + up * 1.2
    dr = G - mdn[:, None]
    lng = np.linalg.norm(dr, axis=2)
    G += dr / lng[..., None] * (rn * (.18 + .75 * zaal[:, None]))[..., None] * np.where(np.abs(np.sin(th)) < .98, 1, 1)[None, :, None]
    gk = np.ones((len(a), k_, 4))
    gk[..., :3] = np.array(rgb("#8a5038")[:3]) * (.80 + .25 * ruis3(G, 14, 1.3))[..., None]
    # keep clear of the train
    for i in range(len(a)):
        d = G[i] - c[i]
        zij, hg = d @ hr[i], d[:, 2]
        smal = (np.abs(zij) < 1.55) & (hg > -.55) & (hg < 2.9)
        G[i][smal] += (hr[i] * np.sign(zij[smal])[:, None]) * (1.6 - np.abs(zij[smal]))[:, None]
    vel(p, "rock", naar(G, mid), gk, dicht=True, om=False)
    # --- the skin outside, without what lies in the mouths
    P = R.reshape(-1, 3)
    i, j = np.meshgrid(np.arange(m - 1), np.arange(n), indexing="ij")
    i, j = i.ravel(), j.ravel()
    j1 = (j + 1) % n
    T = np.concatenate([np.column_stack([i * n + j, i * n + j1, (i + 1) * n + j1]), np.column_stack([i * n + j, (i + 1) * n + j1, (i + 1) * n + j])])
    # the top: rings to the middle, a little hollow, with boulders
    top0 = R[-1]
    ringen, prev = [P], (m - 1) * n
    mc = top0.mean(0)
    kk = [kolom.reshape(-1, 4)]
    basis_ = m * n
    for h_, q_ in ((.82, .5), (.6, .9), (.35, 1.1), (.12, 1.2)):
        Q = mc + (top0 - mc) * [h_, h_, 1]
        Q[:, 2] = top0[:, 2] * h_ + mc[2] * (1 - h_) + q_ * .5 + .35 * ruis3(Q, 21, 4.)
        ringen.append(Q)
        ck = np.ones((n, 4))
        ck[:, :3] = np.array(rgb("#c98a5c")[:3]) * (1 + .08 * ruis3(Q, 22, 2.))[:, None]
        kk.append(ck)
        T = np.concatenate([T, np.column_stack([prev + np.arange(n), prev + (np.arange(n) + 1) % n, basis_ + (np.arange(n) + 1) % n]), np.column_stack([prev + np.arange(n), basis_ + (np.arange(n) + 1) % n, basis_ + np.arange(n)])])
        prev, basis_ = basis_, basis_ + n
    P = np.concatenate([*ringen, [mc + [0, 0, .7]]])
    C = np.concatenate([*kk, [[*rgb("#c98a5c")[:3], 1.]]])
    T = np.concatenate([T, np.column_stack([prev + np.arange(n), prev + (np.arange(n) + 1) % n, np.full(n, len(P) - 1)])])
    fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    if fn[-n:, 2].sum() < 0:
        T = T[:, ::-1]
        fn = -fn
    # the mouths
    weg = np.zeros(len(T), bool)
    M = P[T].mean(1)
    for i0, uitwaarts in ((0, -1), (-1, 1)):
        for o in np.linspace(-9., 9., 37):
            cc, ff, rr, uu = S.op(a[i0] + o)
            d = M - cc
            hh = np.array([rr[0], rr[1], 0]) / np.hypot(rr[0], rr[1])
            weg |= (np.abs(d @ ff) < .7) & (np.abs(d @ hh) < 2.15) & (d[:, 2] > -.9) & (d[:, 2] < 3.0)
    N = np.zeros_like(P)
    for z in range(3):
        np.add.at(N, T[:, z], fn)
    N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12
    T = T[~weg]
    p.add("rock", naar(P, mid), T, N[T], None, C[T])
    # --- frames of timber in the mouths and along the narrow parts, lamps on them
    for a0 in [*np.arange(ROTS_VAN - 4.5, ROTS_VAN + 27, 3.2), *np.arange(ROTS_TOT - 13, ROTS_TOT + 5.5, 3.2)]:
        cc, ff, rr, uu = S.op(a0)
        h = np.array([rr[0], rr[1], 0]) / np.hypot(rr[0], rr[1])
        if S.H(cc[0], cc[1]) > cc[2] - .4 and False:
            continue
        for s_ in (-1, 1):
            balk_(p, naar([cc + h * s_ * 1.85 - up * .75], mid), naar([cc + h * s_ * 1.62 + up * 2.75], mid), .26, "#7a5638", rng)
            balk_(p, naar([cc + h * s_ * 1.66 + up * 2.05], mid), naar([cc + h * s_ * .95 + up * 2.80], mid), .15, "#6a4a32", rng)
        balk_(p, naar([cc - h * 1.95 + up * 2.88], mid), naar([cc + h * 1.95 + up * 2.88], mid), .28, "#7a5638", rng)
        if int(a0 / 3.2) % 2 == 0:
            l = naar(cc + h * 1.35 + up * 2.42, mid)
            p.cyl(l, l + [0, 0, .3], .012, "steel", "#33383d", 5), p.lathe([(.05, 0), (.08, .02), (.08, .17), (.04, .21)], "glow", (1., .70, .34, 1.), 12, l - [0, 0, .2])
    # --- a wooden lip where it comes out into the air
    # --- crystals: bunches of six-sided points on the walls of the hall
    kris = [(.45, .75, 1.), (.75, .45, 1.), (.40, 1., .85), (1., .55, .85), (.55, 1., .55)]
    for b in range(64):
        i = int(rng.integers(26, 56))
        j = int(rng.integers(0, k_))
        if math.sin(th[j]) > .86 and rng.random() < .5:
            continue
        P0 = G[i, j]
        d = mdn[i] - P0
        ld = np.linalg.norm(d)
        if ld < 3.2:
            continue
        d /= ld
        col = kris[(b * 7 + i // 9) % 5]
        for z in range(int(rng.integers(4, 9))):
            dd = d + rng.normal(0, .42, 3)
            dd /= np.linalg.norm(dd)
            L_ = rng.uniform(.5, 1.0) * min(2.3, ld * .36)
            rad = L_ * rng.uniform(.10, .16)
            o = P0 + rng.normal(0, .22, 3) - d * .25
            p.cyls(naar([o], mid), naar([o + dd * L_ * .8], mid), rad, "kristal", (*col, 1.), 6, r2=rad * .82, caps=False)
            p.cyls(naar([o + dd * L_ * .8], mid), naar([o + dd * L_], mid), rad * .82, "kristal", (*[min(1., w * 1.2) for w in col], 1.), 6, r2=.004, caps=False)
    STUKKEN["Rotsberg"] = [float(v) for v in mid]
    np.savez_compressed(RUW / "rots.npz", R=R, om=om)       # for the walls (Tools/dorp/rots.py)
    s_ = json.loads((RUW / "stukken.json").read_text()) if (RUW / "stukken.json").exists() else {}
    (RUW / "stukken.json").write_text(json.dumps({**s_, **STUKKEN}))
    return {"Rotsberg": p}


GEBOUWEN = (bank_, sheriff, foto_, waag, badhuis, post_, hoeden, bakkerij, kapper, bloemen, laarzenwinkel, snoep, kaas, muziek, speelgoed, ijssalon, school, stal, mijnstation, stampwerk)
DINGEN = (kar, karkop, schachtbok, wasgoot, goudberg, tent, mijnbaan, rotsberg)
