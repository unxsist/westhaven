"""What hangs over the narrow streets, from house to house: the wash, flags of cut paper, lampions, coloured bulbs. Every line is 8 m long
(x -4 to 4, its hooks at z = 0) or 16 m (Lang...), and is stretched to its street. Cloth wears "doek": UV.y = how far a point hangs from the rope, so the wind
moves its hem and not its pegs. LijnKaal is the rope when the wash has flown away; LijnBroek is what stays hanging on his car."""
import math
from bouw import *

ZAK, HALF, OP = .42, 4., 0.                                # how deep it hangs, half its length, and where on it the piece being made has its x = 0
LOS = False                                                 # only what hangs on it, without the rope
BONT = ("#e8452e", "#ffb52e", "#3f8fd8", "#4fb06a", "#f2d24a", "#d85a9a", "#7a5ac8", "#ffffff", "#2fb0b8")


def hoogte(x):
    return -ZAK * (1. - ((x + OP) / HALF) ** 2)


def touw_(p, r=.017, col="#e6dcc4"):
    if LOS:
        return
    H = HALF
    p.pipe([(x, 0, hoogte(x)) for x in np.linspace(-H, H, 25 if H < 5 else 41)], r, "fabric", col, 6)
    for s in (-1, 1):                                       # the wheel it runs over, on a bracket in the wall
        p.cyl((s * (H - .07), -.03, 0), (s * (H - .07), .03, 0), .085, "steel", "#5b6066", 14)
        p.cyl((s * (H - .07), 0, 0), (s * (H + .12), 0, 0), .02, "steel", "#5b6066", 6)


def knijper(p, x, col="#e2b878", y=0.):
    p.box(x - .013, x + .013, y - .022, y + .022, hoogte(x) - .055, hoogte(x) + .06, "wood", col, .004)


def lap(p, x0, x1, h, col, vorm=None, nu=7, nv=9, z=None, y=0., los=0., bol=.035, vanaf=0.):
    """A piece of cloth on the rope between x0 and x1, h long. vorm(v) -> (left, right) as a part of its width; col: a colour or f(u, v)."""
    vorm = vorm or (lambda v: (0., 1.))
    P, U = np.zeros((nu + 1, nv + 1, 3)), np.zeros((nu + 1, nv + 1, 2))
    for i in range(nu + 1):
        for j in range(nv + 1):
            v = j / nv
            l, r = vorm(v)
            u = l + (r - l) * i / nu
            x = x0 + (x1 - x0) * u
            top = hoogte(min(max(x, x0), x1)) if z is None else z
            P[i, j] = x, y + bol * math.sin(u * 7 + x0 * 3) * v + .02 * math.sin(u * 19) * v, top - .015 - h * v
            U[i, j] = u, vanaf + (1. - vanaf) * v * min(1., h / 1.1) + los
    if callable(col):
        C = np.array([[rgb(col((i + .5) / nu, (j + .5) / nv)) for j in range(nv)] for i in range(nu)])
    else:
        C = rgb(col)
    p.sheet(P, "doek", C, U)


def strepen(a, b, n=6, om=False):
    return lambda u, v: a if int((u if om else v) * n) % 2 else b


def stippen(a, b, n=4):
    return lambda u, v: b if ((u * n) % 1 - .5) ** 2 + ((v * n) % 1 - .5) ** 2 < .075 else a


def laken(p, x, b, h, col):
    lap(p, x, x + b, h, col, nu=12 if callable(col) else 9, nv=12 if callable(col) else 8)
    for k in range(3):
        knijper(p, x + .05 + (b - .1) * k / 2)


def hemd(p, x, s, col, kraag="#ffffff", nr=None):
    """A shirt upside down on its hem, as people hang them: the sleeves dangle."""
    b, h = .62 * s, .74 * s
    def vorm(v):
        return (0., 1.) if v < .62 else (.0 + .02, .98) if v < .9 else (.16, .84)
    lap(p, x, x + b, h, col, vorm, 10, 12)
    for k in (0, 1):                                       # its sleeves hang down from the shoulders
        a = x - .10 * s if k == 0 else x + b - .16 * s
        z = hoogte(x + b / 2) - h * .66
        lap(p, a, a + .26 * s, .46 * s, col if not callable(col) else col(.1, .1), lambda v, k=k: (.0 + (.25 if k else 0) * (1 - v), 1. - (.25 if not k else 0) * (1 - v)), 4, 6, z, .015, .15, .02, .35)
    zk = hoogte(x + b / 2) - h - .02
    p.pipe([(x + b / 2 + .13 * s * math.cos(t), .012, zk + .05 * s * math.sin(t)) for t in np.linspace(0, 2 * PI, 13)[:-1]], .014, "fabric", kraag, 5, loop=True)
    if nr:
        bordje_(p, x + b / 2, hoogte(x + b / 2) - h * .45, nr, .26 * s)
    knijper(p, x + .05), knijper(p, x + b - .05)


def bordje_(p, x, z, nr, h):
    """A big number on a football shirt, out of strokes (upside down like the shirt)."""
    S = {"1": [((0, -1), (0, 1))], "7": [((-.5, -1), (.5, -1)), ((.5, -1), (-.1, 1))], "4": [((.3, 1), (.3, -1)), ((.3, -1), (-.5, .35)), ((-.5, .35), (.6, .35))], "0": [((-.45, -1), (.45, -1)), ((.45, -1), (.45, 1)), ((.45, 1), (-.45, 1)), ((-.45, 1), (-.45, -1))]}[nr]
    for a, b in S:
        for y in (.03, -.03):
            p.cyl((x - a[0] * h * .5, y, z + a[1] * h * .5), (x - b[0] * h * .5, y, z + b[1] * h * .5), .024, "fabric", "#ffffff", 5)


def broek(p, x, s, col, kort=False, tuin=False):
    b, h = .50 * s, (.42 if kort else .92) * s
    lap(p, x, x + b, h * (.45 if kort else .30), col, nu=8, nv=4)
    z = hoogte(x + b / 2) - h * (.44 if kort else .29)
    for a, c in ((0., .47), (.53, 1.)):
        lap(p, x + b * a, x + b * c, h * (.56 if kort else .71), col, lambda v: (.03 * v, 1. - .03 * v), 4, 8, z, .0, 0., .03, .28)
    if tuin:
        for c in (.12, .72):
            p.box(x + b * c, x + b * (c + .16), -.01, .015, hoogte(x + b * c) + .0, hoogte(x + b * c) + .02, "fabric", "#f2d24a", .004)
    knijper(p, x + .04), knijper(p, x + b - .04)


def sok(p, x, s, col, teen="#ffffff"):
    P = [(0, 0), (0, -.16), (0, -.25), (.03, -.31), (.09, -.345), (.15, -.35)]
    z = hoogte(x)
    n = len(P)
    for i in range(n - 1):
        a, b = P[i], P[i + 1]
        c = col[i % len(col)] if i < n - 2 else teen
        p.pipe([(x + a[0] * s, 0, z + a[1] * s - .01), (x + b[0] * s, 0, z + b[1] * s - .01)], .042 * s, "fabric", c, 8)
    knijper(p, x)


def onderbroek(p, x, s, col, stip):
    b, h = .56 * s, .40 * s
    lap(p, x, x + b, h, stippen(col, stip, 5), lambda v: (0., 1.) if v < .55 else (.0 + .9 * (v - .55), 1. - .9 * (v - .55)), 12, 10)
    knijper(p, x + .05), knijper(p, x + b - .05)


def jurk(p, x, s, col, rand):
    b, h = .66 * s, 1.0 * s
    lap(p, x, x + b, h, lambda u, v: rand if v > .88 or .30 < v < .36 else col, lambda v: (.30, .70) if v < .1 else (.27, .73) if v < .33 else (.27 - .27 * (v - .33) / .67, .73 + .27 * (v - .33) / .67), 9, 14)
    knijper(p, x + b * .33), knijper(p, x + b * .67)


def beer(p, x, s=1.):
    """The teddy bear has been in the wash: he hangs by his ears and looks a bit surprised."""
    z, c, l = hoogte(x) - .06, "#b9793f", "#ecc894"
    kop = (x, 0, z - .20 * s)
    for k in (-1, 1):
        p.ball((x + k * .12 * s, 0, z - .05 * s), .062 * s, "fabric", c, 12, 8)
        knijper(p, x + k * .12 * s, "#e8452e")
        p.ball((x + k * .055 * s, .135 * s, z - .185 * s), .018 * s, "gloss", "#14100c", 8, 6)
        p.pipe([(x + k * .13 * s, 0, z - .40 * s), (x + k * .20 * s, .01, z - .50 * s), (x + k * .21 * s, .02, z - .62 * s)], .05 * s, "fabric", c, 9)
        p.ball((x + k * .21 * s, .02, z - .64 * s), .055 * s, "fabric", l, 9, 7)
        p.pipe([(x + k * .075 * s, 0, z - .66 * s), (x + k * .10 * s, .03, z - .80 * s), (x + k * .10 * s, .05, z - .92 * s)], .062 * s, "fabric", c, 9)
        p.ball((x + k * .10 * s, .08 * s, z - .95 * s), .07 * s, "fabric", l, 10, 7)
    p.ball(kop, .145 * s, "fabric", c, 18, 12), p.ball((x, .10 * s, z - .235 * s), .07 * s, "fabric", l, 12, 8), p.ball((x, .165 * s, z - .215 * s), .024 * s, "gloss", "#2a1a10", 8, 6)
    p.ball((x, 0, z - .53 * s), .165 * s, "fabric", c, 18, 12), p.ball((x, .065 * s, z - .54 * s), .12 * s, "fabric", l, 14, 10)
    for k in range(3):                                     # drops
        p.ball((x + (-.1, .1, .02)[k] * s, .06, z - (1.10, 1.2, 1.32)[k] * s), .014, "gloss", "#a8dcff", 6, 5)


def was1():
    p = Part()
    touw_(p)
    laken(p, -3.55, 1.5, 1.25, "#ffffff"), laken(p, -1.92, 1.05, 1.15, strepen("#7fc0ea", "#ffffff", 8, True))
    hemd(p, -.62, 1.15, "#e8452e", nr="7"), hemd(p, .22, .95, "#e8452e", nr="1"), hemd(p, .95, .72, "#e8452e", nr="4"), hemd(p, 1.52, .5, "#e8452e")
    broek(p, 1.98, .9, "#3f6fb8", True), onderbroek(p, 2.52, 1.0, "#ffffff", "#e8452e")
    for k in range(3):
        sok(p, 3.2 + .16 * k, .8, ("#ffb52e", "#3f8fd8"))
    return p


def was2():
    p = Part()
    touw_(p)
    jurk(p, -3.5, 1.1, "#ffcf3a", "#ffffff"), jurk(p, -2.68, .75, "#ffcf3a", "#ffffff"), beer(p, -1.75, 1.15)
    laken(p, -1.3, 1.35, 1.1, stippen("#f2a0c0", "#ffffff", 5))
    for k, c in enumerate(("#4fb06a", "#e8452e", "#3f8fd8", "#f2d24a", "#7a5ac8")):
        sok(p, .25 + .17 * k, .85, (c, "#ffffff"), c)
    broek(p, 1.18, 1.1, "#8a5a3a"), hemd(p, 1.88, 1.05, strepen("#2f64b8", "#ffffff", 7)), hemd(p, 2.72, .62, strepen("#2f64b8", "#ffffff", 7))
    lap(p, 3.22, 3.5, .75, strepen("#3fb0a0", "#f7f3e6", 6), nv=12), knijper(p, 3.26), knijper(p, 3.46)
    return p


def was3():
    p = Part()
    touw_(p)
    laken(p, -3.5, .72, .95, "#3fb0b8"), laken(p, -2.72, .72, .95, "#ff9a5a"), laken(p, -1.94, .72, .95, "#ffd45a")      # towels
    onderbroek(p, -1.1, 1.9, "#ffd9e6", "#e84a8a")                                                                      # whose may these be?
    hemd(p, .12, 1.0, "#ffffff"), hemd(p, .9, 1.0, "#a8d8b0"), jurk(p, 1.62, 1.05, "#d85a9a", "#ffe08a")
    for k in range(4):                                     # a whole row of nappies and a bib
        lap(p, 2.42 + .27 * k, 2.42 + .27 * k + .23, .26, ("#ffffff", "#e6f4ff")[k % 2], nu=3, nv=3), knijper(p, 2.42 + .27 * k + .115)
    sok(p, 3.6, .8, ("#e8452e", "#ffffff"))
    return p


def kaal():
    p = Part()
    touw_(p)
    for x in np.linspace(-3.4, 3.4, 15):
        knijper(p, x + .07 * math.sin(x * 9))
    sok(p, 1.1, .85, ("#e8452e", "#ffffff"))               # one sock stays, always
    return p


def vlag1():
    """Pennants, eighteen of them."""
    p = Part()
    touw_(p, .012, "#ffffff")
    n = 18
    for k in range(n):
        x = -3.75 + 7.5 * k / n
        lap(p, x + .02, x + 7.5 / n - .02, .52, BONT[k % 7], lambda v: (.5 * v, 1. - .5 * v), 4, 5)
    return p


def vlag2():
    """Cut paper: squares with holes in the shape of suns, hearts and birds, a fringe below."""
    p = Part()
    touw_(p, .012, "#ffffff")
    n, m = 9, 15
    for k in range(n):
        x, b, h = -3.72 + 7.44 * k / n, 7.44 / n - .06, .62
        z = [hoogte(x + b * i / m) - .01 for i in range(m + 1)]
        def dicht(u, v):
            a, c = u * 2 - 1, v * 2 - 1
            if v > .84:
                return int(u * m) % 2 == 0
            r = math.hypot(a, c * .9 + .05)
            if k % 3 == 0:
                return not (r < .26 or (.36 < r < .72 and math.cos(math.atan2(c, a) * 8) > .25))
            if k % 3 == 1:
                q, w = abs(a) * 1.5, -(c + .05) * 1.5
                return not ((q * q + w * w - .55) ** 3 - q * q * w ** 3 < 0) and not (abs(a) > .78 and int(v * m) % 2)
            return not (abs(a) < .75 and abs(c + .3 - .5 * abs(math.sin(a * 4.2))) < .15) and not (r < .9 and c > .25 and int(u * m) % 3 == 1)
        V, T, U = [], [], []
        for i in range(m):
            for j in range(m):
                if not dicht((i + .5) / m, (j + .5) / m):
                    continue
                o = len(V)
                for a, c in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                    V.append((x + b * a / m, 0, z[a] - h * c / m)), U.append((a / m, c / m * .7))
                T += [(o, o + 1, o + 2), (o, o + 2, o + 3)]
        V, T, U = np.array(V, float), np.array(T), np.array(U, float)
        p.add("doek", V, T, np.tile((0., 1., 0.), (len(T), 3, 1)), U[T], rgb(BONT[(k * 4 + 1) % 9]))
    return p


def lampion_(p, x, r, col, vorm=0):
    z = hoogte(x)
    p.cyl((x, 0, z), (x, 0, z - .16), .008, "fabric", "#ffffff", 5)
    c = z - .16 - r * (1. if vorm != 1 else 1.35)
    k = 1. if vorm == 0 else 1.35 if vorm == 1 else .62
    prof = [(max(.0, r * math.cos(t)) * (1. + .025 * math.cos(i * PI)) + .02, c + r * k * math.sin(t)) for i, t in enumerate(np.linspace(-PI / 2 + .22, PI / 2 - .22, 15))]
    p.lathe(prof, "glowpaint", rgb(col, .55), 20, (x, 0, 0), 60.)
    for s in (-1, 1):
        p.cyl((x, 0, c + s * r * k * .985 - .02), (x, 0, c + s * r * k * .985 + .02), r * .30, "wood", "#5b3a22", 12)
    p.cyl((x, 0, c - r * k), (x, 0, c - r * k - .22), .012, "fabric", "#ffcf5a", 5), p.ball((x, 0, c - r * k - .10), .03, "fabric", "#ffcf5a", 8, 6)


def lamp1():
    p = Part()
    touw_(p, .012, "#3a3430")
    for k, (x, r, c, v) in enumerate(((-3.3, .20, "#ff6a4a", 0), (-2.45, .30, "#ffd05a", 0), (-1.55, .17, "#ff9ad0", 1), (-.75, .24, "#7fd0ff", 2), (.15, .36, "#ff7a50", 0), (1.1, .19, "#a8e08a", 1), (1.9, .27, "#ffe08a", 0), (2.75, .22, "#c8a0ff", 2), (3.4, .16, "#ff9a5a", 0))):
        lampion_(p, x, r, c, v)
    return p


def lamp2():
    """Coloured bulbs, stars and one moon."""
    p = Part()
    touw_(p, .014, "#2a3036")
    for k in range(17):
        x = -3.7 + 7.4 * k / 16
        z, c = hoogte(x), ("#ffcf7a", "#ff7a6a", "#8fe0a0", "#8fc8ff", "#ffb0e0")[k % 5]
        p.cyl((x, 0, z), (x, 0, z - .09), .028, "rubber", "#22262a", 8)
        if k % 4 == 2:
            r = .17
            o = np.array([(r * (1. if i % 2 == 0 else .45) * math.sin(i * PI / 5), r * (1. if i % 2 == 0 else .45) * math.cos(i * PI / 5)) for i in range(10)])
            for s in (-1, 1):                              # a star with a ridge
                V = np.concatenate([np.array([(x + a, 0., z - .27 + b) for a, b in o]), [(x, s * .055, z - .27)]])
                T = np.array([(i, (i + 1) % 10, 10) if s > 0 else ((i + 1) % 10, i, 10) for i in range(10)])
                p.add("glowpaint", V, T, None, None, rgb("#ffe08a", .7))
        else:
            p.ball((x, 0, z - .15), .062, "glowpaint", rgb(c, .85), 12, 9)
    return p


def broekjas():
    """Off the line: huge spotted underpants, to hang over the nose of whatever flew through them. Middle at 0, 1.5 m wide."""
    p = Part()
    n = 16
    for kant in (-1, 1):
        P, U = np.zeros((n + 1, n + 1, 3)), np.zeros((n + 1, n + 1, 2))
        C = np.zeros((n, n, 4))
        for i in range(n + 1):
            for j in range(n + 1):
                u, v = i / n, j / n
                l = 0. if v < .55 else .9 * (v - .55)
                a = l + (1 - 2 * l) * u
                P[i, j] = (a - .5) * 1.5, kant * (.05 + .13 * math.sin(PI * a) * (1. - .55 * v)) + .02 * math.sin(a * 17) * v, .5 - 1.0 * v
                U[i, j] = u, v * .8
        for i in range(n):
            for j in range(n):
                C[i, j] = rgb(stippen("#ffd9e6", "#e84a8a", 4)((i + .5) / n, (j + .5) / n) if j > 0 else "#e84a8a")
        p.sheet(P, "doek", C, U, flip=kant > 0)
    return p


def los(maak, dz=.42):
    """One piece of the wash by itself, its middle at 0: what flies through the air when somebody took the line along."""
    p, q = Part(), Part()
    maak(p)
    q.put(p, [(0, 0, dz)])
    return q


def lang(links, rechts, r=.017, col="#e6dcc4"):
    """The same for the wide streets (14 to 20 m): 16 m long, two of the short ones side by side on one deeper rope."""
    global ZAK, HALF, OP, LOS
    ZAK, HALF = .78, 8.
    p = Part()
    touw_(p, r, col)
    LOS = True
    for OP, maak in ((-3.85, links), (3.85, rechts)):
        p.put(maak(), [(OP, 0, 0)])
    ZAK, HALF, OP, LOS = .42, 4., 0., False
    return p


def lijst():
    return [("Lijn" + n, (lambda n=n, f=f: [("Lijn" + n, f())])) for n, f in (
        ("Was1", was1), ("Was2", was2), ("Was3", was3), ("Kaal", kaal), ("Vlag1", vlag1), ("Vlag2", vlag2), ("Lamp1", lamp1), ("Lamp2", lamp2), ("Broek", broekjas),
        ("LangWas1", lambda: lang(was1, was2)), ("LangWas2", lambda: lang(was2, was3)), ("LangWas3", lambda: lang(was3, was1)), ("LangKaal", lambda: lang(kaal, kaal)),
        ("LangVlag1", lambda: lang(vlag1, vlag1, .012, "#ffffff")), ("LangVlag2", lambda: lang(vlag2, vlag2, .012, "#ffffff")),
        ("LangLamp1", lambda: lang(lamp1, lamp1, .012, "#3a3430")), ("LangLamp2", lambda: lang(lamp2, lamp2, .014, "#2a3036")),
        ("Hemd", lambda: los(lambda p: hemd(p, -.36, 1.15, "#e8452e", nr="7"), .85)), ("Sok", lambda: los(lambda p: sok(p, 0, 1.4, ("#ffb52e", "#3f8fd8")), .66)),
        ("Doek", lambda: los(lambda p: lap(p, -.55, .55, .95, strepen("#7fc0ea", "#ffffff", 8, True), nu=10, nv=9), .88)))]
