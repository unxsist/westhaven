"""School, police, fire station, museum, market hall, church and hospital."""
from bouw import *
from publiek import balustrade, vlag_schuin, lantaarnpaal, beeldje


def school():
    """De Regenboog: a school with a roof like a row of coloured pencils, paintings behind the glass and a bell above the door."""
    w, d = 30.9, 15.4
    g = Gebouw("School", w, d, 71)
    p, rng = g.p, g.rng
    mat, col, tr = "baksteen", BRICKS["oranje"], "#fff1d6"
    H = 4.2
    o = blokvorm(w, d)
    regen = ("#e8362f", "#f39a1f", "#ffd23f", "#35a84a", "#2f8fd0", "#8a5bd0")

    def klas(q, b, h, r):
        k0 = int(r.integers(0, 6))
        slab(q, b, h, mat, col, [gat(-b / 2 + .4, b / 2 - .4, .9, 3.3)])
        raam(q, -b / 2 + .4, b / 2 - .4, .9, 3.3, frame=regen[k0], soort="kruis", sill=tr, lintel=None, rng=None, w=.10)
        # what the class made: drawings, paper chains, flowers
        x = -b / 2 + .6
        while x < b / 2 - .9:
            c = regen[r.integers(0, 6)]
            q.box(x, x + .42, -.215, -.205, 1.2 + r.uniform(0, .3), 1.75 + r.uniform(0, .3), "paint", WHITE, 0)
            zz = 1.5 + r.uniform(0, .25)
            k = r.integers(0, 3)
            if k == 0:
                ell(q, (x + .21, -.20, zz), (.13, .01, .13), c, "paint", 12, 5)
            elif k == 1:
                q.box(x + .10, x + .32, -.205, -.195, zz - .12, zz + .06, "paint", c, 0)
                q.add("paint", np.array([(x + .06, -.196, zz + .06), (x + .36, -.196, zz + .06), (x + .21, -.196, zz + .2)]), np.array([(0, 2, 1)]), None, None, rgb(regen[(k0 + 2) % 6]))
            else:
                for t in np.arange(6) * PI / 3:
                    ell(q, (x + .21 + .09 * math.cos(t), -.20, zz + .09 * math.sin(t)), (.055, .01, .055), c, "paint", 8, 4)
            x += r.uniform(.55, .95)
        q.box(-b / 2, b / 2, -.1, .06, h - .32, h - .10, "stone", tr, .02)

    def ingang(q, b, h, r):
        slab(q, b, h, mat, col, [gat(-1.7, 1.7, .32, 2.8, 1.1)])
        voordeur(q, 0, 3.4, .32, 2.8, "#2f8fd0", hoog=1.1)
        treden(q, -2.4, 2.4, 2, .16, .36, 0, "#d9d0bf", True)
        for k, c in enumerate(regen):                      # a rainbow round the door
            u = 1.85 + .19 * k
            lijn(q, boog(-u, u, 2.8, 1.25 + .19 * k, 20), .19, .16 + .02 * (6 - k), .06 + .02 * (6 - k), "gloss", c)
            for s in (-1, 1):
                q.box(s * (u - .095), s * (u + .095), -.1, .06 + .02 * (6 - k), .0, 2.8, "gloss", c, 0)
    g.ring(o, 0, H, [[klas] * 3 + [(ingang, 6.6)] + [klas] * 3, [klas] * 3, [klas] * 6, [klas] * 3], soorten=4)
    plint(p, o, .55, "#a39c90", .08)
    g.ring(o, H, H - .3, [[klas] * 3 + [(None, 6.6)] + [klas] * 3, [klas] * 3, [klas] * 6, [klas] * 3], soorten=4)
    g.wand((-3.3, 0), (3.3, 0), H, H - .3, [raamvak(mat, col, 1.2, 1.1, 2.9, n=3, tussen=.4, soort="kruis", hoog=.4, sill=tr, lintel=tr, frame="#2f8fd0")])
    z = H * 2 - .3
    # six gables like a row of coloured pencil points, the bell tower in the middle
    r0 = [(-w / 2 + (w / 2 - 3.3) / 3 * k, -w / 2 + (w / 2 - 3.3) / 3 * (k + 1)) for k in range(3)]
    r1 = [(-b, -a) for a, b in r0[::-1]]
    for k, (a, b) in enumerate(r0 + r1):
        m, hh = (a + b) / 2, 2.9
        for yy, dik in ((0, .35), (-d + .35, .35)):
            upright(p, np.array([(a, z), (b, z), (m, z + hh)]), [circle(m, z + 1.05, .55, 20)] if yy == 0 else (), yy, dik, mat, col)
        raam_rond(p, m, z + 1.05, .55, -.18, regen[k], rng)
        mid = np.array([m, -d / 2, z])
        for s, x in ((-1, a), (1, b)):
            vlak(p, [(x, .22, z + .02), (m, .22, z + hh + .10), (m, -d - .15, z + hh + .10), (x, -d - .15, z + .02)], mid, "leisteen", WHITE)
            lijn(p, [(x, z), (m, z + hh + .06)], .26, .42, .24, "gloss", regen[k])
        p.cyl((m, .2, z + hh + .1), (m, -d - .1, z + hh + .1), .10, "gloss", regen[k], 8)
    # the bell tower
    T = 2.6
    p.box(-T, T, -2 * T, -.02, z, z + 4.4, mat, col, .03)
    strook(p, rechthoek(-T, T, -.02, -2 * T), [(0, 0), (.14, .02), (.16, .24), (0, .3)], "stone", tr, z=z + 4.2)
    klokplaat(p, 0, z + 2.5, 1.25, .0)
    for x, y in ((-T + .3, -.32), (T - .3, -.32), (-T + .3, -2 * T + .3), (T - .3, -2 * T + .3)):
        p.box(x - .22, x + .22, y - .22, y + .22, z + 4.4, z + 6.7, "paint", WHITE, .03)
    schilddak(p, rechthoek(-T, T, -.02, -2 * T), z + 6.7, 3.4, .35, "leisteen", WHITE, 0.)
    p.lathe([(.62, 0), (.56, .16), (.38, .56), (.30, .84), (.12, .94), (0, .95)], "gloss", GOLD, 20, (0, -T, z + 5.2), 70)
    p.ball((0, -T, z + 5.18), .13, "gloss", "#6b4a16", 10, 6)
    p.cyl((0, -T, z + 6.1), (0, -T, z + 6.75), .04, "steel", "#8c969c", 6)
    p.cyl((0, -T, z + 10.0), (0, -T, z + 11.8), .04, "gloss", GOLD, 7)
    q = Part()                                             # a golden pencil as weather vane
    q.cyl((-.8, 0, 0), (.6, 0, 0), .10, "gloss", "#ffd23f", 6)
    q.cyl((.6, 0, 0), (.95, 0, 0), .10, "paint", "#eac79a", 6, .01)
    q.cyl((-.98, 0, 0), (-.8, 0, 0), .10, "gloss", "#ff9fb0", 8)
    p.put(q, [(0, -T, z + 11.5)], .3, 1.2)
    p.box(-3.3, 3.3, -d, -.02, z - .02, z + .35, mat, col, 0)
    words(p, "DE REGENBOOG", 0, .06, H - .02, .62, "#2f6fb0", .08, wide=6.0)
    for s in (-1, 1):                                      # painted hands on the wall beside the door, a bicycle rack
        x = s * 3.35
    fietsrek(p, 7.2, 13.6, .9, rng)
    hinkel(p, -9.8, 3.4)
    g.doos(-w / 2, w / 2, -d, 0, z + 1.2)
    g.doos(-T, T, -2 * T, 0, z + 6.7)
    for k in range(2):
        g.doos(-2.4, 2.4, -.1, .36 * (2 - k), .16 * (k + 1), 0, True)
    g.doos(7.2, 13.6, .4, 1.9, 1.0)
    g.lamp(0, .9, 4.6, 260.)
    g.plek["Klok0"] = (0, .16, z + 2.5)
    g.plek["Bel"] = (0, -T, z + 6.1)
    return g.klaar()


def raam_rond(p, x, z, r, y, col, rng):
    p.quad((x, y, z), RIGHT, UP, r * 2, r * 2, "kamer", (0, 0, 1, 1), rgb(WHITE, float(rng.random()) * .9 + .05))
    q = circle(x, z, r, 24)
    lijn(p, np.vstack([q, q[:1]]), .14, .3, .08, "paint", col)
    for a in ((1, 0), (0, 1)):
        p.box(x - (r if a[0] else .03), x + (r if a[0] else .03), y + .02, y + .09, z - (r if a[1] else .03), z + (r if a[1] else .03), "paint", WHITE, 0)


def fiets(col):
    """A child's bicycle, along x."""
    q = Part()
    for x in (-.42, .42):
        a = np.linspace(0, 2 * PI, 19)[:-1]
        q.pipe([(x + .28 * math.cos(t), 0, .28 + .28 * math.sin(t)) for t in a], .022, "rubber", "#24282d", 6, loop=True)
        for t in a[::3]:
            q.cyl((x, 0, .28), (x + .27 * math.cos(t), 0, .28 + .27 * math.sin(t)), .005, "steel", "#c8d0d4", 4, caps=False)
    for a, b in (((-.42, 0, .28), (-.12, 0, .26)), ((-.12, 0, .26), (-.20, 0, .68)), ((-.18, 0, .60), (.26, 0, .62)), ((-.12, 0, .26), (.27, 0, .56)), ((-.42, 0, .28), (-.18, 0, .60)), ((.42, 0, .28), (.26, 0, .74))):
        q.cyl(a, b, .022, "gloss", col, 7)
    ell(q, (-.21, 0, .72), (.12, .06, .035), "#24282d", "fabric", 10, 5)
    q.cyl((.26, -.2, .78), (.26, .2, .78), .015, "steel", "#c8d0d4", 6)
    q.cyl((.26, 0, .70), (.26, 0, .78), .015, "steel", "#c8d0d4", 6)
    for s in (-1, 1):
        q.cyl((.26, s * .15, .78), (.24, s * .23, .78), .022, "rubber", "#24282d", 6)
    return q


def fietsrek(p, x0, x1, y, rng):
    n = int((x1 - x0) / .62)
    for k in range(n):
        x = x0 + (k + .5) * (x1 - x0) / n
        p.pipe([(x, y - .35, 0), (x, y - .35, .42), (x, y + .1, .42), (x, y + .1, 0)], .022, "steel", "#c8d0d4", 6)
        if rng.random() < .75:
            p.put(fiets(("#e8362f", "#2f8fd0", "#ffd23f", "#35a84a", "#ff7fa8", "#f4f1e8", "#8a5bd0")[rng.integers(0, 7)]), [(x + .09, y + .22, 0)], PI / 2 + rng.uniform(-.06, .06))
    p.box(x0, x1, y - .38, y - .32, .0, .05, "steel", "#c8d0d4", 0)


def hinkel(p, x, y):
    """A hopscotch course on the paving."""
    c = ("#ffffff", "#ffd23f", "#ff7fa8", "#7fd0f0")
    z = 0
    for k, r in enumerate((1, 1, 2, 1, 2, 1)):
        for j in range(r):
            u = x + (j - (r - 1) / 2) * .62
            v = y - .4 + k * .62
            for a in ((-.29, .29, -.29, -.25), (-.29, .29, .25, .29), (-.29, -.25, -.25, .25), (.25, .29, -.25, .25)):
                p.box(u + a[0], u + a[1], v + a[2], v + a[3], 0, .012, "paint", c[(k + j) % 4], 0)


def politie():
    """The police station, 44 metres wide: glass hall in the middle, blue bands, and a flat roof at fifteen metres for the helicopter."""
    w, d, T = 44.0, 30.0, 15.0
    g = Gebouw("Politie", w, d, 72)
    p, rng = g.p, g.rng
    mat, col, bl = "steenlicht", BRICKS["wit"], "#1546b0"
    H, S, n = 4.6, 3.35, 3
    hw = 7.0
    R = 2.4
    o = rond(blokvorm(w, d), R, corners=(0, 1, 2, 3), n=5)
    kort = lambda L: L < 1.0
    fr = "#1f3a5a"
    ra = raamvak(mat, col, 2.5, .95, 2.75, soort="strak", lintel=None, sill=STONE, frame=fr, kans=.4, bloem=.12)
    rb = raamvak(mat, col, .46, .95, 2.75, soort="strak", lintel=None, sill=None, frame=fr, kans=0)

    def garage(q, b, h, r):
        """An open garage with a patrol car's nose in it."""
        slab(q, b, h, mat, col, [gat(-b / 2 + .35, b / 2 - .35, .02, 3.4)])
        for k in range(8):
            z0 = .02 + k * .42
            q.box(-b / 2 + .35, b / 2 - .35, -.30, -.25, z0 + .015, z0 + .405, "paint", WHITE if k not in (3, 4) else bl, .01)
        for x in (-.9, 0, .9):
            q.box(x - .3, x + .3, -.25, -.235, 2.2, 2.42, "darkglass", rgb("#2a3a48"), 0)
        q.box(-b / 2 + .2, b / 2 - .2, -.1, .10, 3.4, 3.6, "gloss", bl, .02)

    def hal(q, b, h, r):
        z1 = T - .9
        q.box(-b / 2, b / 2, -4.2, -4.0, 0, z1, "stuc", "#e9eef4", 0)
        for s in (-1, 1):
            q.box(s * b / 2, s * (b / 2 - .4), -4.2, .5, 0, z1 + .4, "stone", STONE, .04)
        q.box(-b / 2, b / 2, -4.2, .5, z1, z1 + .4, "stone", STONE, .04)
        for k, zz in enumerate((H, H + S, H + 2 * S)):    # floors seen through the glass, with their lights and people
            q.box(-b / 2 + .4, b / 2 - .4, -4.0, -.8, zz - .22, zz, "paint", WHITE, 0)
            q.box(-b / 2 + .6, b / 2 - .6, -3.95, -.9, zz - .26, zz - .22, "glow", rgb("#fff2d8", .6), 0)
            glashek(q, -b / 2 + .4, b / 2 - .4, -4., -.8, zz, .95)
            for x in (r.uniform(-5, -2), r.uniform(2, 5)):
                mens(q, x, -1.3, zz + .55, r, k == 1)
        # reception
        q.box(-2.6, 2.6, -3.4, -2.7, 0, 1.1, "gloss", bl, .05)
        q.box(-2.7, 2.7, -3.5, -2.6, 1.1, 1.18, "teak", WHITE, .02)
        mens(q, -.8, -3.6, .75, r, True, trui="#1f4fa8", pet="#1546b0")
        mens(q, 1.45, -3.62, .72, r, trui="#1f4fa8", pet="#1546b0")
        words(q, "POLITIE", 0, -3.95, 2.7, .7, bl, .06)
        q.lathe([(.11, 0), (.11, .02), (.09, .07), (.03, .10), (0, .10)], "gloss", GOLD, 14, (.9, -2.78, 1.18))      # a bell, and a blue lamp
        q.ball((.9, -2.78, 1.29), .02, "gloss", GOLD, 7, 5)
        q.lathe([(.15, 0), (.15, .05), (0, .05)], "gloss", WHITE, 14, (1.9, -3.0, 1.18))
        q.lathe([(.12, .05), (.12, .22), (.08, .28), (0, .29)], "glow", rgb("#3f7fff", .8), 14, (1.9, -3.0, 1.18), 40)
        from zalen import politiezaal
        politiezaal(g, q, r)
        # glass and steel ribs
        nb = 7
        for k in range(nb + 1):
            x = -b / 2 + .4 + (b - .8) * k / nb
            q.box(x - .05, x + .05, -.22, .22, 0, z1, "paint", fr, .01)
        for zz in (2.9, H, H + S, H + 2 * S):
            q.box(-b / 2 + .4, b / 2 - .4, -.15, .12, zz - .06, zz + .06, "paint", fr, .01)
        # the sliding doors stand open beside the doorway: the game's own doors come in between (Tools/gevel/los.py)
    vak = [ra] * 4
    gb = (garage, 4.6)
    g.ring(o, 0, H, lambda i, L: [rb] if kort(L) else [ra, gb, gb, (hal, hw * 2), ra, ra, ra] if L > 30 and o[i][1] > -1 else [ra] * max(1, int(L / 3.9)))
    for k in range(n):
        g.ring(o, H + S * k, S if k < n - 1 else T - H - S * (n - 1), lambda i, L: [rb] if kort(L) else vak + [(None, hw * 2)] + vak if L > 30 and o[i][1] > -1 else [ra] * max(1, int(L / 3.9)))
    # bands of blue and white all round, interrupted by the hall
    open_ = np.vstack([o[:0]])
    pad_ = [q for q in o]
    # path from the right side of the hall round the back to its left side
    voor = [i for i in range(len(o)) if np.linalg.norm(o[(i + 1) % len(o)] - o[i]) > 30 and o[i][1] > -1][0]
    rondom = np.vstack([[(hw, 0)], np.roll(o, -(voor + 1), 0), [(-hw, 0)]])
    for zz, c, h in ((H - .26, bl, .34), (H + S - .14, WHITE, .20), (H + 2 * S - .14, WHITE, .20)):
        strook(p, rondom, [(0, 0), (.10, 0), (.10, h), (0, h + .02)], "gloss", c, False, z=zz)
    strook(p, rondom, [(.10, 0), (.10, .8), (.02, .86)], "stone", "#8f979e", False)
    strook(p, o, [(-.01, -.5), (.34, -.45), (.34, .30), (.0, .30), (.0, .0)], "gloss", bl, z=T)
    p.plate(o, (), T, .4, "concrete", "#8f959a")
    # the board above the hall
    p.box(-8.6, 8.6, .30, .62, 10.0, 12.6, "gloss", bl, .05)
    p.box(-8.75, 8.75, .26, .50, 9.85, 12.75, "paint", WHITE, .05)
    words(p, "POLITIE", 0, .62, 11.3, 1.9, WHITE, .10, wide=11.5)
    for s in (-1, 1):                                      # the flame of the Dutch police, in our own way
        x = s * 7.4
        q = np.array([(0, -.8), (.55, -.35), (.62, .2), (.25, .85), (.18, .3), (-.1, 1.0), (-.45, .3), (-.62, -.2), (-.4, -.65)])
        upright(p, (q * [s, 1] if s > 0 else (q * [s, 1])[::-1]) + [x, 11.25], (), .70, .09, "glowpaint", rgb("#ffd23f", .6))
    # blue lights beside the door, a flag, bicycles, two trees in tubs
    for s in (-1, 1):
        x = s * (hw + .45)
        p.box(x - .16, x + .16, 0, .42, 3.0, 3.2, "gloss", WHITE, .03)
        p.lathe([(0, 0), (.24, 0), (.24, .55), (.15, .68), (0, .70)], "glow", rgb("#2f7dff"), 18, (x, .30, 3.2))
        plantenbak(p, s * 9.5 - 1.1, s * 9.5 + 1.1, .5, 1.3, 0, .5, rng, "#33393f", .6)
        g.doos(s * 9.5 - 1.1, s * 9.5 + 1.1, 0, 1.3, .5, 0, True)          # up to the wall: no slit behind it to get stuck in
    vlaggetje(p, -19, .9, 0, 9.0, ("#d8332a", "#ffffff", "#2f64c0"), 2.4)
    # the roof: a mark for the helicopter, a small lift house and solar panels at the back
    p.box(-20.2, -13.0, -28.5, -22.0, T, T + 2.6, "stuc", "#dfe5ea", .05)
    p.box(-20.6, -12.6, -28.9, -21.6, T + 2.6, T + 2.8, "gloss", bl, .04)
    zonnepanelen(p, 9.5, 20.6, -29, -20, T + .02, 4)
    for x in (13.0, 16.8):
        airco(p, x, -16.5, T + .02)
    p.lathe([(0, 0), (.12, 0), (.05, 6), (0, 6)], "steel", "#c8d0d4", 8, (-16.8, -25, T + 2.8))
    for s in (0, 2.1, 4.2):
        p.put(Part().lathe([(0, 0), (.45, .10), (.62, .30), (.58, .30), (.4, .14), (0, .05)], "gloss", WHITE, 18), [(-16.8 + .35 * math.cos(s), -25 + .35 * math.sin(s), T + 5.2 + s * .4)], R=rotz(s) @ rotx(1.2))
    a = np.linspace(0, 2 * PI, 49)
    ring = np.array([(6.2 * math.cos(t), -15 + 6.2 * math.sin(t)) for t in a[:-1]][::-1])
    strook(p, ring, [(0, .012), (-.45, .012)], "paint", WHITE, z=T)
    for a_ in ((-1.9, -1.3, -17.4, -12.6), (1.3, 1.9, -17.4, -12.6), (-1.3, 1.3, -15.3, -14.7)):
        p.box(a_[0], a_[1], a_[2], a_[3], T, T + .014, "paint", WHITE, 0)
    # the whole block carries him on its roof; the hall is open in front
    g.doos(-w / 2, -hw + .3, -d, 0, T)
    g.doos(hw - .3, w / 2, -d, 0, T)
    g.doos(-hw, hw, -d, -4.0, T)
    g.doos(-hw, hw, -4.1, .5, T, 4.4)
    g.doos(-2.7, 2.7, -3.5, -2.6, 1.2)
    for s in (-1, 1):                                      # the glass beside the doors
        x0, x1 = sorted((s * 1.9, s * hw))
        g.doos(x0, x1, -.2, .2, 4.4)
    g.lamp(0, -2.0, 4.0, 420., "#fff0d8")
    g.lamp(0, 2.0, 3.6, 300., "#fff0d8")
    g.lamp(-hw - .45, .7, 3.5, 120., "#5a9aff", .2)
    g.lamp(hw + .45, .7, 3.5, 120., "#5a9aff", .2)
    g.plek["Schuif"] = (0, 0, 0)
    g.zalen.append((0, 0, 0, 0, 13.4, 4.0, 4.4, 3.8, 5))
    g.plek["Balie"] = (0, -2.4, 0)
    g.top = (0, -15, T, 6.)
    return g.klaar()


def brandweer():
    """The fire station: three red doors that go up, engines' hall behind them with hoses, helmets and a pole, and a tower to dry the hoses."""
    w, d = 32.0, 16.0
    g = Gebouw("Brandweer", w, d, 73)
    g.grond = [blokvorm(w, d), rechthoek(16.4, 21.6, -6.4, -11.6)]
    p, rng = g.p, g.rng
    mat, col, tr, rood = "baksteen", "#b5432f", "#fff1d8", "#d9261c"
    H, S = 6.6, 3.6
    o = blokvorm(w, d)
    bays = (-9.6, 0., 9.6)
    dw, dh = 3.7, 5.2                                      # half the width of a doorway, and its height
    # front of the hall
    slab(p, w, H, mat, col, [gat(x - dw, x + dw, .02, dh, .5) for x in bays], .5)
    for x in bays:
        lijn(p, boog(x - dw - .14, x + dw + .14, dh, .64, 22), .34, .62, .12, "stone", tr)
        for s in (-1, 1):
            p.box(x + s * dw, x + s * (dw + .30), -.5, .12, 0, dh, "stone", tr, .03)
        p.add("stone", *wig(x, .22, .34, dh + .42, dh + 1.05, -.2, .24), None, None, rgb(tr))
        # number above the door
        words(p, str(int(round(x / 9.6)) + 2), x, .24, dh + .72, .46, rood, .04)
    for x in (-w / 2 + .75, -4.8, 4.8, w / 2 - .75):
        lantaarnpaal(p, x, .55, 4.0, 1.0)
    # the hall itself: floor, walls, ceiling with lamps
    y1 = -d + 2.6
    p.box(-w / 2 + .3, w / 2 - .3, y1, -.05, 0, .03, "gloss", "#c9ced2", 0)
    for x in bays:                                         # yellow lines
        for s in (-1, 1):
            p.box(x + s * 2.4 - .08, x + s * 2.4 + .08, y1 + 1, -.6, .03, .036, "paint", "#ffd23f", 0)
    p.box(-w / 2 + .3, w / 2 - .3, y1 - .1, y1, 0, H, "stuc", "#f3efe4", 0)
    p.box(-w / 2 + .3, w / 2 - .3, y1 - .08, y1 + .03, 0, 1.3, "gloss", rood, 0)
    for s in (-1, 1):
        p.box(s * (w / 2 - .3), s * (w / 2 - .42), y1, -.4, 0, H, "stuc", "#f3efe4", 0)
    p.box(-w / 2 + .3, w / 2 - .3, y1, -.4, H - .2, H, "paint", "#e2e6e8", 0)
    for x in bays:
        for y in (-4., -9.5):
            p.box(x - 1.6, x + 1.6, y - .15, y + .15, H - .32, H - .2, "glow", rgb("#fff2d8"), 0)
    for s in (-4.8, 4.8):                                  # piers between the bays, with a hose reel, helmets and coats
        for y in (-1.2, -7.0, -12.4):
            p.box(s - .3, s + .3, y - .3, y + .3, 0, H - .2, "gloss", rood, .04)
    for k in range(14):
        x = -14.2 + k * 1.0 + (1.6 if k > 6 else 0) + (3.2 if k > 9 else 0)
        if abs(x) > w / 2 - 1:
            continue
        y = y1 + .18
        p.box(x - .34, x + .34, y1, y1 + .06, 1.4, 2.6, "wood", "#c08a52", .01)
        ell(p, (x, y + .04, 2.35), (.17, .19, .13), ("#ffd23f", "#f4f1e8", rood)[k % 3], "gloss", 14, 7)
        ell(p, (x, y + .02, 1.62), (.24, .11, .42), "#3a3f3a", "fabric", 12, 7)
        for zz in (1.45, 1.75):
            p.box(x - .235, x + .235, y + .06, y + .125, zz, zz + .06, "glowpaint", rgb("#e8ff5a", .3), 0)
        for e in (-.1, .1):
            ell(p, (x + e, y + .06, .16), (.08, .15, .16), "#24282d", "rubber", 8, 5)
    # the pole, from a hole in the ceiling, on a round mat
    p.cyl((4.8 + 1.9, -11.2, 0), (4.8 + 1.9, -11.2, H), .055, "gloss", GOLD, 12)
    p.lathe([(0, .03), (.75, .03), (.75, .12), (0, .12)], "fabric", "#2f8fd0", 24, (6.7, -11.2, 0))
    p.lathe([(.8, 0), (.95, 0), (.95, .1), (.8, .1), (.8, 0)], "gloss", GOLD, 24, (6.7, -11.2, H - .32))
    # hoses rolled up on a rack
    for k in range(5):
        p.put(Part().lathe([(.10, -.06), (.36, -.06), (.36, .06), (.10, .06), (.10, -.06)], "fabric", ("#e8d9b0", "#d9261c")[k % 2], 20), [(-6.9 + k * .16, y1 + .5, .42)], R=roty(PI / 2))
    # sides and back
    ho = raamvak(mat, col, 2.0, 1.4, 4.2, soort="kruis", hoog=.5, sill=tr, lintel=tr, frame=WHITE)
    g.ring(o, 0, H, [None, [ho] * 4, [ho] * 7, [ho] * 4])
    plint(p, np.array([(w / 2, 0), (w / 2, -d), (-w / 2, -d), (-w / 2, 0)], float), .9, "#a39c90", .08, False)
    strook(p, o, [(0, 0), (.16, 0), (.22, .16), (.22, .44), (0, .50)], "stone", tr, z=H - .3)
    # the floor above: where they sleep and cook
    bo = raamvak(mat, col, 1.15, .75, 2.55, n=2, tussen=.45, soort="schuif", hoog=.3, sill=tr, lintel=tr, bloem=.7)

    def balk(q, b, h, r):
        balkon(mat, col, 1.3, "hek", 2.2, z1=2.75, lintel=tr, vloer=tr, breed=4.6, bloem=1.)(q, b, h, r)
        mens(q, -1.3, .55, .70, r, True)
    z = H + .1
    b3 = w / 6
    g.ring(o, z, S, [[bo, bo, (balk, 5.4), bo, bo], [bo] * 4, [bo] * 8, [bo] * 4])
    z += S
    kroon(p, o, z, .9, .55, tr)
    # the gable with the name in the middle
    p.box(-7.2, 7.2, -.6, .10, z + .9, z + 2.6, mat, col, .03)
    p.box(-7.35, 7.35, -.7, .22, z + 2.6, z + 2.82, "stone", tr, .03)
    fronton(p, -4.6, 4.6, z + 3.0, 1.9, -.7, .30, tr, veld="#c8453a")
    words(p, "BRANDWEER", 0, .10, z + 1.75, 1.25, "#fff1d8", .10, wide=12.6)
    q = Part()                                             # crossed axes and a helmet
    for s in (-1, 1):
        a = Part().cyl((0, 0, -.8), (0, 0, .8), .05, "wood", "#c08a52", 8)
        a.box(*sorted((s * .04, s * .40)), -.03, .03, .42, .78, "steel", "#dfe5e8", .01)
        q.put(a, [(0, 0, 0)], R=roty(s * .75))
    ell(q, (0, .10, 0), (.36, .20, .30), GOLD, "gloss", 18, 10)
    p.put(q, [(0, .20, z + 3.75)], 0, .85)
    r0 = rechthoek(-w / 2 + .1, w / 2 - .1, -.4, -d + .1)
    schilddak(p, r0, z + .85, 4.2, .3, "leisteen")
    for x in (-11.5, 11.5):
        dakkapel(p, x, -.6, z + 1.3, 1.6, 1.8, 2.6, rng, "zadel", "leisteen", wang=tr)
    schoorsteen(p, -7, -8.4, z + 3.5, z + 6.4, mat, col, 1.1, .8, 3)
    vlaggetje(p, 0, -.2, z + 4.8, 3.2, ("#d8332a", "#ffffff", "#2f64c0"), 1.8)
    # the hose tower stands beside it on the right: 5 m square, 17 m and a lookout on top
    q = Part()
    T = 2.5
    to = rechthoek(-T, T, T, -T)
    for i in range(4):
        a, b = to[i], to[(i + 1) % 4]
        e = unit(b - a)
        for k in range(5):
            f = Part()
            slab(f, 5.0, 3.1, mat, col, [gat(-.6, .6, 1.0, 2.2, .4)] if (k + i) % 2 == 0 or k == 0 else [gat(-1.5, -.7, 1.0, 2.2, .3), gat(.7, 1.5, 1.0, 2.2, .3)])
            for a0, a1, hh in (((-.6, .6, .4),) if (k + i) % 2 == 0 or k == 0 else ((-1.5, -.7, .3), (.7, 1.5, .3))):
                raam(f, a0, a1, 1.0, 2.2, hoog=hh, soort="stolp", sill=tr, lintel=tr, rng=rng)
            zet(q, f, [(*((a + b) / 2), 3.1 * k)], math.atan2(e[1], e[0]), 0., rng)
    for zz in (6.1, 12.3):
        strook(q, to, [(0, 0), (.08, 0), (.12, .10), (0, .2)], "stone", tr, z=zz)
    for x, y in to:
        q.box(x - .3, x + .3, y - .3, y + .3, 0, 15.5, mat, tone(col, .9), .03)
    galerij(q, to, .9, 15.7, .25, tr, "stone", True, "hek", "#2a3036")
    for x, y in to * .86:
        q.box(x - .14, x + .14, y - .14, y + .14, 15.7, 18.6, "paint", WHITE, .02)
    q.box(-1.5, 1.5, -1.5, 1.5, 15.7, 16.6, "gloss", rood, .04)
    mens(q, .4, 1.9, 16.3, rng, True)
    schilddak(q, to, 18.6, 3.2, .7, "leisteen", nok=0.)
    q.lathe([(0, 0), (.34, 0), (.34, .5), (.2, .7), (0, .72)], "lamp", rgb("#ff3b1f"), 16, (0, 0, 21.8))
    for k in range(4):                                     # hoses that hang to dry
        q.pipe(curve([(-1.6 + k * .5, 2.62, 15.3), (-1.6 + k * .5, 2.72, 12.0), (-1.6 + k * .5, 2.66, 8.2 + (k % 2) * .8)], 8), .055, "fabric", ("#e8d9b0", "#d9261c")[k % 2], 7)
    p.put(q, [(w / 2 + 3.0, -9.0, 0)])
    # a bell, a hydrant and a wet dog's basket: a yard where people work
    p.lathe([(0, 0), (.26, 0), (.26, .10), (.18, .14), (.18, .62), (.24, .66), (.20, .80), (0, .92)], "gloss", rood, 16, (-w / 2 + .9, 1.6, 0))
    for s in (-1, 1):
        p.cyl((-w / 2 + .9, 1.6, .45), (-w / 2 + .9 + s * .30, 1.6, .45), .08, "gloss", GOLD, 10)
    # walls for him: the hall can be driven into
    zt = z + 2.2
    x = [-w / 2] + [b + s * dw for b in bays for s in (-1, 1)] + [w / 2]
    for a, b in zip(x[::2], x[1::2]):
        g.doos(a, b, -.5, 0, H)
    g.doos(-w / 2, w / 2, -.5, 0, zt, dh)
    for s in (-1, 1):
        a, b = sorted((s * w / 2, s * (w / 2 - .4)))
        g.doos(a, b, -d, -.4, zt)
    g.doos(-w / 2, w / 2, -d, y1, zt)
    g.doos(-w / 2, w / 2, -d, -.4, zt, H - .3)
    g.doos(w / 2 + .5, w / 2 + 5.5, -11.5, -6.5, 18.6)
    for s in (-4.8, 4.8):
        for y in (-7.0, -12.4):
            g.doos(s - .3, s + .3, y - .3, y + .3, H)
    for x in bays:
        g.lamp(x, -6.5, H - .9, 700., "#fff0d8", .4)
    for x in (-4.8, 4.8):
        g.lamp(x, .7, 4.0, 200.)
    for k, x in enumerate(bays):
        g.plek["Deur%d" % k] = (x, -.28, 0)
    g.plek["Zwaailicht"] = (w / 2 + 3.0, -9.0, 22.2)
    return g.klaar()


def lijst():
    return [("School", school), ("Politie", politie), ("Brandweer", brandweer)]
