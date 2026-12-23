"""The blocks of the old city: flats with rounded balconies, a factory with homes in it, a department store, a grand hotel and
a tower from the days of the ocean liners."""
from bouw import *


def binnenplaats(g, o, z, h, n, mat, col, kant=(1, 2, 3), breed=2.8, soort="schuif", trim=STONE):
    """Sides and back of a block: plain storeys with windows, now and then a small balcony."""
    a = raamvak(mat, col, 1.2, .85, h - .55, soort=soort, lintel=trim, sill=trim, bloem=.25)
    b = balkon(mat, col, 1.0, "hek", 1.4, z1=h - .5, lintel=trim, bloem=.6)
    for k in range(n):
        def rij(i, L):
            if i not in kant:
                return None
            m = max(1, int(L / breed))
            return [b if (j * 2 + i) % 5 == 3 and k else a for j in range(m)]
        g.ring(o, z + h * k, h, rij)


def flatrond():
    """Zonnehoek: six floors of flats, cream with a warm red foot, balconies that go round both corners like the decks of a ship."""
    w, d = 30.8, 13.4
    g = Gebouw("Flatrond", w, d, 41)
    p, rng = g.p, g.rng
    R, H, S, n = 4.2, 4.6, 3.1, 6
    o = rond(blokvorm(w, d), R, corners=(0, 1), n=7)
    mat, col, band = "stuc", "#f7ecd6", "#d2573c"
    bocht = lambda L: L < 1.2
    # shops below, between a door with a canopy
    A = pui(6, "BLOEMEN", "#2f8f6a", "#1c5a42", "#fff6e6", "#3fa06a", "#fff6e6")
    B = pui(12, "IJSSALON", "#ff8fb0", "#b84a70", "#fff6e6", "#ff7fa8", "#fff6e6")

    def deurvak(q, b, h, r):
        slab(q, b, h, "stuc", band, [gat(-1.3, 1.3, .16, 2.9)])
        voordeur(q, 0, 2.6, .16, 2.9, "#1f4a6e")
        treden(q, -1.6, 1.6, 1, .16, .5, 0, wang=False)
        q.plate(np.array([(-2.2, -.05), (-2.2, 1.0), (-1.4, 1.7), (1.4, 1.7), (2.2, 1.0), (2.2, -.05)]), (), 3.42, .22, "gloss", "#ffd23f")
        bulbs(q, [(x, 1.2, 3.17) for x in np.linspace(-1.4, 1.4, 5)], .07)
        for x in (-2.0, 2.0):
            q.cyl((x, .9, 3.3), (x * .95, .05, 4.3), .025, "steel", "#cfd6da", 6)
        words(q, "ZONNEHOEK", 0, 1.72, 3.31, .22, WHITE, .05)
    rondraam = raamvak("stuc", band, .72, .75, 3.3, lintel=None, sill=STONE, soort="strak", kans=.3)
    g.ring(o, 0, H, lambda i, L: [rondraam] if bocht(L) else [A, (deurvak, 5.0), B] if L > 20 else [raamvak("stuc", band, 1.3, 1.0, 3.2, lintel=None)] * max(1, int(L / 3)))
    strook(p, o, [(0, 0), (.16, 0), (.16, .3), (0, .34)], "stone", STONE, z=H - .12)
    # floors
    fr = "#27413f"
    ra = raamvak(mat, col, 1.7, .55, 2.6, soort="kruis", lintel=None, sill=STONE, frame=fr, bloem=.3)
    de = raamvak(mat, col, 1.9, .06, 2.6, soort="stolp", lintel=None, sill=None, frame=fr)
    ro = raamvak(mat, col, .74, .55, 2.6, soort="strak", lintel=None, sill=None, frame=fr, kans=.35)
    trap = raamvak(mat, band, 1.5, .0, 3.02, soort="roeden", lintel=None, sill=None, frame=fr, kans=0)
    for k in range(n):
        z = H + S * k
        g.ring(o, z, S, lambda i, L: [ro] if bocht(L) else [de, ra, ra, (trap, 2.4), ra, ra, de] if L > 20 else None)
    binnenplaats(g, o, H, S, n, mat, col, kant=tuple(i for i in range(len(o)) if 5 < np.linalg.norm(np.roll(o, -1, 0)[i] - o[i]) < 20 or (o[i][1] < -d + .1 and np.roll(o, -1, 0)[i][1] < -d + .1)), soort="kruis", trim=None)
    # the balconies that go round
    i0 = 0
    links = np.vstack([[(-w / 2, -R - 2.6)], o[0:8], [(-w / 2 + R + 3.0, 0)]])
    rechts = links[::-1] * [-1, 1]
    for k in range(n):
        z = H + S * k
        for pad_ in (links, rechts):
            galerij(p, pad_, 1.35, z + .06, .20, "#fbf5e6", "stone", hek_="hek" if k % 2 else "hek", hekcol="#27413f", band=band if k in (0, 5) else None)
            for t in rng.uniform(.1, .9, 2):
                j = int(t * (len(pad_) - 2)) + 1
                q, nn = pad_[j], unit(pad_[j] - np.array([math.copysign(w / 2 - R, pad_[j][0]), -R]))
                c = q + nn * .95 if abs(q[0]) > w / 2 - R - .1 else q + [0, .95]
                p.put(Part().lathe([(0, 0), (.2, 0), (.26, .36), (.2, .36), (0, .32)], "gloss", ("#d8703a", "#f4f1e8", "#3f8fc0")[j % 3], 14), [(*c, z + .06)])
                groen(p, (c[0] - .34, c[1] - .34, z + .36), (c[0] + .34, c[1] + .34, z + 1.35), 80, rng, .18)
        # flowers on the railing in front
        for s in (-1, 1):
            if rng.random() < .75:
                x0 = s * (w / 2 - R - 1.0)
                bloembak(p, min(x0 - 1.2, x0 + 1.2), max(x0 - 1.2, x0 + 1.2), 1.36, 1.55, z + .60, .18, rng, "#3a5a40", COLS[k % 4], 1.)
        # a square balcony with somebody's things in the middle bays
        if k:
            for s in (-1, 1):
                b0, b1 = s * 4.4 - 1.9, s * 4.4 + 1.9
                if k % 2:
                    p.box(b0, b1, -.1, 1.1, z - .10, z + .08, "stone", "#fbf5e6", .03)
                    hek(p, b0 + .05, b1 - .05, 1.05, z + .08, .95, "#27413f", sides=1.0)
                    spullen(p, b0 + .1, b1 - .1, .1, 1.0, z + .08, rng, 1.0)
                    bloembak(p, b0 + .2, b1 - .2, 1.08, 1.27, z + .62, .18, rng, "#3a5a40", COLS[(k + 1) % 4], 1.)
    # the tall fin with the name, and the roof
    z = H + S * n
    for x in (-1.32, 1.32):
        p.box(x - .11, x + .11, -.1, .62, H, z + 2.6, "stuc", band, .04)
    p.box(-1.32, 1.32, -.5, .10, z, z + 2.6, "stuc", band, .04)
    words(p, "1934", 0, .10, z + 1.6, .8, GOLD, .08)
    dakrand(p, o, z, .75, "stuc", col)
    strook(p, o, [(-.02, .01), (.5, .10), (.5, .32), (-.02, .34)], "stone", "#fbf5e6", z=z)
    p.box(-4.5, 4.5, -10.4, -4.4, z, z + 2.9, "stuc", col, .06)
    p.box(-4.9, 4.9, -10.8, -4.0, z + 2.9, z + 3.1, "stone", band, .04)
    for x in (-3, 0, 3):
        ruit(p, x - 1, x + 1, z + .5, z + 2.4, -4.38, "kamer", nr=rng.random())
        p.box(x - 1.08, x + 1.08, -4.42, -4.36, z + .42, z + .52, "paint", WHITE, 0)
    dakterras(p, -13.4, -5.4, -11.5, -2.2, z + .1, rng, 2)
    p.put(watertoren(), [(8.5, -8.2, z + .06)])
    airco(p, 12.2, -10.6, z + .1)
    zonnepanelen(p, 5.4, 13.0, -5.8, -1.4, z + .1, 2)
    vlaggetje(p, 0, -.2, z + 2.6, 3.4, ("#ffd23f", "#ffffff", "#d2573c"), 2.0)
    g.doos(-w / 2 + R * .3, w / 2 - R * .3, -d, 0, z + .8)
    g.doos(-w / 2, w / 2, -d, -R * .9, z + .8)
    g.lamp(0, 1.6, 3.0, 420.)
    g.lamp(-9, 1.4, 3.6, 300.)
    g.lamp(9, 1.4, 3.6, 300.)
    g.top = (-9.4, -6.8, z + .2, 3.)
    return g.klaar()


def fabriek():
    """The old factory of the harbour, with homes behind its tall iron windows, a chimney with a stork and a garden on the roof."""
    w, d = 31.4, 14.9
    g = Gebouw("Fabriek", w, d, 42)
    p, rng = g.p, g.rng
    mat, col = "baksteen", BRICKS["rood"]
    H, S, n = 4.9, 3.9, 4
    o = blokvorm(w, d)
    fr = "#25322f"
    vak = w / 9
    hoog_ = raamvak(mat, col, 2.35, .75, 2.75, soort="hoog", hoog=.55, sill=STONE, lintel="#c98a5c", frame=fr, bloem=.35)
    balk = balkon(mat, col, 1.15, "hek", 2.35, z1=3.1, lintel="#c98a5c", frame=fr, soortraam="hoog", breed=3.0, hekcol=fr, consoles=False, bloem=.8)
    onder = raamvak(mat, col, 2.45, .9, 3.2, soort="hoog", hoog=.75, sill=STONE, lintel="#c98a5c", frame=fr)

    def poort(q, b, h, r):
        slab(q, b, h, mat, col, [gat(-1.7, 1.7, .02, 2.7, 1.2)])
        lijn(q, boog(-1.85, 1.85, 2.7, 1.35, 18), .34, .4, .14, "stone", STONE)
        for s in (-1, 1):
            q.box(s * 1.7, s * 2.05, -.2, .14, 0, 2.7, "stone", STONE, .03)
        voordeur(q, 0, 3.4, .02, 2.7, "#1f5a4a", y=-.30, hoog=1.2, trim=fr)
        ell(q, (0, .3, 4.35), (.16, .16, .10), rgb("#ffe7bd"), "glow", 12, 6)

    def cafe(q, b, h, r):
        pui(7, "DE STOOMKETEL", "#22423c", "#142a26", "#e9c98a", "#c8702a", "#fff0d6", letter="#ffd98a")(q, b, h, r)
    g.ring(o, 0, H, lambda i, L: [(cafe, vak * 3), (onder, vak), (poort, vak), (onder, vak), onder, onder, onder] if i == 0 else [onder] * int(L / vak))
    strook(p, o, [(0, 0), (.12, 0), (.16, .14), (.16, .30), (0, .34)], "stone", STONE, z=H - .22)
    for k in range(n):
        z = H + S * k
        g.ring(o, z, S, lambda i, L: [(balk if (j * 3 + k * 2) % 5 == 1 else hoog_, None) for j in range(9)] if i == 0 else [balk if (j + k) % 3 == 1 and i == 2 else hoog_ for j in range(int(L / vak))])
        strook(p, o, [(0, 0), (.05, 0), (.07, .10), (0, .16)], "baksteen", "#c98a5c", z=z + S - .14)
    z = H + S * n
    # brick piers between the bays, over the whole height
    for x in np.arange(1, 9) * vak - w / 2:
        p.box(x - .26, x + .26, -.1, .16, H, z + .2, mat, tone(col, .92), .02)
        p.box(x - .32, x + .32, -.1, .24, z - .1, z + .28, "stone", STONE, .03)
    for x in (-w / 2, w / 2):
        a, b = sorted((x, x - math.copysign(.5, x)))
        p.box(a, b, -.1, .16, H, z + .2, mat, tone(col, .92), .02)
    # the letters painted on the wall between two floors
    p.box(-w / 2 + vak * 2 + .3, w / 2 - vak * 2 - .3, -.05, .20, z + .28, z + 2.1, mat, col, .03)
    p.box(-w / 2 + vak * 2 + .1, w / 2 - vak * 2 - .1, -.1, .30, z + 2.1, z + 2.3, "stone", STONE, .03)
    words(p, "LIMONADEFABRIEK", 0, .20, z + 1.18, 1.35, "#fff0d0", .06, wide=w - vak * 4 - 1.4)
    dakrand(p, o, z, .7, mat, col)
    # saw-tooth roof with north light, on the right
    for k in range(3):
        x0 = 3.2 + k * 3.9
        q = Part()
        upright(q, np.array([(0, 0), (3.6, 0), (3.6, .5), (.4, 3.0), (0, 3.0)]), (), 0, .2, mat, col)
        p.put(q, [(x0, -2.6, z), (x0, -12.2, z)])
        vlak(p, [(x0 + .3, -2.4, z + 3.05), (x0 + 3.75, -2.4, z + .5), (x0 + 3.75, -12.5, z + .5), (x0 + .3, -12.5, z + 3.05)], np.array([x0 + 1.5, -7, z]), "leisteen", WHITE)
        p.box(x0 - .02, x0 + .34, -12.5, -2.4, z + 2.80, z + 3.06, "paint", fr, .02)
        for j in range(4):
            y0 = -2.7 - j * 2.36
            q = Part()
            ruit(q, .05, 2.25, .3, 2.7, 0., "kamer")
            for u in (0, 1.15, 2.3):
                q.box(u - .04, u + .04, 0, .06, .2, 2.8, "paint", fr, 0)
            q.box(0, 2.3, 0, .06, .2, .32, "paint", fr, 0)
            q.box(0, 2.3, 0, .06, 2.7, 2.82, "paint", fr, 0)
            zet(p, q, [(x0 + .02, y0 - 2.33, z)], PI / 2, 0., rng)
    dakterras(p, -14.6, -5.6, -9.8, -1.4, z + .1, rng, 2)
    plantenbak(p, -14.6, -5.6, -1.1, -.45, z + .06, .6, rng, "#8a5a40", .5)
    p.put(watertoren(), [(-11.4, -12.2, z + .06)])
    p.box(-4.4, .8, -11.6, -4.6, z, z + 3.0, "gloss", "#33403c", .04)
    for x in (-3.2, -.9):
        ruit(p, x - 1, x + 1, z + .3, z + 2.6, -4.58, nr=rng.random())
    p.box(-4.8, 1.2, -12, -4.2, z + 3.0, z + 3.2, "teak", WHITE, .03)
    # the chimney, eight-sided, with bands and a stork on its nest
    x, y = 13.0, -13.2
    p.lathe([(1.35, 0), (1.35, 1.4), (1.15, 1.6), (.82, 15.0), (.98, 15.2), (.98, 15.8), (.80, 15.9), (.62, 15.9)], "stuc", BRICKS["donker"], 24, (x, y, z), 20)
    for u in (4, 8, 12):
        r = 1.15 - .0246 * (u - 1.6)
        p.lathe([(r + .02, 0), (r + .05, 0), (r + .05, .5), (r + .01, .5)], "stuc", "#f0d9a8", 24, (x, y, z + u), 20)
    q = Part()
    q.lathe([(0, 0), (.9, .05), (1.1, .35), (.85, .40), (0, .22)], "bark", "#8a6a44", 18)
    for a in np.arange(26) * .9:
        q.cyl((math.cos(a) * .75, math.sin(a) * .75, .1), (math.cos(a + .7) * 1.18, math.sin(a + .7) * 1.18, .42), .022, "bark", "#6b4a2c", 4)
    ell(q, (0, 0, 1.05), (.42, .26, .28), WHITE, "gloss", 16, 9)
    ell(q, (-.34, 0, 1.02), (.30, .20, .16), "#24282d", "gloss", 12, 7)
    q.pipe(curve([(.30, 0, 1.15), (.46, 0, 1.45), (.44, 0, 1.75)], 7), .075, "gloss", WHITE, 8)
    ell(q, (.47, 0, 1.84), (.14, .11, .12), WHITE, "gloss", 12, 7)
    q.cyl((.55, 0, 1.84), (1.02, 0, 1.70), .04, "gloss", "#e8452e", 8, .008)
    for s in (-.08, .08):
        q.cyl((0, s, .25), (.02, s, .85), .022, "gloss", "#e8452e", 6)
        ell(q, (.56, s * 1.1, 1.88), (.02, .015, .025), "#111418", "gloss", 6, 4)
    p.put(q, [(x, y, z + 15.8)], .6, 1.15)
    brandtrap(p, w / 2 - vak * 1.0, H + .1, S, n, fr)
    g.doos(-w / 2, w / 2, -d, 0, z + .7)
    g.doos(x - 1.1, x + 1.1, y - 1.1, y + 1.1, z + 15.9)
    g.lamp(vak * 0, 1.0, 4.4, 320.)
    g.lamp(-w / 2 + vak * 1.5, 1.5, 3.8, 300.)
    g.top = (-10.1, -5.6, z + .2, 3.)
    return g.klaar()


def bij(p, at, s=1.0):
    """A golden bee."""
    q = Part()
    for k in range(5):
        ell(q, (-.62 + k * .26, 0, 0), (.24, (.30, .42, .46, .40, .24)[k], (.30, .42, .46, .40, .24)[k]), "#2a1c10" if k % 2 else GOLD, "gloss", 20, 12)
    ell(q, (.78, 0, .04), (.30, .32, .32), GOLD, "gloss", 20, 12)
    for y in (-1, 1):
        ell(q, (.96, y * .17, .14), (.09, .08, .11), "#111418", "gloss", 10, 7)
        q.pipe(curve([(.92, y * .12, .30), (1.02, y * .20, .58), (1.16, y * .24, .66)], 7), .03, "gloss", "#2a1c10", 6)
        q.ball((1.16, y * .24, .66), .07, "gloss", GOLD, 8, 6)
        for u, r in ((.18, 1.0), (-.18, .72)):
            ell(q, (u, y * (.30 + .52 * r), .55 + .12 * r), (.34 * r, .66 * r, .035), "#e6f4ff", "gloss", 18, 8, R=rotx(-y * .45))
    p.put(q, [at], .5, s)


def warenhuis():
    """De Gouden Bij: a department store of pale stone with two-storey windows, copper domes on its corners and a bee on top."""
    w, d = 31.4, 14.4
    g = Gebouw("Warenhuis", w, d, 43)
    p, rng = g.p, g.rng
    H, S = 5.0, 3.7
    R = 2.9
    o = rond(blokvorm(w, d), R, corners=(0, 1), n=7)
    mat, col, fr = "blok", "#f3e3c4", "#2f5a50"
    kort = lambda L: L < 1.0
    w1 = pui(9, "", "#2f5a50", "#1d3a34", "#f3e3c4", "#c8342c", "#fff6e6", bloem=False, deur=False)
    w2 = pui(2, "", "#2f5a50", "#1d3a34", "#f3e3c4", "#c8342c", "#fff6e6", bloem=False, deur=False)

    def ingang(q, b, h, r):
        slab(q, b, h, mat, col, [gat(-2.1, 2.1, .02, 3.6, .8)])
        lijn(q, boog(-2.25, 2.25, 3.6, .95, 18), .36, .5, .22, "stone", STONE)
        for s in (-1, 1):
            zuil(q, s * 2.55, .28, 0, 4.0, .22, STONE)
        for x in (-2.05, 2.05):
            q.box(x - .05, x + .05, -.4, -.28, .02, 3.6, "gloss", GOLD, .01)
        for x in (-1.0, 0, 1.0):
            q.box(x - .03, x + .03, -.38, -.30, 2.7, 4.36, "gloss", GOLD, 0)
        ruit(q, -2.1, 2.1, 2.7, 4.4, -.34, "darkglass", rgb("#bfe0ea"))
        kuil(q, 4.3, .75, 3.6, 4.2, 1)
        q.box(-2.1, 2.1, -.4, -.28, 2.6, 2.7, "gloss", GOLD, .01)
        q.box(-2.3, 2.3, -.3, 1.0, 0, .04, "fabric", "#b8322a", 0)

    def achteringang(q, b, h, r):                          # at the back: a wide window with a bench in it
        slab(q, b, h, mat, col, [gat(-2.1, 2.1, .62, 3.6, .8)])
        lijn(q, boog(-2.25, 2.25, 3.6, .95, 18), .36, .5, .22, "stone", STONE)
        q.quad((0, -.5, 2.5), RIGHT, UP, 4.3, 3.9, "ruit09", (0, 0, 1, 1))
        for x in (-2.05, -.7, .7, 2.05):
            q.box(x - .05, x + .05, -.4, -.28, .62, 3.6, "gloss", GOLD, .01)
        q.box(-2.3, 2.3, -.45, .30, .5, .62, "stone", STONE, .02)

    def rondpui(q, b, h, r):
        q.box(-b / 2, b / 2, -.3, .02, 0, .62, "paint", "#2f5a50", 0)
        q.quad((0, -.12, 2.15), RIGHT, UP, b, 3.1, "ruit09", (.3, 0, .55, 1))
        q.box(-b / 2 - .04, -b / 2 + .04, -.16, .04, .62, 3.75, "gloss", GOLD, .01)
        q.box(-b / 2, b / 2, -.3, .14, 3.7, h, "paint", "#1d3a34", 0)
    g.ring(o, 0, H, lambda i, L: [rondpui] if kort(L) else [w1, w2, (ingang if o[i][1] > -1 else achteringang, 6.4), w2, w1] if L > 20 else [raamvak(mat, col, 1.3, 1.2, 3.6)] * max(1, int(L / 3)))
    strook(p, o, [(0, 0), (.14, 0), (.22, .12), (.22, .34), (0, .40)], "stone", STONE, z=H - .28)
    # two floors behind one tall window
    grt = raamvak(mat, col, 2.7, .35, S * 2 - 1.3, soort="hoog", hoog=.95, sill=STONE, lintel=STONE, frame=fr)
    zij = raamvak(mat, col, 1.3, .8, 2.9, lintel=STONE)
    smal = raamvak(mat, col, .60, .5, S * 2 - 1.2, soort="hoog", lintel=None, sill=None, frame=fr, kans=0)
    g.ring(o, H, S * 2, lambda i, L: [smal] if kort(L) else [grt] * 6 if L > 20 else None)
    for k in range(3):
        g.ring(o, H + S * k, S, lambda i, L: None if kort(L) or (L > 20 and o[i][1] > -1) else [zij] * max(1, int(L / 2.9)))
    z = H + S * 2
    strook(p, o, [(0, 0), (.10, 0), (.14, .12), (0, .2)], "stone", STONE, z=z - .05)
    drie = raamvak(mat, col, .85, .7, 2.75, n=3, tussen=.22, soort="schuif", lintel=None, sill=STONE, frame=fr, bloem=.8)
    g.ring(o, z, S, lambda i, L: [raamvak(mat, col, .60, .6, 2.8, lintel=None, sill=None, soort="strak", frame=fr, kans=0)] if kort(L) else [drie] * 6 if L > 20 else None)
    x6 = (w - 2 * R) / 6
    for k in range(7):
        x = -w / 2 + R + k * x6
        pilaster(p, x, H + .1, z + S - .1, .62, .22, STONE)
    z += S
    kroon(p, o, z, 1.0, .65)
    dakrand(p, dij(o, -.3), z + .9, .8, mat, col)
    # the pediment with the name
    p.box(-6.2, 6.2, -.9, .02, z + .9, z + 2.9, mat, col, .03)
    fronton(p, -6.6, 6.6, z + 3.1, 2.0, -.9, .32, STONE, veld="#3f8fa0")
    words(p, "DE GOUDEN BIJ", 0, .02, z + 1.95, 1.25, GOLD, .12, wide=11.6)
    bij(p, (0, .10, z + 3.95), .62)
    for s in (-1, 1):
        c = (s * (w / 2 - R), -R)
        r = R - .25
        p.lathe([(r, 0), (r, 2.4)], "stuc", col, 32, (*c, z + .8))
        for k in range(10):
            a = k * 2 * PI / 10
            q = Part()
            raam(q, -.42, .42, .4, 1.7, -.08, hoog=.38, soort="stolp", sill=None, lintel=STONE, frame=fr, rng=None)
            q.box(-.42, .42, -.2, -.02, .4, 2.0, "paint", "#2a3138", 0)
            zet(p, q, [(c[0] + r * math.cos(a), c[1] + r * math.sin(a), z + .8)], a - PI / 2, 0., rng)
        koepel(p, *c, z + 3.3, r + .15, r * 1.25)
    for k, x in enumerate((-9.2, -4.8, 4.8, 9.2)):
        vlaggetje(p, x, -.5, z + 1.8, 3.2, (("#d8332a", "#ffffff", "#2f64c0"), ("#ffd23f", "#ffffff", "#ffd23f"), ("#2f9f5a", "#ffffff", "#2f9f5a"), ("#ff7fa8", "#ffffff", "#ff7fa8"))[k], 1.5)
    # a round glass roof with a light in it
    p.lathe([(3.4, 0), (3.4, .5), (3.2, .5)], "stone", STONE, 32, (0, -8, z + .9))
    p.lathe([(3.2 * math.cos(t), 2.3 * math.sin(t)) for t in np.linspace(0, PI / 2, 9)][:-1] + [(0, 2.3)], "glow", rgb("#ffe2a8", .5), 32, (0, -8, z + 1.4), 80)
    for k in range(16):
        a = k * PI / 8
        p.sweep([(3.24 * math.cos(t) * math.cos(a), -8 + 3.24 * math.cos(t) * math.sin(a), z + 1.4 + 2.34 * math.sin(t)) for t in np.linspace(0, PI / 2 - .05, 8)], rect(-.04, .04, -.04, .04), "gloss", COPPER, up=(0, 0, 1))
    airco(p, -8, -10.6, z + 1.)
    airco(p, 8.6, -10.2, z + 1.)
    g.doos(-w / 2 + R * .3, w / 2 - R * .3, -d, 0, z + 1.6)
    g.doos(-w / 2, w / 2, -d, -R * .8, z + 1.6)
    for x in (-10, 10):
        g.lamp(x, 1.6, 3.8, 320.)
    g.lamp(0, .8, 4.2, 420.)
    g.plek["Bij"] = (0, .1, z + 3.95)
    from zalen import speelzaal
    speelzaal(g, p, -.75, rng)
    return g.klaar()


def hotel():
    """Grand Hotel: white and rose, iron balconies, a slate roof with round dormers and a glass canopy full of bulbs."""
    w, d = 31.4, 20.8
    g = Gebouw("Hotel", w, d, 44)
    p, rng = g.p, g.rng
    mat, col = "stuc", "#f3b9ae"
    H, S, n = 5.0, 3.4, 4
    mb = 9.0
    # the middle part stands forward
    o = np.array([(-w / 2, -.8), (-mb / 2, -.8), (-mb / 2, 0), (mb / 2, 0), (mb / 2, -.8), (w / 2, -.8), (w / 2, -d), (-w / 2, -d)], float)
    on = raamvak("blok", STONE, 1.7, .9, 3.2, soort="stolp", hoog=.6, sill=STONE, lintel=STONE, bloem=.9)

    def hal(q, b, h, r):
        slab(q, b, h, "blok", STONE, [gat(-3.6, -1.9, .5, 3.4, .5), gat(-1.35, 1.35, .32, 3.5, .7), gat(1.9, 3.6, .5, 3.4, .5)])
        for a, c in ((-3.6, -1.9), (1.9, 3.6)):
            raam(q, a, c, .5, 3.4, hoog=.5, soort="stolp", rng=r)
        from torens import inrichting                      # the lobby: he walks in over the red carpet
        t = Part()
        inrichting(t, 8.4, 4.55, r, "#7a2a3a", 2.7, 0, "#fff0d8")
        q.put(t, [(0, -.36, .32)])
        for x in (-1.3, 1.3):
            q.box(x - .06, x + .06, -.45, -.25, .32, 3.5, "gloss", GOLD, .01)
        q.box(-1.35, 1.35, -.45, -.25, 2.75, 2.87, "gloss", GOLD, .01)
        treden(q, -2.2, 2.2, 2, .16, .4, 0., "#e8dfcf", False)
        q.box(-1.0, 1.0, .0, 2.6, .0, .03, "fabric", "#c0282a", 0)
        q.box(-1.0, 1.0, .0, .82, .15, .175, "fabric", "#c0282a", 0)
        q.box(-1.0, 1.0, -.4, .42, .31, .335, "fabric", "#c0282a", 0)
        # brass posts with a red cord
        for s in (-1, 1):
            for y in (1.0, 2.5):
                q.lathe([(0, 0), (.16, 0), (.16, .04), (.03, .08), (.03, .95), (0, .95)], "gloss", GOLD, 12, (s * 1.35, y, 0))
                q.ball((s * 1.35, y, 1.0), .07, "gloss", GOLD, 10, 6)
            q.pipe(curve([(s * 1.35, 1.0, .9), (s * 1.35, 1.75, .62), (s * 1.35, 2.5, .9)], 8), .03, "fabric", "#c0282a", 7)
            # clipped trees in pots
            q.lathe([(0, 0), (.34, 0), (.42, .55), (.34, .55), (0, .5)], "gloss", "#f4f1e8", 18, (s * 3.0, 1.2, 0))
            q.cyl((s * 3.0, 1.2, .5), (s * 3.0, 1.2, 1.3), .05, "bark", "#7a5a3a", 7)
            groen(q, (s * 3.0 - .5, .7, 1.2), (s * 3.0 + .5, 1.7, 2.2), 260, r, .16)
        # the canopy
        kap = np.array([(-3.0, 0), (-3.0, 1.7)] + [(2.0 * -math.cos(t) * 1.5, 1.7 + .9 * math.sin(t)) for t in np.linspace(.2, PI - .2, 9)] + [(3.0, 1.7), (3.0, 0)])
        q.plate(kap, (), 4.62, .10, "darkglass", rgb("#cfe8ea"))
        strook(q, kap[::1], [(0, -.32), (.05, -.32), (.05, .12), (-.02, .12)], "gloss", GOLD, False, z=4.6)
        looplicht(q, punten([(x, y + .06, 4.42) for x, y in kap[1:-1]], .30), .06, ("#ffe08a",), 6)
        words(q, "HOTEL", 0, 2.66, 4.86, .5, "#ffd97a", .08)
        for s in (-1, 1):
            q.cyl((s * 2.6, 1.9, 4.6), (s * 2.6, .05, 6.0), .03, "gloss", GOLD, 6)
    g.ring(o, 0, H, [[on] * 3, None, [hal], None, [on] * 3, [on] * 6, [on] * 8, [on] * 6])
    for a, b in ((o[1], o[2]), (o[3], o[4])):
        g.wand(a, b, 0, H, [blind("blok", STONE)])
    strook(p, o, [(0, 0), (.14, 0), (.20, .14), (.20, .32), (0, .38)], "stone", STONE, z=H - .3)
    ve = raamvak(mat, col, 1.25, .6, 2.75, soort="schuif", lintel=WHITE, sill=WHITE, luiken="#7fa6a0", bloem=.7)
    ba = balkon(mat, col, 1.0, "hek", 1.5, z1=2.8, lintel=WHITE, vloer=WHITE, breed=2.7, bloem=1.)
    m3 = balkon(mat, "#fbe4da", 1.2, "hek", 1.7, z1=2.8, lintel=WHITE, vloer=WHITE, breed=7.4, ramen=1.15, bloem=1., vol=.6)
    zij = raamvak(mat, col, 1.2, .6, 2.75, soort="schuif", lintel=WHITE, sill=WHITE, bloem=.3)
    for k in range(n):
        z = H + S * k
        g.ring(o, z, S, [[ve, ba, ve] if k < 3 else [ve] * 3, [blind(mat, "#fbe4da")], [m3], [blind(mat, "#fbe4da")], [ve, ba, ve] if k < 3 else [ve] * 3, [zij] * 7, [zij] * 10, [zij] * 7])
    z = H + S * n
    for x in (-mb / 2 + .3, mb / 2 - .3):
        pilaster(p, x, H + .1, z - .1, .55, .16, WHITE)
    for s in (-1, 1):
        x = s * (w / 2 - .3)
        p.box(x - .3, x + .3, -.9, -.64, H + .1, z, "stone", WHITE, .03)
    kroon(p, o, z, 1.0, .65, WHITE)
    # the slate roof
    r = rechthoek(-w / 2 + .2, w / 2 - .2, -1.0, -d + .2)
    strook(p, r, [(0, .9), (-.35, 1.9), (-.8, 3.0), (-1.3, 4.1)], "leisteen", WHITE, z=z)
    strook(p, dij(r, -1.3), [(-.1, -.1), (.14, -.05), (.18, .16), (-.2, .2)], "stone", WHITE, z=z + 4.1)
    plaat(p, dij(r, -1.35), z + 3.9, z + 4.2, "concrete", "#8c969c")
    for x in (-13.2, -10.0, -6.8, 6.8, 10.0, 13.2):
        dakkapel(p, x, -.95, z + 1.0, 1.4, 1.7, 1.3, rng, "rond" if abs(x) == 10.0 else "zadel", "leisteen")
    for s, yaw in ((1, -PI / 2), (-1, PI / 2)):
        for y in (-5, -10, -15):
            dakkapel(p, s * (w / 2 - .1), y, z + 1.0, 1.4, 1.7, 1.3, rng, "zadel", "leisteen", yaw=yaw)
    # the gable in the middle with the name, and a dome behind it
    t = np.array([(-mb / 2, 0), (-mb / 2, 2.2)] + krul_([(-mb / 2, 2.2), (-mb / 2 + .7, 2.5), (-2.4, 3.2), (-1.9, 4.6), (0, 5.3)]) + krul_([(0, 5.3), (1.9, 4.6), (2.4, 3.2), (mb / 2 - .7, 2.5), (mb / 2, 2.2)])[1:] + [(mb / 2, 0)])
    upright(p, t + [0, z + .9], [gat(-.75, .75, z + 3.0, z + 4.5, .75)], 0, .5, mat, "#fbe4da")
    lijn(p, t[1:-1] + [0, z + .9], .30, .62, .12, "stone", WHITE)
    p.box(-.8, .8, -.7, -.4, z + 2.9, z + 5.3, "paint", "#2a3138", 0)
    raam(p, -.75, .75, z + 3.0, z + 4.5, hoog=.75, soort="stolp", rng=rng, lintel=WHITE)
    words(p, "GRAND HOTEL", 0, .02, z + 1.75, 1.15, GOLD, .12, wide=8.2)
    koepel(p, 0, -5.2, z + 4.0, 3.0, 3.4, "#5a6f7a")
    p.lathe([(3.0, 0), (3.0, 1.0)], "stuc", "#fbe4da", 36, (0, -5.2, z + 3.1))
    for s in (-1, 1):
        for y in (-8, -15):
            schoorsteen(p, s * 9, y, z + 3.9, z + 6.2, mat, "#fbe4da", 1.4, .7, 4)
    airco(p, 4.5, -16, z + 4.2)
    airco(p, -4.5, -16, z + 4.2)
    for x in (-3.7, 3.7):
        vlaggetje(p, x, -.2, z + 3.2, 3.6, (("#d8332a", "#ffffff", "#2f64c0") if x < 0 else ("#2f9f5a", "#ffffff", "#ffd23f")), 1.8)
    g.doos(-w / 2, w / 2, -d, -.8, z + 4.2)
    g.doos(-mb / 2, mb / 2, -.9, 0, z + 5.)
    for k in range(2):
        g.doos(-2.2, 2.2, -.1, .4 * (2 - k), .16 * (k + 1), 0, True)
    for x in (-1.8, 1.8):
        g.lamp(x, 1.5, 4.2, 380.)
    for x in (-10, 10):
        g.lamp(x, 1.2, 4.6, 200.)
    g.plek["Deur"] = (0, -.1, .32)
    g.top = (-9., -11., z + 4.25, 3.)
    return g.klaar()


def krul_(pts, n=14):
    return [(a, b) for a, b, _ in curve([(x, z, 0) for x, z in pts], n)]


def deco():
    """De Zonnetoren: sixty metres of cream stone and dark glass, getting slimmer in steps, with a golden crown and fans of sun."""
    w = d = 21.9
    g = Gebouw("Deco", w, d, 45)
    p, rng = g.p, g.rng
    mat, col, dk = "blok", "#f3dfb8", "#1f5a5e"
    H = 5.4
    o = blokvorm(w, d)
    m = np.array([0, -d / 2])

    def hal(q, b, h, r):
        slab(q, b, h, mat, "#6a4a38", [gat(-1.9, 1.9, .02, 4.2)])
        from torens import inrichting
        inrichting(q, b, 4.75, r, dk, 3.6, 2, "#ffe8b8")
        for x in (-1.9, 1.9):
            q.box(x - .06, x + .06, -.3, -.15, 0, 4.2, "gloss", GOLD, .01)
        q.box(-1.9, 1.9, -.3, -.15, 2.7, 2.85, "gloss", GOLD, .01)
        # a fan of golden rays above the door
        for t in np.linspace(.12, PI - .12, 15):
            a, c = np.array([math.cos(t), math.sin(t)]), 1.7 if int(round((t - .12) / .2055)) % 2 else 2.3
            q.sweep([(a[0] * .4, .06, 2.95 + a[1] * .3), (a[0] * c, .06, 2.95 + a[1] * c * .62)], rect(-.05, .05, -.05, .05), "gloss", GOLD, up=(0, 1, 0))
        q.box(-2.6, 2.6, -.1, 1.5, 4.35, 4.62, "gloss", dk, .04)
        looplicht(q, [(x, 1.54, 4.48) for x in np.linspace(-2.5, 2.5, 18)], .07, ("#ffe08a",), 6)
    on = pui(10, "", "#1f5a5e", "#123a3e", "#f3dfb8", "#e8a02e", "#fff6e6", bloem=False)
    zijr = raamvak(mat, "#6a4a38", 2.2, .9, 4.1, soort="hoog", lintel=None, sill=STONE, frame=dk)
    g.ring(o, 0, H, lambda i, L: [on, (hal, 5.4), on] if i == 0 else [zijr] * 6)
    strook(p, o, [(0, 0), (.16, 0), (.16, .26), (.30, .40), (.30, .60), (-.4, .62)], "stone", STONE, z=H - .3)
    # the shaft: three bodies, each smaller, with piers from foot to top
    lagen = [(0.0, 4, 3.5), (1.6, 7, 3.4), (3.6, 4, 3.4)]
    z = H
    for j, (inn, n, S) in enumerate(lagen):
        q = dij(o, -inn - .3)
        W = q[1][0] - q[0][0]
        k = {0: 7, 1: 6, 2: 5}[j]
        gv = glasvak(vin="#f3dfb8", borst=dk, glas="kantoor", n=2, vinuit=.02, band=.85, bandmat="gloss", tint=(1., .96, .88))
        for e in range(n):
            g.ring(q, z + S * e, S, lambda i, L: [gv] * k)
        top = z + S * n
        step = W / k
        for i in range(4):
            a, b = q[i], q[(i + 1) % 4]
            e = unit(b - a)
            nn = np.array([-e[1], e[0]])
            yaw = math.atan2(e[1], e[0])
            for v in range(k + 1):
                c = a + e * step * v
                hoek = v in (0, k)
                b_ = Part()
                br = .75 if hoek else .30
                b_.box(-br, br, -.35, .34, 0, top - z + (1.7 if hoek else 1.0), mat, col, .03)
                b_.box(-br * .6, br * .6, .3, .46, 0, top - z + (.9 if hoek else .4), mat, tone(col, 1.05), .02)
                b_.box(-br - .06, br + .06, -.4, .42, top - z + (1.7 if hoek else 1.0), top - z + (1.95 if hoek else 1.22), "gloss", GOLD, .03)
                zet(p, b_, [(*c, z)], yaw, 0.)
        # a frieze of fans between the piers, and the terrace of the next step
        for i in range(4):
            a, b = q[i], q[(i + 1) % 4]
            e = unit(b - a)
            for v in range(k):
                c = a + e * step * (v + .5)
                b_ = Part()
                b_.box(-step / 2, step / 2, -.3, .02, 0, .95, mat, col, 0)
                for t in np.linspace(.25, PI - .25, 7):
                    b_.sweep([(0, .05, .08), (math.cos(t) * .85, .05, .08 + math.sin(t) * .75)], rect(-.035, .035, -.03, .03), "gloss", GOLD, up=(0, 1, 0))
                zet(p, b_, [(*c, top)], math.atan2(e[1], e[0]), 0.)
        p.plate(q, (), top + .4, .5, "concrete", "#a59d90")
        if j < 2:
            nq = dij(o, -lagen[j + 1][0] - .3)
            for x in np.linspace(-W / 2 + 1.6, W / 2 - 1.6, 5):
                y = (q[0][1] + nq[0][1]) / 2
                boompje(p, x, y - .1, top + .4, .55, .7, rng, LOOF[0])
        z = top
    # the crown
    q = dij(o, -5.6)
    W = q[1][0] - q[0][0]
    p.plate(q, (), z + 3.6, 3.6, mat, col)
    for a in range(4):
        b_ = Part()
        for x in np.linspace(-W / 2 + .8, W / 2 - .8, 5):
            b_.box(x - .5, x + .5, 0, .10, .9, 3.0, "glow", rgb("#ffe0a0", .7), 0)
            b_.box(x - .62, x - .5, 0, .25, .6, 3.4, "gloss", GOLD, .02)
            b_.box(x + .5, x + .62, 0, .25, .6, 3.4, "gloss", GOLD, .02)
        c = m + np.array([math.sin(a * PI / 2), math.cos(a * PI / 2)]) * W / 2
        zet(p, b_, [(*c, z)], -a * PI / 2, 0.)
        # a half sun on every side
        s_ = Part()
        s_.plate(np.array([(math.cos(t) * 2.6, math.sin(t) * 2.6) for t in np.linspace(PI, 0, 25)]), (), .0, .3, "gloss", GOLD)
        for t in np.linspace(.16, PI - .16, 11):
            s_.sweep([(math.cos(t) * 2.7, math.sin(t) * 2.7, -.15), (math.cos(t) * 4.2, math.sin(t) * 4.2, -.15)], rect(-.16, .16, -.12, .12), "gloss", GOLD, up=(0, 0, 1), scale=[1, .35])
        r_ = Part().put(s_, [(0, 0, 0)], R=STAND)
        zet(p, r_, [(*c, z + 3.6)], -a * PI / 2, 0.)
    z += 3.6
    for r, h in ((4.2, 1.6), (3.0, 1.6), (1.9, 1.8)):
        p.lathe([(r, 0), (r, h - .25), (r + .16, h - .25), (r + .16, h), (0, h)], mat if mat == "stuc" else "stuc", col, 8, (0, -d / 2, z), 20)
        for k in range(8):
            a = (k + .5) * PI / 4
            q = r * math.cos(PI / 8)
            b_ = Part().box(-r * .22, r * .22, 0, .06, .25, h - .45, "glow", rgb("#ffe0a0", .7), 0)
            p.put(b_, [(q * math.cos(a), -d / 2 + q * math.sin(a), z)], a - PI / 2)
        z += h
    p.lathe([(1.2, 0), (.9, .8), (.38, 3.2), (.14, 7.0), (0, 11.0)], "gloss", GOLD, 16, (0, -d / 2, z), 60)
    p.ball((0, -d / 2, z + 5.2), .55, "gloss", GOLD, 16, 9)
    p.ball((0, -d / 2, z + 11.0), .22, "lamp", rgb("#ff5a3a"), 10, 6)
    g.doos(-w / 2, w / 2, -d, 0, H + .3)
    z1 = H
    for inn, n, S in lagen:
        z1 += S * n
        g.doos(-w / 2 + inn, w / 2 - inn, -d + inn, -inn, z1 + 1.)
    g.doos(-4.2, 4.2, -d / 2 - 4.2, -d / 2 + 4.2, z)
    g.lamp(0, 1.6, 4.0, 450.)
    for x in (-7.5, 7.5):
        g.lamp(x, 1.5, 4.2, 280.)
    return g.klaar()


def lijst():
    return [("Flatrond", flatrond), ("Fabriek", fabriek), ("Warenhuis", warenhuis), ("Hotel", hotel), ("Deco", deco)]
