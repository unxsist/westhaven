"""Three slim towers of fourteen metres, for the narrow plots: a rocket with fins, a tower of wood with trees on every floor, and one of
coloured glass that throws rainbows."""
from bouw import *
from torens import lobby

WIT = "#f7f5ef"
M = np.array([0, -7.0])


def ringvorm(r, n=24, m=M):
    """A circle of n sides, one of them flat to the front, clockwise from the front left."""
    a = PI / 2 + PI / n - np.arange(n) * 2 * PI / n
    return np.column_stack([m[0] + r * np.cos(a), m[1] + r * np.sin(a)])


def raket():
    """A rocket of seventy metres that people live in: round windows, red fins on the pavement, a nose that shines."""
    g = Gebouw("Raket", 14.0, 14.0, 811)
    p, rng = g.p, g.rng
    H, S, n = 4.6, 3.5, 13
    rood, grijs = "#e8362f", "#dfe5e8"
    R0 = 5.3
    straal = lambda z: R0 * (.90 + .10 * math.sin(min(1., z / 22.) * PI / 2)) * (1. if z < 30 else math.sqrt(max(.02, 1 - ((z - 30) / 34.) ** 2.6)))
    N = 16
    o = ringvorm(straal(0), N)

    def luikje(q, b, h, r):                                # the hatch: a frame of rivets, a red double door, a lamp that glows
        slab(q, b, h, "gloss", grijs, [gat(-.74, .74, .12, 2.42)])
        voordeur(q, 0, 1.46, .12, 2.42, rood, licht=False, trim=GOLD, diep=1.9)
        lijn(q, [(-.84, .1), (-.84, 2.52), (.84, 2.52), (.84, .1)], .20, .12, .05, "gloss", "#ffc52e")
        q.box(-.9, .9, -.2, .55, 0, .12, "steel", "#aeb8bf", .02)
        ell(q, (0, .06, 2.86), (.20, .12, .20), rgb("#ffb070", .9), "glow", 14, 9)
        q.lathe([(.22, 0), (.27, .02), (.27, .06), (.22, .08)], "gloss", "#ffc52e", 18, (0, 0, 0)) if False else None
    luikje.deur = lambda w: (0., 1.5)
    g.ring(o, 0, H, lambda i, L: [luikje] if i == 0 else [glasvak(WIT, rood, "kantoor", n=1, band=.5)])
    # the body: plates with a rivet line, a round window in every second one
    def romp(kleur, venster):
        def maak(q, w, h, r):
            c = circle(0, h * .52, .78, 18) if venster else None
            upright(q, rect(-w / 2, w / 2, 0, h), [c[::-1]] if venster else (), 0, .16, "gloss", kleur)
            q.box(-w / 2, w / 2, 0, .035, h - .10, h - .02, "steel", "#aab4ba", 0)
            for x in np.linspace(-w / 2 + .12, w / 2 - .12, 5):
                q.ball((x, .03, h - .22), .035, "steel", "#cfd6da", 6, 4)
            if venster:
                q.quad((0, -.13, h * .52), RIGHT, UP, 1.6, 1.6, "kamer", (0, 0, 1, 1), rgb(WHITE, .5))
                k = np.vstack([c, c[:1]])
                lijn(q, k, .20, .20, .13, "gloss", GOLD if kleur == rood else rood)
                if r.random() < .5:
                    bloembak(q, -.6, .6, .06, .36, h * .52 - 1.08, .26, r, WIT, COLS[r.integers(0, 4)], .9)
        return maak
    kl = {c: (romp(c, False), romp(c, True)) for c in (WIT, rood)}
    z = H
    for e in range(n):
        kleur = rood if e in (4, 5) else WIT
        o = ringvorm(straal(z + S / 2 - H), N)
        if straal(z + S / 2 - H) < 2.2:
            break
        g.ring(o, z, S, lambda i, L: [kl[kleur][(i + e) % 2]])
        # it narrows: a rim that hides the step
        r0, r1 = straal(z + S / 2 - H), straal(z + S * 1.5 - H)
        if e < n - 1:
            p.lathe([(r0 + .02, z + S - .12), (r0 + .10, z + S - .05), (r0 + .06, z + S + .04), (r1 - .2, z + S + .10 + (r0 - r1) * .4), (r1 - .4, z + S + .10)], "gloss", GOLD if e in (3, 5) else grijs, 48, (*M, 0), 50)
        z += S
    r0 = straal(z - S / 2 - H)
    top = z
    p.lathe([(r0 + .05, z - .05), (r0 * .93, z + 1.4), (r0 * .74, z + 3.6), (r0 * .46, z + 6.2), (r0 * .18, z + 8.6), (.12, z + 9.6), (0, z + 9.7)], "glowpaint", rgb(rood, .5), 40, (*M, 0), 60)
    p.cyl((*M, z + 9.5), (*M, z + 13.0), .07, "steel", "#cfd6da", 8)
    p.ball((*M, z + 13.1), .28, "glow", rgb("#ff5a4a"), 12, 8)
    # four fins down to the street, thick enough to lean against, with a lamp at each foot
    for k in range(4):
        a = PI / 4 + k * PI / 2
        q = Part()
        v = np.array([(4.6, 1.0), (6.35, .0), (6.75, .0), (6.9, 4.2), (6.4, 9.5), (4.9, 17.5), (4.5, 17.5)])
        upright(q, v, (), .30, .60, "gloss", rood)
        b = np.array([(4.7, 2.2), (6.3, 1.2), (6.35, 4.2), (5.9, 9.0), (4.9, 14.2)])
        for s in (.302, -.302):
            lijn(q, b, .16, .03, s + (.015 if s > 0 else .015), "gloss", GOLD)
        q.cyl((6.55, 0, 0), (6.55, 0, .30), .55, "steel", "#8f9aa0", 16)
        q.ball((6.55, .0, .55), .22, "glow", rgb("#ffb04a"), 10, 7)
        p.put(q, [(*M, 0)], a)
        c = M + 6.0 * np.array([math.cos(a), math.sin(a)])
        g.dozen.append((c[0] - .55, c[0] + .55, c[1] - .55, c[1] + .55, 0, 9.0, False))
    words(p, "RAKET 1", 0, R0 * .98 - 7.0 + .18, H + S * 4 + 1.0, 1.15, WIT, .12) if False else None
    g.doos(-4.9, 4.9, -11.9, -2.1, 0, H + S * 9)
    g.dozen[-1] = (-4.9, 4.9, -11.9, -2.1, 0, H + S * 9, False)
    g.dozen.append((-2.4, 2.4, -9.4, -4.6, 0, top + 4, False))
    g.lamp(0, .6 - 1.7, 2.8, 320., "#fff0d8")
    g.deuren = [(0., -1.7, 1.8, 0.)]
    g.grond = [ringvorm(R0 + .1, N)]
    return g.klaar()


def slank():
    """Wood and green: floors of timber that jump in and out like drawers, a birch or a pine on every one of them."""
    w = d = 13.9
    g = Gebouw("Slank", w, d, 812)
    p, rng = g.p, g.rng
    H, S, n = 4.8, 3.3, 17
    hout, donker = "#b9804e", "#6d4a30"
    o = blokvorm(w, d)
    g.ring(o, 0, H, lambda i, L: [lobby("HET BOSHUIS", donker, 2.2)] if i == 0 else [glasvak(donker, hout, "kantoor", n=2, band=.4)] * 3)
    strook(p, o, [(0, -.3), (.35, -.26), (.35, .16), (0, .2)], "wood", hout, z=H)
    p.plate(o, (), H + .1, .3, "wood", tone(hout, .9))
    raam_ = glasvak(donker, hout, "kamer", n=2, band=.30, vinuit=.12)
    lat = blind("wood", hout)
    m = np.array([0, -d / 2])
    z = H + .1
    for e in range(n):
        # every floor a drawer, pushed a little to one side
        dx, dy = [(-.7, .7), (.7, .5), (.6, -.6), (-.6, -.5)][e % 4]
        k = w / 2 - 1.55
        q = np.array([(-k, k), (k, k), (k, -k), (-k, -k)]) + m + [dx, dy]
        lip = np.array([(-w / 2 + .1, d / 2 - .1), (w / 2 - .1, d / 2 - .1), (w / 2 - .1, -d / 2 + .1), (-w / 2 + .1, -d / 2 + .1)]) + m
        if e:
            p.plate(lip, (), z + .06, .26, "wood", tone(hout, 1.06))
            glaswand(p, dij(lip, -.08), z + .06, .95, "#cfeaf0", donker, closed=True)
        g.ring(q, z + .06, S - .20, lambda i, L: [raam_, raam_, (lat, 1.2)] if (i + e) % 2 else [(lat, 1.2), raam_, raam_], soorten=4)
        for s in (-1, 1):                                    # the posts that carry the next floor
            for t in (-1, 1):
                p.box(s * (w / 2 - .32) - .11, s * (w / 2 - .32) + .11, m[1] + t * (d / 2 - .32) - .11, m[1] + t * (d / 2 - .32) + .11, z + .06, z + S - .18, "wood", donker, .02)
        # a tree and bushes where the drawer leaves room
        c = m + [-np.sign(dx) * (w / 2 - .95), np.sign(dy) * -1. * (d / 2 - 1.2) if e % 2 else (d / 2 - 1.1)]
        boompje(p, float(c[0]), float(c[1]), z + .06, .62, 1.25, rng, LOOF[e % len(LOOF)])
        for _ in range(2):
            a = rng.uniform(-w / 2 + 1.4, w / 2 - 1.4)
            groen(p, (a - .8, -.42, z + .1), (a + .8, .12, z + .75), 60, rng, .18, droop=.5)
            bloesem(p, (a - .8, -.3, z + .3), (a + .8, .12, z + .8), 8, rng, COLS[int(rng.integers(0, 4))], 1.5)
        z += S
    # the top: a wood with a hut and lights
    p.plate(lip, (), z + .06, .26, "wood", hout)
    glaswand(p, dij(lip, -.08), z + .06, 1.05, "#cfeaf0", donker, closed=True)
    for k in range(6):
        a = k * PI / 3 + .3
        boompje(p, float(m[0] + 4.6 * math.cos(a)), float(m[1] + 4.6 * math.sin(a)), z + .06, .9, 2.0 + .7 * (k % 3), rng, LOOF[k % len(LOOF)])
    p.box(-1.7, 1.7, m[1] - 1.7, m[1] + 1.7, z + .06, z + 2.6, "wood", hout, .03)
    for s in (-1, 1):
        vlak(p, [(s * 2.2, m[1] + 2.1, z + 2.45), (0, m[1] + 2.1, z + 4.0), (0, m[1] - 2.1, z + 4.0), (s * 2.2, m[1] - 2.1, z + 2.45)], np.array([0, m[1], z]), "wood", donker)
    p.box(-.45, .45, m[1] + 1.70, m[1] + 1.76, z + .1, z + 2.0, "gloss", "#3f9a5a", .02)
    garland(p, (-w / 2 + .3, -.5, z + 2.6), (w / 2 - .3, -.5, z + 2.6), .6, .2, ("#ffdca0", "#ffb0d0", "#a8ecff"), .07)
    g.doos(-w / 2, w / 2, -d, 0, H + .1)
    g.doos(-w / 2 + .3, w / 2 - .3, -d + .3, -.3, z + .06)
    g.lamp(0, 1.0, 2.8, 320., "#ffe2b0")
    g.top = (0., -2.4, z + .06, 2.2)
    return g.klaar()


def regen():
    """Glass in seven colours from red at the foot to violet at the top, white ribs, and a sun on the roof."""
    w = d = 13.8
    g = Gebouw("Regen", w, d, 813)
    p, rng = g.p, g.rng
    H, S, n = 4.8, 3.35, 21
    kl = ("#ff4a4a", "#ff8f2e", "#ffd23f", "#5fc86a", "#36b6d8", "#4f78e0", "#a066dc")
    v = rond(blokvorm(w - .6, d - .6) - [0, .3], 2.2, n=3)
    o = blokvorm(w, d)
    g.ring(o, 0, H, lambda i, L: [lobby("DE REGENBOOG", "#4f78e0", 2.2)] if i == 0 else [glasvak(WIT, "#36b6d8", "kantoor", n=2, band=.4)] * 3)
    strook(p, o, [(0, -.3), (.35, -.26), (.35, .16), (0, .2)], "gloss", WIT, z=H)
    p.plate(o, (), H + .1, .3, "stone", "#d8d2c4")
    m = np.array([0, -d / 2])
    z = H + .1
    for e in range(n):
        c = kl[min(6, e * 7 // n)]
        # it narrows a little at the waist and turns outward at the top
        f = 1. - .10 * math.sin(e / (n - 1) * PI)
        q = (v - m) * f + m
        g.ring(q, z, S, lambda i, L: [glasvak(WIT, c, "kantoor", n=1, band=.30, vinuit=.05)] if L < 2 else [glasvak(tone(c, 1.15), c, "kantoor", tint=tuple(.45 + .75 * v_ for v_ in rgb(c)[:3]), n=2, band=.62, vinuit=.10)] * 2, soorten=4)
        strook(p, q, [(0, -1.02), (.20, -.96), (.26, -.10), (.20, .14), (0, .16)], "gloss", c, z=z + S)
        strook(p, q, [(.24, -.62), (.275, -.60), (.275, -.50), (.24, -.48)], "glowpaint", rgb(tone(c, 1.25), .7), z=z + S)
        z += S
    p.plate(v, (), z + .1, .4, "stone", "#d8d2c4")
    glaswand(p, dij(v, -.15), z + .1, 1.0, "#cfeaf0", WIT, closed=True)
    # the sun: a disc with rays that shines after dark, and a cloud at its foot
    p.cyl((*m, z), (*m, z + 2.2), .3, "gloss", WIT, 14)
    q = Part()
    q.lathe([(0, -.35), (2.0, -.30), (2.15, 0), (2.0, .30), (0, .35)], "glowpaint", rgb("#ffcf3f", .6), 40, hard=40)
    for k in range(12):
        a = k * PI / 6
        a0 = np.array([math.cos(a), math.sin(a), 0])
        q.cyl(a0 * 2.45, a0 * (3.6 if k % 2 else 3.2), .20, "glowpaint", rgb("#ffa62e", .6), 10, r2=.05)
    p.put(q, [(*m, z + 5.2)], R=STAND)
    for s in (-1, 1):
        gezicht = np.array([m[0], m[1] + s * .36, z + 5.2])
        for t in (-1, 1):
            p.ball(gezicht + [t * .62, 0, .35], .16, "gloss", "#3a2a1c", 10, 7)
        p.pipe(curve([gezicht + [-.8, 0, -.35], gezicht + [-.3, s * .02, -.75], gezicht + [.3, s * .02, -.75], gezicht + [.8, 0, -.35]], 10), .07, "gloss", "#3a2a1c", 7)
    for x, y, r in ((-2.4, .3, .95), (-1.2, .8, 1.2), (.2, .9, 1.35), (1.6, .6, 1.15), (2.6, .2, .85)):
        p.ball((m[0] + x, m[1] + y, z + .1 + r * .7), r, "glowpaint", rgb("#ffffff", .15), 18, 12)
        p.ball((m[0] + x, m[1] - y, z + .1 + r * .7), r * .95, "glowpaint", rgb("#ffffff", .15), 18, 12)
    g.doos(-w / 2, w / 2, -d, 0, H + .1)
    g.doos(-w / 2 + .5, w / 2 - .5, -d + .5, -.6, z + .1)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8")
    return g.klaar()


def lijst():
    return [("Raket", raket), ("Slank", slank), ("Regen", regen)]
