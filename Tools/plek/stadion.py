"""The football stadium of Westhaven. The stands are made in pieces that the game puts side by side
(FIslandBuilder::Stadium in IslandPlek.inl): x along the pitch, y away from it with 0 at the front wall, z above the ground.
IslandPlek.inl knows where the seats are (ROWS below) and sets the supporters on them."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *

DARK_, MID, GLASSY = "#22262b", "#50565d", "#1d2f3a"
SEAT = Part().boxes([[-.22, .22, -.24, .20, .40, .45]], "gloss", WHITE, .02).boxes([[-.22, .22, .17, .215, .43, .86]], "gloss", WHITE, .02) \
    .boxes([[-.04, .04, .1, .3, .05, .41]], "steel", "#8d9499", 0)


def rows(part, w, y0, z0, n, deep, rise, seats, pitch, x0, stripe, floor=.0, back=True):
    """Steps of concrete with seats, and an aisle with half steps on the left side."""
    y = y0 + np.arange(n) * deep
    z = z0 + np.arange(n) * rise
    part.boxes(np.column_stack([np.full(n, -w / 2), np.full(n, w / 2), y, y + deep + .06, z - rise - .25, z]), "concrete", "#b9bbbb", 0)
    # the lip of every step, light, so the stand reads as steps from far away
    part.boxes(np.column_stack([np.full(n, x0 - .35), np.full(n, w / 2), y - .02, y + .04, z - .06, z + .005]), "paint", "#8f9496", 0)
    a = -w / 2
    part.boxes(np.column_stack([np.full(n, a + .08), np.full(n, x0 - .42), y - deep * .5, y + .02, z - rise - .1, z - rise * .5]), "concrete", "#c9cbca", 0)
    part.boxes(np.r_[np.column_stack([np.full(n, a + .08), np.full(n, x0 - .42), y - .03, y + .05, z - .05, z + .006]),
                     np.column_stack([np.full(n, a + .08), np.full(n, x0 - .42), y - deep * .5 - .03, y - deep * .5 + .05, z - rise * .5 - .05, z - rise * .5 + .006])], "paint", "#f2c21a", 0)
    X, J = np.meshgrid(x0 + np.arange(seats) * pitch, np.arange(n), indexing="ij")
    X, J = X.ravel(), J.ravel()
    dark = stripe(X, J)
    c = np.where(dark[:, None], rgb("#23262b")[None, :3], rgb("#f6f7f7")[None, :3])
    part.put(SEAT, np.column_stack([X, y[J] + .42, z[J]]), tint={"gloss": c})
    return part


def dakplaat(part, w, front, back, z0, z1, first):
    """The roof: two wide bands, black and white, with standing seams; a clear strip along the front."""
    z = lambda y: z0 + (z1 - z0) * (y - front) / (back - front)
    clear = front + 3.4
    for k, (a, b) in enumerate(((-w / 2, 0), (0, w / 2))):
        col = "#23262b" if (k + first) % 2 else "#f4f5f4"
        for ya, yb, m, c in ((clear, back, "paint", col), (front, clear - .08, "gloss", "#dcebf0")):
            P = np.array([(a, ya, z(ya)), (b, ya, z(ya)), (b, yb, z(yb)), (a, yb, z(yb))])
            lo = P - [0, 0, .16]
            V = np.r_[P, lo]
            part.add(m, V, [(0, 1, 2), (0, 2, 3)], None, None, rgb(c))
            part.add("paint", V, [(4, 6, 5), (4, 7, 6)], None, None, rgb("#eceeed"))
            part.add("paint", V, [(0, 5, 1), (0, 4, 5), (2, 6, 7), (2, 7, 3), (1, 5, 6), (1, 6, 2), (3, 7, 4), (3, 4, 0)], None, None, rgb("#d9dcdc"))
        n = int((b - a) / .5)
        for x in a + (np.arange(n) + .5) * (b - a) / n:
            part.cyl((x, clear + .05, z(clear + .05) + .02), (x, back, z(back) + .02), .035, "paint", tone(col, .82), 5, caps=False)
    # gutter and edge at the front: a white tube and a row of lamps under it
    part.box(-w / 2, w / 2, front - .14, front + .06, z0 - .42, z0 + .10, "paint", BLACK, .02)
    part.box(-w / 2, w / 2, front - .17, front - .14, z0 - .30, z0 - .22, "glow", "#eaf4ff", 0)
    return z


def spant(part, x, front, back, zf, zb, foot, r=.13):
    """One cantilever: from the back column to the front edge of the roof."""
    n = 9
    t = np.linspace(0, 1, n + 1)[:, None]
    top = np.array([x, back, zb - .30]) + (np.array([x, front, zf - .28]) - np.array([x, back, zb - .30])) * t
    low = np.array([x, back, zb - 4.4]) + (np.array([x, front + .5, zf - .75]) - np.array([x, back, zb - 4.4])) * t
    c = "#f1f3f3"
    part.cyls([top[0], low[0]], [top[-1], low[-1]], [r, r], "paint", c, 10)
    part.cyls(top[1:-1], low[1:-1], r * .55, "paint", c, 7)
    part.cyls(low[:-1], top[1:], r * .55, "paint", c, 7)
    part.cyl((x, back, foot), (x, back, zb - .2), r * 1.5, "paint", c, 12)


def gevel(part, w, y, h, kind):
    """The outside of a stand: a stone foot with doors or pictures, black steel with white fins above, a lit cornice."""
    part.box(-w / 2, w / 2, y - .5, y - .06, 0, h, "paint", DARK_, 0)
    part.box(-w / 2, w / 2, y - .06, y + .05, 0, .9, "stone", "#9aa0a3", .02)
    # corrugated cladding
    n = int(w / .4)
    x = -w / 2 + (np.arange(n) + .5) * w / n
    part.boxes(np.column_stack([x - .11, x + .11, np.full(n, y - .08), np.full(n, y + .02), np.full(n, 5.3), np.full(n, h - .5)]), "paint", "#2b3036", .02)
    # white fins, tall and short by turns
    f = np.arange(-w / 2 + w / 8, w / 2, w / 4)
    part.boxes(np.column_stack([f - .16, f + .16, np.full(4, y), np.full(4, y + .55), np.where(np.arange(4) % 2, 9.2, 5.3), np.full(4, h - .1)]), "paint", SNOWY, .03)
    part.boxes(np.column_stack([f - .05, f + .05, np.full(4, y + .55), np.full(4, y + .58), np.where(np.arange(4) % 2, 9.4, 5.5), np.full(4, h - .4)]), "glow", "#eaf4ff", 0)
    # canopy
    part.box(-w / 2, w / 2, y - .1, y + 1.5, 4.55, 4.85, "paint", SNOWY, .03)
    part.box(-w / 2, w / 2, y - .1, y + 1.4, 4.50, 4.55, "paint", "#c9cdce", 0)
    lx = np.arange(-w / 2 + 1.25, w / 2, 2.5)
    part.boxes(np.column_stack([lx - .3, lx + .3, np.full(len(lx), y + .8), np.full(len(lx), y + 1.1), np.full(len(lx), 4.46), np.full(len(lx), 4.50)]), "lamp", "#fff0cf", 0)
    part.box(-w / 2, w / 2, y - .3, y + .35, h - .35, h + .15, "paint", SNOWY, .04)
    # a strip of windows into the bars and rooms behind the stand
    m = max(2, int(w / 2.4))
    for i in range(m):
        xc = -w / 2 + (i + .5) * w / m
        if min(abs(xc - q) for q in f[::2]) < .5:
            continue
        part.quad((xc, y + .035, 7.2), RIGHT, UP, w / m - .5, 2.4, "kamer", col=rgb(WHITE, .1 * (i % 7)))
        for dx in (-1, 1):
            part.box(xc + dx * (w / m - .5) / 2 - .05, xc + dx * (w / m - .5) / 2 + .05, y, y + .09, 6.0, 8.4, "paint", SNOWY, 0)
        for z in (6.0, 8.4):
            part.box(xc - (w / m - .5) / 2, xc + (w / m - .5) / 2, y, y + .10, z - .06, z + .06, "paint", SNOWY, 0)
    if kind == 0:       # doors
        for i in (-1, 0, 1):
            xc = i * w / 3.4
            part.box(xc - 1.35, xc + 1.35, y - .02, y + .12, 0, 3.1, "paint", SNOWY, .03)
            for s in (-1, 1):
                part.quad((xc + s * .62, y + .13, 1.45), RIGHT, UP, 1.12, 2.5, "kamer", col=rgb(WHITE, .1 * (i + 2) + .3 * (s > 0)))
                part.cyl((xc + s * .14, y + .19, .9), (xc + s * .14, y + .19, 1.7), .025, "steel", "#d5d9db", 8)
            part.box(xc - 1.2, xc + 1.2, y + .1, y + .2, 3.2, 3.85, "paint", "#f2c21a", .03)
            voetbal(part, (xc, y + .2, 3.52), .24, 20, 10)
    else:               # a big painting between two lamps, and a bench under it
        part.box(-3.7, 3.7, y, y + .10, .95, 4.05, "paint", "#f2c21a", .03)
        part.quad((0, y + .115, 2.5), RIGHT, UP, 7.1, 2.84, "bord")
        for s in (-1, 1):
            part.box(s * 4.2 - .16, s * 4.2 + .16, y, y + .3, 2.2, 3.0, "lamp", "#fff0cf", .03)
        part.box(-1.4, 1.4, y + .5, y + .95, .42, .50, "wood", "#c98d4f", .02)
        part.boxes([[-1.2, -1.1, y + .55, y + .9, 0, .42], [1.1, 1.2, y + .55, y + .9, 0, .42]], "steel", "#6b7378", 0)


def balustrade(part, w, y, z, h=1.0):
    part.box(-w / 2, w / 2, y - .02, y + .02, z, z + h - .08, "darkglass", "#8fb4c4", 0)
    part.cyl((-w / 2, y, z + h), (w / 2, y, z + h), .04, "steel", "#e2e5e6", 10)


def reclame(part, w, n):
    """The boards along the pitch: pictures on a lit frame."""
    part.box(-w / 2, w / 2, 0, .32, 0, 1.24, "concrete", "#a9acab", .03)
    part.box(-w / 2, w / 2, -.10, .0, .05, 1.20, "paint", BLACK, .02)
    d = w / n
    for i in range(n):
        x = -w / 2 + (i + .5) * d
        part.quad((x, -.112, .63), -RIGHT, UP, d - .06, 1.04, "bord")
    part.box(-w / 2, w / 2, -.13, .34, 1.20, 1.27, "paint", SNOWY, .015)


def vak(first):
    """Ten metres of the long stands: two tiers, 24 rows deep."""
    p, w = Part(), 10.
    reclame(p, w, 4)
    p.box(-5, 5, .3, 1.45, .0, .30, "concrete", "#8f9392", 0)
    half = lambda X, J: ((X > 0) == bool(first))
    rows(p, w, 1.4, .75, 10, .95, .45, 14, .62, -3.49, half)
    # between the tiers: a dark hall with lit counters
    p.box(-5, 5, 11.6, 11.8, 4.6, 7.4, "paint", "#2a2622", 0)
    p.box(-5, 5, 10.9, 11.6, 4.5, 4.8, "concrete", "#a4a7a6", 0)
    for x, c in ((-2.4, "#e23a2e"), (2.4, "#f2b01e")):
        p.box(x - 1.5, x + 1.5, 11.42, 11.6, 4.8, 5.75, "wood", "#c98d4f", .02)
        p.box(x - 1.5, x + 1.5, 11.5, 11.6, 5.75, 6.75, "lamp", "#ffdf9e", 0)
        p.box(x - 1.6, x + 1.6, 11.2, 11.6, 6.7, 6.95, "paint", c, .03)
    # upper tier: a white face with a line of light
    p.box(-5, 5, 9.9, 10.3, 7.0, 8.55, "paint", BLACK, .02)
    p.box(-5, 5, 9.84, 9.9, 7.12, 7.24, "glow", "#ffffff", 0)
    p.box(-5, 5, 9.82, 9.92, 8.35, 8.6, "paint", SNOWY, .02)
    for i in range(5):
        c = SNOWY if (i + first) % 2 else "#2b3036"
        p.box(-4.95 + i * 2, -3.05 + i * 2, 9.86, 9.9, 7.3, 8.3, "paint", c, 0)
    p.box(-5, 5, 10.2, 11.9, 6.95, 7.3, "concrete", "#7d8181", 0)
    balustrade(p, w, 10.1, 8.55, .75)
    rows(p, w, 10.6, 7.9, 10, .95, .62, 14, .62, -3.49, half)
    p.box(-5, 5, 20.0, 20.2, 12.6, 17.2, "paint", "#3a4046", 0)
    n = np.arange(-4.4, 5, .8)
    p.boxes(np.column_stack([n - .05, n + .05, np.full(len(n), 19.92), np.full(len(n), 20.0), np.full(len(n), 13.9), np.full(len(n), 17.)]), "paint", "#5a6269", 0)
    dakplaat(p, w, -2.6, 22.9, 18.9, 20.5, first)
    spant(p, -5, -2.4, 20.6, 18.9, 20.35, 7.2)
    p.cyls([(-5, 2., 19.0), (-5, 9., 19.45), (-5, 16., 19.88)], [(5, 2., 19.0), (5, 9., 19.45), (5, 16., 19.88)], .07, "paint", "#f1f3f3", 7)
    for y, z in ((3.5, 18.75), (12.5, 19.3)):
        p.box(-3.2, 3.2, y - .12, y + .12, z - .1, z, "lamp", "#f4f8ff", 0)
        p.boxes([[-3.0, -2.95, y - .02, y + .02, z, z + .5], [2.95, 3.0, y - .02, y + .02, z, z + .5]], "steel", "#8d9499", 0)
    for x in (-2.5, 2.5):       # floodlights on the edge
        p.box(x - .5, x + .5, -2.95, -2.65, 18.35, 18.75, "paint", BLACK, .03)
        p.box(x - .42, x + .42, -2.99, -2.93, 18.4, 18.7, "glow", "#f4f8ff", 0)
    gevel(p, w, 22.9, 19.9, first)
    return p


def vakeind(deep, h, ramp):
    """The side of a stand. ramp: how far the low part runs."""
    p = Part()
    back = deep - .1
    upright_x(p, [(ramp, 0), (back, 0), (back, h), (ramp, h - (h - 18.9) * .7)], .0, .35, "paint", DARK_)
    upright_x(p, [(0, 0), (ramp, 0), (ramp, 6.8), (1.2, 2.0), (0, 1.9)], .0, .35, "paint", SNOWY)
    n = int((back - ramp) / 1.6)
    for i in range(n):
        y = ramp + (i + .5) * (back - ramp) / n
        for s in (-.04, .35):
            p.box(s, s + .04, y - .28, y + .28, 1.2, h - 1.6, "paint", SNOWY if i % 2 else "#33393f", .01)
    return p


def upright_x(part, outline, x, thick, mat, col):
    """A plate in the plane y-z, x to x+thick."""
    q = Part()
    q.plate(np.asarray(outline, float), (), thick, thick, mat, col)
    part.put(q, [(x, 0, 0)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))


def kop(first, outside=True):
    """Eleven metres of the stands behind the goals: one steep bank, 13 rows."""
    p, w = Part(), 11.
    reclame(p, w, 4)
    p.box(-w / 2, w / 2, .3, 1.45, 0, .30, "concrete", "#8f9392", 0)
    rows(p, w, 1.4, .75, 13, .95, .52, 15, .63, -4.0, lambda X, J: ((X > .4) == bool(first)))
    p.box(-w / 2, w / 2, 13.75, 13.95, 6.2, 18.6, "paint", "#2d3237", 0)
    n = np.arange(-w / 2 + .4, w / 2, .8)
    p.boxes(np.column_stack([n - .05, n + .05, np.full(len(n), 13.66), np.full(len(n), 13.76), np.full(len(n), 7.4), np.full(len(n), 18.)]), "paint", "#454d54", 0)
    dakplaat(p, w, -2.0, 14.9, 18.9, 20.3, first)
    spant(p, -w / 2, -1.8, 13.4, 18.9, 20.1, 14.)
    p.cyls([(-w / 2, 2., 19.0), (-w / 2, 8., 19.5)], [(w / 2, 2., 19.0), (w / 2, 8., 19.5)], .07, "paint", "#f1f3f3", 7)
    p.box(-3.2, 3.2, 4.4, 4.64, 18.75, 18.85, "lamp", "#f4f8ff", 0)
    if outside:
        gevel(p, w, 14.9, 19.7, first)
    return p


def schild(p, x, y, z, s):
    """The badge: a striped shield with a football and a gold star."""
    a = np.linspace(0, 1, 14)
    side = np.column_stack([1 - .93 * a ** 2.6, -a * 1.35])
    line = np.r_[[(-1, .85), (0, 1.0), (1, .85)], side, (side * [-1, 1])[::-1]]
    keep = [0]
    for i in range(1, len(line)):
        if np.linalg.norm(line[i] - line[keep[-1]]) > 1e-3:
            keep.append(i)
    line = line[keep][::-1]
    upright(p, line * s * 1.12 + [x, z], (), y, .35, "gloss", "#f2c21a")
    upright(p, line * s * 1.04 + [x, z], (), y + .06, .3, "gloss", BLACK)
    for i in (-2, 0, 2):
        w = s * .17
        c = np.array([(i * s * .29 - w, .80 * s), (i * s * .29 + w, .80 * s), (i * s * .29 + w, -(.62 if i else 1.12) * s), (i * s * .29 - w, -(.62 if i else 1.12) * s)])
        if i:
            c[2 if i > 0 else 3, 1] = -.42 * s
            c[2 if i < 0 else 3, 1] = -.74 * s
        upright(p, c + [x, z], (), y + .12, .1, "gloss", SNOWY)
    voetbal(p, (x, y + .1, z - .12 * s), s * .52, 40, 20)
    upright(p, ster(s * .42) + [x, z + 1.32 * s], (), y + .18, .4, "gloss", "#f2c21a")


def voorkant():
    """The west end, where he drives in: glass halls left and right of the gate, the name and the badge above it.
    y: 0 at the pitch side, 15 at the street."""
    p = Part()
    g, top, hz = 11., 21.4, 13.2
    # the block above the gate
    p.box(-44, 44, 14.4, 15.6, hz, top, "paint", BLACK, .05)
    p.box(-g, g, .4, 14.5, hz, 19.4, "paint", DARK_, .05)
    n = np.arange(-43.8, 44, .5)
    n = n[np.abs(n) > 5.4]
    p.boxes(np.column_stack([n - .12, n + .12, np.full(len(n), 15.56), np.full(len(n), 15.66), np.full(len(n), hz + .5), np.full(len(n), top - .5)]), "paint", "#262b30", .02)
    p.box(-44.2, 44.2, 14.2, 15.95, top - .1, top + .55, "paint", SNOWY, .05)
    p.box(-44.2, 44.2, 14.2, 15.95, hz - .25, hz + .15, "paint", SNOWY, .05)
    p.box(-44, 44, 15.95, 15.99, hz - .1, hz, "glow", "#ffffff", 0)
    words(p, "WESTHAVEN", -25.3, 15.72, 17.4, 7.6, "#ffffff", .45, "glowpaint", .75, 35.)
    words(p, "STADION", 25.3, 15.72, 17.4, 7.6, "#ffffff", .45, "glowpaint", .75, 35.)
    schild(p, 0, 15.7, 17.6, 4.6)
    # pillars beside the gate, black and white, and the lit lining of the passage
    for s in (-1, 1):
        for k in range(7):
            y0 = .3 + k * 2.1
            p.box(s * g, s * (g + .4), y0, y0 + 2.1, 0, hz, "gloss", SNOWY if k % 2 else BLACK, .02)
            p.box(s * (g - .04), s * g, y0 + 1.0, y0 + 1.1, 3.4, hz - .6, "glow", "#ffffff", 0)
        p.boxes([[s * (g - .02) - .03, s * (g - .02) + .03, .3, 15., .4, .9]], "paint", "#f2c21a", 0)
        p.box(s * g, s * (g + 1.7), 15., 16., 0, hz, "paint", SNOWY, .06)
        # glass hall
        x0, x1 = (g + 1.7, 43.6) if s > 0 else (-43.6, -g - 1.7)
        p.box(x0, x1, 14.2, 14.9, 0, hz, "paint", "#20262c", 0)
        m = 11
        d = (x1 - x0) / m
        for i in range(m):
            xc = x0 + (i + .5) * d
            for z, h, k in ((1.75, 3.1, 0), (6.3, 3.0, 1), (10.4, 3.4, 2)):
                if k == 0 and i % 3 == 1:       # doors
                    p.box(xc - d / 2 + .1, xc + d / 2 - .1, 14.95, 15.25, .0, 3.4, "paint", "#f2c21a", .04)
                    for q in (-1, 1):
                        p.quad((xc + q * d * .22, 15.27, 1.62), RIGHT, UP, d * .4, 3.0, "kamer", col=rgb(WHITE, .1 * i + .05))
                        p.cyl((xc + q * .1, 15.34, 1.), (xc + q * .1, 15.34, 1.9), .03, "steel", "#d5d9db", 8)
                    continue
                p.quad((xc, 14.96, z), RIGHT, UP, d - .16, h, "kamer", col=rgb(WHITE, (.13 * i + .31 * k) % .9))
        f = x0 + np.arange(m + 1) * d
        p.boxes(np.column_stack([f - .07, f + .07, np.full(m + 1, 14.9), np.full(m + 1, 15.3), np.zeros(m + 1), np.full(m + 1, hz)]), "paint", SNOWY, .02)
        for z in (0.12, 3.45, 4.7, 7.95, 8.6, 12.3):
            p.box(x0, x1, 14.9, 15.18, z - .09, z + .09, "paint", SNOWY, .02)
        for z0, z1 in ((3.45, 4.7), (7.95, 8.6), (12.3, hz)):
            p.box(x0, x1, 14.9, 15.04, z0, z1, "paint", "#2b3036", 0)
        # canopy with bulbs
        p.box(x0, x1, 15., 17.6, 3.62, 3.92, "paint", SNOWY, .05)
        p.box(x0, x1, 17.6, 17.66, 3.66, 3.88, "glow", "#ffffff", 0)
        bulbs(p, [(x, y, 3.58) for x in np.arange(x0 + .8, x1, 1.5) for y in (15.9, 16.9)], .09)
        # planters with flowers between the doors
        rng = np.random.default_rng(3 + s)
        for i in (0, 3, 6, 9):
            xc = x0 + (i + .5) * d
            bloembak(p, xc - .9, xc + .9, 16., 16.7, 0, .55, rng, "#2b3036", ("#ffffff", "#ffd23f", "#ff5f8f", "#ffffff"))
        # end walls
        q = 44 * s
        p.box(min(q, q - s * .4), max(q, q - s * .4), .1, 15.2, 0, hz, "paint", DARK_, 0)
    # the pitch side above the gate: badge, two pictures, a gallery rail
    p.box(-g, g, .30, .42, hz - .2, hz + .1, "paint", SNOWY, .03)
    q = Part()
    schild(q, 0, 0, 16.3, 2.5)
    p.put(q, [(0, .42, 0)], R=np.diag([-1.0, -1.0, 1.0]))
    for s in (-1, 1):
        p.box(s * 6.6 - 3.5, s * 6.6 + 3.5, .22, .42, 14.5, 17.9, "paint", "#f2c21a", .04)
        p.quad((s * 6.6, .2, 16.2), -RIGHT, UP, 6.7, 2.95, "bord")
    lx = [(x, y) for x in np.arange(-9, 10, 3.) for y in (3., 7.5, 12.)]
    p.boxes([[x - .5, x + .5, y - .5, y + .5, hz - .08, hz] for x, y in lx], "lamp", "#fff4dc", 0)
    # roof of the block
    p.box(-g, g, .2, 14.4, 19.4, 19.6, "paint", SNOWY, .03)
    return p


def naam():
    """The name on the long sides."""
    p = Part()
    p.box(-33, 33, 0, .25, -2.6, 2.6, "paint", BLACK, .05)
    p.box(-33.2, 33.2, 0, .32, 2.6, 2.95, "paint", SNOWY, .04)
    p.box(-33.2, 33.2, 0, .32, -2.95, -2.6, "paint", SNOWY, .04)
    words(p, "WESTHAVEN", 0, .27, 0, 5.4, "#ffffff", .4, "glowpaint", .75, 62)
    return p


def mast():
    """A floodlight mast of lattice steel; its lamps look along -y. The game turns it to the pitch."""
    p = Part()
    b, t, h = .95, .5, 43.
    c = "#f1f3f3"
    lv = np.linspace(0, 1, 17)
    cor = np.array([(-1, -1), (1, -1), (1, 1), (-1, 1)], float)
    pts = np.stack([np.column_stack([cor * (b + (t - b) * k), np.full(4, h * k)]) for k in lv])
    p.cyls(pts[0], pts[-1], .13, "paint", c, 8)
    for k in range(16):
        for i in range(4):
            j = (i + 1) % 4
            p.cyl(pts[k][i], pts[k + 1][j] if (k + i) % 2 else pts[k + 1][j], .05, "paint", c, 6)
            p.cyl(pts[k + 1][i], pts[k + 1][j], .045, "paint", c, 6)
    p.box(-1.5, 1.5, -1.5, 1.5, 0, .7, "concrete", "#b5b7b6", .05)
    # the head: five rows of lamps leaning forward
    q = Part()
    q.box(-5.2, 5.2, .1, .25, -3.6, 3.6, "paint", "#3c434a", .03)
    for z in (-2.9, -1.45, 0, 1.45, 2.9):
        q.box(-5.4, 5.4, .22, .36, z - .09, z + .09, "paint", c, .02)
        for x in np.arange(-4.4, 4.5, 1.46):
            q.box(x - .58, x + .58, -.32, .12, z - .55, z + .55, "gloss", BLACK, .06)
            q.box(x - .48, x + .48, -.36, -.31, z - .45, z + .45, "lamp", "#f6faff", .0)
    for x in (-5.4, 5.4):
        q.box(x - .07, x + .07, .2, .38, -3.7, 3.7, "paint", c, .02)
    p.put(q, [(0, -.75, 45.6)], R=rotx(.24))
    p.box(-1.2, 1.2, -1.2, 1.2, 41.6, 41.75, "steel", "#aab1b5", .02)
    a = np.array([(-1.2, -1.2), (1.2, -1.2), (1.2, 1.2), (-1.2, 1.2)])
    p.cyls(np.column_stack([a, np.full(4, 42.8)]), np.column_stack([np.roll(a, -1, 0), np.full(4, 42.8)]), .035, "paint", "#f2c21a", 6)
    p.ball((0, 0, 49.6), .22, "lamp", "#ff3a2a", 10, 6)
    p.cyl((0, 0, 43), (0, 0, 49.6), .08, "paint", c, 8)
    return p


def hoek():
    """A round stair tower of glass in the corners, round the foot of the mast."""
    p = Part()
    r, h = 5.2, 15.5
    p.lathe([(r + .6, 0), (r + .6, .35), (r + .3, .5), (0, .5)], "stone", "#a7abad", 40, hard=30)
    n = 20
    a = np.arange(n) / n * 2 * PI
    for z0, z1, k in ((.5, 4.2, 0), (4.8, 8.9, 1), (9.5, 13.6, 2)):
        for i in range(n):
            d = np.array([math.cos(a[i] + PI / n), math.sin(a[i] + PI / n), 0])
            w = 2 * r * math.sin(PI / n) - .12
            p.quad(d * (r * math.cos(PI / n)) + [0, 0, (z0 + z1) / 2], (d[1], -d[0], 0), UP, w, z1 - z0, "kamer", col=rgb(WHITE, (.17 * i + .29 * k) % .9))
    p.lathe([(r - .35, .4), (r - .35, h - 1)], "paint", "#20262c", 40)
    p.cyls(np.column_stack([np.cos(a) * r, np.sin(a) * r, np.full(n, .4)]), np.column_stack([np.cos(a) * r, np.sin(a) * r, np.full(n, h - 1.2)]), .09, "paint", SNOWY, 8)
    for z0, z1, c in ((4.2, 4.8, SNOWY), (8.9, 9.5, SNOWY), (13.6, 14.9, BLACK), (14.9, h, SNOWY)):
        p.lathe([(r - .3, z0), (r + .35, z0), (r + .35, z1), (r - .3, z1)], "paint", c, 40, hard=30)
    p.lathe([(r + .36, 14.0), (r + .40, 14.0), (r + .40, 14.3), (r + .36, 14.3)], "glow", "#ffffff", 40, hard=30)
    p.lathe([(r + .3, h - .1), (.0, h + .5)], "paint", "#dfe2e2", 40)
    return p


def doel():
    """A goal: round posts, stays behind. x 0 at the line, the net side towards +x, y -4..4, bar at 3.3."""
    p = Part()
    c = "#ffffff"
    p.pipe([(0, -4, 0), (0, -4, 3.3), (0, 4, 3.3), (0, 4, 0)], .11, "gloss", c, 14)
    for s in (-1, 1):
        p.ball((0, s * 4, 3.3), .112, "gloss", c, 12, 8)
        p.pipe([(0, s * 4, 3.3), (1.3, s * 4, 3.3), (2.7, s * 4, .05), (0, s * 4, .05)], .045, "gloss", c, 8)
        for k in range(6):          # striped foot of the posts, black and white
            if k % 2 == 0:
                p.cyl((0, s * 4, .25 + k * .22), (0, s * 4, .47 + k * .22), .118, "gloss", BLACK, 14)
    p.cyl((1.3, -4, 3.3), (1.3, 4, 3.3), .04, "gloss", c, 8)
    return p


def doelnet():
    """The net. UV0: metres along and down for the mesh; colour: red = how free it hangs, green = how far down (it lifts for cars)."""
    p = Part()

    def lap(A, B, C, D, na, nb, free):
        """A..B the held edge, D..C the other. free: function of (u, v)."""
        u, v = np.meshgrid(np.linspace(0, 1, na + 1), np.linspace(0, 1, nb + 1), indexing="ij")
        A, B, C, D = (np.asarray(q, float) for q in (A, B, C, D))
        P = (A + (B - A) * u[..., None]) * (1 - v[..., None]) + (D + (C - D) * u[..., None]) * v[..., None]
        L, H = np.linalg.norm(B - A), np.linalg.norm(D - A)
        f = free(u, v)
        P[..., 2] -= .10 * f * (np.abs(P[..., 2] - 3.3) < .6)
        i, j = np.meshgrid(np.arange(na), np.arange(nb), indexing="ij")
        col = np.stack([(f[:-1, :-1] + f[1:, 1:]) / 2, (v[:-1, :-1] + v[1:, 1:]) / 2, np.zeros((na, nb)), np.ones((na, nb))], 2).astype(F)
        # colours per corner, so that nothing tears
        i, j = i.ravel(), j.ravel()
        k = lambda a, b: a * (nb + 1) + b
        T = np.r_[np.column_stack([k(i, j), k(i + 1, j), k(i + 1, j + 1)]), np.column_stack([k(i, j), k(i + 1, j + 1), k(i, j + 1)])]
        V = P.reshape(-1, 3)
        U = np.stack([u * L, v * H], 2).reshape(-1, 2)
        C_ = np.column_stack([f.ravel(), v.ravel(), np.zeros(f.size), np.ones(f.size)]).astype(F)
        p.add("net", V, T, vertex_normals(V, T)[T], U[T], C_[T])
    hang = lambda u, v: np.sin(PI * u) * np.sin(PI * v)
    lap((0, -4, 3.3), (0, 4, 3.3), (1.3, 4, 3.3), (1.3, -4, 3.3), 24, 5, lambda u, v: .6 * hang(u, v))
    lap((1.3, -4, 3.3), (1.3, 4, 3.3), (2.7, 4, .06), (2.7, -4, .06), 28, 14, lambda u, v: np.sin(PI * u) ** .6 * np.sin(PI * np.clip(v * .92 + .04, 0, 1)) ** .7)
    for s in (-1, 1):
        lap((0, s * 4, 3.3), (1.3, s * 4, 3.3), (2.7, s * 4, .06), (0, s * 4, .06), 6, 8, lambda u, v: .5 * hang(u, v))
    return p


def bank():
    """A dugout: a clear shell over a row of seats; opens towards -y."""
    p = Part()
    w = 4.4
    prof = np.array([(1.05 * math.cos(t), .15 + 2.15 * math.sin(t)) for t in np.linspace(-.02, PI * .66, 12)])
    for s in (-1, 1):
        p.pipe([(s * w, y, z) for y, z in prof], .05, "gloss", BLACK, 8)
    P = np.stack([np.stack([np.full(12, x), prof[:, 0], prof[:, 1]], 1) for x in np.linspace(-w, w, 9)])
    p.sheet(P, "darkglass", "#8fc4d6", None, True, two=True)
    for x in np.linspace(-w, w, 9)[1:-1]:
        p.pipe([(x, y * 1.01, z * 1.005) for y, z in prof], .03, "gloss", SNOWY, 6)
    p.box(-w, w, -.55, 1.05, 0, .16, "rubber", "#5a6067", .02)
    p.box(-w, w, .96, 1.10, 0, .8, "gloss", SNOWY, .03)
    for i in range(8):
        x = -w + .6 + i * (2 * w - 1.2) / 7
        p.box(x - .4, x + .4, .1, .62, .44, .62, "gloss", BLACK if i % 2 else SNOWY, .08)
        p.box(x - .4, x + .4, .56, .74, .55, 1.5, "gloss", BLACK if i % 2 else SNOWY, .08)
        p.box(x - .2, x + .2, .2, .55, .16, .44, "steel", "#8d9499", .01)
    return p


def ledrij():
    """The boards behind the east goal, before his eyes when he shoots: twelve small screens in a row with the picture of the big one."""
    p = Part()
    n, w, h = 12, 3.6, 1.14
    p.box(-n * w / 2 - .06, n * w / 2 + .06, -.17, -.10, .04, 1.24, "paint", BLACK, .015)
    for i in range(n):
        p.quad((-n * w / 2 + (i + .5) * w, -.185, .64), -RIGHT, UP, w - .05, h, "beeld")
    return p


def scherm():
    """The big screen above the east stand, seen from the pitch (-y). Its picture is drawn by the game."""
    p = Part()
    w, h = 26., 8.2
    p.box(-w / 2 - .5, w / 2 + .5, 0, .8, -.5, h + .5, "gloss", BLACK, .12)
    p.box(-w / 2 - .25, w / 2 + .25, -.06, .02, -.25, h + .25, "paint", SNOWY, .03)
    p.quad((0, -.09, h / 2), -RIGHT, UP, w, h, "beeld")
    for x in (-w / 2, 0, w / 2):
        for z in (h + .5,):
            p.box(x - .1, x + .1, .2, .5, z, z + 1.6, "steel", "#aab1b5", .02)
    pts = [(-w / 2 - .5 + i * (w + 1) / 26, -.02, z) for i in range(27) for z in (-.5, h + .5)]
    bulbs(p, pts, .14, "#ffffff", "lamp")
    return p


def fan(kind):
    """A supporter, sitting; the material dresses, seats and moves it (M_PlekFan). Looks along -y.
    Red: which part (0 skin, .2 hair, .4 shirt, .6 trousers, .8 scarf or flag, 1 white). Green: 1 where it rises when standing up.
    Blue: 1 on an arm. UV on arms: (how far from the shoulder in metres, -1 or 1 for the side)."""
    p = Part()

    def bit(q, part, rise=1., arm=None):
        q.pack()
        for l in q.mats.values():
            for P, T, N, U, C in l:
                U2 = P[T][..., [0, 2]] if arm is None else np.stack([np.clip((P[T][..., 2] - .93) if arm[1] else -(P[T][..., 2] - .93), 0, 2), np.full((len(T), 3), float(arm[0]))], 2)
                r = rise(P[T]) if callable(rise) else np.full((len(T), 3), rise)
                c = np.stack([np.full_like(r, part), r, np.full_like(r, 0. if arm is None else 1.), np.ones_like(r)], 2)
                p.add("fan", P, T, N, U2, c)
    body = Part().lathe([(.10, .43), (.17, .47), (.185, .70), (.17, .92), (.06, 1.0)], "fan", WHITE, 8, hard=70, squash=.72)
    bit(body, .4)
    # stripes: a second look at the chest from the shader (world place), so nothing here
    bit(Part().cyl((0, 0, .96), (0, 0, 1.06), .055, "fan", WHITE, 7, caps=False), 0.)
    bit(Part().ball((0, -.01, 1.15), .135, "fan", WHITE, 12, 8), 0.)
    if kind == 0:
        hair = Part().lathe([(.146, 1.14), (.148, 1.22), (.10, 1.295), (.001, 1.315)], "fan", WHITE, 10, (0, .012, 0), hard=80)
    else:           # a cap or long hair
        hair = Part().lathe([(.15, 1.02), (.158, 1.18), (.11, 1.30), (.001, 1.325)], "fan", WHITE, 10, (0, .022, 0), hard=80, turn=(PI * -.15, PI * 1.15))
    bit(hair, .2)
    # face: two eyes and a smile, dark (hair colour is dark enough)
    for s in (-1, 1):
        bit(Part().ball((s * .048, -.137, 1.165), .017, "fan", WHITE, 6, 4), .9)
    bit(Part().boxes([[-.045, .045, -.142, -.132, 1.095, 1.108]], "fan", WHITE, 0), .95)
    # thighs and shins
    for s in (-1, 1):
        th = Part().boxes([[s * .085 - .065, s * .085 + .065, -.42, .06, .42, .55]], "fan", WHITE, 0)
        bit(th, .6, lambda q: np.clip((q[..., 1] + .42) / .42, 0, 1))
        bit(Part().boxes([[s * .085 - .055, s * .085 + .055, -.45, -.33, .04, .50]], "fan", WHITE, 0), .6, 0.)
        bit(Part().boxes([[s * .085 - .06, s * .085 + .06, -.56, -.33, .0, .07]], "fan", WHITE, 0), 1., 0.)
        # arms, hanging; the shader swings them
        arm = Part().cyls([(s * .205, -.01, .93)], [(s * .235, -.10, .52)], .056, "fan", WHITE, 7, r2=.042)
        bit(arm, .4, 1., (s, 0))
        bit(Part().ball((s * .195, -.01, .925), .062, "fan", WHITE, 7, 5), .4)
        bit(Part().ball((s * .237, -.11, .47), .055, "fan", WHITE, 6, 4), 0., 1., (s, 0))
    if kind == 0:   # a scarf round the neck
        bit(Part().lathe([(.10, .955), (.15, .965), (.145, 1.03), (.09, 1.035)], "fan", WHITE, 8, hard=70, squash=.85), .8)
        bit(Part().boxes([[-.10, -.02, -.165, -.135, .62, .98]], "fan", WHITE, 0), .8)
    else:           # a scarf held up between the hands, seen when the arms are up: hidden in the lap otherwise
        for i in range(4):
            x0, x1 = -.24 + i * .12, -.12 + i * .12
            q = Part().boxes([[x0, x1, -.15, -.135, .36, .52]], "fan", WHITE, 0)
            q.pack()
            for l in q.mats.values():
                for P, T, N, U, C in l:
                    U2 = np.stack([np.full((len(T), 3), .46), P[T][..., 0] / .24], 2)
                    c = np.broadcast_to(np.array([.8, 1., 1., 1.]), (len(T), 3, 4)).copy()
                    p.add("fan", P, T, N, U2, c)
    return p


def vlag():
    """A big flag on a pole that a supporter waves: UV for the cloth, bends in the shader."""
    p = Part()
    p.cyl((0, 0, -.6), (0, 0, 4.2), .03, "wood", "#d8b98a", 8)
    n, m = 14, 8
    u, v = np.meshgrid(np.linspace(0, 1, n + 1), np.linspace(0, 1, m + 1), indexing="ij")
    P = np.stack([.03 + 2.9 * u, 0 * u, 4.15 - 1.9 * v], 2)
    col = np.zeros((n, m, 4), F)
    for i in range(n):
        col[i, :] = rgb(BLACK if int(i / 2) % 2 else SNOWY)
    p.sheet(P, "doek", col, np.stack([u, v], 2), True)
    return p


def kassa():
    """A little shop at the corner: scarves, balls and flags, under a striped awning. Its front looks along +y."""
    p = Part()
    p.box(-2.4, 2.4, -2., 1.4, 0, 3.0, "paint", BLACK, .04)
    p.box(-2.5, 2.5, -2.1, 1.5, 0, .35, "stone", "#a7abad", .03)
    p.box(-2.0, 2.0, 1.2, 1.44, 1.0, 2.5, "lamp", "#ffe6b0", 0)
    p.box(-2.1, 2.1, 1.35, 1.85, .92, 1.04, "wood", "#d9a05a", .02)
    for x in (-2.1, 2.1):
        p.box(x - .08, x + .08, 1.36, 1.5, 1.0, 2.6, "paint", SNOWY, .02)
    n = 12
    for i in range(n):
        x0 = -2.6 + i * 5.2 / n
        P = np.array([(x0, 1.4, 2.95), (x0 + 5.2 / n, 1.4, 2.95), (x0 + 5.2 / n, 2.7, 2.45), (x0, 2.7, 2.45)])
        c = rgb(BLACK if i % 2 else SNOWY)
        V = np.r_[P, P - [0, 0, .05]]
        p.add("fabric", V, [(0, 1, 2), (0, 2, 3), (4, 6, 5), (4, 7, 6), (0, 5, 1), (0, 4, 5), (2, 6, 7), (2, 7, 3), (1, 5, 6), (1, 6, 2), (3, 7, 4), (3, 4, 0)], None, None, c)
        p.box(x0, x0 + 5.2 / n, 2.66, 2.70, 2.22, 2.46, "fabric", c, 0)
    p.box(-2.55, 2.55, -2.15, 1.55, 3.0, 3.2, "paint", SNOWY, .04)
    # goods: balls on the counter, scarves on a rail
    for i in range(5):
        voetbal(p, (-1.5 + i * .5, 1.62, 1.18), .13, 16, 8)
    p.cyl((-1.9, 1.5, 2.35), (1.9, 1.5, 2.35), .025, "steel", "#d5d9db", 8)
    for i in range(9):
        x = -1.7 + i * .42
        for k in range(5):
            p.box(x - .09, x + .09, 1.48, 1.53, 2.33 - (k + 1) * .17, 2.33 - k * .17, "fabric", BLACK if (k + i) % 2 else ("#f2c21a" if i % 4 == 3 else SNOWY), 0)
    voetbal(p, (0, .2, 3.95), .75, 32, 16)
    p.cyl((0, .2, 3.1), (0, .2, 3.4), .3, "paint", "#f2c21a", 16)
    return p


def cloth(p, x, z, w, h, n, m, look):
    """A flag held at x, its top at z."""
    u, v = np.meshgrid(np.linspace(0, 1, n + 1), np.linspace(0, 1, m + 1), indexing="ij")
    col = np.zeros((n, m, 4), F)
    for i in range(n):
        for j in range(m):
            col[i, j] = rgb(look((i + .5) / n, (j + .5) / m))
    p.sheet(np.stack([x + w * u, 0 * u, z - h * v], 2), "doek", col, np.stack([u, v], 2), True)


def vlagmast():
    """A tall flagpole for in front of the stadium."""
    p = Part()
    p.lathe([(.34, 0), (.34, .3), (.12, .5), (0, .5)], "stone", "#a7abad", 20)
    p.cyl((0, 0, .4), (0, 0, 14.5), .085, "gloss", SNOWY, 12, r2=.05)
    p.ball((0, 0, 14.6), .15, "gloss", "#f2c21a", 12, 8)
    cloth(p, .06, 14.3, 4.6, 2.8, 23, 14, lambda u, v: "#f2c21a" if (u - .5) ** 2 * 2.7 + (v - .5) ** 2 < .055 else BLACK if int(u * 7) % 2 == 0 else SNOWY)
    return p


def hoekvlag():
    p = Part()
    p.cyl((0, 0, 0), (0, 0, 1.55), .025, "gloss", "#f2c21a", 8)
    cloth(p, .02, 1.53, .52, .36, 6, 4, lambda u, v: "#e23a2e" if (int(u * 3) + int(v * 2)) % 2 else "#f2c21a")
    return p


def spandoek():
    """A great cloth over the seats of the stand behind the goal: stripes, a star and a ball."""
    p = Part()
    n, m = 40, 16
    u, v = np.meshgrid(np.linspace(0, 1, n + 1), np.linspace(0, 1, m + 1), indexing="ij")
    P = np.stack([-10 + 20 * u, 0 * u, -5 * v], 2)
    X, Z = (u[:-1, :-1] - .5 + .5 / n) * 20, -(v[:-1, :-1] + .5 / m) * 5 + 2.5
    col = np.where((np.floor((X + 100) / 2) % 2 > 0)[..., None], rgb(BLACK), rgb(SNOWY))
    p.sheet(P, "doek", col.astype(F), np.stack([u, v], 2), True)
    return p


def alle(parts):
    parts["Vak0"], parts["Vak1"] = vak(0), vak(1)
    parts["Kop0"], parts["Kop1"] = kop(0), kop(1)
    parts["KopW0"], parts["KopW1"] = kop(0, False), kop(1, False)
    parts["Kassa"], parts["VlagMast"], parts["HoekVlag"] = kassa(), vlagmast(), hoekvlag()
    parts["VakEind"] = vakeind(23., 20.4, 9.6)
    parts["KopEind"] = vakeind(15., 20.2, 5.)
    parts["Voorkant"] = voorkant()
    parts["Naam"] = naam()
    parts["Mast"] = mast()
    parts["Hoek"] = hoek()
    parts["Doel"] = doel()
    parts["DoelNet"] = doelnet()
    parts["Bank"] = bank()
    parts["Scherm"] = scherm()
    parts["LedRij"] = ledrij()
    parts["Fan0"], parts["Fan1"] = fan(0), fan(1)
    parts["Vlag"] = vlag()


LOOSE = ("DoelNet", "Vlag", "VlagMast", "HoekVlag", "Fan0", "Fan1", "Bank", "Hoek")

if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    obs = export(parts, "--kijk" not in sys.argv, LOOSE)
