"""The two stations of the new islands (13 the airport, 14 the stadium): the same rules as in halte.py. There is no solid building: he walks under it and through it."""
from werk import *
from eiland import voetbal, vliegtuig, schroef, SCHROEVEN, ster, WIT, TEAL, ORANGE, GEEL, ZWART, ROOD

def vliegveld(h):
    """An old airliner on its wheels: one wing is the roof over the platform, the other the roof over the square. He walks under its belly."""
    p = h.p; C, Z = 3.5, 5.55
    v = Part(); vliegtuig(v, naam=True); p.put(v, [(0, C, Z)])
    h.sign = (0, C - 2.47, Z + .47, .95)
    for s in (-1, 1):                                                  # the clock in the star on its tail
        h.clock(-11.15, C + s * .24, Z + 3.55, 0 if s < 0 else 180, .66)
    # a gay path between the wheels, from the platform to the square: arrows that need no reading
    for k in range(6):
        y = -.9 + k * 2.3; o = np.array([(-.75, y), (0, y + .75), (.75, y), (.75, y + .55), (0, y + 1.3), (-.75, y + .55)]) + [3.4, 0]; p.plate(o, (), .035, .03, "lak", ORANGE if k % 2 else TEAL)
    # the stair truck at its back door, and a wind sock that tells where the wind comes from is the airfield's own
    q = Part(); wide = .85
    for k in range(16):
        q.box(-1.0 - k * .33, -.66 - k * .33, -wide, wide, 4.55 - k * .285 - .06, 4.55 - k * .285, "rubber", "#3a4248", .01)
    for s in (-1, 1):
        q.sweep([(.2, s * wide, 4.42), (-.7, s * wide, 4.42), (-6.1, s * wide, -.02 + .1)], [(-.05, -.16), (.05, -.16), (.05, .16), (-.05, .16)], "lak", GEEL, True, up=(0, 1, 0), hard=20)
        for x, z in ((.1, 4.5), (-.7, 4.5), (-2.05, 3.35), (-3.4, 2.18), (-4.75, 1.0), (-6.0, .0)):
            q.cyl((x, s * wide, z), (x, s * wide, z + 1.0), .022, "chroom", WHITE, 8)
        q.pipe([(.1, s * wide, 5.5), (-.7, s * wide, 5.5), (-6.0, s * wide, 1.0)], .03, "chroom", WHITE, 8)
    q.box(-.75, .25, -wide, wide, 4.47, 4.55, "rubber", "#3a4248", .01); q.box(-3.6, .1, -.9, .9, .45, .85, "lak", ORANGE, .06)
    for x in (-3.0, -.6):
        for s in (-1, 1):
            turned(q, [(.2, 0), (.40, 0), (.44, .06), (.44, .20), (.40, .26), (.2, .26)], (x, s * .74, .44), "y", "rubber", "#17181a", 24, s=s); turned(q, [(.02, .05), (.24, .05), (.24, .2), (.02, .24)], (x, s * .74, .44), "y", "lak", WIT, 18, s=s)
    for a, b in (((-.4, 0, .8), (-2.8, 0, 2.6)), ((-2.6, 0, .8), (-.3, 0, 4.3))):
        for s in (-.6, .6):
            q.cyl(np.array(a) + [0, s, 0], np.array(b) + [0, s, 0], .06, "ijzer", "#3a3f45", 10)
    p.put(q, [(-5.4, C + 2.62, 0)], yaw=-PI / 2)                          # its top at the back door, its foot on the square
    # cases that wait on a cart
    for x, y in ((8.2, C), (-.7, C - 1.9), (-.7, C + 1.9)):
        h.solid.append((x, y, .75))
    h.solid += [(-5.4, C + 3.6, .9), (-5.4, C + 5.2, .9)]
    for x, y in ((1.0, C - 5.0), (.6, C - 9.0), (1.0, C + 5.0), (.6, C + 9.0)):
        h.lights.append((x, y, 3.95))
    h.half, h.depth = -9.0, 0.0


def stadion(h):
    """A goal as large as a house: he comes off the train and walks through it to the stadium. The ball has just gone in."""
    p, rng = h.p, h.rng; W, H, D, T = 12.0, 8.0, 9.4, 3.0
    for s in (-1, 1):
        p.cyl((s * W, 0, 0), (s * W, 0, H + .30), .30, "lak", WIT, 28); turned(p, [(.75, 0), (.75, .22), (.42, .30), (.31, .32)], (s * W, 0, 0), "z", "ijzer", "#3a3f45", 28)
        p.pipe([(s * W, 0, H), (s * W, T, H), (s * W, T + .5, H - .15), (s * W, D, .05)], .11, "lak", WIT, 14); p.pipe([(s * W, 0, .12), (s * W, D, .12)], .09, "lak", WIT, 10)
        h.solid += [(s * W, 0., .5), (s * W, D, .3)]
    p.cyl((-W, 0, H), (W, 0, H), .30, "lak", WIT, 28); p.cyl((-W, T, H), (W, T, H), .07, "lak", WIT, 10)
    # the net: over the top, down the back, and at both sides; in the middle it is tied up like a curtain
    gat, hoog = 4.2, 4.6
    def rug(t):                                                         # along the net from the bar to the ground
        L1, L2 = T, math.hypot(D - T, H); d = t * (L1 + L2)
        return (0., H) if d <= 0 else (d, H - .35 * math.sin(PI * d / L1)) if d < L1 else (T + (D - T) * (d - L1) / L2 + .30 * math.sin(PI * (d - L1) / L2), H * (1 - (d - L1) / L2))
    BAL = np.array([6.6, T + 2.35, 5.55]); br = 1.75
    def punt(x, t):
        y, z = rug(t); q = np.array([x, y, z]); d = q - BAL; n = np.linalg.norm(d)                 # the ball bulges it
        out = np.array([0, .82, .57]); m = np.dot(d, out); rad = np.linalg.norm(d - out * m)
        want = math.sqrt(max(0, 1 - (rad / br) ** 2)) * br if rad < br else 0; far = max(0., 1 - rad / (br * 2.2)) ** 1.5 * br * .9
        if max(want, far) > m and rad < br * 2.2:
            q = q + out * (max(want, far) - m + (.05 if want > far else 0.)) * (1 if want >= far else .8)
        if abs(x) < gat and z < hoog:                                     # gathered to both sides
            k = 1 - z / hoog; q[0] = math.copysign(gat + (abs(x) - gat) * (1 - min(1, k * 2.6 + .15)) * .5, x if x else 1)
        return q
    A, B = [], []; xs = np.linspace(-W, W, 49); ts = np.linspace(0, 1, 27); G = np.array([[punt(x, t) for t in ts] for x in xs])
    for i in range(len(xs)):
        for j in range(len(ts) - 1):
            A.append(G[i, j]); B.append(G[i, j + 1])
    for i in range(len(xs) - 1):
        for j in range(1, len(ts)):
            if xs[i] < 0 < xs[i + 1] or np.linalg.norm(G[i, j] - G[i + 1, j]) > 1.3:
                continue
            A.append(G[i, j]); B.append(G[i + 1, j])
    for s in (-1, 1):
        for y in np.arange(.5, D, .5):
            top = H - .02 if y < T else H * (1 - (y - T) / (D - T)); A.append((s * W, y, .1)); B.append((s * W, y, max(.12, top)))
        for z in np.arange(.5, H, .5):
            far = T + (D - T) * (1 - z / H); A.append((s * W, 0, z)); B.append((s * W, far, z))
    keep = [k for k in range(len(A)) if np.linalg.norm(np.asarray(A[k]) - B[k]) > .03]
    p.cyls(np.array([A[k] for k in keep]), np.array([B[k] for k in keep]), .022, "stof", "#f4f6f6", 5, None, False)
    for s in (-1, 1):                                                   # the two bunches with a black and white ribbon
        p.pipe([punt(s * (gat - .02), t) for t in np.linspace(.55, 1, 9)], .10, "stof", "#f4f6f6", 9); q = punt(s * (gat - .02), .74); turned(p, [(.10, -.14), (.17, -.08), (.17, .08), (.10, .14)], tuple(q), "z", "stof", ZWART, 16); h.solid.append((s * (gat + .1), 7.4, .35))
    voetbal(p, BAL, br, rotz(.4) @ rotx(.5))
    # the name on the bar, the clock in a small ball on top, flags along the bar
    p.box(-4.9, 4.9, -.44, -.30, H - .75, H + .75, "lak", ZWART, .05); p.box(-4.8, 4.8, -.46, -.43, H - .65, H + .65, "lak", "#2f9a4c", .02); h.sign = (0, -.50, H, 1.0)
    p.cyl((0, 0, H + .3), (0, 0, H + 1.0), .12, "lak", WIT, 12); turned(p, [(1.0, -.17), (1.08, -.12), (1.08, .12), (1.0, .17)], (0, 0, H + 1.95), "y", "lak", ZWART, 40)
    for s in (-1, 1):
        turned(p, [(.02, .10), (1.0, .17)], (0, 0, H + 1.95), "y", "lak", WIT, 40, s=s); h.clock(0, s * .22, H + 1.95, 0 if s < 0 else 180, .95)
    for k, x in enumerate(np.concatenate([np.linspace(-11.4, -5.8, 5), np.linspace(5.8, 11.4, 5)])):
        p.cyl((x, 0, H + .2), (x, 0, H + 2.5), .035, "lak", WIT, 8); c = (ZWART, WIT, "#2f9a4c")[k % 3]; P = np.array([[(x - .02 - u * 1.25, .10 * math.sin(u * 6 + k) * (u + .15), H + 2.45 - .06 * u - v * .75) for v in (0, 1)] for u in np.linspace(0, 1, 9)]); p.sheet(P, "stof", c, None, True, two=True)
    # the bench of the reserves is where one waits: two of them on the platform
    for cx in (-7.6, 7.6):
        a = np.linspace(-.10, PI * .62, 13); arc = [(-2.55 - 1.15 * math.sin(max(0, t)) * 1.35 - 0, P0 + .02 + 2.55 * (1 - math.cos(t)) / 1.37 if False else P0 + 2.45 * math.sin(min(PI / 2, t * .82 + .08))) for t in a]
        arc = [(-2.35, P0), (-2.35, P0 + 1.2), (-2.45, P0 + 1.8), (-2.75, P0 + 2.2), (-3.2, P0 + 2.42), (-3.9, P0 + 2.48)]
        for x in (cx - 2.9, cx, cx + 2.9):
            p.sweep([(x, a_, b_) for a_, b_ in arc], [(-.05, -.05), (.05, -.05), (.05, .05), (-.05, .05)], "lak", "#2f9a4c", True, up=(1, 0, 0), hard=60)
        h.g.sheet(np.array([[(x, a_ - .03, b_ - .03) for a_, b_ in arc] for x in (cx - 2.9, cx + 2.9)]), "glas", rgb("#d8ece6"), None, True)
        p.box(cx - 2.7, cx + 2.7, -3.05, -2.60, P0 + .40, P0 + .48, "plankhout", "#d99a55", .02)
        for x in (cx - 2.3, cx, cx + 2.3):
            p.box(x - .04, x + .04, -3.0, -2.65, P0, P0 + .41, "ijzer", "#3a3f45", .01)
        for k in range(6):
            p.box(cx - 2.6 + k * .9, cx - 1.9 + k * .9, -2.62, -2.56, P0 + .55, P0 + 1.25, "stof", ZWART if k % 2 else WIT, .03)
        h.solid += [(cx + d, -2.6, .45) for d in (-2.3, -1.15, 0, 1.15, 2.3)]
    p.pipe([(-W + .4, .05, H - .42), (-5.2, .05, H - .42)], .05, "schijn", "#fff1cf", 7); p.pipe([(5.2, .05, H - .42), (W - .4, .05, H - .42)], .05, "schijn", "#fff1cf", 7)
    for x in (-9, -3, 3, 9):
        h.lights.append((x, .6, H - .5)); h.lights.append((x * .8, 5.5, 4.4))
    h.half, h.depth = -9.0, 0.0


P0 = .45
