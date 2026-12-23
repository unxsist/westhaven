"""Round wooden signs for the gold town, one per building: what is sold there as a big golden picture, for who does not
read. They hang over the walk, square to the street, the same on both sides. The wall is at y 0, the ring at z 0."""
from gereed import *

GOUD, DARK, CREAM, RED, BLUE, GREEN, BROWN = "#ffc22e", "#3a2415", "#fff0cf", "#e0382c", "#2f7fd8", "#2f9a55", "#a8642c"
CY = 1.55       # the middle of the disc in front of the wall
CZ = -1.25      # and below the bracket


def beide(p, poly, col, d=.05, mat="gloss", base=.07, holes=()):
    """A flat shape in relief on both faces. poly: (u along the wall-normal, v up) round the middle."""
    P = np.array(poly, float)
    for s in (-1, 1):
        q = Part()
        o = np.column_stack([P[:, 0], P[:, 1]])
        q.plate(o, [np.array(h, float) for h in holes], base + d, d, mat, col)
        # local x -> +-y, local y -> z, local z -> +-x
        R = np.array([[0, 0, s], [s, 0, 0], [0, 1, 0]], float)
        p.put(q, [(0, CY, CZ)], R=R)


def ring_(r, n=28, x=0., z=0., r2=None):
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    return np.column_stack([x + r * np.cos(a), z + (r2 or r) * np.sin(a)])


def box_(x0, x1, z0, z1):
    return [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]


def draai(poly, a, at=(0, 0)):
    c, s = math.cos(a), math.sin(a)
    P = np.array(poly, float)
    return np.column_stack([P[:, 0] * c - P[:, 1] * s + at[0], P[:, 0] * s + P[:, 1] * c + at[1]])


def ster(n, r, q, a0=PI / 2):
    a = a0 + np.arange(2 * n) * PI / n
    k = np.where(np.arange(2 * n) % 2, q, r)
    return np.column_stack([k * np.cos(a), k * np.sin(a)])


def bord(ground):
    q = Part()
    q.lathe([(0, -.06), (.96, -.06), (1.02, 0), (.96, .06), (0, .06)], "wood", ground, 40)
    q.lathe([(.88, .058), (.98, .058), (.98, .095), (.88, .095), (.88, .058)], "gloss", GOUD, 40)
    q.lathe([(.88, -.095), (.98, -.095), (.98, -.058), (.88, -.058), (.88, -.095)], "gloss", GOUD, 40)
    R = np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]])
    p = Part()
    p.put(q, [(0, CY, CZ)], R=R)
    p.box(-.06, .06, -.05, 2.75, .0, .12, "wood", DARK, .015)
    p.pipe([(0, .05, -.75), (0, .35, -.40), (0, .80, 0)], .04, "wood", DARK, 8)
    for y in (CY - .55, CY + .55):
        p.pipe([(0, y, 0), (0, y, CZ + .80)], .018, "steel", "#8c949a", 6)
    p.ball((0, 2.78, .06), .09, "gloss", GOUD, 10, 6)
    return p


def alle(parts):
    def saloon(p):
        beide(p, [(-.34, .30), (-.24, -.52), (.24, -.52), (.34, .30)], "#ffe26a")
        beide(p, [(-.30, .10), (-.24, -.52), (.24, -.52), (.30, .10)], "#ff9a2e", .06)
        beide(p, draai(box_(-.03, .03, -.35, .55), -.35, (.14, .10)), RED, .10)
        beide(p, ring_(.19, 20, -.30, .32), "#fff36a", .11)
        beide(p, ring_(.13, 20, -.30, .32), "#ffd21f", .13)

    def bank(p):
        for n, (x, z, r) in enumerate(((-.28, -.28, .34), (.30, -.24, .34), (.0, .26, .42))):
            beide(p, ring_(r, 28, x, z), "#d8901a", .05 + .006 * n + .02 * (r > .4))
            beide(p, ring_(r * .82, 28, x, z), "#ffd84a", .075 + .006 * n + .02 * (r > .4))
            beide(p, ster(5, r * .52, r * .24) + [x, z], "#e8a21e", .09 + .006 * n + .02 * (r > .4))

    def winkel(p):
        for n, (x, z, c) in enumerate(((-.26, .10, RED), (.02, .20, GREEN), (.28, .10, RED), (-.10, .34, "#ff9a2e"), (.18, .36, "#ffd23f"))):
            beide(p, ring_(.20, 20, x, z), c, .068 - .004 * n)
        beide(p, [(-.56, .06), (-.42, -.52), (.42, -.52), (.56, .06)], BROWN, .09)
        for z in (-.12, -.32):
            beide(p, box_(-.50 - z * -.0, .50, z - .03, z + .03), "#e0a868", .11)

    def sheriff(p):
        beide(p, ster(6, .74, .40), GOUD, .06)
        for k in range(6):
            a = PI / 2 + k * PI / 3
            beide(p, ring_(.09, 14, .74 * math.cos(a), .74 * math.sin(a)), "#ffe07a", .09)
        beide(p, ring_(.26, 24), "#e09a1a", .08)
        beide(p, ster(5, .20, .09), "#fff0b0", .10)

    def hotel(p):
        beide(p, box_(-.66, -.56, -.46, .22), BROWN, .07)
        beide(p, box_(.56, .66, -.46, -.02), BROWN, .07)
        beide(p, box_(-.58, .58, -.34, -.16), "#ffffff", .05)
        beide(p, box_(-.20, .58, -.18, .02), RED, .07)
        beide(p, ring_(.17, 20, -.36, -.06, .11), "#ffffff", .08)
        a, b = np.radians(np.linspace(51.6, 308.4, 20)), np.radians(np.linspace(281.1, 78.9, 16)[1:-1])
        beide(p, draai(np.vstack([np.column_stack([.30 * np.cos(a), .30 * np.sin(a)]), np.column_stack([.14 + .24 * np.cos(b), .24 * np.sin(b)])]), -.5, (-.05, .42)), "#ffe26a", .06)

    def dokter(p):
        t = np.linspace(0, 2 * PI, 37)[:-1]
        x, y = 16 * np.sin(t) ** 3, 13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)
        beide(p, np.column_stack([x, y])[::-1] * .040, RED, .06)
        beide(p, draai(rrect(-.36, .36, -.12, .12, .11, 6), .6), "#ffd9a8", .09)
        beide(p, draai(box_(-.12, .12, -.12, .12), .6), "#fff3e2", .10)

    def smid(p):
        beide(p, [(-.62, .22), (-.30, -.02), (-.14, -.06), (-.14, -.24), (-.36, -.44), (-.36, -.54), (.36, -.54), (.36, -.44), (.14, -.24), (.14, -.06), (.46, .02), (.46, .22)], "#5d666d", .08)
        beide(p, draai(box_(-.04, .04, -.42, .30), -.9, (.16, .46)), BROWN, .07)
        beide(p, draai(box_(-.22, .22, -.12, .12), -.9, (.42, .66)), "#aeb7bd", .10)

    def postkoets(p):
        beide(p, ring_(.70, 36), BROWN, .07, holes=[ring_(.56, 36)[::-1]])
        for k in range(4):
            beide(p, draai(box_(-.60, .60, -.045, .045), k * PI / 4), "#c98848", .055 + .002 * k)
        beide(p, ring_(.18, 20), GOUD, .10)

    def kapper(p):
        for s in (-1, 1):
            q = draai([(-.05, -.10), (.05, -.10), (.09, .30), (.0, .74), (-.06, .30)], s * .30, (0, 0))
            beide(p, q, "#d5dde2", .06 + .02 * (s > 0))
            c = (s * .22, -.36)
            beide(p, ring_(.22, 24, *c), RED, .07 + .02 * (s > 0), holes=[ring_(.12, 24, *c)[::-1]])
        beide(p, ring_(.06, 12), GOUD, .12)

    def theater(p):
        beide(p, [(-.50, .50), (-.54, 0), (-.34, -.42), (0, -.62), (.34, -.42), (.54, 0), (.50, .50), (.24, .42), (0, .40), (-.24, .42)], CREAM, .07)
        for s in (-1, 1):
            beide(p, draai(ring_(.13, 16, 0, 0, .07), s * .3, (s * .23, .14)), DARK, .085)
        a = np.linspace(PI * 1.10, PI * 1.90, 12)
        beide(p, np.vstack([np.column_stack([.32 * np.cos(a), -.10 + .34 * np.sin(a)]), np.column_stack([.30 * np.cos(a[::-1]), -.12 + .14 * np.sin(a[::-1])])]), RED, .085)

    def bakker(p):
        beide(p, rrect(-.60, .60, -.34, .30, .30, 8), "#d8893a", .07)
        for x in (-.30, .0, .30):
            beide(p, draai(ring_(.05, 12, 0, 0, .22), -.45, (x, .02)), "#ffdf9f", .09)

    def stal(p):
        a = np.linspace(-1.05, PI + 1.05, 26)
        out = np.column_stack([.62 * np.cos(a), -.02 + .66 * np.sin(a)])
        inn = np.column_stack([.36 * np.cos(a[::-1]), .0 + .40 * np.sin(a[::-1])])
        beide(p, np.vstack([out, inn]), "#c9d2d8", .08)
        for t in np.linspace(-.7, PI + .7, 7):
            beide(p, ring_(.045, 10, .49 * math.cos(t), -.01 + .53 * math.sin(t)), "#4a525a", .10)

    grounds = ("#6b3f22", "#2f5f4a", "#8a5a33", "#274a72", "#3a3560", "#f3e6cc", "#7a2c22", "#e8d3a8", "#23586a", "#5a2440", "#3f6a8a", "#8a3a22")
    for k, f in enumerate((saloon, bank, winkel, sheriff, hotel, dokter, smid, postkoets, kapper, theater, bakker, stal)):
        p = bord(grounds[k])
        f(p)
        parts["Uithang%d" % (k + 1)] = p
