"""Homes and offices of the new city: a wave, a stack of coloured blocks, a staircase with a slide, a round corner, fins of wood
and a row with roof terraces."""
from bouw import *
from torens import lobby
from oever import goot, glij, liftbaan


def golf():
    """The wave: nine floors whose balconies swell and shrink like the sea, with a surfer on the roof."""
    w, d = 31.4, 14.9
    g = Gebouw("Golf", w, d, 101)
    p, rng = g.p, g.rng
    H, S, n = 4.8, 3.3, 8
    in_ = 2.6                                              # the wall lies behind the balconies
    o = rechthoek(-w / 2, w / 2, -in_, -d)
    wit, fr = "#f6f8f8", "#2f5f6f"
    zee = ("#1f7fa8", "#2f96b8", "#45adc4", "#63c2cc", "#86d3d2", "#a8e2d8", "#c8eee2", "#e4f7ee")
    A = pui(5, "SURFSHOP", "#2f96b8", "#1a566c", "#f6f8f8", "#ffc52e", "#ffffff")
    B = pui(11, "SMOOTHIES", "#ff8a5a", "#a84a2a", "#f6f8f8", "#ff7fa8", "#ffffff")
    g.ring(o, 0, H, lambda i, L: [A, (lobby("DE GOLF", "#1a566c", 2.2), 7.0), B] if i == 0 else [raamvak("stuc", wit, 1.6, 1.0, 3.4, soort="strak", lintel=None, frame=fr)] * max(1, int(L / 3.4)))
    ra = raamvak("stuc", wit, 3.1, .1, 2.75, soort="strak", lintel=None, sill=None, frame=fr, kans=.55)
    rb = raamvak("stuc", "#dff0f0", 2.4, .1, 2.75, soort="strak", lintel=None, sill=None, frame=fr, kans=.55)
    zr = raamvak("stuc", wit, 1.7, .8, 2.6, soort="strak", lintel=None, sill=None, frame=fr)
    x = np.linspace(-w / 2, w / 2, 41)
    for e in range(n + 1):
        z = H + S * e
        f = 1.25 + .95 * np.sin(x * .42 + e * .62) + .25 * np.sin(x * .9 - e * .5)
        rand = np.column_stack([x, -in_ + .35 + f * 1.0])
        rand[:, 1] = np.minimum(rand[:, 1], -.04)
        p.plate(np.vstack([rand, [(w / 2, -in_ - .1), (-w / 2, -in_ - .1)]]), (), z + .08, .30, "stuc", WHITE)
        # and on, over the whole house: it ended behind the balconies, and between every two floors a slit of 30 cm stood open in the sides and the back
        p.plate(rechthoek(-w / 2 - .03, w / 2 + .03, -in_ - .1, -d - .03), (), z + (.08 if e < n else .05), .30 if e < n else .27, "stuc", WHITE)
        strook(p, rand, [(0, -.24), (.07, -.20), (.07, .06), (0, .10)], "gloss", zee[min(7, e)], False, z=z, smooth=60)
        if e == n:
            break
        glaswand(p, np.vstack([[(-w / 2 + .03, -in_)], rand + [0, -.08], [(w / 2 - .03, -in_)]]), z + .08, 1.0, "#a8dce2", "#ffffff")
        g.ring(o, z + .08, S - .3, lambda i, L: [ra, rb] * 4 if i == 0 else [zr] * max(1, int(L / 3.2)))
        for k in range(8):                                 # walls between the homes, and their things
            u = -w / 2 + w * (k + .5) / 8
            y = float(np.interp(u, x, rand[:, 1]))
            if y + in_ > 1.2:
                spullen(p, u - 1.6, u + 1.6, -in_ + .15, y - .15, z + .08, rng, .9)
            if k:
                u0 = -w / 2 + w * k / 8
                y0 = float(np.interp(u0, x, rand[:, 1]))
                p.box(u0 - .05, u0 + .05, -in_, min(-in_ + 1.5, y0 - .1), z + .08, z + S - .25, "stuc", zee[min(7, e)], 0)
    z = H + S * n
    dakrand(p, rechthoek(-w / 2 + .2, w / 2 - .2, -in_ - .1, -d + .1), z + .05, .8, "stuc", WHITE)
    p.box(-4, 4, -11.5, -6.5, z, z + 3.0, "stuc", zee[1], .08)
    zonnepanelen(p, 5.0, 14.6, -13.6, -5.4, z + .12, 4)
    dakterras(p, -14.6, -5.4, -11.0, -3.6, z + .1, rng, 2)
    # a wave of glass and a surfer
    q = Part()
    pts = buig([(-5.0, 0, 0), (-2.8, 0, .5), (-.6, 0, 2.0), (1.0, 0, 3.4), (2.9, 0, 3.6), (3.9, 0, 2.6), (3.3, 0, 1.9)], 30)
    for k, c in enumerate(("#1f7fa8", "#2f96b8", "#45adc4", "#86d3d2", "#e4f7ee")):
        t = pts + np.array([-.35 * k, 0, .30 * k]) * np.linspace(0, 1, 30)[:, None]
        q.sweep(t, rect(-.5 - .04 * k, .5 + .04 * k, -.17, .17), "gloss", c, up=(0, 0, 1), scale=np.linspace(1.6, .7, 30))
    p.put(q, [(0, -8.6, z + 3.0)], 0, 1.05)
    q = Part()
    ell(q, (0, 0, 0), (1.15, .30, .07), "#ffd23f", "gloss", 20, 7)
    for s in (-.4, .4):
        q.pipe(curve([(s, 0, .05), (s * 1.2, .06, .45), (s * .35, 0, .85)], 8), .09, "gloss", "#c98a5a", 8)
    ell(q, (0, 0, 1.15), (.17, .15, .36), "#e8362f", "fabric", 12, 8)
    ell(q, (.05, 0, 1.68), (.15, .15, .18), "#c98a5a", "gloss", 12, 8)
    ell(q, (.0, 0, 1.76), (.18, .17, .14), "#ffd98a", "fabric", 12, 7)
    q.pipe(curve([(.1, 0, 1.35), (.5, .1, 1.35), (.85, .1, 1.55)], 7), .055, "gloss", "#c98a5a", 7)
    q.pipe(curve([(-.1, 0, 1.35), (-.5, -.1, 1.30), (-.85, -.05, 1.25)], 7), .055, "gloss", "#c98a5a", 7)
    p.put(q, [(-1.4, -8.6, z + 5.1)], R=roty(-.55) * 1.25)
    g.doos(-w / 2, w / 2, -d, -in_ + .2, z + .9)
    g.doos(-w / 2, w / 2, -in_ - .1, -.7, z + .2, H - .3)
    g.lamp(0, -1.0, 2.8, 320., "#fff0d8")
    for x_ in (-11, 11):
        g.lamp(x_, -1.0, 3.6, 260.)
    return g.klaar()


def kleur():
    """The stack: homes like coloured building blocks, pushed in and pulled out, with a crane's hook that still holds the last one."""
    w, d = 31.4, 14.9
    g = Gebouw("Kleur", w, d, 102)
    p, rng = g.p, g.rng
    H, S = 4.6, 3.5
    c_ = ("#e8453a", "#ff9a2e", "#ffcf3a", "#4fb86a", "#2f9fd8", "#7a62d8", "#f07fb0", "#f4f1e8")
    o = rechthoek(-w / 2, w / 2, -1.6, -d)
    gr = glasvak("#2f363c", "#50585e", "kantoor", n=2, band=.5)
    g.ring(o, 0, H, lambda i, L: [(pui(8, "SPEELGOED", "#e8453a", "#8a1f1a", "#fff6e6", "#ffcf3a", "#2f9fd8"), 9.0), (lobby("DE STAPEL", "#2f363c", 2.2), 6.6), gr, gr, (pui(4, "BOEKEN", "#2f9fd8", "#1a4f78", "#fff6e6", "#4fb86a", "#fff6e6"), 8.0)] if i == 0 else [gr] * max(1, int(L / 3.2)))
    p.box(-w / 2, w / 2, -d, -.05, H - .25, H, "concrete", "#c8cccd", .02)
    for x in np.linspace(-w / 2 + .4, w / 2 - .4, 6):      # columns under what hangs over
        if abs(x) > 3.4:
            p.cyl((x, -.6, 0), (x, -.6, H - .2), .20, "concrete", "#dfe3e4", 14)
    cols, rows = 7, 6
    b = w / cols
    laatst = None
    for e in range(rows):
        z = H + S * e
        j = 0
        while j < cols:
            br = 2 if (rng.random() < .30 and j < cols - 1) else 1
            if e == rows - 1 and j in (2, 3) or (e == rows - 1 and j + br > 2 and j < 2):
                if j in (2, 3):
                    j += 1
                    continue
                br = 1
            k = int(rng.integers(0, 8))
            if k == laatst:
                k = (k + 3) % 8
            laatst = k
            uit = float(rng.choice([-1.3, -.7, -.15, -.05]))
            x0, x1 = -w / 2 + b * j + .06, -w / 2 + b * (j + br) - .06
            col = c_[k]
            q = Part()
            W = x1 - x0
            # a block: a thick frame, set back glass, a balcony in half of them
            D_ = d + uit - .05
            q.box(-W / 2, W / 2, -D_, 0, 0, .22, "stuc", col, 0)
            q.box(-W / 2, W / 2, -D_, 0, S - .22, S - .04, "stuc", col, 0)
            for s in (-1, 1):
                q.box(s * W / 2, s * (W / 2 - .22), -D_, 0, .22, S - .22, "stuc", col, 0)
            diep = 1.35 if uit > -.5 else .30
            hh = S - .22
            ruit(q, -W / 2 + .22, W / 2 - .22, .22, hh, -diep, "kamerbreed" if W > 4 else None)
            achterglas(q, -W / 2 + .3, W / 2 - .3, .26, hh - .05, -diep, rng, .7)
            m = 2 * br
            for v in range(m + 1):
                x = -W / 2 + .22 + (W - .44) * v / m
                q.box(x - .04, x + .04, -diep, -diep + .09, .22, hh, "paint", WHITE, .008)
            q.box(-W / 2 + .22, W / 2 - .22, -diep, -diep + .09, hh - .08, hh, "paint", WHITE, .008)
            if diep > 1:
                q.box(-W / 2 + .2, W / 2 - .2, -.10, -.06, .26, 1.15, "darkglass", rgb("#cfe6ea"), 0)
                q.box(-W / 2 + .2, W / 2 - .2, -.12, -.04, 1.15, 1.20, "steel", "#e8edef", 0)
                spullen(q, -W / 2 + .35, W / 2 - .35, -diep + .15, -.2, .22, rng)
            zet(p, q, [((x0 + x1) / 2, uit, z)], 0., 0., rng)
            # what lies on top of a block that sticks out
            j += br
        # back wall of windows, sides
        zij = raamvak("stuc", c_[(e * 3) % 8], 1.5, .8, 2.7, soort="strak", lintel=None, sill=None, frame="#2f363c")
        g.wand((w / 2, -1.7), (w / 2, -d), z, S, [zij] * 4)
        g.wand((-w / 2, -d), (-w / 2, -1.7), z, S, [zij] * 4)
        g.wand((w / 2, -d), (-w / 2, -d), z, S, [zij] * 9)
    z = H + S * rows
    p.plate(rechthoek(-w / 2 + .1, w / 2 - .1, -1.7, -d + .05), (), z + .02, .1, "concrete", "#a8adae")
    p.plate(rechthoek(-w / 2 + b * 2, -w / 2 + b * 4, -1.7, -d + .05), (), z - S + .06, .1, "teak", WHITE)
    # the gap in the top row: a roof garden; the block that belongs there hangs from a yellow crane
    gx = -w / 2 + b * 3
    dakterras(p, gx - b + .3, gx + b - .3, -9.0, -2.4, z - S + .06, rng, 1)
    q = Part()
    q.box(-2.0, 2.0, -2.2, 2.2, 0, 3.2, "stuc", "#ff5f8f", .05)
    for y, s in ((2.2, 1), (-2.2, -1)):
        r_ = Part()
        ruit(r_, -1.5, 1.5, .5, 2.6, .02)
        for u in (-1.5, 0, 1.5):
            r_.box(u - .05, u + .05, 0, .09, .5, 2.6, "paint", WHITE, 0)
        r_.box(-1.55, 1.55, 0, .09, .42, .52, "paint", WHITE, 0)
        r_.box(-1.55, 1.55, 0, .09, 2.55, 2.65, "paint", WHITE, 0)
        zet(q, r_, [(0, y, 0)], 0. if s > 0 else PI, 0., rng)
    p.put(q, [(gx, -5.0, z + 3.4)], .16)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.cyl((gx + sx * 1.8, -5.0 + sy * 2.0, z + 6.6), (gx, -5.0, z + 9.4), .035, "steel", "#5a6268", 5)
    p.cyl((gx, -5.0, z + 9.3), (gx, -5.0, z + 13.6), .04, "steel", "#5a6268", 6)
    ell(p, (gx, -5.0, z + 9.5), (.22, .22, .32), "#ffcf3a", "gloss", 10, 7)
    kx = 6.8
    for s in (-1, 1):
        for t in (-1, 1):
            p.box(kx + s * .8 - .09, kx + s * .8 + .09, -8 + t * .8 - .09, -8 + t * .8 + .09, z, z + 13.4, "gloss", "#ffcf3a", 0)
    for k in range(7):
        a, b_ = z + k * 1.9, z + (k + 1) * 1.9
        for s in (-1, 1):
            v = 1 if k % 2 else -1
            p.cyl((kx - .8 * v, -8 + s * .8, a), (kx + .8 * v, -8 + s * .8, b_), .05, "gloss", "#ffcf3a", 5)
            p.cyl((kx + s * .8, -8 - .8 * v, a), (kx + s * .8, -8 + .8 * v, b_), .05, "gloss", "#ffcf3a", 5)
    p.box(kx - 1.0, kx + 1.0, -9, -7, z + 13.4, z + 13.7, "gloss", "#ffcf3a", .02)
    p.box(kx - 1.0, kx + .6, -6.9, -5.6, z + 12.6, z + 14.4, "gloss", "#ffcf3a", .06)
    ruit(p, kx - .8, kx + .4, z + 13.1, z + 14.2, -5.58)
    a, b_ = np.array([kx + 6.0, -7.4, z + 14.4]), np.array([gx - 1.4, -4.8, z + 14.0])
    for s in (-.45, .45):
        p.cyl(a + [0, s, 0], b_ + [0, s, 0], .07, "gloss", "#ffcf3a", 6)
    p.cyl(a + [0, 0, .9], b_ + [0, 0, .7], .07, "gloss", "#ffcf3a", 6)
    for t in np.linspace(0, 1, 16):
        c = a + (b_ - a) * t
        for s in (-.45, .45):
            p.cyl(c + [0, s, 0], c + (b_ - a) / 30 + [0, 0, .85], .035, "gloss", "#ffcf3a", 4)
    p.box(kx + 4.4, kx + 6.2, -8.2, -6.6, z + 12.9, z + 14.4, "concrete", "#8f979b", .05)
    for x in (12.0, 9.6):
        airco(p, x, -12, z + .02)
    g.doos(-w / 2, w / 2, -d, -1.6, H)
    g.doos(-w / 2, gx - b, -d, -.1, z, H - .3)
    g.doos(gx + b, w / 2, -d, -.1, z, H - .3)
    g.doos(gx - b - .1, gx + b + .1, -d, -.1, z - S + .1, H - .3)
    g.doos(gx - 2.2, gx + 2.2, -7.3, -2.7, z + 6.6, z + 3.4)
    g.lamp(-1.0, -.6, 3.0, 320., "#fff0d8")
    for x_ in (-11, 11):
        g.lamp(x_, .2, 3.4, 260.)
    return g.klaar()


def trap():
    """The staircase: every floor a step back with its own garden, and a red slide that winds all the way down."""
    w, d = 21.9, 14.4
    g = Gebouw("Trap", w, d, 103)
    p, rng = g.p, g.rng
    H, S = 4.4, 3.3
    mat, col, fr = "steenlicht", BRICKS["zand"], "#33403e"
    n = 6
    br = lambda e: w - 3.0 * max(0, e - 0)                 # the width of floor e; it steps back on the right
    ra = raamvak(mat, col, 2.0, .1, 2.8, soort="strak", lintel=None, sill=None, frame=fr, kans=.6, bloem=0)
    lo = loggia(mat, col, 1.35, fr, "hout", vol=.9, dicht=.16, plafond="#c98f56")
    zr = raamvak(mat, col, 1.5, .8, 2.7, soort="strak", lintel=None, sill=STONE, frame=fr, bloem=.2)
    o = blokvorm(w, d)
    g.ring(o, 0, H, lambda i, L: [(pui(16, "SPELLETJES", "#4f9a6a", "#2a5a3c", "#fff6e6", "#4fb86a", "#fff6e6"), 8.2), (lobby("DE TRAP", fr, 2.2), 6.4), (pui(13, "BAKKER", "#c98f56", "#7a4a26", "#fff6e6", "#ff9a2e", "#fff6e6"), 7.3)] if i == 0 else [zr] * max(1, int(L / 3)))
    for e in range(n):
        z = H + S * e
        x1 = -w / 2 + br(e)
        q = rechthoek(-w / 2, x1, 0, -d)
        k = max(1, int(round(br(e) / 3.7)))
        g.ring(q, z, S, lambda i, L: [(lo if (m + e) % 2 else ra) for m in range(k)] if i == 0 else [ra if i == 1 else zr] * max(1, int(L / 3.4)))
        strook(p, q, [(0, -.1), (.12, -.08), (.12, .12), (0, .14)], "stone", STONE, z=z)
        # the garden on the step
        x2 = -w / 2 + br(e + 1) if e < n - 1 else -w / 2
        zt = z + S
        p.plate(rechthoek(x2 - .2, x1, 0, -d), (), zt + .08, .24, "teak", WHITE)
        p.box(x1 - .22, x1 + .04, -d, 0, zt + .05, zt + .55, mat, col, .02)
        for y in (0.04, -d - .04):
            p.box(x2 - .2, x1, *sorted((y, y - math.copysign(.24, y))), zt + .05, zt + .55, mat, col, .02)
        # the glass is open where the slide goes over the edge (and up on the roof where the lift arrives)
        for r_ in ([[(x2, -.10), (x1 - .10, -.10), (x1 - .10, -1.45)]] if 0 < e < n - 1 else [[(x2, -.10), (x1 - 2.4, -.10)], [(x1 - .10, -.10), (x1 - .10, -d + .1), (x2, -d + .1)]] if e == 0 else [[(x2, -.10), (-7.35, -.10)]]):
            glaswand(p, r_, zt + .5, .55)
        if e:
            glaswand(p, [(x1 - .10, -3.35), (x1 - .10, -d + .1), (x2, -d + .1)], zt + .5, .55)
        if e < n - 1:
            groen(p, (x1 - .75, -d + .4, zt + .1), (x1 - .2, -4.6, zt + 1.1), 420, rng, .2)
            bloesem(p, (x1 - .75, -d + .4, zt + .5), (x1 - .2, -4.6, zt + 1.15), 40, rng, COLS[e % 4], 1.5)
            m = (x1 + x2) / 2
            kk = e % 4
            if kk == 0:
                p.put(parasol("#ff7fa8", "#fff6e2", 1.1, 2.2), [(m - .1, -9, zt + .08)])
                p.put(chair("#ffffff"), [(m - .4, -8.1, zt + .08), (m - .4, -9.9, zt + .08)], [0, PI])
            elif kk == 1:
                boompje(p, m - .2, -8.4, zt + .08, 1.0, 1.7, rng, LOOF[1])
                boompje(p, m - .2, -12.0, zt + .08, .9, 1.5, rng, LOOF[2])
            elif kk == 2:                                  # a paddling pool with a duck
                p.lathe([(1.0, 0), (1.12, .16), (1.0, .32), (.88, .16), (1.0, 0)], "gloss", "#ff9a2e", 24, (m - .2, -9, zt + .08), 80)
                p.lathe([(.95, .22), (0, .22)], "glow", rgb("#5fd4ea", .25), 24, (m - .2, -9, zt + .08))
                ell(p, (m, -8.8, zt + .42), (.2, .15, .13), "#ffd23f", "gloss", 12, 7)
                p.ball((m + .14, -8.8, zt + .60), .10, "gloss", "#ffd23f", 10, 7)
            else:
                boompje(p, m - .1, -11, zt + .08, .9, 1.4, rng, LOOF[0])
                p.put(table(.4), [(m - .2, -8, zt + .08)])
                p.put(chair("#36a6c8"), [(m - .9, -8, zt + .08), (m + .5, -8, zt + .08)], [PI / 2, -PI / 2])
        else:
            p.box(-w / 2 + .6, -w / 2 + 4.2, -11, -6, zt, zt + 2.6, mat, col, .04)
            vlaggetje(p, -w / 2 + 1.2, -3, zt + .08, 3.4, ("#e8453a", "#ffcf3a", "#4fb86a"), 1.6)
            airco(p, -w / 2 + 2.4, -12.6, zt + .1)
    # the slide goes down over the steps, turns round to the front and ends on the pavement, beside the lift
    dek = lambda e: H + S * (e + 1) + .08
    P = [(-7.9, -2.4, dek(n - 1) + 1.22), (-6.9, -2.4, dek(n - 1) + 1.12)]
    for e in range(n - 1, 0, -1):
        P.append((-w / 2 + br(e), -2.4 + (.28 if e % 2 else -.28), dek(e) + .62))
    P += [(9.45, -1.75, 10.15), (9.95, -.1, 9.15), (9.2, 1.55, 8.3), (7.5, 2.3, 7.15), (4.8, 2.38, 5.1), (1.5, 2.38, 2.8), (-.7, 2.38, 1.25), (-1.9, 2.38, .52), (-2.9, 2.38, .22)]
    l = buig(P, 110)
    def grond(x, y):
        return max([dek(e) for e in range(n) if x < -w / 2 + br(e) + .2] + [0.]) if y < .3 else 0.
    goot(p, l, grond=grond)
    glij(g, l, 30)
    z = dek(n - 1)
    for k in range(4):                                     # little steps up to it
        p.box(-9.35 + k * .3, -7.95, -3.1, -1.7, z + .28 * k, z + .28 * (k + 1), "gloss", ("#ffcf3a", "#4fc0c8")[k % 2], .02)
        g.doos(-9.35 + k * .3, -7.95, -3.1, -1.7, z + .28 * (k + 1), z, True)
    # the glass lift, with a landing over the edge of the roof and one step down
    liftbaan(g, -5.75, 1.95, z + .62, -.85)
    p.box(-7.2, -4.3, -1.35, -.85, z - .02, z + .31, "gloss", "#ffcf3a", .02)
    g.doos(-7.2, -4.3, -1.35, -.85, z + .31, z, True)
    for q_ in (-7.25, -4.25):
        glaswand(p, [(q_, -.85), (q_, .55)] if q_ < -5 else [(q_, .55), (q_, -.85)], z + .62, .95)
    g.doos(-w / 2, w / 2, -d, 0, H + S)
    for e in range(1, n):
        g.doos(-w / 2, -w / 2 + br(e), -d, 0, H + S * (e + 1) + .08)
    g.lamp(1.3, 1.0, 2.8, 320., "#fff0d8")
    return g.klaar()


def bocht():
    """The round corner: warm brick, windows like portholes and a green roof with sheep."""
    w, d = 15.4, 13.9
    g = Gebouw("Bocht", w, d, 104)
    p, rng = g.p, g.rng
    H, S, n = 4.5, 3.3, 5
    mat, col, fr = "steenlicht", BRICKS["roze"], "#2f4a52"
    o = rond(blokvorm(w, d), [4.6, 4.6, 1.0, 1.0], n=8)
    kort = lambda L: L < 1.3
    g.ring(o, 0, H, lambda i, L: [glasvak(fr, "#c97a5a", "kantoor", n=1, band=.5)] if kort(L) else [lobby("DE BOCHT", fr, 2.0)] if o[i][1] > -.1 and L > 5 else [raamvak(mat, col, 1.7, 1.0, 3.3, soort="strak", lintel=None, frame=fr)] * max(1, int(L / 3.1)))

    def patrijs(q, b, h, r):
        R = 1.05
        slab(q, b, h, mat, col, [circle(0, h * .5, R, 28)])
        q.quad((0, -.20, h * .5), RIGHT, UP, 2 * R, 2 * R, "kamer", (0, 0, 1, 1), rgb(WHITE, float(r.random())))
        c = circle(0, h * .5, R, 32)
        lijn(q, np.vstack([c, c[:1]]), .16, .32, .09, "gloss", WHITE)
        q.box(-.03, .03, -.18, -.08, h * .5 - R, h * .5 + R, "paint", WHITE, 0)
        if r.random() < .6:
            ell(q, (r.uniform(-.4, .4), -.12, h * .5 - .62), (.17, .08, .15), "#d8703a", "gloss", 12, 7)
            groen(q, (-.5, -.16, h * .5 - .55), (.5, -.02, h * .5 + .1), 40, r, .16)
    ba = balkon(mat, col, 1.2, "glas", 2.2, WHITE, 2.7, None, WHITE, vol=1., soortraam="strak", consoles=False)
    ro = raamvak(mat, col, .72, .5, 2.7, soort="strak", lintel=None, sill=None, frame=fr, kans=.25)
    zr = raamvak(mat, col, 1.7, .8, 2.7, soort="strak", lintel=None, sill=WHITE, frame=fr, bloem=.3)
    for e in range(n):
        g.ring(o, H + S * e, S, lambda i, L: [ro] if kort(L) else [[patrijs, ba], [ba, patrijs]][e % 2] if o[i][1] > -.1 and L > 5 else [zr if (m + e) % 2 else patrijs for m in range(max(1, int(L / 3.1)))])
        strook(p, o, [(0, 0), (.10, .02), (.10, .16), (0, .18)], "stone", WHITE, z=H + S * e - .06)
    z = H + S * n
    kroon(p, o, z, .6, .4, WHITE, False)
    p.plate(dij(o, -.3), (), z + .35, .2, "turf", "#6fa84a")
    leuning(p, dij(o, -.1), z + .6, .8, WHITE, True, .3)
    groen(p, (-6.4, -12.4, z + .3), (6.4, -1.4, z + .62), 900, rng, .16, ("#6fa84a", "#8fc05a", "#5c9a38"))
    for x, y, a in ((-3.2, -4.2, .4), (1.6, -8.2, 2.2), (3.6, -3.8, -1.0)):
        q = Part()
        for k in range(26):
            u = rng.normal(0, 1, 3)
            u /= np.linalg.norm(u)
            ell(q, u * [.42, .26, .24] + [0, 0, .72], (.17, .17, .16), "#f6f3ea", "fabric", 8, 5)
        ell(q, (.62, 0, .86), (.20, .13, .17), "#2f2a28", "gloss", 12, 8)
        ell(q, (.52, 0, 1.03), (.16, .14, .09), "#f6f3ea", "fabric", 9, 6)
        for s in (-1, 1):
            ell(q, (.55, s * .17, .93), (.04, .11, .05), "#2f2a28", "gloss", 8, 5)
            ell(q, (.75, s * .08, .92), (.025, .02, .03), WHITE, "gloss", 6, 4)
            for t in (-.26, .26):
                q.cyl((t, s * .14, 0), (t, s * .14, .55), .05, "gloss", "#2f2a28", 7)
        p.put(q, [(x, y, z + .35)], a, 1.15)
    p.box(-6.0, -3.2, -12.2, -9.2, z, z + 2.4, mat, col, .05)
    boompje(p, 4.2, -10.6, z + .35, 1.4, 1.9, rng, LOOF[1], .1)
    g.doos(-w / 2 + 1.35, w / 2 - 1.35, -d, 0, z + .6)
    g.doos(-w / 2, w / 2, -d, -4.0, z + .6)
    g.lamp(0, 1.0, 2.8, 320., "#fff0d8")
    return g.klaar()


def vin():
    """The harp: an office behind tall wooden fins that open and close like a fan, with a hall of plants in the middle."""
    w, d = 30.9, 21.9
    g = Gebouw("Vin", w, d, 105)
    p, rng = g.p, g.rng
    H, S, n = 5.4, 3.7, 8
    hout, dk, wit = "#c98f56", "#26363e", "#f2f4f3"
    o = dij(blokvorm(w, d), -.8)
    gl = glasvak(dk, "#4f6a72", "kantoor", n=2, band=.45, vinuit=.02)
    hb = 6.4
    g.ring(o, 0, H, lambda i, L: [gl, gl, gl, (lobby("DE HARP", dk, 2.6, 4.6), hb), gl, gl, gl] if i == 0 else [gl] * max(1, int(L / 3.4)))
    for e in range(n):
        g.ring(o, H + S * e, S, lambda i, L: [gl, gl, gl, (None, hb), gl, gl, gl] if i == 0 else [gl] * max(1, int(L / 3.4)))
        strook(p, o, [(0, -.12), (.8, -.10), (.8, .12), (0, .14)], "paint", wit, z=H + S * e)
    z = H + S * n
    # the garden hall: open floors with trees, behind one great pane
    for e in range(n):
        zz = H + S * e
        p.box(-hb / 2, hb / 2, -6.0, -5.9, zz, zz + S, "stuc", "#dfe9e2", 0)
        if e % 2 == 0:
            p.box(-hb / 2, hb / 2, -5.9, -1.4, zz - .2, zz, "paint", wit, 0)
            glaswand(p, [(-hb / 2, -1.45), (hb / 2, -1.45)], zz, .95)
            boompje(p, float(rng.uniform(-1.8, 1.8)), -3.2, zz, 1.25, 2.6, rng, LOOF[e // 2 % 3], .09)
            plantenbak(p, -hb / 2 + .2, hb / 2 - .2, -1.75, -1.5, zz, .3, rng, hout, .5)
            p.box(-hb / 2 + .4, hb / 2 - .4, -5.4, -1.8, zz + S * 2 - .30, zz + S * 2 - .24, "glow", rgb("#fff2d0", .7), 0)
            mens(p, float(rng.uniform(-2.4, 2.4)), -2.1, zz + .55, rng, e == 2)
    for s in (-1, 1):
        p.box(s * hb / 2, s * (hb / 2 + .2), -6.0, -.5, H, z, "paint", wit, 0)
    for k in range(5):
        x = -hb / 2 + hb * k / 4
        p.box(x - .04, x + .04, -.95, -.78, H, z, "paint", wit, 0)
    for zz in np.arange(H, z + .1, S * 2):
        p.box(-hb / 2, hb / 2, -.95, -.78, zz - .06, zz + .06, "paint", wit, 0)
    p.box(-hb / 2, hb / 2, -6.0, -.8, z - .1, z, "darkglass", rgb("#cfe6ea"), 0)
    # the fins: their depth and slant run in a wave along the front
    fin = Part().box(-.05, .05, 0, 1, 0, 1, "wood", hout, 0)
    m = 58
    for i, (a, b) in enumerate(((o[0], o[1]), (o[1], o[2]), (o[3], o[0]))):
        L = np.linalg.norm(b - a)
        e_ = unit(b - a)
        nn = np.array([-e_[1], e_[0]])
        k_ = int(L / .52)
        for t in (np.arange(k_) + .5) / k_:
            x = L * t
            if i == 0 and abs(x - L / 2) < hb / 2 + .25:
                continue
            ph = (x / L) * 2 * PI * (1.5 if i == 0 else 1.0)
            uit = .42 + .30 * math.sin(ph)
            z0 = H + .3 + 1.4 * (1 + math.sin(ph * 1.0 + 1.2)) * .5
            z1 = z + .4 - 2.2 * (1 + math.sin(ph + 2.6)) * .5
            c = a + e_ * x + nn * .30
            p.put(fin, [(*c, z0)], math.atan2(e_[1], e_[0]) + .35 * math.sin(ph + .8), np.array([[1, uit, z1 - z0]]))
    strook(p, o, [(0, -.1), (.9, -.06), (.9, .26), (-.2, .30)], "paint", wit, z=z)
    p.plate(dij(o, -.1), (), z + .12, .2, "concrete", "#a0a8a8")
    p.box(-14.0, 14.0, -20.0, -13.0, z, z + 3.2, "paint", dk, .05)
    zonnepanelen(p, -14, 14, -12.6, -7.0, z + .12, 3)
    dakterras(p, -13.6, -4.4, -6.2, -1.6, z + .12, rng, 2)
    dakterras(p, 4.4, 13.6, -6.2, -1.6, z + .12, rng, 2)
    for x in (-10, -5, 0, 5, 10):
        airco(p, x, -16.4, z + 3.2, 0, 1.2)
    g.doos(-w / 2 + .5, w / 2 - .5, -d + .4, -.6, z + .3)
    g.lamp(0, 1.0, 2.8, 380., "#fff0d8")
    g.lamp(0, -2.6, H + S * 2, 700., "#fff2d0", .4)
    return g.klaar()


def rijhuis():
    """Three town houses of today side by side, each of its own colour, with a roof terrace, a tree in a tub and bicycles."""
    w, d = 18.9, 11.4
    g = Gebouw("Rijhuis", w, d, 106)
    p, rng = g.p, g.rng
    b = w / 3
    soort = [("steenlicht", BRICKS["donker"], "#ffcf3a", 3), ("stuc", "#f6f2e8", "#e8604a", 3), ("wood", "#c98f56", "#2f9f9a", 3)]
    H = 3.3
    for k, (mat, col, acc, n) in enumerate(soort):
        x0 = -w / 2 + b * k
        m = x0 + b / 2
        q = Part()
        s = 1 if k != 1 else -1
        fr = "#2c3338"
        # below: a coloured door in a recess, a tall window
        dx = -s * b * .27
        slab(q, b, H, mat, col, [gat(dx - .95, dx + .95, .16, 2.75), gat(*sorted((s * .05, s * (b / 2 - .4))), .55, 2.75)])
        for u0, u1 in ((dx - .95, dx - .58), (dx + .58, dx + .95)):
            q.box(u0, u1, -1.15, -1.05, .16, 2.75, "paint", acc, 0)
        q.box(dx - .58, dx + .58, -1.15, -1.05, 2.56, 2.75, "paint", acc, 0)
        for t in (-1, 1):
            q.box(dx + t * .95, dx + t * 1.0, -1.1, -.3, .16, 2.75, "paint", acc, 0)
        q.box(dx - .95, dx + .95, -1.1, 0, 2.7, 2.75, "glow", rgb("#fff0d0", .6), 0)
        voordeur(q, dx, 1.16, .18, 2.56, tone(acc, .80), y=-1.08, licht=False, dubbel=False, trim=fr)
        q.box(dx - 1.1, dx + 1.1, -1.1, .55, 0, .16, "stone", "#c9c6bf", .02)
        words(q, str(12 + 2 * k), dx + s * .72, -1.03, 1.9, .42, WHITE, .04)
        raam(q, *sorted((s * .05, s * (b / 2 - .4))), .55, 2.75, frame=fr, soort="strak", sill=None, lintel=None, rng=rng)
        q.lathe([(0, 0), (.30, 0), (.38, .62), (.30, .62), (0, .56)], "gloss", acc, 18, (dx + s * 1.45, .45, 0))
        boompje(q, dx + s * 1.45, .45, .56, .62, .9, rng, LOOF[k])
        # first floor: a box window that sticks out
        z = H
        slab(q2 := Part(), b, H, mat, col, [gat(-b / 2 + .7, b / 2 - .7, .45, 2.75)])
        q2.box(-b / 2 + .5, b / 2 - .5, -.2, .85, .28, .45, "paint", fr, .02)
        q2.box(-b / 2 + .5, b / 2 - .5, -.2, .85, 2.75, 2.92, "paint", fr, .02)
        for t in (-1, 1):
            q2.box(t * (b / 2 - .5), t * (b / 2 - .66), -.2, .85, .45, 2.75, "paint", fr, .02)
        ruit(q2, -b / 2 + .66, b / 2 - .66, .45, 2.75, .70, "kamerbreed")
        achterglas(q2, -b / 2 + .7, b / 2 - .7, .47, 2.7, .70, rng, 1.)
        q2.box(-.04, .04, .68, .80, .45, 2.75, "paint", fr, 0)
        q.put(bak(q2), [(0, 0, z)])
        # second floor: a balcony or two windows
        z += H
        q3 = Part()
        if k == 1:
            balkon(mat, col, 1.1, "glas", 2.8, fr, 2.75, None, WHITE, vol=1.4, soortraam="strak", consoles=False, breed=5.0)(q3, b, H, rng)
        else:
            raamvak(mat, col, 1.6, .5, 2.75, n=2, tussen=.7, soort="strak", sill=None, lintel=None, frame=fr, bloem=1., kans=1.)(q3, b, H, rng)
        q.put(bak(q3), [(0, 0, z)])
        z += H
        # roof: set back room, terrace with somebody's things
        hh = z + (.0, .5, -.0)[k]
        q.box(-b / 2 + .02, b / 2 - .02, -.30, 0, z, hh + .55, mat, col, 0)
        q.box(-b / 2 - .0, b / 2 + .0, -.36, .06, hh + .55, hh + .65, "steel", "#3a4248", .01)
        q.box(-b / 2, b / 2, -d, -.3, z - .1, z + .08, "teak", WHITE, 0)
        q.box(-b / 2 + .4, b / 2 - .4, -d + .2, -5.4, z, z + 2.7, "wood" if k != 2 else "stuc", "#8a5a34" if k != 2 else "#f6f2e8", .02)
        ruit(q, -b / 2 + .9, b / 2 - .9, z + .2, z + 2.4, -5.38, "kamerbreed")
        q.box(-b / 2 + .1, b / 2 - .1, -d, -4.9, z + 2.7, z + 2.9, "paint", fr, .02)
        for t in (-1, 1):
            q.box(t * b / 2, t * (b / 2 - .12), -d, -.3, z, z + 1.3 if t < 2 else z, "wood", "#a8703c", 0)
        if k == 0:
            q.put(parasol("#ffcf3a", "#fff6e2", 1.3, 2.3), [(.6, -2.6, z + .08)])
            q.put(chair("#ffffff"), [(-.4, -2.4, z + .08), (1.6, -2.4, z + .08)], [PI / 2, -PI / 2])
        elif k == 1:                                       # a hot tub
            q.lathe([(1.0, 0), (1.05, .8), (.9, .8), (.9, .7), (0, .7)], "wood", "#a8703c", 20, (0, -2.7, z + .08))
            q.lathe([(.88, .74), (0, .74)], "glow", rgb("#6fd8e8", .4), 20, (0, -2.7, z + .08))
            mens(q, .3, -2.6, z + .55, rng, True, .95)
        else:                                              # a telescope and a tent
            q.lathe([(1.2, 0), (.05, 1.9), (0, 1.9)], "fabric", "#ff7fa8", 6, (.9, -3.0, z + .08), 20)
            for t in range(3):
                q.cyl((-1.6 + .4 * math.cos(t * 2.1), -1.7 + .4 * math.sin(t * 2.1), z + .08), (-1.6, -1.7, z + 1.1), .025, "wood", "#7a4a2a", 5)
            q.cyl((-1.9, -1.9, z + 1.0), (-1.2, -1.3, z + 1.55), .10, "gloss", WHITE, 10, .13)
        groen(q, (-b / 2 + .3, -.75, z + .3), (b / 2 - .3, -.32, z + 1.05), 170, rng, .2)
        bloesem(q, (-b / 2 + .3, -.7, z + .6), (b / 2 - .3, -.3, z + 1.1), 16, rng, COLS[k], 1.5)
        zonnepanelen(q, -b / 2 + .6, b / 2 - .6, -d + .3, -6.4, z + 2.9, 2)
        zet(p, q, [(m, (0., -.35, 0.)[k], 0)], 0., 0., rng)
        g.doos(x0, x0 + b, -d, (0., -.35, 0.)[k], z + .1)
        # back
        for e in range(n):
            g.wand((x0 + b, -d), (x0, -d), H * e, H, [raamvak(mat, col, 1.8, .7, 2.7, soort="strak", lintel=None, sill=None, frame=fr)] * 2)
        g.lamp(m - s * b * .27, -.4, 2.4, 160., "#fff0d0", .2)
    for x, a, b_, mat, col in ((w / 2, (w / 2, 0), (w / 2, -d), soort[2][0], soort[2][1]), (-w / 2, (-w / 2, -d), (-w / 2, 0), soort[0][0], soort[0][1])):
        for e in range(3):
            g.wand(a, b_, H * e, H, [blind(mat, col), raamvak(mat, col, 1.2, .8, 2.6, soort="strak", lintel=None, sill=None, frame="#2c3338"), blind(mat, col)])
    from diensten import fiets
    p.put(fiets("#e8362f"), [(-3.55, .55, 0)], .1)
    p.put(fiets("#2f8fd0"), [(2.95, .60, 0)], PI - .08)
    return g.klaar()


def lijst():
    return [("Golf", golf), ("Kleur", kleur), ("Trap", trap), ("Bocht", bocht), ("Vin", vin), ("Rijhuis", rijhuis)]
