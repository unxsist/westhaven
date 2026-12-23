"""The airport hall after the plan in hal.py: Hal (outside, structure, roof), HalGlas, HalBinnen (what stands inside), HalDeur (a leaf, opens along +y),
Rontgen (the bones that light up on the screen when somebody rides through the scanner), HalWijzer."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import hal as H
loose("HalGlas", "HalBinnen", "Rontgen")
WX, WY, FL, DECK, DX = H.WX, H.WY, H.FL, H.DECK, H.DX
WHITE2, FRAME, WOODC, CREAM2, SUN, SEA = "#eef0ee", "#39444c", "#c98f55", "#efe7d6", "#ffb21e", "#0f8f9c"


def dak(p):
    y = np.linspace(-14, 15, 45)
    z = np.array([H.roof(v) for v in y])
    prof = np.r_[np.column_stack([y, z + .48]), np.column_stack([y[::-1], z[::-1] + .10])]
    p.sweep([(-34.4, 0, 0), (34.4, 0, 0)], prof, "golf", "#e9ecec", up=UP)
    # ceiling of wooden laths with lines of light between them
    d = np.gradient(z, y)
    for k in range(1, 44):
        if k % 11 == 5:
            p.boxes([[-33, 33, y[k] - .09, y[k] + .09, z[k] - .10, z[k] - .02]], "lamp", "#ffe3b8", 0, rotx(math.atan(d[k])))
        else:
            for q in (-.15, .16):
                yy = y[k] + q
                p.boxes([[-34, 34, yy - .10, yy + .10, H.roof(yy) - .03, H.roof(yy) + .06]], "wood", WOODC, .012, rotx(math.atan(d[k])))
    for x in (-34.4, 34.4):                                # fascia at the ends
        e = np.r_[np.column_stack([y, z + .56]), np.column_stack([y[::-1], z[::-1] - .06])]
        p.sweep([(x - .09, 0, 0), (x + .09, 0, 0)], e, "lak", SEA, up=UP)
    for yy in (-14, 15):
        p.box(-34.4, 34.4, yy - .10, yy + .10, H.roof(yy) - .12, H.roof(yy) + .58, "lak", SEA, .03)
    for x in np.arange(-30, 31, 6.0):                      # roof lights and fans
        p.box(x - 1.2, x + 1.2, -5.5, -3.2, H.roof(-4) + .35, H.roof(-4) + .85, "lak", "#cfd5d8", .04)
        p.box(x - 1.05, x + 1.05, -5.35, -3.35, H.roof(-4) + .85, H.roof(-4) + .89, "darkglass", "#7ea7b8", .01)


def boom(p, x, y, z0):
    """A column like a tree: a trunk with four arms that carry the roof."""
    p.lathe([(.34, 0), (.30, .12), (.23, .3), (.21, 5.2 - z0)], "lak", WHITE2, 24, (x, y, z0))
    for sx in (-1, 1):
        for sy in (-1, 1):
            X, Y = x + sx * 4.2, y + sy * 3.4
            p.cyl((x, y, 5.0), (X, Y, H.roof(Y) - .02), .13, "lak", WHITE2, 14, .075)
            p.lathe([(.16, -.12), (.16, 0)], "lak", FRAME, 12, (X, Y, H.roof(Y) + .02))
    p.ball((x, y, 5.1), .27, "lak", WHITE2, 18, 10)


def gevel(p, g):
    """Fronts: mullions with fins, rails between, glass in g."""
    def vak(x0, x1, y, z0, z1, d, part=g):
        part.quad(((x0 + x1) / 2, y, (z0 + z1) / 2), (1 if d > 0 else -1, 0, 0), (0, 0, 1), x1 - x0 - .06, z1 - z0 - .06, "glass", col="#d9ecee")
    for y, d in ((WY, 1), (-WY, -1)):
        top = H.roof(y) + .05
        gaps = [(H.FIELD[0], H.FIELD[1], 2.9), (H.BX - .95, H.BX + .95, 2.3)] if d > 0 else [(a, b, 2.9) for a, b in H.STREET]
        xs = sorted(set([-WX, WX] + [v for a, b, _ in gaps for v in (a, b)]))
        full = []
        for a, b in zip(xs, xs[1:]):
            n = max(1, round((b - a) / 2.3))
            full += [a + (b - a) * k / n for k in range(n)]
        full.append(WX)
        lev = [FL, 2.9, 5.6, top] if d < 0 else [FL, 2.9, 5.8, 8.7, top]
        for x in full:
            over = next((h for a, b, h in gaps if a + .01 < x < b - .01), FL)
            p.box(x - .055, x + .055, y - .11, y + .11, over, top, "lak", FRAME, .012)
            p.box(x - .025, x + .025, y + d * .11, y + d * .34, max(over, 2.9), top, "lak", "#dfe3e4", .008)
        for z in lev:
            for a, b in zip(full, full[1:]):
                over = next((h for q, r, h in gaps if q - .01 < (a + b) / 2 < r + .01), None)
                if over and z < over - .01:
                    continue
                p.box(a, b, y - .08, y + .08, z - .05, z + .05, "lak", FRAME, .01)
        for a, b in zip(full, full[1:]):
            m = (a + b) / 2
            over = next((h for q, r, h in gaps if q < m < r), None)
            for z0, z1 in zip(lev, lev[1:]):
                if over:
                    z0 = max(z0, over)
                if z1 - z0 < .2:
                    continue
                if d < 0 and z0 < 1 and not over:              # the foot on the street side is closed: tiles and a picture of the sea
                    p.box(a + .05, b - .05, y - .06, y + .06, z0, z1, "mosaic", SEA, 0)
                else:
                    vak(a + .02, b - .02, y, z0, z1, d)
        for a, b, h in gaps:
            p.box(a - .1, b + .1, y - .16, y + .16, h - .02, h + .16, "lak", SUN if d < 0 else FRAME, .02)
            for x in (a, b):
                p.box(x - .1, x + .1, y - .16, y + .16, 0, h, "lak", SUN if d < 0 else FRAME, .02)
    # ends: profiled steel above a foot of concrete, with a round window in the west and the gate in the east
    for x, d in ((-WX, -1), (WX, 1)):
        zt = lambda y: H.roof(y) + .1
        n = 74
        ys = np.linspace(-WY, WY, n)
        P = np.array([[(x + d * (.10 + .045 * (i % 4 in (1, 2))), v, z) for z in (.9, zt(v))] for i, v in enumerate(ys)])
        if d < 0:
            p.sheet(P, "lak", WHITE2, None, False, flip=True)
            p.box(x - .16, x + .16, -WY, WY, 0, .9, "beton", "#ffffff", .02)
        else:
            k0, k1 = np.searchsorted(ys, H.GATE[0]), np.searchsorted(ys, H.GATE[1])
            for a, b in ((0, k0 + 1), (k1 - 1, n)):
                p.sheet(P[a:b], "lak", WHITE2, None, False)
            for a, b, c in ((k0 - 1, k1 + 1, (0, DECK)), (k0 - 1, k1 + 1, (DECK + 2.35, None))):
                p.box(x - .1, x + .16, ys[a], ys[min(b, n - 1)], c[0], c[1] or 9.9, "lak", WHITE2, 0)
            p.box(x - .16, x + .16, -WY, WY, 0, .9, "beton", "#ffffff", .02)
            for y in H.GATE:
                p.box(x - .2, x + .25, y - .09, y + .09, DECK, DECK + 2.45, "lak", SUN, .02)
            p.box(x - .2, x + .25, H.GATE[0], H.GATE[1], DECK + 2.32, DECK + 2.48, "lak", SUN, .02)
        q = Part()                                               # inside: boards
        Y = np.linspace(-WY, WY, 23)
        for a, b in zip(Y, Y[1:]):
            m = (a + b) / 2
            zs = [(0, zt(m))] if d < 0 or not (H.GATE[0] - .5 < m < H.GATE[1] + .5) else [(0, DECK), (DECK + 2.35, zt(m))]
            for z0, z1 in zs:
                p.box(x - d * .02, x - d * .09, a + .01, b - .01, z0, z1, "wood", CREAM2, .006)


def buiten():
    p, g = Part(), Part()
    p.plate(rect(-WX - .6, WX + .6, -WY - 2.4, WY + .6), (), FL, .4, "beton", "#ffffff")
    p.plate(rect(-WX + .2, DX, -WY + .2, WY - .2), (), FL + .006, 0, "mosaic", "#e7e2d4")
    lijn(p, [(-19, WY - .3), (-19, 1.2), (-6.6, 1.2)], .5, FL + .010, "mosaic", SUN)       # a yellow path leads from door to door
    lijn(p, [(-11, -WY + .3), (-11, -5.5), (-6.6, 1.2), (6, 1.8), (8.6, 1.8)], .5, FL + .010, "mosaic", SUN)
    dak(p)
    for x, y in H.COLUMNS:
        boom(p, x, y, FL if x < DX else DECK)
    gevel(p, g)
    # the gate: deck, front, steps, ramp
    p.box(DX, WX - .1, -WY + .1, WY - .1, DECK - .22, DECK, "fabric", "#2f6f8f", .02)
    p.plate(rect(DX + .3, WX - .3, H.GATE[0] - .1, H.GATE[1] + .1), (), DECK + .006, 0, "fabric", SUN)
    for a, b in ((-WY + .1, H.BELT - .85), (H.BELT + .85, H.STEPS[2]), (H.STEPS[2], H.STEPS[3]), (H.STEPS[3], WY - .1)):
        p.box(DX, DX + .28, a, b, FL, DECK - .01, "wood", WOODC, .01)
    p.box(DX, DX + .28, H.BELT - .85, H.BELT + .85, 2.05, DECK - .01, "wood", WOODC, .01)
    for a, b, c, d in ((DX + .28, H.BX - .95, H.BELT + .85, H.BELT + 1.05), (H.BX - 1.1, H.BX - .95, H.BELT + .85, WY - .1), (H.BX + .95, H.BX + 1.1, -WY + .1, WY - .1)):
        p.box(a, b, c, d, FL, DECK - .2, "paint", "#1d2f52", 0)
    n = 13
    x0, x1, y0, y1 = H.STEPS
    for k in range(n):
        a = x0 + (x1 - x0) * k / n
        z = FL + (DECK - FL) * (k + 1) / n
        p.box(a, x1, y0, y1, z - .19, z, "stone", "#d8d2c2", .008)
        p.box(a - .01, a + .05, y0, y1, z - .03, z + .004, "rubber", SUN, 0)
    a, b, c, d = H.RAMP
    q = np.array([(a, FL), (b, FL), (b, DECK)])
    w = Part().plate(q, (), 0, d - c, "stone", "#cdc7b7")
    p.put(w, [(0, d, 0)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]) @ np.diag([1, 1, 1])) if False else p.sweep([(0, c, 0), (0, d, 0)], np.array([(-a, FL), (-b, FL), (-b, DECK)])[::-1] * [1, 1], "stone", "#cdc7b7", up=UP, frames=(np.array([[-1.0, 0, 0]] * 2), np.array([[0, 0, 1.0]] * 2)))
    for (u, v, y) in ((a, b, c), (a, b, d)):
        reling(p, [(u, y, FL), (v, y, DECK)], 1.0, 1.7, "lak", FRAME, kick=False)
    # glass rails along the gate
    for u, v in ((-WY + .2, H.STEPS[2]), (H.STEPS[3], H.RAMP[2])):
        p.cyl((DX, u, DECK + 1.05), (DX, v, DECK + 1.05), .035, "lak", FRAME, 10)
        g.quad((DX, (u + v) / 2, DECK + .54), (0, 1, 0), (0, 0, 1), v - u - .05, .94, "glass", col="#cfe6ea")
        for y in np.linspace(u + .1, v - .1, max(2, int((v - u) / 1.6))):
            p.cyl((DX, y, DECK), (DX, y, DECK + 1.05), .025, "lak", FRAME, 8)
    # letters, and a paper plane over the street door
    words(p, "WESTHAVEN", 0, 15.0, H.roof(15) + 1.75, 2.3, "#ffffff", .30, "glowpaint", .9)
    for x in np.linspace(-9, 9, 10):
        p.cyl((x, 14.9, H.roof(15) + .4), (x, 14.9, H.roof(15) + .9), .05, "lak", FRAME, 8)
    q = Part()
    words(q, "VLIEGVELD", 0, 0, 0, 1.5, "#ffffff", .22, "glowpaint", .9)
    p.put(q, [(0, -14.05, H.roof(-14) + 1.25)], PI)
    # strips before the ways of the belt
    for x, y, ax in ((DX - .04, H.BELT, 0), (H.BX, WY + .02, 1)):
        for k in range(9):
            o = -.72 + k * .18
            b0 = (x - .006, x + .006, y + o - .082, y + o + .082) if ax == 0 else (x + o - .082, x + o + .082, y - .006, y + .006)
            p.box(*b0, .92, 2.06, "rubber", "#3b4147", 0)
    # lamps at the doors
    for a, b in H.STREET:
        p.box(a + .3, b - .3, -WY - 1.9, -WY - .2, 3.10, 3.22, "lak", SEA, .03)
        p.box(a + .5, b - .5, -WY - 1.5, -WY - .5, 3.085, 3.10, "lamp", "#ffe9c4", 0)
        for x in (a + .35, b - .35):
            p.cyl((x, -WY - 1.8, 3.2), (x, -WY - .15, 4.6), .025, "lak", FRAME, 8)
    p.box(H.FIELD[0] - .4, H.FIELD[1] + .4, WY + .1, WY + 1.8, 3.10, 3.22, "lak", SEA, .03)
    p.box(H.FIELD[0], H.FIELD[1], WY + .3, WY + 1.4, 3.085, 3.10, "lamp", "#ffe9c4", 0)
    return p, g


def koffer(p, x, y, z, yaw, col, kind=0, scale=1.0, mat="laknieuw"):
    q = Part()
    if kind == 0:                                                     # hard shell with ribs
        q.box(-.36, .36, -.13, .13, .04, .56, mat, col, .05)
        for k in range(6):
            q.box(-.30 + k * .12 - .012, -.30 + k * .12 + .012, -.137, .137, .08, .52, mat, col, .004)
        q.cyls([(-.10, 0, .56), (.10, 0, .56)], [(-.10, 0, .66), (.10, 0, .66)], .012, "steel", ALU, 6)
        q.cyl((-.12, 0, .66), (.12, 0, .66), .018, "rubber", INK, 8)
        for sx in (-1, 1):
            q.cyl((sx * .28, -.09, .025), (sx * .28, .09, .025), .03, "rubber", INK, 8)
    elif kind == 1:                                                   # a leather trunk with straps
        q.box(-.42, .42, -.18, .18, 0, .46, "fabric", col, .035)
        for sx in (-.22, .22):
            q.box(sx - .035, sx + .035, -.187, .187, -.004, .467, "fabric", "#5b3a22", .004)
            q.box(sx - .03, sx + .03, .186, .195, .26, .32, "steel", "#e8c15a", .004)
        q.pipe([(-.10, 0, .46), (-.08, 0, .52), (.08, 0, .52), (.10, 0, .46)], .016, "fabric", "#5b3a22", 7)
        q.quad((-.02, .1875, .20), (1, 0, 0), (0, 0, 1), .16, .12, "paint", col="#ffe07a") if False else None
    else:                                                             # a bag
        ell(q, (0, 0, .20), (.42, .19, .20), col, "fabric", 16, 10)
        q.pipe([(-.16, 0, .37), (-.12, 0, .52), (.12, 0, .52), (.16, 0, .37)], .016, "rubber", INK, 7)
    p.put(q, [(x, y, z)], yaw, scale)
    return p


BONES = "#bff3ff"


def rontgen():
    """A boy's bones on a dark screen, 1.5 wide and 1.05 high, facing +y, origin in the middle. He sits, arms up, and wears a cap."""
    p = Part()
    m = "bordlicht"
    y = .02
    def bot(a, b, r):
        a, b = np.array([a[0], y, a[1]]), np.array([b[0], y, b[1]])
        p.cyl(a, b, r, m, BONES, 7)
        for q in (a, b):
            for s in (-1, 1):
                d = unit(b - a)
                n = np.array([d[2], 0, -d[0]]) * s * r * .9
                p.ball(q + n, r * 1.35, m, BONES, 7, 5)
    ell(p, (0, y, .31), (.125, .01, .13), BONES, m, 20, 12)
    p.box(-.07, .07, y - .005, y + .008, .15, .22, m, BONES, .004)
    for s in (-1, 1):
        ell(p, (s * .05, y + .012, .32), (.033, .005, .038), "#06222e", m, 12, 8)
        bot((s * .10, .10), (s * .30, .19), .013)
        bot((s * .31, .21), (s * .40, .42), .011)
        for k in range(4):
            a = PI / 2 + (k - 1.5) * .28
            p.cyl((s * .41, y, .45), (s * .41 + .07 * math.cos(a), y, .45 + .07 * math.sin(a)), .006, m, BONES, 5)
        bot((s * .07, -.22), (s * .29, -.16), .017)
        bot((s * .31, -.17), (s * .27, -.42), .015)
        p.box(s * .27 - .015 + (-.0 if s < 0 else 0), s * .27 + s * .09, y - .004, y + .006, -.46, -.43, m, BONES, .003)
        for k in range(4):
            z = .07 - k * .055
            t = np.linspace(0, 1, 8)
            p.pipe(np.column_stack([s * (.012 + .10 * np.sin(t * PI * .55) * (1 - .1 * k)), t * 0 + y, z - .05 * t ** 2 + .01]), .008, m, BONES, 5)
    for k in range(8):
        p.box(-.017, .017, y - .004, y + .006, .11 - k * .042, .14 - k * .042, m, BONES, .003)
    p.box(-.075, .075, y - .004, y + .006, -.24, -.19, m, BONES, .01)
    ell(p, (.06, y + .004, -.09), (.035, .004, .03), "#ff7f9a", m, 12, 8)          # a sandwich in his belly
    p.box(-.66, .66, 0, .012, -.49, -.475, m, "#1f6d86", 0)
    return p


def inhoud(wat):
    """What is in a case, as the scanner sees it: the edge of the case and one funny thing in it. Size and origin as the bones."""
    p = Part()
    m, y = "bordlicht", .02
    p.pipe([(x, y - .008, z) for x, z in rrect(-.60, .60, -.40, .34, .09)], .012, m, "#2f8fa8", 6, True)
    p.pipe([(-.14, y - .008, .34), (-.14, y - .008, .43), (.14, y - .008, .43), (.14, y - .008, .34)], .010, m, "#2f8fa8", 6)
    p.box(-.66, .66, 0, .012, -.49, -.475, m, "#1f6d86", 0)
    e = lambda x, z, rx, rz, c=BONES, d=0.: ell(p, (x, y + d, z), (rx, .008, rz), c, m, 18, 10)
    if wat == "Beer":
        e(0, -.16, .17, .17, "#ffb46a"); e(0, .10, .14, .13, "#ffb46a")
        for s in (-1, 1):
            e(s * .11, .21, .055, .055, "#ffb46a"); e(s * .19, -.10, .05, .10, "#ffb46a"); e(s * .11, -.31, .07, .06, "#ffb46a")
            e(s * .05, .13, .014, .018, "#06222e", .012)
        e(0, .06, .05, .04, "#ffe2bd", .010); e(0, .075, .018, .013, "#06222e", .020); e(0, -.15, .09, .10, "#ffe2bd", .010)
    elif wat == "Dino":
        p.pipe([(-.46, y, -.02), (-.30, y, -.12), (-.10, y, -.10), (.10, y, -.06), (.24, y, .06), (.30, y, .18)], .018, m, "#8dff7a", 7)
        for k in range(7):
            x = -.14 + k * .05
            p.pipe([(x, y, -.09 + k * .008), (x + .03, y, -.20), (x + .06, y, -.24)], .008, m, "#8dff7a", 5)
        e(.36, .20, .11, .07, "#8dff7a"); e(.33, .23, .02, .02, "#06222e", .012)
        for k in range(5):
            p.cyl((.33 + k * .03, y + .004, .15), (.335 + k * .03, y + .004, .12), .006, m, "#ffffff", 4)
        for x in (-.10, .12):
            p.pipe([(x, y, -.10), (x + .05, y, -.24), (x, y, -.36), (x + .07, y, -.37)], .014, m, "#8dff7a", 6)
    elif wat == "Eend":
        e(-.03, -.14, .24, .15, "#ffe04a"); e(.15, .08, .12, .115, "#ffe04a"); e(.29, .06, .08, .035, "#ff9a3a"); e(.18, .11, .018, .022, "#06222e", .012)
        e(-.08, -.12, .12, .07, "#ffd02a", .010)
        for k in range(3):
            e(-.42 + k * .10, .16 + .05 * k, .035 + .008 * k, .035 + .008 * k, "#9fe4ff")
    else:                                                       # a banana, a pair of socks, a toothbrush
        a = np.linspace(PI * 1.12, PI * 1.88, 12)
        p.pipe(np.column_stack([-.20 + .22 * np.cos(a), a * 0 + y, .16 + .30 * np.sin(a)]), .045, m, "#ffe04a", 9)
        for s in (0, 1):
            x = .16 + s * .20
            p.pipe([(x, y, .20), (x, y, -.04), (x + .10, y, -.10)], .045, m, "#ff7f9a" if s else "#9fe4ff", 9)
            p.pipe([(x - .04, y + .01, .14), (x + .04, y + .01, .14)], .012, m, "#ffffff", 5)
        p.cyl((-.40, y, -.30), (.30, y, -.30), .014, m, "#b0ffcf", 6)
        for k in range(5):
            p.cyl((.18 + k * .028, y, -.29), (.18 + k * .028, y, -.23), .008, m, "#ffffff", 4)
    return p


def binnen():
    p = Part()
    rng = np.random.default_rng(11)
    # check-in: desks with scales, screens, a wall of coloured panels behind them
    for i, x in enumerate(H.DESKS):
        c = (SEA, SUN, "#e4572e", "#5b9a3c")[i]
        p.box(x - .95, x + .35, -6.3, -5.4, FL, 1.05, "gloss", c, .05)
        p.box(x - 1.0, x + .40, -6.35, -5.35, 1.05, 1.12, "stone", "#f3efe4", .015)
        p.box(x + .42, x + .98, -7.6, -5.4, FL, .34, "steel", "#aeb7bc", .02)
        strook(p, x + .46, x + .94, -7.5, -5.5, .345, "rubber", "#2c3136")
        p.box(x - .45, x - .10, -6.2, -6.15, 1.16, 1.42, "rubber", INK, .01)
        p.box(x - .85, x + .45, -7.92, -7.86, 2.5, 3.1, "rubber", INK, .02)
        p.cyls([(x - .7, -7.89, 3.1), (x + .3, -7.89, 3.1)], [(x - .7, -7.89, 4.6), (x + .3, -7.89, 4.6)], .012, "steel", ALU, 6)
        words(p, ("DINO", "ZON", "SNEEUW", "RUIMTE")[i], x - .2, -7.85, 2.8, .30, ("#8dff7a", "#ffe04a", "#9fe4ff", "#ffb0f0")[i], .012, "bordlicht", 0, 1.1)
        koffer(p, x + .7, -6.6, .345, .2, ("#e4572e", "#2f7fd0", "#8a4fbf", "#f3b61f")[i], i % 2)
        for k in range(2):                                      # ropes that show where to stand
            p.lathe([(.16, 0), (.16, .02), (.03, .04), (.025, .92), (.045, .95), (.001, 1.0)], "goud", "#ffffff", 14, (x - 1.2 + k * 2.6, -3.9, FL))
        s_ = np.linspace(0, 1, 9)
        p.pipe(np.column_stack([x - 1.2 + 2.6 * s_, s_ * 0 - 3.9, .92 - .22 * np.sin(PI * s_)]), .02, "fabric", "#c22f3a", 7) if i < 3 else None
    # the belt: rails, rollers at the turn, skirts; the rubber runs (slot band, coordinates in metres)
    line = [(-30.4, H.BELT, H.BZ)] + [(x, H.BELT, H.BZ) for x in (-20, -10, 0, 8)] + [(H.BX - 1.4, H.BELT, H.BZ)]
    turn = [(H.BX - 1.4 + 1.4 * math.sin(a), H.BELT + 1.4 - 1.4 * math.cos(a), H.BZ) for a in np.linspace(0, PI / 2, 10)[1:]]
    tail = [(H.BX, y, H.BZ) for y in (0, 11.0, 12.4)] + [(H.BX, 14.2, .96), (H.BX, 15.9, .98), (H.BX, 17.0, .60)]
    path = np.array(line + turn + tail, float)
    d = np.gradient(path, axis=0)
    n = unit(np.column_stack([-d[:, 1], d[:, 0], d[:, 0] * 0]))
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
    lo, hi = path - n * H.BW, path + n * H.BW
    p.sheet(np.stack([lo, hi], 1), "band", "#ffffff", np.stack([np.column_stack([L, L * 0]), np.column_stack([L, L * 0 + 1])], 1), True)
    for s in (-1, 1):
        q = path + n * s * (H.BW + .05)
        p.sweep(q, [(-.05, -.46), (.05, -.46), (.05, .05), (-.05, .05)], "steel", "#aab3b9", up=UP)
        p.sweep(q + [0, 0, .07], [(-.055, -.02), (.055, -.02), (.055, .02), (-.055, .02)], "rubber", SUN, up=UP)
    for x, y in ((H.BX, 14.0), (H.BX, 16.3)):
        for s in (-1, 1):
            p.cyl((x + s * .66, y, 0), (x + s * .66, y, .8), .05, "steel", "#8d969c", 10)
    p.box(-12.3, -10.5, H.BELT + .72, H.BELT + 1.5, FL, .27, "traanplaat", "#ffffff", .02)
    p.box(-12.3, -10.5, H.BELT + 1.44, H.BELT + 1.5, .20, .275, "rubber", SUN, .005)
    a = np.array([(-.5, -.16), (.1, -.16), (.1, -.36), (.55, 0), (.1, .36), (.1, .16), (-.5, .16)])      # an arrow of light: get on here
    q = Part().plate(a, (), .05, .05, "bordlicht", "#54ff8c")
    p.put(q, [(-11.4, H.BELT + .10, 2.45)], 0, 1.4, R=None)
    p.put(Part().plate(a, (), .03, .06, "bordlicht", "#54ff8c"), [(-11.4, H.BELT - .82, 1.4)], R=STAND, scale=1.3)
    # cases that lie on it already, behind the desks
    for k, (x, c) in enumerate(((-29, "#2f7fd0"), (-26.2, "#e4572e"), (-22.6, "#f3b61f"), (-19, "#7a4a2a"), (-15.4, "#e8559a"))):
        pass
    # the scanner
    x0, x1 = H.SCAN
    y = H.BELT
    p.box(x0, x1, y - 1.25, y - .75, FL, 2.5, "gloss", "#f1f3f2", .06)
    p.box(x0, x1, y + .75, y + 1.3, FL, 2.5, "gloss", "#f1f3f2", .06)
    p.box(x0, x1, y - .8, y + .8, 2.05, 2.5, "gloss", "#f1f3f2", .06)
    for x in (x0 - .01, x1 + .01):
        p.box(x - .02, x + .02, y - .8, y + .8, 2.0, 2.12, "gloss", SEA, .01)
        for k in range(9):
            o = -.68 + k * .17
            p.box(x - .006, x + .006, y + o - .08, y + o + .08, 1.12, 2.05, "rubber", "#30363c", 0)
    p.box(x0 + .4, x1 - .4, y + 1.30, y + 1.36, 1.05, 2.25, "rubber", INK, .03)
    p.box(x0 + .5, x1 - .5, y + 1.355, y + 1.366, 1.14, 2.16, "bordlicht", "#06222e", 0)
    p.box(x0 + .3, x1 - .3, y - .45, y + .45, 2.5, 2.62, "gloss", SEA, .03)
    p.lathe([(.12, 0), (.11, .10), (.06, .17), (.001, .19)], "knipper", "#ffb020", 16, (x0 + .5, y, 2.62))
    p.lathe([(.12, 0), (.11, .10), (.06, .17), (.001, .19)], "knipper", "#ffb020", 16, (x1 - .5, y, 2.62))
    q = Part()                                                                # a sign: a case with an eye that looks into it
    q.plate(rrect(-.34, .34, -.24, .24, .06), (), 0, .03, "bordlicht", "#ffffff")
    q.plate(circle(0, 0, .15, 24), (), .012, .02, "bordlicht", "#0f8f9c")
    q.plate(circle(0, 0, .06, 16), (), .022, .02, "bordlicht", "#0b1f2a")
    p.put(q, [((x0 + x1) / 2, y + .5, 2.95)], R=STAND)
    # tunnel under the gate: rings of coloured light
    for k, x in enumerate(np.arange(DX + .8, H.BX - 1.3, 1.1)):
        c = ("#ff4f8b", "#ffb21e", "#4fe08a", "#38b6ff", "#a46bff")[k % 5]
        p.pipe([(x, y - .8, .1), (x, y - .8, 2.0), (x, y + .8, 2.0), (x, y + .8, .1)], .03, "bordlicht", c, 6)
    for k, yy in enumerate(np.arange(-7.2, 10.4, 1.1)):
        c = ("#ff4f8b", "#ffb21e", "#4fe08a", "#38b6ff", "#a46bff")[(k + 1) % 5]
        p.pipe([(H.BX - .9, yy, .1), (H.BX - .9, yy, 2.0), (H.BX + .9, yy, 2.0), (H.BX + .9, yy, .1)], .03, "bordlicht", c, 6)
    # the board of departures: pictures and names, both sides
    bx, bz = 1.0, 6.1
    p.box(bx - 3.6, bx + 3.6, -.16, .16, bz - 1.5, bz + 1.5, "rubber", "#171b20", .05)
    p.cyls([(bx - 3, 0, bz + 1.5), (bx + 3, 0, bz + 1.5)], [(bx - 3, 0, 10.6), (bx + 3, 0, 10.6)], .025, "steel", ALU, 8)
    rows = (("10:15", "DINO-EILAND", "#8dff7a"), ("10:40", "KERSTDORP", "#9fe4ff"), ("11:05", "PIRATENEILAND", "#ffb04a"), ("11:30", "GOUDSTAD", "#ffe04a"), ("12:00", "DE MAAN", "#ffb0f0"))
    for s in (0, PI):
        q = Part()
        q.box(-3.45, 3.45, .16, .175, .98, 1.38, "bordlicht", "#ffb21e", 0)
        words(q, "VERTREK", -1.9, .18, 1.18, .34, "#171b20", .012, "bordlicht", 0)
        t = np.array([(-.5, -.06), (-.1, -.06), (-.34, -.34), (-.22, -.34), (.16, -.06), (.42, -.06), (.52, 0), (.42, .06), (.16, .06), (-.22, .34), (-.34, .34), (-.1, .06), (-.42, .06), (-.54, .18), (-.6, .18), (-.54, 0)])
        q.put(Part().plate(t, (), .01, .012, "bordlicht", "#171b20"), [(2.9, .176, 1.18)], R=STAND @ rotz(.4), scale=.5)
        for k, (tijd, naam, c) in enumerate(rows):
            z = .72 - k * .46
            q.box(-3.45, 3.45, .16, .168, z - .19, z + .19, "bordlicht", "#101a22" if k % 2 else "#0c141b", 0)
            words(q, tijd, -2.9, .17, z, .27, "#ffffff", .012, "bordlicht", 0)
            words(q, naam, -.55, .17, z, .27, c, .012, "bordlicht", 0, 3.4)
            q.put(Part().plate(circle(0, 0, .09, 16), (), .01, .012, "bordlicht", c), [(3.1, .17, z)], R=STAND)
            words(q, str(k + 1), 2.45, .17, z, .27, "#ffffff", .012, "bordlicht", 0)
        p.put(q, [(bx, 0, bz)], s)
    # information: a round desk, a globe that shines on a post
    p.lathe([(1.10, 0), (1.10, .10), (1.02, .14), (1.06, .98), (1.18, 1.02), (1.18, 1.08), (.70, 1.09), (.70, 0)], "gloss", SUN, 44, (-4.5, 2.5, FL))
    p.lathe([(1.02, .0), (1.02, .06)], "lamp", "#fff0c8", 44, (-4.5, 2.5, FL + .88))
    p.cyl((-4.5, 2.5, FL), (-4.5, 2.5, 2.9), .05, "steel", ALU, 12)
    ell(p, (-4.5, 2.5, 3.3), (.42, .42, .42), "#1f8fd0", "bordlicht", 28, 16)
    for a, b, r in ((.3, .4, .19), (1.6, -.2, .16), (2.7, .5, .21), (4.1, .1, .23), (5.3, -.5, .14)):
        d_ = np.array([math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b)])
        ell(p, np.array([-4.5, 2.5, 3.3]) + d_ * .345, (r, r, r * .8), "#4fc05a", "bordlicht", 12, 8)
    # ice and cocoa: counter with tubs, a cone as high as a man
    p.box(-30.6, -23.6, 8.0, 8.8, FL, 1.0, "gloss", "#ff7fae", .05)
    p.box(-30.7, -23.5, 7.92, 8.88, 1.0, 1.08, "stone", "#fff6ea", .015)
    for k in range(9):
        p.box(-30.4 + k * .76, -30.4 + k * .76 + .38, 7.93, 7.99, .15, .95, "gloss", "#fff6ea", .01)
        c = ("#fff3c9", "#f7a8c4", "#7a4526", "#a8e0b0", "#ffd35a", "#c79ae8", "#ff8f6b", "#9fd8f2", "#fbe6d0")[k]
        ell(p, (-30.1 + k * .72, 8.45, 1.13), (.26, .22, .14), c, "gloss", 14, 8)
    p.box(-30.6, -23.6, 10.2, 10.75, FL, 2.2, "wood", WOODC, .02)
    for k in range(3):
        p.box(-30.4, -23.8, 10.05, 10.2, .9 + k * .45, .93 + k * .45, "wood", CREAM2, .005)
        for j in range(18):
            p.lathe([(.05, 0), (.06, .16), (.052, .16), (.042, .02)], "gloss", ("#ff7fae", "#ffd35a", "#8fd6c4")[(j + k) % 3], 10, (-30.2 + j * .37, 10.12, .93 + k * .45))
    p.lathe([(.02, 0), (.42, 1.25), (.46, 1.27), (.46, 1.36), (.38, 1.38)], "paint", "#e2a55a", 24, (-22.6, 8.4, FL + .1))
    for z, r, c in ((1.62, .46, "#f7a8c4"), (2.12, .40, "#fff3c9"), (2.55, .31, "#7a4526")):
        ell(p, (-22.6, 8.4, z), (r, r, r * .85), c, "gloss", 20, 12)
    p.ball((-22.6, 8.4, 2.9), .11, "gloss", "#e0202c", 14, 8)
    for x in (-29, -26.6, -24.2):
        table(p, x, 5.6, FL) if False else None
        p.lathe([(.28, 0), (.27, .03), (.035, .05), (.035, .70), (.40, .72), (.40, .75)], "steel", "#dfe4e6", 24, (x, 5.7, FL))
        for a in (.6, 2.7, 4.8):
            p.lathe([(.18, 0), (.17, .02), (.025, .04), (.025, .42), (.19, .44), (.19, .50), (.15, .53)], "gloss", ("#ff7fae", SEA, SUN)[int(a) % 3], 18, (x + .72 * math.cos(a), 5.7 + .72 * math.sin(a), FL))
    # trees in tubs with a bench round them
    for x, y in ((-16.0, 4.6), (-7.5, 4.6), (4.2, -4.4)):
        p.lathe([(1.08, .34), (1.10, .38), (1.10, .44), (1.06, .46), (.70, .46), (.70, .40)], "wood", WOODC, 36, (x, y, FL))
        p.lathe([(.86, 0), (.80, .34)], "gloss", SEA, 36, (x, y, FL))
        p.lathe([(.70, .40), (.62, .62), (.57, .62), (.001, .56)], "stone", "#5d4a36", 30, (x, y, FL))
        for k in range(3):
            a = k * 2.1 + x
            t = np.linspace(0, 1, 7)
            P = np.column_stack([x + .12 * np.cos(a) + .5 * np.cos(a) * t ** 1.6, y + .12 * np.sin(a) + .5 * np.sin(a) * t ** 1.6, FL + .5 + (2.3 + .4 * k) * t])
            p.pipe(P, .055, "bark", "#8c7259", 8)
            e = P[-1]
            groen(p, e - [.85, .85, .45], e + [.85, .85, .7], 420, rng, .26)
    # seats at the gate, in rows that look at the planes
    for j, x in enumerate((18.0, 21.0, 24.0, 27.0)):
        for k in range(3):
            c = (SUN, SEA, "#e4572e")[(j + k) % 3]
            xx = x - .62 + k * .62
            p.box(xx - .27, xx + .27, 5.35, 5.9, DECK + .38, DECK + .46, "fabric", c, .035)
            p.boxes([[xx - .27, xx + .27, 5.20, 5.28, DECK + .44, DECK + .98]], "fabric", c, .035, rotx(.14))
        p.box(x - .95, x + .95, 5.55, 5.65, DECK + .30, DECK + .37, "steel", "#8d969c", .01)
        for s in (-1, 1):
            p.box(x + s * .8 - .03, x + s * .8 + .03, 5.35, 5.9, DECK, DECK + .32, "steel", "#8d969c", .01)
    p.box(28.4, 29.9, -3.4, -2.6, DECK, DECK + 1.02, "gloss", SEA, .05)
    p.box(28.3, 30.0, -3.5, -2.5, DECK + 1.02, DECK + 1.09, "stone", "#f3efe4", .015)
    p.box(31.55, 31.72, -4.6, -1.6, DECK + 2.0, DECK + 3.0, "rubber", INK, .03)
    q = Part()
    words(q, "1", 0, .0, 0, .8, "#171b20", .02, "bordlicht", 0)
    q.box(-1.4, 1.4, -.03, -.004, -.42, .42, "bordlicht", SUN, 0)
    p.put(q, [(31.5, -3.1, DECK + 2.5)], PI / 2)
    # spy-glasses at the window
    for x in (19.5, 23.0, 26.5):
        p.lathe([(.24, 0), (.22, .03), (.06, .06), (.055, 1.0)], "lak", SEA, 18, (x, 10.1, DECK))
        p.boxes([[x - .14, x + .14, 9.85, 10.45, DECK + 1.02, DECK + 1.24]], "gloss", SUN, .05, rotx(.08))
        for s in (-1, 1):
            p.cyl((x + s * .07, 10.44, DECK + 1.10), (x + s * .07, 10.52, DECK + 1.10), .05, "steel", ALU, 12)
    # a play plane for whoever has to wait: wings to slide off
    q = Part()
    q.lathe([(.05, -1.5), (.30, -1.0), (.48, -.2), (.50, .6), (.36, 1.1), (.12, 1.3)], "gloss", "#e4572e", 24)
    r = Part().put(q, [(0, 0, 0)], R=along((0, 0, 0), (1, 0, 0)))
    r.box(-.25, .45, -1.7, 1.7, -.10, .02, "gloss", SUN, .05)
    r.box(-1.45, -1.05, -.65, .65, .05, .13, "gloss", SUN, .03)
    r.box(-1.45, -1.0, -.045, .045, .1, .75, "gloss", SUN, .03)
    r.lathe([(.36, .30), (.33, .34), (.34, .52), (.30, .52)], "rubber", "#2c3136", 20, (0, 0, .15))
    p.put(r, [(17.0, -6.6, DECK + .62)], -.6)
    p.cyl((17.0, -6.6, DECK), (17.0, -6.6, DECK + .3), .14, "steel", "#8d969c", 14)
    # pictures on the inside of the west wall: a bright map of the island, waves and sun
    q = Part()
    q.box(-4.2, 4.2, 0, .05, -1.7, 1.7, "gloss", "#2aa7c9", .02)
    t = np.linspace(0, 2 * PI, 60)[:-1]
    e = np.column_stack([(2.9 + .35 * np.sin(3 * t) + .22 * np.cos(5 * t + 1)) * np.cos(t), (1.05 + .13 * np.sin(4 * t + .5) + .10 * np.cos(7 * t)) * np.sin(t)])
    q.put(Part().plate(e * 1.07, (), .02, .02, "gloss", "#ffe2a3"), [(0, .05, 0)], R=STAND)
    q.put(Part().plate(e, (), .035, .02, "gloss", "#63b457"), [(0, .05, 0)], R=STAND)
    for x, z, c, r in ((-1.6, .3, "#8a8f94", .34), (-1.2, .15, "#ffffff", .2), (1.0, -.3, "#ffb21e", .16), (1.9, .25, "#e4572e", .16), (.1, -.5, "#8a4fbf", .14), (-.3, .45, "#2a7f4a", .24)):
        q.put(Part().plate(ster(r, .6, 5) if r < .2 else np.array([(-r, -r * .6), (r, -r * .6), (0, r)]), (), .05, .02, "gloss", c), [(x, .06, z)], R=STAND)
    p.put(q, [(-WX + .12, -1.0, 4.6)], -PI / 2)
    # a mobile of paper planes under the roof
    for k in range(9):
        x, y_, z = -20 + k * 4.6, 2.4 * math.sin(k * 2.2), 7.0 + 1.0 * math.cos(k * 1.7)
        c = ("#ffffff", SUN, "#ff7fae", "#8fd6c4")[k % 4]
        V = np.array([(.8, 0, 0), (-.6, -.55, .10), (-.6, 0, -.02), (-.6, .55, .10), (-.6, 0, -.30)])
        q = Part()
        for t in ((0, 1, 2), (0, 2, 3), (0, 2, 4)):
            q.add("paint", V, [t], None, None, rgb(c))
            q.add("paint", V, [t[::-1]], None, None, rgb(c))
        p.put(q, [(x, y_, z)], .5 + .4 * math.sin(k), 1.3)
        p.cyl((x, y_, z), (x, y_, H.roof(y_) - .05), .006, "steel", ALU, 4)
    return p


def deur():
    """One leaf of a sliding door, 2 m wide; in the game its origin lies in the opening and it runs along its own +y."""
    p = Part()
    q = Part()
    for a, b, c, d in ((-1, 1, 0, .10), (-1, 1, 2.72, 2.84), (-1, -.92, 0, 2.84), (.92, 1, 0, 2.84), (-1, 1, 1.0, 1.05)):
        q.box(a, b, -.035, .035, c, d, "lak", FRAME, .008)
    q.box(-.5, .5, -.04, .04, 1.35, 1.75, "gloss", SUN, .04)
    q.quad((0, .0, 1.86), (1, 0, 0), (0, 0, 1), 1.84, 1.62, "glass", col="#d9ecee")
    q.quad((0, .0, .55), (1, 0, 0), (0, 0, 1), 1.84, .9, "glass", col="#d9ecee")
    p.put(q, [(0, 0, 0)], PI / 2)
    return p


def bouw():
    a, g = buiten()
    return dict(Hal=a, HalGlas=g, HalBinnen=binnen(), HalDeur=deur(), Rontgen=rontgen(), **{"Inhoud" + n: inhoud(n) for n in ("Beer", "Dino", "Eend", "Banaan")})


loose("HalDeur", "Hal", "InhoudBeer", "InhoudDino", "InhoudEend", "InhoudBanaan")


def foto(obs, out, put):
    for n in ("Hal", "HalGlas", "HalBinnen"):
        put(n, 0, 0)
    for a, b in H.STREET:
        put("HalDeur", a + 1 - 1.6, -WY - .22, FL, PI / 2)
        put("HalDeur", b - 1 + 1.6, -WY - .22, FL, -PI / 2)
    put("HalDeur", H.FIELD[0] - .7, WY + .22, FL, PI / 2)
    put("HalDeur", H.FIELD[1] + .7, WY + .22, FL, -PI / 2)
    put("Rontgen", (H.SCAN[0] + H.SCAN[1]) / 2, H.BELT + 1.37, 1.65)
    to_blender(Part().box(-120, 120, -90, 90, -.2, 0, "stone", "#a9adaf", 0), "grond", material)
    stage(0)
    beeld(out / "hal1.png", (-34, 46, 7), (4, 0, 5.2), 26)
    beeld(out / "hal2.png", (-24, -38, 3), (4, -6, 4.4), 24)
    beeld(out / "hal3.png", (-14, 9, 2.6), (6, -8, 2.4), 19, (1100, 700), 90)
    beeld(out / "hal4.png", (-8.5, -3.8, 1.9), (0, -9, 1.7), 22, (1100, 700), 90)
    beeld(out / "hal5.png", (30, 8.5, 4.6), (4, -4, 2.6), 19, (1100, 700), 90)
    beeld(out / "hal6.png", (28, 24, 2.4), (21, 8, 2.2), 24)


if __name__ == "__main__":
    go(bouw(), foto)
