"""De Dassentunnel: the burrow of a family of badgers under the mountain road. Over both mouths lies a great badger with a miner's lamp on its head who turns
to whoever comes; inside earth, roots and props of wood, and six round windows with a room behind each: bed, kitchen, bath, workshop, music, cake.
Fronts in gate axes, linings along x (see tunnels.py). A window: x along the wall, y = 0 the wall, the room sticks out to y = -.95; its middle at z = 0."""
from basis import *
from fjord import dwars
from tunnels import BERG, HOOG, MOSSEN, boog, front, mos, pollen, rotsring, vloer

H = BERG
AARDE, AARDE2, WORTEL, HOUT = "#6b4a33", "#8a6344", "#a98a63", "#8a5a34"
ZWART, WIT, GRIJS, ROZE = "#26272b", "#f4f1ea", "#83868c", "#e79a9a"
R = 1.42                                                   # a window
NAAR = np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]])      # what stood up lies towards the road


def poort():
    """A mound of earth round the mouth, held by roots; two paws like shovels beside the road, the claws stop at its edge."""
    p = Part()
    front(p, H, "kei", "#7a5a40", None, None, seed=21)
    k = Klei(1.0)
    k.buis([(x, -4.5, z) for x, z in boog(H, 30, 1.35)[1:-1]], 1.65, AARDE, 1.0)
    k.bol((0, -6.4, 9.6), (13., 4.0, 4.4), AARDE2, 1.4)
    rng = np.random.default_rng(2)
    for i in range(11):                                    # stones that sit in the earth
        a = .25 + i * .264 + rng.uniform(-.08, .08)
        r = rng.uniform(.45, .8)
        k.bol((math.cos(a) * rng.uniform(9.6, 11.4), -3.7 + rng.uniform(-.3, .4), 4 + math.sin(a) * rng.uniform(5.8, 8.0)), (r * 1.2, r, r * .85), ("#8f877b", "#a39a8c")[i % 2], .10)
    for i in range(9):                                     # roots that hang over the edge
        a = .35 + i * .305
        x, z = math.cos(a) * (H + .9), HOOG * .5 + math.sin(a) * (HOOG * .5 + 1.2)
        k.buis([(x * 1.15, -4.2, z + 1.6), (x * 1.02, -2.9, z + .8), (x * 1.0, -2.75, z - .4)], [.30, .22, .07], WORTEL, .2)
    for s in (-1, 1):                                      # the paws: an arm out of the earth, a broad hand, five claws
        k.buis([(s * 12.2, -6.4, 7.4), (s * 11.9, -3.6, 5.4), (s * 11.4, -1.2, 2.4)], [2.3, 2.1, 1.7], GRIJS, .9)
        k.bol((s * 11.2, .6, 1.0), (2.2, 2.5, 1.15), ZWART, .7)
        for i in range(5):
            u = (i - 2) * .86
            k.buis([(s * 11.2 + u, 2.0, 1.15), (s * 11.2 + u * 1.1, 3.6, .95)], [.52, .44], ZWART, .25)
            k.buis([(s * 11.2 + u * 1.1, 3.8, 1.10), (s * 11.2 + u * 1.12, 4.7, .75), (s * 11.2 + u * 1.12, 5.2, .15)], [.24, .17, .04], "#efe4c4", .08)
    # Green on its back: cushions of moss with grass in them, thick on top, a few that hang down over its shoulders.
    kussens = mos(k, [(x, z + .9 + rng.uniform(-.5, .6)) for x, z in boog(H, 26, 2.0)[4:-4]] + [(s * rng.uniform(10.4, 12.2), rng.uniform(6.4, 9.6)) for s in (-1, 1) for _ in range(3)], rng, MOSSEN, (.40, .85), 8, 1.3)
    k.af(p, .19, ruw=.13, grof=1.2, kleur=.12, shine=.04)
    pollen(p, kussens, rng, ("#6d8a3c", "#8aa04c", "#55703a"), .60, .55)
    for s in (-1, 1):                                      # props of wood in the mouth, a beam over it with a sign: a paw
        lat(p, (s * (H + .25), -4.9, -.4), (s * (H - .10), -4.9, 5.0), .55, .55, "bark", "#8a6a48")
    return dwars(p)


def kop():
    """The head of the great badger: turns about its neck at the origin, looks along +x. 6 m wide. The eyes come at (3.35, +-1.35, 2.35)."""
    p = Part()
    k = Klei(.55)
    k.bol((.4, 0, 1.6), (2.9, 2.75, 2.35), WIT)
    k.buis([(1.6, 0, 1.3), (3.6, 0, .75), (4.9, 0, .55)], [1.75, 1.15, .72], WIT, .6)
    k.buis([(-1.4, 0, .6), (0, 0, .8)], [2.3, 2.3], GRIJS, .8)
    for s in (-1, 1):
        k.buis([(5.1, s * .62, 1.05), (3.6, s * 1.15, 1.95), (1.8, s * 1.62, 3.05), (-.6, s * 1.75, 3.6), (-2.2, s * 1.8, 2.8)], [.34, .72, .92, .95, .8], ZWART, .22, only=True)
        k.bol((-.5, s * 2.25, 3.35), (.55, .72, .78), ZWART, .3)
        k.bol((-.12, s * 2.30, 3.42), (.32, .45, .48), WIT, .15)
        k.bol((3.05, s * 1.32, 2.25), (.62, .62, .60), None, .2, cut=True)
        k.bol((2.2, s * 2.2, .7), (.8, .5, .6), "#eec3b4", .4, only=True)
    k.bol((5.45, 0, .85), (.52, .62, .46), ZWART, .12)
    t = np.linspace(-1, 1, 11)
    k.buis([(4.75 - .85 * a * a, 1.15 * a, -.10 + .30 * a * a) for a in t], [.13] * 11, "#5a2a26", .05, cut=True)
    k.bol((4.2, 0, -.28), (.75, .42, .22), "#e2776f", .1)
    k.af(p, .10, ruw=.05, grof=.5, kleur=.08, shine=.10)
    # a yellow helmet with a lamp that shines
    p.lathe([(2.55, 0), (2.62, .10), (2.45, .22), (2.30, .30), (2.18, .85), (1.70, 1.45), (.90, 1.82), (.001, 1.92)], "gloss", "#ffc21f", 40, (-.15, 0, 3.05))
    q = Part().lathe([(.72, 0), (.78, .34), (.66, .46)], "gloss", "#5c6068", 28).lathe([(.66, .40), (.45, .52), (.001, .56)], "gloei", rgb("#fff2c0", 1.), 28)
    p.put(q, [(1.95, 0, 4.05)], R=np.array([[.15, 0, .99], [0, 1, 0], [-.99, 0, .15]], float))
    p.box(-2.0, 1.9, -.16, .16, 4.86, 5.02, "gloss", "#e0a512", .05)
    return p


def ring(L=10.):
    p = rotsring(H, L, ("#4a3324", "#6b4a33", "#8a6344"), .70, 2.6, 23)
    vloer(p, H, L, kleur="#7a6a58", stoep="#a08a6c", band=("#efe0bd", "#c98a3c"))
    for s in (-1, 1):
        lat(p, (0, s * (H - .10), -.2), (0, s * (H - .28), 4.7), .46, .40, "bark", "#a37a50")
        lat(p, (0, s * (H - .3), 4.0), (0, s * (H - 2.5), 5.95), .32, .32, "bark", "#a37a50")
        p.box(-.15, .15, s * (H - .72) - .15, s * (H - .72) + .15, 3.35, 3.82, "lamp", rgb("#ffc46a", .9), .03)
        p.box(-.19, .19, s * (H - .72) - .19, s * (H - .72) + .19, 3.82, 3.92, "staal", "#3a3a38", .02)
        p.cyl((0, s * (H - .32), 4.06), (0, s * (H - .74), 4.06), .03, "staal", "#3a3a38", 6)
    lat(p, (0, -H + 1.7, 6.0), (0, H - 1.7, 6.0), .46, .46, "bark", "#a37a50")
    rng = np.random.default_rng(6)
    k = Klei(.08)
    for i in range(12):                                    # roots down through the roof
        a = rng.uniform(.5, PI - .5)
        x, r = rng.uniform(-L / 2 + .8, L / 2 - .8), 1.02
        y, z = math.cos(a) * H * r, HOOG * .5 + math.sin(a) * HOOG * .5 * r
        l = rng.uniform(.5, 1.15)
        k.buis([(x, y, z + .3), (x + rng.uniform(-.2, .2), y * .97, z - l * .5), (x + rng.uniform(-.4, .4), y * .95, z - l)], [.11, .075, .02], WORTEL)
    k.af(p, .06, ruw=.01, grof=.3)
    return p


# ------------------------------------------------------------------ the family
def das(k, q, x, z, trui, s=1., y=-.42, kop_=True, arm=None):
    """A little badger sitting or standing: its feet at z, facing the road (-y). kop_ False: the head comes as a part of its own at z + .80 s."""
    k.bol((x, y, z + .36 * s), (.25 * s, .21 * s, .33 * s), trui, .05)
    for d in (-1, 1):
        k.bol((x + d * .13 * s, y - .13 * s, z + .05 * s), (.09 * s, .14 * s, .07 * s), ZWART, .04)
        e = (arm or {}).get(d, (x + d * .30 * s, y - .16 * s, z + .30 * s))
        k.buis([(x + d * .20 * s, y, z + .55 * s), e], [.085 * s, .07 * s], ZWART, .04)
    if kop_:
        kopje(k, q, x, y, z + .80 * s, s)


def kopje(k, q, x, y, z, s=1., dicht=False):
    k.bol((x, y, z), (.22 * s, .20 * s, .19 * s), WIT, .04)
    k.buis([(x, y - .12 * s, z - .04 * s), (x, y - .34 * s, z - .07 * s)], [.125 * s, .065 * s], WIT, .05)
    for d in (-1, 1):
        k.buis([(x + d * .05 * s, y - .34 * s, z - .02 * s), (x + d * .10 * s, y - .17 * s, z + .06 * s), (x + d * .13 * s, y, z + .15 * s), (x + d * .13 * s, y + .16 * s, z + .10 * s)], [.03 * s, .055 * s, .07 * s, .07 * s], ZWART, .02, only=True)
        k.bol((x + d * .17 * s, y + .02 * s, z + .16 * s), (.06 * s, .04 * s, .065 * s), ZWART, .02)
        if dicht:
            q.pipe([(x + d * .125 * s, y - .185 * s, z + .055 * s), (x + d * .10 * s, y - .205 * s, z + .035 * s), (x + d * .07 * s, y - .21 * s, z + .05 * s)], .009 * s, "gloss", "#ffffff", 5)
        else:
            q.ball((x + d * .10 * s, y - .195 * s, z + .055 * s), (.030 * s, .02 * s, .036 * s), "gloss", WIT, 10, 6)
            q.ball((x + d * .10 * s, y - .212 * s, z + .055 * s), (.017 * s, .011 * s, .022 * s), "gloss", "#111114", 8, 6)
    k.bol((x, y - .40 * s, z - .055 * s), (.045 * s, .035 * s, .035 * s), ZWART, .01)


def kopdeel():
    """The head of one of them on its own, looking along +x: it follows him from its window."""
    q, k = Part(), Klei(.05)
    kopje(k, q, 0, 0, 0)
    k.af(q, .018, ruw=.002, grof=.1)
    return Part().put(q, yaw=PI / 2)


def raam(kleur, maak):
    """A round window like the end of a barrel: a frame, a sill with a flower pot, a lit room behind it."""
    def f():
        p = Part()
        p.put(Part().lathe([(R + .16, 0), (R + .20, .55), (R + .20, .86), (R + .10, .98), (R - .06, .98), (R - .08, .86), (R - .08, .0)], "plank", "#b5793f", 40), R=NAAR)
        for z in (.30, .72):
            p.put(Part().lathe([(R + .205, z), (R + .235, z + .02), (R + .235, z + .10), (R + .205, z + .12)], "staal", "#6d7178", 40), R=NAAR)
        n = 36
        a = np.linspace(0, 2 * PI, n + 1)                   # the wall behind and round it, light by itself: a room by lamplight
        c = rgb(kleur, .34)
        p.sheet(np.stack([np.stack([np.cos(a) * r, np.full(n + 1, -.04 if r < R else -.04), np.sin(a) * r], 1) for r in (.001, R - .07)], 1), "gloss", c, None, False, two=True)
        p.sheet(np.stack([np.stack([np.cos(a) * (R - .085), np.full(n + 1, y), np.sin(a) * (R - .085)], 1) for y in (-.04, -.88)], 1), "gloss", rgb(tone(kleur, .86), .26), None, True, two=True)
        p.box(-1.12, 1.12, -.86, -.04, -.98, -.86, "plank", "#c99a63", .02)
        p.box(-1.3, 1.3, -1.20, -.92, -R + .02, -R + .16, "plank", "#b5793f", .03)
        for x in (-.95, .95):
            p.lathe([(.07, 0), (.10, .14), (.085, .14), (.001, .11)], "verf", "#c5653a", 14, (x, -1.07, -R + .16))
            for i in range(5):
                b = i * 1.257
                p.ball((x + .075 * math.cos(b), -1.07 + .06 * math.sin(b), -R + .40), .035, "verf", ("#ff6b6b", "#ffd23f")[x > 0], 8, 6)
            p.cyl((x, -1.07, -R + .28), (x, -1.07, -R + .39), .012, "verf", "#4f8f3a", 5).ball((x, -1.07, -R + .41), .03, "verf", "#fff2b0", 8, 6)
        p.cyl((0, -.45, R - .12), (0, -.45, R - .34), .01, "staal", "#3a3a38", 5)
        p.lathe([(.001, .10), (.16, 0), (.15, -.01), (.001, .06)][::-1], "verf", "#c0392b", 18, (0, -.45, R - .42)).ball((0, -.45, R - .44), .06, "gloei", rgb("#ffe6a0", 1.), 12, 8)
        k = Klei(.05)
        maak(p, k)
        k.af(p, .024, ruw=.002, grof=.12)
        return p
    return f


V = -.86                                                   # the floor of a room


def bed(q, k):
    q.box(-.95, .95, -.80, -.12, V, V + .22, "plank", "#a5673a", .03).box(-1.02, -.92, -.82, -.10, V, V + .75, "plank", "#a5673a", .03).box(.92, 1.0, -.82, -.10, V, V + .48, "plank", "#a5673a", .03)
    k.blok((0, -.46, V + .32), (.90, .32, .10), WIT, .06)
    k.bol((-.62, -.46, V + .48), (.26, .28, .11), "#fdf7e6", .04)
    k.bol((.22, -.46, V + .48), (.68, .33, .24), "#d8504a", .06)
    for i in range(6):
        k.bol((-.22 + i * .19, -.62, V + .60), (.055, .16, .09), "#ffd98a", .01, only=True)
    kopje(k, q, -.60, -.50, V + .66, .95, dicht=True)
    for i, (x, z, s) in enumerate(((-.24, .28, .07), (-.06, .46, .09), (.16, .68, .12))):      # it snores
        for a, b in (((-1, 1), (1, 1)), ((1, 1), (-1, -1)), ((-1, -1), (1, -1))):
            lat(q, (x + a[0] * s, -.5, z + a[1] * s), (x + b[0] * s, -.5, z + b[1] * s), .028, .03, "gloss", rgb("#ffffff", .5), (0, 1, 0), 0)


def keuken(q, k):
    q.box(-1.0, -.05, -.62, -.08, V, V + .62, "plank", "#3f8f86", .02).box(-1.04, 0, -.66, -.06, V + .62, V + .68, "verf", "#efe6d2", .01)
    q.lathe([(.001, 0), (.20, 0), (.23, .10), (.22, .24), (.19, .24), (.18, .06), (.001, .05)], "gloss", "#c0392b", 22, (-.45, -.36, V + .68))
    q.cyl((-.45, -.36, V + .86), (-.45, -.36, V + .885), .185, "gloei", rgb("#ff9f3c", .4), 20)
    for i, z in enumerate((1.02, 1.17, 1.33)):
        q.ball((-.45 + .05 * (-1) ** i, -.36, V + z), .05 + .015 * i, "verf", "#f6f3ec", 10, 7)
    for i in range(4):
        q.cyl((-.9 + i * .22, -.08, .62), (-.9 + i * .22, -.16, .62), .015, "staal", "#6d7178", 5)
        q.put(Part().lathe([(.075, 0), (.08, .02), (.001, .03)], "gloss", ("#ffc72e", "#d9dde2", "#c5653a", "#d9dde2")[i], 14), [(-.9 + i * .22, -.17, .50)], R=NAAR)
    das(k, q, .42, V, "#4a7fc0", 1.12, kop_=False, arm={-1: (-.18, -.50, V + .98)})
    q.cyl((-.18, -.50, V + .98), (-.36, -.38, V + .80), .016, "plank", "#c99a63", 6)
    k.bol((.42, -.42, V + 1.16), (.17, .17, .07), WIT, .03).bol((.42, -.42, V + 1.26), (.15, .15, .10), WIT, .04)


def badkamer(q, k):
    k.blok((0, -.45, V + .28), (.72, .30, .26), "#f3f6f8", .12)
    k.blok((0, -.45, V + .52), (.60, .20, .20), None, .10, cut=True)
    for i, (x, y, z, r) in enumerate(((-.4, -.5, .56, .13), (-.2, -.35, .60, .12), (.02, -.55, .57, .13), (.3, -.4, .60, .14), (.48, -.52, .55, .11), (-.52, -.36, .55, .10), (.16, -.34, .64, .10))):
        k.bol((x, y, V + z), r, "#eefaff", .05)
    das(k, q, -.10, V + .28, GRIJS, 1.05, kop_=False, arm={1: (.34, -.62, V + 1.18)})
    q.ball((.52, -.62, V + .68), (.09, .07, .065), "gloss", "#ffd23f", 12, 8).ball((.58, -.62, V + .77), .05, "gloss", "#ffd23f", 10, 7).ball((.635, -.62, V + .765), (.03, .02, .012), "gloss", "#ff7a1f", 8, 5)
    q.pipe([(.66, -.12, V + .5), (.66, -.12, V + 1.0), (.50, -.30, V + 1.02)], .03, "goud", WHITE, 8)
    for i in range(6):
        for j in range(2):
            q.box(-1.02 + i * .35, -.70 + i * .35, -.10, -.06, .26 + j * .33, .56 + j * .33, "gloss", rgb(("#8fd3ea", "#ffffff")[(i + j) % 2], .25), .01)


def werkplaats(q, k):
    k.bol((-.62, -.40, V + .06), (.40, .30, .26), AARDE2, .08)
    k.bol((-.80, -.52, V + .22), (.12, .10, .09), "#9a8f80", .04)
    q.sheet([[(.10, -.74, V + .52), (.85, -.80, V + .56)], [(.18, -.62, V + .22), (.70, -.62, V + .22)], [(.18, -.30, V + .22), (.70, -.30, V + .22)], [(.10, -.18, V + .52), (.85, -.12, V + .56)]], "gloss", "#4f9a3c", None, True, two=True)
    k.bol((.46, -.46, V + .48), (.30, .22, .16), AARDE2, .05)
    q.cyl((.88, -.40, V + .13), (.88, -.52, V + .13), .13, "rubber", "#1b1d21", 18)
    for y in (-.62, -.30):
        q.pipe([(.86, y, V + .16), (.20, y, V + .24), (-.30, y, V + .46)], .02, "plank", "#c99a63", 6)
    das(k, q, -.22, V, "#e0a512", 1.12, kop_=False)
    k.vorm(lambda P: np.maximum(np.linalg.norm((P - (-.22, -.42, V + 1.02)) / (1., 1., .9), axis=-1) - .25, (V + 1.05) - P[..., 2]), (-.5, -.7, V + 1.0), (.06, -.15, V + 1.3), "#ffc21f", .01)
    q.cyl((-.95, -.20, V + .1), (-.75, -.20, V + 1.25), .022, "plank", "#c99a63", 6)
    q.ball((-1.0, -.20, V + .10), (.11, .03, .15), "staal", "#c3c9ce", 12, 7)


def muziek(q, k):
    q.box(-.95, .10, -.50, -.10, V, V + .86, "plankdonker", "#6b3f24", .03).box(-.95, .10, -.72, -.46, V + .44, V + .52, "plankdonker", "#6b3f24", .02)
    for i in range(12):
        q.box(-.90 + i * .082, -.825 + i * .082, -.70, -.52, V + .52, V + .54, "gloss", WIT, .004)
        if i % 7 not in (2, 6):
            q.box(-.845 + i * .082, -.795 + i * .082, -.63, -.50, V + .54, V + .565, "gloss", "#1b1d21", .004)
    das(k, q, .46, V, "#8a4fc0", 1.12, kop_=False, arm={-1: (.02, -.66, V + .62)})
    for i, (x, z) in enumerate(((-.70, .42), (-.35, .66), (.02, .50))):
        q.ball((x, -.35, z), (.055, .03, .045), "gloss", rgb("#ffd23f", .4), 10, 7).box(x + .040, x + .056, -.36, -.34, z, z + .22, "gloss", rgb("#ffd23f", .4), 0)


def taart(q, k):
    q.cyl((0, -.45, V), (0, -.45, V + .42), .05, "plank", "#a5673a", 10).cyl((0, -.45, V + .42), (0, -.45, V + .47), .52, "verf", "#efe6d2", 28)
    for i, (r, z, c) in enumerate(((.32, .47, "#f7c5d5"), (.23, .63, "#fff4dc"), (.14, .77, "#f7c5d5"))):
        q.lathe([(r, 0), (r, .13), (r - .02, .15), (.001, .15)], "verf", c, 26, (0, -.45, V + z))
        for j in range(12):
            b = j * PI / 6
            q.ball((r * math.cos(b), -.45 + r * math.sin(b), V + z + .14), .026, "verf", "#d8504a" if i % 2 == 0 else "#ffd23f", 8, 5)
    for j in range(5):
        b = j * 1.257
        x, y = .085 * math.cos(b), -.45 + .085 * math.sin(b)
        q.cyl((x, y, V + .92), (x, y, V + 1.03), .013, "verf", ("#4a7fc0", "#ffffff")[j % 2], 6).ball((x, y, V + 1.065), (.016, .016, .032), "gloei", rgb("#ffb347", 1.), 8, 6)
    das(k, q, -.72, V, "#d8504a", .95, y=-.36, kop_=False)
    das(k, q, .72, V, "#4f9a3c", .95, y=-.36)
    q.lathe([(.11, 0), (.001, .26)], "verf", "#ffd23f", 16, (.72, -.34, V + .92))
    for i in range(9):                                     # little flags over it
        t = i / 8 * 2 - 1
        q.sheet([[(t * 1.05 - .07, -.30, .86 - .22 * (1 - t * t)), (t * 1.05 + .07, -.30, .86 - .22 * (1 - t * t))], [(t * 1.05, -.30, .70 - .22 * (1 - t * t)), (t * 1.05 + .001, -.30, .70 - .22 * (1 - t * t))]], "verf", ("#d8504a", "#ffd23f", "#4a7fc0")[i % 3], None, False, two=True)


DELEN = dict(DasPoort=poort, DasKop=kop, DasRing=ring, DasKopje=kopdeel, DasRaam0=raam("#f0c98a", bed), DasRaam1=raam("#ffe0a0", keuken), DasRaam2=raam("#a9dcea", badkamer),
             DasRaam3=raam("#e8b98a", werkplaats), DasRaam4=raam("#d9b8e8", muziek), DasRaam5=raam("#ffd6a0", taart))
LOOSE = tuple(DELEN)
