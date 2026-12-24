"""Bridges of the railway that are not made of stone: the slender white viaduct on which the line crosses the towns. Axes of a piece: +x along the rails,
+y to the right, z 0 the top of the rails (the crown: z 0 the underside of the girder; the foot: z 0 the pavement). IslandRailway.inl lays them."""
from werk import *
from panorama import leafs, bloem
from stoom import star

SNOW, BLU, WARM, TEAK = "#f4f1ea", "#1f6fb8", "#ffe2a8", "#b5723c"
L = 8.0
UNDER = -2.28                                                  # the underside of the girder


def deck(p):
    top = [(-3.62, .28), (-3.40, .28), (-3.40, -.22), (-2.1, -.22), (-2.1, -.40), (2.1, -.40), (2.1, -.22), (3.40, -.22), (3.40, .28), (3.62, .28)]
    low = [(-3.62, -.58), (-3.1, -.72), (-2.35, -1.02), (-1.72, -1.46), (-1.32, -1.96), (-1.02, -2.21), (-.80, UNDER), (.80, UNDER), (1.02, -2.21), (1.32, -1.96), (1.72, -1.46), (2.35, -1.02), (3.1, -.72), (3.62, -.58)]
    beam(p, 0, L, top + low[::-1], "beton", SNOW, 34)
    for s in (-1, 1):
        q = [(s * 3.625, .06), (s * 3.655, .08), (s * 3.655, .20), (s * 3.625, .22)]
        beam(p, 0, L, q if s < 0 else q[::-1], "lak", BLU)       # a blue line along the whole town
        q = [(s * 3.56, -.60), (s * 3.56, -.655), (s * 3.44, -.69), (s * 3.44, -.635)]
        beam(p, 0, L, q if s < 0 else q[::-1], "schijn", WARM)   # and by night a line of light under its edge
        for i in range(6):                                       # white posts that lean a little, thin cables, a wooden rail
            x = (i + .5) * L / 6
            p.sweep([(x, s * 3.53, .26), (x, s * 3.57, .60), (x, s * 3.52, .95)], [(-.012, -.045), (.012, -.045), (.012, .045), (-.012, .045)], "lak", "#ffffff", True, up=(1, 0, 0))
        for h in (.42, .56, .70, .83):
            p.cyl((0, s * 3.555, h), (L, s * 3.555, h), .0075, "chroom", WHITE, 5)
        p.sweep([(0, s * 3.52, .965), (L, s * 3.52, .965)], [(-.055, -.025), (.055, -.025), (.055, .025), (-.055, .025)], "plankhout", TEAK, True, up=(0, 0, 1))
        for x in np.arange(.5, L, 1.0):                          # the walkway: slabs with a joint
            p.box(x - .485, x + .485, min(s * 2.14, s * 3.38), max(s * 2.14, s * 3.38), -.235, -.205, "tegel", "#d9d2c2", 0)
    p.box(-.02, .02, -.80, .80, UNDER - .010, UNDER + .05, "ijzer", "#8d8f8c", 0)      # the joint between two pieces, from below


def crown(p):
    """A cup that opens towards the girder: two arms and a blue tie between them; 3.4 m high, z 0 at the underside of the girder."""
    sec = lambda a, b, r: rrect(-a, a, -b, b, r, 5)
    for s in (-1, 1):
        path = [(0, s * .16, -3.45), (0, s * .20, -2.7), (0, s * .42, -1.9), (0, s * .86, -1.05), (0, s * 1.22, -.42), (0, s * 1.36, -.02)]
        p.sweep(path, sec(.46, .52, .20), "beton", SNOW, True, up=(1, 0, 0), hard=60, scale=[1.12, 1.08, .98, .88, .82, .80])
        p.box(-.36, .36, s * 1.36 - .42, s * 1.36 + .42, -.05, .10 + (.0), "ijzer", "#50565c", .015)                 # what the girder lies on
        turned(p, [(.02, 0), (.09, 0), (.11, .03), (.09, .06), (.02, .06)], (0, s * 1.70, -.62), "y", "schijn", WARM, 14, s=s)
    p.cyl((0, -.95, -.86), (0, .95, -.86), .085, "lak", BLU, 14)


def shaft(p):
    p.prism(rrect(-.52, .52, -.70, .70, .26, 7), -1.0, 0., "beton", SNOW)


def yoke(p):
    """The beam of a frame over a road: 1 m of it across the line (the game makes it as long as it needs), z 0 the underside of the girder."""
    q = Part()
    beam(q, -.5, .5, [(-.92, .0), (-.86, -1.12), (-.56, -1.60), (.56, -1.60), (.86, -1.12), (.92, .0)][::-1], "beton", SNOW, 30)
    for s in (-1, 1):
        o = [(s * .905, -.30), (s * .925, -.30), (s * .915, -.46), (s * .895, -.46)]
        beam(q, -.5, .5, o if s < 0 else o[::-1], "lak", BLU)
        o = [(s * .60, -1.585), (s * .72, -1.40), (s * .735, -1.42), (s * .615, -1.605)]
        beam(q, -.5, .5, o if s < 0 else o[::-1], "schijn", WARM)
    p.put(q, yaw=PI / 2)


def foot(p):
    """A round bench about the pillar with flowers in the middle: under the line is a place to sit."""
    rng = np.random.default_rng(21)
    turned(p, [(1.06, 0), (1.52, 0), (1.52, .10), (1.42, .12), (1.42, .36), (1.06, .36)], (0, 0, 0), "z", "beton", "#d9d2c2", 40)
    n = 36
    for k in range(n):                                           # the seat: planks like the rays of a sun
        a = 2 * PI * (k + .5) / n; c, s = math.cos(a), math.sin(a)
        q = Part().prism([(1.10, -.082), (1.62, -.128), (1.62, .128), (1.10, .082)], .37, .425, "plankhout", ("#c08048", "#b5723c", "#a9683a")[k % 3])
        p.put(q, yaw=a)
    turned(p, [(1.05, .34), (1.05, .52), (1.12, .54), (1.12, .60), (.99, .60), (.97, .50), (.60, .50)], (0, 0, 0), "z", "beton", SNOW, 40)
    for _ in range(430):
        a, d = rng.uniform(0, 2 * PI), rng.uniform(.74, 1.04)
        z = .52 + rng.uniform(0, .34) * (1.0 - abs(d - .88) * 2.0)
        leafs(p, np.array([d * math.cos(a), d * math.sin(a), z]), unit(np.array([math.cos(a) * .5, math.sin(a) * .5, 1.0]) + rng.normal(size=3) * .35), rng.uniform(.11, .19), ("#3f9a3c", "#5fb24a", "#2f7d34")[rng.integers(3)], rng)
        if rng.random() < .2:
            bloem(p, np.array([(d + .02) * math.cos(a), (d + .02) * math.sin(a), z + .09]), ("#ff5d8f", "#ffd23f", "#ffffff", "#ff7a3a")[rng.integers(4)], .045)


SPAN, HIGH, RIB = 96.0, 17.0, 4.05                              # one bow: its length, how high it stands over the rails, where its ribs stand beside them


def bow(x):
    """The height of a rib over the rails, and the way it runs (a unit normal in x, z)."""
    t = np.asarray(x, float) / SPAN
    z, d = -.55 + HIGH * 4 * t * (1 - t), HIGH * 4 * (1 - 2 * t) / SPAN
    k = np.sqrt(1 + d * d)
    return z, -d / k, 1 / k


def strip(p, x0, y0, y1, h0, h1, mat, col, n=6):
    """A face that follows the rib over 8 m: across it from (y0, h0) to (y1, h1), h measured square to the rib. A hand longer at both ends: in a curve the sky came through the joints."""
    X = np.linspace(x0 - .10, x0 + 8.10, n + 1); z, a, b = bow(X)
    P = np.array([[(x - x0 + a_ * h, y, z_ + b_ * h) for (y, h) in ((y0, h0), (y1, h1))] for x, z_, a_, b_ in zip(X, z, a, b)])
    p.sheet(P, mat, col, None, True, flip=True)


def bows(parts, name, main, light, rail_):
    """Bridges with bows over the train: six pieces of 8 m make half a bow, turned round they make the other half."""
    for k in range(6):
        p = parts["%s%d" % (name, k)]; x0 = k * 8.0
        beam(p, 0, 8, [(-2.1, -.62), (2.1, -.62), (2.1, -.40), (-2.1, -.40)], "beton", "#c9c4b8")
        for s in (-1, 1):
            y = s * RIB
            # the tie: the long girder beside the deck, with a light band; the walkway of grating, the railing
            p.box(0, 8, y - .30, y + .30, -1.55, -.05, "brugstaal", main, 0)
            p.box(0, 8, min(y + s * .30, y + s * .335), max(y + s * .30, y + s * .335), -.36, -.14, "brugstaal", light, 0)
            for z in (-1.55, -.05):
                p.box(0, 8, y - .38, y + .38, z - .035, z + .035, "brugstaal", main, 0)
            p.box(0, 8, min(s * 2.1, s * 3.72), max(s * 2.1, s * 3.72), -.29, -.22, "ijzer", "#8f959b", 0)
            for x in np.arange(.1, 8, .25):
                p.box(x - .02, x + .02, min(s * 2.12, s * 3.70), max(s * 2.12, s * 3.70), -.225, -.198, "ijzer", "#a3a9ae", 0)
            for x in np.arange(1.0, 8, 2.0):
                p.box(x - .045, x + .045, s * 3.42 - .045, s * 3.42 + .045, -.25, 1.0, "brugstaal", rail_, .008)
            p.pipe([(0, s * 3.42, 1.0), (8, s * 3.42, 1.0)], .040, "brugstaal", rail_, 9)
            for z in (.10, .40, .70):
                p.pipe([(0, s * 3.42, z), (8, s * 3.42, z)], .017, "brugstaal", rail_, 6)
            # the rib: a box of steel with edges that stand out, and a line of light along its outside
            w, h = .34, .50
            strip(p, x0, y + w, y - w, h, h, "brugstaal", main); strip(p, x0, y - w, y + w, -h, -h, "brugstaal", main)
            strip(p, x0, y - w, y - w, h, -h, "brugstaal", main); strip(p, x0, y + w, y + w, -h, h, "brugstaal", main)
            for h_ in (h, -h):                                    # flanges
                strip(p, x0, y + w + .08, y - w - .08, h_ + .05, h_ + .05, "brugstaal", light); strip(p, x0, y - w - .08, y + w + .08, h_ - .05, h_ - .05, "brugstaal", light)
                strip(p, x0, y - w - .08, y - w - .08, h_ + .05, h_ - .05, "brugstaal", light); strip(p, x0, y + w + .08, y + w + .08, h_ - .05, h_ + .05, "brugstaal", light)
            o = y + s * (w + .012)
            strip(p, x0, o, o, *((-.045, .045) if s > 0 else (.045, -.045)), "schijn", WARM)
            # the hanger, with its shoes
            z, a, b = bow(x0 + 4)
            if z > 1.4:
                p.cyl((4, y, -.05), (4, y, z - h), .055, "brugstaal", light, 10)
                turned(p, [(.16, 0), (.16, .10), (.09, .34), (.06, .40)], (4, y, -.02), "z", "brugstaal", main, 14)
                turned(p, [(.16, 0), (.16, .10), (.09, .34), (.06, .40)], (4, y, z - h - .02), "z", "brugstaal", main, 14, s=-1)
        for x in (0.0, 4.0):                                        # cross girders under the deck
            p.box(x, x + .22, -RIB, RIB, -1.45, -.62, "brugstaal", main, 0); p.box(x - .0, x + .30, -RIB, RIB, -1.50, -1.42, "brugstaal", main, 0)
        z = [float(bow(x0 + d)[0]) for d in (0, 4, 8)]
        if z[1] > 8.4:                                               # high enough for the train and its wire: beams from rib to rib, crosses between them
            p.sweep([(4, -RIB, z[1]), (4, RIB, z[1])], [(-.17, -.30), (.17, -.30), (.17, .30), (-.17, .30)], "brugstaal", main, True, up=(0, 0, 1))
            for e in (-1, 1):
                p.cyl((0, -e * RIB, z[0]), (8, e * RIB, z[2]), .10, "brugstaal", main, 10)
        if z[1] > 8.4 and z[0] < 8.6:                              # the gate he rides in through: a round shield with a gold star
            q = Part(); turned(q, [(1.02, -.10), (1.14, -.08), (1.14, .08), (1.02, .10), (1.0, .06), (.02, .06)], (0, 0, 0), "x", "brugstaal", light, 40, s=-1)
            turned(q, [(1.0, -.06), (.02, -.06)], (0, 0, 0), "x", "lak", "#1d3f86", 40, s=-1)
            for f_ in (1, -1):
                q.plate([(a_, b_) for a_, b_ in star(.82, .46)], (), .13 if f_ > 0 else .13, .06, "messing", WHITE) if False else None
            plaat(q, star(.84, .46), (), 0, -1, .05, "messing", WHITE, None, -.115); plaat(q, star(.84, .46), (), 0, 1, .05, "messing", WHITE, None, .115)
            plaat(q, [(1.0 * math.cos(a_), 1.0 * math.sin(a_)) for a_ in np.linspace(0, 2 * PI, 40, endpoint=False)], (), 0, -1, .02, "lak", "#1d3f86", None, -.065)
            p.put(q, [(4 - .30, 0, z[1])])


def high(parts):
    """24 m of a high viaduct of warm stone: one wide arch between slender piers, a row of little arches over it, parapets with openings."""
    p = parts["HoogBoog"]; L, D, r = 24.0, DECK, 9.7
    zc = -2.3 - r
    A, B, C_ = "#efe2c8", "#f8efdc", "#dcc9a4"
    t = np.linspace(0, PI, 41)
    o = [(0, zc), (0, -.45), (L, -.45), (L, zc)] + [(L / 2 + r * math.cos(a), zc + r * math.sin(a)) for a in t]
    eyes = []                                                       # small openings in the shoulders, so that the light falls through
    for x, w, top in ((1.9, .95, -1.6), (4.35, .70, -1.6), (L - 1.9, .95, -1.6), (L - 4.35, .70, -1.6)):
        low = zc + math.sqrt(max(0, (r + 1.0) ** 2 - (L / 2 - x + (w / 2 if x < L / 2 else -w / 2)) ** 2)) + .2 if abs(L / 2 - x) < r + .9 else -7.2
        if top - w / 2 - low > .8:
            eyes.append([(x - w / 2, low), (x + w / 2, low)] + [(x + w / 2 * math.cos(a), top - w / 2 + w / 2 * math.sin(a)) for a in np.linspace(0, PI, 9)])
    q = Part().plate(np.array(o), [np.array(e) for e in eyes], D - .10, 2 * (D - .10), "blok", A); p.put(q, R=side(1))
    for s in (-1, 1):
        N_ = 29
        for k in range(N_):
            a0, a1 = PI * k / N_ + .007, PI * (k + 1) / N_ - .007
            key = k == N_ // 2; ro = r + (1.15 if key else .80)
            seg = [(L / 2 + rr * math.cos(a), zc + rr * math.sin(a)) for rr, aa in ((r - .03, (a0, a1)), (ro, (a1, a0))) for a in aa]
            plaat(p, seg, (), D - .10 + (.20 if key else .10), s, .35, "blok", B if (k % 2 or key) else C_)
        y0, y1 = sorted((s * (D - .12), s * (D + .22)))
        p.box(0, L, y0, y1, -.70, -.44, "blok", B, .02)
        for x in np.arange(.5, L, 1.0):                             # little stones that carry the edge
            p.box(x - .16, x + .16, *sorted((s * (D - .11), s * (D + .14))), -.98, -.70, "blok", C_, 0)
        hs = [rrect(x - .50, x + .50, -.04, .62, .31, 6) for x in np.arange(1.9, L - 1.4, 1.347)]
        plaat(p, rect(0, L, -.44, .88), hs, D + .10, s, .28, "blok", A)
        p.box(0, L, *sorted((s * (D - .24), s * (D + .17))), .86, 1.02, "blok", B, .03)
        for x in (0, L):                                          # half a pillar on every pier, with a ball on it
            a, b = (0, .55) if x == 0 else (L - .55, L)
            p.box(a, b, *sorted((s * (D - .28), s * (D + .30))), -.44, 1.20, "blok", B, 0)
            a, b = (0, 1.05) if x == 0 else (L - 1.05, L)
            p.box(a, b, *sorted((s * (D - .11), s * (D + .20))), zc, -.70, "blok", A, 0)
    for x, a0, a1 in ((0, 0, PI), (0, 0, PI)):
        pass
    for s in (-1, 1):
        p.ball((.0, s * (D + .01), 1.42), .27, "blok", B, 16, 10)
    p.box(0, L, -(D - .10), D - .10, -.52, -.40, "blok", "#cfc4ac", 0)
    q = parts["HoogPijler"]                                       # 12 m of a pier; the next one down is 1.075 times as thick and 1.045 times as broad
    hx, hy = 2.30, D + .10
    fx, fy = 1.075, 1.045
    c = [(-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)]
    for i in range(4):
        (ax, ay), (bx, by) = c[i], c[(i + 1) % 4]
        P = np.array([[(ax, ay, 0), (bx, by, 0)], [(ax * fx, ay * fy, -12), (bx * fx, by * fy, -12)]])
        q.sheet(P, "blok", A, None, False, flip=False)
    for s in (-1, 1):                                             # a rib of stone on both narrow sides, tapering with it
        z = np.array([0, -12.0]); X = np.array([.80, .80 * fx]); Y = np.array([hy + .55, (hy + .55) * fy]); Y0 = np.array([hy - .1, (hy - .1) * fy])
        q.sheet(np.array([[(-X[i], s * Y[i], z[i]), (X[i], s * Y[i], z[i])] for i in (0, 1)]), "blok", B, None, False, flip=s > 0)
        for e in (-1, 1):
            q.sheet(np.array([[(e * X[i], s * Y0[i], z[i]), (e * X[i], s * Y[i], z[i])] for i in (0, 1)]), "blok", B, None, False, flip=s * e < 0)
    q.box(-hx - .16, hx + .16, -hy - .70, hy + .70, -.42, 0, "blok", B, .04)          # a band of stone round it
    k = parts["HoogVoet"]
    k.box(-hx - .8, hx + .8, -hy - 1.2, hy + 1.2, -3.0, 0, "blok", C_, .12); k.box(-hx - .45, hx + .45, -hy - .9, hy + .9, 0, .55, "blok", B, .10)


STEP, STOREY = 6.0, 5.0


def trestle(parts):
    """A bridge of timber, as they were built where gold was found: a deck of 6 m, and frames under it, storey by storey, wider and wider."""
    W1, W2, W3, NUT = "#b0753f", "#9a6233", "#c48a50", "#3a3532"
    rng = np.random.default_rng(6)
    tone = lambda: (W1, W2, W3)[rng.integers(3)]
    p = parts["Hout"]; L = STEP
    for y in (-1.05, -.62, .62, 1.05):
        p.box(0, L, y - .17, y + .17, -1.08, -.55, "plankhout", tone(), .012)
    for x in np.arange(.25, L, .5):                                # beams across, now and then a longer one that carries the walkway
        w = 3.75
        p.box(x - .13, x + .13, -w, w, -.55, -.33, "plankhout", tone(), .012)
    for s in (-1, 1):
        for k in range(5):
            y = s * (2.05 + k * .335)
            p.box(.01, L - .01, y - .155, y + .155, -.33, -.27 + rng.uniform(-.004, .004), "plankhout", tone(), .008)
        for x in (1.0, 3.0, 5.0):
            p.box(x - .07, x + .07, s * 3.42 - .07, s * 3.42 + .07, -.62, 1.06, "plankhout", tone(), .012)
            p.sweep([(x, s * 3.72, -.44), (x, s * 3.46, .35)], [(-.045, -.04), (.045, -.04), (.045, .04), (-.045, .04)], "plankhout", W2, True, up=(1, 0, 0))
            p.ball((x, s * 3.355, .82), .022, "ijzer", NUT, 7, 5); p.ball((x, s * 3.355, .42), .022, "ijzer", NUT, 7, 5)
        p.box(0, L, s * 3.42 - .10, s * 3.42 + .10, 1.06, 1.13, "plankhout", W3, .012)
        for z in (.42, .82):
            p.box(0, L, *sorted((s * 3.31, s * 3.355)), z - .075, z + .075, "plankhout", tone(), .008)
        for x in np.arange(.5, L, 1.0):
            pass
    foot = lambda k: (1.02 + .28 * k, 2.25 + .95 * k)               # where the legs stand at the top of storey k
    for k in range(7):
        q = parts["Schraag%d" % k]
        (a0, b0), (a1, b1) = foot(k), foot(k + 1)
        for s in (-1, 1):                                          # x 0 is the frame, z 0 its upper cap
            for u0, u1 in ((a0, a1), (b0, b1)):
                q.sweep([(0, s * u0, -.32), (0, s * u1, -STOREY)], [(-.17, -.17), (.17, -.17), (.17, .17), (-.17, .17)], "plankhout", tone(), True, up=(1, 0, 0))
            q.box(0, L, s * b0 - .10, s * b0 + .10, -.62, -.36, "plankhout", tone(), .012)                              # along the bridge, from frame to frame
            for e in (0, 1):                                       # and a cross beside it
                za, zb = (-.55, -STOREY + .1) if e else (-STOREY + .1, -.55)
                ya, yb = (b0, b1) if e else (b1, b0)
                o = s * (.12 + .10 * e)
                q.sweep([(0, s * ya + o, za), (L, s * yb + o, zb)], [(-.13, -.035), (.13, -.035), (.13, .035), (-.13, .035)], "plankhout", tone(), True, up=(0, 1, 0))
        q.box(-.19, .19, -b0 - .55, b0 + .55, -.32, 0, "plankhout", tone(), .015)
        for e in (-1, 1):
            q.sweep([(e * .21, -e * (b0 + .1), -.35), (e * .21, e * b1, -STOREY + .1)], [(-.13, -.035), (.13, -.035), (.13, .035), (-.13, .035)], "plankhout", tone(), True, up=(1, 0, 0))
        for u in (-b0, -a0, a0, b0):
            for e in (-1, 1):
                q.ball((e * .19, u, -.16), .035, "ijzer", NUT, 7, 5)
    q = parts["HoutTon"]                                           # a stand beside the line with a red water barrel, bucket and lantern, as they stood on such bridges
    q.box(-1.0, 1.0, 3.50, 5.1, -.36, -.27, "plankhout", W1, .01)
    for x in (-.8, .8):
        q.sweep([(x, 4.9, -.36), (x, 3.3, -1.5)], [(-.08, -.08), (.08, -.08), (.08, .08), (-.08, .08)], "plankhout", W2, True, up=(1, 0, 0))
    for a, b in (((-.95, 3.5), (-.95, 5.05)), ((-.95, 5.05), (.95, 5.05)), ((.95, 5.05), (.95, 3.5))):
        q.cyl((*a, .72), (*b, .72), .045, "plankhout", W3, 8); q.cyl((*b, -.3), (*b, .78), .05, "plankhout", W2, 8)
    turned(q, [(.34, 0), (.42, .30), (.44, .50), (.42, .70), (.34, 1.0), (.30, 1.0), (.30, .92), (.01, .92)], (-.35, 4.4, -.27), "z", "lak", "#d8332a", 26)
    for z, r in ((.12, .385), (.36, .432), (.66, .43), (.90, .375)):
        turned(q, [(r - .01, 0), (r + .012, .005), (r + .012, .055), (r - .01, .06)], (-.35, 4.4, -.27 + z), "z", "ijzer", "#33383d", 26)
    turned(q, [(.12, 0), (.16, .28), (.145, .28), (.11, .02), (.01, .02)], (.45, 4.55, -.27), "z", "ijzer", "#9aa2a8", 18)


def truss(parts):
    """Where a road runs under the bridge of timber and no frame can stand: big trusses beside the deck, bays of 6 m. 0 the end, 1 between; the slanting beams fall towards the middle."""
    W1, W2, W3, NUT = "#b0753f", "#9a6233", "#c48a50", "#3a3532"
    rng = np.random.default_rng(9); tone = lambda: (W1, W2, W3)[rng.integers(3)]
    L, Y, TOP, LOW = STEP, 4.14, 3.9, -.92
    for k in range(2):
        p = parts["HoutVak%d" % k]
        for s in (-1, 1):
            y = s * Y
            for o in (-.17, .17):                                  # the lower beam, two and two, with blocks between them
                p.box(0, L, y + o - .11, y + o + .11, LOW - .24, LOW + .24, "plankhout", tone(), .012)
            if k:
                for o in (-.17, .17):
                    p.box(0, L, y + o - .11, y + o + .11, TOP - .22, TOP + .22, "plankhout", tone(), .012)
                p.box(0, L, y - .36, y + .36, TOP + .22, TOP + .29, "plankhout", W2, .01)                          # a plank on it against the rain
                bays = ((0, 3), (3, 6))
            else:
                p.sweep([(.12, y, LOW + .1), (3.05, y, TOP + .02)], [(-.27, -.19), (.27, -.19), (.27, .19), (-.27, .19)], "plankhout", W1, True, up=(0, 1, 0))
                for o in (-.17, .17):
                    p.box(2.9, L, y + o - .11, y + o + .11, TOP - .22, TOP + .22, "plankhout", tone(), .012)
                p.box(2.75, L, y - .36, y + .36, TOP + .22, TOP + .29, "plankhout", W2, .01)
                bays = ((3, 6),)
                p.box(-.30, .42, y - .40, y + .40, LOW - .34, LOW - .22, "ijzer", NUT, .02)                          # its shoe on the frame
            for a, b in bays:
                p.sweep([(a + .10, y, TOP - .25), (b - .10, y, LOW + .28)], [(-.15, -.105), (.15, -.105), (.15, .105), (-.15, .105)], "plankhout", tone(), True, up=(0, 1, 0))
            for x in ((0, 3) if k else (3,)):                      # iron rods from beam to beam, with plates and nuts
                for o in (-.045, .045):
                    p.cyl((x + o * 3, y, LOW - .32), (x + o * 3, y, TOP + .38), .032, "ijzer", NUT, 8)
                for z in (LOW - .28, TOP + .31):
                    p.box(x - .24, x + .24, y - .22, y + .22, z - .025, z + .025, "ijzer", "#4b4541", .006)
        for x in (0, 1.5, 3, 4.5):                                 # beams across under the deck
            p.box(x - .14 if x else 0, x + .14, -Y - .45, Y + .45, LOW - .60, LOW - .24, "plankhout", tone(), .012)
        for e in (-1, 1):                                          # and a cross between them against the wind
            p.cyl((0, -e * Y, LOW - .30), (L, e * Y, LOW - .30), .035, "ijzer", NUT, 8)


def make(parts, seats):
    truss(parts); deck(parts["StadDek"]); crown(parts["StadKelk"]); shaft(parts["StadSchacht"]); foot(parts["StadVoet"]); yoke(parts["StadJuk"])
    bows(parts, "BoogGeel", "#f2b52c", "#fff3d6", "#ffffff"); bows(parts, "BoogRood", "#d8372c", "#fbe9d8", "#ffffff")
    high(parts); trestle(parts)


LOOSE = ("StadVoet",)


def views(parts, out):
    it, gr = [], -10.5
    for i in range(-5, 6):
        it.append((parts["StadDek"], (i * L, 0, 0)))
    for x in (-24, 0, 24):
        it.append((parts["StadKelk"], (x, 0, UNDER))); it.append((parts["StadVoet"], (x, 0, gr)))
        q = Part(); q.put(parts["StadSchacht"].pack(), R=np.diag([1., 1., UNDER - 3.3 - gr])); it.append((q, (x, 0, UNDER - 3.3)))
    look_at(scene(it), {"stad_a": ((-22, 26, gr + 1.7), (6, 0, -2.5), 62), "stad_b": ((-6, 5.0, gr + 1.6), (3, 0, gr + 5.5), 70), "stad_c": ((-14, 14, 7), (4, 0, -1), 50)}, out, ground=gr)
    it = [(parts["StadDek"], (i * L, 0, 0)) for i in range(-3, 3)]
    q = Part(); q.put(parts["StadJuk"].pack(), at=((0, 2., UNDER),), R=np.diag([1., 15.9, 1.])); it.append((q, (0, 0, 0)))
    for y in (-5, 9):
        q = Part(); q.put(parts["StadSchacht"].pack(), R=np.diag([1., 1., UNDER - 1.5 - gr])); it.append((q, (0, y, UNDER - 1.5)))
    look_at(scene(it), {"juk_a": ((-18, 14, gr + 1.7), (2, 1, -4.5), 62)}, out, ground=gr)
    it = []
    for n, name in enumerate(("BoogGeel", "BoogRood")):
        for k in range(6):
            it.append((parts["%s%d" % (name, k)], (n * SPAN + k * 8., 0, 0))); it.append((parts["%s%d" % (name, k)], (n * SPAN + SPAN - k * 8., 0, 0), PI))
    look_at(scene(it), {"boog_a": ((-40, 60, 5), (75, 0, 3), 60), "boog_b": ((-18, .3, 3.4), (40, 0, 4.5), 85), "boog_c": ((10, 16, 7), (30, 0, 5), 70)}, out, ground=-9)
    it = []
    for i in range(3):
        it.append((parts["HoogBoog"], (i * 24., 0, 0)))
    for i in range(4):
        for k in range(3):
            q = Part(); q.put(parts["HoogPijler"].pack(), R=np.diag([1.075 ** k, 1.045 ** k, 1.])); it.append((q, (i * 24., 0, -12 - 12 * k)))
        q = Part(); q.put(parts["HoogVoet"].pack(), R=np.diag([1.075 ** 3, 1.045 ** 3, 1.])); it.append((q, (i * 24., 0, -48.)))
    look_at(scene(it), {"hoog_a": ((-30, 62, -34), (34, 0, -20), 68), "hoog_b": ((4, 14, 5), (22, 0, -4), 70)}, out, ground=-48)
    it = []
    for i in range(12):
        it.append((parts["Hout"], (i * 6., 0, 0)))
        for k in range(4):
            it.append((parts["Schraag%d" % k], (i * 6., 0, -1.08 - 5 * k)))
    it.append((parts["HoutTon"], (27., 0, 0)))
    look_at(scene(it), {"hout_a": ((-14, 34, -14), (32, 0, -9), 66), "hout_b": ((12, 13, 5), (28, 0, -2), 70)}, out, ground=-20.5)
    it = []
    for i in range(-3, 11):
        it.append((parts["Hout"], (i * 6., 0, 0)))
        if i <= 0 or i >= 8:
            for k in range(4):
                it.append((parts["Schraag%d" % k], (i * 6., 0, -1.08 - 5 * k), PI if i in (0, 10) else 0.))
    for i in range(8):
        it.append((parts["HoutVak%d" % (0 < i < 7)], (i * 6. if i < 4 else i * 6. + 6., 0, 0), 0. if i < 4 else PI))
    look_at(scene(it), {"vak_a": ((-6, 34, -13), (26, 0, -3), 66), "vak_b": ((-9, .5, 2.6), (20, 0, 1.6), 78), "vak_c": ((14, 13, 4), (26, 0, 0), 66)}, out, ground=-20.5)
