"""A house in the scaffolding: he climbs up over the planks with the painters, and slides down the yellow rubble chute into a skip full
of foam blocks. Half of the wall is still old, the other half is freshly blue."""
from berg import *
from bouw import *

GEEL = "#ffc52e"


def buis(p, a, b, r=.038, col="#c9d1d6"):
    p.cyl(a, b, r, "steel", col, 7)


def schilder(p, x, y, z, yaw, rng, broek="#3f6fb0", helm=GEEL, rol=True):
    """Somebody at work, whole, his face to +y."""
    q = Part()
    for s in (-1, 1):
        q.pipe([(s * .10, 0, .06), (s * .10, .02, .45), (s * .09, 0, .80)], .085, "fabric", broek, 8)
        q.box(s * .10 - .07, s * .10 + .07, -.10, .18, 0, .10, "gloss", "#7a4a2a", .03)
    mens(q, 0, 0, .78, rng, True)
    q.lathe([(.19, 0), (.165, .02), (.15, .10), (.08, .17), (0, .19)], "gloss", helm, 16, (0, -.02, 1.60))
    q.box(-.15, .15, .10, .20, .85, 1.02, "fabric", broek, .02)
    if rol:
        q.cyl((.31, .10, 1.58), (.36, .30, 2.05), .015, "wood", "#c8935a", 6)
        q.cyl((.24, .32, 2.08), (.48, .32, 2.08), .055, "fabric", "#4f9fd8", 12)
    p.put(q, [(x, y, z)], yaw)


def steiger():
    w, d, H, S, n = 9.6, 10.4, 3.2, 3.0, 3
    y0 = -2.05                                             # the wall stands back; the scaffold is in front of it, on its own ground
    oud, nieuw, l = "#d9c49a", "#5fa8d8", LUIK[4]
    g = Gebouw("Steiger", w, d, 231)
    p, rng = g.p, g.rng
    top = 3 * S
    # the wall: old plaster on the left, new paint on the right with a ragged edge
    q = Part()
    ho = [gat(-3.9, -2.6, .14, 2.05, .62), gat(-1.2, .9, .8, 1.95, .55), gat(1.6, 2.7, .8, 1.95, .45)]
    for e in (1, 2):
        ho += [gat(x - .55, x + .55, S * e + .75, S * e + 2.3) for x in (-3.25, -.9, 1.4, 3.6)]
    slab(q, w, top + .1, "stuc", oud, ho)
    boogdeur(q, -3.25, 1.3, 2.05, "#2f7f8a")
    raam(q, -1.2, .9, .8, 1.95, hoog=.55, frame=WIT, soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
    raam(q, 1.6, 2.7, .8, 1.95, hoog=.45, frame=WIT, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
    for e in (1, 2):
        for k, x in enumerate((-3.25, -.9, 1.4, 3.6)):
            raam(q, x - .55, x + .55, S * e + .75, S * e + 2.3, frame=WIT, soort="stolp", sill=ROOM, lintel=None, rng=rng)
            if x > 0 or e == 2:
                luik(q, x - .55, x + .55, S * e + .73, S * e + 2.32, l if x > 0 else "#a89a80", .44)
    # the paint: strips from the right, each ending where the roller was lifted
    z = .5
    while z < top:
        h = min(.36, top - z)
        xe = -.2 + 1.1 * math.sin(z * .9) + rng.uniform(-.35, .35)
        gz = [(a.min(0)[0] - .14, a.max(0)[0] + .14, a.min(0)[1] - .14, a.max(0)[1] + .28) if hasattr(a, "min") else (a[0] - .1, a[1] + .1, a[2] - .1, a[3] + .1) for a in [np.asarray(v, float) if np.ndim(v) == 2 else v for v in ho]]
        stuk = [(xe, w / 2)]
        for a in gz:
            if a[3] > z and a[2] < z + h:
                nw = []
                for u0, u1 in stuk:
                    if a[1] <= u0 or a[0] >= u1:
                        nw.append((u0, u1))
                    else:
                        if a[0] > u0:
                            nw.append((u0, a[0]))
                        if a[1] < u1:
                            nw.append((a[1], u1))
                stuk = nw
        for u0, u1 in stuk:
            if u1 - u0 > .05:
                q.box(u0, u1, 0, .012, z, z + h + .004, "stuc", tone(nieuw, rng.uniform(.95, 1.05)), 0)
        z += h
    p.put(bak(q), [(0, y0, 0)])
    flank(g, w, d, top + .1, oud, y0=y0 - .34)
    o = np.array([(-w / 2, y0), (w / 2, y0), (w / 2, -d), (-w / 2, -d)])
    p.plate(o, (), top + .02, .3, "concrete", "#b8b2a4")
    strook(p, o[[0, 1]][::-1], [(0, 0), (0, .04)], "stone", ROOM, False, z=top) if False else None
    strook(p, o[1:].tolist() + [o[0].tolist()], [(0, 0), (0, .55), (.06, .57), (.06, .70), (-.34, .70), (-.34, .57), (-.28, .55), (-.28, 0)], "stuc", oud, False, z=top)
    p.box(-w / 2, w / 2, y0 - .1, 0, -.02, .02, "concrete", "#b8b2a4", 0)
    # ---- the scaffold: standards, ledgers, planks, toe boards
    xs, ya, yb = (-4.7, -3.62, -1.7, .2, 1.62, 3.0), -.08, -1.95
    for x in xs:
        for y in (ya, yb):
            buis(p, (x, y, 0), (x, y, top + (1.15 if y == ya else .0)))
            p.box(x - .09, x + .09, y - .09, y + .09, 0, .05, "wood", "#a8703c", 0)
    for e in range(1, n + 1):
        z = S * e
        for y in (ya, yb):
            buis(p, (-4.75, y, z - .14), (3.05, y, z - .14), .034)
        for x in xs:
            buis(p, (x, yb, z - .20), (x, ya, z - .20), .030)
        for y, v in ((ya, .50), (ya, 1.0)):
            buis(p, (-4.75, y, z + v), (3.05, y, z + v), .028, GEEL)
        for x in (-4.72, ) + ((3.02,) if e < 3 else ()):
            for v in (.5, 1.0):
                buis(p, (x, ya, z + v), (x, yb, z + v), .028, GEEL)
        # planks: the back half all along, the front half where no stairs come up
        for a, b, y1, y2 in ((-4.7, 3.0, yb, -1.02), (-4.7, -3.62, -1.02, ya), (.2, 3.0, -1.02, ya)):
            m = max(1, int(round((y2 - y1) / .235)))
            for k in range(m):
                u = y1 + (y2 - y1) * k / m
                p.box(a, b, u + .008, u + (y2 - y1) / m - .008, z - .06, z, "wood", tone("#d8a868", rng.uniform(.86, 1.12)), .006)
            g.doos(a, b, y1, y2, z, z - .2, True)
        p.box(-4.7, 3.0, ya - .02, ya + .02, z, z + .15, "wood", "#e2b878", 0)
        g.doos(-4.75, 3.05, ya - .05, ya + .06, z + 1.0, z)
        g.doos(-4.8, -4.68, yb, ya, z + 1.0, z)
        if e < 3:
            g.doos(2.98, 3.08, yb, ya, z + 1.0, z)
    for e, (a, b) in enumerate(((-3.62, -1.7), (.2, 1.62), (-1.7, .2))):      # braces
        buis(p, (a, ya + .05, S * e), (b, ya + .05, S * (e + 1) - .2), .026)
    N, x1, x2 = 15, -3.62, .2
    for e in range(n):                                     # three flights of plank stairs, each above the other
        z, T, R = S * e, (x2 - x1) / N, S / N
        for i in range(N):
            a = x1 + T * i
            p.box(a, a + T + .02, -.98, -.12, z + R * (i + 1) - .05, z + R * (i + 1), "wood", tone("#d8a868", .92 + .1 * (i % 2)), .006)
        for i in range(1, N, 2):
            a = x1 + T * (i - 1)
            g.doos(a, a + 2 * T, -1.02, ya, z + R * (i + .5), z + R * (i + .5) - .3 if e or i > 4 else 0, True)
        g.doos(x2 - T, x2 + .02, -1.02, ya, z + S, z + S - .3, True)
        for y in (-.10, -1.0):
            p.sweep([(x1 - .05, y, z + .05), (x2, y, z + S - .02)], rect(-.025, .025, -.12, .06), "steel", "#b9c2c8", up=(0, 0, 1))
        buis(p, (x1, -1.0, z + .95), (x2, -1.0, z + S + .95), .026, GEEL)
        for t in (.05, .5, .95):
            buis(p, (x1 + (x2 - x1) * t, -1.0, z + S * t), (x1 + (x2 - x1) * t, -1.0, z + S * t + .95), .022, GEEL)
    # ---- the chute: yellow cones on a chain, open to the street, from the top planks into the skip
    l_ = curve([(1.55, -1.0, top + .32), (2.4, -1.0, top + .22), (3.15, -1.0, top - .35), (3.72, -1.0, top - 1.6), (3.92, -1.0, top - 3.2), (3.95, -1.0, 4.0), (3.95, -1.0, 2.0), (3.95, -1.0, .95)], 60)
    from oever import glij
    glij(g, l_)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l_, axis=0), axis=1))])
    m = int(L[-1] / .62)
    for k in range(m):
        s0, s1 = L[-1] * k / m, L[-1] * (k + 1) / m
        a, b = [np.array([np.interp(s, L, l_[:, j]) for j in range(3)]) for s in (s0, s1)]
        t = unit(b - a)
        up_ = np.array([0., 1., 0.])
        si = unit(np.cross(up_, t))
        A = np.linspace(.62, 2 * PI - .62, 15)            # the opening looks at the street (+y)
        r0, r1 = .60, .50
        rows = [[a + up_ * r0 * math.cos(v) + si * r0 * math.sin(v) for v in A], [b + t * .10 + up_ * r1 * math.cos(v) + si * r1 * math.sin(v) for v in A]]
        p.sheet(np.array(rows), "gloss", GEEL if k % 2 else "#ffb21e", two=True)
        p.pipe([a + up_ * r0 * math.cos(v) + si * r0 * math.sin(v) for v in A], .035, "gloss", "#e89a1a", 6)
    for s in (-1, 1):
        buis(p, (3.95 + s * .72, -1.62, 0), (3.95 + s * .72, -1.62, top - 1.4), .038)
        p.cyl((3.95 + s * .72, -1.62, top - 1.4), (3.95 + s * .4, -1.5, top - 1.4), .03, "steel", "#c9d1d6", 6)
    for z in (2.8, 5.6):
        buis(p, (3.2, -1.62, z), (4.7, -1.62, z), .03)
    # ---- the skip with foam blocks in every colour
    c0, c1 = 3.12, 4.78
    B = np.array([(c0 + .18, y0 + .10), (c1 - .0, y0 + .10), (c1 - .0, -.12), (c0 + .18, -.12)])
    for (a, b, u, v) in ((c0, c1, y0 + .08, y0 + .14), (c0, c1, -.16, -.10), (c0, c0 + .06, y0 + .1, -.12), (c1 - .06, c1, y0 + .1, -.12)):
        p.box(a, b, u, v, .08, .92 if (u, v) != (-.16, -.10) else .62, "gloss", "#3f8f5a", .02)
    p.box(c0 - .03, c1 + .03, -.19, -.07, .56, .66, "gloss", "#2f7a4a", .02)
    p.box(c0, c1, y0 + .1, -.12, .04, .12, "gloss", "#2f7a4a", 0)
    for k in range(46):
        x, y, z, s = rng.uniform(c0 + .22, c1 - .22), rng.uniform(y0 + .30, -.34), rng.uniform(.42, .60), rng.uniform(.10, .17)
        q = Part()
        kl = ("#e8362f", "#ffd23f", "#3f8fd8", "#4fb86a", "#ff7fb0", "#8a5fd0", "#ff9a2e")[k % 7]
        if k % 4 == 3:
            q.ball((0, 0, 0), s, "gloss", kl, 12, 8)
        else:
            q.box(-s, s, -s, s, -s * .8, s * .8, "fabric", kl, .03)
        p.put(q, [(x, y, z)], R=rotz(rng.uniform(0, 3)) @ rotx(rng.uniform(-.5, .5)))
    g.doos(c0, c1, y0 + .1, -.10, .52, 0, True)
    # ---- who works there, and their things
    schilder(p, 1.35, -1.55, S * 2, PI, rng)
    schilder(p, 2.45, -1.55, S, PI - .3, rng, "#e8703a", WHITE)
    schilder(p, -3.0, y0 - 1.3, top + .02, -.5, rng, "#4f8a3a", "#e8362f", False)
    for x, z, c in ((1.9, S * 2, "#4f9fd8"), (.7, S * 2, "#4f9fd8"), (2.0, S, "#4f9fd8"), (.5, S, WHITE), (-4.2, S * 2, "#e8703a")):
        p.lathe([(0, 0), (.13, 0), (.145, .28), (.125, .28), (.12, .24), (0, .235)], "gloss", "#f1f1ee", 14, (x, -1.75, z))
        p.lathe([(.119, .238), (0, .24)], "gloss", c, 14, (x, -1.75, z))
        p.pipe([(x + .14 * math.cos(a), -1.75, z + .28 + .14 * math.sin(a)) for a in np.linspace(0, PI, 9)], .008, "steel", "#cfd6da", 4)
    p.box(-1.0, -.55, -1.9, -1.68, S, S + .30, "gloss", "#e8362f", .03)                 # a radio on the planks
    p.cyl((-.88, -1.67, S + .15), (-.88, -1.66, S + .15), .09, "paint", "#2a3038", 14)
    p.cyl((-.62, -1.67, S + .15), (-.62, -1.66, S + .15), .06, "gloss", GOLD, 12)
    p.box(1.0, 1.55, -1.9, -1.45, 0, .62, "wood", "#c8935a", .02)                       # sacks and a mixer below
    for k in range(5):
        ell(p, (-.35 + .42 * (k % 3), -1.55 + .05 * k, .13 + .22 * (k // 3)), (.27, .19, .12), "#d9cfba", "fabric", 12, 7)
    q = Part().lathe([(.0, 0), (.26, .05), (.36, .35), (.24, .72), (.20, .74), (.20, .60), (0, .55)], "gloss", "#ff8f2e", 18)
    p.put(q, [(2.15, -1.1, .55)], R=rotx(-.7))
    for s in (-1, 1):
        buis(p, (2.15 + s * .42, -1.25, 0), (2.15 + s * .42, -1.0, .85), .03, "#e8362f")
    # a hoist with a bucket, bunting, a board with a picture: a helmet and a brush
    p.box(-4.75, -3.9, ya + .02, ya + .06, S + .25, S + .95, "gloss", WHITE, .01)
    p.lathe([(.25, 0), (.215, .02), (.20, .12), (.10, .21), (0, .23)], "gloss", GEEL, 16, (-4.52, ya + .16, S + .5))
    p.box(-4.20, -4.12, ya + .06, ya + .09, S + .35, S + .62, "gloss", "#7a4a2a", 0)
    p.box(-4.26, -4.06, ya + .06, ya + .10, S + .62, S + .82, "gloss", "#4f9fd8", .01)
    for a, b, zz in (((-4.7, ya), (3.0, ya), top + 1.12),):
        k = 13
        for i in range(k):
            x = a[0] + (b[0] - a[0]) * (i + .5) / k
            upright(p, np.array([(x - .20, zz), (x, zz - .42), (x + .20, zz)]), (), ya + .05, .012, "fabric", ("#e8362f", "#ffd23f", "#3f8fd8", "#4fb86a")[i % 4])
    # on the roof: a heap of sand with a flag on it, a wheelbarrow, a table made of a plank
    P = np.array([(1.25 * math.cos(a) * rng.uniform(.9, 1.1), 1.0 * math.sin(a) * rng.uniform(.9, 1.1)) for a in np.linspace(0, 2 * PI, 17)[:-1]])
    p.lathe([(1.3, 0), (.95, .30), (.45, .68), (.12, .86), (0, .88)], "stone", "#e8cf94", 22, (2.4, -5.6, top + .02), 70)
    p.cyl((2.4, -5.6, top + .8), (2.4, -5.6, top + 1.7), .02, "wood", "#c8935a", 6)
    upright(p, np.array([(2.42, top + 1.68), (2.42, top + 1.32), (2.95, top + 1.5)]), (), -5.59, .015, "fabric", "#e8362f")
    p.box(-1.6, .4, -5.0, -4.4, top + .55, top + .61, "wood", "#d8a868", .01)
    for x in (-1.3, .1):
        p.box(x - .2, x + .2, -4.95, -4.45, top + .02, top + .55, "gloss", "#c8302f" if x < 0 else "#2f7fb8", .03)
    for k, x in enumerate((-1.2, -.6, 0.)):
        p.lathe([(0, 0), (.05, 0), (.05, .11), (.04, .11), (0, .03)], "gloss", ("#ffd23f", "#4fb86a", "#e8362f")[k], 10, (x, -4.7, top + .61))
    schoorsteen(p, 3.6, -8.6, top, top + 1.7, "baksteen", BRICKS["rood"], .8, .6, 2)
    g.doos(-w / 2, w / 2, -d, y0, top + .02)
    g.doos(-w / 2, -w / 2 + .3, -d, y0, top + .7)
    g.doos(w / 2 - .3, w / 2, -d, y0, top + .7)
    g.doos(-w / 2, w / 2, -d, -d + .3, top + .7)
    g.doos(1.6, 3.2, -6.3, -4.9, top + .5, 0, True)
    g.doos(-1.6, .4, -5.0, -4.4, top + .6)
    g.lamp(-1.5, -.6, 2.5, 160.)
    g.lamp(1.4, -.4, S * 2 + 2.2, 150.)
    g.deuren = [(-3.25, y0, 1.3, 0.), (-4.1, 0., 1.1, 0.)]
    g.grond = [np.array([(-w / 2, 0), (w / 2, 0), (w / 2, -d), (-w / 2, -d)])]
    return g.klaar()


def lijst():
    return [("Steiger", steiger)]
